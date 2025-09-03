/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : MH CORE
*  Task/Module Name     : Navigator
*  File Name           :  api_navigator.c
*  Author              :   Chandrashekar D kadlajji
*  Originated          :
*
*  Description         : This contains the API implementations of the Navigator module.
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 */
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/*API Include*/
#include "parambagtypes.h"
#include "parambagapi.h"

/*Intermodule Include*/
#include "navitypes.h"
#include "naviapi.h"
/*#include "ucos.h"*/

/*Intramodule Include*/
#include "navigator_internal.h"
#include "navigator_port.h"
#include "navigator_discovery_mgr.h"
#include "navigator_dlnadevice.h"
#include "navigator_browse_mgr.h"
#include "navigator_search_mgr.h"
#include "navigator_common.h"
#include "navigator_upnp.h"
#if defined(MRDVR_SRS_CLIENT)
#include "navigator_srs_internal.h"
#include "navigator_cds_internal.h"
#endif /* MRDVR_SRS_CLIENT */
#include "upnp_ca.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 */



/*
*  ! extern functions
*
*/

extern NAV_API_STATUS Navigator_Init (void);

extern NAV_API_STATUS Navigator_UnInit(void);
#ifdef ENABLE_GSA_SUPPORT
extern NAV_API_STATUS NAV_Plugin_Mgr_Init(void);
#endif
/*CQ01461654*/
typedef NAV_API_STATUS (* NAV_DiscoveryStartHdlr)(NAV_OPERATION_HANDLE *, PARAMBAG_PARAMETER_BAG, NAV_DeviceDiscoveryCallBackFn);
static NAV_API_STATUS NAV_NullObj_DefaultHdlr(void);
static NAV_API_STATUS NAV_NullObj_DiscoveryStartHdlr(NAV_OPERATION_HANDLE *, PARAMBAG_PARAMETER_BAG, NAV_DeviceDiscoveryCallBackFn);
static NAV_API_STATUS NAV_FuncObj_DiscoveryStartHdlr(NAV_OPERATION_HANDLE *, PARAMBAG_PARAMETER_BAG, NAV_DeviceDiscoveryCallBackFn);
static NAV_DiscoveryStartHdlr NAV_FP_DiscoveryStartHdlr[NAV_STATE_MAX] =
        {
            NAV_NullObj_DiscoveryStartHdlr,
            NAV_NullObj_DiscoveryStartHdlr,
            NAV_NullObj_DiscoveryStartHdlr,
            NAV_FuncObj_DiscoveryStartHdlr,
        };

/* Rescan of device discovery */
typedef NAV_API_STATUS (* NAV_DiscoveryRescanHdlr)(NAV_OPERATION_HANDLE *);
static NAV_API_STATUS NAV_NullObj_DiscoveryRescanHdlr(NAV_OPERATION_HANDLE *);
static NAV_API_STATUS NAV_FuncObj_DiscoveryRescanHdlr(NAV_OPERATION_HANDLE *);
static NAV_DiscoveryRescanHdlr NAV_FP_DiscoveryRescanHdlr[NAV_STATE_MAX] =
        {
            NAV_NullObj_DiscoveryRescanHdlr,
            NAV_NullObj_DiscoveryRescanHdlr,
            NAV_NullObj_DiscoveryRescanHdlr,
            NAV_FuncObj_DiscoveryRescanHdlr,
        };
typedef NAV_API_STATUS (* NAV_DiscoveryStopHdlr)(NAV_OPERATION_HANDLE session_id);
static NAV_API_STATUS NAV_NullObj_DiscoveryStopHdlr(NAV_OPERATION_HANDLE session_id);
static NAV_API_STATUS NAV_FuncObj_DiscoveryStopHdlr(NAV_OPERATION_HANDLE session_id);
static NAV_DiscoveryStopHdlr NAV_FP_DiscoveryStopHdlr[NAV_STATE_MAX] =
        {
            NAV_NullObj_DiscoveryStopHdlr,
            NAV_NullObj_DiscoveryStopHdlr,
            NAV_FuncObj_DiscoveryStopHdlr,/* Allowing discovery stop on NAV_STATE_STOPPED state also to handle observer use case */
            NAV_FuncObj_DiscoveryStopHdlr,
        };
/* ULive01489835 */
typedef NAV_API_STATUS (* NAV_SETOBJECTHDLR)(NAV_OPERATION_HANDLE       session_handle,
                                                                                       NAV_SET_PARAMETER *set_param_info,
                                                                                       NAV_SetObjectValueCallbackFn  Setobjectvalue_Callback,
                                                                                       NAV_USER_COOKIE            user_ctx);
static NAV_API_STATUS NAV_NullObj_SetObjectHdlr(NAV_OPERATION_HANDLE       session_handle,
                                                                                       NAV_SET_PARAMETER *set_param_info,
                                                                                       NAV_SetObjectValueCallbackFn  Setobjectvalue_Callback,
                                                                                       NAV_USER_COOKIE            user_ctx);
static NAV_API_STATUS NAV_FuncObj_SetObjectHdlr(NAV_OPERATION_HANDLE       session_handle,
                                                                                       NAV_SET_PARAMETER *set_param_info,
                                                                                       NAV_SetObjectValueCallbackFn  Setobjectvalue_Callback,
                                                                                       NAV_USER_COOKIE            user_ctx);
static NAV_SETOBJECTHDLR NAV_FP_SetObjectHdlr[NAV_STATE_MAX] =
        {
            NAV_NullObj_SetObjectHdlr,
            NAV_NullObj_SetObjectHdlr,
            NAV_NullObj_SetObjectHdlr,
            NAV_FuncObj_SetObjectHdlr,
        };


/******************************************************************************
 *
 *  Function Name : Navigator_ComponentInit
 *
 ******************************************************************************/
