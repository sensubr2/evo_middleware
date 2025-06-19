/******************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems			  *
*																			  *
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			  *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*																			  *
*  Project Name 	   :  VMEngine											  *
*  Task/Module Name    :  Native part of HD Module							  *
*  File Name		   :  natHD.h											  *
*  Author			   :  Dipankar Dey										  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Interface to deal with EPG SI 					  *
*					   :													  *
*																			  *
*******************************************************************************
*																			  *
*  Last Modification  (Ref. PVCS for Modification History)					  *
*  -------------------------------------------------------					  *
*  $Revision:   1.0  $$Author:	 dipankard	$$Date:   25 Feb 2007 20:38:14	$ *
*																			  *
******************************************************************************/

#ifndef _NAT_HD_H_
#define _NAT_HD_H_
#ifdef FEATURE_HDSUPPORT
/*
typedef struct 
	_JNI_HD_CONTROL
	{
		jint		jScreenHorizontalOffset;
		jint		jScreenVerticalOffset;
	} JNI_HD_CONTROL;*/

typedef struct 
    _JNI_HD_CONTROL
    {
        jint        screenHorizontalOffset;
        jint        screenVerticalOffset;
    } JNI_HD_CONTROL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_HD_CONTROL* JNI_HD_CONTROL_REF;
#else
typedef jobject JNI_HD_CONTROL_REF;
#endif


/*typedef struct 
	_JNI_VIDEO_MODE_EXT
	{
		jint  jResolution	;
		jint  jRefreshRate	;
		jint  jOptimalMode	;
		jint  jIsPreferred	;
	} JNI_VIDEO_MODE_EXT;*/

typedef struct 
	_JNI_VIDEO_MODE_EXT
	{
		jint  resolution	;
		jint  refreshRate	;
		jint  isOptimal	;
		jint  isPreferred	;
	} JNI_VIDEO_MODE_EXT;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_VIDEO_MODE_EXT* JNI_VIDEO_MODE_EXT_REF;
#else
typedef jobject JNI_VIDEO_MODE_EXT_REF;
#endif
/*
typedef struct 
	_JNI_HD_PORT
	{
		jobjectArray  jPrefRes		;
		jobject 	  jActiveRes	;
		jint		  jDisplayFormat;
		jint		  jAspectRatio	;
		jint		  jEnabled		;
		jint		  jPortType 	;
	} JNI_HD_PORT;*/

typedef struct 
    _JNI_HD_PORT
    {
        jobjectArray  prefVideoMode      ;
        jobject       activeVideoMode    ;
        jint          aspectRatio  ;
        jint          enable      ;
        jint          portType     ;
        jint          commitMask;
    } JNI_HD_PORT;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_HD_PORT* JNI_HD_PORT_REF;
#else
typedef jobject JNI_HD_PORT_REF;
#endif
/*
typedef struct 
    _JNI_PORT_DIAGNOSTICS
    {
        jint  jConnStatus       ;
        jint  jhdcp_enabled     ;
        jint  jhdcp_sink        ;
        jint  jvideo_hor_lines ;
        jint  jvideo_ver_lines ;
        jint  jvideo_scan_rate  ;
        jint  jaspect_ratio     ;
        jint  jvideo_progressive;
    } JNI_PORT_DIAGNOSTICS;*/

typedef struct 
    _JNI_PORT_DIAGNOSTICS
    {
        jint  connectionStatus       ;
        jint  hdcpEnabled     ;
        jint  hdcpSinkStatus        ;
        jint  videoHorzLines ;
        jint  videoVertLines ;
        jint  scanRate  ;
        jint  aspectRatio     ;
        jint  isProgressive;
    } JNI_PORT_DIAGNOSTICS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_PORT_DIAGNOSTICS* JNI_PORT_DIAGNOSTICS_REF;
#else
typedef jobject JNI_PORT_DIAGNOSTICS_REF;
#endif

#define NATHD_natGetNumSupportedVideoMode			\
		Java_com_nds_core_epg_system_hd_HDResInfoListImpl_natGetNumSupportedVideoMode

#define NATHD_natSetActiveResolution			\
		Java_com_nds_core_epg_system_hd_HDPortImpl_natSetActiveResolution
		
#define NATHD_natGetActiveResolution			\
		Java_com_nds_core_epg_system_hd_HDPortImpl_natGetActiveResolution

#define NATHD_natGetHDPortList					\
		Java_com_nds_core_epg_system_hd_HDPortListImpl_natGetHDPortList

#define NATHD_natGetActivePort					\
		Java_com_nds_core_epg_system_hd_HDPortImpl_natGetPortStatus

#define NATHD_natSetPreferredResolution 		\
		Java_com_nds_core_epg_system_hd_HDPortImpl_natSetPreferredResolution

#define NATHD_natSetEnable						\
		Java_com_nds_core_epg_system_hd_HDPortImpl_natSetEnable

#define NATHD_natIsDeviceConnected				\
		Java_com_nds_core_epg_system_hd_HDPortImpl_natIsDeviceConnected

#define NATHD_natGetSupportedResolutions			\
		Java_com_nds_core_epg_system_hd_HDResInfoListImpl_natGetSupportedResolutions
		
#define NATHD_natGetCopyProtectionStatus		\
		Java_com_nds_core_epg_system_hd_PortHDMIImpl_natGetCopyProtectionStatus

#define NATHD_natGetAspectRatio 				\
	Java_com_nds_core_epg_system_hd_HDPortImpl_natGetAspectRatio

#define NATHD_natGetDisplayFormat				\
	Java_com_nds_core_epg_system_hd_HDPortImpl_natGetDisplayFormat

#define NATHD_natGetPortStatus					\
	Java_com_nds_core_epg_system_hd_HDPortImpl_natGetPortStatus

#define NATHD_natGetHDPortDiagnostics			\
	Java_com_nds_core_epg_system_hd_HDDiagnosticsImpl_natGetHDPortDiagnostics

#define NATHD_natSetTransientAspectRatioDisplayFormat                  \
        Java_com_nds_core_epg_system_hd_HDPortImpl_natSetTransientAspectRatioDisplayFormat

#define NATHD_natGetTransientDisplayFormat                  \
        Java_com_nds_core_epg_system_hd_HDPortImpl_natGetTransientDisplayFormat

#define NATHD_natGetEDID \
        Java_com_nds_core_epg_system_hd_HDPortImpl_natGetEDID

#endif /*FEATURE_HDSUPPORT */
#endif /*  _NAT_HD_H_ */

