/******************************************************************************
 * LabRat Input File
 ******************************************************************************/
#ifndef _XTV_LABRAT_SIMULATORS_AND_STUBS_H_
#define _XTV_LABRAT_SIMULATORS_AND_STUBS_H_
/*
 * INCLUDES
 */
/* Include files for knowing enums used in catalog entry struct */

#include "XtvTypes.h"
#include "xtv1_037.h"
#include "xtvser_common.h"
#include "ms.h"
#include "ms_pdl.h"
//#include "flm.h"
#include "opentv_http.h"
#include "ctm_listener.h"
/*
 * DEFINES
 */
 /*
 * STRUCTURES + UNIONS + TYPEDEFS
 */


/*
 * FUNCTIONS
 */
/************************************************************************/
/* RCM functionality that's too much for LabRat to handle				*/
/************************************************************************/


/**
@brief XTV Initializations (e.g. XDEBUG)
@return XSTATUS 
*/
PUBFUNC XSTATUS CTMSTUB_XTV_Init(void);

/**
@brief terminates the timers (e.g. XDEBUG)
@return XSTATUS 
*/
PUBFUNC XSTATUS CTMSTUB_XTV_Term(void);
/**
@brief Set system clock in minutes
@param[in] current_time_in_min Time to set
@return XSTATUS 
*/
PUBFUNC XSTATUS CTMSTUB_TIME_SetClock(XULONG current_time_in_sec);
/**
@brief Default behavior is that assertions are enabled.
After calling this function assertions are enabled.
If assertions are already enabled then calling this function has no effect.
@return XSTATUS 
*/
PUBFUNC XSTATUS CTMSTUB_XDEBUG_EnableAssert(void);


/**
@brief Default behavior is that assertions are enabled.
After calling this function assertions are disabled.
If assertions are already disabled then calling this function has no effect.
@return XSTATUS 
*/
PUBFUNC XSTATUS CTMSTUB_XDEBUG_DisableAssert(void);


/*!  @brief Invokes a given CB with a notification that item has reached a new state. 

@param[in]  func The notification CB
@param[in]  xcon :The xconnection that defines this item
@param[in]  newState :The new state of the item. See enumeration of states above.
@param[in]  error_state_status :If the newState is the error state, the status
contains the error code.
*/
PUBFUNC XSTATUS CTMSTUB_MSNFY_STATE(MSNFY_State		   func,
									XCONNECTION	       xcon,
									MS_STATUS	       error_state_status,
									MS_ITEM_STATE      newState);


/*!  @brief Invokes a given CB with a notification that the item has reached 
End of File or Beginning of File.

@param[in]  func Notification CB
@param[in]  xcon :The xconnection that defines this item
@param[in]  isEof :XTRUE - if reached EOF, means virtual EOF if such exists
XFALSE- if reached BOF, means virtual BOF if such exists
*/
PUBFUNC XSTATUS CTMSTUB_MSNFY_EOF(MSNFY_EOF			   func,
								  XCONNECTION	       xcon,
								  XBOOL				   isEof);


/*!  @brief Invokes a given CB with a notification on an extended info 

@param[in]  func Notification CB
@param[in]  xcon :The xconnection that defines this item
@param[in]  status :MS_STATUS_OK if info exists
@param[in]  p_info : info
*/
PUBFUNC XSTATUS CTMSTUB_MSNFY_INFO(MSNFY_PDL_ItemInfo		func,
								   XCONNECTION				xcon,
								   MS_STATUS				status,
								   const MS_PDL_ITEM_INFO	*p_info);

/*!  @brief Invokes a given CB with a progress notification

@param[in]  func Notification CB
@param[in]  xcon :The xconnection that defines this item
@param[in]  monitorId :The specific monitor-id within the item, which this notification belongs to
@param[in]  status :The status of the transfer
@param[in]  p_event :The progress data
@return XSTATUS 
*/
PUBFUNC XSTATUS CTMSTUB_MSNFY_PROGRESS(	MSNFY_MonitorEvent	func,
									   XCONNECTION xcon, XULONG monitorId,
									   MS_STATUS status, const MS_ITEM_EVENT *p_event);


/*!  @brief Invokes CTM_LISTENER_AttachProgressListener with a specific callback

@param[in] transfer Handle for the tranfer for which progress reports are requeste.
@param[in] bag Parameter bag for configuring the listener
@param[out] pListener_handle Unique handle to identify the listener.
@return XSTATUS_OK Upon successful completion.
*/
PUBFUNC XSTATUS CTMSTUB_LISTENER_AttachProgressListener(CTM_TRANSFER_HANDLE transfer,
														CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
														CTM_LISTENER_HANDLE *pListener_handle);

/*!  @brief Invokes CTM_LISTENER_AttachStateListener with a specific callback

@param[in] transfer Handle for the tranfer for which state reports are requeste.
@param[in] bag Parameter bag for configuring the listener
@param[out] pListener_handle Unique handle to identify the listener.
@return XSTATUS_OK Upon successful completion.
*/
PUBFUNC XSTATUS CTMSTUB_LISTENER_AttachStateListener(CTM_TRANSFER_HANDLE transfer,
													CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
													CTM_LISTENER_HANDLE *pListener_handle);


#endif /* _XTV_LABRAT_SIMULATORS_AND_STUBS_H_ */