/*!
 *  \brief     This API is used for the initialisation of the Navigator component.
 *               Navigator task, quees and semaphores are initialised here.
 *
 *
 *  \param [in]       init_parmeters - input initial configuration parameters
 *  \return   NAV_STATUS_OK - If succesfully initialised.
 *               NAV_STATUS_INVALID_PARAMS - If input parameter is NULL.
 *
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_ComponentInit(void)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("Navigator_ComponentInit");
    NAV_LOG_ENTRY();

    status = Navigator_Init();
    if(NAV_STATUS_OK == status)
    {/*CQ01461654*/
        NAV_UpdateNavigatorState(NAV_STATE_INITIALIZED);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status 0X%X",status));

    NAV_LOG_EXIT();

    return status;
}


 /******************************************************************************
 *
 *  Function Name : Navigator_ComponentUnInit
 *
 ******************************************************************************/
 /*!
 *     \brief This is the API to Un initialise the Navigator component.
 *              This should be the last call to the Navigator component. This method destroys the
 *              Navigator task, internal data strucutres.
 *              This will not be called from application, this will be called by service layer(core)
 *              whenever box goes down.
 *
 *       PS: Currently this is not used but we have retained the implementation
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all
 *                               applications for Navigator are not destroyed
 ******************************************************************************/

 NAV_API_STATUS NAVIGATOR_ComponentUnInit(void)
 {
    NAV_API_STATUS return_status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("Navigator_ComponentUnInit");
    NAV_LOG_ENTRY();

    return_status = Navigator_UnInit();

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "return status 0X%X",return_status));

    NAV_LOG_EXIT();

   return return_status;
 }


 /******************************************************************************
 *
 *  Function Name : NAVIGATOR_API_DeviceDiscoveryStart
 *
 ******************************************************************************/
 /*!
 *     \brief   - Initiates a Discovery operation based on the parameters set in the parameter bag.
 *
 *            The Discovery is performed ayschronously while a discovery handle is returned
 *            in the API. The call-back provided is called once or mutilple times based on new
 *            compatible device advertisements arrival
 *
 *
 *   \param[out] discovery_handle - Pointer to the Discovery handle which is set by NAVIGATOR.
 *   \param[in] param_bag  -  Parameter bag containing discovery parameters.
 *   \param[in] discovery_callback - Pointer to the callback function that is called to notify
 *                               device update status.
 *
 *   \return Other  NAV_STATUS_NOT_OK value if an error occured.
 *   \return           NAV_STATUS_INVALID_PARAMS, invalid parameters
 *   \return Other  NAV_STATUS_ASYNC result will be returned asynchronously
 *
 ******************************************************************************/
/*RC: Avoid using NAV_LOG_DECLARE_FUNCTION() across Navigator */
/*RC: We should have Entry  & Exit logs at Module init/exit stages only*/
NAV_API_STATUS  NAVIGATOR_API_DeviceDiscoveryStart(NAV_IN_OUT NAV_OPERATION_HANDLE *discovery_handle,
                                                   NAV_IN PARAMBAG_PARAMETER_BAG param_bag,
                                                   NAV_IN NAV_DeviceDiscoveryCallBackFn discovery_callback)

{
   NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

   NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_DeviceDiscoveryStart");
   NAV_LOG_ENTRY();

   if((NULL != discovery_handle) && (NULL != discovery_callback))
   {
       status = NAV_FP_DiscoveryStartHdlr[NAV_GetNavigatorState()](discovery_handle, param_bag, discovery_callback);
   }

   NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status 0X%X",status));
   NAV_LOG_EXIT();

   return status ;
}

 /******************************************************************************
 *
 *  Function Name : NAVIGATOR_API_DeviceDiscoveryRescan
 *
 ******************************************************************************/
 /*!
 *     \brief   - Initiates a  Discovery Rescan operation for a valid discovery handle.
 *
 *            The Rescan Discovery is performed ayschronously.Registered call back is called once or mutilple times based on 
 *            compatible device advertisements arrival.This helps to append/update the existing device list.      
 *
 *
 *   \param[in] discovery_handle - Pointer to valid Discovery handle
 *
 *   \return Other  NAV_STATUS_NOT_OK value if an error occured.
 *   \return           NAV_STATUS_INVALID_PARAMS, invalid parameters
 *   \return Other  NAV_STATUS_ASYNC result will be returned asynchronously
 *
 ******************************************************************************/
NAV_API_STATUS  NAVIGATOR_API_DeviceDiscoveryRescan(NAV_IN NAV_OPERATION_HANDLE *discovery_handle)

{
   NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

   NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_DeviceDiscoveryRescan");
   NAV_LOG_ENTRY();

   if(NULL != discovery_handle)
   {
       status = NAV_FP_DiscoveryRescanHdlr[NAV_GetNavigatorState()](discovery_handle);
   }

   NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status 0X%X",status));
   NAV_LOG_EXIT();

   return status ;
}

/******************************************************************************
 *
 *  Function Name : NAV_NullObj_DefaultHdlr
 *
 ******************************************************************************/
 /*!
 *   \brief  This is the default function referenced when Navigator services are
 *           disabled and component functionality cannot be accessed.
 *
 *   \return Returns the status of the request as NAV_API_STATUS.
 *              Possible values are,
 *              - NAV_STATUS_NOT_INITIALIZED: Navigator component is not initialized
 ******************************************************************************/
static NAV_API_STATUS NAV_NullObj_DefaultHdlr(void)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_NullObj_DefaultHdlr");
    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Navigator Services are Disabled [%d]", NAV_GetNavigatorState()));
    return NAV_STATUS_NOT_INITIALIZED;
}

/******************************************************************************
 *
 *  Function Name : NAV_NullObj_DiscoveryStartHdlr
 *
 ******************************************************************************/
 /*!
 *   \brief  This function is the Null handler for Discovery start operation.
 *           Note: This function shall be called whenever Navigator Services are disabled
 *
 *   \return Returns the status of the request as NAV_API_STATUS.
 *              Possible values are,
 *              - NAV_STATUS_NOT_INITIALIZED: Navigator component is not initialized
 ******************************************************************************/
static NAV_API_STATUS NAV_NullObj_DiscoveryStartHdlr(NAV_OPERATION_HANDLE *discovery_handle,
                                              PARAMBAG_PARAMETER_BAG param_bag,
                                              NAV_DeviceDiscoveryCallBackFn discovery_callback)
{/*CQ01461654*/
    /*To Avoid PC Lint warnings*/
    discovery_handle = discovery_handle;
    param_bag = param_bag;
    discovery_callback = discovery_callback;

    return NAV_NullObj_DefaultHdlr();
}

