/******************************************************************************
*           Copyright (c) 2014       : CISCO
*                                                         
*            P R O P R I E T A R Y       C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in Cisco           
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*                                                                             
*  Project Name		:  EPGE                                
*  Task/Module Name	:  Native interface declarations for IO operations
*  File Name			:  Natmetadata.h                                 
*  Author				:  Basawaraj B                                  
*  Originated			:                                                     
*                                                                            
*  Description			:  Interfaces declarations for IO operations      
*                                                                           
******************************************************************************/

#ifndef _NAT_METADATA_
#define _NAT_METADATA_

typedef struct
    _JNI_DROID_EVENT_METADATA_IMPL
    {
        jstring		eventName;
		jstring		eventSynopsis;
		jstring		channelName;
        jint		startTime;
        jint		duration;
        jint		rating;
		jint		channelNumber;
		jint		reminderStatus;
		jint 		genreCategory;
		jint		downloadStatus;	

    } JNI_DROID_EVENT_METADATA_IMPL;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_DROID_EVENT_METADATA_IMPL * JNI_DROID_EVENT_METADATA_IMPL_OBJREF;
#else
    typedef jobject JNI_DROID_EVENT_METADATA_IMPL_OBJREF;
#endif

#define NATMETADATA_nateventMetadata		\
		Java_com_nds_core_epg_droid_MetadataImpl_nateventMetadata

#define NATMETADATA_natwriteReminderMetadataToFile		\
		Java_com_nds_core_epg_droid_MetadataImpl_natwriteReminderMetadataToFile

#define NATMETADATA_natreadReminderMetadataFromFile		\
		Java_com_nds_core_epg_droid_MetadataImpl_natreadReminderMetadataFromFile

#define NATMETADATA_natwritePdlMetadataToFile		\
		Java_com_nds_core_epg_droid_MetadataImpl_natwritePdlMetadataToFile

#define NATMETADATA_natreadPdlMetadataFromFile		\
		Java_com_nds_core_epg_droid_MetadataImpl_natreadPdlMetadataFromFile

#endif /*  _NAT_METADATA_ */

