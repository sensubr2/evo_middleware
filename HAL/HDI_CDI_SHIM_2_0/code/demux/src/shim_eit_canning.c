/*
CQ=>ULive02350009 - Adding support for EIT Canning in all components  CI_548
*/
#include <stdio.h>
#include <fcntl.h>
#include <stdint.h>

#include <unistd.h>
#include <stdbool.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include <stdarg.h>
#include <string.h>
#include <time.h>

#ifdef SHIM_CONFIG_EIT_CANNING_SUPPORT	

#include "xtvtypes_new_xi64.h"
#include "type.h"
#include "ucos.h"
#include "hdicore.h" /* driver_sync_sem */

#include "hditype.h"
#include "hdicore.h"
#include "apitype.h"

#include "cdi_proxy.h"

#include "hdievent.h"

#include "shim_eit_canning.h"


extern OS_EVENT *eit_canning_sem;

static void *eit_canning_queue[EITCANNINGQ_SIZE];
volatile UBYTE section_acquisition_index[MAX_REQUEST_CANCEL_ACQUISITION];
volatile USHORT section_event_qualifier[MAX_REQUEST_CANCEL_ACQUISITION];


UBYTE 								canned_section_buffer[MAX_EIT_SECTION_SIZE];
ULONG EitCanningTaskStack[SHIM_EIT_CANNING_TASK_STACK_SIZE/4];

OS_EVENT * EIT_CANNING_EV_QUEUE;




STATUS post_sections(PL_EIT_CANNING_SECTION * payload)
{
	STATUS status = OK;

	if((payload->table_id >= TABLEID_EITSC_FIRST) && (payload->table_id  <= TABLEID_EITSC_LAST) )
	{
		if((payload->serv_id== 0) || (payload->tsid== 0) || (payload->onid== 0))
		{
			return status ;
		}			
		status = OSQEasyPost((void*)payload, sizeof(PL_EIT_CANNING_SECTION), EIT_CANNING_EV_QUEUE, OSGetTaskID(), EIT_TASK, SHIM_EV_EIT_CANNING_VALID_SECTION);
	}
	if (payload->table_id  == TABLEID_TDT)
	{				
		status = OSQEasyPost((void*)payload, sizeof(PL_EIT_CANNING_SECTION), EIT_CANNING_EV_QUEUE, OSGetTaskID(), EIT_TASK, SHIM_EV_EIT_CANNING_VALID_SECTION);		
	}
	if(payload->table_id == TABLEID_TOT) 
	{							
		status = OSQEasyPost((void*)payload, sizeof(PL_EIT_CANNING_SECTION), EIT_CANNING_EV_QUEUE, OSGetTaskID(), EIT_TASK, SHIM_EV_EIT_CANNING_VALID_SECTION);				
	}
	
	return status ;
}



void shim_create_eit_canning_task(void)
{
    static bool is_task_created = FALSE;
    if (is_task_created == FALSE)
    {
        is_task_created = TRUE;		 
        OSAddTask(EITCanningTask, SHIM_EIT_CANNING_TASK_PRIORITY, EitCanningTaskStack, SHIM_EIT_CANNING_TASK_STACK_SIZE);	
    }   
}
void EITCanningTask(void *data)
{
  OSMsg *msg;
  UBYTE err;
  ULONG event;
  void *payload;
  
  EIT_CANNING_EV_QUEUE = OSQCreate(eit_canning_queue, EITCANNINGQ_SIZE);
  OSSemPend (driver_sync_sem, OS_NO_TIMEOUT, &err);

  OSSemPost(driver_sync_sem);
  
  for(;;)
  {

    msg = OSQPend(EIT_CANNING_EV_QUEUE, OS_NO_TIMEOUT, &err);

    event = msg->msg_ev;
    payload = msg->msg_pl;
    switch (event)
    {
      case SHIM_EV_EIT_CANNING_VALID_SECTION:
        HandleCannedEITSection((PL_EIT_CANNING_SECTION *)payload);
        break;

      default:
        break;
    }


    OSFreeMsgBuffer(msg);
  } 
}



