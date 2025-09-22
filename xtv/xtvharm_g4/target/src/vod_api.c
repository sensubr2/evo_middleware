 // #define XDEBUG_LEVEL_FATAL_ENABLE
// #define XDEBUG_LEVEL_ERROR_ENABLE
// #define XDEBUG_LEVEL_WARNING_ENABLE
// #define XDEBUG_LEVEL_CAUTION_ENABLE
// #define XDEBUG_LEVEL_MILESTONE_ENABLE
// #define XDEBUG_LEVEL_LOW_REPORT_ENABLE
// #define XDEBUG_LEVEL_HIGH_REPORT_ENABLE
// #define XDEBUG_LEVEL_ALL_OLD_ENABLE
// #define XDEBUG_LEVEL_MSG_ENABLE
// #define XDEBUG_LEVEL_API_ENABLE
// #define XDEBUG_LEVEL_EVN_ENABLE

#include <stdio.h>
#include <string.h>
#include "vod_api.h"
#include "ca_api.h"
#include "priorities.h"
#include "fsbastests.h"
#include "xdebug_ng.h"
#include "xhdebug.h"
#include "ms_pdl.h"
XDEBUG_DEFINE_FILE("vod_api.c", HARM)

#define PDL_TEST_TASK_SIZE		0x4000 /*6000 *(HARM_TASK_STACK_SIZE/3)*/
#define TASK_QUEUE_LENGTH		0x10
unsigned long				PdlTestTaskHandleVod;
XI64     bytes_from_start;
static char path_and_file_with_extension[50];
static void* User_data;
static char gDest_file[50];
static unsigned long gNotifyBytesProgressed;
static int staticInt=0;
void TEMP_TASK(void);
XSTATUS Vod_Task(void);
typedef enum X1061_MONITOR_NFY_
{
    /**
     * Posted as a result of a successful callback registration for monitoring.
     */
    E_X1061_MONITOR_REGISTERED_NFY,
    /**
     *
     * Posted as a result of a successful callback unregistration.
     */
    E_X1061_MONITOR_UNREGISTERED_NFY,
    
    /**
     * Posted when the download begins.
     * applicable only for X1061_MonitorNotification_cb after registration
     */
    E_X1061_MONITOR_IP_DOWNLOAD_STARTED_NFY,
    
    /**
     * Posted when the download stopped.
     * applicable only for X1061_MonitorNotification_cb after registration
     */
    E_X1061_MONITOR_IP_DOWNLOAD_STOPPED_NFY,
    
    /**
     * Posted when the requesting progress monitoring.
     * applicable only for X1061_ProgressMonitorNotification_cb after registration
     */
    E_X1061_MONITOR_IP_DOWNLOAD_PROGRESS_NFY

} X1061_MONITOR_NFY ;


typedef void ( * X1061_MonitorNotification_cb )(
                                                    _in_ const char *ksz_path_and_file_with_extension,
                                                    _in_ X1061_MONITOR_NFY monitor_notification,                                                    
                                                    _in_ XI64* curr_byte_count,
													_in_ void* user_data) ; 



static X1061_MonitorNotification_cb MonitorNotification_cb;

PUBFUNC XSTATUS X1061_MonitorRegister(
				_in_ X1061_MonitorNotification_cb monitor_notification_cb,
				_in_ const char *ksz_path_and_file_with_extension,
				_in_ unsigned long min_progress_duration_msecs,
				_in_ unsigned long max_progress_duration_msecs,
				_in_ unsigned long progress_byte_threshold,
				_in_ void * user_data
				) ;
PUBFUNC XSTATUS X1061_MonitorUnregister(_in_ X1061_MonitorNotification_cb monitor_notification_cb,
											_in_ const char *ksz_path_and_file_with_extension);				

void STOPPING_DL(void);
void Vod_ID_setFileName(char *dest_file);

