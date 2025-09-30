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


static COREDIAG_NODE_LINKABLE f_get_param_list[COREDIAG_HASH_TABLE_SIZE + 1];
static COREDIAG_NODE_LINKABLE f_set_param_list[COREDIAG_HASH_TABLE_SIZE + 1];
static COREDIAG_NODE_LINKABLE f_action_param_list[COREDIAG_HASH_TABLE_SIZE + 1];

static COREDIAG_NODE_LINKABLE f_corediag_free_list;
static COREDIAG_PARAM_NODE f_corediag_total_nodes[COREDIAG_MAX_TOTAL_ELEMENTS];

static COREDIAG_MONITORING_NODE_LINKABLE f_corediag_param_monitored_list[COREDIAG_HASH_TABLE_SIZE + 1];

static COREDIAG_MONITORING_NODE_LINKABLE f_corediag_free_monitoring_list;
static COREDIAG_PARAM_MONITORING_NODE f_corediag_total_monitoring_nodes[COREDIAG_MAX_TOTAL_ELEMENTS];

static void COREDIAG_LIST_InitList( COREDIAG_NODE_LINKABLE* list, uint16_t list_array_size );
static void COREDIAG_LIST_InitMonitoredList( COREDIAG_MONITORING_NODE_LINKABLE* list, uint16_t list_array_size );
static void COREDIAG_LIST_DestroyList( COREDIAG_NODE_LINKABLE* list, uint16_t list_array_size );
static void COREDIAG_LIST_DestroyMonitoredList (COREDIAG_MONITORING_NODE_LINKABLE* list, uint16_t list_array_size);
static void COREDIAG_LIST_InitFreeNodeLists( void );
static void COREDIAG_LIST_DestroyFreeNodeLists( void );

 /*****************************************************************************
 *
 *  Function Name : NodePush
 *  Description   : Pushes a node into the given list.
 *  Parameters    : list - the list to be populated
                    node - the node to be pushed
 *  Returns       : None
 *
 *****************************************************************************/
static void NodePush(COREDIAG_NODE_LINKABLE* list, COREDIAG_PARAM_NODE* node)
{
    node->next = list->head;
    list->head = node;
    list->count++;
}

 /*****************************************************************************
 *
 *  Function Name : MonitoredNodePush
 *  Description   : Pushes a node into the given list. This is used for the list
                    that maintaines the monitoring status
 *  Parameters    : list - the monitoring list to be populated
                    node - the node to be pushed
 *  Returns       : None
 *
 *****************************************************************************/
static void MonitoredNodePush(COREDIAG_MONITORING_NODE_LINKABLE* list, 
                                     COREDIAG_PARAM_MONITORING_NODE* node)
{
    node->next = list->head;
    list->head = node;
    list->count++;
}


 /*****************************************************************************
 *
 *  Function Name : NodePush
 *  Description   : Pops a node from the given list.
 *  Parameters    : list - the list from which a node is to be used
 *  Returns       : pnode - the node that has been popped
 *
 *****************************************************************************/
static COREDIAG_PARAM_NODE* NodePop( COREDIAG_NODE_LINKABLE *list)
{
    COREDIAG_PARAM_NODE *pnode = NULL;
    
    if ( list->count > 0 )
    {
        pnode = list->head;
        list->head = list->head->next;
        list->count--;
    }

    return ( pnode );
}
 /*****************************************************************************
 *
 *  Function Name : MonitoredNodePop
 *  Description   : Pushes a node into the given list. This is used for the list
                    that maintaines the monitoring status
 *  Parameters    : list - the monitoring list from which a node is to be used
 *  Returns       : pnode - the node that has been popped
 *
 *****************************************************************************/
static COREDIAG_PARAM_MONITORING_NODE* MonitoredNodePop( COREDIAG_MONITORING_NODE_LINKABLE *list)
{
    COREDIAG_PARAM_MONITORING_NODE *pnode = NULL;
    
    if ( list->count > 0 )
    {
        pnode = list->head;
        list->head = list->head->next;
        list->count--;
    }

    return ( pnode );
}
 /*****************************************************************************
 *
 *  Function Name : GetMatchingNode
 *  Description   : Finds the node by matching the input parameter with the 
                    nodes in the given list.
 *  Parameters    : list - the list to be searched
                    param - the parameter to be matched
 *  Returns       : pnode - the matching node
                    NULL - if there is no matching node    
 *
 *****************************************************************************/