/******************************************************************************
 *
 *  Function Name : NAV_FuncObj_DiscoveryStartHdlr
 *
 ******************************************************************************/
 /*!
 *   \brief  This function is the Functional handler for Discovery start operation.
 *           It triggers mediadevice (server) discovery.
 *           Note: This function shall be called whenever Navigator Services are enabled
 *
 *   \return Returns the status of the request as NAV_API_STATUS.
 *              Possible values are,
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOT_OK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_FuncObj_DiscoveryStartHdlr(NAV_OPERATION_HANDLE *discovery_handle,
                                              PARAMBAG_PARAMETER_BAG param_bag,
                                              NAV_DeviceDiscoveryCallBackFn discovery_callback)
{/*CQ01461654*/
    return NAV_DISCOVERYMGR_StartDiscovery(discovery_handle, param_bag, discovery_callback);
}

 /******************************************************************************
  *
  *  Function Name : NAV_NullObj_DiscoveryRescanHdlr
  *
  ******************************************************************************/
  /*!
  *   \brief  This function is the Null handler for Rescan operation.
  *           Note: This function shall be called whenever Navigator Services are disabled
  *
  *   \return Returns the status of the request as NAV_API_STATUS.
  *              Possible values are,
  *              - NAV_STATUS_NOT_INITIALIZED: Navigator component is not initialized
  ******************************************************************************/
 static NAV_API_STATUS NAV_NullObj_DiscoveryRescanHdlr(NAV_OPERATION_HANDLE *discovery_handle)
 {
     /*To Avoid PC Lint warnings*/
     discovery_handle = discovery_handle;
     return NAV_NullObj_DefaultHdlr();
 }

 /******************************************************************************
  *
  *  Function Name : NAV_FuncObj_DiscoveryRescanHdlr
  *
  ******************************************************************************/
  /*!
  *   \brief  This function is the Functional handler for Rescan operation.
  *           It triggers mediadevice (server) rescan/re discovery.
  *           Note: This function shall be called whenever Navigator Services are enabled
  *
  *   \return Returns the status of the request as NAV_API_STATUS.
  *              Possible values are,
  *  \return #NAV_STATUS_OK on successful execution.
  *  \return Other #NAV_STATUS_NOT_OK value if an error occured.
  *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
  *
  ******************************************************************************/
 static NAV_API_STATUS NAV_FuncObj_DiscoveryRescanHdlr(NAV_OPERATION_HANDLE *discovery_handle)
 {
     return NAV_DISCOVERYMGR_DiscoveryRescan(discovery_handle);
 }

 /******************************************************************************
*
*  Function Name : NAVIGATOR_API_StopDiscovery
*
******************************************************************************/
/*!
 *    \brief Destroys the discovery session created previoulsy.
 *
 *         This API is used to destroy the required discovery session.
 *         All result cache associated with session are destroyed and thus no
 *         result retrieval is possible after this call.
 *
 *
 *  \param[in] discovery_handle - Handle to the search session to be closed.
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOT_OK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/
 NAV_API_STATUS  NAVIGATOR_API_DeviceDiscoveryStop(NAV_OPERATION_HANDLE discovery_session_handle)
 {

    NAV_API_STATUS status;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_DeviceDiscoveryStop");
    /*CQ01461654*/
    status = NAV_FP_DiscoveryStopHdlr[NAV_GetNavigatorState()](discovery_session_handle);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status 0X%X",status));

    return status ;
 }

/******************************************************************************
 *
 *  Function Name : NAV_NullObj_DiscoveryStopHdlr
 *
 ******************************************************************************/
 /*!
 *   \brief  This function is the Null handler for Discovery stop operation.
 *           Note: This function shall be called whenever Navigator Services are disabled
 *
 *   \return Returns the status of the request as NAV_API_STATUS.
 *              Possible values are,
 *              - NAV_STATUS_NOT_INITIALIZED: Navigator component is not initialized
 ******************************************************************************/
static NAV_API_STATUS NAV_NullObj_DiscoveryStopHdlr(NAV_OPERATION_HANDLE session_id)
{/*CQ01461654*/
    session_id = session_id; /*To avoid PC Lint warnings*/
    return NAV_NullObj_DefaultHdlr();
}

/******************************************************************************
 *
 *  Function Name : NAV_FuncObj_DiscoveryStopHdlr
 *
 ******************************************************************************/
 /*!
 *   \brief  This function is the Functional handler for Discovery stop operation.
 *           Note: This function shall be called whenever Navigator Services are enabled
 *
 *   \return Returns the status of the request as NAV_API_STATUS.
 *              Possible values are,
 *              - NAV_STATUS_OK on successful execution.
 *              - NAV_STATUS_NOT_OK value if an error occured.
 *              - NAV_STATUS_INVALID_PARAMS, invalid parameters
 ******************************************************************************/
