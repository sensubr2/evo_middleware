/******************************************************************************
*       Copyright (c) 2008		 : NDS - News Digital Systems
*
*       P R O P R I E T A R Y		 C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  
* without whose prior written permission its contents must not be published,  
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name         :  VMEngine
*  Task/Module Name     :  Native part of software download module
*  File Name            :  natswdwld.h
*  Author               :  Kalyanasundaram G
*  Originated           :
*
*  Description          :  Interface to deal with IP Manager
*
*
*******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
******************************************************************************/

#ifndef _NAT_SWDWLD_H_
#define _NAT_SWDWLD_H_

#define NATSWDWLD_natInitiateSoftwareDownload    \
        Java_com_nds_core_softwaredownload_SoftwareDownloadManager_natInitiateSoftwareDownload
        
#define NATSWDWLD_natIsSoftwareDownloadAvailable    \
        Java_com_nds_core_softwaredownload_SoftwareDownloadManager_natIsSoftwareDownloadAvailable

#define NATSWDWLD_natGetSoftwareDownloadEventType    \
        Java_com_nds_core_softwaredownload_SoftwareDownloadManager_natGetSoftwareDownloadEventType

#define NATSWDWLD_natSetSoftwareDownloadListenerCallback    \
        Java_com_nds_core_softwaredownload_SoftwareDownloadManager_natSetSoftwareDownloadCallback
#endif

