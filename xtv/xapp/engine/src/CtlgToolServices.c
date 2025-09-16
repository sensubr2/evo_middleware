/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

 
  ===========================================================================
   File name: CtlgTollFuncs.c    Author: dshmaya  Date: 07/11/06

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "CtlgToolServices.h"
#include "xtv1_037.h"
//#include <stdarg.h>

/*****************************************************************************\
  \Variables
\*****************************************************************************/


static XCATHANDLE CtlgTool_cat_handle  ;
static XCLIENT_ID CtlgTool_client_id  ;
static char FrstLtr = 'Z';
static XUSHORT ctlg_id = 1;
static XULONG prog_id = 1;
static XULONG grup_id = 1;

          
int destination = 0 ;                 
int CtlgTool_delay_time = 0 ;


/*****************************************************************************\
  \Private functions definitions
\*****************************************************************************/


/*===========================================================================================*/
XSTATUS CtlgTool_OpenClientAndCatalog (_in_ XUCHAR         * cat_name,
									   _in_ XUCHAR         * client_name);
/*!<
  \Description Init the catalog test tool and create handle to the catalog test tool.
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
*//*=========================================================================================*/

/*===========================================================================================*/

XSTATUS CtlgTool_Print_Status_Result(_in_ XSTATUS status,
									 _in_ char *msg);
/*!<
  \Description: Print the Status Result of given service
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================================*/

/*===========================================================================================*/
XSTATUS CtlgTool_ShortDisplayProg (_in_ XCATHANDLE cat_handle,
								   _in_ XPROGHANDLE prog_handle);
/*!<
  \Description: display single program
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================================*/


/*===========================================================================================*/
XSTATUS CtlgTool_BookManual ( _in_  XUSHORT               channel_key,
                               _in_  XTIME                 time,                             
                               _in_  XBOOKING_STRATEGY     strategy,
                               _in_  XRECORD_MAN_FREQUENCY frequency,                                                                                                                                                                                                                  
							   _in_  XDURATION			   duration, 
                               _out_ XPROGHANDLE         * prog_handle,
							   _out_ XLOCATOR_EVENT		 * xloc );
/*!<
  \Description: recording indicates if this booking is for recording or reminder
				without calling XCATALOG_FinishProcess.
				It is the caller responsibility to call XCATALOG_FinishProcess!!
  \Parameters:
      \in  channel_key
	  \in  time	     - Time between the recording start time and end time
	  \in  strategy
      \in  frequency
	  \in  duration, 
	  \out prog_handle
	  \out xloc 
	  
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
							   

										


/*===========================================================================================*/
XSTATUS CtlgTool_BookItem ( _in_  XUSHORT		channel_key ,                               
							_in_  XTIME        *time ,                                
							_out_ XPROGHANDLE  *prog_handle , 
							_in_  XBOOL			is_recording ,
							_in_  XBOOL			is_hd,
							_in_  XBOOL			is_ppv);
								   
/*!<
  \Description: book regular item
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================================*/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/



/*===========================================================================*/
XSTATUS XCtlgTool_GetCatalog_handle ( _out_ XCATHANDLE * cat_handle )
{
	*cat_handle = CtlgTool_cat_handle;
	return X_OK;
}



/*===========================================================================*/

XSTATUS CtlgTool_SetCatalog_handle (_in_ XCATHANDLE cat_handle)
{
	CtlgTool_cat_handle = cat_handle;
	return X_OK;
}



/*===========================================================================*/
XSTATUS XCtlgTool_Init () 
/*!<
  \Description: Opens client and catalog for CtlgTool
\*===========================================================================*/
{
	XSTATUS status;
	
	status = 0;
	status = CtlgTool_OpenClientAndCatalog ( "CtlgTool_cat", "CtlgTool_client" ) ;
	
	return status ;
}


/*===========================================================================*/


/*===========================================================================*/
XSTATUS CtlgTool_OpenClientAndCatalog ( _in_ XUCHAR         * cat_name,
									    _in_ XUCHAR         * client_name)  
/*!<
  \Description: Opens client and catalog for CtlgTool
  	
\*===========================================================================*/
{	

	XSTATUS				status = XSTATUS_OK;
    char				catName[8], name[20];
	int					msgGroup = 0;   
	XCLIENT_ID			tempClientId;
	int i;
	XLOCATOR			xdec;
    i=0;
    sprintf ( name,"%s%d",client_name,i ) ; 	  

	/* if the ctlgtool client already exists (from a previous run) - close it first */
	status = XCLIENT_FindByName ( (XUCHAR*)name ,&tempClientId ) ;
	o_printf("XCLIENT_FindByName:  id [%d], name [%s]\n", tempClientId, name ) ;		 

	if (tempClientId != XCLIENT_ILLEGAL_ID)
	{
		  /* first set the notifications for the clients to NONE */		    
		status = XCLIENT_SetPropNumber ( tempClientId, E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, F_XCLIENT_MSG_GROUP_NONE); 			
		o_printf("status [%d] XCLIENT_SetPropNumber: client id [%d], prop [E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS], msg group [F_XCLIENT_MSG_GROUP_NONE] \n",status, CtlgTool_client_id ); 	   		    
	  
		status = XCLIENT_Close ( tempClientId ) ;
		o_printf ("status [%d] XCLIENT_Close:  id [%d] \n",status, tempClientId ) ;			  
		
	}
	
	status = XCLIENT_Add ( client_name ,&CtlgTool_client_id) ;	 
	o_printf ("XCLIENT_Add:  id [%d], name [%s] \n", CtlgTool_client_id, name ) ;	
	status = XMW_LOCATOR_MakeDecoder(0, &xdec); 
	XPVR_AddDestinationClient(&xdec,CtlgTool_client_id);
	
	if ( (status != XSTATUS_OK) || (CtlgTool_client_id == XCLIENT_ILLEGAL_ID) )
   {
		char name[20];         
		sprintf(name,"%s%d",client_name,i);	      
		status = XCLIENT_Add ( (XUCHAR*)name ,&CtlgTool_client_id ) ;
		o_printf ("XCLIENT_Add:  id [%d], name [%s]\n", CtlgTool_client_id, name ) ;	      		   
		CtlgTool_Print_Status_Result(status,"XCLIENT_ADD");
		
   }

	if (status == XSTATUS_OK)
	{
		status = XCLIENT_SetPropNumber(CtlgTool_client_id, E_XCLIENT_PROP_MIN_PRIORITY, 0);         
		o_printf ("status = [%d] XCLIENT_SetPropNumber: client id [%d], prop [%d]\n",status, CtlgTool_client_id, E_XCLIENT_PROP_MIN_PRIORITY);      
		//CtlgTool_Print_Status_Result(status,"XCLIENT_SetPropNumber");
	}
	if (status == XSTATUS_OK)
	{
		status = XCLIENT_SetPropNumber(CtlgTool_client_id, E_XCLIENT_PROP_MAX_PRIORITY,  5);
		o_printf ("status = [%d] XCLIENT_SetPropNumber: client id [%d], prop [%d]\n",status, CtlgTool_client_id, E_XCLIENT_PROP_MAX_PRIORITY);         	   
		//CtlgTool_Print_Status_Result(status,"E_XCLIENT_PROP_MAX_PRIORITY");
	}
	if (status == XSTATUS_OK)
	{
		status = XCLIENT_SetPropNumber(CtlgTool_client_id, E_XCLIENT_PROP_BOOKING_PRIORITY, 5);         
		o_printf("status = [%d] XCLIENT_SetPropNumber: client id [%d], prop [%d]\n",status, CtlgTool_client_id, E_XCLIENT_PROP_BOOKING_PRIORITY);         	   
	}
	/* set the notifications for F_XCLIENT_MSG_GROUP_NONE */
	if (status == XSTATUS_OK)
	{
		status = XCLIENT_SetPropNumber(CtlgTool_client_id, E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, msgGroup); 
		o_printf( "status = [%d] XCLIENT_SetPropNumber: client  [%d], prop [E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS], msg group [%d]\n",status, CtlgTool_client_id, msgGroup );  
	}
	if (status == XSTATUS_OK)
	{   
   		strcpy(catName, "CtlgToolCat");
		status = XCATALOG_Open ( &CtlgTool_cat_handle,(XUCHAR*)catName ) ;   
		o_printf("status = [%d] XCATALOG_Open:  cat handle [%d], cat name [%s]\n", status, CtlgTool_cat_handle, catName);   
	}
	if (status == XSTATUS_OK)
	{
		status = XCLIENT_Open(CtlgTool_client_id, E_XCLIENT_NOTIFY_TYPE_NONE, NULL);
		if(CtlgTool_Print_Status_Result(status,"XCLIENT_Open")==X_OK)
		{
			status = XCATALOG_SetClient ( CtlgTool_cat_handle, CtlgTool_client_id ) ;      
			o_printf("status = [%d] XCATALOG_SetClient: cat [%d], client id [%d]\n",status, CtlgTool_cat_handle,CtlgTool_client_id);        
		}
		CtlgTool_Print_Status_Result(status,"XCATALOG_SetClient");
	}
	if (status == XSTATUS_OK)
	{
		status = XCATALOG_FilterSortType ( CtlgTool_cat_handle, E_XFILTER_EPG_ALL , E_XSORT_TIME);
	}
   
    return CtlgTool_Print_Status_Result(status,"CtlgTool_OpenClientAndCatalog");
	  

}
/*===========================================================================*/


