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
*  File Name           :    ums_dm_hn.h
*  Author              :    Madhusudhan N
*  Originated          :
                       :
*
*
*******************************************************************************/
#ifndef UMS_DM_HN_INC
#define UMS_DM_HN_INC

#include <stdio.h>

#include "apixdbg.h"
#include "coredbg.h"
#include "ma_db_type.h"
#include "ma_db_api.h"

#if (!defined(__STDC_VERSION__)) || (__STDC_VERSION__ < 199901L)
#if (defined(__GNUC__) && (__GNUC__ >= 2)) || defined(__FUNCTION__)
/* __FUNCTION__ was common prior to C99. In particular some of the
 * older Microsoft and gcc compilers support it. */
#define __func__ __FUNCTION__
#else
#define __func__ "NULL_FN"
#endif /* __FUNCTION__ not available */
#endif /* C99 not available */

#define UMS_DM_HN_FUNC_ENTRY()        UMS_DM_HN_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__func__,"Entry"))
#define UMS_DM_HN_FUNC_EXIT(status)   UMS_DM_HN_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,__func__,"Exit Status: 0X%x",status))

typedef enum
{
    UMS_DM_HN_LIST_OBJ = 0,
    UMS_DM_HN_CONT_OBJ = 1,
    UMS_DM_HN_LOCATED_OBJ = 2
}UMS_DM_HN_OBJECT_HANDLE_TYPE;

typedef struct
{
    UMS_DM_HN_OBJECT_HANDLE_TYPE type;
    MA_DB_RESPONSE_HANDLE db_resp_handle;
    MA_DB_OBJECT_HANDLE object_handle;
}UMS_DM_HN_OBJ_HANDLE;

typedef struct
{
    UMS_DM_PROPERTY_TABLE_INDEX global_table_prop_id;
    MA_DB_PROPERTY_ID   db_prop_id;
    UMS_CDS_ReadPropVal prop_read_callback;
}UMS_DM_CONT_PROP;


STATUS UMS_DM_HN_Plugin_Init(void);
STATUS UMS_DM_HN_Plugin_Term(void);
void Ums_Dm_Hn_Get_Cont_Priv(void **priv);
uint32_t Ums_Dm_Hn_Get_Cont_Type(void);
UMS_DM_PROPERTY_TABLE_INDEX *UMS_DM_HN_Plugin_GetContainerIndexList(uint32_t *num_of_props);

#endif

