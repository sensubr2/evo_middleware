/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Companion Device
*  Task/Module Name       : UMS Data Manager
*  File Name              : ums_dm_planner_plugin_if.h
*  Author                 :
*  Originated             :
*
*  Description            : This file is internal header file to planner plugin
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _UMS_DM_PLANNER_PLUGIN_IF_INCLUDED
#define _UMS_DM_PLANNER_PLUGIN_IF_INCLUDED

STATUS UMS_DM_PLANNER_PLUGIN_Initialise(void);
STATUS UMS_DM_PLANNER_PLUGIN_Term(void);
STATUS UMS_DM_PLANNER_PLUGIN_GetContainerID(uint32_t *pvr_container_id);
STATUS UMS_DM_PLANNER_PLUGIN_RegisterFeature(void);
STATUS UMS_DM_PLANNER_PLUGIN_RegisterContainer(ULONG * pContainerID);
UMS_DM_PROPERTY_TABLE_INDEX * UMS_DM_PLANNER_PLUGIN_GetContainerIndexList(uint32_t * prop_count);
STATUS UMS_DM_PLANNER_PLUGIN_ParseUri(UBYTE *uri,
                                        UMS_DM_URI_EXTRACT *extract);
STATUS UMS_DM_PLANNER_PLUGIN_FeatureChangeNotifyCB(ULONG feature,
                                                    BOOLEAN enabled);
#endif /* !_UMS_DM_PLANNER_PLUGIN_IF_INCLUDED */

