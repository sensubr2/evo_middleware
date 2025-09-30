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

#ifndef COREDIAG_INT_H
#define COREDIAG_INT_H

#include "corediag_params_api.h"
#include "corediag_client.h"

#ifndef CORE_CONFIG_MAX_NUM_PANORAMA_GET_PARAMS_SUPPORTED
#define CORE_CONFIG_MAX_NUM_PANORAMA_GET_PARAMS_SUPPORTED ( 250 )
#endif

#ifndef CORE_CONFIG_MAX_NUM_PANORAMA_SET_PARAMS_SUPPORTED
#define CORE_CONFIG_MAX_NUM_PANORAMA_SET_PARAMS_SUPPORTED ( 250 )
#endif

#ifndef CORE_CONFIG_MAX_NUM_PANORAMA_DO_ACTIONS_SUPPORTED
#define CORE_CONFIG_MAX_NUM_PANORAMA_DO_ACTIONS_SUPPORTED ( 10 )
#endif

#ifndef CORE_CONFIG_MAX_NUM_ELEMENTS_FOR_QUERY_SUPPORTED
#define CORE_CONFIG_MAX_NUM_ELEMENTS_FOR_QUERY_SUPPORTED  ( 250 )
#endif

/*! \brief This will be the maximum number of clients supported. */
#define COREDIAG_CLIENT_MAX_NUM_ELEMENTS     ( 4 )

/*! \brief This shall be the maximum number of elements for which GET PARAM shall be supported. */
#define COREDIAG_GET_PARAM_MAX_NUM_ELEMENTS  ( CORE_CONFIG_MAX_NUM_PANORAMA_GET_PARAMS_SUPPORTED )

/*! \brief This shall be the maximum number of elements for which SET PARAM shall be supported. */
#define COREDIAG_SET_PARAM_MAX_NUM_ELEMENTS  ( CORE_CONFIG_MAX_NUM_PANORAMA_SET_PARAMS_SUPPORTED )

/*! \brief This shall be the maximum number of elements for which DO ACTION shall be supported. */
#define COREDIAG_DO_ACTIONS_MAX_NUM_ELEMENTS ( CORE_CONFIG_MAX_NUM_PANORAMA_DO_ACTIONS_SUPPORTED )

#define COREDIAG_MAX_TOTAL_ELEMENTS          ( COREDIAG_GET_PARAM_MAX_NUM_ELEMENTS + \
                                               COREDIAG_SET_PARAM_MAX_NUM_ELEMENTS + \
                                               COREDIAG_DO_ACTIONS_MAX_NUM_ELEMENTS )

#define COREDIAG_MAX_ELEMENTS_IN_CALLBACK    ( CORE_CONFIG_MAX_NUM_ELEMENTS_FOR_QUERY_SUPPORTED )

/*! \brief This shall be the array size. */
#define COREDIAG_HASH_TABLE_SIZE             ( 50 )

#define INDEX_SIZE COREDIAG_HASH_TABLE_SIZE

#define COREDIAG_MALLOC(size) malloc(size)
#define COREDIAG_FREE(ptr) free(ptr)

#define REBOOT_CMD      "Reboot"
#define FACTORY_RESET   "FactoryReset"
#define FORMAT_HARDDISK "FormatDisk"

#define MAX_INSTANCES 10
#define COREDIAG_MAX_LIST_ELEMENTS           ( 10 )


typedef enum _COREDIAG_LIST_TYPES_
{
    COREDIAG_LIST_TYPES_START                  = 0X00,
    COREDIAG_LIST_TYPES_GET_PARAM_LIST         = 0X01,
    COREDIAG_LIST_TYPES_SET_PARAM_LIST         = 0X02,
    COREDIAG_LIST_TYPES_ACTION_PARAM_LIST      = 0X03,
    COREDIAG_LIST_TYPES_END                    = 0X04
} COREDIAG_LIST_TYPES;

typedef enum _COREDIAG_CHANGE_REQUEST_TYPE_
{
    COREDIAG_CHANGE_REQUEST_TYPE_START            = 0X00,
    COREDIAG_CHANGE_REQUEST_TYPE_THRESHOLD_NOTIFY = 0X01,
    COREDIAG_CHANGE_REQUEST_TYPE_CHANGE_NOTIFY    = 0X02,
    COREDIAG_CHANGE_REQUEST_TYPE_NOT_MONITORED    = 0x03,
    COREDIAG_CHANGE_REQUEST_TYPE_END              = 0X04
} COREDIAG_CHANGE_REQUEST_TYPE;