//typedef void (*MSNFY_MonitorEvent)(XCONNECTION          xcon,
//				   XULONG               monitorId1,
//				   MS_STATUS            status,
//				   const MS_ITEM_EVENT *p_event);

//void Monitor_Nty(XCONNECTION          xcon,
//				   XULONG               monitorId,
//				   MS_STATUS            status,
//				   const MS_ITEM_EVENT *p_event)
//{
//	static counter=0;
//	int msg;
//	
//	XDEBUG_DEFINE_FUNC(Monitor_Nty);	
//	XDEBUG_HIGH_REPORT_0(0u,"msg=5");	
//	msg=5;
//	bytes_from_start=p_event->data.byte_progress.bytes_from_start;
//	X_NDS_OS_Send_MessageEx(PdlTestTaskHandle,(void *) &msg,sizeof(int));
//}

void TEMP_TASK(void)
{   
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XULONG          sizeLow1;
	XTVFSSTATUS fs;
	XTVFSFileStatus info;
	int msg;
	int delay;
	
	delay = X_NDS_OS_Time_Tick_Per_Sec();
	XDEBUG_DEFINE_FUNC(TEMP_TASK);
	gNotifyBytesProgressed = 24064;
	XDEBUG_MILESTONE_0(0u,"TEMP_TASK started");
	while(1)
	{	
		X_NDS_OS_Get_MessageEx(PdlTestTaskHandleVod,(void*)&msg,sizeof(int));
		XDEBUG_HIGH_REPORT_1(0u,"msg = %d",msg);
		switch(msg)
		{
			case 1:		
				XDEBUG_HIGH_REPORT_1(0u,"msg1 = %d",msg);
				X_NDS_OS_Time_Delay (20);
				//IMPEXP_VERIFIER_SessionStatusNotify(/*   session_context_handle*/1, /*unsigned int  status*/0, /*void* client_info*/0);
				break;
			case 2:		
				XDEBUG_HIGH_REPORT_1(0u,"msg2 = %d",msg);
				//X_NDS_OS_Time_Delay (1*delay);
				fs=XTVFS_stat(path_and_file_with_extension, &info);	
				XI64GetLong(&info.st_size, &sizeHigh, &sizeLow);
				XDEBUG_HIGH_REPORT_3(0u,"path_and_file_with_extension = %s gDest_file=%s info.st_size=%lu",path_and_file_with_extension,gDest_file,sizeLow);
				(MonitorNotification_cb)(path_and_file_with_extension,E_X1061_MONITOR_REGISTERED_NFY,&info.st_size,User_data);

				break;
			case 3:
				fs=XTVFS_stat(path_and_file_with_extension, &info);					
				XI64GetLong(&info.st_size, &sizeHigh, &sizeLow);
				XDEBUG_HIGH_REPORT_2(0u,"E_X1061_MONITOR_UNREGISTERED_NFY file=%s  size=%lu",path_and_file_with_extension,sizeLow);				
				(MonitorNotification_cb)(path_and_file_with_extension,E_X1061_MONITOR_UNREGISTERED_NFY,&info.st_size,User_data);
				strcpy(path_and_file_with_extension,"EEE");
				
				break;			
			case 5:
			
				if(!(strcmp(path_and_file_with_extension,gDest_file)))
				{  
					if(!staticInt)
					{
						staticInt++;
						XI64GetLong(&bytes_from_start, &sizeHigh, &sizeLow);
						XDEBUG_HIGH_REPORT_2(0u,"E_X1061_MONITOR_IP_DOWNLOAD_STARTED_NFY file=%s  size=%lu",gDest_file,sizeLow);
						(MonitorNotification_cb)(path_and_file_with_extension,E_X1061_MONITOR_IP_DOWNLOAD_STARTED_NFY,&bytes_from_start,User_data);
						break;
					}
					XDEBUG_HIGH_REPORT_2(0u," path_and_file_with_extension=%s  gDest_file=%s",path_and_file_with_extension,gDest_file);
					(MonitorNotification_cb)(path_and_file_with_extension,E_X1061_MONITOR_IP_DOWNLOAD_PROGRESS_NFY,&bytes_from_start,User_data);				
					fs=XTVFS_stat(path_and_file_with_extension, &info);	
					XI64GetLong(&info.st_size, &sizeHigh, &sizeLow);
					XI64GetLong(&bytes_from_start, &sizeHigh, &sizeLow1);
					XDEBUG_HIGH_REPORT_2(0u,"XTVFS SIZE info.st_size=%lu MS SIZE bytes_from_start=%lu",sizeLow,sizeLow1);
				}				
				break;			
			case 8:
				
				if(!(strcmp(path_and_file_with_extension,gDest_file)))
				{		
					staticInt=0;
					fs=XTVFS_stat(path_and_file_with_extension, &info);					
					(MonitorNotification_cb)(path_and_file_with_extension,E_X1061_MONITOR_IP_DOWNLOAD_STOPPED_NFY,&info.st_size,User_data);
					//strcpy(gDest_file,"FFF");
					XI64GetLong(&info.st_size, &sizeHigh, &sizeLow);
					XDEBUG_HIGH_REPORT_1(0u,"!!E_X1061_MONITOR_IP_DOWNLOAD_STOPPED_NFY  info.st_size=%lu  ",sizeLow);										
				}	
				strcpy((char *)gDest_file,"FFF");
				break;

		}
	
	}
}