static NAV_API_STATUS NAV_FuncObj_DiscoveryStopHdlr(NAV_OPERATION_HANDLE session_id)
{/*CQ01461654*/
    NAV_DISC_SESSION  *p_session = NULL;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    return NAV_DISCOVERYMGR_StopDiscovery(session_id, NAV_TRUE);
}

  /******************************************************************************
*
   *  Function Name : NAV_NullObj_SetObjectHdlr
   *
   ******************************************************************************/
   /*!
   *   \brief  This function is the Null handler for Set Object Operation.
   *           Note: This function shall be called whenever Navigator Services are disabled
   *
   *   \return Returns the status of the request as NAV_API_STATUS.
   *              Possible values are,
   *              - NAV_STATUS_NOT_INITIALIZED: Navigator component is not initialized
   ******************************************************************************/
  static NAV_API_STATUS NAV_NullObj_SetObjectHdlr(NAV_OPERATION_HANDLE       session_handle,
                                                                                                      NAV_SET_PARAMETER *set_param_info,
                                                                                                      NAV_SetObjectValueCallbackFn  Setobjectvalue_Callback,
                                                                                                      NAV_USER_COOKIE            user_ctx)
  {/* ULive01489835 */
      session_handle = session_handle; /*To avoid PC Lint warnings*/
      set_param_info = set_param_info;
      Setobjectvalue_Callback = Setobjectvalue_Callback;
      user_ctx = user_ctx;
      return NAV_NullObj_DefaultHdlr();
  }

  /******************************************************************************
   *
   *  Function Name : NAV_FuncObj_SetObjectHdlr
   *
   ******************************************************************************/
   /*!
   *   \brief  This function is the Functional handler for Set Object operation.
   *           Note: This function shall be called whenever Navigator Services are enabled
   *
   *   \return Returns the status of the request as NAV_API_STATUS.
   *              Possible values are,
   *              - NAV_STATUS_OK on successful execution.
   *              - NAV_STATUS_NOT_OK value if an error occured.
   *              - NAV_STATUS_INVALID_PARAMS, invalid parameters
   ******************************************************************************/
  static NAV_API_STATUS NAV_FuncObj_SetObjectHdlr(NAV_OPERATION_HANDLE       session_handle,
                                                                                                         NAV_SET_PARAMETER *set_param_info,
                                                                                                         NAV_SetObjectValueCallbackFn  Setobjectvalue_Callback,
                                                                                                         NAV_USER_COOKIE            user_ctx)
  { /* ULive01489835 */
      return NAV_SetObjValue(session_handle, set_param_info, Setobjectvalue_Callback, user_ctx);
  }


  /******************************************************************************
*
 *  Function Name : NAVIGATOR_API_DeviceDiscoverySetObserver
 *
 ******************************************************************************/
 /*!
  *  \brief This function sets the observer for any type of discovery.
  *
  *         This API is used to set observer for any kind of discovery session
  *         openend.  Whenever someone opens discovery session with
  *         NAVIGATOR_API_DeviceDiscoveryStart, if NAVIGATOR_API_DeviceDiscoveryStart
  *         succeeds, observer callback will be given.
  *
  *  \param[in] observer_CB - observer callback funtion.
  *  \param[in] param_bag - for future use
  *
  *  \return #NAV_STATUS_OK on successful execution.
  *  \return Other #NAV_STATUS_NOK value if an error occured.
  *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
  *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
  *
  ******************************************************************************/
 NAV_API_STATUS NAVIGATOR_API_DeviceDiscoverySetObserver(
                     NAV_IN  NAV_ObserverCallBackFn observer_CB,
                     NAV_IN  PARAMBAG_PARAMETER_BAG param_bag )
 {
    NAV_API_STATUS status;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_DeviceDiscoverySetObserver");
    NAV_LOG_ENTRY();

    status = NAV_DISCOVERYMGR_SetObserver(observer_CB, param_bag);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "return status 0X%X",status));
    NAV_LOG_EXIT();

    return status ;
 }

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_DeviceDiscoveryGetCloneHandle
*
******************************************************************************/
/*!
*  \brief This function clones the discovery handle.
*
*         This API is used to get the one more handle for the existing discovery
*         session.
*
*  \param[in] discovery_handle - discovery handle already created.
*  \param[out] clone_handle - clone handle
*   \param[in] discovery_callback - Pointer to the callback function that is called to notify
*                                   device update status.
*
*  \return #NAV_STATUS_OK on successful execution.
*  \return Other #NAV_STATUS_NOK value if an error occured.
*  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
*  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
*
******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_DeviceDiscoveryGetCloneHandle(NAV_IN NAV_OPERATION_HANDLE discovery_handle,
                                                           NAV_IN_OUT NAV_OPERATION_HANDLE *clone_handle,
                                                           NAV_IN NAV_DeviceDiscoveryCallBackFn discovery_callback)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;
    PARAMBAG_PARAMETER_BAG param_bag;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_DeviceDiscoveryGetCloneHandle");
    NAV_LOG_ENTRY();

    if ((NULL != clone_handle) && (NULL != discovery_callback ))
    {
        if(NAV_STATUS_OK == NAV_DISCOVERYMGR_GetDiscoveryParambag(discovery_handle, &param_bag))
        {
            status = NAV_DISCOVERYMGR_StartDiscovery(clone_handle, param_bag,discovery_callback);
        }
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status 0X%X",status));
    NAV_LOG_EXIT();

    return status ;
}

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_DeviceDiscoveryDestroyCloneHandle
*
******************************************************************************/
/*!
 *  \brief This function destroys the clone handle created previously..
 *
 *         This API is used to destroy the clone handle created
 *
 *  \param[in] discovery_handle - discovery handle already created.
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_DeviceDiscoveryDestroyCloneHandle(
                               NAV_IN     NAV_OPERATION_HANDLE discovery_handle)
{
    NAV_API_STATUS status;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_DeviceDiscoveryDestroyCloneHandle");
    NAV_LOG_ENTRY();

    status = NAV_DISCOVERYMGR_StopDiscovery(discovery_handle, NAV_FALSE);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "return status 0X%X",status));
    NAV_LOG_EXIT();

    return status ;
}

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_GetSessionProperties
*
******************************************************************************/
/*!
 *  \brief Gets the value of session specific parameter.
 *
 *         This API is used to get the value of specific session parameter.
 *         It can be used to retrieve the values of the parameters such as
 *         device list, device count, required metadata in browse response etc.
 *         This API is used only to get the values of read-only parameters.
 *
 *  \param[in] session_type - type of session(discovery/browse/search)
 *  \param[in] session_handle - Handle to the session.
 *  \param[in_out]properties -  properties whose values to be queried
 *  \param[in]num_properties_requested - number of properties requested
 *  \param[in]GetParmeter_Callback - callback which will be called after GetSessionProperties
 *  \param[in]user_ctx - Application sent identification for request/response mapping
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_Invoke_GetSessionProperties(NAV_SESSION_TYPE session_type,
                                                  NAV_OPERATION_HANDLE session_handle,
                                                  NAV_SESSION_PROPERTY *properties,
                                                  NAV_USHORT num_properties_requested,
                                                  NAV_GetSessionPropertiesCallBackFn GetParameterCB)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;
    NAV_USER_COOKIE user_ctx = 0;

    switch (session_type)
    {
        case NAV_SESSION_TYPE_DISCOVERY_SESSION:
                status = NAV_DISCOVERYMGR_GetSessionProperties(session_handle, properties,
                                                               num_properties_requested,
                                                               GetParameterCB, user_ctx);
                break;

        case NAV_SESSION_TYPE_BROWSE_SESSION:
                /*  CQ886958: Mediashare Phase2 Implementation  */
                status = NAV_BROWSEMGR_GetSessionProperties(session_handle, properties,
                                                            num_properties_requested,
                                                            GetParameterCB,user_ctx);

                break;

        case NAV_SESSION_TYPE_SEARCH_SESSION:
                break;

        default:
            status = NAV_STATUS_INVALID_PARAMS;
    }
    return status;
}

