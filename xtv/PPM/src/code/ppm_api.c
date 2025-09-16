/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : API interfaces Implementation
*  File Name           : ppm_api.c
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : Implementation of PPM API interfaces.
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* cmcf, for logging */
#include "diag_common.h"
#include "diag_log.h"


/* API includes */
#include "apippm.h"

/* Internal Includes */
#include "ppm_internal.h"
#include "ppm_request.h"
#include "ppm_task.h"
#include "ppm_log.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/
#define PPM_INITIALISED_ONCE             (1U)
#define PPM_INVALID_NUM_PARAMS           (0U)
#define PPM_INVALID_USER_TAG             (0U)
#define PPM_INVALID_EVENT                (0U)

static bool f_ppm_init = false;
static uint32_t f_ppm_api_init_count;

/* Function Definitions */
/******************************************************************************
*  Function Name : PPM_Init
******************************************************************************/
/*!
*  \brief         This API Initialize PPM Component interfaces. This should be
*                 called before any call made to the PPM Component.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_API_STATUS_OK - successful
*                 PPM_API_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_API_STATUS PPM_Init(void)
{
    PPM_API_STATUS api_status = PPM_API_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_Init"));
    PPM_LOG_FN_ENTRY();

    if (f_ppm_init == false)
    {
        if (PPM_API_STATUS_OK ==
            (api_status = PPM_Initialise()))
        {
            f_ppm_init = true;
        }
    }
    else
    {
        PPM_LOG_ERROR(("PPM_Init Already Initialized"));
        api_status = PPM_API_STATUS_ALREADY_INTIALIZED;
    }

    return api_status;

    PPM_LOG_FN_EXIT(api_status);
}

/******************************************************************************
*  Function Name : PPM_API_Init
******************************************************************************/
/*!
*  \brief         This API Initialize PPM Component interfaces. This should be
*                 called before any call made to the PPM Component.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_API_STATUS_OK - successful
*                 PPM_API_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_API_STATUS PPM_API_Init(void)
{
    PPM_API_STATUS api_status = PPM_API_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_API_Init"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (!f_ppm_init)
        {
            api_status = PPM_API_STATUS_UNINTIALIZED;
            break;
        }

        if (f_ppm_api_init_count)
        {
            api_status = PPM_API_STATUS_ALREADY_INTIALIZED;
            break;
        }
        api_status = PPM_API_STATUS_OK;

    } while(0);

    if ((PPM_API_STATUS_OK == api_status) ||
        (PPM_API_STATUS_ALREADY_INTIALIZED == api_status))
    {
        f_ppm_api_init_count++;
    }

    PPM_LOG_FN_EXIT(api_status);
    return api_status;
}

/******************************************************************************
*  Function Name : PPM_API_Terminate
******************************************************************************/
/*!
*  \brief         This interface will terminate the PPM interface.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_API_STATUS_OK - successful
*                 PPM_API_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_API_STATUS PPM_API_Terminate(void)
{
    PPM_API_STATUS api_status = PPM_API_STATUS_NOT_OK;
    bool iteration_flag = false;

    PPM_DECLARE_FUNCTION(("PPM_API_Terminate"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (!f_ppm_api_init_count)
        {
            api_status = PPM_API_STATUS_UNINTIALIZED;
            break;
        }

        if (f_ppm_api_init_count > PPM_INITIALISED_ONCE)
        {
            api_status = PPM_API_STATUS_OK;
            break;
        }

        api_status = PPM_API_STATUS_OK;

    } while(iteration_flag);

    if (PPM_API_STATUS_OK == api_status)
    {
        f_ppm_api_init_count--;
    }

    PPM_LOG_FN_EXIT(api_status);
    return api_status;
}

/******************************************************************************
*  Function Name : PPM_API_RegisterClient
******************************************************************************/
/*!
*  \brief         This is Registration of Client with PPM library. Before making
*                 any PPM request client must register. And the registered handle
*                 should be passed to all the PPM request.
*
*  \param[in]     client_name - Name of the client only used for debugging purposes
*  \param[out]    client_handle - The registered Client handle will be returned from
*                                 PPM as output parameter
*
*  \return        PPM_API_STATUS_OK - successful
*                 PPM_API_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_API_STATUS PPM_API_RegisterClient(const char *client_name, PPM_API_CLIENT_HANDLE *client_handle)
{
    PPM_API_STATUS api_status = PPM_API_STATUS_NOT_OK;
    PPM_API_CLIENT_HANDLE l_client_handle = PPM_API_INVALID_HANDLE;

    PPM_DECLARE_FUNCTION(("PPM_API_RegisterClient"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == client_name) || (NULL == client_handle))
    {
        api_status = PPM_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        l_client_handle = PPM_CreateClientInstance(client_name);

        if (PPM_API_INVALID_HANDLE != l_client_handle)
        {
            *client_handle = l_client_handle;
            api_status = PPM_API_STATUS_OK;
        }
    }

    PPM_LOG_FN_EXIT(api_status);
    return(api_status);
}

/******************************************************************************
*  Function Name : PPM_API_UnRegisterClient
******************************************************************************/
/*!
*  \brief         This is DeRegisteration of Client with  PPM library.
*
*  \param[in]     client_handle - The registered Client handle will be passed as
*                                 Input Parameter.
*
*  \return        PPM_API_STATUS_OK - successful
*                 PPM_API_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_API_STATUS PPM_API_UnRegisterClient(PPM_API_CLIENT_HANDLE client_handle)
{
    PPM_API_STATUS api_status = PPM_API_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_API_UnRegisterClient"));
    PPM_LOG_FN_ENTRY();

    if (PPM_API_INVALID_HANDLE == client_handle)
    {
        api_status = PPM_API_STATUS_INVALID_PARAMETER;
    }
    else if (PPM_INT_STATUS_OK != PPM_DestroyClientInstance(client_handle))
    {
        api_status = PPM_API_STATUS_NOT_OK;
    }
    else
    {
        api_status = PPM_API_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(api_status);
    return(api_status);
}

/******************************************************************************
*  Function Name : PPM_API_CreateRequest
******************************************************************************/
/*!
*  \brief         Creating the request with the type of operation client is going
*                 to perform, this function will give a request handle, using that
*                 handle client has to set params and execute the request.
*
*  \param[in]     client_handle - The registered Client handle will be passed as
*                                 Input Parameter.
*  \param[in]     request_operation_type - what operation clients wants to perform.
*  \param[out]    request_handle - Handle created for the request.
*
*  \return        PPM_API_STATUS_OK     - successful
*                 PPM_API_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_API_STATUS PPM_API_CreateRequest(
                                PPM_API_CLIENT_HANDLE           client_handle,
                                PPM_API_REQUEST_OPERATION_TYPE  request_operation_type,
                                PPM_API_REQUEST_HANDLE         *request_handle)
{
    PPM_API_STATUS api_status = PPM_API_STATUS_NOT_OK;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_API_CreateRequest"));
    PPM_LOG_FN_ENTRY();

    if (PPM_INT_STATUS_OK != PPM_ValidateClientHandle(client_handle))
    {
        int_status = PPM_INT_STATUS_INVALID_HANDLE;
        PPM_LOG_ERROR(("Invalid HANDLE"));
    }
    else if ((NULL == request_handle) ||
             ((request_operation_type <= PPM_API_REQUEST_OPERATION_TYPE_START) ||
              (request_operation_type >= PPM_API_REQUEST_OPERATION_TYPE_END)))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("Invalid PARAMETER"));
    }
    else
    {
        int_status = PPM_CreateRequest(client_handle, request_operation_type, request_handle);
        PPM_LOG_INFO(("PPM_CreateRequest int_status = %x", int_status));
    }

    api_status = PPM_GetAPIStatus(int_status);

    PPM_LOG_FN_EXIT(api_status);
    return(api_status);
}

/******************************************************************************
*  Function Name : PPM_API_SetParameters
******************************************************************************/
/*!
*  \brief         To set all the parameters needed to execute the request.
*
*  \param[in]     request_handle - request handle got during PPM_API_CreateRequest()
*  \param[in]     no_of_params - no of parametes being set.
*  \param[in]     params - list of params info.
*
*  \return        PPM_API_STATUS_OK - successful
*                 PPM_API_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_API_STATUS PPM_API_SetParameters(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                uint32_t                        no_of_params,
                                PPM_API_PARAMETER              *params)
{
    PPM_API_STATUS api_status = PPM_API_STATUS_NOT_OK;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_API_SetParameters"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == params) ||
        (PPM_API_INVALID_HANDLE == request_handle) ||
        (PPM_INVALID_NUM_PARAMS == no_of_params))

    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        int_status = PPM_SetParameters(request_handle, no_of_params, params);
    }

    api_status = PPM_GetAPIStatus(int_status);

    PPM_LOG_FN_EXIT(api_status);
    return(api_status);
}

/******************************************************************************
*  Function Name : PPM_API_ExecuteRequest
******************************************************************************/
/*!
*  \brief         Following steps to to be done to execute the request.
*                 1) User has to create the request using #PPM_API_CreateRequest
*                 2) Set All the parameters needed to execute the request using
*                    #PPM_API_SetParameters.
*                 3) Execute the request using this interface.
*
*  \param[in]     request_handle - request handle got during PPM_API_CreateRequest()
*  \param[in]     user_tag - user tag which will be given back in the execution
*                            response listener.
*  \param[in]     exe_listener - execution response listener which will be called
*                                by PPM once execution is done.
*
*  \return        PPM_API_STATUS_OK - successful
*                 PPM_API_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_API_STATUS PPM_API_ExecuteRequest(PPM_API_REQUEST_HANDLE              request_handle,
                                      void*                               user_tag,
                                      PPM_API_EXECUTION_RESPONSE_LISTENER exe_listener)
{
    PPM_API_STATUS api_status = PPM_API_STATUS_NOT_OK;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_API_ExecuteRequest"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == exe_listener) ||
        (PPM_INVALID_USER_TAG == user_tag) ||
        (PPM_API_INVALID_HANDLE == request_handle))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        int_status = PPM_ExecuteRequest(request_handle, user_tag, exe_listener);
    }

    api_status = PPM_GetAPIStatus(int_status);

    PPM_LOG_FN_EXIT(api_status);
    return(api_status);
}

/******************************************************************************
*  Function Name : PPM_API_DestroyRequest
******************************************************************************/
/*!
*  \brief         1) Destroys created/executed request.
*                 2) Client can not destroy the request During the execution
*                 3) Releases all the resources associated with the
*                    request_handle internally by PPM.
*                 4) Destroying the request_handle will not do anything with
*                    conflict handle.
*
*  \param[in]     request_handle - request handle which client got in
*                                  #PPM_API_CreateRequest
*
*  \return        PPM_API_STATUS_OK - successful
*                 PPM_API_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_API_STATUS PPM_API_DestroyRequest(PPM_API_REQUEST_HANDLE request_handle)
{
    PPM_API_STATUS api_status = PPM_API_STATUS_NOT_OK;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_API_DestroyRequest"));
    PPM_LOG_FN_ENTRY();

    if (PPM_API_INVALID_HANDLE == request_handle)
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        int_status = PPM_DestroyRequest(request_handle);
    }

    api_status = PPM_GetAPIStatus(int_status);

    PPM_LOG_FN_EXIT(api_status);
    return(api_status);
}

/******************************************************************************
*  Function Name : PPM_API_RegisterNotificationListener
******************************************************************************/
/*!
*  \brief         Register a listener which will be called for notifying the
*                 booking updations like booking added, cancelled, updated.
*
*  \param[in]     client_handle   - Handle of the client.
*  \param[in]     update_listener - Update Listener function to be called for
*                                   notifying the updations.
*
*  \return        PPM_API_STATUS_OK - successful
*                 PPM_API_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_API_STATUS PPM_API_RegisterNotificationListener(
                                PPM_API_CLIENT_HANDLE           client_handle,
                                PPM_API_NOTIFICATION_LISTENER   notification_listener)
{
    PPM_API_STATUS api_status = PPM_API_STATUS_NOT_OK;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_API_RegisterNotificationListener"));
    PPM_LOG_FN_ENTRY();

    if ((PPM_API_INVALID_HANDLE == client_handle) ||
        (NULL == notification_listener))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        int_status =
            PPM_RegisterNotificationListener(client_handle,
                                             notification_listener);
    }

    api_status = PPM_GetAPIStatus(int_status);

    PPM_LOG_FN_EXIT(int_status);
    return(api_status);
}

/******************************************************************************
*  Function Name : PPM_API_PostExtEvent
******************************************************************************/
/*!
*  \brief         This function will post an external event to PPM task.
*
*  \param[in]     event     - External event that is to be posted to PPM task.
*  \param[in]     payload   - Payload for the event.
*  \param[in]     pl_length - Payload length.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_API_STATUS PPM_API_PostExtEvent(
                            uint32_t                            event,
                            const void                         *payload,
                            uint32_t                            pl_length)
{
    PPM_API_STATUS api_status = PPM_API_STATUS_NOT_OK;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_API_PostExtEvent"));
    PPM_LOG_FN_ENTRY();

    if (PPM_INVALID_EVENT == event)
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        int_status = PPM_PostExtEvent(event, payload, pl_length);
    }

    api_status = PPM_GetAPIStatus(int_status);

    PPM_LOG_FN_EXIT(api_status);
    return api_status;
}

