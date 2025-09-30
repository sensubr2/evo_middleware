/*****************************************************************************
*  Copyright (c) 2013  : Cisco
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Metadata Aggregator
*  Task/Module Name    :    UMS DM HN plugin
*  File Name           :    ums_dm_hn_items.h
*  Author              :    Madhusudhan N
*  Originated          :
*                      :
*
*******************************************************************************/
#ifndef UMS_DM_HN_ITEMS_INC
#define UMS_DM_HN_ITEMS_INC

#define UMS_DM_HN_AUDIO_ITEM_PREFIX              ("audio")
#define UMS_DM_HN_VIDEO_ITEM_PREFIX              ("video")

typedef STATUS(*UMS_DM_HN_Item_Type_Reg_Handler)(const UMS_String item_prefix,
                                                 uint32_t *item_type);

typedef struct
{
    MA_DB_OBJECT_TYPE db_obj_type;
    const UMS_String item_prefix;
    UMS_DM_HN_Item_Type_Reg_Handler reg_handler;
    uint32_t item_type;
}UMS_DM_HN_ITEM_TYPE_MAP;

typedef struct
{
    UMS_DM_PROPERTY_TABLE_INDEX     global_table_prop_id; /* global table Property ID */
    MA_DB_PROPERTY_ID               db_prop_id;           /* Database specific property ID */
    UMS_CDS_ReadPropVal read_prop_cb;                     /* Read property callback */
}UMS_DM_HN_ITEM_PROP_TABLE_ENTRY;

STATUS Ums_Dm_Hn_Register_Item_Types(void);

ULONG Ums_Dm_Hn_Get_Ums_Item_type(MA_DB_OBJECT_TYPE db_obj_type);


#endif

