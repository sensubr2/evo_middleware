/*****************************************************************************
*  Copyright (c) 2010       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :Configuration
*  File Name           :ppvr_search_handler.h
*  Author              :
*  Originated          :
*
*  Description         :Configurations for PPVR Component.
*
******************************************************************************/
#ifndef _PPVR_HANDLER_CFG_
#define _PPVR_HANDLER_CFG_

typedef struct _PPVR_PROPERTY_MAP_
{
    uint8_t *               column_name;
    uint8_t *               column_type;
    DBO_PVR_PROPERTY_ID     pvr_prop_id;
} PPVR_PROPERTY_MAP;

/* below enum is a duplicatino of _XTV_EVENT_RECORD_STATUS from  lpsapi_common.h to proper enum value mapping between DB and LPS */
typedef enum _PPVR_RECORD_STATUS
{
    PPVR_RECORD_STATUS_UNKNOWN             = 0,
    PPVR_RECORD_STATUS_RECORD              = 1,
    PPVR_RECORD_STATUS_RECORDING           = 2,
    PPVR_RECORD_STATUS_PARTIAL_RECORDED    = 3,
    PPVR_RECORD_STATUS_FAILED              = 4,
    PPVR_RECORD_STATUS_RECORDED            = 5,
    PPVR_RECORD_STATUS_PARTIAL_RECORDING   = 6,
    PPVR_RB_RECORDING                      = 7,
    PPVR_RB_PARTIAL_RECORDING              = 8
}PPVR_RECORD_STATUS;

typedef enum _XTV_EVENT_STATUS
{
    XTV_EVENT_STATUS_UNKNOWN                    = 0,
    XTV_EVENT_STATUS_CANCELED                   = 1,
    XTV_EVENT_STATUS_BOOKED                     = 2,
    XTV_EVENT_STATUS_DISAPPEARED                = 3,
    XTV_EVENT_STATUS_LIVE                       = 4
} XTV_EVENT_STATUS;
	 
typedef enum _XTV_EVENT_REMIND_STATUS
{
    XTV_EVENT_REMIND_STATUS_UNKNOWN             = 0,
    XTV_EVENT_REMIND_STATUS_REMIND              = 1,
    XTV_EVENT_REMIND_STATUS_REMINDED            = 2
} XTV_EVENT_REMIND_STATUS;

#define PPVR_VIRTUAL_PROP_SCHEMA_COL_NAME_SIZE	16

typedef enum _virtual_planner_prop_index
{
    VIR_PLANNER_PROP_GRP_COUNT_INDEX =0,
    VIR_PLANNER_PROP_TITLE_INDEX =1
} VIRTUAL_PLANNER_PROP_INDEX;


typedef enum SEARCH_REQ_TYPES_
{
    SEARCH_REQ_TYPE_UNDEF,
    SEARCH_REQ_TYPE_GROUP_RES_ONLY,
    SEARCH_REQ_TYPE_INDIVIDUAL_RES_ONLY,
    SEARCH_REQ_TYPE_GROUP_AND_INIDIVIDUAL_RES,
    SEARCH_REQ_TYPE_EXPANDED_RES_ONLY
}SEARCH_REQ_TYPES;

typedef struct _ppvr_virtual_property_schema_prop_
{
    VIRTUAL_PLANNER_PROP_INDEX vir_prop_index; 
    char     column_name[PPVR_VIRTUAL_PROP_SCHEMA_COL_NAME_SIZE];            /* Schema Name i.e.,Title, PrgId, Synps... */
    EMD_PLANNER_PROP_VIRTUAL vir_property;
}PPVR_VIRTUAL_PROPERTY_SCHEMA_PROP;
 
/* Delete Db Queries */
#define DBO_PPVR_DELETE_ALL_RECORDS(query_string, table_name) \
                       sprintf(query_string, "DELETE FROM %s;", table_name)

ULONG PPVR_RetrieveResultCallbackForVirtualProp(void *user_data,
                                    int argc,
                                    char* argv,
                                    char** azColName);
                       

#endif /* _PPVR_HANDLER_CFG_  */
