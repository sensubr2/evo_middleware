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
*  Task/Module Name    :  Native part of CA Module                            *
*  File Name           :  natCAM.h		                                      *
*  Author              :  Latish Gianchandani				                  *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  CAM									              *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.1  $$Author:   latishg  $$Date:   Jan 23 2007 21:58:10  $	  *
*                                                                             *
******************************************************************************/
#ifdef FEATURE_CAM
#ifndef _NAT_CAM_H_
#define _NAT_CAM_H_


/* CAM info */


/* CAM Message of type menu or list */


typedef struct _JNI_CAM_INFO 
{
	jstring	description; 
	jint	id;
	jint	status;
	jint	enabledFlag;
	jint	ndsCamFlag;
} JNI_CAM_INFO;

typedef struct _JNI_MSG_MENU 
{
	jobjectArray	messages;
	jint			msgID;
	jint			msgType;
}JNI_MSG_MENU;

typedef struct _JNI_MSG_ENQUIRY 
{
	jobjectArray	messages;
	jint			msgID;
	jint			msgType;
	jint			responseLength;
	jint			hiddenFlag;
}JNI_MSG_ENQUIRY;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_MSG_MENU * JNI_MSG_MENU_OBJREF;
	typedef JNI_MSG_ENQUIRY * JNI_MSG_ENQUIRY_OBJREF;
	typedef JNI_CAM_INFO * JNI_CAM_INFO_OBJREF;
#else
	typedef jobject JNI_MSG_MENU_OBJREF;
	typedef jobject JNI_MSG_ENQUIRY_OBJREF;
	typedef jobject JNI_CAM_INFO_OBJREF;
#endif 

/* CAM Message of type enquiry */



void 
    com_nds_core_epg_cam_shutdown(void);

/* Create CAM list */
#define NATCAM_natCreateCAMList			\
	Java_com_nds_core_epg_videoguard_cam_CAMListImpl_natCreateCAMList

/* Get the CAM List Info */
#define NATCAM_natGetCAMList			\
	Java_com_nds_core_epg_videoguard_cam_CAMListImpl_natGetCAMList

/* Destroy or invalidate the CAM List */
#define NATCAM_natDestroyCAMList		\
	Java_com_nds_core_epg_videoguard_cam_CAMListImpl_natDestroyCAMList

/* Get CAM info */
#define NATCAM_natGetCAMInfo			\
	Java_com_nds_core_epg_videoguard_cam_CAMInfoImpl_natGetCAMInfo

/* Register a callback for CAM Status */
#define NATCAM_natSetCAMStatusCallback	\
	Java_com_nds_core_epg_videoguard_cam_CAMManagerImpl_natSetCAMStatusCallback

/* Register a callback for CAM Messages */
#define NATCAM_natSetCAMMsgCallback		\
	Java_com_nds_core_epg_videoguard_cam_CAMManagerImpl_natSetCAMMsgCallback

/* Send a request for CAM Message for a CAM */
#define	NATCAM_natRequestCAMMsg			\
	Java_com_nds_core_epg_videoguard_cam_CAMManagerImpl_natRequestCAMMsg

/* Get a CAM Message of type Menu or list */
#define NATCAM_natGetMsgMenu			\
	Java_com_nds_core_epg_videoguard_cam_CAMMsgMenuImpl_natGetMsgMenu	

/* Get a  CAM Message of type enquiry */
#define NATCAM_natGetMsgEnquiry			\
	Java_com_nds_core_epg_videoguard_cam_CAMMsgEnquiryImpl_natGetMsgEnquiry

/* Set the response for Menu CAM Message with CASM */
#define NATCAM_natSetMenuResponse		\
	Java_com_nds_core_epg_videoguard_cam_CAMMsgMenuImpl_natSetMenuResponse

/* Set the response for Enquiry CAM Message with CASM */
#define NATCAM_natSetEnquiryResponse	\
	Java_com_nds_core_epg_videoguard_cam_CAMMsgEnquiryImpl_natSetEnquiryResponse

/* Destroy a CAM Message (removal of a CAM Message screen) */
#define NATCAM_natDestroyCAMMsg			\
	Java_com_nds_core_epg_videoguard_cam_CAMManagerImpl_natDestroyCAMMsg


#endif /* _NAT_CAM_H_ */
#endif /* FEATURE_CAM */