XSTATUS XCtlgTool_FilterSortType (_in_ XFILTER_FUNC_TYPE	filter_type ,
								  _in_ XSORT_FUNC_TYPE		sort_type)
{
	XSTATUS		status;
	status = XCATALOG_FilterSortType(CtlgTool_cat_handle,filter_type,sort_type);
	return CtlgTool_Print_Status_Result(status,"XCATALOG_FilterSortType");
  
}

/*===========================================================================*/


XSTATUS XCtlgTool_checkSortType (_in_ XSORT_FUNC_TYPE		sort_type,
								 _out_ XBOOL				*is_sorted)
{
	XSTATUS		status;
	return X_OK;
  
}


/*===========================================================================*/

XSTATUS XCtlgTool_checkFilterType (_in_ XFILTER_FUNC_TYPE	filter_type,
								 _out_ XBOOL				*is_filtered)
{
	XSTATUS		status;
	return X_OK;
  
}


/*===========================================================================*/
XSTATUS XCtlgTool_FinishProcess (_in_  XPROGHANDLE	prog_handle, 
									 _in_  XBOOL		do_commit)
/*!<
  \Description: calls XCATALOG_FinishProcess with do_commit
  \*===========================================================================*/
{
	XSTATUS		status ; 
	status = XCATALOG_FinishProcess ( CtlgTool_cat_handle, prog_handle, do_commit ); 
	return status;
}



/*===========================================================================*/
XSTATUS XCtlgTool_DeleteAll ( _out_ XBOOL			*is_all_deleted )  
/*!<
  \Description: delete the current catalog view
\*===========================================================================*/
{
	XSTATUS		status = XSTATUS_OK;;
	int			num_items = -1;

	/*delete catalog*/
	*is_all_deleted = XTRUE;

	status = XCATALOG_GetNumItems(CtlgTool_cat_handle,(XULONG*)&num_items);
	while (num_items > 0)
	{
		status = XCATALOG_DeleteAll ( CtlgTool_cat_handle  );
		X_NDS_OS_Time_Delay(1000);
		/*check that all the items in the catalog get deleted*/
		if (status == XSTATUS_OK || status == XCATALOG_WARN_WAIT_STOP_RECORD)
		{
			status = XCATALOG_GetNumItems(CtlgTool_cat_handle,(XULONG*)&num_items);
			o_printf("num of items after deletion is [%d]\n",num_items);
		}else
			break;
	}
	return CtlgTool_Print_Status_Result(status,"XCtlgTool_DeleteAll");

}
/*===========================================================================*/
XSTATUS XCtlgTool_DeleteAll_once ( _out_ XBOOL			*is_all_deleted )  
/*!<
  \Description: delete the current catalog view
\*===========================================================================*/
{
	XSTATUS		status = XSTATUS_OK;;
	int			num_items = -1;

	/*delete catalog*/
	*is_all_deleted = XFALSE;
	status = XCATALOG_DeleteAll ( CtlgTool_cat_handle  );
	status = XCATALOG_GetNumItems(CtlgTool_cat_handle,(XULONG*)&num_items);
	if (num_items > 0)
		*is_all_deleted = XTRUE;
	return CtlgTool_Print_Status_Result(status,"XCtlgTool_DeleteAll_once");
}
/*===========================================================================*/
XSTATUS XCtlgTool_Add_VodItem(_out_ XPROGHANDLE *prog_handle,
							 _in_ XLOCATOR_IP_VOD *ip_vod_loc)
/*!<
  \Description: add new vod item to the catalog
\*===========================================================================*/
{
	XSTATUS stat = X_OK;
	XIPVOD_BOOKING_PARAMS booking_params;
	XSTATUS cat_lock_stat = X_ERROR;

	/*lock catalog*/

	if (stat == X_OK) 
	{
		cat_lock_stat = XCATALOG_Lock (CtlgTool_cat_handle);
		stat = cat_lock_stat;
	}
	if(stat == X_OK)
	{
		stat = XCATALOG_AddIpVodItem (CtlgTool_cat_handle,prog_handle,ip_vod_loc,&booking_params);
	}

	/* Commit addition */

	if(stat == X_OK)
	{
		stat = XCATALOG_FinishProcess (CtlgTool_cat_handle,*prog_handle,XTRUE);
		//CtlgTool_Print_Status_Result(stat,"XCATALOG_FinishProcess");
	} 


	/*unlock catalog*/

	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (CtlgTool_cat_handle);

	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	return CtlgTool_Print_Status_Result(stat,"XCtlgTool_Add_VodItem");


}
/*===========================================================================*/
XSTATUS XCtlgTool_LOCATOR_IP_VOD_Make(_out_ XLOCATOR_IP_VOD *ip_vod_loc)
/*!<
  \Description: create new ip vod locator
\*===========================================================================*/

{

	XSTATUS stat = X_OK;
	MW_IP_VOD_REF mw_ip_vod_ref;
	MW_IP_VOD_ID mw_ip_vod_id;
	/*init loc_ref*/
	ctlg_id++;
	prog_id++;
	grup_id++;
	mw_ip_vod_id.catalogue_id = ctlg_id;
	mw_ip_vod_id.programme_id = prog_id;
	mw_ip_vod_id.group_programme_id = grup_id;
	mw_ip_vod_ref.tag = XLOCATOR_TYPE_IP_VOD_ID;
	mw_ip_vod_ref.data.ip_vod_id = mw_ip_vod_id;

	/*build locator*/
	if (stat == X_OK) 
	{
		stat = XMW_LOCATOR_IP_VOD_Make(mw_ip_vod_ref,ip_vod_loc);
	}
	return CtlgTool_Print_Status_Result(stat,"XMW_LOCATOR_IP_VOD_Make");
}
/*===========================================================================*/
/*!<
  \Description: create new ip vod locator with URI tag configured
\*===========================================================================*/
XSTATUS XCtlgTool_LOCATOR_IP_VOD_Make_URI(_out_ XLOCATOR_IP_VOD *ip_vod_loc)

{

	XSTATUS stat = X_OK;
	MW_IP_VOD_REF mw_ip_vod_ref;

	/*init loc_ref*/
	mw_ip_vod_ref.tag = XLOCATOR_TYPE_IP_VOD_URI;
	strcpy(mw_ip_vod_ref.data.uri, "dummy_file_name");

	/*build locator*/
	if (stat == X_OK) 
	{
		stat = XMW_LOCATOR_IP_VOD_Make(mw_ip_vod_ref,ip_vod_loc);
	}
	return CtlgTool_Print_Status_Result(stat,"XMW_LOCATOR_IP_VOD_Make");
}

/*===========================================================================*/
/*!<
  \Description: make ip vod locator with the last configuration of the mw_ip_vod_ref
\*===========================================================================*/
XSTATUS XCtlgTool_LOCATOR_IP_VOD_Make_copy(_out_ XLOCATOR_IP_VOD *ip_vod_loc)
									 
