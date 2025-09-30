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

/* CORE DIAG interface file */

#ifndef COREDIAG_PANORAMA_API_H
#define COREDIAG_PANORAMA_API_H


#include "corediag_params_api.h"
/**
  * \mainpage  COREDIAG For Panorama-Remote Debugging
  * 
  * 
  * 
  * 
  */



/** \addtogroup COREDIAG_PANORAMA_API
  * \{
  */

/******************************************************************************
 * Function: COREDIAG_API_PARAM_GetParam_Value
 ******************************************************************************/
 /*!
 *
 * \brief      This function shall be called by Panorama Agent to get the value 
 *             of a specified parameter. This can be in 2 modes:
 *
 *             1. Synchronous Mode: The call to the Panorama Agent in the form
 *                of PANMW_M2P_GetParam_Response() or PANMW_M2P_Failure_Response()
 *                shall be made within the context of this API; before the API
 *                exit. The API in turn shall return. 
 *
 *             2. Asynchronous Mode: The API shall return with a value
 *                #COREDIAG_API_STATUS_GET_PARAM_IN_PROGRESS. When the component
 *                responsible for the specified parameter returns the value or
 *                failure, the response shall be passed to Panorama Agent via
 *                PANMW_M2P_GetParam_Response() or PANMW_M2P_Failure_Response().
 *
 * \param[in]  request_handle         #COREDIAG_API_REQ_H.
 *                                    To uniquely identify this request. This 
 *                                    handle shall be valid until 
 *                                    PANMW_M2P_GetParam_Response() or
 *                                    PANMW_M2P_Failure_Response() is called for 
 *                                    the request.
 *
 * \param[in]  param                  #COREDIAG_API_PARAM
 *                                    The parameter for which Panorama Agent is
 *                                    requesting the data.
 * \param[in]  indexed_instance_list  *int32_t
 *                                    Pointer to the list of instances for which
 *                                    the response is required.
 * \param[in]  num_instances          int32_t
 *                                    The number of instances as applicable to
 *                                    the pointer passed.
 *
 * \return     #COREDIAG_API_STATUS_INVALID_PARAMETER - If one or more parameters
 *              are invalid.
 *              For ex: pointers must be non-NULL; enumerations shall be within
 *              the boundary, any values that are passed shall be within
 *              the specified boundary.
 *
 *             #COREDIAG_API_STATUS_INVALID_HANDLE - If the handle that is passed
 *              as a part of this API is invalid.
 *
 *             #COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED - If this API is 
 *              called before the COREDIAG module has been initialised.
 *
 *             #COREDIAG_API_STATUS_REQUEST_HANDLE_ALREADY_EXISTS - If there is
 *              already a request with the same handle value.
 *
 *             #COREDIAG_API_STATUS_GET_PARAM_SUCCESS - In case of a successful
 *              call in synchronous mode.
 *
 *             #COREDIAG_API_STATUS_GET_PARAM_PARAM_NOT_AVAILABLE - In case, the
 *              requested param in not available in the COREDIAG list of params
 *              supported.
 *
 *             #COREDIAG_API_STATUS_GET_PARAM_VALUE_NOT_AVAILABLE - If the 
 *              component responsible for the parameter returns no data available.
 *
 *             #COREDIAG_API_STATUS_GET_PARAM_FAILED - If the component 
 *              responsible for the parameter returns error or failed or any
 *              other status.
 *
 *             #COREDIAG_API_STATUS_GET_PARAM_IN_PROGRESS - In case of 
 *              asynchronous mode of request.
 *
 *             #COREDIAG_API_STATUS_GET_PARAM_MAX_REQUESTS_REACHED - In case,
 *              there are maximum number of requests already in Queue.
 *
 ******************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_GetParam_Value( 
                                COREDIAG_API_REQ_H request_handle, 
                                COREDIAG_API_PARAM param, 
                                int32_t *indexed_instance_list,
                                int32_t num_instances );


/******************************************************************************
 * Function: COREDIAG_API_PARAM_SetParam_Value
 ******************************************************************************/
 /*!
 *
 * \brief      This function shall be called by Panorama Agent to set the value 
 *             of a specified parameter. This can be in 2 modes:
 *
 *             1. Synchronous Mode: The call to the Panorama Agent in the form
 *                of PANMW_M2P_SetParam_Response() or PANMW_M2P_Failure_Response()
 *                shall be made within the context of this API; before the API
 *                exit. The API in turn shall return 
 *
 *             2. Asynchronous Mode: The API shall return with a value
 *                #COREDIAG_API_STATUS_SET_PARAM_IN_PROGRESS. When the component
 *                responsible for the specified parameter returns the value or
 *                failure, the response shall be passed to Panorama Agent via
 *                PANMW_M2P_SetParam_Response() or PANMW_M2P_Failure_Response().
 *
 * \param[in]  request_handle         #COREDIAG_API_REQ_H. 
 *                                    To uniquely identify this request. This
 *                                    handle shall be valid until 
 *                                    PANMW_M2P_SetParam_Response() or
 *                                    PANMW_M2P_Failure_Response() is called for 
 *                                    the request.
 *
 * \param[in]  param                  #COREDIAG_API_PARAM
 *                                    The parameter for which Panorama Agent is
 *                                    trying to set the data.
 * \param[in]  indexed_instance_list  *int32_t
 *                                    Pointer to the list of instances for which
 *                                    the response is required.
 * \param[in]  param_value            *#COREDIAG_API_PARAMETER_VALUE
 *                                    Pointer to the array of values to be set.
 *                                    The type of data to access shall be based
 *                                    on the parameter type.
 * \param[in]  num_instances          int32_t
 *                                    The number of instances as applicable to
 *                                    the pointer passed.
 *
 * \return     #COREDIAG_API_STATUS_INVALID_PARAMETER - If one or more parameters
 *              are invalid.
 *              For ex: pointers must be non-NULL; enumerations shall be within
 *              the boundary, any values that are passed shall be within
 *              the specified boundary.
 *
 *             #COREDIAG_API_STATUS_INVALID_HANDLE - If the handle that is passed
 *              as a part of this API is invalid.
 *
 *             #COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED - If this API is 
 *              called before the COREDIAG module has been initialised.
 *
 *             #COREDIAG_API_STATUS_REQUEST_HANDLE_ALREADY_EXISTS - If there is
 *              already a request with the same handle value.
 *
 *             #COREDIAG_API_STATUS_SET_PARAM_SUCCESS - In case of a successful
 *              call in synchronous mode.
 *
 *             #COREDIAG_API_STATUS_SET_PARAM_PARAM_NOT_AVAILABLE - In case, the
 *              requested param in not available in the COREDIAG list of params
 *              supported.
 *
 *             #COREDIAG_API_STATUS_SET_PARAM_FAILED - If the component 
 *              responsible for the parameter returns error or failed or any
 *              other status.
 *
 *             #COREDIAG_API_STATUS_SET_PARAM_IN_PROGRESS - In case of 
 *              asynchronous mode of request.
 *
 *             #COREDIAG_API_STATUS_SET_PARAM_MAX_REQUESTS_REACHED - In case,
 *              there are maximum number of requests already in Queue.
 *
 ******************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_SetParam_Value( 
                                COREDIAG_API_REQ_H request_handle, 
                                COREDIAG_API_PARAM param, 
                                int32_t *indexed_instance_list, 
                                COREDIAG_API_PARAMETER_VALUE *param_value,
                                int32_t num_instances );


/******************************************************************************
 * Function: COREDIAG_API_ACTION_Send_Command
 ******************************************************************************/
 /*!
 *
 * \brief      This function shall be called by Panorama Agent to perform a 
 *             certain action on the box. This can be in 2 modes:
 *
 *             1. Synchronous Mode: The call to the Panorama Agent in the form
 *                of PANMW_M2P_Cmd_Response() shall be made within the context of 
 *                this API; before the API  exit. The API in turn shall return.
 *
 *             2. Asynchronous Mode: The API shall return with a value
 *                #COREDIAG_API_STATUS_DO_ACTION_IN_PROGRESS. When the component
 *                responsible to take the action for the specified parameter 
 *                returns the response, it shall be propagated to Panorama Agent
 *                via PANMW_M2P_Cmd_Response().
 *             Note: In both the modes, there will be no response sent for Action
 *                   type = REBOOT.
 *
 * \param[in]  request_handle         #COREDIAG_API_REQ_H.
 *                                    To uniquely identify this request. This
 *                                    handle shall be valid until 
 *                                    PANMW_M2P_Cmd_Response() or
 *                                    PANMW_M2P_Failure_Response() is called for 
 *                                    the request.
 *
 * \param[in]  command                *char
 *                                    The parameter for which Panorama Agent is
 *                                    trying to set the data.
 * \param[in]  attribute_list         *#COREDIAG_API_ATTRIBUTE_OBJECT
 *                                    Pointer to the list of attribute objects
 *                                    applicable to the command sent.
 * \param[in]  attribute_count        uint32_t
 *                                    The number of attributes.
 *
 * \return     #COREDIAG_API_STATUS_INVALID_PARAMETER - If one or more parameters
 *              are invalid.
 *              For ex: pointers must be non-NULL; enumerations shall be within
 *              the boundary, any values that are passed shall be within
 *              the specified boundary.
 *
 *             #COREDIAG_API_STATUS_INVALID_HANDLE - If the handle that is passed
 *              as a part of this API is invalid.
 *
 *             #COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED - If this API is 
 *              called before the COREDIAG module has been initialised.
 *
 *             #COREDIAG_API_STATUS_REQUEST_HANDLE_ALREADY_EXISTS - If there is
 *              already a request with the same handle value.
 *
 *             #COREDIAG_API_STATUS_ACTION_SUCCESS - In case of a successful
 *              call in synchronous mode.
 *
 *             #COREDIAG_API_STATUS_ACTION_PARAM_NOT_AVAILABLE - In case, the
 *              requested param in not available in the COREDIAG list of params
 *              supported.
 *
 *             #COREDIAG_API_STATUS_ACTION_FAILED - If the component 
 *              responsible for the parameter returns error or failed or any
 *              other status.
 *
 *             #COREDIAG_API_STATUS_ACTION_IN_PROGRESS - In case of 
 *              asynchronous mode of request.
 *
 *             #COREDIAG_API_STATUS_ACTION_MAX_REQUESTS_REACHED - In case,
 *              there are maximum number of requests already in Queue.
 *
 ******************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_ACTION_Send_Command(
                                COREDIAG_API_REQ_H request_handle, 
                                char *command,
                                COREDIAG_API_ATTRIBUTE_OBJECT *attribute_list, 
                                uint32_t attribute_count );


/******************************************************************************
 * Function: COREDIAG_API_PARAM_Value_Change_Notification_Enable
 ******************************************************************************/
 /*!
 *
 * \brief      This function shall be called by Panorama Agent to register a 
 *             specified parameter to be monitored. Once this API is called,
 *             COREDIAG shall inform Panorama Agent whenever there is a change 
 *             in the value of that parameter.
 *             This works in synchronous mode only.
 *
 * \param[in]  param                  #COREDIAG_API_PARAM. 
 *                                    The param that needs to be monitored.
 *
 * \param[in]  indexed_instance_list  *int32_t
 *                                    The pointer to the instances that needs to
 *                                    be monitored.
 *
 * \param[in]  num_instances          int32_t
 *                                    number of instances
 *
 *
 * \return     #COREDIAG_API_STATUS_INVALID_PARAMETER - If one or more parameters
 *              are invalid.
 *              For ex: pointers must be non-NULL; enumerations shall be within
 *              the boundary, any values that are passed shall be within
 *              the specified boundary.
 *
 *             #COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED - If this API is 
 *              called before the COREDIAG module has been initialised.
 *
 *             #COREDIAG_API_STATUS_PARAM_MONITOR_REGISTER_SUCCESS - In case of
 *              a successful registration of the param.
 *
 *             #COREDIAG_API_STATUS_PARAM_MONITOR_REGISTER_FAILED - All the 
 *              params are correct, but registration failed for some reason.
 *
 *             #COREDIAG_API_STATUS_PARAM_MONITOR_PARAM_NOT_AVAILABLE - In case,
 *              the param is not in the list of params registered with COREDIAG.
 *
 *             #COREDIAG_API_STATUS_PARAM_MONITOR_MAX_PARAMS_REACHED - In case,
 *              there are maximum number of requests already in Queue.
 *
 ******************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_Value_Change_Notification_Enable(
                                COREDIAG_API_PARAM param, 
                                int32_t *indexed_instance_list,
                                int32_t num_instances );


/******************************************************************************
 * Function: COREDIAG_API_PARAM_Value_Change_Notification_Disable
 ******************************************************************************/
 /*!
 *
 * \brief       This function shall be called by the Panorama Agent to disable
 *              the monitoring of the specified parameter which was registered
 *              earlier via #COREDIAG_API_PARAM_Value_Change_Notification_Enable
 *              This works in synchronous mode only.
 *
 * \param[in]  param                  #COREDIAG_API_PARAM. 
 *                                    The param that needs to be disabled.
 *
 * \param[in]  indexed_instance_list  *int32_t
 *                                    The pointer to the instances that needs to
 *                                    be monitored.
 *
 * \param[in]  num_instances          int32_t
 *                                    number of instances
 *
 * \return     #COREDIAG_API_STATUS_INVALID_PARAMETER - If one or more parameters
 *              are invalid.
 *              For ex: pointers must be non-NULL; enumerations shall be within
 *              the boundary, any values that are passed shall be within
 *              the specified boundary.
 *
 *             #COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED - If this API is 
 *              called before the COREDIAG module has been initialised.
 *
 *             #COREDIAG_API_STATUS_PARAM_NOT_AVAILABLE - If the parameter 
 *              specified as a part of the API is not found in COREDIAG'S internal
 *              list of parameters for the specified type of request.
 *
 *             #COREDIAG_API_STATUS_OK - Generic Success case. Returned only if
 *              there is no appropriate scenario specific success status that
 *              can be returned.
 *
 *             #COREDIAG_API_STATUS_NOT_OK - Something went wrong & if none of
 *              the scenario specific return status is applicable.
 *
 ******************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_Value_Change_Notification_Disable(
                                COREDIAG_API_PARAM param, 
                                int32_t *indexed_instance_list,
                                int32_t num_instances );


/******************************************************************************
 * Function: COREDIAG_API_PARAM_DriverThreshold_Enable
 ******************************************************************************/
 /*!
 *
 * \brief      This function shall be called by Panorama Agent to register a 
 *             specified parameter to be monitored for relational change in value 
 *             w.r.t to the reference value & the kind of relational change it
 *             requires. Once this API is called, COREDIAG shall inform Panorama
 *             Agent whenever the value goes above or below the specified value 
 *             as per the relation provided.
 *             This works in synchronous mode only.
 *
 * \param[in]  param                  #COREDIAG_API_PARAM. 
 *                                    The param that needs to be monitored.
 *
 * \param[in]  indexed_instance_list  *int32_t
 *                                    The pointer to the instances that needs to
 *                                    be monitored.
 *
 * \param[in]  num_instances          int32_t
 *                                    number of instances
 *
 * \param[in]  relation               #COREDIAG_API_RELATION
 *
 * \param[in]  param_threshold_value  #COREDIAG_API_PARAMETER_VALUE
 *
 *
 * \return     #COREDIAG_API_STATUS_INVALID_PARAMETER - If one or more parameters
 *              are invalid.
 *              For ex: pointers must be non-NULL; enumerations shall be within
 *              the boundary, any values that are passed shall be within
 *              the specified boundary.
 *
 *             #COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED - If this API is 
 *              called before the COREDIAG module has been initialised.
 *
 *             #COREDIAG_API_STATUS_PARAM_MONITOR_REGISTER_SUCCESS - In case of
 *              a successful registration of the param.
 *
 *             #COREDIAG_API_STATUS_PARAM_MONITOR_REGISTER_FAILED - All the 
 *              params are correct, but registration failed for some reason.
 *
 *             #COREDIAG_API_STATUS_PARAM_MONITOR_PARAM_NOT_AVAILABLE - In case,
 *              the param is not in the list of params registered with COREDIAG.
 *
 *             #COREDIAG_API_STATUS_PARAM_MONITOR_MAX_PARAMS_REACHED - In case,
 *              there are maximum number of requests already in Queue.
 *
 ******************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_DriverThreshold_Enable( 
                                COREDIAG_API_PARAM param, 
                                int32_t *indexed_instance_list,
                                int32_t num_instances,
                                COREDIAG_API_RELATION relation, 
                                COREDIAG_API_PARAMETER_VALUE *param_threshold_value );


/******************************************************************************
 * Function: COREDIAG_API_PARAM_DriverThreshold_Disable
 ******************************************************************************/
 /*!
 *
 * \brief       This function shall be called by the Panorama Agent to disable
 *              the monitoring of the specified parameter which was registered
 *              earlier via #COREDIAG_API_PARAM_DriverThreshold_Enable.
 *              This works in synchronous mode only.
 *
 * \param[in]  param                  #COREDIAG_API_PARAM. 
 *                                    The param that needs to be disabled.
 *
 * \param[in]  indexed_instance_list  *int32_t
 *                                    The pointer to the instances that needs to
 *                                    be monitored.
 *
 * \param[in]  num_instances          int32_t
 *                                    number of instances
 *
 * \return     #COREDIAG_API_STATUS_INVALID_PARAMETER - If one or more parameters
 *              are invalid.
 *              For ex: pointers must be non-NULL; enumerations shall be within
 *              the boundary, any values that are passed shall be within
 *              the specified boundary.
 *
 *             #COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED - If this API is 
 *              called before the COREDIAG module has been initialised.
 *
 *             #COREDIAG_API_STATUS_OK - Generic Success case. Returned only if
 *              there is no appropriate scenario specific success status that
 *              can be returned.
 *
 *             #COREDIAG_API_STATUS_NOT_OK - Something went wrong & if none of
 *              the scenario specific return status is applicable.
 *
 *             #COREDIAG_API_STATUS_PARAM_MONITOR_PARAM_NOT_AVAILABLE - In case,
 *              the param is not in the list of params registered with COREDIAG.
 *
 ******************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_DriverThreshold_Disable( 
                                COREDIAG_API_PARAM param, 
                                int32_t *indexed_instance_list,
                                int32_t num_instances );


/******************************************************************************
 * Function: COREDIAG_API_PARAM_GetNumInstances
 ******************************************************************************/
 /*!
 *
 * \brief      This function shall be called by the Panorama Agent to get the 
 *             number of instances available for the given parameter in the 
 *             specified dimension.
 *             The dimensions are always 1-based.
 *             This works in synchronous mode only.
 *             
 * \param[in]  param                  #COREDIAG_API_PARAM. 
 *                                    The param for which Panorama Agent is 
 *                                    seeking the instances.
 *
 * \param[in]  dimension              int32_t
 *                                    The dimension for which the Panorama Agent
 *                                    is seeking the instances.
 *
 * \param[out]  num_instances         int32_t
 *                                    The number of instances available for the
 *                                    specified parameter in the specified 
 *                                    dimension shall be filled in this parameter
 *                                    upong return from the API.
 *
 * \return     #COREDIAG_API_STATUS_INVALID_PARAMETER - If one or more parameters
 *              are invalid.
 *              For ex: pointers must be non-NULL; enumerations shall be within
 *              the boundary, any values that are passed shall be within
 *              the specified boundary.
 *
 *             #COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED - If this API is 
 *              called before the COREDIAG module has been initialised.
 *
 *             #COREDIAG_API_STATUS_PARAM_NOT_AVAILABLE - If the parameter 
 *              specified as a part of the API is not found in COREDIAG'S internal
 *              list of parameters for the specified type of request.
 *
 *             #COREDIAG_API_STATUS_NUM_INSTANCES_NOT_FOUND - If the number of 
 *              instances is not found for the given parameter. 
 *              Note: Instances in the context are always starting from 1
 *              (1-based).
 *
 *             #COREDIAG_API_STATUS_OK - Generic Success case. Returned only if
 *              there is no appropriate scenario specific success status that
 *              can be returned.
 *
 *             #COREDIAG_API_STATUS_NOT_OK - Something went wrong & if none of
 *              the scenario specific return status is applicable.
 * 
 ******************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_GetNumInstances( 
                                COREDIAG_API_PARAM param, 
                                int32_t dimension, 
                                int32_t *num_instances );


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
                                 uint32_t *pNumInstances);

/******************************************************************************
 * Function: COREDIAG_API_LIST_ParamList_Create
 ******************************************************************************/
 /*!
 *
 * \brief      This API shall be called by the Panorama Agent to initiate the
 *             get param request call for a set of parameters for multiple
 *             instances in a loop format. This will help reduce the latency in
 *             the overall system to pool the complete data & thereby optimise 
 *             the performance.
 *             This works in synchronous mode only.
 *
 * \param[in]  request_handle         #COREDIAG_API_REQ_H. 
 *                                    This handle shall be valid until 
 *                                    #COREDIAG_API_LIST_ParamList_Destroy is
 *                                    called.
 *
 * \param[in]  params                 #COREDIAG_API_PARAM. 
 *                                    The list of parameters that shall be 
 *                                    requested in a loop after exiting from this
 *                                    API.
 *
 * \param[in]  num_params             uint32_t
 *                                    The number of parameters that are passed.
 *
 *
 * \return     #COREDIAG_API_STATUS_INVALID_PARAMETER - If one or more parameters
 *              are invalid.
 *              For ex: pointers must be non-NULL; enumerations shall be within
 *              the boundary, any values that are passed shall be within
 *              the specified boundary.
 *
 *             #COREDIAG_API_STATUS_INVALID_HANDLE - If the handle that is passed
 *              as a part of this API is invalid.
 *
 *             #COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED - If this API is 
 *              called before the COREDIAG module has been initialised.
 *
 *             #COREDIAG_API_STATUS_REQUEST_HANDLE_ALREADY_EXISTS - If there is
 *              already a request with the same handle value.
 *
 *             #COREDIAG_API_STATUS_LIST_CREATE_SUCCESS - If creation of the list
 *              is successful.
 *
 *             #COREDIAG_API_STATUS_LIST_CREATE_NOT_SUPPORTED - If the
 *              corresponding component does not support this feature.
 *
 *             #COREDIAG_API_STATUS_LIST_CREATE_FAILED - Something went wrong
 *              internally to COREDAIG & creation of list failed.
 *
 *             #COREDIAG_API_STATUS_LIST_CREATE_PARAM_NOT_SUPPORTED - If one or
 *              more of the parameters asked for list creation is not supported.
 *
 ******************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_LIST_ParamList_Create( 
                                COREDIAG_API_REQ_H request_handle, 
                                COREDIAG_API_PARAM *params, 
                                uint32_t num_params );


/******************************************************************************
 * Function: COREDIAG_API_LIST_ParamList_Destroy
 ******************************************************************************/
 /*!
 *
 * \brief      This call shall be made by the Panorama Agent to indicate the end
 *             of get param requests for the list it had created earlier.
 *
 * \param[in]  request_handle         #COREDIAG_API_REQ_H.
 *                                     The list specific handle value.
 *
 * \return     #COREDIAG_API_STATUS_LIST_DESTROY_SUCCESS - If list destruction
 *              was successful.
 *
 *             #COREDIAG_API_STATUS_LIST_DESTROY_FAILED - If the list destruction
 *              failed for some unknown reason; within COREDIAG or inside the
 *              individual component.
 *
 *             #COREDIAG_API_STATUS_INVALID_HANDLE - If the handle that is passed
 *              as a part of this API is invalid.
 *
 *             #COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED - If this API is 
 *              called before the COREDIAG module has been initialised.
 *
 ******************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_LIST_ParamList_Destroy(
                                COREDIAG_API_REQ_H request_handle );


/******************************************************************************
 * Function: COREDIAG_API_ATTRIBUTE_Notify_Value
 ******************************************************************************/
 /*!
 *
 * \brief      This shall be called by the Panorama Agent to notify the value of
 *             the attribute that was requested earlier by the COREDIAG.
 *
 * \param[in]  attribute_code  - #COREDIAG_API_ATTRIBUTE_CODE
 * \param[in]  attribute_value - *#COREDIAG_API_ATTRIBUTE_VALUE
 *
 * \return     #COREDIAG_API_STATUS_INVALID_PARAMETER - If one or more parameters
 *              are invalid.
 *              For ex: pointers must be non-NULL; enumerations shall be within
 *              the boundary, any values that are passed shall be within
 *              the specified boundary.
 *
 *             #COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED - If this API is 
 *              called before the COREDIAG module has been initialised.
 *
 *             #COREDIAG_API_STATUS_OK - Generic Success case. Returned only if
 *              there is no appropriate scenario specific success status that
 *              can be returned.
 *
 *             #COREDIAG_API_STATUS_NOT_OK - Something went wrong & if none of
 *              the scenario specific return status is applicable.
 *
 ******************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_ATTRIBUTE_Notify_Value( 
                                COREDIAG_API_ATTRIBUTE_CODE attribute_code, 
                                COREDIAG_API_ATTRIBUTE_VALUE *attribute_value );

/** 
  * \}
   */


#endif /* #ifndef COREDIAG_PANORAMA_API_H */