NAV_API_STATUS NAVIGATOR_API_GetSessionProperties(NAV_IN NAV_SESSION_TYPE session_type,
                                                  NAV_IN NAV_OPERATION_HANDLE session_handle,
                                                  NAV_IN_OUT NAV_SESSION_PROPERTY *properties,
                                                  NAV_IN NAV_USHORT req_count,
                                                  NAV_IN NAV_GetSessionPropertiesCallBackFn GetParameterCB)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_GetSessionProperties");
    NAV_LOG_ENTRY();

    if((NULL != properties) && (NULL != GetParameterCB))
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "SessionType:%d, SessionHandle:0x%x, req_count:%d",
                    session_type, session_handle, req_count));

        status = NAV_Invoke_GetSessionProperties(session_type, session_handle, properties,
                    req_count, GetParameterCB);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status 0X%X",status));

    NAV_LOG_EXIT();

    return status ;
}

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_SetParameter
*
******************************************************************************/
/*!
 *  \brief Sets the value of parameter(s).
 *
 *        This API is used to set Parameter(s).
 *        The parameter can be set either locally or at the server side.
 *        Present implementation will support setting parameter at server side only.
 *        we can use this api to set parameters like last viewed position.
 *
 *
 *  \param[in] session_type              -type of session(invalid/discovery/browse/search)
 *  \param[in] session_handle           - Handle to the session.
 *  \param[in] param_bag                - Parameter bag containing parameters that need to be set.
 *  \param[in]SetParmeter_Callback   - callback which will be called after SetParameter
 *  \param[in] user_ctx                   - Client User Context which is returned as-is
 *                                                  in the call-back function NAV_SetParameterCallBackFn
 *
 *  \return         #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return         #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_SetParameter
                        (NAV_IN         NAV_SESSION_TYPE            session_type,
                         NAV_IN         NAV_OPERATION_HANDLE        session_handle,
                         NAV_IN         PARAMBAG_PARAMETER_BAG      param_bag,
                         NAV_IN         NAV_SetParameterCallBackFn  SetParameter_Callback,
                         NAV_IN         NAV_USER_COOKIE             user_ctx)
{

   NAV_API_STATUS status = NAV_STATUS_NOT_OK;

   session_type = session_type;

   NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_SetParameter");
   NAV_LOG_ENTRY();

   status = NAV_SetParameter(session_handle, param_bag,SetParameter_Callback,user_ctx);

   NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
               "return status 0X%X",status));

   NAV_LOG_EXIT();

   return status ;



}

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_SetObjectValue
*
******************************************************************************/
/*!
 *  \brief Sets the value of parameter(s).
 *
 *        This API is used to set Parameter(s).
 *        The parameter can be set either locally or at the server side.
 *        Present implementation will support setting parameter at server side only.
 *        we can use this api to set parameters like last viewed position.
 *
 *
 *  \param[in] session_type              -type of session(invalid/discovery/browse/search)
 *  \param[in] session_handle           - Handle to the session.
 *  \param[in] param_bag                - Parameter bag containing parameters that need to be set.
 *  \param[in]SetParmeter_Callback   - callback which will be called after SetParameter
 *  \param[in] user_ctx                   - Client User Context which is returned as-is
 *                                                  in the call-back function NAV_SetParameterCallBackFn
 *
 *  \return         #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return         #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_SetObjectValue
                                       (NAV_IN         NAV_SESSION_TYPE            session_type,
                                        NAV_IN         NAV_OPERATION_HANDLE        session_handle,
                                        NAV_IN         NAV_SET_PARAMETER *set_param_info,
                                        NAV_IN         NAV_SetObjectValueCallbackFn  Setobjectvalue_Callback,
                                        NAV_IN         NAV_USER_COOKIE             user_ctx)

{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    session_type = session_type;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_SetObjectValue");
    NAV_LOG_ENTRY();

    if(NULL != set_param_info)
    {
        /* ULive01489835 */
        status = NAV_FP_SetObjectHdlr[NAV_GetNavigatorState()](session_handle, set_param_info, Setobjectvalue_Callback, user_ctx);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status 0X%X",status));

    NAV_LOG_EXIT();

    return status ;
}


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_SetCommonParameters
*
******************************************************************************/
/*!
* \brief Kept API as generic result retriever for future use
*
*        This API is used to set the common parameters values.
*
*  \param[in] param_bag bag containing common parameters whose values to be setparam_bag

*  \return #NAV_STATUS_OK on successful execution.
*  \return Other #NAV_STATUS_NOT_OK  value if an error occured.
*  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
*
******************************************************************************/

NAV_API_STATUS  NAVIGATOR_API_SetCommonParameters(NAV_IN  PARAMBAG_PARAMETER_BAG param_bag )
{
    NAV_API_STATUS status;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_SetCommonParameters");
    NAV_LOG_ENTRY();

    status = NAV_SetCommonParameters(param_bag);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status 0X%X",status));

    NAV_LOG_EXIT();

    return status ;
}