{

	XSTATUS stat = X_OK;
	MW_IP_VOD_REF mw_ip_vod_ref;
	MW_IP_VOD_ID mw_ip_vod_id;

	/*init loc_ref*/

	mw_ip_vod_id.catalogue_id = ctlg_id;
	mw_ip_vod_id.programme_id = prog_id;
	mw_ip_vod_id.group_programme_id = grup_id;
	mw_ip_vod_ref.tag = XLOCATOR_TYPE_IP_VOD_ID;
	mw_ip_vod_ref.data.ip_vod_id = mw_ip_vod_id;

	/*build locator*/
	if (stat == X_OK) 
	{
		stat = XMW_LOCATOR_IP_VOD_Make(mw_ip_vod_ref,ip_vod_loc);
	}
	return CtlgTool_Print_Status_Result(stat,"XMW_LOCATOR_IP_VOD_Make");
}
/*===========================================================================*/
/*!<
  \Description: make ip vod locator with triplete  = -1
\*===========================================================================*/

XSTATUS XCtlgTool_LOCATOR_IP_VOD_Make_bad1(_out_ XLOCATOR_IP_VOD *ip_vod_loc)
									 
{

	XSTATUS stat = X_OK;
	MW_IP_VOD_REF mw_ip_vod_ref;
	MW_IP_VOD_ID mw_ip_vod_id;

	/*init loc_ref*/

	mw_ip_vod_id.catalogue_id = -1;
	mw_ip_vod_id.programme_id = -1;
	mw_ip_vod_id.group_programme_id = -1;
	mw_ip_vod_ref.tag = XLOCATOR_TYPE_IP_VOD_ID;
	mw_ip_vod_ref.data.ip_vod_id = mw_ip_vod_id;
	o_printf("the set locator values are : catalogue_id = [%d] programme_id = [%d] group_programme_id = [%d]\n",
			  mw_ip_vod_id.catalogue_id,  mw_ip_vod_id.programme_id , mw_ip_vod_id.group_programme_id);

	/*build locator*/
	if (stat == X_OK) 
	{
		stat = XMW_LOCATOR_IP_VOD_Make(mw_ip_vod_ref,ip_vod_loc);
	}
	return CtlgTool_Print_Status_Result(stat,"XMW_LOCATOR_IP_VOD_Make");
}
/*===========================================================================*/
/*!<
  \Description: make ip vod locator with triplete  not initialized
\*===========================================================================*/
XSTATUS XCtlgTool_LOCATOR_IP_VOD_Make_bad2(_out_ XLOCATOR_IP_VOD *ip_vod_loc)
									 
{

	XSTATUS stat = X_OK;
	MW_IP_VOD_REF mw_ip_vod_ref;
	MW_IP_VOD_ID mw_ip_vod_id;

	/*init loc_ref*/

	/*mw_ip_vod_id.catalogue_id = -1;
	mw_ip_vod_id.programme_id = -1;
	mw_ip_vod_id.group_programme_id = -1;*/
	mw_ip_vod_ref.tag = XLOCATOR_TYPE_IP_VOD_ID;
	mw_ip_vod_ref.data.ip_vod_id = mw_ip_vod_id;
	o_printf("the set locator values are : catalogue_id = [%d] programme_id = [%d] group_programme_id = [%d]\n",
			  mw_ip_vod_id.catalogue_id,  mw_ip_vod_id.programme_id , mw_ip_vod_id.group_programme_id);

	/*build locator*/
	if (stat == X_OK) 
	{
		stat = XMW_LOCATOR_IP_VOD_Make(mw_ip_vod_ref,ip_vod_loc);
	}
	return CtlgTool_Print_Status_Result(stat,"XMW_LOCATOR_IP_VOD_Make");
}
/*===========================================================================*/
XSTATUS XCtlgTool_set_IpVodItem_properties_leagle_set (_in_  XPROGHANDLE *prog_handle,
													   _out_ XBOOL		 *all_props_were_set)
/*!<
  \Description: set properties of vod item with leagle set of parameters
\*===========================================================================*/
{
	
	XSTATUS			status;

	XUCHAR			set_STREAM_DEFINITION_TYPE,
					set_EVENT_NAME [MW_MAX_EVENT_NAME],
					set_CHANNEL_NAME [MW_MAX_EVENT_NAME] ;


	XULONG			set_FLAGS,
					set_RATING,
					set_DURATION,
					set_DURATION_REAL,
					set_LAST_POSITION;
	
	XBOOL			set_SCHEDULE_INFO_AVAILABLE,
					set_TAPING_ALLOWED,
					set_OPPV,
					set_PLAYING;
	
 
	/* set EVENT_NAME */
	if (FrstLtr == 'A')
		FrstLtr='Z';
	sprintf(set_EVENT_NAME , "%c_VOD_ITEM",FrstLtr);
	FrstLtr--;
	o_printf("the next event name is [%s] \n",set_EVENT_NAME);

	/* set CHANNEL_NAME */
	sprintf(set_CHANNEL_NAME , "PULL ITEM");

	set_FLAGS = 0;
	set_RATING = 0;
	set_DURATION = 10000;
	set_DURATION_REAL = 20000;
	set_SCHEDULE_INFO_AVAILABLE = XTRUE;
	set_STREAM_DEFINITION_TYPE = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
	set_TAPING_ALLOWED = XFALSE;
	set_OPPV = XFALSE;
	set_PLAYING = XFALSE;
	set_LAST_POSITION = 40000;
	status = XCtlgTool_set_IpVodItem_properties (prog_handle,set_EVENT_NAME,set_CHANNEL_NAME,set_FLAGS,set_RATING,set_DURATION,set_DURATION_REAL,
										      set_STREAM_DEFINITION_TYPE,set_LAST_POSITION,set_SCHEDULE_INFO_AVAILABLE,set_TAPING_ALLOWED,
											  set_OPPV,set_PLAYING,
										      all_props_were_set);
	return CtlgTool_Print_Status_Result(status,"XCtlgTool_set_IpVodItem_properties_leagle_set");;
	
}



/*===========================================================================*/
XSTATUS XCtlgTool_set_IpVodItem_properties_leagle_set2 (_in_  XPROGHANDLE *prog_handle,
													   _out_ XBOOL		 *all_props_were_set)
/*!<
  \Description: set properties of vod item with leagle set of parameters
\*===========================================================================*/
{
	
	XSTATUS			status;

	XUCHAR			set_STREAM_DEFINITION_TYPE,
					set_EVENT_NAME [MW_MAX_EVENT_NAME],
					set_CHANNEL_NAME [MW_MAX_EVENT_NAME] ;

	XULONG			set_FLAGS,
					set_RATING,
					set_DURATION,
					set_DURATION_REAL,
					set_LAST_POSITION;
	
	XBOOL			set_SCHEDULE_INFO_AVAILABLE,
					set_TAPING_ALLOWED,
					set_OPPV,
					set_PLAYING;
	
 
	/* set EVENT_NAME */
	if (FrstLtr == 'A')
		FrstLtr='Z';
	sprintf(set_EVENT_NAME , "%c_VOD_ITEM1111111111111111111111111111111111111111",FrstLtr);
	FrstLtr--;
	o_printf("the next event name is [%s] ",set_EVENT_NAME);

	/* set CHANNEL_NAME */
	sprintf(set_CHANNEL_NAME , "PULL ITEM");

	set_FLAGS = (XULONG)-1;
	set_RATING = (XULONG)-1;
	set_DURATION = (XULONG)-1;
	set_DURATION_REAL = (XULONG)-1;
	set_SCHEDULE_INFO_AVAILABLE = XFALSE;
	set_STREAM_DEFINITION_TYPE = XSTREAM_DEFINITION_TYPE_VIDEO_SD;
	set_TAPING_ALLOWED = XTRUE;
	set_OPPV = XTRUE;
	set_PLAYING = XTRUE;
	set_LAST_POSITION = (XULONG)-1;
	status = XCtlgTool_set_IpVodItem_properties (prog_handle,set_EVENT_NAME,set_CHANNEL_NAME,set_FLAGS,set_RATING,set_DURATION,set_DURATION_REAL,
										      set_STREAM_DEFINITION_TYPE,set_LAST_POSITION,set_SCHEDULE_INFO_AVAILABLE,set_TAPING_ALLOWED,
											  set_OPPV,set_PLAYING,
										      all_props_were_set);
	return CtlgTool_Print_Status_Result(status,"XCtlgTool_set_IpVodItem_properties_leagle_set");;
	
}

