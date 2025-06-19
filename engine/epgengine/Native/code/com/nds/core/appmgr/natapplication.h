/* ****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  APPMGR vod
*  Task/Module Name    :  natapp Native header
*  File Name           :  natapp.h
*  Author              :  harish Golla
*  Originated          :  harish Golla
*
*******************************************************************************/

#ifndef _NAT_APPLICATION_H_
#define _NAT_APPLICATION_H_

#define APPLICATION_MESSAGE_TYPE_NORMAL 1
#define APPLICATION_MESSAGE_TYPE_WEBINTENT_REQUEST  2
#define  APPLICATION_MESSAGE_TYPE_WEBINTENT_RESPONSE 3
/* JNI structure for Application Object */

/*

	private String uri;

	private int applicationID;

	private int providerID;

	private int applicationType;

	private int handleID;

	private int excutionMode;

	private int x;

	private int y;

	private int width;

	private int height;

	private boolean isFullScreen;
*/

typedef struct _JNI_APPMGR_APPLICATION_INFO 
{
	jobject appData;
	jstring uri;
	jint applicationID;
	jint providerID;    
	jint applicationType;
	jint handleID;
	jint excutionMode;
	jint x;
	jint y;
	jint width;
	jint height;
	jboolean isFullScreen;
}JNI_APPMGR_APPLICATION_INFO;



/* JNI structure for Application FilterObject */
typedef struct _JNI_APPMGR_APPLICATION_FILTER 
{
    jint applicationFilterMask;
    jint state;    
    jint type;
    jint mode;
}JNI_APPMGR_APPLICATION_FILTER;


#ifndef FEATURE_STANDARD_JNI
	typedef JNI_APPMGR_APPLICATION_INFO * JNI_APPMGR_APPLICATION_INFO_OBJREF;
	typedef JNI_APPMGR_APPLICATION_FILTER * JNI_APPMGR_APPLICATION_FILTER_OBJREF;
#else
	typedef jobject JNI_APPMGR_APPLICATION_INFO_OBJREF;
	typedef jobject JNI_APPMGR_APPLICATION_FILTER_OBJREF;
#endif 


/* JNI structure for application message object */
typedef struct _JNI_APPMGR_MESSAGE_INFO 
{
	jobject messagePayload;
	jint messageType;
	jint messageID;
	jint messageSize;
	jint applicationHandle;

}JNI_APPMGR_MESSAGE_INFO;

/* JNI structure for offline application message object */
typedef struct _JNI_APPMGR_OFFLINE_MESSAGE_INFO
{
    jobject offlineApplicationMessageHeaderObj;
    jbyteArray messagePayload;
}JNI_APPMGR_OFFLINE_MESSAGE_INFO;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_APPMGR_OFFLINE_MESSAGE_INFO* JNI_APPMGR_OFFLINE_MESSAGE_INFO_OBJREF;
	typedef JNI_APPMGR_MESSAGE_INFO * JNI_APPMGR_MESSAGE_INFO_OBJREF;
#else
	typedef jobject JNI_APPMGR_OFFLINE_MESSAGE_INFO_OBJREF;
	typedef jobject JNI_APPMGR_MESSAGE_INFO_OBJREF;
#endif

/* JNI structure for offline application message header object */
typedef struct _JNI_APPMGR_OFFLINE_MESSAGE_HEADER
{
    jstring senderAppName;
    jstring recieverAppName;
    jstring messageName;
    jbyteArray senderdata;
    jint messageId;
    jint senderId;
    jint receiverId;
    jint priority;
    jint messageSize;
}JNI_APPMGR_OFFLINE_MESSAGE_HEADER;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_APPMGR_OFFLINE_MESSAGE_HEADER* JNI_APPMGR_OFFLINE_MESSAGE_HEADER_OBJREF;
#else
	typedef jobject JNI_APPMGR_OFFLINE_MESSAGE_HEADER_OBJREF;
#endif

/* JNI structure for Application message filter object */
typedef struct _JNI_APPMGR_MESSAGE_FILTER
{
    jstring senderAppName;
    jstring recieverAppName;
    jstring messageName;
    jint filterType;
    jint filterValue;
}JNI_APPMGR_MESSAGE_FILTER;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_APPMGR_MESSAGE_FILTER* JNI_APPMGR_MESSAGE_FILTER_OBJREF;
#else
	typedef jobject JNI_APPMGR_MESSAGE_FILTER_OBJREF;
#endif

/* JNI strcture for input window and output window objects */
typedef struct _JNI_APPMGR_APPWINDOW
{
	jint x;
	jint y;
	jint width;
	jint height;
}JNI_APPMGR_APPWINDOW;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_APPMGR_APPWINDOW* JNI_APPMGR_APPWINDOW_OBJREF;
#else
	typedef jobject JNI_APPMGR_APPWINDOW_OBJREF;
#endif

