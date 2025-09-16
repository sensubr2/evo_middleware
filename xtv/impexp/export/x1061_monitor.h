/********************************************************************
 *	(C) NDS Technologies Israel, Ltd., 2000
 *	All rights reserved
 *
 *	Project:		XTV
 *	Module:			X1061 interface
 *
 * (C)Copyright 2009 NDS Ltd - All Rights Reserved.
 */

#ifndef X1061_MONITOR_H_
#define X1061_MONITOR_H_

/**
 * @file
 */


#include "xtvtypes.h"

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */


/**
 * @brief Enumeration of different notifications send through 
 *        X1061_MonitorNotification_cb 
 *        Note: non-PDL files will only get REGISTERED and UNREGISTERED notifications.
 */
typedef enum X1061_MONITOR_NFY_
{
    /**
     * Posted as a result of a successful callback registration for monitoring.
     */
    E_X1061_MONITOR_REGISTERED_NFY,
    /**
    /**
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


/*********************************************************************************/
/*                                progress monitoring                            */
/*********************************************************************************/

/**
 * @brief Notification function callback prototype.
 *
 * This function is called by IMPEX to notify a monitor event.
 * The function is been registered by X1061_MonitorRegister()
 *
 * @param[in] ksz_path_and_file_with_extension full NULL terminated string 
 *                              contained the path and file name. 
 *
 * @param[in] monitor_notification The notification being posted.
 *
 * @param[in] curr_byte_count Current file size
 *                            Will be sent with all notifications, 0 if no such file exists.     	
 *
*  @param[in] user_data Value passed on the callback registration
 */
typedef void ( * X1061_MonitorNotification_cb )(
                                                    _in_ const char *ksz_path_and_file_with_extension,
                                                    _in_ X1061_MONITOR_NFY monitor_notification,                                                    
                                                    _in_ XI64* curr_byte_count,
													_in_ void* user_data) ;                                                  

/**
 * @brief Register a callback to call for file monitoring
 *
 * @return XSTATUS The result of registering for monitoring.
 *  
 * @ Upon successfull registration E_X1061_MONITOR_REGISTERED_NFY will be send
 *
 * @param[in] monitor_notification_cb notification callback. 
 *
 * @param[in] ksz_path_and_file_with_extension full NULL terminated string 
 *                              contained the path and file name. 
 *  
 * @param[in] min_progress_duration_msecs Min time in milliseconds between progress notifications,
 *											to avoid overloading system
 *
 * @param[in] max_progress_duration_msecs Max duration in milliseconds between notifications,
 *											so that notifications are sent even when there is no progress
 *
 * @param[in] progress_byte_threshold Default threshold to send progress notifications 
 	byte-threshold - must be > 0 (otherwise, monitoring is not started).
	min/max duration - can be 0 - to be ignored.
	min/max has a higher strength than the byte-threshold, meaning - 
	if according to the required-duration a notification should be sent/not-sent - 
	it will be sent/not-sent even if the number of bytes is lower/higher than the byte-threshold.
 *
 * @param[in] user_data  Value to be passed back in the callback 
 */
extern XSTATUS X1061_MonitorRegister(
		    _in_ X1061_MonitorNotification_cb monitor_notification_cb,
			_in_ const char *ksz_path_and_file_with_extension,
            _in_ unsigned long min_progress_duration_msecs,
			_in_ unsigned long max_progress_duration_msecs,
			_in_ unsigned long progress_byte_threshold,
			_in_ void * user_data
			) ;


/**
 * @brief Cancel a registered callback 
 *
 * @param[in] monitor_notification_cb notification callback. 
 *
 * @param[in] ksz_path_and_file_with_extension full NULL terminated string 
 *                              contained the path and file name. 
 *
 * @return XSTATUS The result of cancelling the registration.
 *  
 * @ Upon successfull unregistration E_X1061_MONITOR_UNREGISTERED_NFY will be send
 */
extern XSTATUS X1061_MonitorUnregister(
                                _in_ X1061_MonitorNotification_cb monitor_notification_cb,
								_in_ const char *ksz_path_and_file_with_extension) ;



#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* X1061_MONITOR_H_ */

