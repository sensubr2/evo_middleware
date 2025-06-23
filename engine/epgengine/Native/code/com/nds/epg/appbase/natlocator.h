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
*  Task/Module Name    :  Native part of Locator Module                       *
*  File Name           :  natLocator.h                                        *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with various EPG module           *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.1  $$Author:   ramarajb  $$Date:   24 Nov 2006 02:31:02  $ *
*                                                                             *
******************************************************************************/

#ifndef _NAT_LOCATOR_H_
#define _NAT_LOCATOR_H_

/*******************************************************************************
 Locator.java
 *******************************************************************************/
/* as per the LOCATOR_TYPE enum */
#define LOCATOR_TYPE_UNKNOWN                    (0x00)
#define LOCATOR_TYPE_DVB_SERVICE                (0x01)
#define LOCATOR_TYPE_DVB_REF_SERVICE            (0x04)
#define LOCATOR_TYPE_DVB_TS_SERVICE             (0x05)

#define LOCATOR_TYPE_DVB_EVENT                  (0x02)
#define LOCATOR_TYPE_DVB_REF_EVENT              (0x06)
#define LOCATOR_TYPE_DVB_TS_EVENT               (0x07)

#define LOCATOR_TYPE_XTV_EVENT                  (0x03)

#define LOCATOR_TYPE_IP_EVENT                  (0x08)

#define LOCATOR_TYPE_GROUP_CONTENT              (0x0A)
#define LOCATOR_TYPE_LINK_EVENT                 (0x0B)


/* Any of this structures except JNI_LOCATOR is used for direct java communication */


typedef struct
    _JNI_DVB_EVENT_LOCATOR
    {
        jint evtId     ;
        jint evtSvcId  ;
        jint evtTsId   ;
        jint evtOnId   ;
        jint cacheType ;
        jint cacheIndex;
    } JNI_DVB_EVENT_LOCATOR;



typedef struct
    _JNI_DVB_TS_EVENT_LOCATOR
    {
        jint nvodRefEvtId;
        jint nvodRefEvtSvcId;
        jint nvodRefEvtTsId;
        jint nvodRefEvtOnId;
        jint nvodTsEvtEvtId;
        jint nvodTsEvtSvcId;
        jint nvodTsEvtTsId;
        jint nvodTsEvtOnId;
    } JNI_DVB_TS_EVENT_LOCATOR;



typedef struct
    _JNI_DVB_SERVICE_LOCATOR
    {
        jint svcId     ;
        jint tsId      ;
        jint onId      ;
        jint cacheType ;
        jint cacheIndex;
    } JNI_DVB_SERVICE_LOCATOR;

typedef struct
    _JNI_XTV_EVENT_LOCATOR
    {
//      jint jXtvProgramId    ;
	   jint xtvEvtId;
    } JNI_XTV_EVENT_LOCATOR ;



typedef struct
    _JNI_IP_EVENT_LOCATOR
{
	jint   assetCatalogId;
	jint   assetProgId ;
	jint   groupProgramId;
} JNI_IP_EVENT_LOCATOR;


typedef struct _JNI_LOCATOR
    {
        jstring contentIdentifier;
        jint locType;
        jint originType;
        union
        {
            JNI_DVB_SERVICE_LOCATOR     jObjDvbServiceLoc   ;
            JNI_DVB_EVENT_LOCATOR       jObjDvbEventLoc     ;
            JNI_DVB_TS_EVENT_LOCATOR    jObjDVBTsEventLoc   ;
            JNI_XTV_EVENT_LOCATOR       jObjXtvEventLoc     ;
            JNI_IP_EVENT_LOCATOR            jObjIPEventLoc      ;
        }jObjLocator;

    } JNI_LOCATOR;

typedef struct _JNI_LOCATOR_CREATION_PARAM
    {
        jstring contentId;
        jstring contentInstanceId;
        jstring otherIdentifier;
        jint locType;
        jint originType;
    } JNI_LOCATOR_CREATION_PARAM;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_LOCATOR * JNI_LOCATOR_OBJREF;
    typedef JNI_LOCATOR_CREATION_PARAM * JNI_LOCATOR_CREATION_OBJREF;
#else
    typedef jobject JNI_LOCATOR_OBJREF;
    typedef jobject JNI_LOCATOR_CREATION_OBJREF;
#endif



STATUS
    NATLOCATOR_DeSerialiseLocatorToEngineLocator (NatEnv *env, jobject jObjLocator, LOCATOR *loc);

STATUS
    NATLOCATOR_SerialiseLocatorFromEngineLocator (NatEnv *env, jobject jObjLocator, LOCATOR *loc);

STATUS
    NATLOCATOR_DeSerialiseLocator (NatEnv *env, jobject jObjLocator, JNI_LOCATOR *jni_loc);

STATUS
    NATLOCATOR_SerialiseLocator (NatEnv *env, jobject jObjLocator, JNI_LOCATOR *jni_loc);

STATUS
    NATLOCATOR_EngineLocatorFromJNI(NatEnv *env, JNI_LOCATOR *jni_loc, LOCATOR *loc);

STATUS
    NATLOCATOR_JNILocatorFromEngine(NatEnv *env, JNI_LOCATOR *jni_loc, LOCATOR *loc);

STATUS
    NATLOCATOR_DeSerialiseLocatorArray(_in_ NatEnv *env,
         _in_ jobjectArray jObjectArray, _in_out_ LOCATOR *loc_array, _in_ USHORT nb_loc);

/* Native methods */
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
#define NATLOCATOR_natFillLocator \
    Java_com_nds_core_epg_appbase_ContentUtilImpl_natFillLocator

#define NATLOCATOR_natFillLocatorEx \
    Java_com_nds_core_epg_appbase_ContentUtilImpl_natFillLocatorEx

#define NATLOCATOR_natGetType \
    Java_com_nds_core_epg_appbase_ContentUtilImpl_natGetType
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */

#define NATLOCATOR_natCompareLocators \
    Java_com_nds_epg_appbase_EPGUtil_natCompareLocators

#endif /*  _NAT_LOCATOR_H_ */

