#ifndef _NAT_BMAIL_H_
#define _NAT_BMAIL_H_

typedef struct _JNI_VIDEOGUARD_BMAIL_STATUS_IMPL
{
    jint   totalNumBmails;
    jint   numUnreadBmails;
    jint   numUnreadUrgentBmails;
}JNI_VIDEOGUARD_BMAIL_STATUS_IMPL;

typedef struct _JNI_BMAIL_STATUS_IMPL
{
    jobject jObject;
    jint totalNumBmails;
    jint numUnreadBmails;
    jint numUnreadUrgentBmails;
}JNI_BMAIL_STATUS_IMPL;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_VIDEOGUARD_BMAIL_STATUS_IMPL * JNI_VIDEOGUARD_BMAIL_STATUS_OBJREF;
	typedef JNI_BMAIL_STATUS_IMPL * JNI_BMAIL_STATUS_IMPL_OBJREF;
#else
	typedef jobject JNI_VIDEOGUARD_BMAIL_STATUS_OBJREF;
	typedef jobject JNI_BMAIL_STATUS_IMPL_OBJREF;
#endif 
typedef struct _JNI_BMAIL
{
       jint	    bmailId;
       jint	    transmissionDate;
       jint	    expirationDate;
       jint	    dest1;
	jint	    dest2;
	jint	    isUnicode;
	jint	    isRead;
	jint	    isDeleteable;
	jint	    isUrgent;
}JNI_BMAIL;
#ifndef FEATURE_STANDARD_JNI
	typedef JNI_BMAIL * JNI_BMAIL_OBJREF;
#else
	typedef jobject JNI_BMAIL_OBJREF;
#endif 


typedef struct _JNI_INTEGER_OBJ
{
    jint    value;
}JNI_INTEGER_OBJ;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_INTEGER_OBJ * JNI_INTEGER_OBJREF;
#else
	typedef jobject JNI_INTEGER_OBJREF;
#endif 
#define NATBMAIL_natBodyText                    \
        Java_com_nds_core_epg_videoguard_BmailImpl_natBodyText

#define NATBMAIL_natGetBmailbodyTextAsByteArray                    \
        Java_com_nds_core_epg_videoguard_BmailImpl_natGetBmailbodyTextAsByteArray


#define NATBMAIL_natDelete                      \
        Java_com_nds_core_epg_videoguard_BmailImpl_natDelete

#define NATBMAIL_natMarkAsRead                  \
        Java_com_nds_core_epg_videoguard_BmailImpl_natMarkAsRead

#define NATBMAIL_natTitleText                   \
        Java_com_nds_core_epg_videoguard_BmailImpl_natTitleText

#define NATBMAIL_natGetBmailStatus              \
        Java_com_nds_core_epg_videoguard_BMailManagerImpl_natGetBmailStatus

#define NATBMAIL_natSetBmailStatusCallback      \
        Java_com_nds_core_epg_videoguard_BMailManagerImpl_natSetBmailStatusCallback

#define NATBMAIL_natGetBmail                    \
        Java_com_nds_core_epg_videoguard_BmailImpl_natGetBmail

#define NATBMAIL_natCreateBmailList             \
        Java_com_nds_core_epg_videoguard_BmailListImpl_natCreateBmailList

#define NATBMAIL_natGetBmailList                \
        Java_com_nds_core_epg_videoguard_BmailListImpl_natGetBmailList

#define NATBMAIL_natCanBeShownOnChannelNum      \
        Java_com_nds_core_epg_videoguard_BmailImpl_natCanBeShownOnChannelNum

#define NATBMAIL_natCanBeShownOnService         \
        Java_com_nds_core_epg_videoguard_BmailImpl_natCanBeShownOnService


#define NATBMAIL_natBodyTextCharSet         \
        Java_com_nds_core_epg_videoguard_BmailImpl_natBodyTextCharSet

#define NATBMAIL_natTitleTextCharSet         \
        Java_com_nds_core_epg_videoguard_BmailImpl_natTitleTextCharSet

#define NATBMAIL_natRawDataText         \
		Java_com_nds_core_epg_videoguard_BmailImpl_natRawDataText

#endif /*_NAT_BMAIL_H_*/

