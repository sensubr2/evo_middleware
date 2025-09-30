/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <stdio.h>
#include "malloc.h"
#include "corediag_params_api.h"
#include "corediag_panorama_api.h"
#include "corediag_client.h"
#include "corediag_interfaces.h"
#include "corediag_internal.h"
#include "corediag_debug.h"

#include "panmw.h"


/*****************************************************************************
 *
 *  Function Name : COREDIAG_API_CLIENT_Register
 *  Description   : This is the function called by the client to register with 
                    CoreDiag. This function internally calls COREDIAG_CLIENT_Register
                    which performs the actual registration
 *  Parameters    : handler - the structure of function pointers maintained by each client
                    client_handle - the unique identifier generated for each client

 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_INVALID_PARAMETER
                    COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED
                    COREDIAG_API_STATUS_CLIENT_MAX_CLIENTS_REACHED
                    COREDIAG_API_STATUS_MAX_PARAMETERS_REACHED
                    COREDIAG_API_STATUS_CLIENT_REGISTER_FAILED
                    COREDIAG_API_STATUS_CLIENT_REGISTER_SUCCESS
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_CLIENT_Register(
                                COREDIAG_HANDLER_LIST handler,
                                COREDIAG_API_REQ_H *client_handle )
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    COREDIAG_MSG_ENTRY( "COREDIAG_API_CLIENT_Register" );

    do
    {
        if ( client_handle == NULL )
        {
            status = COREDIAG_API_STATUS_INVALID_PARAMETER;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }

        if ( IsCoreDiagInitialised() == false )
        {
            status = COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED;
            COREDIAG_ERR_SEVERE( " COREDIAG not yet initialised" );
            break;
        }

        if ( IsMaxActiveClientsReached() ==  true )
        {
            status = COREDIAG_API_STATUS_CLIENT_MAX_CLIENTS_REACHED;
            COREDIAG_ERR_SEVERE( " Max Active Clients reached" );
            break;
        }

        *client_handle = GetUniqueClientHandle();

        status = COREDIAG_CLIENT_Register( handler, *client_handle );

    } while ( 0 );

    COREDIAG_MSG_EXIT( "COREDIAG_API_CLIENT_Register",status );
    
    return ( status );
}

/*****************************************************************************
 *
 *  Function Name : COREDIAG_API_PARAM_GetParam_Value
 *  Description   : This is the function called by Panorama to get the value of 
                    the given paramter. This function internally calls 
                    COREDIAG_PARAM_GetParam_Value to get the value of the paramter.
 *  Parameters    : request_handle - the request handle for the request
                    param - the parameter whose value is to be obtained
                    indexed_instance_list - the array of instances of the parameter
                    num_instances - the number of instances for which the value is to
                    to be obtained

 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_INVALID_PARAMETER
                    COREDIAG_API_HANDLE_INVALID_HANDLE
                    COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED
                    COREDIAG_API_STATUS_REQUEST_HANDLE_ALREADY_EXISTS
                    COREDIAG_API_STATUS_GET_PARAM_PARAM_NOT_AVAILABLE
                    COREDIAG_API_STATUS_GET_PARAM_MAX_REQUESTS_REACHED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_GetParam_Value ( 
                                COREDIAG_API_REQ_H request_handle, 
                                COREDIAG_API_PARAM param, 
                                int32_t *indexed_instance_list,
                                int32_t num_instances )
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    COREDIAG_MSG_ENTRY( "COREDIAG_API_PARAM_GetParam_Value" );

    do
    {
        if ( ( indexed_instance_list == NULL ) ||
             ( num_instances == 0 ) ||
             ( num_instances > MAX_INSTANCES ) )
        {
            status = COREDIAG_API_STATUS_INVALID_PARAMETER;
            COREDIAG_ERR_SEVERE( " Invalid parameter " );
            break;
        }

        if ( request_handle == COREDIAG_API_HANDLE_INVALID_HANDLE )
        {
            status = COREDIAG_API_STATUS_INVALID_HANDLE;
            COREDIAG_ERR_SEVERE( " Invalid handle" );
            break;
        }

        if ( IsCoreDiagInitialised() == false )
        {
            status = COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED;
            COREDIAG_ERR_SEVERE( " COREDIAG not yet initialised" );
            break;
        }

        if ( IsRequestHandleRepeated(request_handle) == true )
        {
            status = COREDIAG_API_STATUS_REQUEST_HANDLE_ALREADY_EXISTS;
            COREDIAG_ERR_SEVERE( " Request Handle exists" );
            break;
        }
		/* No longer use since the 2D fix. GPV replaced with panorama code
        status = COREDIAG_PARAM_GetParam_Value( request_handle, 
                                                param, 
                                                indexed_instance_list,
                                                num_instances );
												*/
        
    } while ( 0 );

    COREDIAG_MSG_EXIT( "COREDIAG_API_PARAM_GetParam_Value",status );

    return ( status );
}