STATUS HandleCannedEITSection(PL_EIT_CANNING_SECTION* payload)
{
	FILE 								* fp;
	char								filename[64];
	char extension[6] = ".txt";
	USHORT section_length=0;
    UBYTE                               *buffer_data_p = NULL;
    TAG                                 buffer_id      = NULL;
	HDI_PL_SECTION_ACQUIRED_XT			section_acquired_pl;
	HDI_PL_NO_SECTION_BUFFER_XT         no_section_buffer;
	OS_STATUS							os_err;
	USHORT nret = 0;
	STATUS status = OK;
	BOOLEAN section_acquisition_not_cancelled = FALSE;
	UBYTE err;

	OSSemPend (eit_canning_sem, OS_NO_TIMEOUT, &err);  

	
	if((section_acquisition_index[payload->section_acquisition_tag_index] != 0) 
		&& (section_event_qualifier[payload->section_acquisition_tag_index]==payload->event_qualifier))
	{
		section_acquisition_not_cancelled = TRUE;
	}
	else
	{
		section_acquisition_not_cancelled = FALSE;
	}
	
	OSSemPost(eit_canning_sem);

	if(section_acquisition_not_cancelled == TRUE)
	{

		if(payload->table_id == TABLEID_TDT)
		{
			fp = fopen ("/tmp/sections/TDT_Sections.txt", "r");
		}
			else if (payload->table_id == TABLEID_TOT)
		{
			fp = fopen ("/tmp/sections/TOT_Sections.txt", "r");
		}
		else 
		{
			snprintf( filename, sizeof( filename ), "%s%d%s%x%s","/tmp/sections/EIT_serv_",payload->serv_id,"_TID_",payload->table_id & 0x0F, extension );
			fp = fopen (filename, "r");
		}
		if(fp != NULL)
		{
			while (3 == (nret = fread(&canned_section_buffer[0],1, 3,  fp)))
			{
				OSSemPend (eit_canning_sem, OS_NO_TIMEOUT, &err); 
				
				if((section_acquisition_index[payload->section_acquisition_tag_index] != 0) 
					&& (section_event_qualifier[payload->section_acquisition_tag_index]==payload->event_qualifier))
				{
					section_acquisition_not_cancelled = TRUE;
				}
				else
				{
					section_acquisition_not_cancelled = FALSE;
				}
				
				OSSemPost(eit_canning_sem);

				if(section_acquisition_not_cancelled == TRUE)
				{					
					section_length = ((canned_section_buffer[1] & 0x0F) << 8) + canned_section_buffer[2];			
					fread(&canned_section_buffer[3], section_length ,1, fp);
					section_length = section_length + 3;
				
					if(COREGetSectionBuffer(section_length , &buffer_data_p, &buffer_id)==OK)
					{
						memcpy(buffer_data_p,canned_section_buffer,section_length);
						section_acquired_pl.section_buffer_id = buffer_id;
			            section_acquired_pl.xconnection = payload->xconnection;
			            section_acquired_pl.request_tag = payload->request_tag;
			            section_acquired_pl.event_qualifier = payload->event_qualifier;
			            if((os_err = OSQPostToCore(HDI_EV_SECTION_ACQUIRED_XT, &section_acquired_pl, 
			                              sizeof(section_acquired_pl))) != OS_NO_ERR)
			            {
			                COREFreeSectionBuffer(buffer_id);	
							status = NOT_OK;
			            }
					}
					else
			        {	
			            no_section_buffer.event_qualifier=payload->event_qualifier;
			            no_section_buffer.request_tag=payload->request_tag;
			            no_section_buffer.xconnection=payload->xconnection;
			            os_err=OSQPostToCore(HDI_EV_NO_SECTION_BUFFER_XT, &no_section_buffer, sizeof(no_section_buffer));
			            if(os_err!=OS_NO_ERR)
			            {
			                OSTimeDly(2);
							status = NOT_OK;
			            }	           
			        }
				}
				else
				{
					break;
				}
			}
			fclose(fp);
			OSTimeDly(5);
		}
			
	}	
	return status;
}

UBYTE SHIMGetFreeSlotForEITCanning(USHORT ev_qualifier)
{
	UBYTE err;
	UBYTE cnt = 0;

	OSSemPend (eit_canning_sem, OS_NO_TIMEOUT, &err);  

	for(cnt=0;cnt<MAX_REQUEST_CANCEL_ACQUISITION;cnt++)
	{
		if(section_acquisition_index[cnt] == 0)
		{
			section_acquisition_index[cnt] = 1;
			section_event_qualifier[cnt] = ev_qualifier;
			break;
		}
	}
	OSSemPost(eit_canning_sem);
	return cnt;

}

STATUS GetSavedTimeForEITCanning(ULONG *time_info, USHORT *date)
{
	STATUS status = NOT_OK;

	FILE 								* fp;	
	UBYTE temp_buffer[8]; 
	NDS_TIME                eit_canning_nds_time; 

	fp = fopen ("tdt_after_reboot.txt", "r");	
	if (fp != NULL)
	{
		fread(temp_buffer, 6, 1, fp);
		*time_info = temp_buffer[0] + (temp_buffer[1] << 8) + (temp_buffer[2] << 16) + (temp_buffer[3] << 24);
		*date = temp_buffer[4] + (temp_buffer[5] << 8);
		fclose(fp);
		remove("tdt_after_reboot.txt");
		status = OK;
	}
	else if(GetUtcNdsCurrentTime (&eit_canning_nds_time) == OK)
	{
		*time_info = eit_canning_nds_time.mutc;
		*date = eit_canning_nds_time.mjd;
		status = OK;
	}
	else	
	{
		status = NOT_OK;
	}
	
	return status;

}







#endif

