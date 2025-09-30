/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :    UMS DM HN plugin
*  File Name           :    ums_dm_hn.h
*  Author              :    Madhusudhan N
*  Originated          :
                       :
*
*******************************************************************************/
#ifndef UMS_DM_ROOT_CONT_INC
#define UMS_DM_ROOT_CONT_INC

#define UMS_DM_ROOT_MSG(x)  CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, __FUNCTION__, x))
#define UMS_DM_ROOT_WNG(x)  CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, __FUNCTION__, x))
#define UMS_DM_ROOT_ERR(x)  CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __FUNCTION__, x))


#define UMS_DM_ROOT_FUNC_ENTRY()        CORE_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Entry"))
#define UMS_DM_ROOT_FUNC_EXIT(status)   CORE_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,__FUNCTION__,"Exit Status: %X",status))


#define UMS_DM_ROOT_CONT_NAME   "/"
#define UMS_DM_ROOT_CONT_CLASS  "object.container"

typedef struct
{
    UMS_DM_PROPERTY_TABLE_INDEX global_table_prop_id;
    UMS_CDS_ReadPropVal prop_read_callback;
}UMS_DM_ROOT_CONT_PROP;

STATUS UMS_DM_Root_Cont_Init(void);
UMS_DM_PROPERTY_TABLE_INDEX *UMS_DM_ROOT_CONT_GetContainerIndexList(uint32_t *num_of_props);


#endif