/****************************BROWSE API Interface******************************/

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_BrowseCreateSession
*
******************************************************************************/
/*!
 * \brief This API is used for creating a new browse session
 *
 *  \param[in]  PARAMBAG_PARAMETER_BAG - Param Bag ID
 *  \param[in]  NAV_BrowseCallBackFn - Pointer to calback function for handling
 *                  browse operation results
 *  \param[out]  NAV_OPERATION_HANDLE * - Pointer to hold new browse session's ID
 *
 *  return  NAV_API_STATUS - Return status
 *            NAV_STATUS_OK - Successfully created new browser session
 *            NAV_STATUS_NOT_OK - Failed to create new browser session
 *
******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_BrowseCreateSession
                            (NAV_IN_OUT NAV_OPERATION_HANDLE *browse_session_handle,
                             NAV_IN     PARAMBAG_PARAMETER_BAG param_bag,
                             NAV_IN     NAV_BrowseCallBackFn browse_CallBackFn)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_BrowseCreateSession");
    NAV_LOG_ENTRY();

    /* Incoming arguments validation */
    if ( (NULL != browse_session_handle) && (NULL != browse_CallBackFn) )
    { /* Create a new BROWSE session */
        status = NAV_BROWSEMGR_CreateSession(browse_session_handle, param_bag, browse_CallBackFn);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status 0X%X", status));

    NAV_LOG_EXIT();
    return status ;
}


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_BrowseDestroySession
*
******************************************************************************/
/*!
* \brief This API is used for destroying the browse session created earlier
*
*  \param[in]  NAV_OPERATION_HANDLE - Instance of Browse session handle
*
*  return  NAV_API_STATUS - Return status
*            NAV_STATUS_OK - Successfully created new browser session
*            NAV_STATUS_NOT_OK - Failed to destroy browser session
******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_BrowseDestroySession
                             (NAV_IN NAV_OPERATION_HANDLE browse_session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_BrowseDestroySession");
    NAV_LOG_ENTRY();

    /* Destroy BROWSE session */
    status = NAV_BROWSEMGR_DestroySession(browse_session_handle);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "return status 0X%X", status));

    NAV_LOG_EXIT();

    return status ;
}

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_Browse
*
******************************************************************************/
/*!
* \brief This API is used for initiating Browse operations
*
*
*  \param[in]  NAV_OPERATION_HANDLE - Instance of Browse session handle
*  \param[in]  NAV_OPERATION_HANDLE - Instance of Param Bag handle
*  \param[in]  NAV_BROWSE_REQUEST * - Pointer holding browse request params
*  \param[in]  NAV_USER_COOKIE      - Instance of User Context
*
*
*  return  NAV_API_STATUS - Return status
*            NAV_STATUS_ASYNC - Successfully initiated browse request
*            NAV_STATUS_NOT_OK - Failed to send browse request
******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_Browse(NAV_IN  NAV_OPERATION_HANDLE browse_session_handle,
                                    NAV_IN  PARAMBAG_PARAMETER_BAG param_bag,
                                    NAV_IN  NAV_BROWSE_REQUEST *browse_request,
                                    NAV_IN  NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_Browse");
    NAV_LOG_ENTRY();

    if(NULL != browse_request)
    {
        /* New proposal : MDM will not pass dev info , we need to Get it from Disc session */
        if(NAV_STATUS_OK == NAV_COMMON_CheckAndSetPartialDevInfo(browse_session_handle,param_bag))
        {
            /*TODO: Setting Action Result format is required till Application is enhanced to support*/
            NAV_COMMON_SetActionResultFormat(param_bag);/*ULive01723356*/

            status = NAV_BROWSEMGR_Browse(browse_session_handle, param_bag, browse_request, user_ctx);
        }
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status %d", status));

    NAV_LOG_EXIT();

    return status ;
}

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_DestroyBrowse
*
******************************************************************************/
/*!
 *  \brief Destroys Browse with user_context and browse_session_handle provided.
 *
 *         This API is allows caller to destroy ongoing browse.  This indicates Navigator,
            that client is no more interested in response for browse.
 *
 *  \param[in] browse_session_handle - Handle to the browse session.
 *  \param[in] user_ctx  -  Client User Context which is returned as-is
 *                                  in the call-back function NAV_BrowseCallBackFn
 *
 *   SYNCHRONOUS: Yes
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_DestroyBrowse
                               (NAV_IN  NAV_OPERATION_HANDLE browse_session_handle,
                                NAV_IN  NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_DestroyBrowse");
    NAV_LOG_ENTRY();

    status = NAV_BROWSEMGR_DestroyBrowse(browse_session_handle, user_ctx);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status %d", status));

    NAV_LOG_EXIT();

    return status ;
}


/****************************SEARCH API Interface******************************/


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_ CreateSearchSession(sync)
*
******************************************************************************/
/*!
 *  \brief creates Search session.
 *
 *         This API is used to create the search session.
 *         This will create one search session with Navigator
 *         and internally it initiates all search related data structures.
 *
 *  \param[out]    search_session_handle -      Handle to the search session.
 *
 *  \param[in]      param_bag -                      bag containing all the parameters required for
 *                                                             search
 *
 *  \param[in]      Search_CallBackFn -            Pointer to the call-back function which
 *                                                             will be called after execution of
 *                                                             create/destroy/search session.
 *
 *  \param[in]      user_ctx  -                        Client User Context which is returned as-is in the
 *                                                             call-back function.
 *
 *  \return                 #NAV_STATUS_OK                         on successful execution.
 *  \return Other         #NAV_STATUS_NOK                       value if an error occured.
 *  \return                 #NAV_STATUS_INVALID_PARAMS,     invalid parameters
 *  \return Other         #NAV_STATUS_ASYNC                    result will be returned asynchronously
 *
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_CreateSearchSession
                              (NAV_IN_OUT    NAV_OPERATION_HANDLE *search_session_handle,
                               NAV_IN        PARAMBAG_PARAMETER_BAG param_bag,
                               NAV_IN        NAV_SearchCallBackFn search_CallBackFn)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_CreateSearchSession");
    NAV_LOG_ENTRY();

    if ( (NULL != search_session_handle) && (NULL != search_CallBackFn) )
    { /* Create a new SEARCH session */
        status = NAV_SEARCHMGR_CreateSession(search_session_handle, param_bag, search_CallBackFn);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status 0X%X", status));

    NAV_LOG_EXIT();

    return status ;
}

/******************************************************************************
 *
 *  Function Name : NAV_GetSearchCapabilities
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to Get Search Capabilities of the server.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_GetSearchCapabilities
              (NAV_OUT       NAV_OPERATION_HANDLE search_session_handle,
               NAV_IN        NAV_UBYTE *cds_ctrl_url,
               NAV_OUT       NAV_UBYTE *search_capabilities)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_GetSearchCapabilities");
    NAV_LOG_ENTRY();

    /* Incoming arguments validation */
    if ((NULL != search_capabilities) && (strlen((const char *)cds_ctrl_url) > 0))
    {
        status = NAV_SEARCHMGR_GetSearchCapabilities (search_session_handle,cds_ctrl_url,search_capabilities);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "return status 0X%X", status));
    NAV_LOG_EXIT();

    return status ;
}

