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
*  Project Name        :  karaoke                                            *
*  Task/Module Name    :  Native part of micdevice Module                        *
*  File Name           :  natmicdevice.h                                         *
*  Author              :  briju mohan                                  *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module deals with Java part.It exposes         *
*                         functions to Java related with Mic device                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
******************************************************************************/
#ifdef FEATURE_PLUGGABLE_DEVICE
#ifndef _NAT_MICDEVICE_H_
#define _NAT_MICDEVICE_H_

#define NATMICDEVICE_natSetPitchInfoHandlerCallback  \
    Java_com_nds_core_pluggable_device_audiodevice_micdevice_MicDeviceImpl_natSetPitchInfoHandlerCallback

#define NATMICDEVICE_natSetMicSensitivity    \
    Java_com_nds_core_pluggable_device_audiodevice_micdevice_MicDeviceImpl_natSetMicSensitivity

#endif /* _NAT_MICDEVICE_H_ */
#endif /* FEATURE_PLUGGABLE_DEVICE */