/*===========================================================================*/
XSTATUS XCtlgTool_set_IpVodItem_properties (_in_ XPROGHANDLE *prog_handle,
										   _in_	XUCHAR		*set_EVENT_NAME,
										   _in_	XUCHAR		*set_CHANNEL_NAME,
										   _in_	XULONG		set_FLAGS,
										   _in_	XULONG		set_RATING,
										   _in_	XULONG		set_DURATION,
										   _in_	XULONG		set_DURATION_REAL,
										   _in_	XUCHAR		set_STREAM_DEFINITION_TYPE,
										   _in_	XULONG		set_LAST_POSITION,
										   _in_	XBOOL		set_SCHEDULE_INFO_AVAILABLE,
										   _in_	XBOOL		set_TAPING_ALLOWED,
										   _in_	XBOOL		set_OPPV,
										   _in_	XBOOL		set_PLAYING,
										   _out_ XBOOL		 *all_props_were_set)
/*!<
  \Description: set properties with given parameters
\*===========================================================================*/
{
	/* set the properties */
	XCATHANDLE		psc_cat_handle = XCATHANDLE_ILLEGAL;
	XSTATUS status_set = X_OK,
			status_get = X_OK;

	*all_props_were_set = XTRUE;

	XCtlgTool_set_IpVodItem_propertie_string(CtlgTool_cat_handle , prog_handle , E_XCATALOG_PROP_EVENT_NAME , set_EVENT_NAME ,
											 &status_set  , &status_get , all_props_were_set);

	XCtlgTool_set_IpVodItem_propertie_string(CtlgTool_cat_handle , prog_handle , E_XCATALOG_PROP_CHANNEL_NAME , set_CHANNEL_NAME ,
											 &status_set  , &status_get , all_props_were_set);

	XCtlgTool_set_IpVodItem_propertie_num(CtlgTool_cat_handle , prog_handle , E_XCATALOG_PROP_FLAGS , set_FLAGS ,
											 &status_set  , &status_get , all_props_were_set);

	XCtlgTool_set_IpVodItem_propertie_num(CtlgTool_cat_handle , prog_handle , E_XCATALOG_PROP_RATING , set_RATING ,
											 &status_set  , &status_get , all_props_were_set);
	
	XCtlgTool_set_IpVodItem_propertie_num(CtlgTool_cat_handle , prog_handle , E_XCATALOG_PROP_DURATION , set_DURATION ,
											 &status_set  , &status_get , all_props_were_set);
	
	XCtlgTool_set_IpVodItem_propertie_num(CtlgTool_cat_handle , prog_handle , E_XCATALOG_PROP_DURATION_REAL , set_DURATION_REAL ,
											 &status_set  , &status_get , all_props_were_set);

	XCtlgTool_set_IpVodItem_propertie_bool(CtlgTool_cat_handle , prog_handle , E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE , set_SCHEDULE_INFO_AVAILABLE ,
											 &status_set  , &status_get , all_props_were_set);
	
	XCtlgTool_set_IpVodItem_propertie_char(CtlgTool_cat_handle , prog_handle , E_XCATALOG_PROP_STREAM_DEFINITION_TYPE , set_STREAM_DEFINITION_TYPE ,
											 &status_set  , &status_get , all_props_were_set);
	
	XCtlgTool_set_IpVodItem_propertie_bool(CtlgTool_cat_handle , prog_handle , E_XCATALOG_PROP_TAPING_ALLOWED , set_TAPING_ALLOWED ,
											 &status_set  , &status_get , all_props_were_set);
	
	XCtlgTool_set_IpVodItem_propertie_bool(CtlgTool_cat_handle , prog_handle , E_XCATALOG_PROP_OPPV , set_OPPV ,
											 &status_set  , &status_get , all_props_were_set);
	
	/*this propertie need to be set by psc_cat_handle otherwise return error*/
    status_set = CATALOG_GetHandle (&psc_cat_handle);
	XCtlgTool_set_IpVodItem_propertie_bool(psc_cat_handle , prog_handle , E_XCATALOG_PROP_PLAYING , set_PLAYING ,
											 &status_set  , &status_get , all_props_were_set);
	

	XCtlgTool_set_IpVodItem_propertie_num(CtlgTool_cat_handle , prog_handle , E_XCATALOG_PROP_LAST_POSITION , set_LAST_POSITION ,
											 &status_set  , &status_get , all_props_were_set);
	
	return X_OK;
}

/*===========================================================================*/
XSTATUS XCtlgTool_set_IpVodItem_propertie_string(_in_ XCATHANDLE cat_handle,
												 _in_  XPROGHANDLE *prog_handle,
											  _in_  XCATALOG_PROP prop_num,
											  _in_  XUCHAR	*set_string,
											  _out_ XSTATUS *status_set,
											  _out_ XSTATUS *status_get,
											  _out_ XBOOL	*prop_was_set)
/*!<
  \Description: set prop string
\*===========================================================================*/
{
	XUCHAR			get_string [MW_MAX_EVENT_NAME];

	*status_set = XCATALOG_SetPropString (cat_handle, *prog_handle , prop_num , set_string);
	*status_get = XCATALOG_GetPropString (cat_handle, *prog_handle , prop_num , get_string);
	o_printf(" status = [%d] %s = [%s] (set = [%s])\n",*status_set,TYPE2STR_Xprop(prop_num),get_string,set_string);
	if(strcmp(set_string,get_string)!=0)
			*prop_was_set = XFALSE;
	return *status_set;
}
/*===========================================================================*/
XSTATUS XCtlgTool_set_IpVodItem_propertie_char(_in_ XCATHANDLE cat_handle,
											   _in_  XPROGHANDLE *prog_handle,
											  _in_  XCATALOG_PROP prop_num,
											  _in_  XUCHAR		set_char,
											  _out_ XSTATUS *status_set,
											  _out_ XSTATUS *status_get,
											  _out_ XBOOL	*prop_was_set)
											  /*!<
  \Description: set prop char
\*===========================================================================*/
{
	XUCHAR			get_char;

	*status_set = XCATALOG_SetPropNumber (cat_handle, *prog_handle,prop_num ,(XUCHAR)set_char);
	*status_get = XCATALOG_GetPropNumber (cat_handle, *prog_handle,prop_num ,(XUCHAR*)&get_char);
	o_printf(" status = [%d] %s = [%c] (set = [%c])\n",*status_set,TYPE2STR_Xprop(prop_num),get_char,set_char);
	if(get_char != set_char)
			*prop_was_set = XFALSE;
	return *status_set;

}
/*===========================================================================*/
XSTATUS XCtlgTool_set_IpVodItem_propertie_num(_in_ XCATHANDLE cat_handle,
											  _in_  XPROGHANDLE *prog_handle,
											  _in_  XCATALOG_PROP prop_num,
											  _in_  XULONG         set_val,
											  _out_ XSTATUS *status_set,
											  _out_ XSTATUS *status_get,
											  _out_ XBOOL	*prop_was_set)
											  /*!<
  \Description: set prop num
\*===========================================================================*/
{
	XULONG			get_val;

	*status_set = XCATALOG_SetPropNumber (cat_handle, *prog_handle,prop_num ,set_val);
	*status_get = XCATALOG_GetPropNumber (cat_handle, *prog_handle,prop_num ,&get_val);
	o_printf(" status = [%d] %s = [%d] (set = [%d])\n",*status_set,TYPE2STR_Xprop(prop_num),get_val,set_val);
	if(set_val != get_val)
			*prop_was_set = XFALSE;
	return *status_set;

}