static COREDIAG_PARAM_NODE* GetMatchingNode( COREDIAG_NODE_LINKABLE *list, 
                                                   COREDIAG_API_PARAM param )
{
    COREDIAG_PARAM_NODE *pnode = list->head;

    while ( pnode != NULL )
    {
        if ( pnode->param == param ) 
        {
            break;
        }

        pnode = pnode->next;
    }

    return ( pnode );
}

 /*****************************************************************************
 *
 *  Function Name : GetMatchingMonitoredNode
 *  Description   : Finds the node by matching the input parameter with the 
                    nodes in the given list.
 *  Parameters    : list - the list to be searched
                    param - the parameter to be matched
 *  Returns       : pnode - the matching node
                    NULL - if there is no matching node    
 *
 *****************************************************************************/
static COREDIAG_PARAM_MONITORING_NODE* GetMatchingMonitoredNode
                                            ( COREDIAG_MONITORING_NODE_LINKABLE* list, 
                                              COREDIAG_API_PARAM param )
{
    COREDIAG_PARAM_MONITORING_NODE *pnode = list->head;

    while ( pnode != NULL )
    {
        if (( pnode->param == param ) && (pnode->is_monitored == true))
        {
            break;
        }

        pnode = pnode->next;
    }

    return ( pnode );
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_FindMatchingNode
 *  Description   : Finds the node by matching the input parameter with the 
                    node index in the list containing the monitored parameters.
 *  Parameters    : nodeindex - the index of the node 
                    param - the parameter to be matched
 *  Returns       : the matching node
                    NULL - if there is no matching node    
 *
 *****************************************************************************/
void* COREDIAG_LIST_FindMatchingNode(uint32_t nodeindex, 
                                                  COREDIAG_API_PARAM param)
{
    return ( f_corediag_param_monitored_list[nodeindex].GetMatchingMonitoredNode )( &(f_corediag_param_monitored_list[nodeindex]), param );
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_FreeMonitoredNode
 *  Description   : Frees the node by matching the node index in the list 
                    containing the monitored parameters. This is called when 
                    monitoring of the parameter is disabled.
 *  Parameters    : nodeindex - the index of the node 
                    param - the parameter to be matched
 *  Returns       : None
 *
 *****************************************************************************/
void COREDIAG_LIST_FreeMonitoredNode( uint16_t node_index, 
                                            COREDIAG_PARAM_MONITORING_NODE* pnode )
{

    if ( pnode != NULL )
    {
        pnode = (f_corediag_param_monitored_list[node_index].Pop)(&(f_corediag_param_monitored_list[node_index]));
        if ( pnode != NULL ) 
        {
            (f_corediag_free_monitoring_list.Push)( &f_corediag_free_monitoring_list, pnode );            
        }
    }        
}


 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_Init
 *  Description   : Initialised the internal components of the CoreDiag module 
 *  Parameters    : None
 *  Returns       : None
 *
 *****************************************************************************/
void COREDIAG_LIST_Init( void )
{

    COREDIAG_MESSAGE_LOG("COREDIAG_LIST_Init");
    
    COREDIAG_LIST_InitFreeNodeLists( );
    
    COREDIAG_LIST_InitList(&f_get_param_list[0], COREDIAG_HASH_TABLE_SIZE);
    COREDIAG_LIST_InitList(&f_set_param_list[0], COREDIAG_HASH_TABLE_SIZE);
    COREDIAG_LIST_InitList(&f_action_param_list[0], COREDIAG_HASH_TABLE_SIZE );

    COREDIAG_LIST_InitialiseClientParamLists( );
    COREDIAG_LIST_InitMonitoredList(&f_corediag_param_monitored_list[0], COREDIAG_HASH_TABLE_SIZE );

}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_Term
 *  Description   : Termiantes the internal components of the CoreDiag module 
 *  Parameters    : None
 *  Returns       : None
 *
 *****************************************************************************/
void COREDIAG_LIST_Term( void )
{
    COREDIAG_MESSAGE_LOG("COREDIAG_LIST_Term");

    COREDIAG_LIST_DestroyList(&(f_get_param_list[0]), COREDIAG_HASH_TABLE_SIZE );
    COREDIAG_LIST_DestroyList(&(f_set_param_list[0]), COREDIAG_HASH_TABLE_SIZE );
    COREDIAG_LIST_DestroyList(&(f_action_param_list[0]), COREDIAG_HASH_TABLE_SIZE );

    COREDIAG_LIST_DestroyMonitoredList(&f_corediag_param_monitored_list[0], COREDIAG_HASH_TABLE_SIZE  );

    COREDIAG_LIST_DestroyFreeNodeLists();
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_InitFreeNodeLists
 *  Description   : Initialised the free lists of the CoreDiag module 
 *  Parameters    : None
 *  Returns       : None
 *
 *****************************************************************************/
static void COREDIAG_LIST_InitFreeNodeLists( void )
{
    uint16_t count = 0;

    f_corediag_free_list.count = 0;
    f_corediag_free_list.head = NULL;
    f_corediag_free_list.Push = NodePush;
    f_corediag_free_list.Pop = NodePop;


    f_corediag_free_monitoring_list.count = 0;
    f_corediag_free_monitoring_list.head = NULL;
    f_corediag_free_monitoring_list.Push = MonitoredNodePush;
    f_corediag_free_monitoring_list.Pop = MonitoredNodePop;
    
    for ( count = 0; count < COREDIAG_MAX_TOTAL_ELEMENTS; count++ )
    {

        f_corediag_total_nodes[count].param = 0;
        f_corediag_total_nodes[count].client_info = NULL;
        f_corediag_total_nodes[count].next = NULL;
        (f_corediag_free_list.Push)( &f_corediag_free_list,
                                                 &f_corediag_total_nodes[count] );
        (f_corediag_free_monitoring_list.Push)(&f_corediag_free_monitoring_list, 
                                                 &f_corediag_total_monitoring_nodes[count] );
        
    }
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_DestroyFreeNodeLists
 *  Description   : Destroys the free lists of the CoreDiag module 
 *  Parameters    : None
 *  Returns       : None
 *
 *****************************************************************************/
static void COREDIAG_LIST_DestroyFreeNodeLists( void )
{
    uint16_t count = 0;
    
    for ( count = 0; count < COREDIAG_MAX_TOTAL_ELEMENTS; count++ )
    {
        (void)(f_corediag_free_list.Pop)( &f_corediag_free_list );
        (void)(f_corediag_free_monitoring_list.Pop)(&f_corediag_free_monitoring_list);
    }
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_InitList
 *  Description   : Initialised the list with the size. An array with column 
                    number as list_array_size is created.
 *  Parameters    : list - the list to be created
                    list_array_size - the size of the list (no : of columns)
 *  Returns       : None
 *
 *****************************************************************************/
static void COREDIAG_LIST_InitList( COREDIAG_NODE_LINKABLE* list, 
                                            uint16_t list_array_size)
                                               
{
    
    uint16_t count = 0;
    
    COREDIAG_MESSAGE_LOG("COREDIAG_LIST_InitList");
    for ( count = 0; count < list_array_size; count++ )
    {
        list[count].count = 0;
        list[count].head = NULL;
        list[count].Push = NodePush;
        list[count].Pop = NodePop;
        list[count].GetMatchingNode = GetMatchingNode;
    }
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_InitMonitoredList
 *  Description   : Initialised the monitored list with the size. An array with 
                    column number as list_array_size is created.
 *  Parameters    : list - the monitoring list to be created
                    list_array_size - the size of the list
 *  Returns       : None
 *
 *****************************************************************************/
static void COREDIAG_LIST_InitMonitoredList( COREDIAG_MONITORING_NODE_LINKABLE* list, 
                                                       uint16_t list_array_size)
                                            
{
    uint16_t count = 0;
    
    for ( count = 0; count < list_array_size; count++ )
    {
        list[count].count = 0;
        list[count].head = NULL;
        list[count].Push = MonitoredNodePush;
        list[count].Pop = MonitoredNodePop;
        list[count].GetMatchingMonitoredNode = GetMatchingMonitoredNode;
    }
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_DestroyList
 *  Description   : Destroys the list given in the input 
 *  Parameters    : list - the list to be destroyed
                    list_array_size - the size of the list (no : of columns)
 *  Returns       : None
 *
 *****************************************************************************/
static void COREDIAG_LIST_DestroyList( COREDIAG_NODE_LINKABLE* list,
                                                 uint16_t list_array_size )
{
    uint16_t count = 0;
    COREDIAG_PARAM_NODE *pnode = NULL;

    for ( count = 0; count < list_array_size; count++ )
    {
        pnode = list[count].head;
        while ( pnode != NULL )
        {
            pnode = (list[count].Pop)( &(list[count]) );
        }        
    }
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_DestroyMonitoredList
 *  Description   : Destroys the list given in the input 
 *  Parameters    : list - the monitoring list to be destroyed
                    list_array_size - the size of the list (no : of columns)
 *  Returns       : None
 *
 *****************************************************************************/
static void COREDIAG_LIST_DestroyMonitoredList
                                    ( COREDIAG_MONITORING_NODE_LINKABLE* list, 
                                      uint16_t list_array_size )
{
    uint16_t count = 0;
    COREDIAG_PARAM_MONITORING_NODE* pnode = NULL;

    for ( count = 0; count < list_array_size; count++ )
    {
        pnode = list[count].head;
        while ( pnode != NULL )
        {
            pnode = (list[count].Pop)( &(list[count]) );
        }        
    }
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_GetFreeNode
 *  Description   : Gets a free node from the free list. This internally 
                    used the NodePop function
 *  Parameters    : None
 *  Returns       : None
 *
 *****************************************************************************/
COREDIAG_PARAM_NODE* COREDIAG_LIST_GetFreeNode( void )
{
    return (f_corediag_free_list.Pop)( &f_corediag_free_list );
}
 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_GetFreeMonitoredNode
 *  Description   : Gets a free node from the free list for monitoring
 *  Parameters    : None
 *  Returns       : None
 *
 *****************************************************************************/
COREDIAG_PARAM_MONITORING_NODE* COREDIAG_LIST_GetFreeMonitoredNode( void )
{
    return (f_corediag_free_monitoring_list.Pop)( &f_corediag_free_monitoring_list);
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_AddNode
 *  Description   : Adds a node to the list depending on the type of the 
                    parameter. The node_index is calculated based on the 
                    value of the parameter. This internally calls NodePush
 *  Parameters    : list_type - type of list
                    node_index - index based on parameter value
                    pnode - node to be added to the list
 *  Returns       : COREDIAG_API_STATUS_OK
                    COREDIAG_API_STATUS_NOT_OK
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_LIST_AddNode( COREDIAG_LIST_TYPES list_type,
                                                      uint16_t node_index, 
                                                      COREDIAG_PARAM_NODE *pnode )
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_OK;
    switch ( list_type )
    {

        case COREDIAG_LIST_TYPES_GET_PARAM_LIST:
            (f_get_param_list[node_index].Push)(&(f_get_param_list[node_index]), pnode);
            break;
            
        case COREDIAG_LIST_TYPES_SET_PARAM_LIST:
            (f_set_param_list[node_index].Push)(&(f_set_param_list[node_index]), pnode);
            break;
            
        case COREDIAG_LIST_TYPES_ACTION_PARAM_LIST:
            (f_action_param_list[node_index].Push)(&(f_action_param_list[node_index]), pnode );
            break;
            
        default:
            status = COREDIAG_API_STATUS_NOT_OK;
            break;    
    }

    return ( status );
}


 /*****************************************************************************
 *
 *  Function Name : COREDIAG_LIST_AddMonitoredNode
 *  Description   : Adds a node to the list maintained for monitoring the 
                    parameters. The node_index is calculated based on the 
                    value of the parameter. This internally calls NodePush
 *  Parameters    : list_type - type of list
                    node_index - index based on parameter value
                    pnode - node to be added to the list
 *  Returns       : None
 *
 *****************************************************************************/

void COREDIAG_LIST_AddMonitoredNode( uint16_t node_index, 
                                            COREDIAG_PARAM_MONITORING_NODE* pnode )
{
    (f_corediag_param_monitored_list[node_index].Push)(&(f_corediag_param_monitored_list[node_index]), pnode);     
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_PARAM_FindParamFromRegisteredList
 *  Description   : Searchs for the list for a node that containes the given 
                    parameter. A node will be found only if the paramter has 
                    been registered 
 *  Parameters    : list_type - type of list
                    param - the paramter 
 *  Returns       : node - if a matching node is found
                    NULL - if no matching node is found
 *
 *****************************************************************************/
COREDIAG_PARAM_NODE* COREDIAG_PARAM_FindParamFromRegisteredList(
                                COREDIAG_LIST_TYPES list_type,
                                COREDIAG_API_PARAM param )
{
    uint16_t hash_index = (uint16_t)( param % COREDIAG_HASH_TABLE_SIZE);
    COREDIAG_PARAM_NODE *node = NULL;
    switch (list_type)
    {
        case COREDIAG_LIST_TYPES_GET_PARAM_LIST:
            node = ( f_get_param_list[hash_index].GetMatchingNode )( &(f_get_param_list[hash_index]), param );
            break;
            
        case COREDIAG_LIST_TYPES_SET_PARAM_LIST:
            node = ( f_set_param_list[hash_index].GetMatchingNode )( &(f_set_param_list[hash_index]), param );
            break;
            
        case COREDIAG_LIST_TYPES_ACTION_PARAM_LIST:
            node = ( f_action_param_list[hash_index].GetMatchingNode )( &(f_action_param_list[hash_index]), param );
            break;

        default:
            break;
    }
    return ( node );
}

#ifdef COREDIAG_DEBUG
void dump_param_list( COREDIAG_LIST_TYPES list_type )
{
    uint16_t count = 0;
    COREDIAG_PARAM_NODE *pnode = NULL;
    COREDIAG_PARAM_MONITORING_NODE *pmon=NULL;

    switch ( list_type )
    {

        case COREDIAG_LIST_TYPES_GET_PARAM_LIST:
            for ( count = 0; count < COREDIAG_HASH_TABLE_SIZE; count++ )
            {
                printf("dump_get_param_list:: count:%d\n", count);
                pnode = f_get_param_list[count].head;
                while ( pnode != NULL )
                {
                    printf("dump_get_param_list::Node:%d\n", pnode);
                    printf("dump_get_param_list::NodeParam:%d\n", pnode->param);
                    printf("dump_get_param_list::Flag:%d\n", pnode->client_info->is_client_valid);
                    pnode = pnode->next;
                }
            }
            break;

        case COREDIAG_LIST_TYPES_SET_PARAM_LIST:
            for ( count = 0; count < COREDIAG_HASH_TABLE_SIZE; count++ )
            {
                printf("dump_set_param_list:: count:%d\n", count);
                pnode = f_set_param_list[count].head;
                while ( pnode != NULL )
                {
                    printf("dump_set_param_list::Node:%d\n", pnode);
                    pnode = pnode->next;
                }
            }
            break;

        case COREDIAG_LIST_TYPES_ACTION_PARAM_LIST:
            for ( count = 0; count < COREDIAG_HASH_TABLE_SIZE; count++ )
            {
                printf("dump_doaction_param_list:: count:%d\n", count);
                pnode = f_action_param_list[count].head;
                while ( pnode != NULL )
                {
                    printf("dump_doaction_param_list::Node:%d\n", pnode);
                    pnode = pnode->next;
                }
            }
            break;
                     
        default:
        for ( count = 0; count < COREDIAG_HASH_TABLE_SIZE; count++ )
            {
                printf("dump_mon_param_list:: count:%d\n", count);
                pmon= f_corediag_param_monitored_list[count].head;
                while ( pmon != NULL )
                {
                    printf("dump_mon_param_list::Node:%d\n", pmon);
                    pmon = pmon->next;
                }
            }
            break;


    }
}
#endif
