/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  DBMAN
*  File Name           :  nwplbsi.h
*  Author              :  Srinivasar / Rohit / Srikantaa
*  Originated          :  20-April-2011
*
*  Description         :  Contains the SI related function implementation for
*                      :  Network playback, mainly ABR, HTTP TS Playback and
*                         HTTP Non TS Playback.
******************************************************************************/

#ifndef __NW_PLB_SI_H__

#ifdef _DEBUG
#define DO_NULL_SANITY(A) (NULL != A)
#else
#define DO_NULL_SANITY(A) (1==1)
#endif /*_DEBUG*/

extern OS_EVENT* g_nwf_list_sem ;
/*CQ 1728230 */
#if (defined(ENABLE_NWFILE_PLAYBACK) || defined(CABLE_VOD_PLAYER_USED) || defined(IP_VOD_PLAYER_USED) || defined(ENABLE_IP_MULTICAST_STREAMING))
#define NWF_LIST_SEM_PEND(X)   {NWF_SEM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, __func__, "Pend | NWF List Sem"));\
                                                 OSSemPend(g_nwf_list_sem, OS_NO_TIMEOUT, &X);\
                                                 if (X != OS_NO_ERR) {CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,__func__, "SEM PEnding Failed"));}}
#else
#define NWF_LIST_SEM_PEND(X) {X = OS_NO_ERR ;\
		                                        NWF_SEM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, __func__,"DUMMY FUNCTION"));}
#endif

#if (defined(ENABLE_NWFILE_PLAYBACK) || defined(CABLE_VOD_PLAYER_USED) || defined(IP_VOD_PLAYER_USED) || defined(ENABLE_IP_MULTICAST_STREAMING))
#define NWF_LIST_SEM_POST()    {OSSemPost(g_nwf_list_sem);\
                                               NWF_SEM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, __func__,"Post |NWF List Sem"));}    
#else
#define NWF_LIST_SEM_POST()  {NWF_SEM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, __func__,"DUMMY FUNCTION"));}
#endif

/*Other functions related to Service list etc will go in this latter*/
STATUS GetNwfDeliveryParams(const SERVICE_REF *service_ref, IP_DELIVERY_DESC_EX *delivery_params);
void IPServicesInit(void);
STATUS SetNwfDeliveryParams(SERVICE_REF *service_ref, IP_DELIVERY_DESC_EX *delivery_params);

STATUS ClearNwfDeliveryParams(const SERVICE_REF *service_ref);




#endif /*__NW_PLB_SI_H__*/