typedef enum _COREDIAG_REQUEST_TYPE
{
    COREDIAG_REQUEST_UNINITIALISED = 0X00,
    COREDIAG_REQUEST_INDIVIDUAL    = 0X01,
    COREDIAG_REQUEST_LIST          = 0X02
} COREDIAG_REQUEST;

typedef struct _COREDIAG_REGISTERED_CLIENTS_INFO_
{    
    COREDIAG_HANDLER_LIST   handler_list;
    bool                    is_client_valid;
    uint32_t                client_handle;
} COREDIAG_REGISTERED_CLIENTS_INFO;

typedef struct _COREDIAG_PARAM_NODE_
{
    COREDIAG_API_PARAM                 param;
    COREDIAG_REGISTERED_CLIENTS_INFO   *client_info;
    struct _COREDIAG_PARAM_NODE_       *next;
} COREDIAG_PARAM_NODE;

typedef struct _COREDIAG_NODE_LINKABLE_
{
    COREDIAG_PARAM_NODE* head;
    COREDIAG_PARAM_NODE* (*Pop)( struct _COREDIAG_NODE_LINKABLE_ *list);
    COREDIAG_PARAM_NODE* (*GetMatchingNode)( struct _COREDIAG_NODE_LINKABLE_ *list, COREDIAG_API_PARAM param);
    void (*Push)(struct _COREDIAG_NODE_LINKABLE_* list, COREDIAG_PARAM_NODE* node);
    uint16_t count;
} COREDIAG_NODE_LINKABLE;


typedef struct 
{
    int32_t instance[COREDIAG_MAX_TOTAL_ELEMENTS];
    int32_t num_instances;
} INDIVIDUAL_PARAM_INFO;

typedef struct _COREDIAG_PARAM_MONITORING_NODE_
{
    bool                         is_monitored;
    COREDIAG_API_PARAM           param;
    COREDIAG_CHANGE_REQUEST_TYPE notify_type;
    COREDIAG_API_REQ_H           req_handle;
    COREDIAG_API_RELATION        relation;    
    struct  _COREDIAG_PARAM_MONITORING_NODE_ *next;
    COREDIAG_API_PARAMETER_VALUE value; 
    INDIVIDUAL_PARAM_INFO        param_instance; 
} COREDIAG_PARAM_MONITORING_NODE;


typedef struct _COREDIAG_MONITORING_NODE_LINKABLE_
{
    COREDIAG_PARAM_MONITORING_NODE* head;
    COREDIAG_PARAM_MONITORING_NODE* (*Pop)( struct _COREDIAG_MONITORING_NODE_LINKABLE_ *list);
    COREDIAG_PARAM_MONITORING_NODE* (*GetMatchingMonitoredNode)( struct _COREDIAG_MONITORING_NODE_LINKABLE_ *list, COREDIAG_API_PARAM param);
    void (*Push)(struct _COREDIAG_MONITORING_NODE_LINKABLE_* list, COREDIAG_PARAM_MONITORING_NODE* node);
    uint16_t count;
} COREDIAG_MONITORING_NODE_LINKABLE;


typedef struct 
{
    uint32_t            num_params;
    COREDIAG_API_PARAM  parameter[COREDIAG_MAX_LIST_ELEMENTS];
} LIST_PARAMETER ;

typedef struct
{
    uint32_t instance;
    bool     is_serviced;
} INSTANCE_PARAMETER;

typedef struct _COREDIAG_PARAM_INFO_
{
    bool                   is_slot_valid;
    COREDIAG_REQUEST       request_paramater;
    COREDIAG_LIST_TYPES    param_list;
    COREDIAG_API_REQ_H     request_handle;
    int32_t                num_instances;
    INSTANCE_PARAMETER     instance_info[MAX_INSTANCES];
    LIST_PARAMETER         list_member;
} COREDIAG_PARAM_INFO;

void COREDIAG_LIST_Term( void );
void COREDIAG_LIST_Init( void );

COREDIAG_API_REQ_H GetUniqueClientHandle( void );
bool IsCoreDiagInitialised( void );
bool IsMaxActiveClientsReached( void );
bool IsRequestHandleRepeated(COREDIAG_API_REQ_H request_handle);

