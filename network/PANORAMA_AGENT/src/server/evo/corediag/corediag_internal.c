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

#include "stdio.h"
#include "malloc.h"
#include "string.h"

#include "corediag_params_api.h"
#include "corediag_client.h"

#include "corediag_internal.h"
#include "corediag_debug.h"

#include "corediag_interfaces.h"

#include "dcf.h"
#include "pan_common.h"

#define VALIDATE_PTR_INSIDE_DO_LOOP( __PTR__, __STATUS__ )    \
    if ( __PTR__ == NULL )                                    \
    {                                                         \
        __STATUS__ = COREDIAG_API_STATUS_NOT_OK;              \
        COREDIAG_MESSAGE_ERROR("Null pointer \n" );                        \
        break;                                                \
    }
    
#define VALIDATE_PTR( __PTR__, __STATUS__ )    \
    if ( __PTR__ == NULL )                                    \
    {                                                         \
       __STATUS__ = COREDIAG_API_STATUS_NOT_OK;         \
       COREDIAG_MESSAGE_ERROR("Null pointer \n");        \
    }

#define VALIDATE_STATUS_INSIDE_DO_LOOP( _ACTUAL_, _EXPECTED_, _ERR_RETURN_ )  \
    if ( _ACTUAL_ != _EXPECTED_ )                     \
    {                                                 \
        _ACTUAL_ = _ERR_RETURN_;                      \
        COREDIAG_MESSAGE_ERROR("Function returns failure");        \
        break;                                        \
    }

#define INCREMENT_CLIENT_COUNT f_corediag_client_active_num_clients++;
#define DECREMENT_CLIENT_COUNT f_corediag_client_active_num_clients--;

static COREDIAG_REGISTERED_CLIENTS_INFO f_corediag_client_data[COREDIAG_CLIENT_MAX_NUM_ELEMENTS];

static uint16_t f_corediag_client_active_num_clients = 0;

static COREDIAG_PARAM_INFO f_param_list[COREDIAG_MAX_TOTAL_ELEMENTS];

bool IsParamMonitored(int param);
bool IsInstancesComplete(COREDIAG_PARAM_INFO* node);

static COREDIAG_API_STATUS COREDIAG_HANDLE_FindRequestHandleInList(COREDIAG_API_REQ_H request_handle,COREDIAG_LIST_TYPES list);

static COREDIAG_REGISTERED_CLIENTS_INFO* COREDIAG_CLIENT_GetFreeSlot( void );

static COREDIAG_REGISTERED_CLIENTS_INFO* COREDIAG_CLIENT_GetClient(COREDIAG_API_REQ_H param );

static void* COREDIAG_DATA_GetDataType(COREDIAG_API_PARAM param,
                             COREDIAG_API_ABSTRACT_DATA_STORAGE *data_value,
                             COREDIAG_API_ABSTRACT_DATATYPE *type,
                             uint8_t *ptr);

static COREDIAG_REGISTERED_CLIENTS_INFO* COREDIAG_CLIENT_GetClientByHandle(COREDIAG_API_REQ_H client_handle );

static COREDIAG_PARAM_INFO* COREDIAG_HANDLE_StoreHandle( COREDIAG_API_REQ_H request_handle );

static COREDIAG_API_STATUS COREDIAG_DetermineResponseStatus (COREDIAG_API_STATUS request_status,
                                        COREDIAG_API_REQ_H request_handle,
                                        COREDIAG_LIST_TYPES list, COREDIAG_API_STATUS progress, 
                                        COREDIAG_API_STATUS complete, COREDIAG_API_STATUS failed );

static void COREDIAG_NotifyThresholdForInteger ( COREDIAG_PARAM_MONITORING_NODE* pnode, int32_t* new_value, int instance[]);

static void COREDIAG_NotifyThresholdForUnsignedInteger ( COREDIAG_PARAM_MONITORING_NODE* pnode, uint32_t* new_value, int instance[]);

static void COREDIAG_NotifyThresholdForBoolean ( COREDIAG_PARAM_MONITORING_NODE* pnode, bool* new_value, int instance[]);

static void COREDIAG_NotifyThresholdForDateTime ( COREDIAG_PARAM_MONITORING_NODE* pnode, time_t* new_value, int instance[]);


 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_InitialiseClientParamLists
 *  Description   : Initialises the internal components of the CoreDiag module 
 *  Parameters    : None
 *  Returns       : None
 *
 *****************************************************************************/


void COREDIAG_LIST_InitialiseClientParamLists( void )
{    
    memset(f_corediag_client_data,0,(sizeof(f_corediag_client_data)));
    memset(f_param_list,0, sizeof(f_param_list));
}



 /*****************************************************************************
 *
 *  Function Name : GetUniqueClientHandle
 *  Description   : Generates a unique identifier by which each client can be 
                    identified. This is called when the client registers.
 *  Parameters    : None
 *  Returns       : unique_handle
 *
 *****************************************************************************/

COREDIAG_API_REQ_H GetUniqueClientHandle( void )
{
    static COREDIAG_API_REQ_H unique_handle = 0;
    
    COREDIAG_MESSAGE_LOG("GetUniqueClientHandle");
    
    unique_handle++;

    if ( unique_handle == COREDIAG_API_HANDLE_INVALID_HANDLE )
    {
        unique_handle = 1;
    }    

    return ( unique_handle );
    
}

 /*****************************************************************************
 *
 *  Function Name : IsMaxActiveClientsReached
 *  Description   : Checks if the number of clients registered has reached the 
                    maximum numer allowed.
 *  Parameters    : None
 *  Returns       : true - if maximum number of clients have registered.
                    false - if maximum number of clients hasnt registered.
 *
 *****************************************************************************/
 
bool IsMaxActiveClientsReached( void )
{
    bool ret_value = false;

    COREDIAG_FUNCTION_ENTRY("IsMaxActiveClientsReached");
    
    if ( f_corediag_client_active_num_clients == COREDIAG_CLIENT_MAX_NUM_ELEMENTS )
    {
        ret_value = true;
    }

    COREDIAG_FUNCTION_EXIT("IsMaxActiveClientsReached",ret_value);
    return ( ret_value );
}

 /*****************************************************************************
 *
 *  Function Name : IsParamMonitored
 *  Description   : Checks if the given parameter has been requested to be 
                    monitored. This is called whenever a notification function 
                    that denotes a change in the value of the parameter is 
                    being invoked
 *  Parameters    : param - parameter to be checked
 *  Returns       : true - if the parameter is being monitored.
                    false - if the parameter is not required to be monitored.
 *
 *****************************************************************************/

bool IsParamMonitored(int param)
{
    uint32_t parameter_index = 0;
    COREDIAG_PARAM_MONITORING_NODE *pnode = NULL;
    bool ret = true;
    COREDIAG_FUNCTION_ENTRY("IsParamMonitored");
   
    parameter_index = param % INDEX_SIZE;
    
    pnode = COREDIAG_LIST_FindMatchingNode(parameter_index,param);
    
    if (pnode == NULL)
    {
        ret = false;
    }

    COREDIAG_FUNCTION_EXIT("IsParamMonitored",ret);
    return ret;
}

 /*****************************************************************************
 *
 *  Function Name : IsInstancesComplete
 *  Description   : Checks if the all the instances of the given parameter 
                    has been serviced. This is called whenever a notification 
                    function that denotes a value has been set is 
                    being invoked. Only when all the instances are complete,
                    the request handle will be freed.
 *  Parameters    : node - the node with the information of the request made.
 *  Returns       : true - if all the instances are complete
                    false - if all the instances are not complete
 *
 *****************************************************************************/
bool IsInstancesComplete(COREDIAG_PARAM_INFO* node)
{
    bool ret = true;
    int32_t count = 0;
    
    COREDIAG_FUNCTION_ENTRY("IsInstancesComplete");
    
    for (count = 0; count < node->num_instances; count ++)
    {
        if (node->instance_info[count].is_serviced == false)
        {
            ret = false;
        }
    }
    COREDIAG_FUNCTION_EXIT("IsInstancesComplete",ret);
    return ret;
}

 /*****************************************************************************
 *
 *  Function Name : IsRequestHandleRepeated
 *  Description   : Checks if the request handle given for the particular request
                    is new or if its already existing. If the request handle is 
                    already existing, the function returns true. And the request 
                    will not be processed.
 *  Parameters    : request_handle - the identifier of the new request
 *  Returns       : true - if all the instances are complete
                    false - if all the instances are not complete
 *
 *****************************************************************************/