/******************************************************************************
 *
 *  Function Name : NAV_GetSortCapabilities
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to Get Sort Capabilities of the server.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_GetSortCapabilities
              (NAV_OUT       NAV_OPERATION_HANDLE search_session_handle,
               NAV_IN        NAV_UBYTE *cds_ctrl_url,
               NAV_OUT       NAV_UBYTE *sort_capabilities)
{

    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_GetSortCapabilities");
    NAV_LOG_ENTRY();

    /* Incoming arguments validation */
    if ((NULL != sort_capabilities) && (strlen((const char *)cds_ctrl_url) > 0))
    {
        status = NAV_SEARCHMGR_GetSortCapabilities (search_session_handle,cds_ctrl_url,sort_capabilities);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "return status 0X%X", status));
    NAV_LOG_EXIT();

    return status ;
}

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_Search(ASync)
*
******************************************************************************/
/*!
* \brief    This API is used for initiating Search operations and
*             getting the result back in user provided memory.
*
*
*  \param[in]  NAV_OPERATION_HANDLE         - Instance of Search session handle
*  \param[in]  PARAMBAG_PARAMETER_BAG     - Instance of Param Bag handle
*  \param[in]  NAV_SEARCH_REQUEST            - Search request params
*  \param[in]  NAV_USER_COOKIE                  - Instance of User Context
*
*
*  return  NAV_API_STATUS - Return status
*            NAV_STATUS_ASYNC - Successfully initiated search request
*            NAV_STATUS_NOT_OK - Failed to send search request
******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_Search
                               (NAV_IN  NAV_OPERATION_HANDLE search_session_handle,
                                NAV_IN  PARAMBAG_PARAMETER_BAG param_bag,
                                NAV_IN  NAV_SEARCH_REQUEST *search_request,
                                NAV_IN  NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_Search");
    NAV_LOG_ENTRY();

    /* Incoming arguments validation */
    if ( NULL != search_request )
    {
        /*TODO: Setting Action Result format is required till Application is enhanced to support*/
        NAV_COMMON_SetActionResultFormat(param_bag);/*ULive01723356*/

        /* Initiate the SEARCH operation */
        status = NAV_SEARCHMGR_Search(search_session_handle, param_bag, search_request, user_ctx);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "return status 0X%X", status));

    NAV_LOG_EXIT();

    return status ;
}

NAV_API_STATUS NAVIGATOR_API_DestroySearch
                                    (NAV_IN  NAV_OPERATION_HANDLE search_session_handle,
                                     NAV_IN  NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_DestroySearch");
    NAV_LOG_ENTRY();

    status = NAV_SEARCHMGR_DestroySearch(search_session_handle, user_ctx);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "return status 0X%X", status));

    NAV_LOG_EXIT();
    return status;
}

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_ DestroySearchSession(Sync)
*
******************************************************************************/
/*!
 *  \brief Destroy Search session.
 *
 *         This API is used to Destroy the search session.
 *
 *
 *  \param[in] search_session_handle -  Handle to the search session.

 *
 *  \return             #NAV_STATUS_OK          on successful execution.
 *  \return Other     #NAV_STATUS_NOK       value if an error occured.
 *  \return             #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *  \return Other     #NAV_STATUS_ASYNC result will be returned asynchronously
 *
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_DestroySearchSession(NAV_IN_OUT NAV_OPERATION_HANDLE search_session_handle)
{

    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_DestroySearchSession");
    NAV_LOG_ENTRY();

    /* Destroy SEARCH session */
    status = NAV_SEARCHMGR_DestroySession(search_session_handle);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "return status 0X%X", status));

    NAV_LOG_EXIT();

    return status ;
}

/******************************************************************************
 *
 *  Function Name : NAVIGATOR_API_EnableServices
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used enable services from Navigator(CP) component.
 *            Note: Currently suppported for Discovery services.
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - Operation completed successfully
 *                           2. NAV_STATUS_NOT_OK - Operation failed
 *                           3. NAV_STATUS_FEATURE_NOT_SUPPORTED - If navigator is not enabled
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_EnableServices(void)
{/*CQ01461654*/
    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_EnableServices");
    NAV_LOG_ENTRY();

    NAV_UpdateNavigatorState(NAV_STATE_RUNNING);
#ifdef ENABLE_GSA_SUPPORT
    /*Reference: NavPlugin should be initialized only once Navigator Component is running*/
    NAV_Plugin_Mgr_Init();
#endif

    NAV_LOG_EXIT();
    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name : NAVIGATOR_API_DisableServices
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used disable services from Navigator(CP) component.
 *            Note: Currently suppported for Discovery services.
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - Operation completed successfully
 *                           2. NAV_STATUS_NOT_OK - Operation failed
 *                           3. NAV_STATUS_FEATURE_NOT_SUPPORTED - If navigator is not enabled
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_DisableServices(void)
{/*CQ01461654*/
    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_DisableServices");
    NAV_LOG_ENTRY();

    NAV_UpdateNavigatorState(NAV_STATE_STOPPED);

    NAV_LOG_EXIT();
    return NAV_STATUS_OK;
}


#if defined(MRDVR_SRS_CLIENT)