/* JNI structure for application engine object */
typedef struct _JNI_APPMGR_APPLICATIONENGINE
{
    jint appEngineType;
}JNI_APPMGR_APPLICATIONENGINE;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_APPMGR_APPLICATIONENGINE* JNI_APPMGR_APPENGINE_OBJREF;
#else
    typedef jobject JNI_APPMGR_APPENGINE_OBJREF;
#endif
#define NATAPPMGR_natSetApplicationStateChangeHandlerCallback	\
	Java_com_nds_core_appmgr_ApplicationManager_natSetApplicationStateChangeHandlerCallback

#define NATAPPMGR_natSetApplicationPropertyUpdateHandlerCallback	\
	Java_com_nds_core_appmgr_ApplicationManager_natSetApplicationPropertyUpdateHandlerCallback

#define NATAPPMGR_natCreateApplication	\
	Java_com_nds_core_appmgr_ApplicationManager_natCreateApplication

#define NATAPPMGR_natCreateApplicationFromAppInfo	\
	Java_com_nds_core_appmgr_ApplicationManager_natCreateApplicationFromAppInfo

#define NATAPPMGR_natIsEngineAvailableForURL \
    Java_com_nds_core_appmgr_ApplicationManager_natIsEngineAvailableForURL

#define NATAPPMGR_natGetApplicationList	\
	Java_com_nds_core_appmgr_ApplicationListImpl_natGetApplicationList

#define NATAPPMGR_natGetApplicationListSize	\
	Java_com_nds_core_appmgr_ApplicationListImpl_natGetApplicationListSize

#define NATAPPMGR_natGetApplicationObject	\
	Java_com_nds_core_appmgr_Application_natGetApplicationObject

#define NATAPPMGR_natGetApplicationState	\
	Java_com_nds_core_appmgr_Application_natGetApplicationState

#define NATAPPMGR_natSetApplicationFocus	\
	Java_com_nds_core_appmgr_Application_natSetApplicationFocus

#define NATAPPMGR_natHideApplication	\
	Java_com_nds_core_appmgr_Application_natHideApplication

#define NATAPPMGR_natShowApplication	\
	Java_com_nds_core_appmgr_Application_natShowApplication

#define NATAPPMGR_natStartApplication	\
	Java_com_nds_core_appmgr_Application_natStartApplication

#define NATAPPMGR_natTerminateApplication	\
	Java_com_nds_core_appmgr_Application_natTerminateApplication

#define NATAPPMGR_natTerminateApplicationProcess	\
	Java_com_nds_core_appmgr_Application_natTerminateApplicationProcess

#define NATAPPMGR_natSendApplicationMessage	\
	Java_com_nds_core_appmgr_Application_natSendApplicationMessage

#define NATAPPMGR_natDestroyMessage	\
	Java_com_nds_core_appmgr_ApplicationMessage_natDestroyMessage

#define NATAPPMGR_natSetApplicationMessageHandlerCallback	\
	Java_com_nds_core_appmgr_ApplicationManager_natSetApplicationMessageHandlerCallback

#define NATAPPMGR_natFillSenderId	\
	Java_com_nds_core_appmgr_OfflineApplicationMessageHeader_natFillSenderId

#define NATAPPMGR_natSendOffllineMessage	\
	Java_com_nds_core_appmgr_ApplicationManager_natSendOffllineMessage

#define NATAPPMGR_natReadFilteredOfflineApplications	\
	Java_com_nds_core_appmgr_ApplicationManager_natReadFilteredOfflineApplications

#define NATAPPMGR_natFillOfflineApplicationMessages	\
	Java_com_nds_core_appmgr_ApplicationManager_natFillOfflineApplicationMessages

#define NATAPPMGR_natDestroyOfflineMessage	\
	Java_com_nds_core_appmgr_OfflineApplicationMessage_natDestroyOfflineMessage

#define NATAPPMGR_natReplaceMessageContent	\
	Java_com_nds_core_appmgr_OfflineApplicationMessage_natReplaceMessageContent

#define NATAPPMGR_natReplaceheader	\
	Java_com_nds_core_appmgr_OfflineApplicationMessageHeader_natReplaceheader

#define NATAPPMGR_natGetApplicationEngineListSize \
       Java_com_nds_core_appmgr_ApplicationManager_natGetApplicationEngineListSize

#define NATAPPMGR_natGetApplicationEngineList \
       Java_com_nds_core_appmgr_ApplicationManager_natGetApplicationEngineList


#define NATAPPMGR_natIsAppLaunchAllowed \
        Java_com_nds_core_appmgr_ApplicationManager_natIsAppLaunchAllowed

#ifdef FEATURE_OVERLAY_APP
/* Java callback function for the application state change */
void NotifyJava_AppStateChangeHandler(APPMGR_APPLICATION_HANDLE handle_id, APPMGR_APP_STATE previous_state, APPMGR_APP_STATE current_state);
#endif

#endif /* _NAT_APPLICATION_H_ */