bool IsRequestHandleRepeated(COREDIAG_API_REQ_H request_handle)
{
    bool ret = false;
    uint32_t count = 0;
    
    COREDIAG_FUNCTION_ENTRY("IsRequestHandleRepeated");

    for ( count = 0; count < COREDIAG_MAX_TOTAL_ELEMENTS; count ++ )
    {
        if  ( ( f_param_list[count].is_slot_valid == true )  &&
               ( f_param_list[count].request_handle == request_handle ) &&
               ( f_param_list[count].request_paramater == COREDIAG_REQUEST_INDIVIDUAL ))
        {
            ret = true;
            break;
        }
    }
    COREDIAG_FUNCTION_EXIT("IsRequestHandleRepeated",ret);
    return ret;
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_CLIENT_GetFreeSlot
 *  Description   : Retrives a slot to store the information of the client 
                    registering with CoreDiag. Once a free slot is obtained,
                    all information pertaining to the client is stored here. 
 *  Parameters    : None
 *  Returns       : client_info - the structure containing the client information
 *
 *****************************************************************************/

static COREDIAG_REGISTERED_CLIENTS_INFO* COREDIAG_CLIENT_GetFreeSlot( void )
{
    uint8_t count;
    COREDIAG_REGISTERED_CLIENTS_INFO *client_info = NULL;
    
    COREDIAG_MESSAGE_LOG("COREDIAG_CLIENT_GetFreeSlot");
    
    for ( count = 0; count < COREDIAG_CLIENT_MAX_NUM_ELEMENTS; count++ )
    {
        if ( f_corediag_client_data[count].is_client_valid == false )
        {
            client_info = &(f_corediag_client_data[count]);
            break;            
        }
    }

    return ( client_info );
}
 /*****************************************************************************
 *
 *  Function Name : COREDIAG_CLIENT_GetClient
 *  Description   : Identifies the client registered with the given parameter.
                    This is called in cases where the client has to be found
                    based on the parameter. This function searched through all
                    the 3 lists maintained internally by CoreDiag, and finds the
                    client from the COREDIAG_REGISTERED_CLIENTS_INFO structure.
 *  Parameters    : param - the parameter against which the client has to be found
 *  Returns       : client_info - the structure containing the client information
 *
 *****************************************************************************/
static COREDIAG_REGISTERED_CLIENTS_INFO* COREDIAG_CLIENT_GetClient
                                                    (COREDIAG_API_PARAM param )
{
    COREDIAG_REGISTERED_CLIENTS_INFO *client_info = NULL;
    COREDIAG_LIST_TYPES list = COREDIAG_LIST_TYPES_START;
    COREDIAG_PARAM_NODE *pnode = NULL;
    
    COREDIAG_MESSAGE_LOG("COREDIAG_CLIENT_GetClient");
    
    for (list = COREDIAG_LIST_TYPES_GET_PARAM_LIST; list < COREDIAG_LIST_TYPES_END; list ++)
    {
        
        pnode = COREDIAG_PARAM_FindParamFromRegisteredList(list,param);     
        if ((pnode != NULL) && (pnode->client_info != NULL))
        {
            client_info = pnode->client_info;
            break;
        }
    }
     
    return (client_info);

}
 /*****************************************************************************
 *
 *  Function Name : COREDIAG_CLIENT_GetClientByHandle
 *  Description   : Identifies the client by the handle.
                    This is called when the client unregisters giving its
                    client handle. This function searches the list all the clients
                    registered and returns the client information.
 *  Parameters    : client_handle - the handle against which the client has to be found
 *  Returns       : client_info - the structure containing the client information
 *
 *****************************************************************************/
static COREDIAG_REGISTERED_CLIENTS_INFO* COREDIAG_CLIENT_GetClientByHandle
                                                        (COREDIAG_API_REQ_H client_handle)
{
    uint8_t count;
    COREDIAG_REGISTERED_CLIENTS_INFO *client_info = NULL;

    COREDIAG_MESSAGE_LOG("COREDIAG_CLIENT_GetClientByHandle");

    for ( count = 0; count < COREDIAG_CLIENT_MAX_NUM_ELEMENTS; count++ )
    {

        if (( f_corediag_client_data[count].is_client_valid == true ) &&
            (f_corediag_client_data[count].client_handle == client_handle))
        {
            client_info = &(f_corediag_client_data[count]);
            break;            
        }

    }

    return ( client_info );
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_DetermineResponseStatus
 *  Description   : Finds whether the request is in progress, completed successfully
                    or if it has failed, and updates the status accordingly to the
                    Panorama Agent. The function searches for the request handle.
                    If found , the function returns in progress/success.
                    If not found, the function returns success. 
                    If the input status is error, then function returns failure
 *  Parameters    : request_status - the status of the client function 
                    request_handle - the request handle
                    a - value to be returned if the request is in progress
                    b - value to be returned if the request has successed
                    c - value to be returned if the request is a failure
 *  Returns       : status - progress/success/failure
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_DetermineResponseStatus (COREDIAG_API_STATUS request_status,
                                        COREDIAG_API_REQ_H request_handle,
                                        COREDIAG_LIST_TYPES list, 
                                        COREDIAG_API_STATUS progress, 
                                        COREDIAG_API_STATUS complete, 
                                        COREDIAG_API_STATUS failed )
{
    COREDIAG_API_STATUS handle_status = COREDIAG_API_STATUS_OK;
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_OK;

    COREDIAG_FUNCTION_ENTRY("COREDIAG_DetermineResponseStatus");
   /*Search for the handle in the List */
   handle_status = COREDIAG_HANDLE_FindRequestHandleInList(request_handle,list);
   
    if ((request_status == COREDIAG_API_STATUS_OK) && 
        (handle_status == COREDIAG_API_STATUS_OK))
    {
         status = progress; /* Request is in progress */
    }
    else if ( handle_status == COREDIAG_API_STATUS_NOT_OK )
    {
        status = complete; /* Request is complete */
    }
    else if (request_status == COREDIAG_API_STATUS_NOT_OK )
    {
        status = failed; /*Request has failed */
    }
    COREDIAG_FUNCTION_EXIT("COREDIAG_DetermineResponseStatus",status);
    return (status);
}


 /*****************************************************************************
 *
 *  Function Name : COREDIAG_HANDLE_StoreHandle
 *  Description   : Stores the given input handle to the structure associated 
                    with each request. 
 *  Parameters    : request_handle - the handle to be stored for the request
 *  Returns       : the node with the request information
 *
 *****************************************************************************/
COREDIAG_PARAM_INFO* COREDIAG_HANDLE_StoreHandle( COREDIAG_API_REQ_H request_handle )
{
    COREDIAG_PARAM_INFO* ret_node = NULL;
    uint16_t indx = 0;
    uint16_t free_indx = COREDIAG_MAX_TOTAL_ELEMENTS;
    
    COREDIAG_MESSAGE_LOG("COREDIAG_HANDLE_StoreHandle");
    
    for ( indx = 0; indx < (COREDIAG_MAX_TOTAL_ELEMENTS); indx++ )
    {
        /*Searches for a free slot to store the request handle*/
        if ( ( f_param_list[indx].is_slot_valid == true ) &&
              ( f_param_list[indx].request_handle == request_handle ) )
        {
            ret_node = &( f_param_list[indx]);
            break;
        }
        else if ( ( f_param_list[indx].is_slot_valid == false ) &&
                   ( free_indx == COREDIAG_MAX_TOTAL_ELEMENTS ) )
        {
            free_indx = indx;
        }
    }
    /* If the request is a new one, return a new free slot */
    if ( ( ret_node == NULL ) &&
         ( free_indx < COREDIAG_MAX_TOTAL_ELEMENTS ) )
    {
        ret_node = &( f_param_list[free_indx]);
        ret_node->is_slot_valid = true;
        ret_node->request_handle = request_handle;

    }

    return ( ret_node );
}


 /*****************************************************************************
 *
 *  Function Name : COREDIAG_HANDLE_FindRequestHandleInList
 *  Description   : Searches for the request handle in the given list to validate 
                    the request handle and ensure it is associated with a unique
                    parameter               
 *  Parameters    : request_handle - the handle to be found
                    list - the type of list to be searched (set/get/action)
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_HANDLE_FindRequestHandleInList
                                (COREDIAG_API_REQ_H request_handle, 
                                 COREDIAG_LIST_TYPES list)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    uint32_t count = 0;

    COREDIAG_FUNCTION_ENTRY("COREDIAG_HANDLE_FindRequestHandleInList");

    for ( count = 0; count < COREDIAG_MAX_TOTAL_ELEMENTS; count ++ )
    {
        /*Searches among all the requests for validating the request handle*/
        if  ( ( f_param_list[count].is_slot_valid == true )  &&
              ( f_param_list[count].request_handle == request_handle ) &&
              ( f_param_list[count].param_list == list) )
        {
            
            status = COREDIAG_API_STATUS_OK;
            break;
        }
    }
    COREDIAG_FUNCTION_EXIT("COREDIAG_HANDLE_FindRequestHandleInList",status);
    return status;
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_HANDLE_FreeRequestHandle
 *  Description   : Searches for the request handle and when found makes the 
                    associated slot invalid. This is done after the request 
                    has been serviced.
 *  Parameters    : request_handle - the handle to be freed
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_INVALID_HANDLE
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_HANDLE_FreeRequestHandle
                                (COREDIAG_API_REQ_H request_handle)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_INVALID_HANDLE;

    uint32_t count = 0;

    COREDIAG_FUNCTION_ENTRY("COREDIAG_HANDLE_FreeRequestHandle"); 
   
    for (count = 0; count < COREDIAG_MAX_TOTAL_ELEMENTS; count ++)
    {
        /*Searches among all the requests for validating the request handle and frees it*/
        if ((f_param_list[count].is_slot_valid == true)
                 && (f_param_list[count].request_handle == request_handle))
        {
            f_param_list[count].is_slot_valid = false;
            f_param_list[count].request_paramater = COREDIAG_REQUEST_UNINITIALISED;
            status = COREDIAG_API_STATUS_OK;
            break;
        }
    }
    COREDIAG_FUNCTION_EXIT("COREDIAG_HANDLE_FreeRequestHandle",status);
    return ( status );
}


 /*****************************************************************************
 *
 *  Function Name : COREDIAG_DATA_GetDataType
 *  Description   : Accepts the parameter as the input and returns the data type
                    as well as the memory location for the value of the data.
 *  Parameters    : param - the parameter
                    data_value - the address to which the data is to be written
                    type - the data type of the parameter
                    ptr - the memory location in case of a string data
 *  Returns       : the address to which the data is to be written
 *
 *****************************************************************************/                             