/*===========================================================================*/
XSTATUS XCtlgTool_set_IpVodItem_propertie_bool(_in_ XCATHANDLE cat_handle,
											   _in_  XPROGHANDLE *prog_handle,
											  _in_  XCATALOG_PROP prop_num,
											  _in_  XBOOL   set_Bool,
											  _out_ XSTATUS *status_set,
											  _out_ XSTATUS *status_get,
											  _out_ XBOOL	*prop_was_set)
											  /*!<
  \Description: set prop bool
\*===========================================================================*/
{
	XBOOL			get_Bool;

	*status_set = XCATALOG_SetPropBool (cat_handle, *prog_handle,prop_num ,set_Bool);
	*status_get = XCATALOG_GetPropBool (cat_handle, *prog_handle,prop_num ,&get_Bool);
	o_printf(" status = [%d] %s = [%d] (set = [%d])\n",*status_set,TYPE2STR_Xprop(prop_num),get_Bool,set_Bool);
	if(set_Bool != get_Bool)
			*prop_was_set = XFALSE;
	return *status_set;

}
/*===========================================================================*/
XSTATUS XCtlgTool_CommitDeleteItem (_in_ XPROGHANDLE			* prog_handle)
/*!<
  \Description: call XCATALOG_CommitDeleteItem to delete given program
\*===========================================================================*/
{

	
	XSTATUS				status =0; 
	/* DELETE ITEM test */

	status = XCATALOG_CommitDeleteItem(CtlgTool_cat_handle , *prog_handle);
	o_printf(" status = [%d] XCATALOG_CommitDeleteItem :  CtlgTool_cat_handle [%d], prog handle [%d]\n"
		      ,status,                                    CtlgTool_cat_handle,      *prog_handle ) ;
	
	
	return CtlgTool_Print_Status_Result(status,"XCtlgTool_CommitDeleteItem"); ; 
}



/*===========================================================================*/
XSTATUS XCtlgTool_FindByIpVodLoc (_in_	XPROGHANDLE			* prog_handle,
								  _in_	XLOCATOR_IP_VOD		* ip_vod_loc,
								  _out_ XBOOL				* is_found)
/*!<
  \Description: call XCATALOG_FindByIpVodLoc to search for given program
\*===========================================================================*/
{
	XSTATUS				status =0; 
	int					num_items_found = 0;
	XPROGHANDLE prog_handle_array[XCATALOG_MAX_SAME_IPVOD_LOC_ITEMS];
	*is_found = XFALSE;
	if(status == X_OK)
	{
		status= XCATALOG_FindByIpVodLoc(CtlgTool_cat_handle,ip_vod_loc,&num_items_found,prog_handle_array);
	}
	if(status == X_OK)
	{
		if ((num_items_found > 0) && (prog_handle_array[0] == *prog_handle))
		{
			*is_found = XTRUE;
			o_printf(" Event was found\n");
		}
		else
			o_printf(" Event was not found\n");
	}
//	o_printf(" status = [%d] XCATALOG_FindByIpVodLoc : prog handle [%d], prog handle ref [%d] , is_found = [%d] \n"
//			      ,status,                             *prog_handle ,    prog_handle_array[0], is_found ) ;
	return CtlgTool_Print_Status_Result(status,"XCtlgTool_FindByIpVodLoc"); ; 
}
/*===========================================================================*/
XSTATUS XCtlgTool_GetNumItems(_out_ XULONG *num_items)
/*!<
  \Description: call XCATALOG_GetNumItems to get the number of items in the catalog
\*===========================================================================*/
{
	XSTATUS status;
	status = XCATALOG_GetNumItems(CtlgTool_cat_handle,num_items);
	return status;
}




/*===========================================================================*/
XSTATUS CtlgTool_Print_Status_Result(XSTATUS status, char *msg)
/*!<
  \Description: print status result of the service
\*===========================================================================*/
{
	char msg_print[256];
	if (status == XSTATUS_OK)
	{
		sprintf(msg_print , ".......... step -> %s OK!!! status = [%d]",msg,status);
	}
	else
	{
		sprintf(msg_print , ".......... step -> %s FAILED!!! status = [%d]",msg,status);
	}
	o_printf ("%s\n\n",msg_print );
	return status;
}




/*===========================================================================*/
XSTATUS XCtlgTool_Display_catalog_Items (_in_ XCATHANDLE cat_handle)
{

    XSTATUS stat = X_OK;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XULONG size = 0;
    XULONG i = 0;
    XTIME current_time = XTIME_NULL;
    XUCHAR time_str[40];
    XSTATUS handle_stat = X_ERROR; /*program handle status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

	time_str[0] = '\0'; /* clear time string */


	/*get time*/
    if (stat == X_OK)
        stat = TDATE_GetCurrent (&current_time);
    if (stat == X_OK) {
		stat = TYPE2STR_Xtime (current_time, time_str);
    }
    else {
        strcpy ((char*)time_str, "time unavaialble");
        stat = X_OK;
    }

    /*scan the catalog and display programs*/
    if (stat == X_OK)
        stat = XCATALOG_GetNumItems (cat_handle, &size);

    

    o_printf ("======Begin:CATALOG_SHORT_DISPLAY==handle:Catalog Test Tool,size:%d======", size);
    o_printf ("=======TIME:%s========\n", time_str);
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }
    if (stat == X_OK) 
	{
        for (i = 0;i < size;i++)
		{
            /*get program*/
            if (stat == X_OK)
			{
                handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
                stat = handle_stat;
            }
            /*display event*/
            if (stat == X_OK) 
			{
              stat = CtlgTool_ShortDisplayProg (cat_handle, prog_handle);
			}
           
            /*free program handle*/
            if (handle_stat == X_OK)
                handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);

            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;
        } /*if  for */
    } /*if get items*/

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

   
	o_printf("=======End:CATALOG_SHORT_DISPLAY==handle:Catalog Test Tool,size:%d======", size);
	o_printf("=======END:TIME :%s========\n", time_str);


    return X_OK;
}







/*===========================================================================*/
XSTATUS CtlgTool_ShortDisplayProg (XCATHANDLE cat_handle,
								   XPROGHANDLE prog_handle)
{

   
	XSTATUS stat = X_OK;						/*function status*/
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;	/*program id*/
    XUCHAR name [MW_MAX_EVENT_NAME];				/*name of program*/
    XBOOL is_init = XFALSE;						/*is program initilized*/
    XTIME time = XTIME_NULL;					/*program start time*/
    XDURATION duration = XDURATION_NULL;		/*program duration*/
    XEVENT_STATUS event_status = (XEVENT_STATUS)0; /*event status*/
    XUCHAR updates = (XUCHAR)0;						/*program updates*/
    char   *status_str;						/*event status str*/
    XUCHAR time_str [20];						/*time str*/
    XUCHAR reviewBuffer_str [8];				/*is live str*/
    XUCHAR hidden_str [8];						/*is live str*/
    XBOOKING_STRATEGY strategy = 0;				/*strategy*/
    XUCHAR file_name[XFILE_NAME_MAX_LEN];
    XPRIORITY	priority = 0;
	XLOCATOR_EVENT event_ref;
    XUCHAR event_ref_str [256];				/*event ref str*/
    XDATA data;
	XUCHAR Dest_str [8]="";
	XUCHAR record_state = E_RECORD_STATE_UNDEF;
	XBOOL is_cancelled = XFALSE;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
    XULONG signup_id = 0;
    XULONG ucrid = 0;
	//XPLANNER_VISIBILITY planner_visibility = E_XPLANNER_VISIBILITY_NONE;
	XULONG 	planner_flags = 0;
	XULONG booking_type = 0;
	XTIME time_int=XTIME_NULL;
    XUCHAR time_int_str [20];
	XDURATION duration_int=XDURATION_NULL;
    XTIME fed_time = XTIME_NULL;			/* FED */
    XUCHAR fed_time_str [20] = "";			/* FED str */
	XTIME med_time = XTIME_NULL;			/* MED */
    XUCHAR med_time_str [20] = "";			/* MED str */
    XTIME eed_time = XTIME_NULL;			/* EED */
    XUCHAR eed_time_str [20] = "";			/* EED str */
    XTIME exp_time = XTIME_NULL;			/* Expiry */
    XUCHAR exp_time_str [20] = "";			/* Expiry str */
	XTIME exp_pvod_time = XTIME_NULL;			/* PVOD Expiry */
	XUCHAR exp_pvod_time_str [20] = "";			/* PVOD Expiry str */
    XUSHORT	ca_data_length = 0;
    XBOOL purchase_packet_valid = XFALSE;
	XUSHORT signup_row = 0;
	XUCHAR planner_visibility_time_str [20] = "";			/* planner_visibility_time str */
	XTIME planner_visibility_time = XTIME_NULL;
	XULONG quota_id = 0;
	XCLIENT_ID client_id = 0;
	XCHAR client_name[XCLIENT_MAX_NAME_LEN] = "";
	XUSHORT parent_rating = 0;
	XULONG series_id;
    /*get id and event properties*/
    if (stat == X_OK)
	{
        stat = XCATALOG_GetProgramId (cat_handle,prog_handle, &prog_id);
	}
    if (stat == X_OK)
	{
		data.data=(XUCHAR*)&event_ref;
		data.length=sizeof(event_ref);

        stat = XCATALOG_GetPropData (cat_handle,prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &data);
	}
    /*get event ref string*/
    if (stat == X_OK) 
	{
		stat = TYPE2STR_XlocatorEvent( &event_ref, event_ref_str);
    }
    if (stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,	prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *) & event_status);
	}

    /*get time properties*/
    if (stat == X_OK) 
	{
        time.milli = 0;

        stat = XCATALOG_GetPropNumber (cat_handle,	prog_handle, E_XCATALOG_PROP_START_TIME, (XULONG *) & (time.time));

        if (stat == X_OK)
            stat = TYPE2STR_Xtime (time, time_str);
    } /*time*/

    /*if (stat == X_OK) {
        time_int.milli = 0;

        stat = XCATALOG_GetPropNumber (cat_handle,	prog_handle, E_XCATALOG_PROP_START_TIME_EXTENDED, (XULONG *) & (time_int.time));
    }*/