int NDS_IPTV_CloseSessionContext(unsigned long session_context_handle)
{
	return 0;
}
int NDS_IPTV_StopSession(unsigned long session_context_handle)
{
	return 0;
}
void NDS_IPTV_SessionStatusNotify(unsigned long	session_context_handle,
								  unsigned int	status,
								  void			*client_info)
{
	
	return ;
}
int NDS_IPTV_StartSession(unsigned char *application_id_descriptor,
						  unsigned long x_connection,
						  unsigned long session_context_handle,
						  unsigned char *session_id_descriptor,
						  unsigned char	*session_specific_descriptors,
						  unsigned int	session_specific_descriptors_length,
						  void			*client_info)
{
	int msg=1;
	X_NDS_OS_Send_MessageEx(PdlTestTaskHandleVod,(void *) &msg,sizeof(int));
	return 0;
}
int NDS_IPTV_CreateCaSessionToken(unsigned char	*application_id_descriptor,
								  unsigned char	*session_id_descriptor,
								  unsigned char	*input_descriptors,
								  unsigned int	input_descriptors_length,
								  unsigned char	*output_descriptors,
								  unsigned int	*output_descriptors_length)
{
	return 0;
}
int NDS_IPTV_SetContextParams(unsigned long			session_context_handle,
							  unsigned int			type,
							  NOTIFY_FUNCTION_TABLE *notify_function_table)
{
	return 0;
}
XSTATUS Vod_Task(void)
{
	XDEBUG_DEFINE_FUNC(Vod_Task);
	XDEBUG_HIGH_REPORT_0(0u,"hello world");
	if (X_NDS_OS_CreateProcess("PDL_TEMP_TASK",
	   						(X_NDS_OS_MAIN_FUNCTION*)TEMP_TASK,
							 XTVHARMONIZER_PRIORITY_12,
							 PDL_TEST_TASK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(int),
                             &PdlTestTaskHandleVod) != X_NDS_OS_STATUS_OK)

	{
		return XSTATUS_ERROR;
	}
    XDEBUG_HIGH_REPORT_0(0u,"hello world2");
	return XSTATUS_OK;
}
int NDS_IPTV_OpenSessionContext(unsigned long* session_context_handle)
{
	
	*session_context_handle=1;
	return 0;
}
int NDS_IPTV_SetSessionConfig(unsigned char	*application_id_descriptor,
							  unsigned char	*session_id_descriptor,
							  unsigned char	*session_specific_descriptors,
							  unsigned int	session_specific_descriptors_length,
							  unsigned int	action)
{
	return 0;
}
#ifndef INC_VERIFIER
int METACA_ExtendedControlFunction (unsigned long			context_handle, 
								       unsigned long			request_type,
								       void						*request_params,
								       NDS_ULONG				request_params_length,
								       unsigned char			*additional_descriptors,
								       unsigned long			additional_descriptors_length)
{
	return 0;
}
#endif
PUBFUNC XSTATUS X1061_MonitorRegister(
				_in_ X1061_MonitorNotification_cb monitor_notification_cb,
				_in_ const char *ksz_path_and_file_with_extension,
				_in_ unsigned long min_progress_duration_msecs,
				_in_ unsigned long max_progress_duration_msecs,
				_in_ unsigned long progress_byte_threshold,
				_in_ void * user_data
				) 		

