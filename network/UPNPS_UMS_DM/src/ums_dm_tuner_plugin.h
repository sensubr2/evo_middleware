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
*  Project Name      : Companion Device
*  Task/Module Name  : EPG Container
*  File Name         : ums_dm_tuner_plugin.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This containes the declarations of the functions required to register container,
*                      item properties, and to allocate and free search and sort filters and list handle
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef UMS_DM_TUNER_PLUGIN_H
#define UMS_DM_TUNER_PLUGIN_H

#define TUNERCONT_FUNC_ENTRY()        TUNERCONT_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Entry"))
#define TUNERCONT_FUNC_EXIT(status)   TUNERCONT_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,__FUNCTION__,"Exit Status: %X",status))

#define TUNERCONT_CDS_ID_PREFIX       ("CHAN")
#define TUNERCONT_NAME                ("TUNER")
#define TUNERCONT_UPNP_CLASS          ("object.container.channelGroup")


/*enum declarations*/
typedef enum
{
    TUNERCONT_EVENT_PROP_TITLE,                /*00*/
    TUNERCONT_EVENT_PROP_CLASS,                /*01*/
    TUNERCONT_EVENT_PROP_RES,                  /*02*/
    TUNERCONT_EVENT_PROP_RES_PROTOCOL_INFO,    /*03*/
    TUNERCONT_EVENT_PROP_SERVICE_ID,           /*04*/
    TUNERCONT_EVENT_PROP_SERVICE_ID_TYPE,      /*05*/
    TUNERCONT_EVENT_PROP_SERVICE_NUMBER,       /*06*/
    TUNERCONT_EVENT_PROP_SERVICE_NAME,         /*07*/
    TUNERCONT_EVENT_PROP_GENRE,                /*08*/
    TUNERCONT_EVENT_PROP_SUB_GENRE,            /*09*/
    TUNERCONT_EVENT_PROP_FLAGS,                /*10*/
    TUNERCONT_EVENT_PROP_FLAGS_HD,             /*11*/
    TUNERCONT_EVENT_PROP_SERVICE_FLAGS,        /*12*/
    TUNERCONT_EVENT_PROP_SFLAGS_MANUALLY_ADDED,/*13*/
    TUNERCONT_EVENT_PROP_SFLAGS_IN_BOUQUET,    /*14*/
    TUNERCONT_EVENT_PROP_SFLAGS_HAS_CA,        /*15*/
    TUNERCONT_EVENT_MAX_PROP,
    TUNERCONT_EVENT_PROP_INVALID
}TUNERCONT_EVENT_PROPERTY;

/*Structure declarations*/
typedef struct
{
    TUNERCONT_EVENT_PROPERTY client_prop_id;
    UMS_DM_PROPERTY_TABLE_INDEX global_table_prop_id;
    UMS_CDS_ReadPropVal prop_read_callback;
}TUNERCONT_CLIENT_PROP_DETAILS;

typedef struct
{
    UMS_DM_PROPERTY_TABLE_INDEX global_table_prop_id;
    UMS_CDS_ReadPropVal prop_read_callback;
}TUNERCONT_CLIENT_CONT_PROP_DETAILS;

/*Function declarations*/

STATUS TUNERContainer_Init(void);
STATUS TUNERContainer_Term(void);

UMS_DM_PROPERTY_TABLE_INDEX *TUNERContainer_GetContainerIndexList(uint32_t *num_of_props);

STATUS TUNERContainer_RegisterItemProps(void);

STATUS TUNERContainer_RegisterFeature(void);

void TUNERContainer_GetContainerID(ULONG *cont_id);

STATUS UMS_DM_TUNER_PLUGIN_ParseUri(UBYTE *uri, UMS_DM_URI_EXTRACT *extract);

uint32_t TUNERContainer_GetItemType(void);


#endif