#ifdef RECORD_EXTENSIONS
    if (stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_START_TIME_EXTENSION,(XULONG*) & start_extension);
    }
    if (stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_END_TIME_EXTENSION, (XULONG*)& end_extension);
    }
#endif
	if (stat == X_OK)
	{
			stat = TYPE2STR_Xtime (time_int, time_int_str);
	}
    /*get name and description*/
    if (stat == X_OK) 
	{

        stat = XCATALOG_IsPropInitialized (cat_handle,prog_handle, E_XCATALOG_PROP_EVENT_NAME, &is_init);

        if ((stat == X_OK) && (is_init == XTRUE)) 
		{

            stat = XCATALOG_GetPropString (cat_handle,	prog_handle, E_XCATALOG_PROP_EVENT_NAME, name);
        }
        else
		{
            strcpy ((char*)name, "no name");
        }
    }

    /*get duration,duration real, reason&updates  property*/
    if (stat == X_OK)
	{
		/* not E_XCATALOG_PROP_DURATION_EXTENDED */
        stat = XCATALOG_GetPropNumber (cat_handle,prog_handle, E_XCATALOG_PROP_DURATION, (XULONG *) & duration);
	}
 	if (stat == X_OK)
	{
	  stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_CANCELLED, &is_cancelled);
	}

	/*event status*/
    if ((stat == X_OK) && (event_status != E_XEVENT_STAT_ILLEGAL)) 
	{

        status_str = TYPE2STR_XeventStatus( event_status );
    }
	else
	{
		if ((stat == X_OK) && (is_cancelled == XTRUE))
		{
			status_str = "CANCELLED";
		}
		else 
		{
			status_str = "no event status";
		}
	}
    if (stat == X_OK) 
	{
        stat = XCATALOG_GetPropNumber (cat_handle,prog_handle, E_XCATALOG_PROP_BOOKING_STRATEGY_TEMPORARY, (XULONG *) & strategy);
    }
    strcpy ((char*)reviewBuffer_str, "");
    strcpy ((char*)hidden_str, "[N/");
    strcat ((char*)hidden_str, "A]");
    
    if (stat == X_OK) 
	{
        strcpy ((char*)file_name, "file name");
	}
    if (stat == X_OK) 
	{

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_PRIORITY, (XULONG *) & priority);
	}

	strncpy((char *)Dest_str,"",8);

/* EXPIRY */
    if (stat == X_OK) 
	{
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXPIRATION_TIME, (XULONG *) & (exp_time.time));
    }
    if (stat == X_OK)
            TYPE2STR_Xtime (exp_time, exp_time_str);
/*PVOD EXPIRY*/
	if (stat == X_OK) 
	{
		stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_PVOD_EXPIRATION_TIME, (XULONG *) & (exp_pvod_time.time));
	}
	if (stat == X_OK)
	{
		TYPE2STR_Xtime (exp_pvod_time, exp_pvod_time_str);
	}
    if (stat == X_OK)
	{
            TYPE2STR_Xtime (fed_time, fed_time_str);
	}
    if (stat == X_OK)
	{
            TYPE2STR_Xtime (eed_time, eed_time_str);
	}
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,
				E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, (XULONG *) & ca_data_length);
	}
	if (stat == X_OK) 
	{
        stat = XCATALOG_GetPropBool (cat_handle,
			prog_handle, E_XCATALOG_PROP_PURCHASE_PACKET_VALID, &(purchase_packet_valid) );
    }
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, 
			prog_handle, E_XCATALOG_PROP_SERIES_ID, (XULONG *) &series_id);
	}
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG*)&history_state);
	}
	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_BOOKING_TYPE, &booking_type);
	}
	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_SIGNUP_HANDLE_ID, &signup_id);
	}
	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_SIGNUP_HANDLE_ROW, (XULONG*)&signup_row);
	}
	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_UCRID, &ucrid);
	}
	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);
	}
	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &planner_visibility_time.time);
	}
	if (stat == X_OK)
	{
		TYPE2STR_Xtime (planner_visibility_time,planner_visibility_time_str);

	}
	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_DISK_QUOTA_ID, &quota_id);
	}
	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_BOOKING_CLIENT_ID, &client_id);
	}
	if(stat == X_OK)
	{
		stat = XCLIENT_GetPropString(client_id,E_XCLIENT_PROP_NAME,
			(XUCHAR*)client_name);
	}
    /* rating */
    if (stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, 
            E_XCATALOG_PROP_RATING, (XULONG *) &parent_rating);

	}
    /*FOR QC*/
    /*Splitting in two lines because XDEBUG_TRACE1 supports only up to 10 parameters. */
	
	/*    THIS IS FOR THE FULL PRINTOUT */

	/*o_printf("\n\nQC : id : %d , event_ref:[%s] , %s [%s :%d] 0x%x,%s,%s,%s [0x%02x]\n",
					   prog_id , event_ref_str  , status_str, time_str, duration/MILI_PER_SEC, updates,
						name, reviewBuffer_str, hidden_str, strategy);
    o_printf("QC: [0x%x],  %s, event_status = %d, rec_state = %d, prog_handle:%d, %s\n",
					priority, file_name, event_status, record_state, prog_handle, Dest_str);
	o_printf("QC: ca_data_len[%d]. pp_valid[%d]. EED:[0x%x=%s], MED:[0x%x=%s], FED:[0x%x=%s], EXP:[0x%x=%s].\n",
			ca_data_length, purchase_packet_valid,
			eed_time.time, eed_time_str,
			med_time.time, med_time_str,
			fed_time.time, fed_time_str,
			exp_time.time, exp_time_str );
	o_printf("C* QC:book_type=0x%04x, signup: id=%d, row=%d, ucrid=%d , quota=%d,parent_rating= %d.\n",
        booking_type, signup_id, signup_row, ucrid,quota_id,parent_rating);

	o_printf("C* QC: planner_flags=0x%04x,planner_visibility_time=[%s], client=[%s],pvod_expiry_time=[%s].\n",
		 planner_flags,planner_visibility_time_str,client_name,exp_pvod_time_str);*/


	/*reduced print outs*/

	/*o_printf("\n\nQC: id : %d     name : %s\n", prog_id  , name);
    o_printf("QC: file_name= %s  , event_status= %d  , rec_state= %d  , prog_handle:%d, %s\n",
			  file_name, event_status, record_state, prog_handle, Dest_str);
	o_printf("QC: EED:[0x%x=%s], MED:[0x%x=%s], FED:[0x%x=%s], EXP:[0x%x=%s].\n",
			eed_time.time, eed_time_str,
			med_time.time, med_time_str,
			fed_time.time, fed_time_str,
			exp_time.time, exp_time_str );
	o_printf("QC:book_type=0x%04x,  id=%d, row=%d, ucrid=%d , quota=%d\n",
        booking_type,   ucrid,quota_id);*/

	/*realy reduced print outs*/
	o_printf("\nEvent->id : %d   name : %s    prog_handle : %d   %s [%s :%d]\n", prog_id  , name ,prog_handle,status_str, time_str, duration/MILI_PER_SEC);
    return stat;
}