COREDIAG_PARAM_NODE* COREDIAG_LIST_GetFreeNode( void );
COREDIAG_PARAM_MONITORING_NODE* COREDIAG_LIST_GetFreeMonitoredNode( void );
COREDIAG_API_STATUS COREDIAG_LIST_AddNode( COREDIAG_LIST_TYPES list_type, uint16_t node_index, COREDIAG_PARAM_NODE *pnode );
void COREDIAG_LIST_AddMonitoredNode( uint16_t node_index, COREDIAG_PARAM_MONITORING_NODE* pnode );
void* COREDIAG_LIST_FindMatchingNode(uint32_t index, COREDIAG_API_PARAM param);
void COREDIAG_LIST_FreeMonitoredNode( uint16_t node_index, COREDIAG_PARAM_MONITORING_NODE* pnode );
void COREDIAG_LIST_InitialiseClientParamLists( void );


COREDIAG_PARAM_NODE* COREDIAG_PARAM_FindParamFromRegisteredList(
                                COREDIAG_LIST_TYPES list_type,
                                COREDIAG_API_PARAM param );
COREDIAG_API_STATUS COREDIAG_HANDLE_FreeRequestHandle(COREDIAG_API_REQ_H request_handle);


COREDIAG_API_STATUS COREDIAG_CLIENT_Register(
                                COREDIAG_HANDLER_LIST handler,
                                COREDIAG_API_REQ_H client_handle );
COREDIAG_API_STATUS COREDIAG_PARAM_GetParam_Value(
                                COREDIAG_API_REQ_H request_handle, 
                                COREDIAG_API_PARAM param, const COREDIAG_PARAM_IVECTOR_t iVec);
COREDIAG_API_STATUS COREDIAG_PARAM_SetParam_Value(COREDIAG_API_REQ_H request_handle, 
                                                  COREDIAG_API_PARAM param, 
                                                  int32_t * indexed_instance_list, 
                                                  COREDIAG_API_PARAMETER_VALUE * param_value,
                                                  int32_t num_instances);
COREDIAG_API_STATUS COREDIAG_ACTION_Send_Command (COREDIAG_API_REQ_H request_handle, 
                                                  char * command, 
                                                  COREDIAG_API_ATTRIBUTE_OBJECT * attribute_list,
                                                  uint32_t attribute_count);
COREDIAG_API_STATUS COREDIAG_PARAM_Value_Change_Notification_Enable
                                                  (COREDIAG_API_PARAM param, 
                                                  int32_t * indexed_instance_list, 
                                                  int32_t num_instances);
COREDIAG_API_STATUS COREDIAG_PARAM_Value_Change_Notification_Disable
                                                  (COREDIAG_API_PARAM param,
                                                  int32_t * indexed_instance_list, 
                                                  int32_t num_instances);
COREDIAG_API_STATUS COREDIAG_PARAM_DriverThreshold_Enable
                                                  (COREDIAG_API_PARAM param, 
                                                   int32_t * indexed_instance_list, 
                                                   int32_t num_instances, 
                                                   COREDIAG_API_RELATION relation, 
                                                   COREDIAG_API_PARAMETER_VALUE * param_threshold_value);
COREDIAG_API_STATUS COREDIAG_PARAM_DriverThreshold_Disable
                                                  (COREDIAG_API_PARAM param, 
                                                   int32_t * indexed_instance_list, 
                                                   int32_t num_instances);
COREDIAG_API_STATUS COREDIAG_PARAM_GetNumInstances(COREDIAG_API_PARAM param, 
                                                    int32_t dimension, 
                                                    int32_t * num_instances);
COREDIAG_API_STATUS COREDIAG_PARAM_GetInstanceRange(COREDIAG_API_PARAM param, 
                                                    int32_t dimension, uint32_t *pFirstIndex,
                                                    int32_t *num_instances);
COREDIAG_API_STATUS COREDIAG_LIST_ParamList_Create(COREDIAG_API_REQ_H request_handle, 
                                                    COREDIAG_API_PARAM * params, 
                                                    uint32_t num_params);
COREDIAG_API_STATUS COREDIAG_LIST_ParamList_Destroy(COREDIAG_API_REQ_H request_handle);
COREDIAG_API_STATUS COREDIAG_ATTRIBUTE_Notify_Value(void);
COREDIAG_API_STATUS COREDIAG_CLIENT_Unregister( COREDIAG_API_REQ_H client_handle);

#endif /* COREDIAG_INT_H */
