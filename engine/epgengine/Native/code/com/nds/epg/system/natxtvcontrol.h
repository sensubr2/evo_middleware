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
*  Task/Module Name    :  Native part of XTV Control Module                   *
*  File Name           :  natXTVControl.h                                     *
*  Author              :  Satish Ambati                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Conflicts                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.1  $$Author:   ramarajb  $$Date:   Aug 11 2006 08:59:18  $ *
*                                                                             *
******************************************************************************/

#ifndef NAT_XTVCOTROL_H
#define NAT_XTVCOTROL_H

/*typedef struct _JNI_DISKSPACE_INFO
{
    jint jPartionType;
    jint jFullDiskSize;
    jint jFreeDiskSize;
    jint jUsedDiskSize;
    jint jEstimatedDiskSize;
    jint jFullDiskDuration; 
    jint jFreeDiskDuration;
    jint jUSedDiskDuration;
    jint jEstimatedDuration;
}JNI_DISKSPACE_INFO;*/

typedef struct _JNI_DISKSPACE_INFO
{
    jint partionType;
    jint fullSize;
    jint freeSize;
    jint usedSize;
    jint estimatedSize;
    jint fullDuration;
    jint freeDuration;
    jint usedDuration;
    jint estimatedDuration;
}JNI_DISKSPACE_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_DISKSPACE_INFO* JNI_DISKSPACE_INFO_REF;
#else
typedef jobject JNI_DISKSPACE_INFO_REF;
#endif

/* XTV Event List implementation */
#define NATXTVControl_natGetDiskSize                            \
        Java_com_nds_core_epg_system_DiskControlImpl_natGetDiskSize

#define NATXTVControl_natGetDiskDurationTime                    \
        Java_com_nds_core_epg_system_DiskControlImpl_natGetDiskDurationTime

#define NATXTVControl_natFormatDisk                             \
        Java_com_nds_core_epg_system_DiskControlImpl_natFormatDisk

#define NATXTVControl_natSetRBUpdateMode                        \
        Java_com_nds_core_epg_system_PVRControlImpl_natSetRBUpdateMode

#define NATXTVControl_natXTVControlGetDownloadedDiskSize    \
        Java_com_nds_core_epg_system_DiskSpaceImpl_natXTVControlGetDownloadedDiskSize

#define NATXTVControl_natXTVControlGetDiskSpaceInfo        \
        Java_com_nds_core_epg_system_DiskSpaceImpl_natXTVControlGetDiskSpaceInfo
    
#define NATXTVControl_natGetActualFreeDiskSize              \
        Java_com_nds_core_epg_system_DiskSpaceImpl_natGetActualFreeDiskSize

#endif /* NAT_XTVCOTROL_H */