/* Booking */



/*===========================================================================*/
//XSTATUS XAPP_CTLG_BookChildEvent ( _in_  XUSHORT        channel_key,
//                                 _in_  XTIME        * time,                                                                                                                                                                                    
//                                 _out_ XPROGHANDLE  * prog_handle) 
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- time
	  \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*{
	XSTATUS status ; 
	int dest ; 

	status = XAPP_GetDestination ( &dest ) ;

	return X_OK;
}*/

/*===========================================================================*/
//XSTATUS XAPP_CTLG_AddItemFromRB  ( _in_ XPROGHANDLE prog_handle ) 
/*!<
  \Description: 
  \Parameters:
      \- prog_handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
/*{
	XSTATUS			status ; 
	XCATHANDLE		cat_handle ;
	XPROGHANDLE		new_prog_handle ;

	status = XAPP_GetCatalog ( &cat_handle ) ; 

	status = XCATALOG_AddItemFromRB ( cat_handle , prog_handle, &new_prog_handle ) ;
	XAPP_Debug ( status, "XCATALOG_AddItemFromRB:  catalog handle [%d], program handle [%d]", cat_handle , prog_handle);

	return status ;
}*/



/*---------------------------------------------------------------------------*/
XSTATUS XCtlgTool_BookRecording (_out_  XPROGHANDLE	  * prog_handle)
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS		status ;
	XTIME		xtime ;
	XBOOL		is_hd = XFALSE;
	XBOOL		is_ppv = XFALSE;
	XBOOL		is_recording = XTRUE;

	TDATE_GetCurrent(&xtime);

	
	status = CtlgTool_BookItem ( 102 , &xtime , prog_handle , is_recording , is_hd , is_ppv) ;

	if (status == XSTATUS_OK)
	{
		status = XCtlgTool_FinishProcess ( *prog_handle, XTRUE /*do_commit*/) ;
		
	}
	return CtlgTool_Print_Status_Result(status,"XCtlgTool_BookRecording");
	
}


/*---------------------------------------------------------------------------*/
XSTATUS XCtlgTool_BookReminder (_out_  XPROGHANDLE	  * prog_handle)
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS		status ;
	XTIME		xtime ;
	XBOOL		is_hd = XFALSE;
	XBOOL		is_ppv = XFALSE;
	XBOOL		is_recording = XFALSE;

	TDATE_GetCurrent(&xtime);

	
	status = CtlgTool_BookItem ( 102 , &xtime , prog_handle , is_recording , is_hd , is_ppv) ;

	if (status == XSTATUS_OK)
	{
		status = XCtlgTool_FinishProcess ( *prog_handle, XTRUE /*do_commit*/) ;
		
	}
	return CtlgTool_Print_Status_Result(status,"XCtlgTool_BookReminder");
	
}

/*---------------------------------------------------------------------------*/
XSTATUS XCtlgTool_BookRecordingPPV (_out_  XPROGHANDLE	  * prog_handle)
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS		status ;
	XTIME		xtime ;
	XBOOL		is_hd = XFALSE;
	XBOOL		is_ppv = XTRUE;
	XBOOL		is_recording = XTRUE;

	TDATE_GetCurrent(&xtime);

	
	status = CtlgTool_BookItem ( 102 , &xtime , prog_handle , is_recording , is_hd , is_ppv) ;

	if (status == XSTATUS_OK)
	{
		status = XCtlgTool_FinishProcess ( *prog_handle, XTRUE /*do_commit*/) ;
		
	}
	return CtlgTool_Print_Status_Result(status,"XCtlgTool_BookRecordingPPV");
	
}


/*===========================================================================*/
XSTATUS CtlgTool_BookItem ( _in_  XUSHORT		channel_key ,                               
							_in_  XTIME        *time ,                                
							_out_ XPROGHANDLE  *prog_handle , 
							_in_  XBOOL			is_recording ,
							_in_  XBOOL			is_hd,
							_in_  XBOOL			is_ppv)
/*!<
  \Description: recording indicates if this booking is for recording or reminder
				without calling XCATALOG_FinishProcess.
				It is the caller responsibility to call XCATALOG_FinishProcess!!
  \Parameters:
      \in channel_key
	  \in time	     - Time between the recording start time and end time
	  \in is_recording
	  \in is_hd
	  \in is_ppv
	  \out prog_handle
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status;	
	XLOCATOR_EVENT		event;
	MW_EVENT_REF		event_ref;	
	XBOOKING_STRATEGY   strategy ;
	XUCHAR				event_name [MW_MAX_EVENT_NAME];				/*name of program*/

	if (FrstLtr == 'A')
		FrstLtr='Z';
	FrstLtr--;
	if ( is_recording )
	{
		strategy = F_XBOOKING_STRATEGY_RECORD ;
		sprintf(event_name , "%c RECORD",FrstLtr);
	}
	else
	{
		strategy  = F_XBOOKING_STRATEGY_REMIND ;
		sprintf(event_name , "%c REMIND",FrstLtr);
	}
	
	event_ref.service_ref.flags = XLOCATOR_TYPE_UNSPECIFIED;
	event_ref.service_ref.channel_key = 100;
	event_ref.service_ref.svl_id = 2;
	event_ref.event_id = 11;


	status = XMW_LOCATOR_EVENT_Make ( XTRUE, event_ref,&event ) ;
	
   
    if (status == XSTATUS_OK)
	{
		status = XCATALOG_AddItem ( CtlgTool_cat_handle, prog_handle, &event, time, /*duration in ms*/10000, strategy);
	}
	if (status == XSTATUS_OK)
	{
		status = XCATALOG_SetPropString (CtlgTool_cat_handle, *prog_handle , E_XCATALOG_PROP_EVENT_NAME ,event_name);
	}
	if (status == XSTATUS_OK)
	{
		status = XCATALOG_SetPropString (CtlgTool_cat_handle, *prog_handle , E_XCATALOG_PROP_CHANNEL_NAME ,"dummy channel");
	}
	if (status == XSTATUS_OK)
	{
		status = XCATALOG_SetPropBool (CtlgTool_cat_handle, *prog_handle , E_XCATALOG_PROP_IPPV, XFALSE);
	}
	if (status == XSTATUS_OK)
	{
		status = XCATALOG_SetPropNumber ( CtlgTool_cat_handle, *prog_handle ,E_XCATALOG_PROP_PRIORITY,5);
	}
	if (status == XSTATUS_OK)
	{
	
		if (is_hd)
		{
			status = XCATALOG_SetPropNumber ( CtlgTool_cat_handle, *prog_handle ,E_XCATALOG_PROP_STREAM_DEFINITION_TYPE,XSTREAM_DEFINITION_TYPE_VIDEO_HD);
		}
		else
		{
			status = XCATALOG_SetPropNumber ( CtlgTool_cat_handle, *prog_handle ,E_XCATALOG_PROP_STREAM_DEFINITION_TYPE,XSTREAM_DEFINITION_TYPE_VIDEO_SD);
		}
	}


	return status;
}


/*===========================================================================*/