static void* COREDIAG_DATA_GetDataType(COREDIAG_API_PARAM param,
                             COREDIAG_API_ABSTRACT_DATA_STORAGE *data_value,
                             COREDIAG_API_ABSTRACT_DATATYPE *type,
                             uint8_t *ptr)
{
   
    void* ret_value = NULL;
	PAN_DATATYPE_t pan_type = DCF_GetParamType((PAN_PARAM) param, true);
    switch ( pan_type )
    {

       /*32_BITS_INTEGER*/
       case    PAN_DATATYPE_int32:
            if (type != NULL)
            {
                *type = COREDIAG_API_ABSTRACT_DATATYPE_32_BITS_INTEGER;
            }
            if (data_value != NULL)
            {
                ret_value = (void*)&(data_value->int32);
            }
            break;

        /*32_BITS_UNSIGNED_INTEGER*/
        case    PAN_DATATYPE_uint32:
            if (type != NULL)
            {
                *type = COREDIAG_API_ABSTRACT_DATATYPE_32_BITS_UNSIGNED_INTEGER;
            }
            if (data_value != NULL)
            {
                ret_value = &(data_value->uint32);
            }
            break;

        /*BOOLEAN*/
        case    PAN_DATATYPE_boolean    :
            if (type != NULL)   
            {
                *type = COREDIAG_API_ABSTRACT_DATATYPE_BOOLEAN;
            }
            if (data_value != NULL)
            {
                ret_value = &(data_value->boolean);
            }
            break;

        /*STRING */
        case    PAN_DATATYPE_string:    
            if (type != NULL)
            {
                *type = COREDIAG_API_ABSTRACT_DATATYPE_STRING;
            }
            if ((data_value != NULL) && (ptr != NULL))
            {            
                data_value->string = (char*)ptr;
                ret_value = (data_value->string);
            }
            break;

        /* DATE & TIME*/
        case    PAN_DATATYPE_dateTime:
            if (type != NULL)
            {
                *type = COREDIAG_API_ABSTRACT_DATATYPE_DATE_TIME;
            }
            if (data_value != NULL)
            {   
                ret_value = &(data_value->dateTime);
            }
            break;
        /*HEXBINARY */
        case    PAN_DATATYPE_hexbinary:
			if (type != NULL)
			{
				*type = COREDIAG_API_ABSTRACT_DATATYPE_STRING;
			}
			if ((data_value != NULL) && (ptr != NULL))
			{
				data_value->string = (char*)ptr;
				ret_value = (data_value->string);
			}
			break;
		case PAN_DATATYPE_panEnum:
			if (type != NULL)
            {
                *type = PAN_ENUM_NULL;
            }
            if (data_value != NULL)
            {            
                ret_value = &(data_value->panEnum);
            }
            break;
        default:
            if (type != NULL)
            {
                *type = COREDIAG_API_ABSTRACT_DATATYPE_INVALID;
            }
            break;
    }

    return (ret_value);
}

/*****************************************************************************
 *
 *  Function Name : COREDIAG_NotifyThresholdForInteger
 *  Description   : This is a static function called when the client notifies 
                    a change of value of a parameter that has integer values.
                    CoreDiag compares the present value and the stored value
                    and notifies Panorama Agent for a threshhold crossover
 *  Parameters    : pnode - the node containing the parameter information
                    new_value - the new value of the parameter
                    instance_list - the index of the parameter
 *  Returns       : None 
 *****************************************************************************/
static void COREDIAG_NotifyThresholdForInteger 
                                      (COREDIAG_PARAM_MONITORING_NODE* pnode,
                                       int32_t* new_value, int instance_list[])
{

    COREDIAG_API_PARAM param = 0;
    
    COREDIAG_MESSAGE_LOG ("COREDIAG_NotifyThresholdForInteger");
    
    param =  pnode->param;
    switch (pnode->relation)
    {
        /* Send the response if the condition is satisfied */
        case COREDIAG_API_RELATION_EQUAL:
            if ((*new_value) == (pnode->value.int32))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
            }
            break;
        case COREDIAG_API_RELATION_NOT_EQUAL:
            if (((*new_value)) != (pnode->value.int32))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
            }
            break;
        case COREDIAG_API_RELATION_GREATER_OR_EQUAL:
            if ((*new_value) >= (pnode->value.int32))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
            }
            break;
        case COREDIAG_API_RELATION_LESS_OR_EQUAL:
            if ((*new_value) <= (pnode->value.int32))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
            }
            break;
        case COREDIAG_API_RELATION_LESSER_THAN:
            if ((*new_value) < (pnode->value.int32))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
            }
            break;
        case COREDIAG_API_RELATION_GREATER_THAN:
            if ((*new_value) > (pnode->value.int32))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
            }
            break;
        default:
            break;
                                    
    }

}

/*****************************************************************************
 *
 *  Function Name : COREDIAG_NotifyThresholdForUnsignedInteger
 *  Description   : This is a static function called when the client notifies 
                    a change of value of a parameter that has unsigned integer
                    values. CoreDiag compares the present value and the stored 
                    value and notifies Panorama Agent for a threshhold crossover
 *  Parameters    : pnode - the node containing the parameter information
                    new_value - the new value of the parameter
                    instance_list - the index of the parameter
 *  Returns       : None 
 *****************************************************************************/
static void COREDIAG_NotifyThresholdForUnsignedInteger 
                                     (COREDIAG_PARAM_MONITORING_NODE* pnode,
                                      uint32_t* new_value, int instance_list[])
{

    COREDIAG_API_PARAM param = 0;
    
    COREDIAG_MESSAGE_LOG ("COREDIAG_NotifyThresholdForUnsignedInteger");
    
    param =  pnode->param;

    switch (pnode->relation)
    {
        /* Send the response if the condition is satisfied */
        case COREDIAG_API_RELATION_EQUAL:
            if ((*new_value) == (pnode->value.uint32))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
            }
            break;
        case COREDIAG_API_RELATION_NOT_EQUAL:
            if (((*new_value)) != (pnode->value.uint32))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
            }
            break;
        case COREDIAG_API_RELATION_GREATER_OR_EQUAL:
            if ((*new_value) >= (pnode->value.uint32))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
            }
            break;
        case COREDIAG_API_RELATION_LESS_OR_EQUAL:
            if ((*new_value) <= (pnode->value.uint32))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
            }
            break;
        case COREDIAG_API_RELATION_LESSER_THAN:
            if ((*new_value) < (pnode->value.uint32))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
            }
            break;
        case COREDIAG_API_RELATION_GREATER_THAN:
            if ((*new_value) > (pnode->value.uint32))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
            }
            break;
        default:
            break;
                                            
    }

}

/*****************************************************************************
 *
 *  Function Name : COREDIAG_NotifyThresholdForBoolean
 *  Description   : This is a static function called when the client notifies 
                    a change of value of a parameter that has boolean values.
                    CoreDiag compares the present value and the stored value
                    and notifies Panorama Agent for a threshhold crossover
 *  Parameters    : pnode - the node containing the parameter information
                    new_value - the new value of the parameter
                    instance_list - the index of the parameter 
 *  Returns       : None 
 *****************************************************************************/
static void COREDIAG_NotifyThresholdForBoolean 
                                    (COREDIAG_PARAM_MONITORING_NODE* pnode,
                                     bool* new_value, int instance_list[])
{

    COREDIAG_API_PARAM param = 0;
   
    COREDIAG_MESSAGE_LOG("COREDIAG_NotifyThresholdForBoolean");

    param =  pnode->param;

    switch (pnode->relation)
    {
        /* Send the response if the condition is satisfied */
        case COREDIAG_API_RELATION_EQUAL:
        if ((*(bool*)new_value) == (pnode->value.boolean))
        {
            COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
        }
        break;
        case COREDIAG_API_RELATION_NOT_EQUAL:
        if ((*(bool*)new_value) != (pnode->value.boolean))
        {
            COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
        }
        break;
        case COREDIAG_API_RELATION_GREATER_OR_EQUAL:
        if ((*(bool*)new_value) >= (pnode->value.boolean))
        {
            COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
        }
        break;
        case COREDIAG_API_RELATION_LESS_OR_EQUAL:
        if ((*(bool*)new_value) <= (pnode->value.boolean))
        {
            COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
        }
        break;
        case COREDIAG_API_RELATION_LESSER_THAN:
        if ((*(bool*)new_value) < (pnode->value.boolean))        
        {
            COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
        }
        break;
        case COREDIAG_API_RELATION_GREATER_THAN:
        if ((*(bool*)new_value) > (pnode->value.boolean))
        {
            COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);
        }
        break;
        default:
        break;
    }
    
}

/*****************************************************************************
 *
 *  Function Name : COREDIAG_NotifyThresholdForDateTime
 *  Description   : This is a static function called when the client notifies 
                    a change of value of a parameter that is a date or time.
                    CoreDiag compares the present value and the stored value
                    and notifies Panorama Agent for a threshhold crossover
 *  Parameters    : pnode - the node containing the parameter information
                    new_value - the new value of the parameter
                    instance_list - the index of the parameter 
 *  Returns       : None 
 *****************************************************************************/
