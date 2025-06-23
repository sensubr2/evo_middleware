/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of Resource Pool Module                 *
*  File Name           :  NatResPool.h                                        *
*  Author              :  Arunkumar C                                         *
*                                                                             *
*  Originated          :  Monday, Sep 05, 2005                                *
*                                                                             *
*  Description         :  Interface to deal with EPG Resource Pool            *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.1  $$Author:   latishg  $$Date:   Nov 17 2006 18:26:02  $ *
*                                                                             *
******************************************************************************/

#ifndef _NAT_RESPOOL_H_
#define _NAT_RESPOOL_H_

#ifdef FEATURE_GIRGIT_1_0

#define NATRESPOOL_natSetResourcePoolListenerHandlerCallback    \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natSetResourcePoolListenerHandlerCallback

#define NATRESPOOL_natLoadFlashResource                     \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natLoadFlashResource

#define NATRESPOOL_natLoadDSMCCResource                     \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natLoadDSMCCResource

#define NATRESPOOL_natGetResourceDataFromID                 \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natGetResourceDataFromID

#define NATRESPOOL_natGetResourceVersion                    \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natGetResourceVersion

#define NATRESPOOL_natFreeResourceCache                     \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natFreeResourceCache

#define NATRESPOOL_natIsResourceLoaded                      \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natIsResourceLoaded

#define NATRESPOOL_natSetLinkType                           \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natSetLinkType

#define NATRESPOOL_natGetResourceDataFromIDOffset           \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natGetResourceDataFromIDOffset

#define NATRESPOOL_natSaveDSMCCResourceToFFS            \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natSaveDSMCCResourceToFFS

#define NATRESPOOL_natLoadFlashResourceFFS              \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natLoadFlashResourceFFS

#define NATRESPOOL_natSetStringLanguageType                     \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natSetStringLanguageType

#define NATRESPOOL_natGetStringResource                     \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natGetStringResource

#define NATRESPOOL_natDeleteFromFFS                         \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natDeleteFromFFS

#define NATRESPOOL_natGetResourceFileNames                  \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natGetResourceFileNames

#define NATRESPOOL_natGetNumberOfResourceFiles                    \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natGetNumberOfResourceFiles

#define NATRESPOOL_natGetLinkType                           \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natGetLinkType

#define NATRESPOOL_natLoadFromPersistentStore                           \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natLoadFromPersistentStore

#define NATRESPOOL_natSaveToPersistentStore                         \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natSaveToPersistentStore

#define NATRESPOOL_natLoadFromNetwork                           \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natLoadFromNetwork

#define NATRESPOOL_natAbortLoadFromNetwork                           \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natAbortLoadFromNetwork

#define NATRESPOOL_natReLoad                           \
    Java_com_nds_core_epg_ResPool_ResourceManagerImpl_natReLoad

#endif /* FEATURE_GIRGIT_1_0 */

#endif /* _NAT_RESPOOL_H_ */