/*****************************************************************************
 *
 *  Function Name : COREDIAG_PARAM_SetParam_Value
 *  Description   : This is the function called by Panorama to set the value of 
                    the given paramter. This function internally calls 
                    COREDIAG_PARAM_SetParam_Value to set the value of the paramter. 
 *  Parameters    : request_handle - the request handle for the request
                    param - the parameter whose value is to be edited
                    indexed_instance_list - the array of instances of the parameter
                    param_value - the array of values to be set for each instance
                    num_instances - the number of instances for which the value 
                    is to be changed

 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_INVALID_PARAMETER
                    COREDIAG_API_HANDLE_INVALID_HANDLE
                    COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED
                    COREDIAG_API_STATUS_REQUEST_HANDLE_ALREADY_EXISTS
                    COREDIAG_API_STATUS_SET_PARAM_PARAM_NOT_AVAILABLE
                    COREDIAG_API_STATUS_SET_PARAM_MAX_REQUESTS_REACHED
                    COREDIAG_API_STATUS_SET_PARAM_IN_PROGRESS
                    COREDIAG_API_STATUS_SET_PARAM_SUCCESS
                    COREDIAG_API_STATUS_SET_PARAM_FAILED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_SetParam_Value( 
                                COREDIAG_API_REQ_H request_handle, 
                                COREDIAG_API_PARAM param, 
                                int32_t *indexed_instance_list, 
                                COREDIAG_API_PARAMETER_VALUE *param_value,
                                int32_t num_instances )
{
    
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    COREDIAG_MSG_ENTRY( "COREDIAG_API_PARAM_SetParam_Value" );

    do
    {
        if ( ( indexed_instance_list == NULL ) ||
             ( param_value == NULL ) ||
             ( num_instances == 0 ) ||
             ( num_instances > MAX_INSTANCES) )
        {
            status = COREDIAG_API_STATUS_INVALID_PARAMETER;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }

        if ( request_handle == COREDIAG_API_HANDLE_INVALID_HANDLE )
        {
            status = COREDIAG_API_STATUS_INVALID_HANDLE;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }

        if ( IsCoreDiagInitialised() == false )
        {
            status = COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED;
            COREDIAG_ERR_SEVERE( " COREDIAG not yet initialised" );
            break;
        }

        if ( IsRequestHandleRepeated(request_handle) == true )
        {
            status = COREDIAG_API_STATUS_REQUEST_HANDLE_ALREADY_EXISTS;
            COREDIAG_ERR_SEVERE( " Request Handle exists" );
            break;
        }

        status = COREDIAG_PARAM_SetParam_Value(request_handle, param, 
                                indexed_instance_list,param_value,num_instances);
        
    } while ( 0 );


    COREDIAG_MSG_EXIT( "COREDIAG_API_PARAM_SetParam_Value",status );
    return ( status );
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_ACTION_Send_Command
 *  Description   : This is the function called by Panorama to perform an action.
                    This function internally calls COREDIAG_ACTION_Send_Command
                    to perform the action
 *  Parameters    : request_handle - the request handle for the request
                    command - the command to be performed
                    attribute_list - unused
                    attribute_count - unused

 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_INVALID_PARAMETER
                    COREDIAG_API_HANDLE_INVALID_HANDLE
                    COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED
                    COREDIAG_API_STATUS_REQUEST_HANDLE_ALREADY_EXISTS
                    COREDIAG_API_STATUS_ACTION_PARAM_NOT_AVAILABLE
                    COREDIAG_API_STATUS_ACTION_MAX_REQUESTS_REACHED
                    COREDIAG_API_STATUS_ACTION_NOT_SUPPORTED
                    COREDIAG_API_STATUS_ACTION_IN_PROGRESS
                    COREDIAG_API_STATUS_ACTION_SUCCESS
                    COREDIAG_API_STATUS_ACTION_FAILED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_ACTION_Send_Command(
                                COREDIAG_API_REQ_H request_handle, 
                                char *command,
                                COREDIAG_API_ATTRIBUTE_OBJECT *attribute_list, 
                                uint32_t attribute_count )
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    COREDIAG_MSG_ENTRY( "COREDIAG_API_ACTION_Send_Command" );

    do
    {
        if ( ( command == NULL ) )
        {
            status = COREDIAG_API_STATUS_INVALID_PARAMETER;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }

        if ( request_handle == COREDIAG_API_HANDLE_INVALID_HANDLE )
        {
            status = COREDIAG_API_STATUS_INVALID_HANDLE;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }

        if ( IsCoreDiagInitialised() == false )
        {
            status = COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED;
            COREDIAG_ERR_SEVERE( " COREDIAG not yet initialised" );
            break;
        }

        if ( IsRequestHandleRepeated(request_handle) == true )
        {
            status = COREDIAG_API_STATUS_REQUEST_HANDLE_ALREADY_EXISTS;
            COREDIAG_ERR_SEVERE( " Request Handle exists" );
            break;
        }
    
        status = COREDIAG_ACTION_Send_Command(request_handle,command,attribute_list,attribute_count);
        
    } while ( 0 );


    COREDIAG_MSG_EXIT( "COREDIAG_API_ACTION_Send_Command",status );
    
    return ( status );
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_API_PARAM_Value_Change_Notification_Enable
 *  Description   : This is the function called by Panorama to indicate the it wants 
                    monitor the value of a parameter and wants to be notified every 
                    time there is a change in value. This function internally calls  
                    COREDIAG_PARAM_Value_Change_Notification_Enable to keep the 
                    parameter for monitoring when requested by the Panorama Agent.
 *  Parameters    : param - the parameter to be monitored for change of value 
                    indexed_instance_list - the array of instances of the parameter
                    num_instances - the number of instances for which the value is to
                    to be monitored
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_INVALID_PARAMETER
                    COREDIAG_API_HANDLE_INVALID_HANDLE
                    COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED
                    COREDIAG_API_STATUS_PARAM_MONITOR_MAX_PARAMS_REACHED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_Value_Change_Notification_Enable(
                                COREDIAG_API_PARAM param, 
                                int32_t *indexed_instance_list,
                                int32_t num_instances )
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    COREDIAG_MSG_ENTRY( "COREDIAG_API_PARAM_Value_Change_Notification_Enable" );

    do
    {
        if ( ( indexed_instance_list == NULL ) ||
             ( num_instances == 0 ) ||
             ( num_instances > MAX_INSTANCES) )
        {
            status = COREDIAG_API_STATUS_INVALID_PARAMETER;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }

        if ( IsCoreDiagInitialised() == false )
        {
            status = COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED;
            COREDIAG_ERR_SEVERE( " COREDIAG not yet initialised" );
            break;
        }
        
        status = COREDIAG_PARAM_Value_Change_Notification_Enable( param, 
                                indexed_instance_list, num_instances);

    } while ( 0 );

    COREDIAG_MSG_EXIT( "COREDIAG_API_PARAM_Value_Change_Notification_Enable",status );
    
    return ( status );
}

/*****************************************************************************
 *
 *  Function Name : COREDIAG_PARAM_Value_Change_Notification_Disable
 *  Description   : This is the function called by Panorama to indicate the it no
                    longer wants to monitor the value of a parameter.
                    This function internally calls  
                    COREDIAG_PARAM_Value_Change_Notification_Disable 
 *  Parameters    : param - the parameter to be monitored for change of value 
                    indexed_instance_list - the array of instances of the parameter
                    num_instances - the number of instances for which the value is to
                    to be monitored
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_INVALID_PARAMETER
                    COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_Value_Change_Notification_Disable(
                                COREDIAG_API_PARAM param, 
                                int32_t *indexed_instance_list,
                                int32_t num_instances )
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    COREDIAG_MSG_ENTRY( "COREDIAG_API_PARAM_Value_Change_Notification_Disable" );

    do
    {
        if ( ( indexed_instance_list == NULL ) ||
             ( num_instances == 0 ) || ( num_instances > MAX_INSTANCES )  )
        {
            status = COREDIAG_API_STATUS_INVALID_PARAMETER;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }

        if ( IsCoreDiagInitialised() == false )
        {
            status = COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED;
            COREDIAG_ERR_SEVERE( " COREDIAG not yet initialised" );
            break;
        }

        status = COREDIAG_PARAM_Value_Change_Notification_Disable(param,indexed_instance_list,num_instances);

    } while ( 0 );

    COREDIAG_MSG_EXIT( "COREDIAG_API_PARAM_Value_Change_Notification_Disable",status );
    
    return ( status );
}

/*****************************************************************************
 *
 *  Function Name : COREDIAG_API_PARAM_DriverThreshold_Enable
 *  Description   : This is the function called by Panorama to indicate the it 
                    wants to monitor the value of a parameter against a given 
                    threshold value and relation. This function internally calls  
                    COREDIAG_PARAM_DriverThreshold_Enable.
 *  Parameters    : param - the parameter to be monitored for change of value 
                    indexed_instance_list - the array of instances of the parameter
                    num_instances - the number of instances for which the value is to
                    to be monitored
                    relation - the relation to be maintained between the threshold
                    value and the parameter value
                    param_threshold_value - the threshhold value to be compared with
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_INVALID_PARAMETER
                    COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED
                    COREDIAG_API_STATUS_PARAM_MONITOR_PARAM_NOT_AVAILABLE
                    COREDIAG_API_STATUS_PARAM_MONITOR_MAX_PARAMS_REACHED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_DriverThreshold_Enable( 
                                COREDIAG_API_PARAM param, 
                                int32_t *indexed_instance_list,
                                int32_t num_instances,
                                COREDIAG_API_RELATION relation, 
                                COREDIAG_API_PARAMETER_VALUE *param_threshold_value )
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    COREDIAG_MSG_ENTRY( "COREDIAG_API_PARAM_DriverThreshold_Enable" );

    do
    {
        if ( ( indexed_instance_list == NULL ) ||
             ( num_instances == 0 ) ||
             ( param_threshold_value == NULL ) ||
             ( num_instances > MAX_INSTANCES ) )
        {
            status = COREDIAG_API_STATUS_INVALID_PARAMETER;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }

        if ( !( ( relation > COREDIAG_API_RELATION_START ) &&
                ( relation < COREDIAG_API_RELATION_END ) ) )
        {
            status = COREDIAG_API_STATUS_INVALID_PARAMETER;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }        

        if ( IsCoreDiagInitialised() == false )
        {
            status = COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED;
            COREDIAG_ERR_SEVERE( " COREDIAG not yet initialised" );
            break;
        }

        status = COREDIAG_PARAM_DriverThreshold_Enable(param,indexed_instance_list,
                                                       num_instances,relation,param_threshold_value);

    } while ( 0 );

    COREDIAG_MSG_EXIT( "COREDIAG_API_PARAM_DriverThreshold_Enable",status );
    
    return ( status );
}


/*****************************************************************************
 *
 *  Function Name : COREDIAG_PARAM_DriverThreshold_Disable
 *  Description   : This is the function called by Panorama to indicate the it 
                    no longer wants to monitor the value of a parameter. This 
                    function internally calls COREDIAG_PARAM_DriverThreshold_Disable
 *  Parameters    : param - the parameter to be monitored for change of value 
                    indexed_instance_list - the array of instances of the parameter
                    num_instances - the number of instances for which the value is to
                    to be monitored
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_INVALID_PARAMETER
                    COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_DriverThreshold_Disable( 
                                COREDIAG_API_PARAM param, 
                                int32_t *indexed_instance_list,
                                int32_t num_instances )
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    COREDIAG_MSG_ENTRY( "COREDIAG_API_PARAM_DriverThreshold_Disable" );

    do
    {
        if ( ( indexed_instance_list == NULL ) ||
             ( num_instances == 0 ) ||
             ( num_instances > MAX_INSTANCES ) )
        {
            status = COREDIAG_API_STATUS_INVALID_PARAMETER;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }

        if ( IsCoreDiagInitialised() == false )
        {
            status = COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED;
            COREDIAG_ERR_SEVERE( " COREDIAG not yet initialised" );
            break;
        }

        status = COREDIAG_PARAM_DriverThreshold_Disable(param,indexed_instance_list,num_instances);

    } while ( 0 );

    COREDIAG_MSG_EXIT( "COREDIAG_API_PARAM_DriverThreshold_Disable",status );
    
    return ( status );
}

/*****************************************************************************
 *
 *  Function Name : COREDIAG_PARAM_GetNumInstances
 *  Description   : This is the function called by Panorama to find the number 
                    of instances available for the parameter. Usually the instance
                    will be one. This function internally calls 
                    COREDIAG_PARAM_GetNumInstances. The number of instances of
                    the parameter is returned to the Panorama Agent.
 *  Parameters    : param - the parameter 
                    dimension - the dimension of the parameter (default = 0)
                    num_instances - the number of instances of the parameter
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED
                    COREDIAG_API_STATUS_INVALID_PARAMETER
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_GetNumInstances( 
                                COREDIAG_API_PARAM param, 
                                int32_t dimension, 
                                int32_t *num_instances )
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    COREDIAG_MSG_ENTRY( "COREDIAG_API_PARAM_GetNumInstances" );

    do
    {
        if ( num_instances == NULL )
        {
            status = COREDIAG_API_STATUS_INVALID_PARAMETER;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }

        if ( IsCoreDiagInitialised() == false )
        {
            status = COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED;
            COREDIAG_ERR_SEVERE( " COREDIAG not yet initialised" );
            break;
        }

        status = COREDIAG_PARAM_GetNumInstances(param, dimension,num_instances);

    } while ( 0 );

    COREDIAG_MSG_EXIT( "COREDIAG_API_PARAM_GetNumInstances",status );
    
    return ( status );
}


/*****************************************************************************
 *
 *  Function Name : COREDIAG_API_PARAM_GetInstanceRange
 *  Description   : This is the function called by Panorama to find the range 
                    of instances available for the parameter. Usually the instance
                    will be one. This function internally calls 
                    COREDIAG_PARAM_GetIndexRange. The range of instances of
                    the parameter is returned to the Panorama Agent.
 *  Parameters    : param - the parameter 
                    dimension - the dimension of the parameter (default = 0)
                    num_instances - the number of instances of the parameter
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED
                    COREDIAG_API_STATUS_INVALID_PARAMETER
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_GetInstanceRange
                                (COREDIAG_API_PARAM param, 
                                 int32_t dimension, 
                                 uint32_t *pFirstIndex, 
                                 uint32_t *pNumInstances)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    COREDIAG_MSG_ENTRY( "COREDIAG_API_PARAM_GetInstanceRange" );

    do
    {
        if (( pNumInstances == NULL ) || ( pFirstIndex == NULL ))
        {
            status = COREDIAG_API_STATUS_INVALID_PARAMETER;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }

        if ( IsCoreDiagInitialised() == false )
        {
            status = COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED;
            COREDIAG_ERR_SEVERE( " COREDIAG not yet initialised" );
            break;
        }

        status = COREDIAG_PARAM_GetInstanceRange(param, dimension,pFirstIndex,(int32_t*) pNumInstances); /* TODO change internal api's to uint32_t */

    } while ( 0 );

    COREDIAG_MSG_EXIT( "COREDIAG_API_PARAM_GetInstanceRange",status );
    
    return ( status );
}
/*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_ParamList_Create
 *  Description   : This is the function called by Panorama to create a list 
                    for the requested parameters.This function internally calls
                    COREDIAG_LIST_ParamList_Create. This is the function that 
                    creates a list for the requested parameters. 
 *  Parameters    : request_handle - the request handle for the list creation
                    params - the list of parameters 
                    num_params - the number of parameters
                    num_instances - the number of instances of the parameter
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_HANDLE_INVALID_HANDLE
                    COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED
                    COREDIAG_API_STATUS_INVALID_PARAMETER
                    COREDIAG_API_STATUS_LIST_CREATE_PARAM_NOT_SUPPORTED
                    COREDIAG_API_STATUS_LIST_CREATE_SUCCESS
                    COREDIAG_API_STATUS_LIST_CREATE_FAILED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_LIST_ParamList_Create( 
                                COREDIAG_API_REQ_H request_handle, 
                                COREDIAG_API_PARAM *params, 
                                uint32_t num_params )
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    COREDIAG_MSG_ENTRY( "COREDIAG_API_LIST_ParamList_Create" );

    do
    {
        if ( ( params == NULL ) ||
             ( num_params == 0 ) ||
             ( num_params > MAX_INSTANCES) )
        {
            status = COREDIAG_API_STATUS_INVALID_PARAMETER;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }

        if ( request_handle == COREDIAG_API_HANDLE_INVALID_HANDLE )
        {
            status = COREDIAG_API_STATUS_INVALID_HANDLE;
            COREDIAG_ERR_SEVERE( " Invalid handle" );
            break;
        }

        if ( IsCoreDiagInitialised() == false )
        {
            status = COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED;
            COREDIAG_ERR_SEVERE( " COREDIAG not yet initialised" );
            break;
        }

        status = COREDIAG_LIST_ParamList_Create(request_handle,params,num_params);

    } while ( 0 );

    COREDIAG_MSG_EXIT( "COREDIAG_API_LIST_ParamList_Create",status );
    
    return ( status );
}

/*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_ParamList_Destroy
 *  Description   : This is the function called by Panorama to destroy the list 
                    created for the requested parameters.This function internally 
                    calls COREDIAG_LIST_ParamList_Destroy. This is the function 
                    that destroys the list for the requested parameters. 
 *  Parameters    : request_handle - the request handle for the list destruction
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_HANDLE_INVALID_HANDLE
                    COREDIAG_API_STATUS_INVALID_PARAMETER
                    COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED
                    COREDIAG_API_STATUS_LIST_DESTROY_FAILED
                    COREDIAG_API_STATUS_LIST_DESTROY_SUCCESS
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_LIST_ParamList_Destroy(
                                COREDIAG_API_REQ_H request_handle )
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    COREDIAG_MSG_ENTRY( "COREDIAG_API_LIST_ParamList_Destroy" );

    do
    {
        if ( request_handle == COREDIAG_API_HANDLE_INVALID_HANDLE )
        {
            status = COREDIAG_API_STATUS_INVALID_HANDLE;
            COREDIAG_ERR_SEVERE( " Invalid handle" );
            break;
        }
        if ( IsCoreDiagInitialised() == false )
        {
            status = COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED;
            COREDIAG_ERR_SEVERE( " COREDIAG not yet initialised" );
            break;
        }
        status = COREDIAG_LIST_ParamList_Destroy(request_handle);

    } while ( 0 );

    COREDIAG_MSG_EXIT( "COREDIAG_API_LIST_ParamList_Destroy",status );
    
    return ( status );
}

/*****************************************************************************
 *
 *  Function Name : COREDIAG_API_ATTRIBUTE_Notify_Value
 *  Description   : This is the function called by Panorama to notify the value
                    of an attribute. This is not currently implemented.. 
 *  Parameters    : attribute_code - the attribute code
                    attribute_value - the value of the attribute
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_HANDLE_INVALID_HANDLE
                    COREDIAG_API_STATUS_INVALID_PARAMETER
                    COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED
                    COREDIAG_API_STATUS_NOT_SUPPORTED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_ATTRIBUTE_Notify_Value( 
                                COREDIAG_API_ATTRIBUTE_CODE attribute_code, 
                                COREDIAG_API_ATTRIBUTE_VALUE *attribute_value )
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    COREDIAG_MSG_ENTRY( "COREDIAG_API_ATTRIBUTE_Notify_Value" );

    do
    {
        if ( attribute_value == NULL )
        {
            status = COREDIAG_API_STATUS_INVALID_PARAMETER;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }

        if ( !( ( attribute_code > COREDIAG_API_ATTRIBUTE_CODE_START ) &&
                ( attribute_code < COREDIAG_API_ATTRIBUTE_CODE_END ) ) )
        {
            status = COREDIAG_API_STATUS_INVALID_HANDLE;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }

        if ( IsCoreDiagInitialised() == false )
        {
            status = COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED;
            COREDIAG_ERR_SEVERE( " COREDIAG not yet initialised" );
            break;
        }

        status = COREDIAG_ATTRIBUTE_Notify_Value();

    } while ( 0 );

    COREDIAG_MSG_EXIT( "COREDIAG_API_ATTRIBUTE_Notify_Value",status );
    
    return ( status );
}

/*****************************************************************************
 *
 *  Function Name : COREDIAG_API_CLIENT_Unregister
 *  Description   : This is the function called by the client to unregister with 
                    CoreDiag. This function internally calls COREDIAG_CLIENT_Unregister
                    which performs the actual unregistration. This is the function
                    called to unregister with CoreDiag. The client is identified 
                    based on the client handle.
 *  Parameters    : client_handle - the unique identifier generated for each client

 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_HANDLE_INVALID_HANDLE
                    COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED
                    COREDIAG_API_STATUS_UNREGISTRATION_FAILED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_CLIENT_Unregister(
                                COREDIAG_API_REQ_H client_handle )
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    COREDIAG_MSG_ENTRY( "COREDIAG_API_CLIENT_Unregister" );

    do
    {
        if ( client_handle == COREDIAG_API_HANDLE_INVALID_HANDLE )
        {
            status = COREDIAG_API_STATUS_INVALID_HANDLE;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }

        if ( IsCoreDiagInitialised() == false )
        {
            status = COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED;
            COREDIAG_ERR_SEVERE( " COREDIAG not yet initialised" );
            break;
        }

        status = COREDIAG_CLIENT_Unregister(client_handle);

    } while ( 0 );

    COREDIAG_MSG_EXIT( "COREDIAG_API_CLIENT_Unregister",status );
    
    return ( status );
}
#if 0
/*****************************************************************************
 *
 *  Function Name : COREDIAG_API_ACTION_RemoteConnection_Requested
 *  Description   : This is the function called by Panorama to request for a 
                    remote connection. This function is not currently implemented
 *  Parameters    : req_str - the string

 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_INVALID_PARAMETER
                    COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_ACTION_RemoteConnection_Requested( char* req_str )
{

    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    COREDIAG_MSG_ENTRY( "COREDIAG_API_ACTION_RemoteConnection_Requested" );

    do
    {
    
        if ( req_str == NULL )
        {
            status = COREDIAG_API_STATUS_INVALID_PARAMETER;
            COREDIAG_ERR_SEVERE( " Invalid parameter" );
            break;
        }

        if (  IsCoreDiagInitialised() == false )
        {
            status = COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED;
            COREDIAG_ERR_SEVERE( " COREDIAG not yet initialised" );
            break;
        }

        status = PANMW_M2P_NotifyRemoteServerConnectionRequested((const char *)req_str);
        
    }while (0);

    COREDIAG_MSG_EXIT( "COREDIAG_API_ACTION_RemoteConnection_Requested",status );

    return ( status );

}
#endif