static void COREDIAG_NotifyThresholdForDateTime 
                                    (COREDIAG_PARAM_MONITORING_NODE* pnode, 
                                     time_t* new_value, int instance_list[])
{
    COREDIAG_API_PARAM param = 0;
   
    COREDIAG_MESSAGE_LOG("COREDIAG_NotifyThresholdForDateTime");

    param =  pnode->param;

    switch (pnode->relation)
    { 
        /* Send the response if the condition is satisfied */
        case COREDIAG_API_RELATION_EQUAL:
            if ((*new_value) == (pnode->value.dateTime))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);  
            }
            break;
        case COREDIAG_API_RELATION_NOT_EQUAL:
            if ((*new_value) != (pnode->value.dateTime))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);                
            }
            break;
        case COREDIAG_API_RELATION_GREATER_OR_EQUAL:
            if ((*new_value) >= (pnode->value.dateTime))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);                
            }
            break;
        case COREDIAG_API_RELATION_LESS_OR_EQUAL:
            if ((*new_value) <= (pnode->value.dateTime))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);                
            }
            break;
        case COREDIAG_API_RELATION_LESSER_THAN:
            if ((*new_value) < (pnode->value.dateTime))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);                
            }
            break;
        case COREDIAG_API_RELATION_GREATER_THAN:
            if ((*new_value) > (pnode->value.dateTime))
            {
                COREDIAG_NotifyDriverThreshholdCrossed(param,instance_list);                
            }
            break;
        default:
            break;
                        
    }
    
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_API_PARAM_Changed
 *  Description   : This is a function called by the client function when the 
                    value of a parameter changes. CoreDiag compares the 2 values
                    and notifies Panorama Agent if the parameter is being 
                    monitored either for a value change or for a threshold crossover.
 *  Parameters    : param - the parameter
                    instance - the instance of the parameter
                    current_value - the previous value 
                    new_value - the new value
                    func_status - the status of the caller function 
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_PARAM_MONITOR_PARAM_NOT_AVAILABLE
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_Changed
                                        (COREDIAG_API_PARAM param, const COREDIAG_PARAM_IVECTOR_t iVec_const, 
                                         const COREDIAG_API_ABSTRACT_DATA_STORAGE* pNewVal_const)                                       
                                        
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_OK;
    uint32_t parameter_index = 0;
    COREDIAG_PARAM_MONITORING_NODE *pnode = NULL;
	COREDIAG_API_ABSTRACT_DATA_STORAGE* pNewVal = (COREDIAG_API_ABSTRACT_DATA_STORAGE*)pNewVal_const; /* TODO fix internal core diag API */
	COREDIAG_PARAM_IVECTOR_t iVec=PAN_PARAM_IVECTOR_INITIALIZER; /* TODO fix internal core diag API */
	uint32_t i = 0; /* TODO fix internal core diag API */
    COREDIAG_API_ABSTRACT_DATATYPE type;
    COREDIAG_FUNCTION_ENTRY("COREDIAG_API_PARAM_Changed");
    parameter_index = param % COREDIAG_HASH_TABLE_SIZE;
    for (;i<4 && iVec_const!=NULL;++i)
	{
		iVec[i]=iVec_const[i];
	}		
    do
    {
        if (IsParamMonitored(param) == false)
        {
            COREDIAG_MESSAGE_ERROR("Parameter not monitored");
            break;
        }

        /*Retrieve the param info*/
        pnode = COREDIAG_LIST_FindMatchingNode(parameter_index,param);
        
        if (pnode == NULL)
        {
            /*Parameter is not monitored*/
            status = COREDIAG_API_STATUS_PARAM_MONITOR_PARAM_NOT_AVAILABLE;
            COREDIAG_MESSAGE_ERROR("Parameter not found");
            break;
        }
      
       
        /* Find the data type based on the parameter */ 
        COREDIAG_DATA_GetDataType(param,pNewVal,&type,NULL);

        if (!((type > COREDIAG_API_ABSTRACT_DATATYPE_NULL) &&
            (type < COREDIAG_API_ABSTRACT_DATATYPE_END)))
        {
            status = COREDIAG_API_STATUS_NOT_OK;
            COREDIAG_MESSAGE_ERROR("DataType Error");
            break;
        }

        /* Based on the data type of the parameter, the values have to be compared */
        switch (type)
        {
            case COREDIAG_API_ABSTRACT_DATATYPE_32_BITS_INTEGER:

                if ((pnode->notify_type) == COREDIAG_CHANGE_REQUEST_TYPE_CHANGE_NOTIFY)
                {
                    COREDIAG_NotifyValueChange(param,iVec,pNewVal);
                }
                else if ((pnode->notify_type) == COREDIAG_CHANGE_REQUEST_TYPE_THRESHOLD_NOTIFY)
                {
                    COREDIAG_NotifyThresholdForInteger(pnode, &(pNewVal->int32),iVec);
                }       
                        
            break;
                
            case COREDIAG_API_ABSTRACT_DATATYPE_32_BITS_UNSIGNED_INTEGER:

                if ((pnode->notify_type) == COREDIAG_CHANGE_REQUEST_TYPE_CHANGE_NOTIFY)
                {
                    COREDIAG_NotifyValueChange(param,iVec,pNewVal);
                }
                else if ((pnode->notify_type) == COREDIAG_CHANGE_REQUEST_TYPE_THRESHOLD_NOTIFY)
                {
                    COREDIAG_NotifyThresholdForUnsignedInteger(pnode, &(pNewVal->uint32), iVec);
                }       

                break;
                
            case COREDIAG_API_ABSTRACT_DATATYPE_BOOLEAN:
                if ((pnode->notify_type) == COREDIAG_CHANGE_REQUEST_TYPE_CHANGE_NOTIFY)
                {
                    COREDIAG_NotifyValueChange(param,iVec,pNewVal);                        
                }
                else if ((pnode->notify_type) == COREDIAG_CHANGE_REQUEST_TYPE_THRESHOLD_NOTIFY)
                {
                    COREDIAG_NotifyThresholdForBoolean(pnode, &(pNewVal->boolean), iVec);
                }       

                break;
                
            case COREDIAG_API_ABSTRACT_DATATYPE_DATE_TIME:
           
                if ((pnode->notify_type) == COREDIAG_CHANGE_REQUEST_TYPE_CHANGE_NOTIFY)
                {
                    COREDIAG_NotifyValueChange(param,iVec,pNewVal);
                }
                else if ((pnode->notify_type) == COREDIAG_CHANGE_REQUEST_TYPE_THRESHOLD_NOTIFY)
                {
                    COREDIAG_NotifyThresholdForDateTime(pnode, &(pNewVal->dateTime), iVec);
                }       

                break;
                
            case COREDIAG_API_ABSTRACT_DATATYPE_STRING:
                if ((pnode->notify_type) == COREDIAG_CHANGE_REQUEST_TYPE_CHANGE_NOTIFY)
                {
                    /* Send the response */
                    COREDIAG_NotifyValueChange(param,iVec,pNewVal);
                }
                break;
            default:
                break;
        }
  
    }while (0);

    COREDIAG_FUNCTION_EXIT("COREDIAG_API_PARAM_Changed",status);
    return ( status );
} 

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_API_PARAM_Set_Response
 *  Description   : This is a function called by the client function when the 
                    value of a parameter is set. CoreDiag then notifies Panorama 
                    Agent of the status of the set request. Once all the instances
                    of the parameter are serviced, the request handle is freed.
 *  Parameters    : param - the parameter
                    instance - the instance of the parameter
                    client_payload - the information related to the request 
                    func_status - the status of the caller function 
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_PARAM_Set_Response(COREDIAG_API_REQ_H request_handle,COREDIAG_API_STATUS func_status)                             
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_OK;

	PANOS_DECLARE_FUNCTION("COREDIAG_API_PARAM_Set_Response");
	PANOS_LOG_CB_ENTRY();

    COREDIAG_FUNCTION_ENTRY("COREDIAG_API_PARAM_Set_Response");
    
    do
    {
        status = COREDIAG_HANDLE_FindRequestHandleInList(request_handle, COREDIAG_LIST_TYPES_SET_PARAM_LIST);
        if (status == COREDIAG_API_STATUS_NOT_OK)
        {
            COREDIAG_MESSAGE_ERROR("Handle Not Found");
            break;  
        }

        if ((status == COREDIAG_API_STATUS_OK) && (func_status == COREDIAG_API_STATUS_OK))
        {
			PANOS_LOG_INFO("[COREDIAG_API][MW->CD] SPV done status=%x",func_status);
            /* Send the response */
            COREDIAG_SetParamResponse(request_handle);
        }
        else
        {
			PANOS_LOG_INFO("[COREDIAG_API][MW->CD] SPV failed status=%x",func_status);
            /* Send the response in case of a failure */
            COREDIAG_FailureResponse(request_handle,func_status);
        }
        
        status = COREDIAG_HANDLE_FreeRequestHandle(request_handle);
                
    }while (0);

    COREDIAG_FUNCTION_EXIT("COREDIAG_API_PARAM_Set_Response",status);
    return ( status );
} 

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_API_ACTION_Response
 *  Description   : This is a function called by the client function when the 
                    requested action is performed. CoreDiag then notifies Panorama 
                    Agent of the status of the action request. The request handle 
                    is freed before the function exits.
 *  Parameters    : action - the action performed
                    action_status - the status of the action
                    client_payload - the information related to the request 
                    func_status - the status of the caller function 
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_ACTION_Response
                                        (COREDIAG_API_REQ_H request_handle,
                                         COREDIAG_API_STATUS func_status)                                      
{
  
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_OK;
	PANOS_DECLARE_FUNCTION("COREDIAG_API_ACTION_Response");
	PANOS_LOG_CB_ENTRY();
    COREDIAG_FUNCTION_ENTRY("COREDIAG_API_ACTION_Response");

    do
    {

        status = COREDIAG_HANDLE_FindRequestHandleInList(request_handle, COREDIAG_LIST_TYPES_ACTION_PARAM_LIST);

        if (status == COREDIAG_API_STATUS_NOT_OK)
        {
            COREDIAG_MESSAGE_ERROR("Handle Not Found");
            break;  
        }
        

        if ((status == COREDIAG_API_STATUS_OK) && (func_status == COREDIAG_API_STATUS_OK))
        {
			PANOS_LOG_INFO("[COREDIAG_API][MW->CD] ACTION done status=%x",func_status);
            /* Send the response */
            COREDIAG_ActionParamResponse(request_handle);
        }
        else
        {
			PANOS_LOG_WARN("[COREDIAG_API][MW->CD] ACTION failed! status=%x",func_status);
            /* Send the response in case of a failure */
            COREDIAG_FailureResponse(request_handle,func_status);
        }
        status = COREDIAG_HANDLE_FreeRequestHandle(request_handle);
    }while (0);

    COREDIAG_FUNCTION_EXIT("COREDIAG_API_ACTION_Response",status);
    return ( status );
} 

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_API_ERROR_Notify
 *  Description   : This is a function called by the client function an error
                    occurs. This is currently not implemented.
 *  Parameters    : param - the paramter
                    client_handle - the client servicing the parameter
                    error - the error incurred
                    func_status - the status of the caller function 
 *  Returns       : COREDIAG_API_STATUS_OK
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_ERROR_Notify(COREDIAG_API_PARAM param,
                                              const COREDIAG_PARAM_IVECTOR_t iVec, 
                                              int32_t error)
{
	PANOS_DECLARE_FUNCTION("COREDIAG_API_ERROR_Notify");
	PANOS_LOG_ERROR("[COREDIAG_API][MW->CD] COREDIAG_API_ERROR_Notify!!! status=%x",error);
    return 0;
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_API_LIST_Created_Response
 *  Description   : This is a function called by the client function after a 
                    request for a list creation has been given. CoreDiag then 
                    notifies Panorama Agent of the status of the request.
 *  Parameters    : num_items - the number of items in the list
                    listid - the id of the created list
                    client_payload - the information related to the request 
                    func_status - the status of the caller function
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
 *
 *****************************************************************************/                                       
COREDIAG_API_STATUS COREDIAG_API_LIST_Created_Response
                                        (COREDIAG_API_REQ_H request_handle,
                                        COREDIAG_API_STATUS func_status, uint32_t num_items)
{

    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_OK;

    COREDIAG_FUNCTION_ENTRY("COREDIAG_API_LIST_Created_Response");

    do
    {
        status = COREDIAG_HANDLE_FindRequestHandleInList(request_handle, COREDIAG_LIST_TYPES_GET_PARAM_LIST);

        if (status == COREDIAG_API_STATUS_NOT_OK)
        {
            COREDIAG_MESSAGE_ERROR("Handle Not Found");
            break;  
        }
        
        if ((status == COREDIAG_API_STATUS_OK) && (func_status == COREDIAG_API_STATUS_OK))
        {
            COREDIAG_ListCreateResponse(request_handle,num_items);
        }
        else
        {
            COREDIAG_FailureResponse(request_handle,func_status);
        }
    } while (0);

    COREDIAG_FUNCTION_EXIT("COREDIAG_API_LIST_Created_Response",status);
    return ( status );
} 

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_CLIENT_Register
 *  Description   : This is the function called to register with 
                    CoreDiag. The list of paramters supported by the respective 
                    clients is obtained here and stored by CoreDiag. The notification
                    functions to be called are initialsed here
 *  Parameters    : handler - the structure of function pointers maintained by each client
                    client_handle - the unique identifier generated for each client

 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_MAX_PARAMETERS_REACHED
                    COREDIAG_API_STATUS_CLIENT_REGISTER_FAILED
                    COREDIAG_API_STATUS_CLIENT_REGISTER_SUCCESS
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_CLIENT_Register(
                                COREDIAG_HANDLER_LIST handler,
                                COREDIAG_API_REQ_H client_handle )
{
    
    
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_REGISTERED_CLIENTS_INFO *client_slot = NULL;
    COREDIAG_API_PARAM ptr_get_param_info[COREDIAG_MAX_ELEMENTS_IN_CALLBACK] = {0};
    int32_t num_of_params = 0;    

    int32_t count = 0;
    int32_t hash_index = 0;
    COREDIAG_PARAM_NODE *pnode = NULL;
    int32_t temp = 0 ;
	PANOS_DECLARE_FUNCTION("COREDIAG_CLIENT_Register");

    COREDIAG_FUNCTION_ENTRY("COREDIAG_CLIENT_Register");
    
    do
    {
        client_slot = COREDIAG_CLIENT_GetFreeSlot( );
        VALIDATE_PTR_INSIDE_DO_LOOP( client_slot, status );
        client_slot->client_handle   = client_handle;
        client_slot->handler_list    = handler;
        client_slot->is_client_valid = true;

        /****** Action List ******/

        if (handler.GetNumberOfActionParametersCB != NULL)
        {
            status = (handler.GetNumberOfActionParametersCB)(&num_of_params);

            VALIDATE_STATUS_INSIDE_DO_LOOP( status, COREDIAG_API_STATUS_OK, 
                                COREDIAG_API_STATUS_CLIENT_REGISTER_FAILED );

            if (handler.GetActionListCB != NULL)
            {
                status = (handler.GetActionListCB)(&num_of_params, (COREDIAG_API_ACTION_TYPE*)ptr_get_param_info );

                VALIDATE_STATUS_INSIDE_DO_LOOP( status, COREDIAG_API_STATUS_OK, 
                                    COREDIAG_API_STATUS_CLIENT_REGISTER_FAILED );
                /** Adding the parameters to the global list **/
                for (count = 0; count < num_of_params; count ++)
                {
                
                    pnode = COREDIAG_LIST_GetFreeNode( ); /* pop a free node */
                    temp = ptr_get_param_info[count];
                    hash_index = temp % COREDIAG_HASH_TABLE_SIZE;
                    
                    if ( pnode != NULL )
                    {
                        pnode->client_info = client_slot;
                        pnode->param = temp;
                        

                        if (NULL != COREDIAG_PARAM_FindParamFromRegisteredList( 
                              COREDIAG_LIST_TYPES_ACTION_PARAM_LIST, pnode->param ))
                        {
                            COREDIAG_MESSAGE_ERROR("Parameter already registered");
                        } 
						
                        /* Add the node to the respective list */
                        if (COREDIAG_API_STATUS_OK != COREDIAG_LIST_AddNode(COREDIAG_LIST_TYPES_ACTION_PARAM_LIST,hash_index, pnode)) 
                        {
                            COREDIAG_MESSAGE_ERROR(" Node is not added to list ");
                        }
                    } 
                    else
                    {
                        COREDIAG_MESSAGE_ERROR(" Free node is not obtained ");
                        status = COREDIAG_API_STATUS_MAX_PARAMETERS_REACHED;
                    }
                }
            } 
            memset(ptr_get_param_info,0,(sizeof(ptr_get_param_info)));
            VALIDATE_STATUS_INSIDE_DO_LOOP( status, COREDIAG_API_STATUS_OK, 
                    COREDIAG_API_STATUS_CLIENT_REGISTER_FAILED );

        }
        

        /******* Get Param List *******/

        if ( handler.GetNumberOfReadParametersCB != NULL)
        {
            status = handler.GetNumberOfReadParametersCB(&num_of_params);
            VALIDATE_STATUS_INSIDE_DO_LOOP( status, COREDIAG_API_STATUS_OK, 
                                COREDIAG_API_STATUS_CLIENT_REGISTER_FAILED );
                    
            if (handler.GetReadParameterListCB != NULL)
            {
                status = (handler.GetReadParameterListCB)(&num_of_params, ptr_get_param_info );
                VALIDATE_STATUS_INSIDE_DO_LOOP( status, COREDIAG_API_STATUS_OK, 
                                    COREDIAG_API_STATUS_CLIENT_REGISTER_FAILED );

                /** Adding the parameters to the global list **/
                for (count = 0; count < num_of_params; count ++)
                {
                    pnode = COREDIAG_LIST_GetFreeNode( ); /* pop a free node */
                    temp = ptr_get_param_info[count];
                    hash_index = temp % COREDIAG_HASH_TABLE_SIZE;

                    if ( pnode != NULL )
                    {
                        pnode->client_info = client_slot;
                        pnode->param = temp;
                        
                        if (NULL != COREDIAG_PARAM_FindParamFromRegisteredList( 
                              COREDIAG_LIST_TYPES_GET_PARAM_LIST, pnode->param ))
                        {
                            COREDIAG_MESSAGE_ERROR("Parameter already registered");
							COREDIAG_MESSAGE_LOG1("Parameter already registered",pnode->param);
                        } 
						COREDIAG_MESSAGE_LOG1("registered",pnode->param);
                        /* Add the node to the respective list */
                        if (COREDIAG_API_STATUS_OK != COREDIAG_LIST_AddNode(COREDIAG_LIST_TYPES_GET_PARAM_LIST,hash_index, pnode))
                        {
                            COREDIAG_MESSAGE_ERROR(" Node is not added to list ");
                        }
                    } 
                    else
                    {
                        COREDIAG_MESSAGE_ERROR(" Free node is not obtained ");
                        status = COREDIAG_API_STATUS_MAX_PARAMETERS_REACHED;
                    }
                } 

            }
            memset(ptr_get_param_info,0,(sizeof(ptr_get_param_info)));
            VALIDATE_STATUS_INSIDE_DO_LOOP( status, COREDIAG_API_STATUS_OK, 
                                COREDIAG_API_STATUS_CLIENT_REGISTER_FAILED );
        }        

        /********** Set Param List **********/
        if (handler.GetNumberOfWriteParametersCB != NULL )
        {
            status = handler.GetNumberOfWriteParametersCB(&num_of_params);
            VALIDATE_STATUS_INSIDE_DO_LOOP( status, COREDIAG_API_STATUS_OK, 
                                COREDIAG_API_STATUS_CLIENT_REGISTER_FAILED );

            if (handler.GetWriteParameterListCB != NULL)
            {
                status = (handler.GetWriteParameterListCB)(&num_of_params, ptr_get_param_info );
                VALIDATE_STATUS_INSIDE_DO_LOOP( status, COREDIAG_API_STATUS_OK, 
                                    COREDIAG_API_STATUS_CLIENT_REGISTER_FAILED );

                /** Adding the parameters to the global list **/
                for (count = 0; count < num_of_params; count ++)
                {
                    pnode = COREDIAG_LIST_GetFreeNode( ); /* pop a free node */
                    temp = ptr_get_param_info[count];
                    
                    hash_index = temp % COREDIAG_HASH_TABLE_SIZE;
                    if ( pnode != NULL )
                    {
                        pnode->client_info = client_slot; 
                        pnode->param = temp;
                        pnode->next=NULL;

                        if (NULL != COREDIAG_PARAM_FindParamFromRegisteredList( 
                              COREDIAG_LIST_TYPES_SET_PARAM_LIST, pnode->param ))
                        {
                            COREDIAG_MESSAGE_ERROR("Parameter already registered");
                        } 

                        
                        /* Add the node to the respective list */
                        if (COREDIAG_API_STATUS_OK != COREDIAG_LIST_AddNode(COREDIAG_LIST_TYPES_SET_PARAM_LIST,hash_index, pnode))
                        {
                            COREDIAG_MESSAGE_ERROR(" Node is not added to list ");
                        }
                    } 
                    else
                    {
                        COREDIAG_MESSAGE_ERROR(" Free node is not obtained ");
                        status = COREDIAG_API_STATUS_MAX_PARAMETERS_REACHED;
                        
                    }
                } 

            }
            memset(ptr_get_param_info,0,(sizeof(ptr_get_param_info)));
            VALIDATE_STATUS_INSIDE_DO_LOOP( status, COREDIAG_API_STATUS_OK, 
                                COREDIAG_API_STATUS_CLIENT_REGISTER_FAILED );        
        }

        INCREMENT_CLIENT_COUNT;
        status = COREDIAG_API_STATUS_CLIENT_REGISTER_SUCCESS;

    } while ( 0 );
    
    COREDIAG_FUNCTION_EXIT("COREDIAG_CLIENT_Register",status);
    return ( status );
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_PARAM_SetParam_Value
 *  Description   : This is the function that performs the Set operation 
                    for Panorama Agent. CoreDiag finds the client that has registered
                    with the given parameter and calls its respective function to set
                    the value of the parameter. It then returns the status to the 
                    Panorama Agent.
 *  Parameters    : request_handle - the request handle for the request
                    param - the parameter whose value is to be edited
                    indexed_instance_list - the array of instances of the parameter
                    num_instances - the number of instances for which the value is to
                    to be changed

 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_SET_PARAM_PARAM_NOT_AVAILABLE
                    COREDIAG_API_STATUS_SET_PARAM_MAX_REQUESTS_REACHED
                    COREDIAG_API_STATUS_SET_PARAM_IN_PROGRESS
                    COREDIAG_API_STATUS_SET_PARAM_SUCCESS
                    COREDIAG_API_STATUS_SET_PARAM_FAILED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_PARAM_SetParam_Value
                                (COREDIAG_API_REQ_H request_handle, 
                                COREDIAG_API_PARAM param, 
                                int32_t *indexed_instance_list, 
                                COREDIAG_API_PARAMETER_VALUE *param_value,
                                int32_t num_instances )
{
    
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_PARAM_NODE *node = NULL;
    int32_t instance_count = 0;
    
    COREDIAG_PARAM_INFO *client_payload = NULL;
    
	PANOS_DECLARE_FUNCTION("COREDIAG_PARAM_SetParam_Value");

    COREDIAG_FUNCTION_ENTRY("COREDIAG_PARAM_SetParam_Value");

    do
    {
        /*Check if the parameter has been registered*/
        node = COREDIAG_PARAM_FindParamFromRegisteredList( 
                                        COREDIAG_LIST_TYPES_SET_PARAM_LIST, param );
          
        if (( node == NULL) || ( node->client_info->is_client_valid == false ))
        {
            status = COREDIAG_API_STATUS_SET_PARAM_PARAM_NOT_AVAILABLE;
            COREDIAG_MESSAGE_ERROR("Parameter not available ");
            break;
        }

        /*Find the datatype of the parameter*/

        client_payload = COREDIAG_HANDLE_StoreHandle(request_handle);
        
        if ( client_payload == NULL )
        {            
            status = COREDIAG_API_STATUS_SET_PARAM_MAX_REQUESTS_REACHED;
            COREDIAG_MESSAGE_ERROR("Request not stored as maximum requests reached ");
            break;
        }
        
        client_payload->request_paramater = COREDIAG_REQUEST_INDIVIDUAL;
        client_payload->param_list = COREDIAG_LIST_TYPES_SET_PARAM_LIST;
        client_payload->request_handle = request_handle;
        client_payload->num_instances = num_instances;

        for ( instance_count = 0; instance_count < num_instances; instance_count++ )
        {
            client_payload->instance_info[instance_count].instance = indexed_instance_list[instance_count];
            client_payload->instance_info[instance_count].is_serviced = false;
			PANOS_LOG_INFO("[COREDIAG_API][CD->MW] SPV start... param=%s val=%s",DCF_GetParamName(param),DCF_Val2Str(param, (const PAN_PARAM_VAL*) param_value));
            status =  (*node->client_info->handler_list.SetParameterCB)
                                    (request_handle,param,indexed_instance_list,
                                     param_value); 
            /*Check return status. When the value is set, the component will call notify
            which will return status and remove request handle.*/
      
            status = COREDIAG_DetermineResponseStatus ( status, request_handle, COREDIAG_LIST_TYPES_SET_PARAM_LIST,
                                    COREDIAG_API_STATUS_SET_PARAM_IN_PROGRESS,
                                    COREDIAG_API_STATUS_SET_PARAM_SUCCESS,
                                    COREDIAG_API_STATUS_SET_PARAM_FAILED);
        }
    } while ( 0 );

    COREDIAG_FUNCTION_EXIT("COREDIAG_PARAM_SetParam_Value",status);
    return ( status );
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_ACTION_Send_Command
 *  Description   : This is the function that performs an action given by the  
                    Panorama Agent. CoreDiag finds the client that has registered
                    with for the given parameter and calls its respective function
                    to perform the action. It then returns the status to the 
                    Panorama Agent.
 *  Parameters    : request_handle - the request handle for the request
                    command - the command to be performed
                    attribute_list - unused
                    attribute_count - unused

 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_ACTION_PARAM_NOT_AVAILABLE
                    COREDIAG_API_STATUS_ACTION_MAX_REQUESTS_REACHED
                    COREDIAG_API_STATUS_ACTION_NOT_SUPPORTED
                    COREDIAG_API_STATUS_ACTION_IN_PROGRESS
                    COREDIAG_API_STATUS_ACTION_SUCCESS
                    COREDIAG_API_STATUS_ACTION_FAILED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_ACTION_Send_Command
                                (COREDIAG_API_REQ_H request_handle, 
                                char *command,
                                COREDIAG_API_ATTRIBUTE_OBJECT *attribute_list, 
                                uint32_t attribute_count )
{
    
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_API_ACTION_TYPE action = COREDIAG_API_ACTION_TYPE_START;
    COREDIAG_PARAM_NODE* node;
    COREDIAG_PARAM_INFO* client_payload;
	PANOS_DECLARE_FUNCTION("COREDIAG_ACTION_Send_Command");
    
    COREDIAG_FUNCTION_ENTRY("COREDIAG_ACTION_Send_Command");
    do
    {


        if (strcmp(command, REBOOT_CMD) == 0)
        {
            action = COREDIAG_API_ACTION_TYPE_REBOOT;
        }
        else if (strcmp(command, FACTORY_RESET) == 0)
        {
            action = COREDIAG_API_ACTION_TYPE_RESTORE_FACTORY_DEFAULTS;
        }
        else if (strcmp(command, FORMAT_HARDDISK) == 0)
        {
            action = COREDIAG_API_ACTION_TYPE_FORMAT_HARDDISK;
        }
        else
        {
            /* Undefined action*/
            status = COREDIAG_API_STATUS_ACTION_NOT_SUPPORTED;
            COREDIAG_MESSAGE_ERROR(" Action Not Supported ");
            break;
        }
     
        node = COREDIAG_PARAM_FindParamFromRegisteredList
                        (COREDIAG_LIST_TYPES_ACTION_PARAM_LIST,(COREDIAG_API_PARAM)action);

        if (node == NULL)
        {
            status = COREDIAG_API_STATUS_ACTION_PARAM_NOT_AVAILABLE;
            COREDIAG_MESSAGE_ERROR("Parameter not available ");
            break;
        }

        client_payload = COREDIAG_HANDLE_StoreHandle(request_handle);
        
        if ( client_payload == NULL )
        {            
            status = COREDIAG_API_STATUS_ACTION_MAX_REQUESTS_REACHED;
            COREDIAG_MESSAGE_ERROR("Request not stored as maximum requests reached ");
            break;
        }
      
        client_payload->param_list = COREDIAG_LIST_TYPES_ACTION_PARAM_LIST;
        client_payload->request_paramater = COREDIAG_REQUEST_INDIVIDUAL;
        PANOS_LOG_INFO("[COREDIAG_API][CD->MW] CMND command=%s",command);
        status = (*node->client_info->handler_list.RemoteActionCB)(request_handle,action);
        /* Send the response */
        status = COREDIAG_DetermineResponseStatus (status, request_handle, 
                                            COREDIAG_LIST_TYPES_ACTION_PARAM_LIST, 
                                            COREDIAG_API_STATUS_ACTION_IN_PROGRESS,
                                            COREDIAG_API_STATUS_ACTION_SUCCESS,
                                            COREDIAG_API_STATUS_ACTION_FAILED);
		PANOS_LOG_INFO("[COREDIAG_API] CMND command=%s status=%x",command, status);
    }while(0);

    COREDIAG_FUNCTION_EXIT("COREDIAG_ACTION_Send_Command",status);
    return ( status );
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_PARAM_Value_Change_Notification_Enable
 *  Description   : This is the function that keeps a parameter for monitoring when 
                    requested by the Panorama Agent. CoreDiag updates the parameter
                    information so that every time the value of the parameter changes,
                    it can be notified.
 *  Parameters    : param - the parameter to be monitored for change of value 
                    indexed_instance_list - the array of instances of the parameter
                    num_instances - the number of instances for which the value is to
                    to be monitored

 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_PARAM_MONITOR_MAX_PARAMS_REACHED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_PARAM_Value_Change_Notification_Enable
                                (COREDIAG_API_PARAM param, 
                                int32_t *indexed_instance_list,
                                int32_t num_instances )
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_PARAM_MONITORING_NODE* pnode = NULL;
    int32_t parameter_index = 0;
    int32_t count = 0;
    
    COREDIAG_FUNCTION_ENTRY("COREDIAG_PARAM_Value_Change_Notification_Enable");

    /* Calculate the index for the hash table */
    parameter_index = param % INDEX_SIZE;

    /* Find a free node */
    pnode = COREDIAG_LIST_GetFreeMonitoredNode();
        
    if ( pnode != NULL )
    { 
        /*Populate the node */
        pnode->is_monitored = true;
        pnode->param = param;
        pnode->notify_type = COREDIAG_CHANGE_REQUEST_TYPE_CHANGE_NOTIFY;
        pnode->param_instance.num_instances = num_instances;

        for (count = 0; count < num_instances; count ++)
        {
            pnode->param_instance.instance[count] = indexed_instance_list[count];
        }
        /* Add the node to the list of monitored nodes */
        COREDIAG_LIST_AddMonitoredNode(parameter_index, pnode); 
        status = COREDIAG_API_STATUS_OK;
    }  
    else
    {
        status = COREDIAG_API_STATUS_PARAM_MONITOR_MAX_PARAMS_REACHED;
        COREDIAG_MESSAGE_ERROR("Request not processed - maximum requests reached");
    }

    COREDIAG_FUNCTION_EXIT("COREDIAG_PARAM_Value_Change_Notification_Enable",status);
    return ( status );
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_PARAM_Value_Change_Notification_Disable
 *  Description   : This is the function that removes the parameter from the 
                    list of monitored parameters. 
 *  Parameters    : param - the parameter to be monitored for change of value 
                    indexed_instance_list - the array of instances of the parameter
                    num_instances - the number of instances for which the value is to
                    to be monitored
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_INVALID_PARAMETER
 *
 *****************************************************************************/

COREDIAG_API_STATUS COREDIAG_PARAM_Value_Change_Notification_Disable
                                (COREDIAG_API_PARAM param,
                                 int32_t *indexed_instance_list,
                                 int32_t num_instances )
{
    
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    int32_t parameter_index = 0;
    COREDIAG_PARAM_MONITORING_NODE *pnode = NULL;
    
    COREDIAG_FUNCTION_ENTRY("COREDIAG_PARAM_Value_Change_Notification_Disable");
    
    parameter_index = param % INDEX_SIZE;

    /* Find the node with the matching parameter  */
    pnode = COREDIAG_LIST_FindMatchingNode(parameter_index,param);
    
    if (pnode != NULL)
    {
        pnode->is_monitored = false;
        /* Free the node and add it to the free list */
        COREDIAG_LIST_FreeMonitoredNode(parameter_index,pnode);
        
    }
    else
    {
        status = COREDIAG_API_STATUS_INVALID_PARAMETER;
        COREDIAG_MESSAGE_ERROR("Invalid Paramter");
    }
   
   COREDIAG_FUNCTION_EXIT("COREDIAG_PARAM_Value_Change_Notification_Disable",status);
   return ( status );
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_PARAM_DriverThreshold_Enable
 *  Description   : This is the function that keeps a parameter for monitoring when 
                    requested by the Panorama Agent. The threshold value and the 
                    relation to be checked is given so that CoreDiag can notify 
                    every time the value of the parameter crosses
                    the threshold.
 *  Parameters    : param - the parameter to be monitored for change of value 
                    indexed_instance_list - the array of instances of the parameter
                    num_instances - the number of instances for which the value is to
                    to be monitored
                    relation - the relation to be maintained between the threshold
                    value and the parameter value
                    param_threshold_value - the threshhold value to be compared with
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_PARAM_MONITOR_PARAM_NOT_AVAILABLE
                    COREDIAG_API_STATUS_PARAM_MONITOR_MAX_PARAMS_REACHED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_PARAM_DriverThreshold_Enable
                                ( COREDIAG_API_PARAM param, 
                                  int32_t *indexed_instance_list, 
                                  int32_t num_instances,
                                  COREDIAG_API_RELATION relation, 
                                  COREDIAG_API_PARAMETER_VALUE *param_threshold_value)
{
    
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    int32_t parameter_index = 0;
    int32_t count = 0;
    COREDIAG_PARAM_MONITORING_NODE* pnode = NULL;
    COREDIAG_REGISTERED_CLIENTS_INFO* client = NULL;
    
    COREDIAG_FUNCTION_ENTRY("COREDIAG_PARAM_DriverThreshold_Enable");
     /* Calculate the index for the hash table */
    parameter_index = param % INDEX_SIZE;
    
    client = COREDIAG_CLIENT_GetClient(param);

    if ((client == NULL) || (client->is_client_valid == false))
    {
        status = COREDIAG_API_STATUS_PARAM_MONITOR_PARAM_NOT_AVAILABLE;
        COREDIAG_MESSAGE_ERROR("Request not processed - maximum requests reached");
    }
    else
    {
        /*Get a free node */
        pnode = COREDIAG_LIST_GetFreeMonitoredNode();
        
        if ( pnode != NULL )
        {
             /*Populate the node */
            pnode->param = param;
            pnode->is_monitored = true;
            pnode->notify_type = COREDIAG_CHANGE_REQUEST_TYPE_THRESHOLD_NOTIFY;
            pnode->relation = relation;
            pnode->param_instance.num_instances = num_instances;
            
            for (count = 0; count < num_instances; count ++)
            {
                pnode->param_instance.instance[count] = indexed_instance_list[count];
            }
                        
            pnode->value = *param_threshold_value;
            /* Add the node to the list of monitored nodes */
            COREDIAG_LIST_AddMonitoredNode(parameter_index, pnode); 
            status = COREDIAG_API_STATUS_OK;
        } 
        else
        {
            status = COREDIAG_API_STATUS_PARAM_MONITOR_MAX_PARAMS_REACHED;
            COREDIAG_MESSAGE_ERROR("Request not processed - maximum requests reached");
        }
    }

    COREDIAG_FUNCTION_EXIT("COREDIAG_PARAM_DriverThreshold_Enable",status);
    return ( status );
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_PARAM_DriverThreshold_Disable
 *  Description   : This is the function that removes the parameter from the 
                    list of monitored parameters. 
 *  Parameters    : param - the parameter to be monitored for change of value 
                    indexed_instance_list - the array of instances of the parameter
                    num_instances - the number of instances for which the value is to
                    to be monitored
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_INVALID_PARAMETER
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_PARAM_DriverThreshold_Disable
                                        (COREDIAG_API_PARAM param, 
                                        int32_t *indexed_instance_list,
                                        int32_t num_instances )
{
   
    int32_t parameter_index = 0;
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_PARAM_MONITORING_NODE *pnode = NULL;
    parameter_index = param % INDEX_SIZE;
    
    COREDIAG_FUNCTION_ENTRY("COREDIAG_PARAM_DriverThreshold_Disable");
    /* Find the node with the monitored parameter  */
    pnode = COREDIAG_LIST_FindMatchingNode(parameter_index,param);

    if (pnode != NULL)
    {
        pnode->is_monitored = false;
        /* Push the node back to the free list */
        COREDIAG_LIST_FreeMonitoredNode(parameter_index,pnode);
        
        status = COREDIAG_API_STATUS_OK;
    }
    else
    {
        status = COREDIAG_API_STATUS_INVALID_PARAMETER;
    }

    COREDIAG_FUNCTION_EXIT("COREDIAG_PARAM_DriverThreshold_Disable",status);
    return ( status );
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_PARAM_GetNumInstances
 *  Description   : This is the function that finds the number of instances 
                    available for the parameter. Usually the instance will be one.
                    CoreDiag finds the client that has registered
                    with the given parameter and calls its respective function to 
                    find the number of instances of the parameter. 
                    It then returns the status to the 
                    Panorama Agent.
 *  Parameters    : param - the parameter 
                    dimension - the dimension of the parameter (default = 0)
                    num_instances - the number of instances of the parameter
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_INVALID_PARAMETER
 *
 *****************************************************************************/

COREDIAG_API_STATUS COREDIAG_PARAM_GetNumInstances
                                (COREDIAG_API_PARAM param, 
                                int32_t dimension, 
                                int32_t *num_instances)
{
    
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_LIST_TYPES list = COREDIAG_LIST_TYPES_GET_PARAM_LIST;
    COREDIAG_PARAM_NODE * pnode = NULL;
    PANOS_DECLARE_FUNCTION("COREDIAG_PARAM_GetNumInstances");
    COREDIAG_FUNCTION_ENTRY("COREDIAG_PARAM_GetNumInstances");

    for (list = COREDIAG_LIST_TYPES_GET_PARAM_LIST; list < COREDIAG_LIST_TYPES_END; list ++)
    {
        pnode = COREDIAG_PARAM_FindParamFromRegisteredList(list,param);     
        if (pnode != NULL)
        {
            break;
        }
    }

    if ((pnode == NULL) || (pnode->client_info->is_client_valid == false) ||
         (pnode->client_info->handler_list.GetNumberofInstancesCB == NULL))
    {
        status = COREDIAG_API_STATUS_INVALID_PARAMETER;
        COREDIAG_MESSAGE_ERROR("Parameter not available ");
    }
    else
    {
		PANOS_LOG_INFO("[COREDIAG_API][CD->MW] GNI param=%s",DCF_GetParamName(param));
        status = (*pnode->client_info->handler_list.GetNumberofInstancesCB)(
                                param,
                                dimension, 
                                num_instances);
		PANOS_LOG_INFO("[COREDIAG_API][CD->MW] GNI param=%s NI=%d",DCF_GetParamName(param),*num_instances);
    }

    COREDIAG_FUNCTION_EXIT("COREDIAG_PARAM_GetNumInstances",status);
    return ( status );
}
 /*****************************************************************************
 *
 *  Function Name : COREDIAG_PARAM_GetInstanceRange
 *  Description   : This is the function that finds the range of instances 
                    available for the parameter. Usually the instance will be one.
                    CoreDiag finds the client that has registered
                    with the given parameter and calls its respective function to 
                    find the range of instances of the parameter. 
                    It then returns the status to the 
                    Panorama Agent.
 *  Parameters    : param - the parameter 
                    dimension - the dimension of the parameter (default = 0)
                    num_instances - the number of instances of the parameter
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_INVALID_PARAMETER
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_PARAM_GetInstanceRange
                                (COREDIAG_API_PARAM param, 
                                int32_t dimension, uint32_t *pFirstIndex,
                                int32_t *num_instances)
{
    
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_LIST_TYPES list = COREDIAG_LIST_TYPES_GET_PARAM_LIST;
    COREDIAG_PARAM_NODE * pnode = NULL;
    PANOS_DECLARE_FUNCTION("COREDIAG_PARAM_GetInstanceRange");
    COREDIAG_FUNCTION_ENTRY("COREDIAG_PARAM_GetInstanceRange");

    for (list = COREDIAG_LIST_TYPES_GET_PARAM_LIST; list < COREDIAG_LIST_TYPES_END; list ++)
    {
        pnode = COREDIAG_PARAM_FindParamFromRegisteredList(list,param);     
        if (pnode != NULL)
        {
            break;
        }
    }
    
    if ((pnode == NULL) || (pnode->client_info->is_client_valid == false) ||
         (pnode->client_info->handler_list.GetInstanceRangeCB == NULL))
    {
        status = COREDIAG_API_STATUS_INVALID_PARAMETER;
        COREDIAG_MESSAGE_ERROR("Parameter not available ");
    }
    else
    {
		PANOS_LOG_INFO("[COREDIAG_API][CD->MW] GIR param=%s",DCF_GetParamName(param));
        status = (*pnode->client_info->handler_list.GetInstanceRangeCB)(
                                param,dimension,
                                pFirstIndex,(uint32_t*)num_instances); /* TODO fix internal API */
		PANOS_LOG_INFO("[COREDIAG_API][CD->MW] GIR param=%s 1st=%d NI=%d",DCF_GetParamName(param),*pFirstIndex,*num_instances);
    }

    COREDIAG_FUNCTION_EXIT("COREDIAG_PARAM_GetInstanceRange",status);
    return ( status );
}



 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_ParamList_Create
 *  Description   : This is the function that creates a list for the requested 
                    parameters. CoreDiag finds the client that has registered
                    with the first parameter in the list and calls the 
                    respective client function to create the list.
 *  Parameters    : request_handle - the request handle for the list creation
                    params - the list of parameters 
                    num_params - the number of parameters
                    num_instances - the number of instances of the parameter
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_LIST_CREATE_PARAM_NOT_SUPPORTED
                    COREDIAG_API_STATUS_LIST_CREATE_SUCCESS
                    COREDIAG_API_STATUS_LIST_CREATE_FAILED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_LIST_ParamList_Create
                                (COREDIAG_API_REQ_H request_handle, 
                                COREDIAG_API_PARAM *params, 
                                uint32_t num_params )
{
    
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_REGISTERED_CLIENTS_INFO * client=NULL;
    COREDIAG_PARAM_INFO *parameter=NULL;
    uint32_t count = 0;
    COREDIAG_FUNCTION_ENTRY("COREDIAG_LIST_ParamList_Create");
    client = COREDIAG_CLIENT_GetClient(params[0]);

    if ((client == NULL) ||(client->is_client_valid == false) ||
        (client->handler_list.CreateListCB == NULL))
    {
        status = COREDIAG_API_STATUS_LIST_CREATE_PARAM_NOT_SUPPORTED;
        COREDIAG_MESSAGE_ERROR("List Creation Not Supported for the paramter");
    }
    else
    {
        parameter = COREDIAG_HANDLE_StoreHandle(request_handle);

        if ( parameter == NULL )
        {            
            status = COREDIAG_API_STATUS_LIST_CREATE_FAILED;
            COREDIAG_MESSAGE_ERROR("Request not stored as maximum requests reached ");
        }
        else
        {
            parameter->request_paramater = COREDIAG_REQUEST_LIST;
            parameter->num_instances = NUM_INSTANCES;
            
            parameter->param_list = COREDIAG_LIST_TYPES_GET_PARAM_LIST;
            parameter->list_member.num_params = num_params;

            for (count = 0; count < num_params; count ++)
            {
                parameter->list_member.parameter[count] = *(params + count);
            }
            
            /* If the client supports create list, the corresponding create list is called */
            //status =  (*client->handler_list.CreateListCB)(num_params, params, parameter);
            status =  (*client->handler_list.CreateListCB)(request_handle, params, num_params);
            status = COREDIAG_DetermineResponseStatus(status, request_handle, 
                                                COREDIAG_LIST_TYPES_GET_PARAM_LIST, 
                                                COREDIAG_API_STATUS_LIST_CREATE_SUCCESS,
                                                COREDIAG_API_STATUS_LIST_CREATE_SUCCESS,
                                                COREDIAG_API_STATUS_LIST_CREATE_FAILED);
        }
    }

    COREDIAG_FUNCTION_EXIT("COREDIAG_LIST_ParamList_Create",status);
    return ( status );
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_ParamList_Destroy
 *  Description   : This is the function that destroys the list for the requested 
                    parameters. CoreDiag finds the client that has registered
                    with the first parameter in the list and calls the 
                    respective client function to destroy the list.
 *  Parameters    : request_handle - the request handle for the list creation
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_STATUS_INVALID_PARAMETER
                    COREDIAG_API_STATUS_LIST_DESTROY_FAILED
                    COREDIAG_API_STATUS_LIST_DESTROY_SUCCESS
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_LIST_ParamList_Destroy(COREDIAG_API_REQ_H request_handle )
{
        
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_REGISTERED_CLIENTS_INFO* client;
    COREDIAG_PARAM_INFO* param=NULL;
    
    COREDIAG_FUNCTION_ENTRY("COREDIAG_LIST_ParamList_Destroy");
    do
    {
        param = COREDIAG_HANDLE_StoreHandle(request_handle);
        if (param == NULL) 
        {
           status = COREDIAG_API_STATUS_INVALID_PARAMETER;
           COREDIAG_MESSAGE_ERROR("Failed to get handle");
           break;
        }

        client = COREDIAG_CLIENT_GetClient(param->list_member.parameter[0]);
            
        if ((client == NULL) || (client->is_client_valid == false) || 
            (client->handler_list.DestroyListCB == NULL))
        {
            status = COREDIAG_API_STATUS_LIST_DESTROY_FAILED;
            COREDIAG_MESSAGE_ERROR("List Destroy Failed");
            break;   
        }
        
        status = (*client->handler_list.DestroyListCB)(request_handle);
            
        status |= COREDIAG_HANDLE_FreeRequestHandle(request_handle); 
    } while (0);

    COREDIAG_FUNCTION_EXIT("COREDIAG_LIST_ParamList_Destroy",status);
    return ( status );
}

  /*****************************************************************************
 *
 *  Function Name : COREDIAG_ATTRIBUTE_Notify_Value
 *  Description   : This is the function called by Panorama to notify the value
                    of an attribute. This is not currently implemented.. 
 *  Parameters    : attribute_code - the attribute code
                    attribute_value - the value of the attribute
 *  Returns       : COREDIAG_API_STATUS_NOT_SUPPORTED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_ATTRIBUTE_Notify_Value( void )
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_SUPPORTED;
    return ( status );
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_CLIENT_Unregister
 *  Description   : This is the function called to unregister with 
                    CoreDiag. The client is identified based on the client handle.
 *  Parameters    : client_handle - the unique identifier generated for each client

 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
                    COREDIAG_API_HANDLE_INVALID_HANDLE
                    COREDIAG_API_STATUS_UNREGISTRATION_FAILED
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_CLIENT_Unregister
                                    ( COREDIAG_API_REQ_H client_handle )
{
    
    
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_REGISTERED_CLIENTS_INFO *client_info = NULL;
    
    COREDIAG_FUNCTION_ENTRY("COREDIAG_CLIENT_Unregister");
    
    do
    {
        
        if (client_handle == COREDIAG_API_HANDLE_INVALID_HANDLE)
        {
            status = COREDIAG_API_STATUS_INVALID_HANDLE;
            COREDIAG_MESSAGE_ERROR("Failed to get handle");
            break;
        }
        /* Identify the client who has to be unregistered */
        client_info = COREDIAG_CLIENT_GetClientByHandle(client_handle);

        if (client_info == NULL)
        {

            status = COREDIAG_API_STATUS_UNREGISTRATION_FAILED;
            COREDIAG_MESSAGE_ERROR("Unregistration Failed");
            break;
        }
        /* Decrement the number of registered clients */
        DECREMENT_CLIENT_COUNT;
        client_info->is_client_valid = false;
        status = COREDIAG_API_STATUS_OK;
          
    } while (0);

    COREDIAG_FUNCTION_EXIT("COREDIAG_CLIENT_Unregister",status);
    return ( status );
}


#ifdef COREDIAG_DEBUG
COREDIAG_PARAM_INFO* Test_COREDIAG_HANDLE_StoreHandle( COREDIAG_API_REQ_H request_handle )
{
    COREDIAG_PARAM_INFO* test_payload = NULL;
    test_payload = COREDIAG_HANDLE_StoreHandle(request_handle);
    return test_payload;
}
#endif