{
	int msg=2;
	
	XDEBUG_DEFINE_FUNC(X1061_MonitorRegister);
	XDEBUG_HIGH_REPORT_4(0u,"ksz_path_and_file_with_extension=%s min_progress_duration_msecs=%lu max_progress_duration_msecs=%lu progress_byte_threshold=%lu ",
		ksz_path_and_file_with_extension,
		min_progress_duration_msecs,
		max_progress_duration_msecs,
		progress_byte_threshold/*,user_data*/);
	
	strcpy(path_and_file_with_extension,ksz_path_and_file_with_extension);

	//monitorRequest.min_time_between_notifications=min_progress_duration_msecs;
	//monitorRequest.max_time_between_notifications=max_progress_duration_msecs;	
	//gNotifyBytesProgressed=progress_byte_threshold;
	//(unsigned long)monitorRequest.data.notify_bytes_progressed=progress_byte_threshold;

	MonitorNotification_cb=monitor_notification_cb;
//	memcpy(User_data,user_data,sizeof(user_data));
	User_data=user_data;
	X_NDS_OS_Send_MessageEx(PdlTestTaskHandleVod,(void *) &msg,sizeof(int));
	return  0;
}
PUBFUNC XSTATUS X1061_MonitorUnregister(_in_ X1061_MonitorNotification_cb monitor_notification_cb,
											_in_ const char *ksz_path_and_file_with_extension) 
/* @brief Cancel a registered callback  *
 * @param[in] monitor_notification_cb notification callback.  *
 * @param[in] ksz_path_and_file_with_extension full NULL terminated string contained the path and file name. 
 * @return XSTATUS The result of cancelling the registration.
 * @ Upon successfull unregistration E_X1061_MONITOR_UNREGISTERED_NFY will be send
 \*---------------------------------------------------------------------------*/
{
	int msg=3;
	XDEBUG_DEFINE_FUNC(X1061_MonitorUnregister);
	XDEBUG_HIGH_REPORT_0(0u,"Unregister called");
	X_NDS_OS_Send_MessageEx(PdlTestTaskHandleVod,(void *) &msg,sizeof(int));
	//strcpy(path_and_file_with_extension,"EEE");
	return 0;
}

void STOPPING_DL(void)
{
	int msg=8;
	XDEBUG_DEFINE_FUNC(STOPPING_DL);
	/*if(!(strcmp(path_and_file_with_extension,gDest_file)))
	{	*/
		XDEBUG_HIGH_REPORT_0(0u,"STOPPING ");
		X_NDS_OS_Send_MessageEx(PdlTestTaskHandleVod,(void *) &msg,sizeof(int));
	/*}
	else
	{
		XDEBUG_HIGH_REPORT_0(0u,"STOPPING NOT EQUAL");
		strcpy(gDest_file,"FFF");
	}*/

	
}
void Vod_ID_setFileName(char *dest_file)
{
	strcpy((char *)gDest_file,dest_file);
}
