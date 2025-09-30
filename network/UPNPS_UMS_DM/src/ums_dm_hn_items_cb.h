/*****************************************************************************
*  Copyright (c) 2013 : Cisco
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :   Metadata Aggregator
*  Task/Module Name    :    UMS DM HN plugin
*  File Name           :    ums_dm_hn_items_cb.h
*  Author              :    Madhusudhan N
*  Originated          :
*                      :
*
*******************************************************************************/
#ifndef UMS_DM_HN_ITEMS_CB_INC
#define UMS_DM_HN_ITEMS_CB_INC

SYSTEM_STATUS Ums_Dm_Hn_Item_GetNumInst(void * client_prop_id,
                                 UMS_CDS_OBJECT_HANDLE object,
                                 void * priv,
                                 uint32_t * num_prop_inst);


SYSTEM_STATUS Ums_Dm_Hn_Item_ReadStringCB(void *client_prop_id,
                                                uint32_t instance,
                                                UMS_CDS_OBJECT_HANDLE object,
                                                void *priv,
                                                uint8_t *prop_value_buffer,
                                                uint32_t buffer_length);

SYSTEM_STATUS Ums_Dm_Hn_Item_ReadResSizeCB(void *client_prop_id,
                                                uint32_t instance,
                                                UMS_CDS_OBJECT_HANDLE object,
                                                void *priv,
                                                uint8_t *prop_value_buffer,
                                                uint32_t buffer_length);

SYSTEM_STATUS Ums_Dm_Hn_Item_ReadLongCB(void *client_prop_id,
                                                uint32_t instance,
                                                UMS_CDS_OBJECT_HANDLE object,
                                                void *priv,
                                                uint8_t *prop_value_buffer,
                                                uint32_t buffer_length);

SYSTEM_STATUS Ums_Dm_Hn_Item_ReadDurationCB(void *client_prop_id,
                                          uint32_t instance,
                                          UMS_CDS_OBJECT_HANDLE object,
                                          void *priv,
                                          uint8_t *prop_value_buffer,
                                          uint32_t buffer_length);

#endif