XSTATUS XCtlgTool_BookManual (_out_ XPROGHANDLE        * prog_handle,
										_out_ XLOCATOR_EVENT	 * xloc)
{


	XSTATUS				  status;
	XUSHORT               channel_key = 100;
    XTIME                 time;                
    XBOOKING_STRATEGY     strategy = F_XBOOKING_STRATEGY_RECORD;
    XRECORD_MAN_FREQUENCY frequency = E_XRECORD_MAN_FREQUENCY_ONCE;                                                                                                                                                                                                                  
	XDURATION			   duration = 100000; 

	
	time.time = 0;
	time.milli = 0;

	status = CtlgTool_BookManual (channel_key,time,strategy,frequency,duration, prog_handle ,xloc) ;
	/*need to add here check for finish_status value*/
	if (status == XSTATUS_OK)
	{
		status = XCtlgTool_FinishProcess ( *prog_handle, XTRUE /*do_commit*/) ;
	}
	return CtlgTool_Print_Status_Result(status,"XCtlgTool_BookManual");
    
}
		
/*===========================================================================*/
XSTATUS CtlgTool_BookManual ( _in_  XUSHORT               channel_key,
                               _in_  XTIME                 time,                             
                               _in_  XBOOKING_STRATEGY     strategy,
                               _in_  XRECORD_MAN_FREQUENCY frequency,                                                                                                                                                                                                                  
							   _in_  XDURATION			   duration, 
                               _out_ XPROGHANDLE         * prog_handle,
							   _out_ XLOCATOR_EVENT		 * xloc )
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- time
	  \- strategy
	  \- frequency
	  \- duration
	  \- prog handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{

	XSTATUS			status =0; 
	MW_EVENT_REF	event_ref ; 
	XUCHAR			service_name [MW_MAX_EVENT_NAME] ;
	XTIME			time;
	XUCHAR			event_name [MW_MAX_EVENT_NAME] ;


	TDATE_GetCurrent(&time);
	
	event_ref.service_ref.channel_key = channel_key;
    event_ref.service_ref.svl_id      = 2;
	event_ref.service_ref.flags		  = 0;
	event_ref.event_id                = 0;
    
	if (status == XSTATUS_OK)
	{
		status = XMW_LOCATOR_EVENT_Make ( XFALSE, event_ref,xloc ) ;
	}
	
	if (status == XSTATUS_OK)
	{
		status = XCATALOG_AddManualItem ( CtlgTool_cat_handle, prog_handle , xloc, &time, duration, strategy, frequency ) ;
	}
	
	/* get the service name */
	strcpy((char*)service_name,"TOOL");
	
	/* set the properties */
	if (status == XSTATUS_OK)
	{
		status = XCATALOG_SetPropString ( CtlgTool_cat_handle, *prog_handle , E_XCATALOG_PROP_CHANNEL_NAME , service_name ) ;
	}
	
	if (FrstLtr == 'A')
		FrstLtr='Z';
	sprintf(event_name , "%c MANUAL",FrstLtr);
	FrstLtr--;
	if (status == XSTATUS_OK)
	{
		status = XCATALOG_SetPropString (CtlgTool_cat_handle, *prog_handle , E_XCATALOG_PROP_EVENT_NAME ,event_name);
	}
	if (status == XSTATUS_OK)
	{
		status = XCATALOG_SetPropNumber ( CtlgTool_cat_handle, *prog_handle ,E_XCATALOG_PROP_FLAGS,0);
	}
    if (status == XSTATUS_OK)
	{
		status = XCATALOG_SetPropBool ( CtlgTool_cat_handle, *prog_handle , E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, XTRUE);
	}		     
	if (status == XSTATUS_OK)
	{
		status = XCATALOG_SetPropBool (CtlgTool_cat_handle, *prog_handle , E_XCATALOG_PROP_RADIO_SERVICE, XFALSE);
	}
	
	return X_OK;
}







/*===========================================================================*/
XSTATUS XCtlgTool_BookPVOD (_out_ XPROGHANDLE  * prog_handle ) 
/*!<
  \Description: 
  \Parameters:
      \- channel_key
	  \- time
	  \- prog handle            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status;	
	XLOCATOR_EVENT		event;
	MW_EVENT_REF		event_ref;	
	XTIME				m_time;
	XBOOKING_STRATEGY   strategy ;
	XTIME               mw_current;
	XTIME				current, win_expiration_time,expiration_time;
	XUCHAR			event_name [MW_MAX_EVENT_NAME] ;
    XTIME        * time;


	 
	if (FrstLtr == 'A')
		FrstLtr='Z';
	FrstLtr--;
	sprintf(event_name , "%c RECORD_PVOD",FrstLtr);
	
	
	event_ref.service_ref.flags = XLOCATOR_TYPE_UNSPECIFIED;
	event_ref.service_ref.channel_key = 100;
	event_ref.service_ref.svl_id = 2;
	event_ref.event_id = 11;


	strategy = F_XBOOKING_STRATEGY_RECORD ;
	

	

	TDATE_GetCurrent(&m_time);
	TDATE_GetCurrent(&time);

	  
	status = XMW_LOCATOR_EVENT_Make ( XTRUE, event_ref,&event ) ;	
    
	status = XCATALOG_AddItem ( CtlgTool_cat_handle, prog_handle, &event, time, 100000, strategy);
	
	/* set the event name*/
	status = XCATALOG_SetPropString ( CtlgTool_cat_handle, *prog_handle , E_XCATALOG_PROP_EVENT_NAME , event_name ) ;

	/* set the service name*/
	status = XCATALOG_SetPropString ( CtlgTool_cat_handle, *prog_handle , E_XCATALOG_PROP_CHANNEL_NAME , "PVOD" ) ;

	status = XCATALOG_SetPropBool (CtlgTool_cat_handle, *prog_handle , E_XCATALOG_PROP_IPPV, XFALSE);
    
	//status = XCATALOG_SetPropNumber ( CtlgTool_cat_handle, *prog_handle ,E_XCATALOG_PROP_PRIORITY, 0x70000000);
	
	//status = XCATALOG_SetPropNumber ( CtlgTool_cat_handle, *prog_handle ,E_XCATALOG_PROP_BOOKING_CLIENT_ID,1);
	
	
	/* xpush related properties */
	
	
	
	TDATE_GetCurrent(&mw_current);
	
	current.milli = mw_current.milli;
	current.time  = mw_current.time;

	//status = XCATALOG_SetPropNumber (CtlgTool_cat_handle,*prog_handle,E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME,current.time);

	//status = XCATALOG_SetPropNumber (CtlgTool_cat_handle,*prog_handle,E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME,time.time);
	
	//status = XCATALOG_SetPropNumber (CtlgTool_cat_handle,*prog_handle,E_XCATALOG_PROP_PVOD_EXPIRATION_TIME,time.time);
	
	status = XCATALOG_SetPropNumber (CtlgTool_cat_handle,*prog_handle,E_XCATALOG_PROP_PLANNER_FLAGS,(XULONG) 0);

	status = XCATALOG_SetPropNumber (CtlgTool_cat_handle,*prog_handle,E_XCATALOG_PROP_BOOKING_TYPE,F_XBOOKING_TYPE_PUSH);
	
	status = XCATALOG_SetPropBool (CtlgTool_cat_handle, *prog_handle , E_XCATALOG_PROP_KEEP, XFALSE);
	
	status = XCATALOG_SetPropNumber (CtlgTool_cat_handle,*prog_handle,E_XCATALOG_PROP_DISK_QUOTA_ID,XQUOTA_ID_NETWORK);
	
	status = XCATALOG_SetPropNumber (CtlgTool_cat_handle,*prog_handle,E_XCATALOG_PROP_XPUSH_BITS,0);
	
	status = XCATALOG_SetPropNumber (CtlgTool_cat_handle,*prog_handle,E_XCATALOG_PROP_IS_ENABLE_GT_USE,XFALSE);

	status = XCATALOG_SetPropBool (CtlgTool_cat_handle, *prog_handle , E_XCATALOG_PROP_IS_ENABLE_GT_USE, XFALSE);

	status = XCATALOG_SetPropBool (CtlgTool_cat_handle, *prog_handle , E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE, XFALSE);

	status = XCATALOG_SetPropBool (CtlgTool_cat_handle, *prog_handle , E_XCATALOG_PROP_IS_RECORD_LED_ON, XFALSE);
	

	return CtlgTool_Print_Status_Result(status,"XCtlgTool_BookPVOD");
}


	  