/******************************************************************************
 *
*  Function Name : NAVIGATOR_API_CreateRecordSchedule
*
******************************************************************************/
/*!
 *  \brief Creates a Record Schedule(Booking) in the specified server STB
 *
 *         NOTE: This is a sync API. So the caller would wait unless the operation of this API
 *         completed.
 *
 *         This API is used to create a record schedule on the specified server STB.
 *
 *  \param[in] param_bag - bag containing all the parameters required for browse
 *  \param[out] upnp_error_code - The resultant code indicating the status of the creation action
 *  \param[out] response - Properties of the record schedule which got created in the server STB.
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/

NAV_API_STATUS NAVIGATOR_API_CreateRecordSchedule(NAV_IN  PARAMBAG_PARAMETER_BAG param_bag,
                                                  NAV_IN  NAV_CREATE_RS_PARTS *rs_parts,
                                                  NAV_IN  NAV_CreateRecordScheduleCb CallBackFn,
                                                  NAV_IN  NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_CreateRecordSchedule");
    NAV_LOG_ENTRY();

    /*Validate first level of input parameters*/
    if((param_bag != PARAMBAG_INVALID_HANDLE) || (rs_parts != NULL) || (CallBackFn != NULL))
    {
        status = NAV_COMMON_CheckAndSetPartialDevInfoEx(param_bag);
        if(status == NAV_STATUS_OK)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Device info set to parambag"));
            /*Server STB is found and valid. Send the request to the navigator task and return the
              status to application*/
            status = NAV_CreateRecordSchedule(param_bag,rs_parts,CallBackFn,user_ctx);
        }
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "return status 0X%X", status));

    NAV_LOG_EXIT();
    return status;
}


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_DeleteRecordSchedule
*
******************************************************************************/
/*!
 *  \brief Deletes a Record Schedule earlier created by NAVIGATOR_API_CreateRecordSchedule
 *         or of other record schedules by directly passing the Record Schedule ID
 *         in the specified server STB.
 *
 *         NOTE: This is a sync API. So the caller would wait unless the operation of this API
 *         completed.
 *
 *         This API is used to delete a particular record schedule.
 *
 *  \param[in]  param_bag - bag containing all the parameters required for deleting a record schedule
 *  \param[out] upnp_error_code - The resultant code indicating the status of the deletion action
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *
 ******************************************************************************/

NAV_API_STATUS NAVIGATOR_API_DeleteRecordSchedule
                        (NAV_IN  PARAMBAG_PARAMETER_BAG param_bag,
                         NAV_IN  NAV_DELETE_RS_PARAMS *delete_rs_params,
                         NAV_IN  NAV_DeleteRecordScheduleCb CallBackFn,
                         NAV_IN  NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_DeleteRecordSchedule");
    NAV_LOG_ENTRY();

    /*Validate first level of input parameters*/
    if((param_bag != PARAMBAG_INVALID_HANDLE) || (delete_rs_params != NULL) || (CallBackFn != NULL))
    {
        status = NAV_COMMON_CheckAndSetPartialDevInfoEx(param_bag);
        if(status == NAV_STATUS_OK)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Device info set to parambag"));
            /*Server STB is found and valid. Send the request to the navigator task and return the
              status to application*/
            status = NAV_DeleteRecordSchedule(param_bag,delete_rs_params,CallBackFn,user_ctx);
        }
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "return status 0X%X", status));

    NAV_LOG_EXIT();
    return status;
}


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_DestroyObject
*
******************************************************************************/
/*!
 *  \brief Deletes the object(Recorded content) from the XCATALOG
 *
 *         This API is used to destroy a particular recorded content.
 *         This wil invoke Destroy Object action of CDS on the Server STB.
 *
 *  \param[out] destroy_object_session_handle -  Handle to the destroy object session.
 *
 *  \param[in] param_bag - bag containing all the parameters required for destory object
 *                         This would contain the CDS object id of the item to be deleted
 *                         and the secure key, in case the content is protected by PIN.
 *
 *  \param[in] user_ctx  - Client User Context which is returned as-is in the call-back function.
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
 *  \return Other #NAV_STATUS_ASYNC result will be returned asynchronously
 *
 ******************************************************************************/

NAV_API_STATUS NAVIGATOR_API_DestroyObject(NAV_IN  PARAMBAG_PARAMETER_BAG param_bag,
                                           NAV_IN  NAV_DESTROY_OBJECT_PARAMS *destroy_obj_params,
                                           NAV_IN  NAV_DestroyObjectResponseCb CallBackFn,
                                           NAV_IN  NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_DestroyObject");
    NAV_LOG_ENTRY();

    /*Validate first level of input parameters*/
    if((param_bag != PARAMBAG_INVALID_HANDLE) || (destroy_obj_params != NULL) || (CallBackFn != NULL))
    {
        status = NAV_COMMON_CheckAndSetPartialDevInfoEx(param_bag);
        if(status == NAV_STATUS_OK)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Device info set to parambag"));
            /*Server STB is found and valid. Send the request to the navigator task and return the
              status to application*/
            status = NAV_DestroyObject(param_bag,destroy_obj_params,CallBackFn,user_ctx);
        }
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status 0X%X", status));

    NAV_LOG_EXIT();
    return status;
}

#endif /* MRDVR_SRS_CLIENT */

/******************************************************************************
 *
 *  Function Name : NAVIGATOR_API_GetDRMTagFromUDN
 *
 ******************************************************************************/
 /*!
 *     \brief This function is used to DRM TAG from device UDN
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_GetDRMTagFromUDN
              (NAV_OUT     NAV_ULONG *DRM_Tag,
               NAV_IN      NAV_UBYTE *udn)

{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_GetDRMTagFromUDN");
    NAV_LOG_ENTRY();
    if(DRM_Tag == NULL || udn == NULL)
    {
         NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Invalid Input params"));
    }
    else if( UPNP_GetSacSessionIdFromUDN(DRM_Tag,udn)!= UPNP_CA_STATUS_OK)
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "UPNP_GetSessionHandleFromUDN failed"));
        status = NAV_STATUS_NOT_OK;
    }
    else
    {
        status = NAV_STATUS_OK;
    }
    NAV_LOG_EXIT();
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status %i", status));
    return status;

}

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_GetDeviceInfoByUDN
*
******************************************************************************/
/*!
 *  \brief      List all cached devices
 *
 *  \param[out] device_list
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured.
 *
 ******************************************************************************/
NAV_API_STATUS  NAVIGATOR_API_GetDeviceInfoByUDN( NAV_UBYTE *device_udn , NAV_OUT NAV_DEVICE *device_info )
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAVIGATOR_API_GetDeviceInfoByUDN");
    NAV_LOG_ENTRY();

    status= NAV_DeviceList_GetDeviceInfoByUDN( device_udn , device_info );

    NAV_LOG_EXIT();
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status %i", status));

    return status;
}

