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
*  Task/Module Name    :  Native part of XTV SI Module                        *
*  File Name           :  natXTVSIM.c                                         *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.20.1.3  $$Author:   barathirajab  $$Date:   Jun 13 2007 14:57:16  $ *
*                                                                             *
******************************************************************************/
/* System common headers */
#include <time.h>
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xt_t048.h"
#include "xsignup.h"
#include "xpush_types.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "api_cmm.h"
#include "apidld.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "transportstream.h"
#include "storage.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "xtvrcm.h"
#include "xtvsignup.h"
#include "xtvseries.h"
#include "xtvmanrec.h"
#include "stream.h"
#include "xtvpush.h"
#include "system.h"
#include "hephistory.h"
#include "context.h"
#include "onsim.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif

#include "com_nds.h"
#include "nds_comm.h"
#include "jni.h"
#include "natdata.h"
#include "natlocator.h"
#include "natutil.h"
#include "natsi.h"
#include "natxtvsi.h"
#include "natpurchase.h"
#include "natdvbstringutil.h"
#include "applog.h"
#include "natcontent.h"

#ifdef FEATURE_FOLDER_SUPPORT
#include "natfolder.h"
#endif

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#endif

static NatEnv * gEnv = NULL;
/*Below macro is exact identical macro which is defined in globalsearch.h.
  Both should always have exact value.*/
#define EPGE_MAX_THUMBNAIL_URL_LEN         (1032)
#define NUMBER_OF_MEDIA_OBJECTS            (1)

/*#include "natvideoguard.h"*/

static jobject   XtvEventStatusMonitorCallbackObj           = 0     ;
static NAT_METHOD XtvEventStatusMonitorCallbackMeth         = NULLVAL   ;

static jobject   XtvEventConflictStatusMonitorCallbackObj   = 0     ;
static NAT_METHOD XtvEventConflictStatusMonitorCallbackMeth = NULLVAL   ;

static jobject   XtvEventRecordMonitorCallbackObj           = 0     ;
static NAT_METHOD XtvEventRecordMonitorCallbackMeth         = NULLVAL   ;

static jobject   XtvEventReminderMonitorCallbackObj         = 0     ;
static NAT_METHOD XtvEventReminderMonitorCallbackMeth       = NULLVAL   ;

static jobject      GroupEventCancelMonitorCallbackObj    = 0;
static NAT_METHOD   GroupEventCancelMonitorCallbackMeth   = NULLVAL;


#ifdef FEATURE_HEADEND_PURCHASE_HISTORY
static jobject   PurchaseHistoryCallbackObj    = 0;
static FDMethod *PurchaseHistoryCallbackMeth   = NULL;
#endif /* FEATURE_HEADEND_PURCHASE_HISTORY */

/* To DO=> Currently because of static variable, this will work for one instance at a time. 
Need to make it dynamic memory so that media is attached to function and not to file */
static UBYTE media_uri[EPGE_MAX_THUMBNAIL_URL_LEN] = {0};

static UBYTE f_xtv_catalog_private_data[XCATALOG_EPG_PRIVATE_DATA_MAX_LEN] = {0};

/* Java callback function for the XTV SI Event change */
static void
    NotifyJava_XTVEventStatusChanged(_in_ LOCATOR *event_loc, _in_ XULONG eventGroupType,
        _in_ XULONG prop);

static void
    NotifyJava_XTVEventRecordStatusChanged(_in_ LOCATOR *event_loc, _in_ XULONG notification_type,
        _in_ XULONG notification_reason);

static void
    NotifyJava_XTVEventReminderStatusChanged(_in_ LOCATOR *event_loc, _in_ XULONG reminder_type);

/* Java callback function for the XTV RCM notification */
static void
    NotifyJava_XTVEventConflictStatusChanged(_in_ XULONG notification_type, _in_ XULONG conflict_identifier,
        XULONG eventGroupType, XULONG prop);

#ifdef FEATURE_PPVR_SUPPORT
static XSTATUS
    PopulateJNIXTVEventObj(NatEnv *env, LOCATOR *loc, JNI_XTV_EVENT_IMPL_OBJREF jni_xtv_event_impl);
#else
static XSTATUS
    PopulateJNIXTVEvent(NatEnv *env, LOCATOR *loc, JNI_XTV_EVENT_IMPL_OBJREF  jni_xtv_event_impl);
#endif

static XSTATUS
    CreateXTVEventListCache(NatEnv *env, jobject jObjXTVEventFilter,
        XTV_EVENT_LIST *xtv_evt_list);

static XSTATUS
    DestoryXTVEventListCache(NatEnv *env, jobject jObjEventFilter);


static XSTATUS
    PopulateJavaXTVEventLocatorObjArray(NatEnv *env, jobjectArray jObjArrayXTVEventList,
        jint jStartIdx, jint jNumXTVEvent,  XTV_EVENT_LIST *xtv_evt_list);

static XSTATUS
    DeSerialiseEventBookingOption(NatEnv *env,
        jobject jObjXtvEventBookingOption, XTV_EVENT_BOOKING_OPTION *xtv_evt_booking_option);

static XSTATUS
    DeSerialiseXTVEventFilterImplObj(NatEnv *env, jobject jObjXTVEventFilterImpl,
        XTV_EVENT_FILTER *xtv_event_filter);

/*static STATUS
    DeSerialiseDVBStringToEngineDVBString(void *env, jobject jObjDvbString, DVB_STRING *dvb_str );
    */

static STATUS
        SerialiseXTVCollectionInfoObj(NatEnv *env, _out_ jobject jObjXTVEventCategoryImpl, _in_ XTV_COLLECTION_INFO *xtv_collection_info);

static XSTATUS
        FillSecondaryPropsIntoXTVCollectionInfoObj(NatEnv *env, _out_ jobject jObjXTVCollectionInfo, _in_ XTV_COLLECTION_INFO *xtv_collection_info);

static STATUS
        DeSerialiseXTVCollectionInfoObj(NatEnv *env, _in_ jobject jObjXTVEventCategoryImpl, _out_ XTV_COLLECTION_INFO *xtv_collection_info);

/* PDL Changes */
static XSTATUS
    DeSerialiseIPEventImplObj(NatEnv *env, jobject jIPEventImpl, IP_EVENT* ip_event);

static XSTATUS
    PopulateJNIPDLEvent(NatEnv *env, LOCATOR *loc, jobject jObjPDLEventImpl);

/* PDL Changes - END */
/*PPV History Info List*/
static XSTATUS
    CreateHistoryInfoListCache(NatEnv *env, jobject jObjHistoryInfoFilter,
        PPV_HISTORY_INFO_LIST *ppv_history_info_list,ULONG sort_type);

static STATUS
    SerialisePPVHistoryInfo(NatEnv *env, jobjectArray jObjArrayHistoryInfoList, HISTORY_INFO *history_info, int idx);

static XSTATUS
    DeSerialiseHistoryInfoFilterImplObj(NatEnv *env, jobject jObjHistoryInfoFilterImpl,
        HISTORY_INFO_FILTER *history_info_filter);

static void DeserializeCancelOption(_in_ NatEnv *env, _in_ jobject jXtvEventCancelOption,
    _out_ XTV_CANCEL_OPTION_INFO * cancel_option_info);

/*END PPV History Info List*/

static XSTATUS SerialiseBookingInformation(NatEnv *env, _out_ jobject jObjBookingInformation,
                                                            _in_ XTV_EVENT_STATUS_INFO* event_status_info);

static
void XTVEventFinalizer( NatEnv *env, jobject jObj );

static XSTATUS
    DeSerialiseGroupContentObj(NatEnv* env,
                                  jobject jGroupContent,
                                  GROUP_CONTENT *group_content);

static XUSHORT GetDiskStoreType(XULONG diskStoreType);

#ifdef FEATURE_HEADEND_PURCHASE_HISTORY
static STATUS SerialiseHEPHistoryInfo(NatEnv *env, _out_ jobjectArray jObjectArray,
        _in_ HEP_HISTORY_INFO *history_list, _in_ jint jListIndex);

static STATUS DeSerialiseHEPHistoryInfoFilterObj(void *env,
         jobject jObjHEPHistoryInfoFilter, HEP_HISTORY_INFO_FILTER *hep_history_info_filter);

static STATUS PopulateHEPHistoryList(NatEnv *env, jint jNumOfElements,
        HEP_HISTORY_INFO *history_list, jobjectArray jObjectArray);

void NotifyJava_PurchaseHistoryEvent(ULONG handle, ULONG status, ULONG reason_code,
    ULONG num_records, ULONG total_records, UBYTE is_first_page, UBYTE is_last_page);
#endif /* FEATURE_HEADEND_PURCHASE_HISTORY */

static void NotifyJava_GroupEventCancelEvent(_in_ LOCATOR *locator);

static STATUS
    SerialiseContentOffsetInfo(_in_ NatEnv *env,
        _out_ jobjectArray jArrContentObject, _in_ CONTENT_OFFSET_INFO_LIST offset_info_list);

static STATUS
    DeSerialiseContentOffsetInfo(_in_ NatEnv *env,
        _in_ jobjectArray jArrContentObject, _out_ CONTENT_OFFSET_INFO_LIST *offset_info_list);

/* XTV SI module shutdown function, it will be called from platform shutdown */
void com_nds_core_epg_xtvsi_shutdown(void)
{
    XtvEventStatusMonitorCallbackMeth = NULL;
    XtvEventStatusMonitorCallbackObj = 0;
    ENGAPIXtvSimRegisterXtvEventNotificationHandler(NULL);

    XtvEventRecordMonitorCallbackMeth = NULL;
    XtvEventRecordMonitorCallbackObj = 0;
    ENGAPIXtvSimRegisterXtvEventRecorderNotificationHandler(NULL);

    XtvEventReminderMonitorCallbackMeth = NULL;
    XtvEventReminderMonitorCallbackObj = 0;
    ENGAPIXtvSimRegisterXtvEventReminderNotificationHandler(NULL);

    XtvEventConflictStatusMonitorCallbackObj = 0;
    XtvEventConflictStatusMonitorCallbackMeth = NULL;
    ENGAPIXtvRcmRegisterXtvConflictEventChangeHandler(NULL);

#ifdef FEATURE_HEADEND_PURCHASE_HISTORY
    PurchaseHistoryCallbackObj = 0;
    PurchaseHistoryCallbackMeth = NULL;
    ENGAPIHepHistoryRegisterPurchaseHistoryCallback(NULL);
#endif /* FEATURE_HEADEND_PURCHASE_HISTORY */

    XtvEventStatusMonitorCallbackMeth = NULLVAL;
    XtvEventStatusMonitorCallbackObj = 0;
    ENGAPIXtvSimRegisterXtvEventNotificationHandler(NULL);

    XtvEventRecordMonitorCallbackMeth = NULLVAL;
    XtvEventRecordMonitorCallbackObj = 0;
    ENGAPIXtvSimRegisterXtvEventRecorderNotificationHandler(NULL);

    XtvEventReminderMonitorCallbackMeth = NULLVAL;
    XtvEventReminderMonitorCallbackObj = 0;
    ENGAPIXtvSimRegisterXtvEventReminderNotificationHandler(NULL);

    XtvEventConflictStatusMonitorCallbackObj = 0;
    XtvEventConflictStatusMonitorCallbackMeth = NULLVAL;
    ENGAPIXtvRcmRegisterXtvConflictEventChangeHandler(NULL);

    GroupEventCancelMonitorCallbackMeth = NULL;
    GroupEventCancelMonitorCallbackObj = 0;
    ENGAPIXtvSimRegisterGroupEventCancelNotificationHandler(NULL);
    gEnv = NULL;
}

/*This method can be called to register caller object*/
/*First method of this object will receive event*/
NATEXPORT void NATCALL NATXTVSI_natSetXTVEventStatusListenerHandlerCallBack(NatEnv *env, jclass thisClass, jobject callbackObject)
    {
        int meth_index = 0;
        if(env != NULL)
        {
            if (callbackObject == 0)
            {
                if(XtvEventStatusMonitorCallbackObj != 0)
                {
                    NAT_CLEAR_PERSIST_OBJECT(env, XtvEventStatusMonitorCallbackObj);
                }

                XtvEventStatusMonitorCallbackMeth = NULLVAL;
                XtvEventStatusMonitorCallbackObj = 0;
                ENGAPIXtvSimRegisterXtvEventNotificationHandler(NULL);
            }
            else
            {
                NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
                if(clsp != NULL)
                {
                XtvEventStatusMonitorCallbackObj = callbackObject;
                    #ifndef FEATURE_STANDARD_JNI
                        meth_index =  clsp->first_method_index;
                    #endif
                    XtvEventStatusMonitorCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "XTVEventStatusNotify", "(III)V");
                    if(XtvEventStatusMonitorCallbackObj != (jobject)0)
                    {
                        XtvEventStatusMonitorCallbackObj = NAT_SET_PERSIST_OBJECT(env, XtvEventStatusMonitorCallbackObj);
                    }
                    gEnv = env;
                    ENGAPIXtvSimRegisterXtvEventNotificationHandler(NotifyJava_XTVEventStatusChanged);
                }
        }

    }
}

NATEXPORT void NATCALL NATXTVSI_natSetRecordListenerHandlerCallBack(NatEnv *env, jclass thisClass, jobject callbackObject)
    {
        int meth_index = 0;
        if(env != NULL)
        {
            if (callbackObject == 0)
            {
                if(XtvEventRecordMonitorCallbackObj != 0)
                {
                    NAT_CLEAR_PERSIST_OBJECT(env, XtvEventRecordMonitorCallbackObj);
                }

                XtvEventRecordMonitorCallbackMeth = NULLVAL;
                XtvEventRecordMonitorCallbackObj = 0;
                ENGAPIXtvSimRegisterXtvEventRecorderNotificationHandler(NULL);
            }
            else
            {
                NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
                if(clsp != NULL)
                {
                XtvEventRecordMonitorCallbackObj = callbackObject;
                    #ifndef FEATURE_STANDARD_JNI
                        meth_index = clsp->first_method_index;
                    #endif
                    XtvEventRecordMonitorCallbackMeth =  NAT_GET_METHOD(env, clsp, meth_index, "XTVEventStatusEvent", "(III)V");
                    if(XtvEventStatusMonitorCallbackObj != (jobject)0)
                    {
                        XtvEventRecordMonitorCallbackObj = NAT_SET_PERSIST_OBJECT(env, XtvEventRecordMonitorCallbackObj);
                    }
                    gEnv = env;
                    ENGAPIXtvSimRegisterXtvEventRecorderNotificationHandler(NotifyJava_XTVEventRecordStatusChanged);
                }
        }

    }
}
NATEXPORT void NATCALL NATXTVSI_natSetReminderListenerHandlerCallBack(NatEnv *env, jclass thisClass, jobject callbackObject)
    {
        int meth_index = 0;
        if(env != NULL)
        {
            if (callbackObject == 0)
            {
                if(XtvEventReminderMonitorCallbackObj != 0)
                {
                    NAT_CLEAR_PERSIST_OBJECT(env, XtvEventReminderMonitorCallbackObj);
                }

                XtvEventReminderMonitorCallbackMeth = NULLVAL;
                XtvEventReminderMonitorCallbackObj = 0;
                ENGAPIXtvSimRegisterXtvEventReminderNotificationHandler(NULL);
            }
            else
            {
                NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
                if(clsp != NULL)
                {
                XtvEventReminderMonitorCallbackObj = callbackObject;
                    #ifndef FEATURE_STANDARD_JNI
                        meth_index =  clsp->first_method_index;
                    #endif
                    XtvEventReminderMonitorCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "XTVEventStatusEvent", "(II)V");
                    if(XtvEventReminderMonitorCallbackObj != (jobject)0)
                    {
                        XtvEventReminderMonitorCallbackObj = NAT_SET_PERSIST_OBJECT(env, XtvEventReminderMonitorCallbackObj);
                    }
                    gEnv = env;
                    ENGAPIXtvSimRegisterXtvEventReminderNotificationHandler(NotifyJava_XTVEventReminderStatusChanged);
                }
            }
        }

    }




/*This method can be called to register caller object*/
/*First method of this object will receive event*/
NATEXPORT void NATCALL NATXTVRCM_natSetConflictListenerHandlerCallBack(NatEnv *env, jclass thisClass, jobject callbackObject)
    {
        int meth_index = 0;
        if(env != NULL)
        {
            if (callbackObject == 0)
            {
                if(XtvEventConflictStatusMonitorCallbackObj != 0)
                {
                    NAT_CLEAR_PERSIST_OBJECT(env, XtvEventConflictStatusMonitorCallbackObj);
                }
                XtvEventConflictStatusMonitorCallbackMeth = NULLVAL;
                XtvEventConflictStatusMonitorCallbackObj = 0;
                ENGAPIXtvRcmRegisterXtvConflictEventChangeHandler(NULL);
            }
            else
            {
                NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
                if(clsp != NULL)
                {
                XtvEventConflictStatusMonitorCallbackObj = callbackObject;
                    #ifndef FEATURE_STANDARD_JNI
                        meth_index =  clsp->first_method_index;
                    #endif
                    XtvEventConflictStatusMonitorCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "XTVConflictNotifyEvent", "(IIII)V");
                    if(XtvEventConflictStatusMonitorCallbackObj != (jobject)0)
                    {
                        XtvEventConflictStatusMonitorCallbackObj = NAT_SET_PERSIST_OBJECT(env, XtvEventConflictStatusMonitorCallbackObj);
                    }
                    ENGAPIXtvRcmRegisterXtvConflictEventChangeHandler(NotifyJava_XTVEventConflictStatusChanged);
                }
            }
        }
        return;
    }

NATEXPORT jint NATCALL NATXTVSI_natBookEvent(NatEnv *env, jclass thisClass, jobject jObjEvent,
        jobject jObjBookingOption, jobject jObjXtvEventLocator, jobject jPreviousBookingType)
    {
        jint                        jRet                = JNI_ERROR     ;
        XSTATUS                     xstatus             = XSTATUS_ERROR ;
        LOCATOR                     loc                 = {0}           ;
        XTV_BOOKABLE_EVENT          xtv_bookable_event  = {{0}}         ;
        XTV_EVENT_BOOKING_OPTION    xtv_booking_option  = {0}           ;
        XTV_BOOKING_STATUS          booking_state       = 0;
        UBYTE   srv_title[MAX_DVB_TITLE + 1]    = {0};
        UBYTE   event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + PREFIX_AND_TER_LEN] = {0};
        UBYTE   synopsis[SYNOPSIS_MAX_SIZE + PREFIX_AND_TER_LEN] = {0};
        JNI_INTEGER_REF jni_previous_booking_type = NULL;
        XTV_BOOKING_TYPE original_booking_type = XTV_BOOKING_TYPE_UNKNOWN;

        xtv_bookable_event.event_info.evt_grid.event_title = event_title;
        xtv_bookable_event.event_info.evt_grid.synopsis= synopsis;

        xstatus = NATSI_DeSerialiseDVBEventImplObj(env, jObjEvent, &xtv_bookable_event.event_info.evt_grid,&xtv_bookable_event.event_loc);
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
            xstatus = DeSerialiseEventBookingOption(env, jObjBookingOption, &xtv_booking_option);
            if(xstatus != XSTATUS_OK)
            {
                jRet = JNI_PARAM_ERROR;
            }
        }
        else
        {
            jRet = JNI_PARAM_ERROR;
        }

        if(jRet == JNI_OK)
        {
            xtv_bookable_event.ext_service_info.title = srv_title;
            xtv_bookable_event.ext_service_info.title_length = MAX_DVB_TITLE;

#ifdef FEATURE_MRDVR_SRS_CLIENT
            if (xtv_booking_option.target_type == TARGET_TYPE_HOME_NETWORK_PVR)
            {
                /*Call create record schedule here */
                xstatus = ENGAPIDLNACreateRecordSchedule(
                                        &(xtv_bookable_event.event_loc),
                                        xtv_booking_option.event_booking_type,
                                        &booking_state);

                jRet = booking_state;
                /*For booking on remote server a dummy locator would be returned to EPG*/
                loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
                loc.loc.xtv_prog_id = 0;
            }
            else
#endif
            {
                xstatus = ENGAPIXtvEimBookEvent(&xtv_bookable_event, &xtv_booking_option,
                        &loc, &booking_state, &original_booking_type);
            }

            if (xstatus != XSTATUS_OK)
            {
                /* Update the return value for error status */
                if(booking_state == XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED)
                {
                    jRet = XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED;
                }
                else if(booking_state == XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT)
                {
                    jRet = XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT;
                }
                else if(booking_state == XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT)
                {
                    jRet = XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT;
                }
                else if(booking_state == XTV_BOOKING_STATUS_XTV_NOT_SUPPORTED)
                {
                    jRet = XTV_BOOKING_STATUS_XTV_NOT_SUPPORTED;
                }
                else if(booking_state == XTV_BOOKING_STATUS_CARD_NOT_INSERTED)
                {
                    jRet = XTV_BOOKING_STATUS_CARD_NOT_INSERTED;
                }
                else if(booking_state == XTV_BOOKING_STATUS_CARD_NOT_PAIRED)
                {
                    jRet = XTV_BOOKING_STATUS_CARD_NOT_PAIRED;
                }
                else if(booking_state == XTV_BOOKING_STATUS_BOOKING_SERVER_NOT_PRESENT)
                {
                    jRet = XTV_BOOKING_STATUS_BOOKING_SERVER_NOT_PRESENT;
                }
                else
                {
                    jRet = JNI_ERROR;
                }
            }
            else
            {
                /* Update the return value for success status */
                if(booking_state == XTV_BOOKING_STATUS_CHANGE_STRATEGY)
                {
                    jRet = XTV_BOOKING_STATUS_CHANGE_STRATEGY;
                }
                else if(booking_state == XTV_BOOKING_STATUS_RESUME_RECORDING)
                {
                    jRet = XTV_BOOKING_STATUS_RESUME_RECORDING;
                }

                /* Update the locator */
                xstatus = NATLOCATOR_SerialiseLocatorFromEngineLocator(
                                env, jObjXtvEventLocator, &loc);

                if (xstatus != XSTATUS_OK)
                {
                    jRet = JNI_ERROR;
                }

                jni_previous_booking_type = (JNI_INTEGER_REF) NAT_GET_OBJREF(env, jPreviousBookingType);
                if (jni_previous_booking_type != NULL)
                {
                    NAT_SET_INT(env, jni_previous_booking_type, jValue, original_booking_type);
                }
            }
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natBookOnceManualRecord(NatEnv *env, jclass thisClass, jobject jObjServiceLocator,
        jobject jObjBookingOption, jobject jObjXtvEventLocator)
    {
        jint                        jRet                = JNI_ERROR;
        LOCATOR                     loc                 = {0};
        LOCATOR                     service_locator     = {0};
        XSTATUS                     xstatus             = XSTATUS_ERROR;
        XTV_EVENT_BOOKING_OPTION    xtv_booking_option  = {0};
        XTV_BOOKING_STATUS          booking_state       = 0;


        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &service_locator);

        if(xstatus == XSTATUS_OK)
        {
            jRet    = JNI_OK;
            xstatus = DeSerialiseEventBookingOption(env, jObjBookingOption, &xtv_booking_option);
            if(xstatus != XSTATUS_OK)
            {
                jRet = JNI_PARAM_ERROR;
            }
        }
        else
        {
            jRet = JNI_PARAM_ERROR;
        }

        if(jRet == JNI_OK)
        {
            xstatus = ENGAPIXtvManRecBookOnceManualRecord(&service_locator,
                        &xtv_booking_option, &loc, &booking_state);
            if(xstatus != XSTATUS_OK)
            {
                if(booking_state == XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED)
                {
                    jRet = XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED;
                }
                else if(booking_state == XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT)
                {
                    jRet = XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT;
                }
                else
                {
                    jRet = JNI_ERROR;
                }
            }
        }
        if(jRet == JNI_OK)
        {
            xstatus = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jObjXtvEventLocator,
                                                                   &loc);
            if(xstatus != XSTATUS_OK)
            {
                jRet = JNI_ERROR;
            }
        }
        return jRet;
    }


NATEXPORT jint NATCALL NATXTVSI_natBookRecurranceManualRecording(NatEnv *env, jclass thisClass,
        jobject jObjServiceLocator, jobject jObjBookingOption, jobject jObjXtvcollectionInfo)
    {
        jint                        jRet                = JNI_ERROR;
        XSTATUS                     xstatus             = XSTATUS_ERROR;
        LOCATOR                     service_locator     = {0};
        XTV_BOOKING_STATUS          booking_state       = 0;
    XTV_EVENT_BOOKING_OPTION    xtv_booking_option  = {0};
    XTV_COLLECTION_INFO         collection_info     = {0};

    if ((env == NULL) || (jObjServiceLocator == 0) || (jObjBookingOption == 0) ||
        (jObjXtvcollectionInfo == 0))
    {
        return JNI_ERROR;
    }

    xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &service_locator);

        if(xstatus == XSTATUS_OK)
        {
            jRet    = JNI_OK;
            xstatus = DeSerialiseEventBookingOption(env, jObjBookingOption, &xtv_booking_option);
            if(xstatus != XSTATUS_OK)
            {
                jRet = JNI_PARAM_ERROR;
            }
        }
        else
    {
        jRet = JNI_PARAM_ERROR;
    }

    if (jRet == JNI_OK)
    {
        xstatus = ENGAPIXtvManRecBookRecurranceManualRecord(&service_locator, &xtv_booking_option, &booking_state, &collection_info);

        if (xstatus == XSTATUS_OK)
        {
            xstatus = SerialiseXTVCollectionInfoObj(env, jObjXtvcollectionInfo, &collection_info);
            if (xstatus != XSTATUS_OK)
                jRet = JNI_ERROR;
        }
        else
        {
            if (booking_state == XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED)
            {
                jRet = XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED;
            }
                else if(booking_state == XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT)
                {
                     jRet = XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT;
                }
                else
                {
                    jRet = JNI_ERROR;
                }
            }
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natBookPrimeTimeRecording(NatEnv *env, jclass thisClass,
        jobject jObjServiceLocator, jobject jObjBookingOption, jobject jObjXtvcollectionInfo)
    {
        jint                        jRet                = JNI_ERROR;
        XSTATUS                     xstatus             = XSTATUS_ERROR;
        LOCATOR                     service_locator     = {0};
        XTV_BOOKING_STATUS          booking_state       = 0;
        XTV_EVENT_BOOKING_OPTION    xtv_booking_option  = {0};
        XTV_COLLECTION_INFO         collection_info     = {0};

        if ((env == NULL) || (jObjServiceLocator == 0) || (jObjBookingOption == 0) ||
            (jObjXtvcollectionInfo == 0))
        {
            return JNI_ERROR;
        }

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &service_locator);

        if (xstatus == XSTATUS_OK)
        {
            jRet    = JNI_OK;
            xstatus = DeSerialiseEventBookingOption(env, jObjBookingOption, &xtv_booking_option);
            if(xstatus != XSTATUS_OK)
            {
                jRet = JNI_PARAM_ERROR;
            }
        }
        else
        {
            jRet = JNI_PARAM_ERROR;
        }

        if (jRet == JNI_OK)
        {
            xstatus = ENGAPIXtvBookPrimeTimeRecording(&service_locator, &xtv_booking_option, &booking_state, &collection_info);

            if (xstatus == XSTATUS_OK)
            {
                xstatus = SerialiseXTVCollectionInfoObj(env, jObjXtvcollectionInfo, &collection_info);
                xstatus |= FillSecondaryPropsIntoXTVCollectionInfoObj(env, jObjXtvcollectionInfo, &collection_info);

                if (xstatus != XSTATUS_OK)
                    jRet = JNI_ERROR;
            }
            else
            {
                if (booking_state == XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED)
                {
                    jRet = XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED;
                }
                else if(booking_state == XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT)
                {
                     jRet = XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT;
                }
                else
                {
                    jRet = JNI_ERROR;
                }
            }
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natSaveRBRecordingEvent(NatEnv *env, jclass thisClass, jobject jObjXtvEventLocator, jobject jObjXtvBookedLocator)
    {
        jint            jRet                    = JNI_ERROR     ;
        XSTATUS         xstatus                 = XSTATUS_ERROR ;
        LOCATOR         xtv_loc                 = {0}           ;
        LOCATOR         booked_xtv_event_loc    = {0}           ;

        XTV_BOOKING_STATUS  booking_state       = 0;


        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXtvEventLocator, &xtv_loc);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXTVEIMBookReviewBufferEvent(&xtv_loc,&booked_xtv_event_loc,&booking_state);
            if(xstatus != XSTATUS_OK)
            {
                if(booking_state == XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED)
                {
                    jRet = XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED;
                }
            }
        }

        if(xstatus == XSTATUS_OK)
        {
            xstatus = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jObjXtvBookedLocator,
                                                                       &booked_xtv_event_loc);
            if(xstatus == XSTATUS_OK)
            {
                jRet = JNI_OK;
            }
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natCommitBookedXTVEvent(NatEnv *env, jclass thisClass, jobject jObjXtvEventLocator,
                                                        jint jXtvEventCommitOption, jint jXtvBookingType, jint jXtvBookingState,
                                                        jint jOriginalBookingType)
{
    jint                            jRet                = JNI_ERROR     ;
    XSTATUS                         xstatus             = XSTATUS_ERROR ;
    LOCATOR                         loc                 = {0}           ;
    XTV_BOOKING_TYPE                booking_type        = (XTV_BOOKING_TYPE)jXtvBookingType;
    XTV_BOOKING_STATUS              booking_status      = (XTV_BOOKING_STATUS)jXtvBookingState;
    XTV_EVENT_BOOKING_COMMIT_OPTION commit_option       = (XTV_EVENT_BOOKING_COMMIT_OPTION)jXtvEventCommitOption;

#ifdef FEATURE_MRDVR_SRS_CLIENT
    if((booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD) ||
         (booking_type == XTV_BOOKING_TYPE_SERIES) ||
         (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD)||
         (booking_type == XTV_BOOKING_TYPE_MANUAL_RECORD))
    {
        /*As the booking is done remotely, there is no need of commit here. Return success*/
        xstatus = XSTATUS_OK;
    }
    else
#endif
    {
        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXtvEventLocator, &loc);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimCommitBookedEvent(booking_type, booking_status, &loc, commit_option, jOriginalBookingType);
        }
    }

    if(xstatus == XSTATUS_OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

static void DeserializeCancelOption(_in_ NatEnv *env, _in_ jobject jXtvEventCancelOption,
    _out_ XTV_CANCEL_OPTION_INFO * cancel_option_info)
{
    JNI_XTV_CANCEL_OPTION_OBJREF jni_cancel_option = NULLVAL;

    jni_cancel_option = (JNI_XTV_CANCEL_OPTION_OBJREF)NAT_GET_OBJREF(env, jXtvEventCancelOption);

    if (NULLVAL != jni_cancel_option)
    {
        cancel_option_info->cancel_option = NAT_GET_INT(env, jni_cancel_option, deleteType);
        cancel_option_info->cancel_pref = NAT_GET_INT(env, jni_cancel_option, preference);
        cancel_option_info->target_type = NAT_GET_INT(env, jni_cancel_option, targetType);
        cancel_option_info->is_explicit_del_req = NAT_GET_INT(env, jni_cancel_option, isExplicit);
    }
}

static STATUS DeserializeDiskStoreOption(_in_ NatEnv *env, _in_ jobject jDiskStoreOption,
    _out_ DISK_STORE_OPTION *disk_store_option)
{
    JNI_XTV_DISK_STORE_OPTION_OBJREF jni_disk_store_option = NULLVAL;
    XSTATUS status = XSTATUS_ERROR;

    jni_disk_store_option = (JNI_XTV_DISK_STORE_OPTION_OBJREF)NAT_GET_OBJREF(env, jDiskStoreOption);

    if (NULLVAL != jni_disk_store_option)
    {
        disk_store_option->disk_store_type = NAT_GET_INT(env, jni_disk_store_option, diskStoreType);
        disk_store_option->disk_event_type = GetDiskStoreType(NAT_GET_INT(env, jni_disk_store_option, diskEventType));
        disk_store_option->is_explicit_book_req = NAT_GET_BOOLEAN(env, jni_disk_store_option, explicitBooking);
        status = XSTATUS_OK;
    }
    return status;
}

static XUSHORT GetDiskStoreType(XULONG diskStoreType)
{
    XUSHORT store_type = X_DISK_EVENT_TYPE_ALL;

    switch(diskStoreType)
    {
        case XTV_DISK_EVENT_TYPE_BOOKED:
            store_type = X_DISK_EVENT_TYPE_BOOKED;
            break;

        case XTV_DISK_EVENT_TYPE_RECORDED:
            store_type = X_DISK_EVENT_TYPE_RECORDED;
            break;

        case XTV_DISK_EVENT_TYPE_ALL:
            store_type = X_DISK_EVENT_TYPE_ALL;
            break;
    }
    return store_type;
}

NATEXPORT jint NATCALL NATXTVSI_natCancelXTVEvent(NatEnv *env, jclass thisClass, jobject jObjXtvEventLocator,
    jobject jXtvEventCancelOption)
    {
        jint    jRet    = JNI_ERROR;
        XSTATUS xstatus = XSTATUS_ERROR;
        XTV_BOOKING_STATUS booking_state = XTV_BOOKING_STATUS_NONE;
        LOCATOR loc     = {0};
        XTV_CANCEL_OPTION_INFO cancel_option_info = {0};

        if ((NULL != env) && (jObjXtvEventLocator != 0) && (jXtvEventCancelOption != 0))
        {
            xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXtvEventLocator, &loc);
            DeserializeCancelOption(env, jXtvEventCancelOption, &cancel_option_info);
        }

        if (xstatus == XSTATUS_OK)
        {
#ifdef FEATURE_MRDVR_SRS_CLIENT
            if (cancel_option_info.target_type == TARGET_TYPE_HOME_NETWORK_PVR)
            {
                xstatus = ENGAPIDLNADeleteRecordSchedule(&loc, cancel_option_info.cancel_option, &booking_state);
            }
            else
#endif
            {
                xstatus = ENGAPIXtvEimCancelXTVEvent(&loc, cancel_option_info.cancel_option);
            }
        }

        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }
        else if(booking_state == XTV_BOOKING_STATUS_BOOKING_SERVER_NOT_PRESENT)
        {
            jRet = XTV_BOOKING_STATUS_BOOKING_SERVER_NOT_PRESENT;
        }
        return jRet;
    }


NATEXPORT jint NATCALL NATXTVSI_natCancelGroupEvent(NatEnv *env, jclass thisClass, jobject jGroupLocator,
    jobject jXtvEventCancelOption)
    {
        jint                jRet            = JNI_ERROR     ;
        XSTATUS             xstatus         = XSTATUS_ERROR ;
        XTV_BOOKING_STATUS  booking_state   = XTV_BOOKING_STATUS_NONE;
        LOCATOR             loc             = {0}           ;
        XTV_CANCEL_OPTION_INFO cancel_option_info = {0};

        if ((NULL != env) && (jGroupLocator != 0) && (jXtvEventCancelOption != 0))
        {
            DeserializeCancelOption(env, jXtvEventCancelOption, &cancel_option_info);

            xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jGroupLocator, &loc);
        }

        if(xstatus == XSTATUS_OK)
        {
#ifdef FEATURE_MRDVR_SRS_CLIENT
            if (cancel_option_info.target_type == TARGET_TYPE_HOME_NETWORK_PVR)
            {
                xstatus = ENGAPIDLNADeleteRecordSchedule(&loc, cancel_option_info.cancel_option, &booking_state);
            }
            else
#endif   /* FEATURE_MRDVR_SRS_CLIENT */
            {
                xstatus = ENGAPIXtvEimCancelGroupEvent(&loc, &cancel_option_info);
            }
        }

        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }
        else if(booking_state == XTV_BOOKING_STATUS_BOOKING_SERVER_NOT_PRESENT)
        {
            jRet = XTV_BOOKING_STATUS_BOOKING_SERVER_NOT_PRESENT;
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natSetDiskStoreTypeForGroup(NatEnv *env, jclass thisClass, jobject jObjEventLocator,
    jint jpreference, jobject jdiskStoreOption)
{
        jint                jRet            = JNI_ERROR;
        XSTATUS             xstatus         = XSTATUS_ERROR;
        LOCATOR             locator         = {0};
        DISK_STORE_OPTION   disk_store_option = {0};

        if ((NULL != env) && (jObjEventLocator != 0) && (jdiskStoreOption != 0))
        {
            xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjEventLocator, &locator);

            xstatus |= DeserializeDiskStoreOption(env, jdiskStoreOption, &disk_store_option);
        }

        if (XSTATUS_OK == xstatus)
        {
            xstatus = ENGAPIXtvEimSetDiskStoreType(&locator, jpreference, &disk_store_option);
        }
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }
        return jRet;
}

/* XTV Event list api's */
NATEXPORT jint NATCALL NATXTVSI_natCreateXTVEventListCache(NatEnv *env, jclass thisClass, jobject jObjXTVEventFilter)
    {
        jint                jRet                    = JNI_ERROR         ;
        XSTATUS             xstatus                 = XSTATUS_ERROR     ;
        XTV_EVENT_LIST      xtv_evt_list            = {0}               ;

        xstatus = CreateXTVEventListCache(env, jObjXTVEventFilter, &xtv_evt_list);
        if(xstatus == XSTATUS_OK)
        {
            jRet = xtv_evt_list.xtv_event_id_list_size;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natDestoryXTVEventListCache(NatEnv *env, jclass thisClass, jobject jObjXTVEventFilter)
    {
        jint                jRet                = JNI_ERROR         ;
        XSTATUS             xstatus             = XSTATUS_ERROR     ;

        xstatus = DestoryXTVEventListCache(env, jObjXTVEventFilter);
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }


        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natGetXTVEventList(NatEnv *env, jclass thisClass, jobject jObjXTVEventFilter,
        jobjectArray jObjArrayXTVEventList, jint jStartIdx, jint jNumXTVEvent)
    {
        jint            jRet                = JNI_ERROR     ;
        XSTATUS         xstatus             = XSTATUS_ERROR ;
        XTV_EVENT_LIST  xtv_evt_list        = {0}           ;

        xstatus = CreateXTVEventListCache(env, jObjXTVEventFilter, &xtv_evt_list);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = PopulateJavaXTVEventLocatorObjArray(env, jObjArrayXTVEventList, jStartIdx,
                                                          jNumXTVEvent, &xtv_evt_list);
        }

        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natGetActualEventListSize(NatEnv *env, jclass thisClass, jobject jObjXTVEventFilter)
    {
        jint                    jListSize       = JNI_ERROR             ;
        XSTATUS             xstatus             = XSTATUS_ERROR         ;
        XTV_EVENT_FILTER    xtv_evt_filter  = {0}                   ;
        XULONG              event_list_size = 0;

        xstatus = DeSerialiseXTVEventFilterImplObj(env, jObjXTVEventFilter, &xtv_evt_filter);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimGetActualEventListSize(&xtv_evt_filter, &event_list_size);
            if(xstatus == OK)
            {
                jListSize = (jint)event_list_size;
            }
        }
        return jListSize;
    }

/* XTV Event api's */
NATEXPORT jint NATCALL NATXTVSI_natIntializeXTVEvent(NatEnv *env, jclass thisClass, jobject jObjXTVEventImpl)
    {
        jint                jRet                = JNI_ERROR         ;
        XSTATUS             xstatus             = XSTATUS_ERROR     ;
        LOCATOR             loc                 = {0}               ;

        JNI_XTV_EVENT_IMPL_OBJREF jni_xtv_event_impl = NULLVAL  ;
        jni_xtv_event_impl = (JNI_XTV_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jObjXTVEventImpl);

        if(jni_xtv_event_impl != NULLVAL)
        {
            xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                                                                   NAT_GET_OBJECT(env, jni_xtv_event_impl, evtLoc, "Lcom/nds/core/epg/xtvsi/XTVEventLocatorImpl;"),
                                                                   &loc);
        }

        if(xstatus == XSTATUS_OK)
        {
        #ifdef FEATURE_PPVR_SUPPORT
            xstatus = PopulateJNIXTVEventObj(env, &loc, jni_xtv_event_impl);
        #else
            xstatus = PopulateJNIXTVEvent(env, &loc, jni_xtv_event_impl);
        #endif
        }

        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natGetXTVEventChapterNumber(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator,jobject jObjDvbString)
{
    jint jRet = JNI_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR xtv_evt_loc = {0};
    USHORT size = MAX_SERIES_EVENT_NAME;
    DVB_STRING  dvb_str = {{0}};

    xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &xtv_evt_loc);

    if (xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvEimGetXTVEventChapterNumber(&xtv_evt_loc, (dvb_str.dvb_string), &size);
    }

    if (xstatus == XSTATUS_OK)
    {
        dvb_str.dvb_charset= determineUnicodePageEx((dvb_str.dvb_string));

        dvb_str.dvb_string[size-1] = '\0';
        NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env,jObjDvbString,&dvb_str);
        jRet = JNI_OK;
    }

    return jRet;
}

NATEXPORT jstring NATCALL NATXTVSI_natGetOPPVEventIdentifier(NatEnv *env, jclass thisClass, jobject jXTVEventLocator)
    {
        jstring jOPPVEventID = 0 ;
        LOCATOR xtv_locator = {0} ;
        STATUS  status = ERROR;
        XSTATUS xstatus = XSTATUS_ERROR ;
        USHORT length = OPPV_CONTENT_IDENTIFIER_SIZE;
        UBYTE oppv_identifier[OPPV_CONTENT_IDENTIFIER_SIZE] = {0} ;

        status  = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jXTVEventLocator, &xtv_locator);
        if(status == OK)
        {
            xstatus = ENGAPIXtvEimGetOPPVEventIdentifier(&xtv_locator, length, oppv_identifier);
            if (xstatus == XSTATUS_OK)
            {
                jOPPVEventID = JavaStringFromCDataArray(env,
                            oppv_identifier, OPPV_CONTENT_IDENTIFIER_SIZE);
            }
        }

        return jOPPVEventID;
    }


NATEXPORT jstring NATCALL NATXTVSI_natGetXTVEventName(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator)
    {
        jstring             jRet                = 0                 ;
        XSTATUS             xstatus             = XSTATUS_ERROR     ;
        LOCATOR             loc                 = {0}                ;
        UBYTE                event_name[MAX_SERIES_EVENT_NAME]  = {0} ;
        USHORT                size                = MAX_SERIES_EVENT_NAME ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
        if(xstatus == XSTATUS_OK)
        {

         /* not required to parse and extract event name for booking type push
            or series, NATIVE API NATXTVSI_natGetXTVEventNameLang explicitly
            takes parameter jParsingRequired to extract the event name. */
            xstatus = ENGAPIXtvEimGetXTVEventName(&loc, (XFALSE), event_name, &size);
        }

        if(xstatus == XSTATUS_OK)
        {
            jRet = JavaStringFromCByteArray(env, event_name);
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natGetXTVEventNameLang(NatEnv *env, jclass thisClass,
    jobject jObjXTVEventLocator, jboolean jParsingRequired, jobject jObjDvbString)
{

    jint                jRet                = JNI_ERROR;
    XSTATUS             xstatus             = XSTATUS_ERROR;
    LOCATOR             loc                 = {0};
    USHORT              size                = MAX_SERIES_EVENT_NAME;
    DVB_STRING          dvb_str             = {{0}};

    xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);

    if (xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvEimGetXTVEventName(&loc, (XBOOL)jParsingRequired,
            (dvb_str.dvb_string), &size);
    }

    if (xstatus == XSTATUS_OK)
    {
        dvb_str.dvb_charset= determineUnicodePageEx((dvb_str.dvb_string));
        NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env,jObjDvbString,&dvb_str);
        jRet = JNI_OK;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATXTVSI_natGetParsedXTVEventName(_in_ NatEnv *env, _in_ jclass thisClass,
    _in_ jobject jObjDvbStrEvtName, _out_ jobject jObjDvbStrEvtnameParsed)
{

    jint                jRet                = JNI_ERROR;
    XSTATUS             xstatus             = XSTATUS_ERROR;
    DVB_STRING          dvb_str             = {{0}};
    DVB_STRING          dvb_str_parsed      = {{0}};

    xstatus = NATDVBSTRINGUTIL_DeSerialiseDVBStringToEngineDVBString(env, jObjDvbStrEvtName, &dvb_str);
    if (xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvEimGetParsedXTVEventName(dvb_str.dvb_string, dvb_str_parsed.dvb_string);
        if (xstatus == XSTATUS_OK)
        {
            dvb_str_parsed.dvb_charset = determineUnicodePageEx(dvb_str_parsed.dvb_string);
            NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env, jObjDvbStrEvtnameParsed, &dvb_str_parsed);
            jRet = JNI_OK;
        }
    }

    return jRet;

}

NATEXPORT jstring NATCALL NATXTVSI_natGetXTVEventDescription(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator)
    {
        jstring             jRet                = 0                 ;
        XSTATUS             xstatus             = XSTATUS_ERROR     ;
        LOCATOR             loc                 = {0}               ;
        UBYTE               event_desc[MAX_SIM_BUFFER]           = {0}   ;
        USHORT              size                = MAX_SIM_BUFFER    ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimGetXTVEventDescription(&loc, event_desc, &size);
        }

        if(xstatus == XSTATUS_OK)
        {
            event_desc[size-1] = '\0';
            jRet = JavaStringFromCByteArray(env, event_desc);
        }

        return jRet;
    }

NATEXPORT jstring NATCALL NATXTVSI_natGetXTVEventLongDescription(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator)
    {
        jstring             jRet                = 0                 ;
        XSTATUS             xstatus             = XSTATUS_ERROR     ;
        LOCATOR             loc                 = {0}               ;
        UBYTE               event_desc[MAX_SIM_BUFFER]           = {0}   ;
        USHORT              size                = MAX_SIM_BUFFER    ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimGetXTVEventDescription(&loc, event_desc, &size);
        }

        if(xstatus == XSTATUS_OK)
        {
            event_desc[size-1] = '\0';
            jRet = JavaStringFromCByteArray(env, event_desc);
        }

        return jRet;
    }

#ifdef FEATURE_EXT_EVENT_INFO
NATEXPORT jbyteArray NATCALL NATXTVSI_natGetXTVExtendedEventDescription(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator)
{
    jbyteArray          jRet                = 0                 ;
    XSTATUS             xstatus             = XSTATUS_ERROR     ;
    LOCATOR             loc                 = {0}               ;
    UBYTE               *ext_event_desc = NULL;
    USHORT              size = 0;

    xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
    if (xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvEimGetXTVExtendedEventDescription(&loc,&ext_event_desc, &size);
    }
    if ((xstatus == XSTATUS_OK) && (ext_event_desc != NULL))
    {
        /* Commented it as XTV now sends correct length of Extended event synopsis.
           Ref: ULive00460061 & ULive00484672. */
        /*
        NDS_COMM_GetStringLength((const UBYTE*)ext_event_desc,&length);
        if(length == 0)
            size = 0;
        */
        jRet = JavaByteArrayFromCDataArray(env,ext_event_desc,size);
    }

    return jRet;
}

NATEXPORT jbyteArray NATCALL NATXTVSI_natGetXTVExtendedEventDescriptionCharset(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator,jobject jObjCharset)
    {
        jbyteArray      jRet            = 0;
        XSTATUS         xstatus     = XSTATUS_ERROR;
        LOCATOR     locator     = {0};
        USHORT          size            = 0;
        NAT_INT_OBJREF charset  = NULLVAL;
        UBYTE           *ext_event_desc     = NULL;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &locator);
        if(xstatus == XSTATUS_OK)
        {
            xstatus         = ENGAPIXtvEimGetXTVExtendedEventDescription(&locator,&ext_event_desc, &size);
        }
        if(xstatus == XSTATUS_OK && (ext_event_desc != NULL))
        {
            charset = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jObjCharset);
            NAT_SET_INT(env, charset, value, determineUnicodePageEx(ext_event_desc));// TO DO CHECK
            jRet        = JavaByteArrayFromCDataArray(env,ext_event_desc,size);
        }
        return jRet;

}

#endif /*FEATURE_EXT_EVENT_INFO*/

NATEXPORT jint NATCALL NATXTVSI_natPopulateXTVEventDescription(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator,jobject jObjDvbString)
    {
        jint                jRet                = JNI_ERROR         ;
        XSTATUS         xstatus         = XSTATUS_ERROR     ;
        LOCATOR     locator         = {0}               ;
        USHORT          size                = MAX_SIM_BUFFER    ;
        DVB_STRING      description     = {{0}};

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &locator);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimGetXTVEventDescription(&locator, description.dvb_string, &size);
        }

        if(xstatus == XSTATUS_OK)
        {
            description.dvb_charset     = determineUnicodePageEx((description.dvb_string));
            description.dvb_string[size-1]  = '\0';
            NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env,jObjDvbString, &description);
            jRet = JNI_OK;
        }
        return jRet;
    }


NATEXPORT jstring NATCALL NATXTVSI_natGetXTVEventScheduleServiceName(NatEnv *env,
        jclass thisClass, jobject jObjXTVEventLocator)
{
    jstring             jRet                = 0                 ;
    XSTATUS             xstatus             = XSTATUS_ERROR     ;
    LOCATOR             loc                 = {0}               ;
    UBYTE               event_service_name[MAX_SIM_BUFFER]      = {0}   ;
    USHORT              size                = MAX_SIM_BUFFER    ;
#ifdef FILTER_EMPHASIS_FROM_SVC_NAME
    UBYTE long_srv_name[MAX_SIM_BUFFER] = {0};
    USHORT long_srv_size = MAX_SIM_BUFFER;
#endif
    UBYTE *srv_buffer = NULL;

    xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvEimGetXTVEventServiceName(&loc, event_service_name, &size);
    }
    if(xstatus == XSTATUS_OK)
    {
        event_service_name[size-1] = '\0';
        srv_buffer = event_service_name;
#ifdef FILTER_EMPHASIS_FROM_SVC_NAME
        ENGAPIAppBaseGetLongString(event_service_name,size,long_srv_name,&long_srv_size);
        srv_buffer = long_srv_name;
#endif
        jRet = JavaStringFromCByteArray(env, srv_buffer);
    }
    return jRet;
}

NATEXPORT jint NATCALL NATXTVSI_natPopulateXTVEventScheduleServiceName(NatEnv *env,
        jclass thisClass, jobject jObjXTVEventLocator, jobject jObjDvbString)
{
    jint jRet = JNI_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR loc = {0};
    USHORT size = MAX_SIM_BUFFER;
    DVB_STRING serv_name = {{0}};

    xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvEimGetXTVEventServiceName(&loc, serv_name.dvb_string, &size);
    }

    if(xstatus == XSTATUS_OK)
    {
        serv_name.dvb_string[size-1] = '\0';
        serv_name.dvb_charset = determineUnicodePageEx(serv_name.dvb_string);
        NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env,jObjDvbString, &serv_name);
        jRet = JNI_OK;
    }
    return jRet;
}

NATEXPORT jint NATCALL NATXTVSI_natGetXTVEventRecordTimeInfo(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator, jint jGetRecordTimeInfoType)
    {
        jint                jRet                = JNI_ERROR         ;
        XSTATUS             xstatus             = XSTATUS_ERROR     ;
        LOCATOR             loc                 = {0}               ;

        XTV_EVENT_RECORD_TIME_INFO  record_time = {0}               ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimGetXTVEventRecordTimeInfo(&loc, &record_time);
        }

        if(xstatus == XSTATUS_OK)
        {
            /* Latish G. Removed the start time check as it was returning error for PDL event duration */
            if(jGetRecordTimeInfoType == RECORD_TIME_INFO_START_TIME)
            {
                jRet = record_time.xtv_event_record_start_time;
            }
            else if(jGetRecordTimeInfoType == RECORD_TIME_INFO_DURATION)
            {
                jRet = record_time.xtv_event_record_duration;
            }
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natGetXTVEventStatusInfo(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator, jint jEventStatusInfoType)
    {
        jint                jRet                = JNI_ERROR             ;
        XSTATUS             xstatus             = XSTATUS_ERROR         ;
        LOCATOR             loc                 = {0}                   ;

        XTV_EVENT_STATUS_INFO   event_status_info   = {0}                   ;
        EVENT_STATUS_INFO       ev_status_info_code = (EVENT_STATUS_INFO)jEventStatusInfoType  ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimGetXTVEventStatusInfo(&loc, &event_status_info);
        }

        if(xstatus == XSTATUS_OK)
        {
            switch(ev_status_info_code)
            {
                case EVENT_STATUS_INFO_GENERAL      :
                    jRet = event_status_info.xtv_event_status;
                    break;

                case EVENT_STATUS_INFO_RECORD       :
                    jRet = event_status_info.xtv_event_record_status;
                    break;

                case EVENT_STATUS_INFO_REMIND:
                    jRet = event_status_info.xtv_event_remind_status;
                    break;

                case EVENT_STATUS_INFO_RECORD_REASON:
                    jRet = event_status_info.xtv_event_record_status_reason;
                    break;

                case EVENT_STATUS_INFO_VIEWING      :
                    jRet = event_status_info.xtv_event_viewed_status;
                    break;

                case EVENT_STATUS_INFO_FULLY_VIEWED :
                    jRet = event_status_info.xtv_event_fully_viewed;
                    break;

                case EVENT_STATUS_COPY_PROPERTY      :
                    jRet = event_status_info.xtv_event_program_to_copy;
                    break;

                case EVENT_STATUS_COPIED      :
                    jRet = event_status_info.xtv_event_program_copied;
                    break;

                case EVENT_BOOKING_TYPE      :
                    jRet = event_status_info.xtv_event_booking_type;
                    break;

                case EVENT_LAST_PLAYED_POSITION      :
                    jRet = event_status_info.xtv_event_last_played_position;
                    break;
            }

        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natGetXTVEventDiskInfo(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator, jint jGetDiskInfoType)
    {
        jint                    jRet                    = JNI_ERROR         ;
        XSTATUS                 xstatus                 = XSTATUS_ERROR     ;
        LOCATOR                 loc                     = {0}               ;
        XTV_EVENT_DISK_INFO     disk_info               = {0}               ;
        DISK_RECORD_INFO        disk_record_info_code   = (DISK_RECORD_INFO)jGetDiskInfoType  ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
        if(xstatus == XSTATUS_OK)
        {
                      disk_info.prop_type = disk_record_info_code;
            xstatus = ENGAPIXtvEimGetXTVEventDiskInfo(&loc, &disk_info);
        }

        if(xstatus == XSTATUS_OK)
        {
            switch(disk_record_info_code)
            {
                case DISK_RECORD_INFO_ESTIMATED_SIZE    :
                    if(disk_info.xtv_event_disk_estimated_size > 0)
                    {
                        jRet = disk_info.xtv_event_disk_estimated_size;
                    }
                    break;

                case DISK_RECORD_INFO_ACUTAL_SIZE       :
                    if(disk_info.xtv_event_disk_recorded_size > 0)
                    {
                        jRet = disk_info.xtv_event_disk_recorded_size;
                    }
                    break;

                case DISK_RECORD_INFO_PARTION_TYPE      :
                    if(disk_info.xtv_event_disk_partition_type > 0)
                    {
                        jRet = disk_info.xtv_event_disk_partition_type;
                    }
                    break;

                case DISK_RECORD_INFO_STORE_TYPE        :
                    jRet = disk_info.xtv_event_disk_store_type;
                    break;

                case DISK_RECORD_INFO_ARCHIVED          :
                    if(disk_info.xtv_event_disk_archived_status == 0)
                    {
                        jRet = FALSE;
                    }
                    else
                    {
                        jRet = TRUE;
                    }
                    break;

                default:
                    break;
            }
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natSetXTVEventDiskInfo(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator, jint jValue, jint jDiskInfoType)
    {
        jint                    jRet                    = JNI_ERROR         ;
        XSTATUS                 xstatus                 = XSTATUS_ERROR     ;
        LOCATOR                 loc                     = {0}               ;
        XTV_EVENT_DISK_INFO     disk_info               = {0}               ;
        XTV_DISK_RECORD_INFO    disk_record_info_code   = (XTV_DISK_RECORD_INFO)jDiskInfoType     ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);

        if(xstatus == XSTATUS_OK)
        {
            switch(disk_record_info_code)
            {
                case DISK_RECORD_INFO_SET_PARTION_TYPE      :
                    if(jValue > 0)
                    {
                        disk_info.xtv_event_disk_partition_type = jValue;
                    }
                    break;

                case DISK_RECORD_INFO_SET_STORE_TYPE        :
                    disk_info.xtv_event_disk_store_type = jValue;
                    break;

                case DISK_RECORD_INFO_ARCHIVED:
                    disk_info.xtv_event_disk_archived_status = jValue;
                    break;

                default:
                    break;
            }
            xstatus = ENGAPIXtvEimSetXTVEventDiskInfo(&loc, &disk_info, disk_record_info_code);
        }
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT void NATCALL NATXTVSI_natSetXTVEventCopyPoperty(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator, jboolean jValue)
    {
        jint                    jRet                    = JNI_ERROR         ;
        XSTATUS                 xstatus                 = XSTATUS_ERROR     ;
        LOCATOR                 loc                     = {0}               ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimSetXTVEventCopyInfo(&loc, (XBOOL)jValue);
            if(xstatus == XSTATUS_OK)
            {
                jRet = JNI_OK;
            }
        }

    }

NATEXPORT jint NATCALL NATXTVSI_natUpdatePrimeTimeBookingType(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator)
    {
        jint                    jRet                    = JNI_ERROR         ;
        XSTATUS                 xstatus                 = XSTATUS_ERROR     ;
        LOCATOR                 loc                     = {0}               ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimUpdatePrimeTimeBookingType(&loc);
            if(xstatus == XSTATUS_OK)
            {
                jRet = JNI_OK;
            }
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natSetEventBookingAccepted(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator)
    {
        jint                    jRet                    = JNI_ERROR         ;
        XSTATUS                 xstatus                 = XSTATUS_ERROR     ;
        LOCATOR                 loc                     = {0}               ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimBookedEventAccepted(&loc);
            if(xstatus == XSTATUS_OK)
            {
                jRet = JNI_OK;
            }
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natIsBookedEventAccepted(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator)
    {
        jint                    jRet                    = JNI_ERROR         ;
        XSTATUS                 xstatus                 = XSTATUS_ERROR     ;
        LOCATOR                 loc                     = {0}               ;
        ULONG                   isaccepted              = XFALSE            ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimIsBookedEventAccepted(&loc, &isaccepted);
            if(xstatus == XSTATUS_OK)
            {
                jRet = isaccepted;
            }
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natSetXTVEventBookingType(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator, jint jValue)
    {
        jint                    jRet                    = JNI_ERROR         ;
        XSTATUS                 xstatus                 = XSTATUS_ERROR     ;
        LOCATOR                 loc                     = {0}               ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimSetXTVEventBookingType(&loc, jValue);
            if(xstatus == XSTATUS_OK)
            {
                jRet = JNI_OK;
            }
        }

        return jRet;
    }

NATEXPORT jbyteArray NATCALL NATXTVSI_natGetEventPrivateData(NatEnv* env, jclass thisClass, jobject jObjXTVEventLocator,jint item_id)
{
        jbyteArray      jEPGPrivateData = (jbyteArray)NULL;
        XSTATUS         xstatus     = XSTATUS_ERROR;
        LOCATOR     locator     = {0};
        USHORT          size            = 0;

        UBYTE           *private_catalog_data = NULL;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &locator);

        if(xstatus == XSTATUS_OK)
        {
            private_catalog_data = f_xtv_catalog_private_data;
            xstatus = ENGAPIXtvEimGetXTVEventPrivateData(&locator, (UBYTE) item_id,private_catalog_data,&size);
        }

        if(xstatus == XSTATUS_OK)
        {
            jEPGPrivateData = JavaByteArrayFromCDataArray(env,(UBYTE *)private_catalog_data,size);
        }

        return jEPGPrivateData;
}

#ifdef FEATURE_BOOKMARKS
NATEXPORT jint NATCALL NATXTVSI_natCreateBookmarkListCache(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator)
    {
        jint                    jRet                    = JNI_ERROR         ;
        XSTATUS                 xstatus                 = XSTATUS_ERROR     ;
        LOCATOR                 loc                     = {0}               ;
        ULONG                   *bookmark_list          = NULL              ;
        USHORT                  bookmark_list_size      =   0               ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimGetBookmarkList(&loc, &bookmark_list, &bookmark_list_size );
            if(xstatus == XSTATUS_OK)
            {
                jRet = (jint)bookmark_list_size;
            }
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natGetBookmarkList(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator,
                                        jintArray jBookmarkList, jint jStartIdx, jint jNumBookmarks)
    {
        jint                    jRet                    = JNI_ERROR         ;
        XSTATUS                 xstatus                 = XSTATUS_ERROR     ;
        LOCATOR                 loc                     = {0}               ;
        jint * bookmark_list          = NULL                ;
        ULONG                   bookmark_list_size      =   0               ;
        ULONG                   *bookmarks              = NULL              ;
        USHORT                  bookmark_index          = 0                 ;

             xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
         bookmark_list  = NAT_GET_INTARRAY_ELEMENTS(env, jBookmarkList);
            if(bookmark_list != NULL && xstatus == OK )
            {
                xstatus = ENGAPIXtvEimGetBookmarkList(&loc, &bookmarks, (USHORT *)&bookmark_list_size );
                if(xstatus == OK)
                {
                    for(bookmark_index = 0; bookmark_index < jNumBookmarks; bookmark_index++)
                    {
                        bookmark_list[bookmark_index] = bookmarks[bookmark_index];// TO DO CHECK
                    }
                }
                NAT_RELEASE_INTARRAY_ELEMENTS(env, jBookmarkList, bookmark_list);
        }

        if( xstatus == OK )
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natAddBookmark(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator, jint jBookmarkPos)
    {
        jint                    jRet                    = JNI_ERROR         ;
        XSTATUS                 xstatus                 = XSTATUS_ERROR     ;
        LOCATOR                 loc                     = {0}               ;
        XTV_BOOKING_STATUS      booking_state           = 0;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimAddBookmark(&loc, jBookmarkPos, &booking_state);
        }
            if(xstatus == XSTATUS_OK)
            {
                jRet = JNI_OK;
            }
        else
        {
            if(booking_state == XTV_BOOKING_STATUS_EXCEEDS_BOOKMARK_LIMIT)
            {
                jRet = XTV_BOOKING_STATUS_EXCEEDS_BOOKMARK_LIMIT;
            }
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natDeleteBookmark(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator, jint jBookmarkPos)
    {
        jint                    jRet                    = JNI_ERROR         ;
        XSTATUS                 xstatus                 = XSTATUS_ERROR     ;
        LOCATOR                 loc                     = {0}               ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimDeleteBookmark(&loc, jBookmarkPos);
        }

        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natMoveToPreviousBookmark(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator)
    {
        jint                    jRet                    = JNI_ERROR         ;
        XSTATUS                 xstatus                 = XSTATUS_ERROR     ;
        LOCATOR                 loc                     = {0}               ;
        ULONG                   bookmarkPos             = 0                 ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimMoveToPreviousBookmark(&loc, (XDURATION *)&bookmarkPos);
        }

        if(xstatus == XSTATUS_OK)
        {
            jRet = bookmarkPos;
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natMoveToNextBookmark(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator)
    {
        jint                jRet                        = JNI_ERROR         ;
        XSTATUS                 xstatus                 = XSTATUS_ERROR     ;
        LOCATOR                 loc                     = {0}               ;
        ULONG                   bookmarkPos             = 0                 ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimMoveToNextBookmark(&loc, (XDURATION *)&bookmarkPos);
        }

        if(xstatus == XSTATUS_OK)
        {
            jRet = bookmarkPos;
        }
        return jRet;
    }
#endif /*FEATURE_BOOKMARKS*/

/*RCM Module Api's */
NATEXPORT jint NATCALL NATXTVRCM_natCheckConflict(NatEnv *env, jclass thisClass ,jobject jObjXTVEventLocator, jint jXtvConflictTypeMask)
    {
        jint            jRet                = JNI_ERROR ;
        STATUS          status              = ERROR     ;
        LOCATOR         locator             = {0}       ;
        ULONG           conflict_type_mask  = 0         ;

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &locator);
        if(status == OK)
        {
            status = ENGAPIXtvRcmCheckConflict(&locator ,jXtvConflictTypeMask, &conflict_type_mask);
            if(status == OK)
            {
                jRet = conflict_type_mask;
            }
        }

        return jRet;
    }

NATEXPORT jboolean NATCALL NATXTVRCM_natIsConflictExist(NatEnv *env, jclass thisClass ,jobject jObjDVBServiceLocator)
    {
        jboolean        jRet                = FALSE ;
        STATUS          status              = ERROR     ;
        LOCATOR         locator             = {0}       ;
        XLOCATOR        SrcLocator          = {{{0}}}       ;
        XLOCATOR        DestLocator         = {{{0}}}      ;
        XBOOL           isConflict          = FALSE     ;
        XRCM_CONFLICT_HANDLE    conflHndl   = 0         ;
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjDVBServiceLocator, &locator);

             status |= ENGAPIContextGetPrimaryContextID(&context_id);

        if(status == OK)
        {
                status = ENGAPIStreamStateGetSourceLocAndDestLoc(context_id, &(locator.loc.srv_ref), &DestLocator, &SrcLocator);
            /* the status of ENGAPIStreamStateGetSourceLocAndDestLoc() is not used here...? */

                status = ENGAPIXtvRcmCheckTunerImmediateConflict(&SrcLocator, &DestLocator,
                                                    &conflHndl, &isConflict);


                if(status == OK)
                {
                    if (isConflict == TRUE)
                    {
                        status = ENGAPIXtvRcmReleaseConflict(_in_ conflHndl);


                        jRet = TRUE;
                    }
                }
            }

        return jRet;
    }

NATEXPORT jboolean NATCALL NATXTVSI_natIsTunerAvailable(NatEnv *env, jclass thisClass, jint seconds, jint guardTimeMask)
{
    XSTATUS xstatus = XSTATUS_ERROR ;
    BOOLEAN is_tuner_free = FALSE ;

    xstatus = ENGAPIXtvEimIsTunerAvailable((LONG)seconds, (GUARD_TIME_MASK)guardTimeMask,&is_tuner_free);
    return ((xstatus == XSTATUS_OK) ? (jboolean)is_tuner_free : NAT_FALSE);
}

NATEXPORT jint NATCALL NATXTVSI_natGetNextTunerSlot(NatEnv *env, jclass thisClass, jint seconds, jint guardTimeMask)
{
    XSTATUS xstatus = XSTATUS_ERROR ;
    ULONG ansi_time = 0 ;

    xstatus = ENGAPIXtvEimGetNextAvailableTunerSlot((LONG)seconds, (GUARD_TIME_MASK)guardTimeMask, &ansi_time);
    return ((xstatus == XSTATUS_OK) ? (jint)ansi_time : JNI_ERROR);
}

NATEXPORT void NATCALL NATXTVRCM_natNotifyConflictHandled(NatEnv *env, jclass thisClass ,jint conflictIdentifier, jint jXtvConflictTypeMask)
    {
        ENGAPIXtvRcmClearConflictInfo(conflictIdentifier ,jXtvConflictTypeMask);
    }

NATEXPORT jint NATCALL NATXTVRCM_natCreateConflictEventListCache(NatEnv *env, jclass thisClass , jint jConflictHandle, jint jSessionHandle,jint jQueryType)
    {
        jint                    jRet            = JNI_ERROR;
        STATUS                  status          = ERROR;
        XTV_EVENT_LIST          xtv_evt_list    = {0};

        status = ENGAPIXtvRcmGetConflictXtvEventListCache(jConflictHandle, jSessionHandle, jQueryType, &xtv_evt_list);
        if(status == XSTATUS_OK)
        {
            jRet = xtv_evt_list.xtv_event_id_list_size;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVRCM_natGetConflictEventList(NatEnv *env, jclass thisClass , jint jConflictHandle, jint jSessionHandle,jint jQueryType,
        jobjectArray jObjArrayXTVEventList, jint jStartIdx, jint jNumXTVEvent)
    {
        jint                    jRet            = JNI_ERROR;
        STATUS                  status          = ERROR;
        XTV_EVENT_LIST          xtv_evt_list    = {0};

        status = ENGAPIXtvRcmGetConflictXtvEventListCache(jConflictHandle, jSessionHandle, jQueryType, &xtv_evt_list);
        if(status == XSTATUS_OK)
        {
            status = PopulateJavaXTVEventLocatorObjArray(env, jObjArrayXTVEventList, jStartIdx, jNumXTVEvent,
                                                         &xtv_evt_list);
        }

        if(status == OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVRCM_natDestoryConflictEventListCache(NatEnv *env, jclass thisClass , jint jConflictHandle, jint jSessionHandle,jint jQueryType)
    {
        jint                    jret            = JNI_ERROR;
        STATUS                  status          = ERROR;

        status = ENGAPIXtvRcmDestoryConflictEventList(jConflictHandle, jSessionHandle, jQueryType);
        if(status == XSTATUS_OK)
        {
            jret = JNI_OK;
        }

        return jret;
    }
NATEXPORT jint NATCALL NATXTVRCM_natgetConflictInitiator(NatEnv *env, jclass thisClass , jint jConflictHandle, jint jSessionHandle, jobject jObjXTVEventLocator)
    {
        jint                    jRet                = JNI_ERROR;
        XSTATUS                  xstatus                = ERROR;
        XTV_EVENT_LIST          xtv_evt_list        = {0};
        LOCATOR                 xtv_event_locator   = {0};

        xstatus = ENGAPIXtvRcmGetConflictXtvEventListCache(jConflictHandle, jSessionHandle,
                        QUERY_TYPE_INITIATING_JOBS, &xtv_evt_list);
        if(xstatus == XSTATUS_OK && xtv_evt_list.xtv_event_id_list_size != 0)
        {
            xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_event_locator.loc.xtv_prog_id = xtv_evt_list.xtv_event_id_list[0];
            xstatus = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jObjXTVEventLocator,
                                                                       &xtv_event_locator);
            if(xstatus == OK)
            {
                jRet = JNI_OK;
            }
        }

        ENGAPIXtvRcmDestoryConflictEventList(jConflictHandle, jSessionHandle, QUERY_TYPE_INITIATING_JOBS);

        return jRet;
    }
NATEXPORT jint NATCALL NATXTVRCM_natGetConflictIdentifier(NatEnv *env, jclass thisClass , jobject jObjXTVEventLocator, jint jConflictType, jint jPartitionType)
    {
        jint                    jret                = JNI_ERROR;
        STATUS                  status              = ERROR;
        LOCATOR                 locator             = {0};
        XULONG                  conflict_handle     = 0;
        XBOOL                   is_exists           = XFALSE;

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &locator);
        if(status == OK)
        {
            status = ENGAPIXtvRcmGetConflictHandle(&locator, jConflictType,
                        jPartitionType, &conflict_handle, &is_exists);
        }

        if(status == XSTATUS_OK && is_exists == XTRUE)
        {
            jret = conflict_handle;
        }

        return jret;
    }
NATEXPORT jint NATCALL NATXTVRCM_natCommitResolution(NatEnv *env, jclass thisClass , jint jConflictHandle, jint jSessionHandle, jboolean jConflictResolved)
    {
        jint                    jret            = JNI_ERROR;
        XSTATUS                 xstatus         = ERROR;
        XBOOL                   is_resolved     = XFALSE;

        xstatus = ENGAPIXtvRcmCommitResolution((XRCM_CONFLICT_HANDLE)jConflictHandle, jSessionHandle, jConflictResolved,&is_resolved);
        if(xstatus == XSTATUS_OK)
        {
            jret = is_resolved;
        }

        return jret;
    }
NATEXPORT jint NATCALL NATXTVRCM_natCancelEventInResolution(NatEnv *env, jclass thisClass , jint jConflictHandle, jint jSessionHandle, jobject jObjXTVEventLocator)
    {
        jint                    jret            = JNI_ERROR;
        STATUS                  xstatus         = ERROR;
        LOCATOR                 locator         = {0};

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &locator);
        if(xstatus == OK)
        {
            xstatus = ENGAPIXtvRcmAddItemToResolution((XRCM_CONFLICT_HANDLE)jConflictHandle,jSessionHandle,&locator);
            if(xstatus == XSTATUS_OK)
            {
                jret = JNI_OK;
            }
        }

        return jret;
    }

NATEXPORT jint NATCALL NATXTVRCM_natResetEventInResolution(NatEnv *env, jclass thisClass , jint jConflictHandle, jint jSessionHandle, jobject jObjXTVEventLocator)
    {
        jint                    jret            = JNI_ERROR;
        STATUS                  xstatus         = ERROR;
        LOCATOR                 locator         = {0};

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &locator);
        if(xstatus == OK)
        {
            xstatus = ENGAPIXtvRcmResetJobInResolution((XRCM_CONFLICT_HANDLE)jConflictHandle,jSessionHandle,&locator);
            if(xstatus == XSTATUS_OK)
            {
                jret = JNI_OK;
            }
        }

        return jret;
    }
NATEXPORT jint NATCALL NATXTVRCM_natOperateOnConflict(NatEnv *env, jclass thisClass , jint jConflictHandle, jint jSessionHandle, jint jConflictOpearationType)
{
    jint                    jRet                    = JNI_ERROR         ;
    XSTATUS                 xstatus                 = XSTATUS_ERROR     ;
    XBOOL                   is_resolved             = XTRUE              ;
    XULONG                  session_handle          = 0;
    JNI_CONFLICT_OPERATION_TYPE     conflict_opearation_type    = (JNI_CONFLICT_OPERATION_TYPE)jConflictOpearationType  ;

    switch(conflict_opearation_type)
    {
        case JNI_CONFLICT_OPERATION_TYPE_ISRESOLVED :
            xstatus = ENGAPIXtvRcmIsResolved(jConflictHandle,&is_resolved);
            if(xstatus == XSTATUS_OK)
            {
                jRet = is_resolved;
            }
            break;

        case JNI_CONFLICT_OPERATION_TYPE_OPEN_SESSION       :
            xstatus = ENGAPIXtvRcmOpenConflictSession(jConflictHandle,&session_handle);
            if(xstatus == XSTATUS_OK)
            {
                jRet = session_handle;
            }
            break;

        case JNI_CONFLICT_OPERATION_TYPE_RELEASE_IDENTIFIER       :
            xstatus = ENGAPIXtvRcmReleaseConflict(jConflictHandle);
            if(xstatus == XSTATUS_OK)
            {
                jRet = JNI_OK;
            }
            break;

        case JNI_CONFLICT_OPERATION_TYPE_CLOSE_SESSION      :
            xstatus = ENGAPIXtvRcmCloseConflictSession(jConflictHandle,jSessionHandle);
            if(xstatus == XSTATUS_OK)
            {
                jRet = JNI_OK;
            }
            break;

        case JNI_CONFLICT_OPERATION_TYPE_CHECK_RESOLUTION       :
            xstatus = ENGAPIXtvRcmTestResolution(jConflictHandle,jSessionHandle,&is_resolved);
            if(xstatus == XSTATUS_OK)
            {
                jRet = is_resolved;
            }
            break;

        case JNI_CONFLICT_OPERATION_TYPE_RESET_RESOLUTION       :
            xstatus = ENGAPIXtvRcmResetResolution(jConflictHandle,jSessionHandle);
            if(xstatus == XSTATUS_OK)
            {
                jRet = JNI_OK;
            }
            break;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATXTVRCM_natGetConflictLiveLocator(NatEnv *env, jclass thisClass, jobject jServiceLocator)
{
    jint     jRet               = JNI_ERROR;
    LOCATOR  service_locator    = {0};
    XSTATUS  xstatus            = XSTATUS_ERROR;


    xstatus = ENGAPIXtvRcmGetConflictLiveLocator(&service_locator);

    if(xstatus == OK)
    {
        xstatus = (XSTATUS)NATLOCATOR_SerialiseLocatorFromEngineLocator (env, jServiceLocator, &service_locator);

        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }
    }

    return jRet;
}

NATEXPORT jint NATCALL NATXTVRCM_natGetNumberOfConflictLiveLocators(NatEnv *env, jclass thisClass)
{
    LOCATOR  service_locator[EPGE_MAX_NUMBER_OF_CONTEXTS]    = {{0}};
    XSTATUS  xstatus            = XSTATUS_ERROR;
    USHORT  number_of_conflict_live_locators = 0;

    xstatus = ENGAPIXtvRcmGetConflictLiveLocatorEx(service_locator, &number_of_conflict_live_locators);

    return number_of_conflict_live_locators;
}

NATEXPORT jint NATCALL NATXTVRCM_natGetConflictLiveLocators(NatEnv *env, jclass thisClass, jobject jServiceLocatorArrayObj)
{
    LOCATOR  service_locator[EPGE_MAX_NUMBER_OF_CONTEXTS]    = {{0}};
    XSTATUS  xstatus            = XSTATUS_ERROR;
    USHORT  number_of_conflict_live_locators = 0;
    USHORT  loop_index = 0;
    UBYTE array_length = 0;
    jobject jServiceLocator = 0;
    STATUS status = ERROR;

    xstatus = ENGAPIXtvRcmGetConflictLiveLocatorEx(service_locator, &number_of_conflict_live_locators);

    if((XSTATUS_OK == xstatus) && (NULL != env) && (0 != jServiceLocatorArrayObj))
    {
        status = OK;
        array_length = (UBYTE)NAT_GET_ARRAY_LEN(env, jServiceLocatorArrayObj);
        for (loop_index = 0; (loop_index < number_of_conflict_live_locators) && (loop_index < array_length); loop_index++)
        {
            jServiceLocator = NAT_GET_OBJECTARRAY_ELEMENT(env, jServiceLocatorArrayObj, loop_index);
            if (0 != jServiceLocator)
            {
                status |= NATLOCATOR_SerialiseLocatorFromEngineLocator (env, jServiceLocator, &service_locator[loop_index]);
            }
        }
    }

    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

/* XTVEventLocator API's */
NATEXPORT jint NATCALL NATXTVSI_natGetXTVEventLocator(NatEnv *env, jclass thisClass , jobject jObjXtvEventLocator, jobject jObjSchedulerEventLocator)
    {
        jint            jRet            = JNI_ERROR ;
        XSTATUS         xstatus         = ERROR     ;
        LOCATOR         locator         = {0}       ;
        LOCATOR         sch_event_loc   = {0}       ;
#ifdef FEATURE_IP_PDL
        BOOLEAN         is_download     = FALSE     ;
#endif /* FEATURE_IP_PDL */

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXtvEventLocator, &locator);

        if(xstatus == OK)
        {
#ifdef FEATURE_IP_PDL
            xstatus = ENGAPIXtvEimIsDownloadEvent(&locator, &is_download);

            if((xstatus == OK) && (is_download == TRUE))
            {
                xstatus = ENGAPIXtvEimGetIPEventLocator(&locator, &sch_event_loc);
            }
            else
#endif /* FEATURE_IP_PDL */

            {
                xstatus = ENGAPIXtvEimGetXTVEventSchedulerEventLocator(&locator, &sch_event_loc);
            }
        }

        if(xstatus == OK)
        {
            xstatus = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jObjSchedulerEventLocator, &sch_event_loc);
        }

        if(xstatus == OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natGetXTVEventLocatorType(NatEnv *env, jclass thisClass , jobject jObjXtvEventLocator)
    {
        jint                jRet            = JNI_ERROR;
        XSTATUS             xstatus         = ERROR;
        LOCATOR             locator         = {0};
        LOCATOR             sch_event_loc   = {0};
#ifdef FEATURE_IP_PDL
        BOOLEAN         is_download     = FALSE     ;
#endif /* FEATURE_IP_PDL */

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXtvEventLocator, &locator);

        if(xstatus == OK)
        {
#ifdef FEATURE_IP_PDL
            xstatus = ENGAPIXtvEimIsDownloadEvent(&locator, &is_download);

            if((xstatus == OK) && (is_download == TRUE))
            {
                xstatus = ENGAPIXtvEimGetIPEventLocator(&locator, &sch_event_loc);
            }
            else
#endif /* FEATURE_IP_PDL */

            {
                xstatus = ENGAPIXtvEimGetXTVEventSchedulerEventLocator(&locator, &sch_event_loc);
            }
        }

        if(xstatus == OK)
        {
            jRet = sch_event_loc.loc_type;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natCreateXTVCollectionInfoListCache(NatEnv *env,
                                    jclass thisClass, jobject jObjCollectionFilter)
{
    jint jRet = JNI_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status   = ERROR;
    XULONG  num_of_signup = 0;
    XTV_COLLECTION_FILTER collection_filter = {0};
    GENERIC_EVENT_CATEGORY  event_category  = {0};
    XTV_COLLECTION_EVENT_FILTER xtv_collection_event_filer = {0};
    jobject dvb_service_filter = 0;
    jint *jEPGInfoMaskData = NULL;
    jintArray jTempArray = 0;
    USHORT counter = 0;
    USHORT length = 0;
    XULONG num_of_groups = 0;

    JNI_XTV_COLLECTION_FILTER_OBJREF jni_collection_filter = NULLVAL;

    jni_collection_filter = (JNI_XTV_COLLECTION_FILTER_OBJREF)NAT_GET_OBJREF(env, jObjCollectionFilter);

    if (jni_collection_filter != NULLVAL)
    {
        collection_filter.collection_type =
                    NAT_GET_INT(env, jni_collection_filter, collectionType);
        collection_filter.sort_type =
                    NAT_GET_INT(env, jni_collection_filter, sortType);
        collection_filter.minimum_num_of_recorded_episodes =
                    NAT_GET_INT(env, jni_collection_filter, minimumNumOfRecordedEpisodes);
        collection_filter.filter_mask =
                    NAT_GET_INT(env, jni_collection_filter, collectionListFilterMaskId);
        collection_filter.collection_query_type =
                    NAT_GET_INT(env, jni_collection_filter, collectionQueryType);

        status = NATSI_DeSerialiseGenericEventCategoryImplObj(env,
                                                            NAT_GET_OBJECT(env, jni_collection_filter, eventCategory, "Lcom/nds/epg/si/event/GenericEventCategory;"),
                                                            &event_category);
        if (status == OK)
        {
            xtv_collection_event_filer.event_category = event_category.EventCategory;
            xtv_collection_event_filer.event_category_mask = event_category.EventCategoryMask;
            xtv_collection_event_filer.filter_mask = NAT_GET_INT(env, jni_collection_filter, collectionListFilterMaskId);

            if (NAT_GET_INT(env, jni_collection_filter, negation))
            {
                xtv_collection_event_filer.negation = TRUE;
            }
            else
            {
                xtv_collection_event_filer.negation = FALSE;
            }
        }

        /* Deserialise the DVB service filter */
        dvb_service_filter = NAT_GET_OBJECT(env, jni_collection_filter,
            serviceFilter, "Lcom/nds/core/epg/si/service/DVBServiceFilterImpl;");
        if (dvb_service_filter != 0)
        {
            NATSI_DeSerialiseDVBServiceFilterImplObj(env,
                dvb_service_filter, &(xtv_collection_event_filer.dvb_service_filter));
        }

        /* Deserialize the EPG Private info bytes */
        jTempArray = NAT_GET_OBJECT(env, jni_collection_filter, epgInfoMask, "[I");
        if (jTempArray != 0)
        {
            jEPGInfoMaskData = (jint*)NAT_GET_INTARRAY_ELEMENTS(env, jTempArray);
        }

        if (jEPGInfoMaskData != NULL)
        {
            if ((length = NAT_GET_ARRAY_LEN(env,
                NAT_GET_OBJECT(env, jni_collection_filter, epgInfoMask, "[I"))) > EPGE_MAX_EPG_BIT_INFO_LENGTH)
            {
                length = EPGE_MAX_EPG_BIT_INFO_LENGTH;
            }
            memset(xtv_collection_event_filer.epg_info_mask, 0,
                    sizeof(ULONG)*(EPGE_MAX_EPG_BIT_INFO_LENGTH + 1));

            for (counter = 0; counter<length; counter++)
            {
                xtv_collection_event_filer.epg_info_mask[counter] = (ULONG)jEPGInfoMaskData[counter];
            }
        }

        if ((collection_filter.collection_type == XTV_COLLECTION_TYPE_XPUSH) &&
            (collection_filter.collection_query_type == COLLECTION_QUERY_TYPE_SERIES_NAME))
        {

            xstatus = ENGAPIXtvEimGetSeriesGroupListCache(&xtv_collection_event_filer, &num_of_groups);

            if (xstatus == XSTATUS_OK)
            {
                jRet = (jint)num_of_groups;
            }
        }
        else
        {
            xstatus = ENGAPIXtvSignupCreateSignupIdListCache(&collection_filter,
                            &xtv_collection_event_filer, &num_of_signup);
            if (xstatus == XSTATUS_OK)
            {
                jRet = (jint)num_of_signup;
            }
        }

        if(jTempArray != 0)
        {
            NAT_RELEASE_INTARRAY_ELEMENTS(env, jTempArray, jEPGInfoMaskData);
        }
    }
    return jRet;
}

NATEXPORT jint NATCALL NATXTVSI_natGetXTVManualRecordFrequency(NatEnv* env, jclass thisClass, jint jSignupId)
    {
        jint            jRetValue       = JNI_ERROR;
        XSTATUS         xstatus         = XSTATUS_ERROR;
        XULONG          frequency       = 0;

        xstatus = ENGAPIXtvSignupGetManualRecordFrequency((XSIGNUP_ID)jSignupId,&frequency);
        if(xstatus == XSTATUS_OK)
        {
            jRetValue =(jint)frequency;
        }
        return jRetValue;
    }

NATEXPORT jint NATCALL NATXTVSI_natGetXTVManualRecordServiceLocator(NatEnv* env,
                    jclass thisClass, jint jSignupId,jobject jServiceLocator)
{
    jint    jRetValue       = JNI_ERROR;
    XSTATUS xstatus         = XSTATUS_ERROR;
    LOCATOR service_locator = {0};

    if (jServiceLocator != 0)
    {
        xstatus = ENGAPIXtvSignupGetManualRecordServiceLocator((XSIGNUP_ID)jSignupId,&service_locator);

        if (xstatus == XSTATUS_OK)
        {
            if (OK == NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jServiceLocator, &service_locator))
            {
                jRetValue = JNI_OK;
            }
        }
    }
    return jRetValue;
}


NATEXPORT jint NATCALL NATXTVSI_natLoadSecondaryPropertiesOfCollection(_in_ NatEnv* env,
                                _in_out_ jobject jObjXtvcollectionInfo)
{
    jint    jRetValue       = JNI_ERROR;
    XSTATUS xstatus         = XSTATUS_ERROR;
    XTV_COLLECTION_INFO collection_info = {0};

    if (jObjXtvcollectionInfo != 0)
    {
        xstatus = DeSerialiseXTVCollectionInfoObj(env, jObjXtvcollectionInfo, &collection_info);
        if (xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvSignupGetCollectionInfoSecondaryProperties(&collection_info);

            if (xstatus == XSTATUS_OK)
            {
                if (FillSecondaryPropsIntoXTVCollectionInfoObj(env, jObjXtvcollectionInfo, &collection_info) == XSTATUS_OK)
                {
                    jRetValue = JNI_OK;
                }
            }
        }
    }
    return jRetValue;
}


NATEXPORT jint NATCALL NATXTVSI_natRebookCollection(_in_ NatEnv* env,
                                _in_out_ jobject jObjXtvcollectionInfo)
{
    jint    jRetValue       = JNI_ERROR;
    XSTATUS xstatus         = XSTATUS_ERROR;
    XTV_COLLECTION_INFO collection_info = {0};

    if (jObjXtvcollectionInfo != 0)
    {
        xstatus = DeSerialiseXTVCollectionInfoObj(env, jObjXtvcollectionInfo, &collection_info);
        if (xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvRebookPrimeTimeRecording(&collection_info);

            if (xstatus == XSTATUS_OK)
            {
                jRetValue = JNI_OK;
            }
        }
    }
    return jRetValue;
}


NATEXPORT jint NATCALL NATXTVSI_natGetXTVCollectionInfoList(NatEnv *env, jclass thisClass,
                    jint jCollectionType, jobjectArray jObjArray, jint jStart, jint jEnd, jint jCollectionQueryType)
{
    jint jRet = JNI_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    XTV_COLLECTION_INFO collection_info = {0};
    XSIGNUP_ID *xsignup_id_list = NULL;
    USHORT sign_up_id_index = 0;
    USHORT group_id_index = 0;

    if (jObjArray != 0)
    {
        if (COLLECTION_QUERY_TYPE_SERIES_NAME == (XTV_COLLECTION_QUERY_TYPE)jCollectionQueryType)
        {
            for (group_id_index = (USHORT)jStart; group_id_index < jEnd; group_id_index++)
            {
                memset(collection_info.group_name, 0, (sizeof(XUCHAR) * MAX_SERIES_EVENT_NAME));
                xstatus = ENGAPIXtvEimGetSeriesGroupNameFromGroupListCache( group_id_index, collection_info.group_name);

                if (XSTATUS_OK == xstatus)
                {
                    collection_info.collection_query_type = COLLECTION_QUERY_TYPE_SERIES_NAME;
                    if (SerialiseXTVCollectionInfoObj(env,NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArray, group_id_index),
                            &collection_info) == XSTATUS_OK)
                    {
                        jRet = JNI_OK;
                    }
                }
            }
        }
        else
        {
            ENGAPIXtvSignupGetSignupIdListCache(&xsignup_id_list, (XTV_COLLECTION_TYPE)jCollectionType);
            if (jObjArray != 0)
            {
                for (sign_up_id_index = (USHORT)jStart; sign_up_id_index < jEnd; sign_up_id_index++)
                {
                    xstatus = ENGAPIXtvSignupGetCollectionInfoFromCache(xsignup_id_list[sign_up_id_index],
                        (USHORT)jEnd, &collection_info);
                    if (xstatus == XSTATUS_OK)
                    {
                        collection_info.collection_query_type = COLLECTION_QUERY_TYPE_SIGNUP;
                        if (SerialiseXTVCollectionInfoObj(env,NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArray, sign_up_id_index),
                            &collection_info) == XSTATUS_OK)
                        {
                            jRet = JNI_OK;
                        }
                    }
                }
            }
        }
    }
    return jRet;
}

NATEXPORT jint NATCALL NATXTVSI_natDestoryXTVCollectionInfoListCache(NatEnv *env, jclass thisClass, jint jCollectionType)
    {
        ENGAPIXtvSignupDestorySignupIdListCache(jCollectionType);

        ENGAPIXtvEimDestroySeriesGrouplistCache();

        return JNI_OK;
    }

NATEXPORT jint NATCALL NATXTVSI_natMergeXTVEventToSeries(NatEnv *env, jclass thisClass, jobject jXTVEventLocator)
    {
        jint        jRet      = JNI_ERROR;
        XSTATUS     xstatus   = XSTATUS_ERROR;
        LOCATOR     locator   = {0};
        XSIGNUP_ID  signup_id = 0;
        LONG        create_rs_status = XTV_BOOKING_STATUS_NONE;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jXTVEventLocator, &locator);
        if(xstatus == XSTATUS_OK)
        {
#if defined (FEATURE_MRDVR_SRS_CLIENT) && !defined (FEATURE_MR_DVR_SERVER)
             /* Merge the single event with series For Pure client box */
             xstatus = ENGAPIDLNACreateRecordSchedule(&locator,
                                                XTV_BOOKING_TYPE_SERIES,
                                                &create_rs_status);

            if(create_rs_status == (USHORT)XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT)
            {
                jRet = XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT;
            }
            else if(create_rs_status == (USHORT)XTV_BOOKING_STATUS_BOOKING_SERVER_NOT_PRESENT)
            {
                jRet = XTV_BOOKING_STATUS_BOOKING_SERVER_NOT_PRESENT;
            }
#else
            ENGAPIXtvSignupGetSignupIdFromXtvLocator(&locator, &signup_id);
            xstatus = ENGAPIXtvSeriesMergeEventToSignup(&locator, signup_id);

            if(xstatus == (USHORT)XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT)
            {
                jRet = XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT;
            }
#endif
        }

        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

/*To check the event is part of collection booking*/
NATEXPORT jint NATCALL NATXTVSI_natCheckIsInCollection(NatEnv *env, jclass thisClass, jobject jEventLocator, jobject jObjXtvcollectionInfo)
    {
        jint                    jRet                        = JNI_ERROR     ;
        XSTATUS                 xstatus                     = XSTATUS_ERROR ;
        BOOLEAN                 is_in_collection            = FALSE         ;
        LOCATOR                 loc                         = {0}           ;
        XTV_COLLECTION_INFO     collection_info             = {0}           ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jEventLocator, &loc);
        xstatus |= DeSerialiseXTVCollectionInfoObj(env, jObjXtvcollectionInfo, &collection_info);
        if(xstatus == XSTATUS_OK)
        {
            is_in_collection = ENGAPIXtvSignupIsEventPartOfCollection(&loc, &collection_info);
            if(is_in_collection == TRUE)
            {
                if(SerialiseXTVCollectionInfoObj(env, jObjXtvcollectionInfo, &collection_info) == XSTATUS_OK)
                {
                   jRet = JNI_OK;
                }
            }
        }

        return jRet;
    }

/* To check the event is part of active series */
NATEXPORT jint NATCALL NATXTVSI_natIsSeriesLinked(NatEnv *env, jclass thisClass, jobject jEventLocator)
    {
        XSTATUS                 xstatus                     = XSTATUS_ERROR ;
        BOOLEAN                 is_series_linked            = FALSE         ;
        LOCATOR                 loc                         = {0}           ;
        XTV_COLLECTION_INFO     collection_info             = {0}           ;

        /* Retrieve only whether event passed is part of active series or not */
        collection_info.collection_type = XTV_COLLECTION_TYPE_SERIES;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jEventLocator, &loc);
        if (xstatus == XSTATUS_OK)
        {
            is_series_linked = ENGAPIXtvSignupIsEventPartOfCollection(&loc, &collection_info);
        }

        return (jint)is_series_linked;
    }

NATEXPORT jboolean NATCALL NATXTVSI_natIsGroupNameSignalingUsed(NatEnv *env, jclass thisClass, jint jSignupId, jint jCollectionType)
{
    XBOOL    is_used       = XFALSE;
    jboolean jret          = JNI_FALSE;

    ENGAPIXtvSignupCheckGroupNameSignalingUsed((XSIGNUP_ID)jSignupId, (XTV_COLLECTION_TYPE)jCollectionType, &is_used);
    if (is_used == XTRUE)
    {
        jret = JNI_TRUE;
    }

    return jret;
}



NATEXPORT jstring NATCALL NATXTVSI_natGetSeriesTitle(NatEnv *env, jclass thisClass, jint jSignupId, jint jCollectionType)
    {
        jstring     ret                                 = 0;
        XSTATUS     xstatus                             = XSTATUS_ERROR;
        UBYTE       series_name[MAX_SERIES_EVENT_NAME];

        xstatus = ENGAPIXtvSignupGetGroupName((XSIGNUP_ID)jSignupId, (XTV_COLLECTION_TYPE)jCollectionType, series_name);
        if(xstatus == XSTATUS_OK)
        {
            ret = allocateJavaStringFromDVBString(env, series_name);
        }

        return ret;
    }

NATEXPORT jint NATCALL NATXTVSI_natGetSeriesTitleLang(NatEnv *env, jclass thisClass, jint jSignupId, jint jCollectionType,jobject jObjDvbString)
    {
     jint        jRet                                = JNI_ERROR;
    XSTATUS     xstatus                             = XSTATUS_ERROR;
    DVB_STRING  series_name = {{0}};

    xstatus = ENGAPIXtvSignupGetGroupName((XSIGNUP_ID)jSignupId, (XTV_COLLECTION_TYPE)jCollectionType, series_name.dvb_string);
    if(xstatus == XSTATUS_OK)
    {
        series_name.dvb_charset= determineUnicodePageEx((series_name.dvb_string));
        xstatus = NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env,jObjDvbString,&series_name);
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }
    }
    return jRet;
    }


NATEXPORT jint NATCALL NATXTVSI_natSetSeriesTitle(NatEnv *env, jclass thisClass, jint jSignupId, jint jCollectionType, jstring jCollectionTitle)
    {
        jint        jRet                                = JNI_ERROR;
        XSTATUS     xstatus                             = XSTATUS_ERROR;
        UBYTE       series_name[MAX_SERIES_EVENT_NAME + PREFIX_AND_TER_LEN]  = {0};

        JavaStringToDVBCUBYTEArray(env, jCollectionTitle, series_name, MAX_SERIES_EVENT_NAME,
            ENGAPIXTVEIMGetDefaultVODAssetEncodingType());
        xstatus = ENGAPIXtvSignupSetGroupName(jSignupId, (XTV_COLLECTION_TYPE)jCollectionType, series_name);
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natSetStartExtension(NatEnv *env, jclass thisClass, jint jSignupId, jlong jStartExtension)
    {
        jint    jRet    = JNI_ERROR;
        XSTATUS xstatus = XSTATUS_ERROR;

        xstatus = ENGAPIXtvSignupSetPropNumber(jSignupId, (XTV_COLLECTION_TYPE)XTV_COLLECTION_TYPE_SERIES, XTV_PROP_START_EXTENSION_MASK,
                                                                                                            NAT_GET_LONG_LO(jStartExtension));
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natSetMaxRecordedSeriesEvents(NatEnv *env, jclass thisClass, jint jSignupId, jint jCollectionType,jint jMaxRecordedSeriesEvents)
    {
        jint    jRet    = JNI_ERROR;
        XSTATUS xstatus = XSTATUS_ERROR;

        xstatus = ENGAPIXtvSignupSetPropNumber(jSignupId, (XTV_COLLECTION_TYPE)jCollectionType, XTV_PROP_MAX_RECORDED_SERIES_EVENTS_MASK, (ULONG)jMaxRecordedSeriesEvents);
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natSetPinProtectionEnable(NatEnv *env, jclass thisClass, jint jSignupId, jint jIsPinProtected)
    {
        jint    jRet    = JNI_ERROR;
        XSTATUS xstatus = XSTATUS_ERROR;

        xstatus = ENGAPIXtvSignupSetPropNumber(jSignupId, (XTV_COLLECTION_TYPE)XTV_COLLECTION_TYPE_SERIES, XTV_PROP_PIN_PROTECTED_MASK, jIsPinProtected);
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natSetEndExtension(NatEnv *env, jclass thisClass, jint jSignupId, jlong jEndExtension)
    {
        jint    jRet    = JNI_ERROR;
        XSTATUS xstatus = XSTATUS_ERROR;

        xstatus = ENGAPIXtvSignupSetPropNumber(jSignupId, (XTV_COLLECTION_TYPE)XTV_COLLECTION_TYPE_SERIES,
                                               XTV_PROP_END_EXTENSION_MASK, NAT_GET_LONG_LO(jEndExtension));
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natSetRecordStartTime(NatEnv *env, jclass thisClass, jint jSignupId, jlong jRecordStartTime)
    {
        jint    jRet    = JNI_ERROR;
        XSTATUS xstatus = XSTATUS_ERROR;

        /* No support from LPS. yet */

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natSetRecordDuration(NatEnv *env, jclass thisClass, jint jSignupId, jlong jRecordDuration)
    {
        jint    jRet    = JNI_ERROR;
        XSTATUS xstatus = XSTATUS_ERROR;

        /* No support from LPS. yet */

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natDeleteSeries(NatEnv *env, jclass thisClass, jint jSignupId, jint jCancelType)
    {
        jint        jRet    = JNI_ERROR;
        XSTATUS     xstatus = XSTATUS_ERROR;
        XTV_BOOKING_STATUS  booking_state = XTV_BOOKING_STATUS_NONE;

#ifdef FEATURE_MRDVR_SRS_CLIENT
        LOCATOR  loc = {0};
        loc.loc.xtv_prog_id=jSignupId;
        XTV_EVENT_CANCEL_OPTION cancel_option=jCancelType;

        xstatus = ENGAPIDLNADeleteRecordSchedule(&loc, cancel_option, &booking_state);
#else    /* FEATURE_MRDVR_SRS_CLIENT */
        xstatus = ENGAPIXtvSeriesDeleteSeries((XSIGNUP_ID)jSignupId, (XTV_EVENT_CANCEL_OPTION)jCancelType);
#endif   /* FEATURE_MRDVR_SRS_CLIENT */

        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }
        else if(booking_state == XTV_BOOKING_STATUS_BOOKING_SERVER_NOT_PRESENT)
        {
            jRet = XTV_BOOKING_STATUS_BOOKING_SERVER_NOT_PRESENT;
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natIsEventBooked(NatEnv *env, jclass thisClass, jobject jObjDVBEventLocator, jint jEventStartTime)
    {
        jint                jBookingType    = 0                         ;
        XSTATUS             xstatus         = XSTATUS_ERROR             ;
        LOCATOR             loc             = {0}                       ;
        XTV_BOOKING_TYPE    booking_type    = XTV_BOOKING_TYPE_UNKNOWN  ;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjDVBEventLocator, &loc);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXTVEIMIsEventBooked(&loc, (ULONG)jEventStartTime, &booking_type);
            if(xstatus == XSTATUS_OK)
            {
                jBookingType = booking_type;
            }
        }

        return jBookingType;
    }

NATEXPORT jbyteArray NATCALL NATXTVSI_natQueryFECM(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator)
    {
        XSTATUS     xstatus                             = XSTATUS_ERROR     ;
        LOCATOR     loc                                 = {0}               ;
        jbyteArray  jFecm                               = 0;
        USHORT      length                                  = CASM_MAX_PURCHASE_BUNDLE_SIZE ;

        /* CQ 244346 - made fecm dynamic to avoid big variables on stack */
        UBYTE*              fecm                = NULL;

        fecm = (UBYTE*)APIMalloc((sizeof(UBYTE) * CASM_MAX_PURCHASE_BUNDLE_SIZE));

        if(fecm != NULL)
        {
            memset(fecm, 0, (sizeof(UBYTE) * CASM_MAX_PURCHASE_BUNDLE_SIZE));
            xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);

            if(xstatus == XSTATUS_OK)
            {
                xstatus = ENGAPIXtvEimQueryFecm(&loc,fecm ,&length);
                if(xstatus == XSTATUS_OK)
                {
                    jFecm = JavaByteArrayFromCDataArray(env,fecm,length);
                }
            }

            APIFree(fecm);
        }

        return jFecm;
    }

NATEXPORT jint NATCALL NATXTVSI_natGetManualRecordFrequency(NatEnv *env, jclass thisClass, jobject jXTVEventLocator)
    {
        XSTATUS                 xstatus         = XSTATUS_ERROR;
        LOCATOR                 xtv_evt_loc     = {0};
        jint                    jRet            = JNI_ERROR;
        MANUAL_RECORD_FREQUENCY frequency       = MANUAL_RECORD_FREQUENCY_ONCE;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jXTVEventLocator, &xtv_evt_loc);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimGetManualRecordFrequency(&xtv_evt_loc, (XULONG *)&frequency);
            if(xstatus == XSTATUS_OK)
            {
                 jRet = frequency;
            }
        }

        return jRet;
    }

#ifdef FEATURE_XPUSH
NATEXPORT jboolean NATCALL NATXTVSI_natIsPushContentBlocked(NatEnv *env, jclass thisClass)
{
    jboolean is_purchase_blocked = FALSE;

    is_purchase_blocked = (jboolean)ENGAPIXtvPushIsPurchaseBlocked();
    return is_purchase_blocked;
}

NATEXPORT jbyte NATCALL NATXTVSI_natGetPushBlockedMessageID(NatEnv *env, jclass thisClass)
{
    jbyte blocked_message_id = 0;

    blocked_message_id = (jbyte)ENGAPIXtvPushGetBlockedMessageID();

    return blocked_message_id;
}

#endif

NATEXPORT void NATCALL NATXTVSI_natSetXTVEventNativeFinalizer(NatEnv *env, jobject jObjThisEvent)
    {
        STATUS             status         = ERROR;
        LOCATOR            locator        = {0};
#ifndef FEATURE_STANDARD_JNI
         uChaiSetFinalizeCallback (env, jObjThisEvent, XTVEventFinalizer);
    #endif

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjThisEvent, &locator);

        if ((OK == status) && (0 != locator.loc.xtv_prog_id))
        {
            ENGAPIXtvEimUpdateXTVEventHandleCount(locator.loc.xtv_prog_id);
        }
    }

NATEXPORT void NATCALL NATXTVSI_natXTVEventFinalizer(NatEnv *env, jobject jObjThisEvent)
{
    if(jObjThisEvent != (jobject)0)
    {
        XTVEventFinalizer(env,jObjThisEvent);
    }
}

#ifdef FEATURE_SYNC_AND_GO
NATEXPORT jint NATCALL NATXTVSI_natGetSideloadInfoList(NatEnv *env, jclass thisClass,
    jobject jXTVEventLocator, jobjectArray jsideloadInfoArrayObj)
{
    XSTATUS  xstatus        = XSTATUS_ERROR;
    STATUS   status         = ERROR;
    LOCATOR  xtv_evt_loc    = {0};
    USHORT   no_of_locators = 0;
    UBYTE    array_length   = 0;
    USHORT   loop_index     = 0;
    LOCATOR  transcoded_event_locator[XCATALOG_MAX_TRANS_PROFILE_IDS] = {{0}};
    jobject  jlocator       = 0;
    JNI_SIDELOAD_INFO_OBJREF jni_sideload_info = NULLVAL;
    USHORT   transcode_state = 0;
    USHORT   transfer_state  = 0;

    if ( (env != NULL) && (jXTVEventLocator != 0) && (jsideloadInfoArrayObj != 0))
    {
        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jXTVEventLocator, &xtv_evt_loc);
        if (status == OK)
        {
            xstatus = ENGAPIGetXTVEventTranscodedLocators(&xtv_evt_loc, &no_of_locators,
                transcoded_event_locator);
            if (xstatus == XSTATUS_OK)
            {
                array_length = (UBYTE)NAT_GET_ARRAY_LEN(env, jsideloadInfoArrayObj);
                for (loop_index = 0; (loop_index < no_of_locators) && (loop_index < array_length); loop_index++)
                {
                    jni_sideload_info = (JNI_SIDELOAD_INFO_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jsideloadInfoArrayObj, loop_index));
                    if (jni_sideload_info != NULLVAL)
                    {
                        jlocator = NAT_GET_OBJECT(env, jni_sideload_info, evtLoc, "Lcom/nds/epg/appbase/Locator;");
                        status |= NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jlocator, &transcoded_event_locator[loop_index]);
                        ENGAPIXtvEimGetXTVEventSideloadState(&transcoded_event_locator[loop_index], TRANSCODE_STATE, &transcode_state);
                        ENGAPIXtvEimGetXTVEventSideloadState(&transcoded_event_locator[loop_index], TRANSFER_STATE, &transfer_state);
                        NAT_SET_INT(env, jni_sideload_info, transcodeState, transcode_state);
                        NAT_SET_INT(env, jni_sideload_info, transferState, transfer_state);
                    }
                }
            }
            else
            {
                status = ERROR;
            }
        }
    }
    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATXTVSI_natGetNoOfTranscodeEventLocators(NatEnv *env, jclass thisClass,
    jobject jXTVEventLocator)
{
    XSTATUS  xstatus           = XSTATUS_ERROR;
    STATUS   status            = ERROR;
    jint     jRet              = JNI_ERROR;
    USHORT   no_of_locators    = 0;
    LOCATOR  xtv_evt_loc       = {0};
    LOCATOR  transcoded_event_locator[XCATALOG_MAX_TRANS_PROFILE_IDS] = {{0}};

    if ( (env != NULL) &&
        (jXTVEventLocator != 0) )
    {
        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jXTVEventLocator, &xtv_evt_loc);
        if(status == OK)
        {
            xstatus = ENGAPIGetXTVEventTranscodedLocators(&xtv_evt_loc, &no_of_locators,
                transcoded_event_locator);

            if (xstatus == XSTATUS_OK)
            {
                jRet = no_of_locators;
            }
        }
    }
    return jRet;
}
#endif /* FEATURE_SYNC_AND_GO */

/********************************************************************/
/******         static functions                               ******/
/********************************************************************/
/* Java callback function for the XTV SI Event change */
static void
    NotifyJava_XTVEventStatusChanged(_in_ LOCATOR *event_loc, _in_ XULONG event_notification_type,
        _in_ XULONG event_property_id)
    {

        if ( XtvEventStatusMonitorCallbackMeth != NULLVAL )
        {

            CALL_VOID_METHOD_NPARAMS(gEnv, XtvEventStatusMonitorCallbackMeth, XtvEventStatusMonitorCallbackObj, 0, 3, (jint)event_notification_type,
            (jint)(event_loc->loc.xtv_prog_id), (jint)event_property_id);
        }
    }

static void
    NotifyJava_XTVEventRecordStatusChanged(_in_ LOCATOR *event_loc, _in_ XULONG notification_type,
        _in_ XULONG notification_reason)
    {

        if ( XtvEventRecordMonitorCallbackMeth != NULLVAL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, XtvEventRecordMonitorCallbackMeth, XtvEventRecordMonitorCallbackObj, 0, 3, (jint)(event_loc->loc.xtv_prog_id),
                (jint)notification_type, (jint)notification_reason);

        }
    }


/* Java callback function for the XTV RCM notification */
static void
    NotifyJava_XTVEventReminderStatusChanged(_in_ LOCATOR *event_loc, _in_ XULONG reminder_type)
    {

        if ( XtvEventReminderMonitorCallbackMeth != NULLVAL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, XtvEventReminderMonitorCallbackMeth, XtvEventReminderMonitorCallbackObj, 0, 2,(jint)(event_loc->loc.xtv_prog_id),
                (jint)reminder_type);
        }
    }

/* Java callback function for the XTV RCM notification */
static void
    NotifyJava_XTVEventConflictStatusChanged(_in_ XULONG notification_type, _in_ XULONG conflict_identifier,
        XULONG eventGroupType, XULONG prop)
    {

        if ( XtvEventConflictStatusMonitorCallbackMeth != NULLVAL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, XtvEventConflictStatusMonitorCallbackMeth, XtvEventConflictStatusMonitorCallbackObj, 0, 4, (jint)notification_type, (jint)eventGroupType,
                (jint)conflict_identifier, (jint)prop);
        }
    }

static XSTATUS
    PopulateJNIXTVEvent(NatEnv *env, LOCATOR *loc, JNI_XTV_EVENT_IMPL_OBJREF jni_xtv_event_impl) // to do check
    {
        jint evt_StratTime = 0;
        XSTATUS                     xstatus             = XSTATUS_ERROR ;
        BOOLEAN                     is_series_event     = FALSE         ;
        SCHEDULE_EVENT              sch_evt             = {{0}}         ;
        NDS_TIME                    nds_time            = {0}           ;
        XTV_EVENT_BOOKING_OPTION    booking_option      = {0}           ;
        GENRE_SCH_GRID_EVENT        *general_grid       = NULL          ;
#ifdef FEATURE_NVOD
        NVOD_TIME_SHIFT_EVENT       *nvod_ts_grid       = NULL          ;
#endif /* FEATURE_NVOD */
        UBYTE                       si_data             = 0             ;
        UBYTE                       si_content          = 0             ;
        UBYTE                       si_flags            = 0             ;
        XULONG                      event_resolution_type   = 0;
        USHORT                      pseudo_ch = 0;
        XUSHORT                     evt_service_type    = 0;
        BOOLEAN                     is_catch_up_available = FALSE;
#ifdef FEATURE_XTV_TWO_STEP_INIT
        BOOLEAN                     is_ca_compatible    = FALSE         ;
#endif/* FEATURE_XTV_TWO_STEP_INIT */
        SERVICE_TYPE dvb_service_type = SRVC_TYPE_NDS_ALL_TYPES;
        LOCATOR svc_loc = {0};
        LOCATOR scheduler_locator = {0};
        UBYTE price[EPGE_MAX_PRICE_STRING_LENGTH] = {0};
        USHORT len = 0;
        ULONG price_val = 0;
        ULONG episode_number = 0;
        ULONG season_number = 0;

        ENGAPIXtvEimGetXTVEventServicePseudoChNumber(loc, &pseudo_ch);

        xstatus = ENGAPIXtvEimGetXTVEventSchedulerEventInfo(loc, &sch_evt);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimGetXTVEventBookingInfo(loc, &booking_option);
        }

        if(xstatus == XSTATUS_OK)
        {
            if(loc->loc_type == LOCATOR_TYPE_XTV_EVENT)
            {
                general_grid = &(sch_evt.evt_grid_item);

                nds_time.mjd    = general_grid->event_start_day;
                nds_time.mutc   = general_grid->event_start_time;
                if(jni_xtv_event_impl != NULLVAL)
                {
                    NATSI_SerialiseGenericEventCategoryImplObj(env,
                    NAT_GET_OBJECT(env, jni_xtv_event_impl, evtCategory, "Lcom/nds/core/epg/si/event/DVBEventCategoryImpl;"),
                                                     &(general_grid->event_genre));


                    evt_StratTime = NAT_GET_INT(env, jni_xtv_event_impl, evtStratTime);

                    APINdsTimeToAnsiTimeType(&nds_time, (ULONG*)&evt_StratTime);
                    NAT_SET_INT(env, jni_xtv_event_impl, evtStratTime, evt_StratTime);

                    /*jni_xtv_event_impl->evtRating      = general_grid->event_rating;
                    jni_xtv_event_impl->evtDuration  = general_grid->event_duration;*/
                    NAT_SET_INT(env, jni_xtv_event_impl, evtRating, general_grid->event_rating);
                    NAT_SET_INT(env, jni_xtv_event_impl, evtDuration, general_grid->event_duration);

                }
                si_data = general_grid->event_content;
            }
#ifdef FEATURE_NVOD
            else if(loc->loc_type == LOCATOR_TYPE_DVB_REF_EVENT)
            {
                nvod_ts_grid = &(sch_evt.nvod_ts_grid_item);
            }
#endif /* FEATURE_NVOD */
            ENGAPIDvbEimGetEventContent(&si_data, &si_content);
            ENGAPIDvbEimGetEventSIFlags(&si_data, &si_flags);

            NAT_SET_INT(env, jni_xtv_event_impl, evtUserNibble, si_data);   /*CQ175957*/
            NAT_SET_INT(env, jni_xtv_event_impl, evtContent, si_content);
            NAT_SET_INT(env, jni_xtv_event_impl, evtPPVFlag, ((jint)si_flags) & CONTENT_BIT_PPV_FLAG);
            NAT_SET_INT(env, jni_xtv_event_impl, evtFECMFlag,((jint)si_flags) & CONTENT_BIT_FECM_EXISTS_FLAG);
            NAT_SET_INT(env, jni_xtv_event_impl, evtMultiLangFlag, ((jint)si_flags) & CONTENT_BIT_MULTI_LANGUAGE);
            NAT_SET_INT(env, jni_xtv_event_impl, evtSvcChannelNumber, pseudo_ch);

            NAT_SET_LONG_FROM_CINT(env, jni_xtv_event_impl,evtBookingPriority, booking_option.event_booking_priority) ;
            NAT_SET_LONG_FROM_CINT(env, jni_xtv_event_impl,finalExpirationDate,booking_option.event_final_expiray_date);
            NAT_SET_LONG_FROM_CINT(env, jni_xtv_event_impl,expirationDate, booking_option.event_expiray_date);

            NAT_SET_INT(env, jni_xtv_event_impl, evtBookingTime, booking_option.event_booking_time);
            NAT_SET_INT(env, jni_xtv_event_impl, evtBookingType,booking_option.event_booking_type);

            ENGAPIXtvEimIsSeriesEvent(loc, &is_series_event);

            NAT_SET_INT(env, jni_xtv_event_impl, isSeriesEvent, is_series_event ? JNI_TRUE : JNI_FALSE);
            ENGAPIXtvEimGetXTVEventResolutionType(loc, &event_resolution_type);
            NAT_SET_INT(env, jni_xtv_event_impl, eventResolutionType, (jint)event_resolution_type);

            NAT_SET_INT(env, jni_xtv_event_impl, offerType, (jint)booking_option.offer_type);

            ENGAPIXTVGetEventServiceType(loc,&evt_service_type);

            NAT_SET_INT(env, jni_xtv_event_impl, evtServiceType,(jint)evt_service_type);
            NAT_SET_INT(env, jni_xtv_event_impl, evtUTCOffset, (jint)booking_option.event_utc_booking_offset);

            ENGAPIXTVEIMGetSeasonAndEpisodeNumber(loc,&season_number,&episode_number);
            NAT_SET_INT(env, jni_xtv_event_impl, seasonNumber, (jint)season_number);
            NAT_SET_INT(env, jni_xtv_event_impl, episodeNumber,(jint)episode_number);

            /* Serialize the service locator */
            svc_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
            ENGAPIXtvEimGetXTVEventSchedulerEventLocator(loc, &scheduler_locator);
            svc_loc.loc.srv_ref.service_id = scheduler_locator.loc.evt_ref.service_id;
            svc_loc.loc.srv_ref.transport_stream_id = scheduler_locator.loc.evt_ref.transport_stream_id;
            svc_loc.loc.srv_ref.original_network_id = scheduler_locator.loc.evt_ref.original_network_id;
            NATLOCATOR_SerialiseLocatorFromEngineLocator(env,
            NAT_GET_OBJECT(env, jni_xtv_event_impl, serviceLocator, "Lcom/nds/core/epg/si/service/DVBServiceLocatorImpl;"),
                                             &(svc_loc));

            NAT_SET_INT(env, jni_xtv_event_impl, contentSourcetype, CONTENT_SOURCE_TYPE_RECORDED_EVENT);
#ifdef FEATURE_XTV_TWO_STEP_INIT
            ENGAPIXtvEimIsCACompatible(loc, &is_ca_compatible);
            NAT_SET_BOOLEAN(env, jni_xtv_event_impl, isCACompatible, is_ca_compatible);
#endif/* FEATURE_XTV_TWO_STEP_INIT */

            /* Query the service type and update it in the object member */
            ENGAPIXTVGetEventDVBServiceType(loc, &dvb_service_type);
            NAT_SET_INT(env, jni_xtv_event_impl, dvbServiceType,
                (jint)dvb_service_type);
            is_catch_up_available = ENGAPIXTVEimIsCatchUpAvailable(loc);
            NAT_SET_INT(env, jni_xtv_event_impl, evtCatchupFlag,(jint)is_catch_up_available);
            ENGAPIXtvEimGetXTVEventPrice(loc, price, &len);
            if (len > 0)
            {
                APPBASE_Atoi(price, &price_val);
                NAT_SET_INT(env, jni_xtv_event_impl, price, price_val);
            }
       }

        return xstatus;
    }

NATEXPORT void NATCALL NATXTVSI_natGetRestartEventInfo(NatEnv *env, jclass thisClass,
    jobject jObjEvtLocator,jobject jRestartInfo)
{

    STATUS status = ERROR;
    LOCATOR loc = {0};
    BOOLEAN is_restartable = FALSE;
    JNI_RESTART_EVENT_INFO_REF jni_restart_serv_info = 0;

    if ((jObjEvtLocator != 0) && (jRestartInfo != 0))
    {
        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjEvtLocator, &loc);
        if (status == OK)
        {
            is_restartable = ENGAPIXTVEimIsRestartable(&loc);

            jni_restart_serv_info = (JNI_RESTART_EVENT_INFO_REF) NAT_GET_OBJREF(env, jRestartInfo);
            if (jni_restart_serv_info != NULL)
            {
                NAT_SET_INT(env, jni_restart_serv_info, isSupported,(jint)is_restartable);
            }
        }
    }
}

/* */
static XSTATUS
    DeSerialiseXTVEventFilterImplObj(NatEnv *env, jobject jObjXTVEventFilterImpl,
        XTV_EVENT_FILTER *xtv_event_filter)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        JNI_XTV_EVENT_FILTER_IMPL_OBJREF jni_xtv_event_filter_impl = NULLVAL;
        GENERIC_EVENT_CATEGORY evt_category = {0};
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
        LOCATOR loc = {0};
        ULONG upid = 0;
        jobject jTempLoc = 0;
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
        jintArray jTempArray = 0;
        jobject dvb_service_filter = 0;
        jint *jEPGInfoMaskData = NULL;
        USHORT length = EPGE_MAX_EPG_BIT_INFO_LENGTH;
        USHORT counter = 0;
#ifdef FEATURE_FOLDER_SUPPORT
        JNI_FOLDER_CONTENT_REF jni_folder = NULLVAL;
        jobject folderObj = 0;
#endif
        jobject groupNameDvbstr = 0;
        DVB_STRING  group_name_dvb_str = {{0}};
        USHORT group_name_length = 0;

        jni_xtv_event_filter_impl = (JNI_XTV_EVENT_FILTER_IMPL_OBJREF)NAT_GET_OBJREF(env, jObjXTVEventFilterImpl);

        if (jni_xtv_event_filter_impl != NULLVAL)
        {
            jTempArray = NAT_GET_OBJECT(env, jni_xtv_event_filter_impl, epgInfoMask, "[I");
            if (jTempArray != 0)
            {
                jEPGInfoMaskData = (jint*)NAT_GET_INTARRAY_ELEMENTS(env, jTempArray);
            }
            if (jEPGInfoMaskData != NULL)
            {
                if ((length = NAT_GET_ARRAY_LEN(env,NAT_GET_OBJECT(env, jni_xtv_event_filter_impl, epgInfoMask, "[I"))) > EPGE_MAX_EPG_BIT_INFO_LENGTH)
                {
                    length = EPGE_MAX_EPG_BIT_INFO_LENGTH;
                }
                memset(xtv_event_filter->epg_info_mask, 0, sizeof(ULONG)*(EPGE_MAX_EPG_BIT_INFO_LENGTH + 1));

                for (counter = 0; counter<length; counter++)
                {
                    xtv_event_filter->epg_info_mask[counter] = (ULONG)jEPGInfoMaskData[counter];
                }
            }

        xtv_event_filter->is_epginfo_mask_negated                 = NAT_GET_INT(env, jni_xtv_event_filter_impl, negateEpgInfoMask);
        xtv_event_filter->xtv_evt_filter_xfilter_type            = NAT_GET_INT(env, jni_xtv_event_filter_impl, xtvFilterType);
        xtv_event_filter->xtv_evt_filter_xsort_type              = NAT_GET_INT(env, jni_xtv_event_filter_impl, sortType);
        xtv_event_filter->xtv_evt_filter_mask                    = NAT_GET_INT(env, jni_xtv_event_filter_impl, filterMaskId);
        xtv_event_filter->xtv_evt_filter_max_events             = NAT_GET_INT(env, jni_xtv_event_filter_impl, numberOfEvents);
        xtv_event_filter->xtv_evt_filter_conflict_type           = NAT_GET_INT(env, jni_xtv_event_filter_impl, conflictType);
        xtv_event_filter->xtv_evt_filter_signup_id               = NAT_GET_INT(env, jni_xtv_event_filter_impl, signUpId);
        xtv_event_filter->xtv_evt_filter_collection_type_mask    = NAT_GET_INT(env, jni_xtv_event_filter_impl, collectionTypeMask);
        xtv_event_filter->viewed_flag                            = NAT_GET_INT(env, jni_xtv_event_filter_impl, viewedFlag);
        xtv_event_filter->xtv_evt_filter_start_time              =  NAT_GET_INT(env, jni_xtv_event_filter_impl, startTime);
        xtv_event_filter->xtv_evt_filter_duration_window         =  NAT_GET_INT(env, jni_xtv_event_filter_impl, duration);

#ifdef FEATURE_FOLDER_SUPPORT
        folderObj = NAT_GET_OBJECT(env,jni_xtv_event_filter_impl,folder,"Lcom/nds/core/epg/content/management/FolderImpl;");

        if (folderObj != 0)
        {
            jni_folder = (JNI_FOLDER_CONTENT_REF)NAT_GET_OBJREF(env, folderObj);
            if (jni_folder != NULLVAL)
            {
                xtv_event_filter->folder_id = NAT_GET_INT(env, jni_folder,tagId);
            }
        }
        else
#endif
        {
            xtv_event_filter->folder_id = XTAG_TAG_HANDLE_ILLEGAL;
        }
        xtv_event_filter->xtv_evt_filter_record_status_mask = (XUSHORT)NAT_GET_INT(env, jni_xtv_event_filter_impl, recordStatusMask);
        xtv_event_filter->xtv_evt_filter_include_curr_loc         = NAT_GET_INT(env, jni_xtv_event_filter_impl, includeCurrentLocator);
        xtv_event_filter->xtv_evt_filter_list_order = NAT_GET_INT(env, jni_xtv_event_filter_impl, order);
        xtv_event_filter->xtv_evt_filter_event_query_type_mask = NAT_GET_INT(env, jni_xtv_event_filter_impl, eventQueryTypeMask);

        if (NAT_GET_INT(env, jni_xtv_event_filter_impl, negateEventCategory))
            xtv_event_filter->is_category_negated = TRUE;
        else
            xtv_event_filter->is_category_negated = FALSE;

        NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                                NAT_GET_OBJECT(env, jni_xtv_event_filter_impl, siLocator, "Lcom/nds/epg/appbase/Locator;"),
                                &(xtv_event_filter->xtv_evt_filter_locator));

        NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                        NAT_GET_OBJECT(env, jni_xtv_event_filter_impl, xtvLocator, "Lcom/nds/epg/appbase/Locator;"),
                        &(xtv_event_filter->xtv_evt_filter_xtv_locator));

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
        jTempLoc = NAT_GET_OBJECT(env, jni_xtv_event_filter_impl, locator, "Lcom/nds/epg/appbase/Locator;");
        if (jTempLoc != 0)
        {
            xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                            jTempLoc,
                            &loc);
            if (XSTATUS_OK == xstatus)
            {
                if (((xtv_event_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_UCRID_MASK) == XTV_EVENT_FILTER_UCRID_MASK) &&
                    (loc.loc_type == LOCATOR_TYPE_LINK_EVENT))
                {
                    if (OK == APPBASE_GetUPIDFromCU(loc.content_identifier, &upid))
                    {
                        xtv_event_filter->xtv_evt_filter_UCRID = (XULONG) upid;
                        xtv_event_filter->xtv_evt_filter_check_UCRID_Expiry = FALSE;
                    }
                 }
            }
        }
        else
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
        {
            xtv_event_filter->xtv_evt_filter_UCRID = (XULONG) NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_xtv_event_filter_impl, UCRID));
            xtv_event_filter->xtv_evt_filter_check_UCRID_Expiry = NAT_GET_INT(env, jni_xtv_event_filter_impl, checkUCRIDExpiry);
        }

        xstatus = NATSI_DeSerialiseGenericEventCategoryImplObj(env,
                                    NAT_GET_OBJECT(env, jni_xtv_event_filter_impl, eventCategory, "Lcom/nds/epg/si/event/GenericEventCategory;"),
                                    &evt_category);
        if (xstatus == OK)
        {
            xtv_event_filter->xtv_evt_filter_genre_type = evt_category.EventCategory;
            xtv_event_filter->xtv_evt_filter_genre_mask = evt_category.EventCategoryMask;
        }

        /* Deserialise the DVB service filter */
        dvb_service_filter = NAT_GET_OBJECT(env, jni_xtv_event_filter_impl,
            serviceFilter, "Lcom/nds/core/epg/si/service/DVBServiceFilterImpl;");
        if (dvb_service_filter != 0)
        {
            NATSI_DeSerialiseDVBServiceFilterImplObj(env,
                dvb_service_filter, &(xtv_event_filter->dvb_service_filter));
        }

        if ((xtv_event_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_SERIES_EVENT_MASK) == XTV_EVENT_FILTER_SERIES_EVENT_MASK)
        {
            groupNameDvbstr = NAT_GET_OBJECT(env, jni_xtv_event_filter_impl,
                collectionNameDvbStr, "Lcom/nds/core/epg/appbase/DVBStringImpl;");

            xstatus = NATDVBSTRINGUTIL_DeSerialiseDVBStringObjToEngineDVBString(env, groupNameDvbstr, &group_name_dvb_str);

            if (xstatus == OK)
            {
                if ((OK == APIStrLen(group_name_dvb_str.dvb_string, &group_name_length)) && (group_name_length > 1))
                {
                    xtv_event_filter->xtv_evt_filter_collection_name = (UBYTE*)APIMalloc((sizeof(UBYTE) * (group_name_length + 1)));
                    if (xtv_event_filter->xtv_evt_filter_collection_name != NULL)
                    {
                        memset(xtv_event_filter->xtv_evt_filter_collection_name, 0, (sizeof(UBYTE) * (group_name_length + 1)));
                        memcpy(xtv_event_filter->xtv_evt_filter_collection_name, group_name_dvb_str.dvb_string, (group_name_length + 1));
                    }
                }
            }
        }

        xstatus = XSTATUS_OK;
    }

    if (jTempArray != 0)
    {
        NAT_RELEASE_INTARRAY_ELEMENTS(env, jTempArray, jEPGInfoMaskData);
    }
    return xstatus;
}

static XSTATUS
    CreateXTVEventListCache(NatEnv *env, jobject jObjXTVEventFilter, XTV_EVENT_LIST *xtv_evt_list)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR         ;
        XTV_EVENT_FILTER    xtv_evt_filter      = {0}                   ;

        xstatus = DeSerialiseXTVEventFilterImplObj(env, jObjXTVEventFilter, &xtv_evt_filter);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimGetEventList(&xtv_evt_filter, xtv_evt_list);
        }

        if (xtv_evt_filter.xtv_evt_filter_collection_name != NULL)
        {
            APIFree(xtv_evt_filter.xtv_evt_filter_collection_name);
            xtv_evt_filter.xtv_evt_filter_collection_name = NULL;
        }

        return xstatus;
    }

static XSTATUS
    DestoryXTVEventListCache(NatEnv *env, jobject jObjEventFilter)
    {
        XSTATUS                 xstatus             = XSTATUS_ERROR         ;
        XTV_EVENT_FILTER        xtv_evt_filter      = {0}                   ;

        xstatus = DeSerialiseXTVEventFilterImplObj(env, jObjEventFilter, &xtv_evt_filter);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimDestoryEventList(&xtv_evt_filter);
        }

        return xstatus;
    }

static XSTATUS
    PopulateJavaXTVEventLocatorObjArray(NatEnv *env, jobjectArray jObjArrayXTVEventList, jint jStartIdx,
        jint jNumXTVEvent,  XTV_EVENT_LIST *xtv_evt_list)
    {
        XSTATUS                     xstatus             = XSTATUS_ERROR ;
        USHORT                      idx             = 0             ;
        LOCATOR                     loc                 = {0}           ;
        jobject eventlist_element = 0;

        if(jObjArrayXTVEventList != 0)
        {
            if(jObjArrayXTVEventList != 0)
            {
                xstatus = XSTATUS_OK;
            }

            for(idx = 0; idx < jNumXTVEvent; idx++)
            {
                            eventlist_element = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayXTVEventList, idx);
                            if(eventlist_element != 0)
                            {
                                loc.loc.xtv_prog_id = xtv_evt_list->xtv_event_id_list[idx];

                                loc.loc_type = LOCATOR_TYPE_XTV_EVENT;

                                xstatus |= NATLOCATOR_SerialiseLocatorFromEngineLocator(env, eventlist_element, &loc);
                            }
                            else
                            {
                                break;
                            }
            }
        }

        return xstatus;
    }

static XSTATUS
    DeSerialiseEventBookingOption(NatEnv *env, jobject jObjBookingOption,
        XTV_EVENT_BOOKING_OPTION *xtv_evt_booking_option)
    {
        XSTATUS                             xstatus                     = XSTATUS_ERROR ;
        JNI_BOOKING_OPTION_IMPL_OBJREF jni_booking_option_impl  = NULLVAL           ;
        jobject ppv_data = 0;
        jobject aux_ppv_data = 0;
        jobject manual_record_title = 0;
#ifdef FEATURE_FOLDER_SUPPORT
        jobject folderObj = 0;
        JNI_FOLDER_CONTENT_REF jni_folder = NULLVAL;
#endif
        jni_booking_option_impl = (JNI_BOOKING_OPTION_IMPL_OBJREF) NAT_GET_OBJREF(env, jObjBookingOption);

        if(jni_booking_option_impl != NULL)
        {
            xstatus = XSTATUS_OK;
            ppv_data = NAT_GET_OBJECT(env, jni_booking_option_impl, ppvData, "Lcom/nds/core/epg/videoguard/PurchaseImpl;");
            if(ppv_data != 0)
            {
                xstatus = NATPURCHASE_DeSerializePurchase(env, ppv_data,
                                (PURCHASE_INFO*)(&(xtv_evt_booking_option->event_ppv_data)));
            }

            /* Fetch the auxiliary purchase data */
            aux_ppv_data = NAT_GET_OBJECT(env, jni_booking_option_impl, auxPpvData, "Lcom/nds/core/epg/videoguard/PurchaseAuxiliaryDataImpl;");
            if (aux_ppv_data != 0)
            {
                xstatus |= NATPURCHASE_DeSerializePurchaseAuxiliaryData(env, aux_ppv_data,
                                 (PURCHASE_AUXILIARY_DATA*)(&(xtv_evt_booking_option->event_ppv_data.ppv_aux_data)));
            }

            if(ppv_data == 0)
            {
                /* CQ 620622 */
                /* Since this is a NON PPV Event, nvram_slot_number should be initialised to the default value */
                /* If this is not done, the default value will be passed as 0, which will be interpreted by PSCLite as a valid ppv_slot */
                xtv_evt_booking_option->event_ppv_data.nvram_slot_number = NVRAM_ILLEGAL_SLOT_NUMBER;
            }

#ifdef FEATURE_FOLDER_SUPPORT
            folderObj = NAT_GET_OBJECT(env,jni_booking_option_impl,folder,"Lcom/nds/core/epg/content/management/FolderImpl;");
            if (folderObj != 0)
            {
                jni_folder = (JNI_FOLDER_CONTENT_REF)NAT_GET_OBJREF(env, folderObj);
                if (jni_folder != NULLVAL)
                {
                xtv_evt_booking_option->folder_id =
                NAT_GET_INT(env, (JNI_FOLDER_CONTENT_REF)NAT_GET_OBJREF(env, folderObj), tagId);
                }
            }
            else
#endif
            {
                xtv_evt_booking_option->folder_id = XTAG_TAG_HANDLE_ILLEGAL;
            }
        }

        if(xstatus == XSTATUS_OK)
        {
            xtv_evt_booking_option->event_booking_priority =
                (XULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_booking_option_impl, bookingPriority));
            xtv_evt_booking_option->event_final_expiray_date =
                (XULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_booking_option_impl, finalExpirationDate));
            xtv_evt_booking_option->manual_record_option.manual_record_start_time =
                (XULONG)NAT_GET_INT(env, jni_booking_option_impl, recordStartTime);
            xtv_evt_booking_option->manual_record_option.manual_record_duration =
                (XULONG)NAT_GET_INT(env, jni_booking_option_impl, recordDuration);
            xtv_evt_booking_option->event_disk_partition_type   =
                (XUSHORT)NAT_GET_INT(env, jni_booking_option_impl, diskPartionType);
            xtv_evt_booking_option->event_disk_store_type       =
                (XUSHORT)NAT_GET_INT(env, jni_booking_option_impl, diskStoreType);
            xtv_evt_booking_option->event_booking_type          =
                (XUSHORT)NAT_GET_INT(env, jni_booking_option_impl, bookingType);
            xtv_evt_booking_option->copy_property               =
                        (XUSHORT)NAT_GET_INT(env, jni_booking_option_impl, copyToDevice);
            xtv_evt_booking_option->progressive_playback        =
                (XBOOL)NAT_GET_INT(env, jni_booking_option_impl, isPlaybackAllowed);
            xtv_evt_booking_option->manual_record_option.manual_record_frequency =
                (XUSHORT)NAT_GET_INT(env, jni_booking_option_impl, manualRecordFrequency);
            xtv_evt_booking_option->manual_record_option.manual_record_end_time =
                (XULONG)NAT_GET_INT(env, jni_booking_option_impl, manualRecordEndTime);
            xtv_evt_booking_option->manual_record_option.number_of_recordings_on_disk =
                (XUSHORT)NAT_GET_INT(env, jni_booking_option_impl, numberOfRecordingsOnDisk);
            xtv_evt_booking_option->auto_delete = (XBOOL)NAT_GET_INT(env, jni_booking_option_impl, autoDeleteAllowed);
            xtv_evt_booking_option->offer_type =
                (XULONG)NAT_GET_INT(env, jni_booking_option_impl, offerType);
            xtv_evt_booking_option->target_type =
                (XULONG)NAT_GET_INT(env, jni_booking_option_impl, targetType);

            manual_record_title = NAT_GET_OBJECT(env,jni_booking_option_impl, manualRecordTitle, "Ljava/lang/String;");
            if(manual_record_title!= 0)
            {
                JavaStringToDVBCUBYTEArray(env, manual_record_title,
                    (XUCHAR *)xtv_evt_booking_option->manual_record_option.manual_record_title,
                    EPGE_NV_MAX_EVENT_NAME_SIZE, ENGAPIXTVEIMGetDefaultVODAssetEncodingType());
            }
            xtv_evt_booking_option->manual_record_option.manual_record_select_days =
                                                (XUCHAR)(NAT_GET_INT(env,jni_booking_option_impl,manualRecordSelectDays));
            /*xtv_evt_booking_option->event_start_extension       =
                jni_booking_option_impl->jStartExtensionDuration;
            xtv_evt_booking_option->event_end_extension         =
                jni_booking_option_impl->jEndExtensionDuration;*/
        }

        return xstatus;
    }

/* PDL Changes */
NATEXPORT jint NATCALL NATXTVSI_natBookIPEvent(NatEnv *env,
                                    jclass thisClass,
                                    jobject jObjIPEventToBeBooked,
                                    jobject jObjBookingOption,
                                    jobject jObjXTVEventLocator)
{
    jint                            jRet                    = JNI_ERROR     ;
    XSTATUS                     xstatus                 = XSTATUS_ERROR ;
    LOCATOR                     loc                     = {0}           ;
    IP_EVENT                    ip_event            = {0}           ;
    XTV_EVENT_BOOKING_OPTION    xtv_booking_option  = {0}           ;
    XTV_BOOKING_STATUS          booking_state       = 0;

    xstatus = DeSerialiseIPEventImplObj(env, jObjIPEventToBeBooked, &ip_event);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = DeSerialiseEventBookingOption(env, jObjBookingOption, &xtv_booking_option);
    }

    if (xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXTVEimBookIPEvent(&ip_event, &xtv_booking_option, &loc, &booking_state);
    }

    if(xstatus == XSTATUS_OK)
    {
        xstatus = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jObjXTVEventLocator, &loc);
    }

    if(xstatus == XSTATUS_OK)
    {
        jRet = JNI_OK;
    }
    else
    {
        if(booking_state == XTV_BOOKING_STATUS_SYSTEM_TIME_NOT_AVAILABLE)
        {
            jRet = XTV_BOOKING_STATUS_SYSTEM_TIME_NOT_AVAILABLE;
        }
        else if(booking_state == XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT)
        {
            jRet = XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT;
        }
    }

    return jRet;
}

/* PDL Event  API*/
NATEXPORT jint NATCALL NATXTVSI_natIntializePDLEvent(NatEnv *env, jclass thisClass, jobject jObjPDLEventImpl)
    {
        jint                jRet                = JNI_ERROR         ;
        XSTATUS             xstatus             = XSTATUS_ERROR     ;
        LOCATOR             loc                 = {0}               ;

        JNI_PDL_EVENT_IMPL_OBJREF     jni_pdl_event_impl = NULLVAL      ;

        jni_pdl_event_impl = (JNI_PDL_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jObjPDLEventImpl);

        if(jni_pdl_event_impl != NULLVAL)
        {
            xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                                                                   NAT_GET_OBJECT(env, jni_pdl_event_impl, evtLoc, "Lcom/nds/core/epg/xtvsi/XTVEventLocatorImpl;"),
                                                                   &loc);

        }

        if(xstatus == XSTATUS_OK)
        {
            xstatus = PopulateJNIPDLEvent(env, &loc, jObjPDLEventImpl);
        }

        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

static XSTATUS
    PopulateJNIPDLEvent(NatEnv *env, LOCATOR *loc, jobject jObjPDLEventImpl)
    {
        XSTATUS             xstatus                 = XSTATUS_ERROR;
        JNI_XTV_EVENT_IMPL  jni_xtv_event_impl  = {0};
        PDL_EVENT_INFO      pdl_info            = {0};
        JNI_PDL_EVENT_IMPL_OBJREF jni_pdl_event_impl    = NULLVAL;
        jstring             jtempContentURL     = 0;
        jlong               jTempLong ={0};

        jni_pdl_event_impl = (JNI_PDL_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jObjPDLEventImpl);

        if(loc != NULL && jni_pdl_event_impl != NULL)
        {
            jni_xtv_event_impl.evtCategory = NAT_GET_OBJECT(env, jni_pdl_event_impl, evtCategory, "Lcom/nds/core/epg/si/event/DVBEventCategoryImpl;");

#ifdef FEATURE_PPVR_SUPPORT
            xstatus = PopulateJNIXTVEventObj(env, loc, &jni_xtv_event_impl);
#else
            xstatus = PopulateJNIXTVEvent(env, loc, &jni_xtv_event_impl);
#endif
            if(xstatus == XSTATUS_OK)
            {
                xstatus = ENGAPIXtvEimGetPDLEventInfo(loc, &pdl_info);
            }
        }

        if(xstatus == XSTATUS_OK)
        {
            NAT_SET_LONG(env, jni_pdl_event_impl, evtBookingPriority, jni_xtv_event_impl.evtBookingPriority);
            NAT_SET_LONG(env, jni_pdl_event_impl, finalExpirationDate, jni_xtv_event_impl.finalExpirationDate);
            NAT_SET_INT(env, jni_pdl_event_impl, expirationDate, jni_xtv_event_impl.expirationDate);
            NAT_SET_INT(env, jni_pdl_event_impl, evtRating, jni_xtv_event_impl.evtRating);
            NAT_SET_INT(env, jni_pdl_event_impl, evtContent, jni_xtv_event_impl.evtContent);
            NAT_SET_INT(env, jni_pdl_event_impl, evtStratTime, jni_xtv_event_impl.evtStratTime);
            NAT_SET_INT(env, jni_pdl_event_impl, evtBookingTime, jni_xtv_event_impl.evtBookingTime);
            NAT_SET_INT(env, jni_pdl_event_impl, evtDuration, jni_xtv_event_impl.evtDuration);
            NAT_SET_INT(env, jni_pdl_event_impl, evtUserNibble, jni_xtv_event_impl.evtUserNibble);
            /* Record start time & duration. */
            NAT_SET_INT(env, jni_pdl_event_impl, recordStartTime, jni_xtv_event_impl.recordStartTime);
            NAT_SET_INT(env, jni_pdl_event_impl, evtType, jni_xtv_event_impl.evtType);
            NAT_SET_INT(env, jni_pdl_event_impl, evtPPVFlag, jni_xtv_event_impl.evtPPVFlag);
            NAT_SET_INT(env, jni_pdl_event_impl, evtFECMFlag, jni_xtv_event_impl.evtFECMFlag);
            NAT_SET_INT(env, jni_pdl_event_impl, evtBookingType, jni_xtv_event_impl.evtBookingType);
            NAT_SET_INT(env, jni_pdl_event_impl, isSeriesEvent, jni_xtv_event_impl.isSeriesEvent);
            NAT_SET_INT(env, jni_pdl_event_impl, eventResolutionType, jni_xtv_event_impl.eventResolutionType);
            NAT_SET_INT(env, jni_pdl_event_impl, seasonNumber, jni_xtv_event_impl.seasonNumber);
            NAT_SET_INT(env, jni_pdl_event_impl, episodeNumber, jni_xtv_event_impl.episodeNumber);

            NAT_SET_INT(env, jni_pdl_event_impl, evtUTCOffset, jni_xtv_event_impl.evtUTCOffset);
            NAT_SET_INT(env, jni_pdl_event_impl, offerType, jni_xtv_event_impl.offerType);
#ifdef FEATURE_XTV_TWO_STEP_INIT
            NAT_SET_BOOLEAN(env, jni_pdl_event_impl, isCACompatible, jni_xtv_event_impl.isCACompatible);
#endif /* FEATURE_XTV_TWO_STEP_INIT */
            NAT_SET_INT(env, jni_pdl_event_impl, progressivePlaybackOption, pdl_info.progressive_playback_option);
            NAT_SET_INT(env, jni_pdl_event_impl, contentType, (jint)pdl_info.content_type);

            jtempContentURL                             = JavaStringFromCByteArray(env, pdl_info.url);
            jni_pdl_event_impl = (JNI_PDL_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jObjPDLEventImpl);
            if (jni_pdl_event_impl != NULL)
            {
                        NAT_SET_OBJECT( env, jni_pdl_event_impl, contentURL,"Ljava/lang/String;", jtempContentURL);
                        NAT_SET_LONG_VAL(jTempLong,0,pdl_info.event_catchup_starttime);
                        NAT_SET_LONG(env, jni_pdl_event_impl, evtCatchupStartTime, jTempLong);
                        NAT_SET_INT(env, jni_pdl_event_impl, contentSourcetype, CONTENT_SOURCE_TYPE_DOWNLOADED_EVENT);
            }
          }

          return xstatus;
    }

static XSTATUS
    DeSerialiseIPEventImplObj(NatEnv*        env,
                                  jobject        jIPEventImpl,
                                  IP_EVENT* ip_event)
    {
        XSTATUS             xstatus                 = XSTATUS_ERROR ;
        USHORT              encoding = 0;
        JNI_IP_EVENT_IMPL_OBJREF jni_ip_event_impl  = NULLVAL;// to do see how
        GENERIC_EVENT_CATEGORY evt_category = {0};
#ifdef FEATURE_GLOBAL_SEARCH
        jobject jParentLocObj = 0;
#endif
        jni_ip_event_impl = (JNI_IP_EVENT_IMPL_OBJREF)NAT_GET_OBJREF(env, jIPEventImpl);

        if(jni_ip_event_impl != NULL && ip_event != NULL)
        {
            ip_event->event_content             = (UBYTE)NAT_GET_INT(env, jni_ip_event_impl, evtContent);
            ip_event->event_duration            = (XULONG) NAT_GET_INT(env, jni_ip_event_impl, evtDuration);
            ip_event->event_rating          = (UBYTE)NAT_GET_INT(env, jni_ip_event_impl, evtRating);
            ip_event->event_content_type        = (UBYTE)NAT_GET_INT(env, jni_ip_event_impl, evtContentType);
            ip_event->event_estimated_size  = (ULONG)NAT_GET_INT(env, jni_ip_event_impl, evtEstimatedSize);
            ip_event->event_expected_size       = (ULONG)NAT_GET_INT(env, jni_ip_event_impl, evtDiskExpectedSize);
            ip_event->is_series                 = (BOOLEAN)NAT_GET_INT(env, jni_ip_event_impl, evtIsSeries);
            ip_event->group_program_id      = (XULONG)NAT_GET_INT(env, jni_ip_event_impl, groupProgID);
            ip_event->asset_resolution_type     = (USHORT)NAT_GET_INT(env, jni_ip_event_impl, eventResolutionType);
            ip_event->series_id             = (ULONG)NAT_GET_INT(env, jni_ip_event_impl, seriesID);
            ip_event->catchup_evt_start_time    = (XULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env,jni_ip_event_impl,catchupEventStartTime));
            ip_event->event_classification_id = (ULONG)NAT_GET_INT(env, jni_ip_event_impl, evtClassificationID);

            NATSI_DeSerialiseGenericEventCategoryImplObj(env,
                            NAT_GET_OBJECT(env, jni_ip_event_impl, evtCategory, "Lcom/nds/epg/si/event/EventCategory;"),
                            &evt_category);

            NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                                NAT_GET_OBJECT(env, jni_ip_event_impl, evtLoc, "Lcom/nds/core/epg/si/event/IPEventLocatorImpl;"), &ip_event->evt_loc);

            ip_event->event_category  = (UBYTE)evt_category.EventCategory;
            encoding = ENGAPIXTVEIMGetDefaultVODAssetEncodingType();
            JavaStringToDVBCUBYTEArray(env,
                                     NAT_GET_OBJECT(env,jni_ip_event_impl, evtName, "Ljava/lang/String;"),
                                      ip_event->event_name,
                                      EPGE_NV_MAX_EVENT_NAME_SIZE, encoding);
            JavaStringToDVBCUBYTEArray(env,
                                NAT_GET_OBJECT(env,jni_ip_event_impl, offerTitle, "Ljava/lang/String;"),
                                ip_event->offer_title,
                                EPGE_NV_MAX_EVENT_NAME_SIZE, encoding);

            JavaStringToDVBCUBYTEArray(env,
                                      NAT_GET_OBJECT(env,jni_ip_event_impl, evtDescription, "Ljava/lang/String;"),
                                      ip_event->event_synopsis,
                                      SYNOPSIS_MAX_SIZE, encoding);
            JavaStringToDVBCUBYTEArray(env,
                                      NAT_GET_OBJECT(env,jni_ip_event_impl, evtUrl, "Ljava/lang/String;"),
                                      ip_event->url,
                                      EPGE_MAX_CONTENT_URL_LEN, encoding);

            JavaStringToDVBCUBYTEArray(env,
                                      NAT_GET_OBJECT(env,jni_ip_event_impl, oecmURL, "Ljava/lang/String;"),
                                      ip_event->oecm_url,
                                      EPGE_MAX_CONTENT_URL_LEN, encoding);

            JavaStringToDVBCUBYTEArray(env,
                          NAT_GET_OBJECT(env,jni_ip_event_impl,extEventInfo, "Ljava/lang/String;"),
                          ip_event->ext_event_info,
                          EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN, encoding);

#ifdef FEATURE_GLOBAL_SEARCH
            jParentLocObj = NAT_GET_OBJECT(env,jni_ip_event_impl, parentLoc, "Lcom/nds/core/epg/appbase/LocatorImpl;");
            if (jParentLocObj)
            {
                NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jParentLocObj,
                                                             &(ip_event->parent_loc));
            }
#endif
            /* Latish - Scrambled changes */

            if(NAT_GET_OBJECT(env, jni_ip_event_impl, assetID, "[B") != 0)
            {
                JavaByteArrayToCUBYTEArray(env,
                                              NAT_GET_OBJECT(env, jni_ip_event_impl, assetID, "[B"),
                                              ip_event->asset_id,
                                              EPGE_MAX_ASSET_ID_LENGTH);

                    ip_event->asset_id_len = NAT_GET_ARRAY_LEN(env,NAT_GET_OBJECT(env, jni_ip_event_impl, assetID, "[B"));
            }
            if(NAT_GET_OBJECT(env, jni_ip_event_impl, fECM, "[B") != 0)
            {
                JavaByteArrayToCUBYTEArray(env,
                                             NAT_GET_OBJECT(env, jni_ip_event_impl, fECM, "[B"),
                                              ip_event->fecm,
                                              EPGE_MAX_FECM_LENGTH);

                ip_event->fecm_len = NAT_GET_ARRAY_LEN(env, NAT_GET_OBJECT(env, jni_ip_event_impl, fECM, "[B"));
            }
            /* Latish - Scrambled changes - END */
            if (EPGE_MAX_EPG_BIT_INFO_LENGTH > 0)
            {
                if(NAT_GET_OBJECT(env, jni_ip_event_impl, eventPrivateData, "[B") != 0)
                {
                    JavaByteArrayToCUBYTEArray(env,
                                             NAT_GET_OBJECT(env, jni_ip_event_impl, eventPrivateData, "[B"),
                                              ip_event->epg_info_data,
                                              EPGE_MAX_EPG_BIT_INFO_LENGTH);
                }
            }

             xstatus = OK;
        }
#ifdef MEDIA_URI_STORAGE_IN_DISK
        memset(&media_uri, 0, EPGE_MAX_THUMBNAIL_URL_LEN);
        JavaStringToDVBCUBYTEArray(env, NAT_GET_OBJECT(env,jni_ip_event_impl, thumbnailURL, "Ljava/lang/String;"),
                                   media_uri, EPGE_MAX_THUMBNAIL_URL_LEN, encoding);
        ip_event->media_info.num_of_media_objects = NUMBER_OF_MEDIA_OBJECTS;
        ip_event->media_info.media_data[0].media_uri = media_uri;
#endif

        return xstatus;
    }

static XSTATUS
    DeSerialiseGroupContentObj(NatEnv*         env,
                                  jobject        jGroupContent,
                                  GROUP_CONTENT *group_content)
{
    XSTATUS xstatus = XSTATUS_ERROR ;

    JNI_GROUP_CONTENT_REF jni_group_content = NULLVAL;

    jni_group_content = (JNI_GROUP_CONTENT_REF)NAT_GET_OBJREF(env, jGroupContent);

    if (jni_group_content != NULL && group_content != NULL)
    {
        JavaStringToDVBCUBYTEArray(env,
                                 NAT_GET_OBJECT(env, jni_group_content, title, "Ljava/lang/String;"),
                                  group_content->title,
                                  EPGE_NV_MAX_EVENT_NAME_SIZE, ENGAPIXTVEIMGetDefaultVODAssetEncodingType());
        JavaStringToDVBCUBYTEArray(env,
                         NAT_GET_OBJECT(env, jni_group_content, offerTitle, "Ljava/lang/String;"),
                          group_content->offer_title,
                          EPGE_NV_MAX_EVENT_NAME_SIZE, ENGAPIXTVEIMGetDefaultVODAssetEncodingType());
        if (OK == NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                    NAT_GET_OBJECT(env, jni_group_content, loc, "Lcom/nds/core/epg/appbase/LocatorImpl;"),
                    &group_content->loc))
        {
            xstatus = XSTATUS_OK;
        }
    }
    return xstatus;
}

NATEXPORT jint NATCALL NATXTVSI_natGetContentStatus(NatEnv *env, jclass thisClass, jobject jXTVEventLocator)
    {
        jint                    retVal          = JNI_ERROR;
        XSTATUS             xstatus             = XSTATUS_ERROR;
        LOCATOR             loc                 = {0};
        XCONTENT_STATUS content_status  = OK;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jXTVEventLocator, &loc);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimGetXTVEventContentStatus(&loc, &content_status);

            if(xstatus == XSTATUS_OK)
            {
                retVal = (jint)content_status;
            }
        }

        return retVal;

    }

NATEXPORT jint NATCALL NATXTVSI_natGetDownloadStatus(NatEnv *env, jclass thisClass, jobject jXTVEventLocator)
{
    jint                        retVal          = JNI_ERROR;
    XSTATUS                     xstatus         = XSTATUS_ERROR;
    LOCATOR                     loc             = {0};
    XDOWNLOAD_BOOKING_STATUS    download_status = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;

    xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jXTVEventLocator, &loc);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvEimGetPDLEventDownloadStatus(&loc, &download_status);

        if(xstatus == XSTATUS_OK)
        {
            retVal = (jint)download_status;
        }
    }

    return retVal;
}

NATEXPORT jint NATCALL NATXTVSI_natGetBytesTransferred(NatEnv *env, jclass thisClass, jobject jXTVEventLocator)
{
    jint    retVal              = JNI_ERROR;
    XSTATUS xstatus             = XSTATUS_ERROR;
    LOCATOR loc                 = {0};
    ULONG   bytes_transferred   = 0;

    xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jXTVEventLocator, &loc);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvEimGetPDLEventBytesTransferred(&loc, &bytes_transferred);

        if(xstatus == XSTATUS_OK)
        {
            retVal = (jint)bytes_transferred;
        }
    }

    return retVal;
}

NATEXPORT jint NATCALL NATXTVSI_natGetTransferRate(NatEnv *env, jclass thisClass, jobject jXTVEventLocator)
{
    jint    retVal              = JNI_ERROR;
    XSTATUS xstatus             = XSTATUS_ERROR;
    LOCATOR loc                 = {0};
    ULONG   transfer_rate    = 0;

    xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jXTVEventLocator, &loc);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvEimGetPDLEventTransferRate(&loc, &transfer_rate);

        if(xstatus == XSTATUS_OK)
        {
            retVal = (jint)transfer_rate;
        }
    }

    return retVal;
}

NATEXPORT jboolean NATCALL NATXTVSI_natIsDownloadEvent(NatEnv *env, jclass thisClass, jobject jXTVEventLocator)
    {
        jboolean        retVal      = JNI_FALSE;
        XSTATUS     xstatus         = XSTATUS_ERROR;
        LOCATOR     loc             = {0};
        BOOLEAN     is_download = FALSE;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jXTVEventLocator, &loc);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimIsDownloadEvent(&loc, &is_download);

            if(xstatus == OK)
            {
                retVal = (jboolean)is_download;
            }
        }

        return retVal;
    }

NATEXPORT jint NATCALL NATXTVSI_natIsUserRecordingScheduled(NatEnv *env, jclass thisClass, jint duration)
    {
        jint        retVal      = JNI_ERROR;
        XSTATUS         xstatus     = XSTATUS_ERROR;
        BOOLEAN         is_scheduled = JNI_FALSE;

        xstatus = ENGAPIXtvEimIsUserRecordingScheduled((ULONG)duration, &is_scheduled);
        if(xstatus == XSTATUS_OK )
        {
            retVal = (jboolean)is_scheduled;
        }

        return retVal;
    }



/* PDL Changes - END */

 /*
  * Below Function will set the purchase History in the NVARM for DSAT and PDL
  * For VOD it will set only if when application will call the
  * addEventBooking with booking option book for History.
  */
NATEXPORT jint NATCALL NATXTVSI_natSetPPVHistoryInfo(NatEnv *env, jclass thisClass, jint jLocType,
    jobject jContentObj, jobject jObjPurchaseObj, jint jOfferType)
    {
        jint            jRet            = JNI_ERROR;
        XSTATUS         xstatus         = XSTATUS_ERROR;
        IP_EVENT        ip_event        = {0};
        GROUP_CONTENT   group_content   = {{0},};
        PURCHASE_INFO   purchase_data   = {0};
        UBYTE           content_type    = 0;
        LOCATOR         *loc            = NULL;
        UBYTE           *title          = NULL;
        USHORT          catalog_id      = 0;
    if (jLocType == LOCATOR_TYPE_IP_EVENT)
    {
        xstatus = DeSerialiseIPEventImplObj(env, jContentObj, &ip_event);
        loc = &ip_event.evt_loc;
#ifdef FEATURE_OFFER_TITLE_IN_PURCHASE_HISTORY
        title = ip_event.offer_title;           /* ULive02384178 Offer title needs to be set in Purchase history if the feature is defined. */
#else
        title = ip_event.event_name;
#endif
        catalog_id = ip_event.evt_loc.loc.ip_evt_loc.catalogue_id;

#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))
        content_type = PPV_HISTORY_CONTENT_TYPE_VOD;
#else
        if (E_XPURCHASED_OFFER_TYPE_BUYTOOWN ==jOfferType)
        {
            /*ULive02381414-‘Buy to own assets’ needs to be added part of purchase history.*/
            content_type = PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN;
        }
        else
        {
            content_type = PPV_HISTORY_CONTENT_TYPE_PPV;
        }
#endif
    }
    else if (jLocType == LOCATOR_TYPE_GROUP_CONTENT)
    {
        xstatus = DeSerialiseGroupContentObj(env, jContentObj, &group_content);

        loc = &group_content.loc;
#ifdef FEATURE_OFFER_TITLE_IN_PURCHASE_HISTORY
        title = group_content.offer_title;          /* ULive02384178 Offer title needs to be set in Purchase history if the feature is defined. */
#else
        title = group_content.title;
#endif
        if (E_XPURCHASED_OFFER_TYPE_BUYTOOWN == jOfferType)
        {
            /*ULive02381414-‘Buy to own assets’ needs to be added part of purchase history.*/
            content_type = PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN;
        }
        else if (E_XPURCHASED_OFFER_TYPE_ISU == jOfferType)
        {
            /*ULive02381414-‘ISU group assets’ needs to be added part of purchase history.*/
            content_type = PPV_HISTORY_CONTENT_TYPE_GROUP_ISU;
        }
        else
        {
            content_type = PPV_HISTORY_CONTENT_TYPE_GROUP;
        }
    }

    if (xstatus == XSTATUS_OK)
    {
        xstatus = NATPURCHASE_DeSerializePurchase(env, jObjPurchaseObj, &purchase_data);
    }

    if (xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXTVEIMSetPurchaseHistoryInfo(&purchase_data,
                                            title,
                                            content_type,
                                            loc,
                                            catalog_id);
    }
    if(xstatus == XSTATUS_OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

#if ((defined FEATURE_EPGE_UPNP_DEVICE_SETTINGS) || (defined FEATURE_MR_DVR_SERVER))
NATEXPORT jboolean NATCALL NATXTVSI_natIsPlayingRemotely(NatEnv *env, jclass thisClass,
        jobject jXTVEventLocator)
{
    jboolean jRet = JNI_FALSE;
    STATUS status = ERROR;
    BOOLEAN is_playing = FALSE;
    LOCATOR xtv_loc = {0};

    if (jXTVEventLocator)
    {
        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jXTVEventLocator, &xtv_loc);

        if (status == OK)
        {
            is_playing = ENGAPIXTVEIMIsPlayingRemotely(&xtv_loc);
        }
    }

    if (is_playing == TRUE)
    {
        jRet = JNI_TRUE;
    }

    return jRet;
}
#endif /* #if ((defined FEATURE_EPGE_UPNP_DEVICE_SETTINGS) || (defined FEATURE_MR_DVR_SERVER)) */

NATEXPORT jboolean NATCALL NATXTVSI_natIsContentAvailable(NatEnv *env, jclass thisClass,
    _in_ jobject jXTVEventLocator)
{
    jboolean jRet = JNI_TRUE;
#ifdef FEATURE_HDD_EXTENDER_SUPPORT
    STATUS status = ERROR;
    BOOLEAN is_available = FALSE;
    LOCATOR xtv_loc = {0};

    if (jXTVEventLocator)
    {
        if ((NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jXTVEventLocator, &xtv_loc)) == OK)
        {
            is_available = ENGAPIXtvEimIsContentAvailable(&xtv_loc);
        }
    }

        jRet = (is_available == TRUE) ? JNI_TRUE : JNI_FALSE ;
#endif
    return jRet;
}

/*
ULive00674160
this function is to set BookingInformation (Booking Type, Reason Code, Record Status and Viewed Status)
*/
NATEXPORT jint NATCALL NATXTVSI_natGetBookingInformation(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator, jobject jBookingInformation)
{
    jint jRet = JNI_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR  xtv_event_locator = {0};

    XTV_EVENT_STATUS_INFO   event_status_info   = {0};

    xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &xtv_event_locator);

    if (xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvEimGetXTVEventStatusInfo(&xtv_event_locator, &event_status_info);

        if (xstatus == XSTATUS_OK)
        {
           xstatus = SerialiseBookingInformation(env, jBookingInformation, &event_status_info);
        }
    }

    if (xstatus == XSTATUS_OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

static XSTATUS SerialiseBookingInformation(NatEnv *env, _out_ jobject jObjBookingInformation,
                                                                _in_ XTV_EVENT_STATUS_INFO* event_status_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    JNI_BOOKING_INFORMATION_OBJREF jni_booking_information = NULL;
    jni_booking_information = (JNI_BOOKING_INFORMATION_OBJREF)NAT_GET_OBJREF(env, jObjBookingInformation);

    if(jni_booking_information != NULLVAL)
    {

    NAT_SET_INT(env, jni_booking_information, evtBookingType, event_status_info->xtv_event_booking_type);
    NAT_SET_INT(env, jni_booking_information, evtReasonCode, event_status_info->xtv_event_record_status_reason);
    NAT_SET_INT(env, jni_booking_information, evtRecordStatus, event_status_info->xtv_event_record_status);
    NAT_SET_BOOLEAN(env, jni_booking_information, evtViewedStatus, event_status_info->xtv_event_viewed_status);


        xstatus = XSTATUS_OK;
    }

    return xstatus;
}

static XSTATUS DeSerialiseHistoryInfoFilterImplObj(NatEnv *env, jobject jObjHistoryInfoFilterImpl,
        HISTORY_INFO_FILTER *history_info_filter)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    JNI_HISTORY_INFO_FILTER_IMPL *jni_history_info_filter_impl = NULL;

    jni_history_info_filter_impl = (JNI_HISTORY_INFO_FILTER_IMPL *)GET_OBJPTR(env,
                                                        jObjHistoryInfoFilterImpl);
    if(jni_history_info_filter_impl != NULL)
    {
        history_info_filter->filter_content_type_mask = (int)jni_history_info_filter_impl->jContentTypeMask;
        history_info_filter->filter_view_type = (int)jni_history_info_filter_impl->jViewType;
        history_info_filter->max_record_count = (int)jni_history_info_filter_impl->jMaxRecordCount;
        history_info_filter->filter_entitlement_type = NAT_GET_INT(env, jni_history_info_filter_impl, entitlementType);
        history_info_filter->expiration_status = (int)jni_history_info_filter_impl->jexpirationStatus;
        xstatus = XSTATUS_OK;
    }
    return xstatus;
}

/*Serialise PPV History Info from NVRAM*/
static STATUS
    SerialisePPVHistoryInfo(NatEnv *env, jobjectArray jObjArrayHistoryInfoList, HISTORY_INFO *history_info, int idx)
    {
        XSTATUS  xstatus                   = XSTATUS_ERROR;
        jobject jHistoryInfoObj = 0;
         JNI_HISTORY_INFO_OBJREF jniHistoryInfo = NULLVAL;
        DVB_STRING  dvb_str = {{0}};
        jbyteArray jtempExPurchaseData = 0;
        jstring jtempEventName = 0;
        jstring jtempParsedEventName;
        jstring jtempPrice = 0;
        jstring jLocalEventName = 0;
        jstring jLocalParsedEventName = 0;
#if (defined FEATURE_ENABLE_SUBSCRIPTION_HISTORY || defined FEATURE_ENABLE_GROUP_HISTORY)
        jstring jLocalContentIdentifier = 0;
        jstring jtempContentIdentifier = 0;
#endif

        jHistoryInfoObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayHistoryInfoList, idx);
        if ((jHistoryInfoObj!= 0) && (env != NULL))
        {
                jniHistoryInfo = (JNI_HISTORY_INFO_OBJREF)NAT_GET_OBJREF(env, jHistoryInfoObj);
            if(jniHistoryInfo != NULLVAL)
            {
                jtempExPurchaseData = JavaByteArrayFromCDataArray(env,
                                                (UBYTE *)history_info->ex_purchase_data,
                                                 EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE);
                jHistoryInfoObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayHistoryInfoList, idx);
                jniHistoryInfo = (JNI_HISTORY_INFO_OBJREF)NAT_GET_OBJREF(env, jHistoryInfoObj);
                NAT_SET_OBJECT(env, jniHistoryInfo, exPurchaseData, "[B", jtempExPurchaseData);

                memcpy(&(dvb_str.dvb_string), history_info->event_name, EPGE_NV_MAX_EVENT_NAME_SIZE+1);

                dvb_str.dvb_charset= determineUnicodePageEx(dvb_str.dvb_string);

                dvb_str.dvb_string[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = '\0';

                NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env,NAT_GET_OBJECT(env, jniHistoryInfo, eventNameWithDVBEncoding, "Lcom/nds/epg/appbase/DVBString;"),&dvb_str);

                jtempEventName           = JavaStringFromCByteArray(env, \
                                                        history_info->event_name);
                jLocalEventName = NAT_SET_PERSIST_OBJECT(env, jtempEventName);

                memcpy(&(dvb_str.dvb_string), history_info->parsed_event_name, EPGE_NV_MAX_EVENT_NAME_SIZE+1);

                dvb_str.dvb_charset= determineUnicodePageEx(dvb_str.dvb_string);

                dvb_str.dvb_string[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = '\0';

                NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env,NAT_GET_OBJECT(env, jniHistoryInfo,parsedEventNameWithDVBEncoding,"Lcom/nds/epg/appbase/DVBString;"),&dvb_str);

                jtempParsedEventName           = JavaStringFromCByteArray(env, \
                                                        history_info->parsed_event_name);
                jLocalParsedEventName = NAT_SET_PERSIST_OBJECT(env, jtempParsedEventName);

                jtempPrice               = JavaStringFromCByteArray(env, \
                                                          history_info->price_array);

#if (defined FEATURE_ENABLE_SUBSCRIPTION_HISTORY || defined FEATURE_ENABLE_GROUP_HISTORY)
                jtempContentIdentifier  = JavaStringFromCByteArray(env,
                                                 history_info->unified_content_identifier);
                jLocalContentIdentifier = NAT_SET_PERSIST_OBJECT(env, jtempContentIdentifier);
#endif

                jHistoryInfoObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayHistoryInfoList, idx);
                jniHistoryInfo = (JNI_HISTORY_INFO_OBJREF)NAT_GET_OBJREF(env, jHistoryInfoObj);
                NAT_SET_OBJECT(env, jniHistoryInfo, eventName, "Ljava/lang/String;", jtempEventName);
                NAT_SET_OBJECT(env,jniHistoryInfo,parsedEventName,"Ljava/lang/String;", jtempParsedEventName);
                NAT_SET_OBJECT(env, jniHistoryInfo, price, "Ljava/lang/String;", jtempPrice);

#if (defined FEATURE_ENABLE_SUBSCRIPTION_HISTORY || defined FEATURE_ENABLE_GROUP_HISTORY)
                NAT_SET_OBJECT(env, jniHistoryInfo, contentIdentifier, "Ljava/lang/String;", jLocalContentIdentifier);
#endif

                NAT_SET_LONG_FROM_CINT(env, jniHistoryInfo,expirationDate, (jint)(history_info->expiration_date));
                NAT_SET_LONG_FROM_CINT(env, jniHistoryInfo,purchaseDate,(jint)(history_info->purchase_date));


                NAT_SET_INT(env, jniHistoryInfo, programeID, (jint)(history_info->programme_id));
                NAT_SET_INT(env, jniHistoryInfo, catalogID, (jint)(history_info->catalog_id));
                NAT_SET_INT(env, jniHistoryInfo, contentType, (jint)(history_info->content_type));
                NAT_SET_INT(env, jniHistoryInfo, viewed, (jint)(history_info->viewed));
                NAT_SET_INT(env, jniHistoryInfo, slotNumber, (jint)(history_info->slot_number));

                NAT_CLEAR_PERSIST_OBJECT(env, jLocalEventName);
                NAT_CLEAR_PERSIST_OBJECT(env, jLocalParsedEventName);
#if (defined FEATURE_ENABLE_SUBSCRIPTION_HISTORY || defined FEATURE_ENABLE_GROUP_HISTORY)
                NAT_CLEAR_PERSIST_OBJECT(env, jLocalContentIdentifier);
#endif

                xstatus                              = XSTATUS_OK;
            }
        }
        return xstatus;
    }

/*Create PPV History Info List Cache*/
static XSTATUS
    CreateHistoryInfoListCache(NatEnv *env, jobject jObjHistoryInfoFilter,
                               PPV_HISTORY_INFO_LIST *ppv_history_info_list,
                               ULONG sort_type)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR ;
        HISTORY_INFO_FILTER history_info_filter = {0};

        xstatus = DeSerialiseHistoryInfoFilterImplObj(env, jObjHistoryInfoFilter,
                                                      &history_info_filter);
        if(xstatus == XSTATUS_OK)
        {
            history_info_filter.filter_sort_type = sort_type;
            xstatus = ENGAPIXTVEIMGetHistoryInfoList(&history_info_filter,
                                               ppv_history_info_list);
        }
        return xstatus;
    }

/* PPV History Info List creation*/
NATEXPORT jint NATCALL NATXTVSI_natCreateHistoryInfoListCache(NatEnv *env, jclass thisClass, jobject jObjHistoryInfoFilter,
                                           jint jSortType)
    {
        jint                    jRet                    = JNI_ERROR         ;
        XSTATUS                 xstatus                 = XSTATUS_ERROR     ;
        PPV_HISTORY_INFO_LIST   ppv_history_info_list   = {0}               ;

        xstatus = CreateHistoryInfoListCache(env, jObjHistoryInfoFilter,
                                             &ppv_history_info_list,(ULONG)jSortType);
        if(xstatus == XSTATUS_OK)
        {
            jRet = ppv_history_info_list.ppv_history_info_list_size;
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATXTVSI_natGetHistoryInfoList(NatEnv *env, jclass thisClass, jobject jObjHistoryInfoFilter,
                                   jint jSortType,jobjectArray jObjArrayHistoryInfoList,
                                   jint jStartIdx, jint jNumHistoryInfo)
    {
        jint                  jRet                  = JNI_ERROR     ;
        USHORT                idx                   = 0             ;
        XSTATUS               xstatus               = XSTATUS_ERROR ;
        HISTORY_INFO          history_info          = {{0}}           ;
        PPV_HISTORY_INFO_LIST ppv_history_info_list = {0}           ;

        xstatus = CreateHistoryInfoListCache(env, jObjHistoryInfoFilter,
                                             &ppv_history_info_list,(ULONG)jSortType);

        if((xstatus == XSTATUS_OK)&&(jObjArrayHistoryInfoList != 0))
        {
            for(idx = 0; ((idx < jNumHistoryInfo)
                          &&(NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayHistoryInfoList, idx) != 0)); idx++)
            {
                history_info = ppv_history_info_list.history_info_list[idx];

                xstatus = SerialisePPVHistoryInfo(env, jObjArrayHistoryInfoList,
                                                 &history_info, idx);
                if(xstatus != XSTATUS_OK)
                {
                    break;
                }
            }
        }

        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }
    /*Distory History Info List Cache*/
NATEXPORT jint NATCALL NATXTVSI_natDestoryHistoryInfoListCache(NatEnv *env, jclass thisClass, jobject jObjHistoryInfoFilter, jint jSortType)
    {
        XSTATUS                 xstatus             = XSTATUS_ERROR ;
        HISTORY_INFO_FILTER     history_info_filter = {0}           ;
        jint                  jRet                  = JNI_ERROR     ;


        xstatus = DeSerialiseHistoryInfoFilterImplObj(env, jObjHistoryInfoFilter,
                                                           &history_info_filter);
        if(xstatus == XSTATUS_OK)
        {
            history_info_filter.filter_sort_type = (ULONG)jSortType;
            xstatus = ENGAPIXTVEIMDestoryHistoryInfoList(&history_info_filter);
        }
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }
NATEXPORT jboolean NATCALL NATXTVSI_natIsValidXTVProgramID(NatEnv *env, jclass thisClass, jint jProgramID)
    {
        jboolean    ret              = FALSE;
        XSTATUS     xstatus          = XSTATUS_ERROR ;

        xstatus = ENGAPIXTVEIMIsValidXTVProgramID((ULONG)jProgramID);
        if(xstatus == XSTATUS_OK)
        {
            ret = TRUE;
        }
        return (jboolean)ret;
    }
/*END PPV HISTORY INFO*/

static XSTATUS
        SerialiseXTVCollectionInfoObj(NatEnv *env, _out_ jobject jObjXTVEventCategoryImpl, _in_ XTV_COLLECTION_INFO *xtv_collection_info)
        {
            XSTATUS                 xstatus                         = XSTATUS_ERROR;
            JNI_XTV_COLLECTION_INFO_OBJREF jni_xtv_collection_info  = NULLVAL;
            USHORT length = 0;
            DVB_STRING  collection_name_dvb_str = {{0}};

            jni_xtv_collection_info = (JNI_XTV_COLLECTION_INFO_OBJREF) NAT_GET_OBJREF(env, jObjXTVEventCategoryImpl);

            if(jni_xtv_collection_info != NULL)
            {
                NAT_SET_INT(env, jni_xtv_collection_info, signupId, xtv_collection_info->signup_id);

                NAT_SET_LONG_FROM_CINT(env, jni_xtv_collection_info, startExtension, xtv_collection_info->start_extension);
                NAT_SET_LONG_FROM_CINT(env, jni_xtv_collection_info, endExtension, xtv_collection_info->end_extension);
                NAT_SET_LONG_FROM_CINT(env, jni_xtv_collection_info, expirationDate, xtv_collection_info->expiration_date);
                NAT_SET_INT(env, jni_xtv_collection_info, seriesId, xtv_collection_info->series_id);
                NAT_SET_INT(env, jni_xtv_collection_info, maxRecordedSeriesEvents, xtv_collection_info->max_recorded_series_events);
                NAT_SET_INT(env, jni_xtv_collection_info, diskStoringType,  xtv_collection_info->disk_storing_type);
                NAT_SET_INT(env, jni_xtv_collection_info, collectionType, xtv_collection_info->collection_type);
                NAT_SET_INT(env, jni_xtv_collection_info, numOfRecordedEvents, xtv_collection_info->number_of_push_recordings);
                NAT_SET_INT(env, jni_xtv_collection_info, maxParentalRating, xtv_collection_info->max_parental_rating);
                NAT_SET_INT(env, jni_xtv_collection_info, collectionQueryType, xtv_collection_info->collection_query_type);

                if ((COLLECTION_QUERY_TYPE_SERIES_NAME == xtv_collection_info->collection_query_type) && (xtv_collection_info->group_name!= NULL) &&
                    (APIStrLen(xtv_collection_info->group_name ,&length) == OK) && (length > 1))
                {
                    APIStrCpy(collection_name_dvb_str.dvb_string,  xtv_collection_info->group_name);
                    collection_name_dvb_str.dvb_charset= determineUnicodePageEx((collection_name_dvb_str.dvb_string));
                    xstatus = NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env, NAT_GET_OBJECT(env,
                                                                                jni_xtv_collection_info,
                                                                                collectionNameDvbStr,
                                                                                "Lcom/nds/core/epg/appbase/DVBStringImpl;"),
                                                                                &collection_name_dvb_str);
                }else
                {
                    xstatus = XSTATUS_OK;
                }
            }

            return xstatus;
        }

static XSTATUS FillSecondaryPropsIntoXTVCollectionInfoObj(NatEnv *env,
                _out_ jobject jObjXTVCollectionInfo, _in_ XTV_COLLECTION_INFO *xtv_collection_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    JNI_XTV_COLLECTION_INFO_OBJREF jni_xtv_collection_info  = NULLVAL;
    LOCATOR service_locator = {0};
    jobject jServiceLocator = 0;

    jni_xtv_collection_info = (JNI_XTV_COLLECTION_INFO_OBJREF)NAT_GET_OBJREF(env, jObjXTVCollectionInfo);

    if(jni_xtv_collection_info != NULLVAL)
    {
        NAT_SET_INT(env, jni_xtv_collection_info, recordStartTime, xtv_collection_info->start_time);
        NAT_SET_INT(env, jni_xtv_collection_info, recordDuration, xtv_collection_info->duration);

        service_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        service_locator.loc.srv_ref = xtv_collection_info->service;
        jServiceLocator = NAT_GET_OBJECT(env, jni_xtv_collection_info, serviceLocator, "Lcom/nds/epg/si/service/ServiceLocator;");
        if (OK == NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jServiceLocator, &service_locator))
        {
            xstatus = XSTATUS_OK;
        }
    }

    return xstatus;
}

static XSTATUS
    DeSerialiseXTVCollectionInfoObj(NatEnv *env, _in_ jobject jObjXTVEventCategoryImpl, _out_ XTV_COLLECTION_INFO *xtv_collection_info)
    {
        XSTATUS                 xstatus                     = XSTATUS_ERROR;
        JNI_XTV_COLLECTION_INFO_OBJREF jni_xtv_collection_info  = NULLVAL;
        jobject jObjServiceLocator = 0;
        LOCATOR service_locator = {0};
        jni_xtv_collection_info = (JNI_XTV_COLLECTION_INFO_OBJREF)NAT_GET_OBJREF(env, jObjXTVEventCategoryImpl);

        if(jni_xtv_collection_info != NULLVAL)
        {
            xtv_collection_info->collection_type = NAT_GET_INT(env, jni_xtv_collection_info, collectionType);
            xtv_collection_info->signup_id = NAT_GET_INT(env, jni_xtv_collection_info, signupId);
            xtv_collection_info->series_id = NAT_GET_INT(env, jni_xtv_collection_info, seriesId);
            xtv_collection_info->start_time = NAT_GET_INT(env, jni_xtv_collection_info, recordStartTime);
            xtv_collection_info->duration = NAT_GET_INT(env, jni_xtv_collection_info, recordDuration);

            jObjServiceLocator = NAT_GET_OBJECT(env, jni_xtv_collection_info, serviceLocator, "Lcom/nds/epg/si/service/ServiceLocator;");
            if (OK == NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &service_locator))
            {
                xtv_collection_info->service = service_locator.loc.srv_ref;
            }

            xstatus = XSTATUS_OK;
        }

        return xstatus;
    }


static void
    XTVEventFinalizer( NatEnv *env, jobject jObj )
    {
        LOCATOR             loc             = {0};
        STATUS              status          = ERROR;

        if (jObj != 0)
        {
            status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObj, &loc);

            if (status == OK)
            {
                ENGAPIXtvEimXTVEventFinalizer(loc.loc.xtv_prog_id);
            }
            else
            {
                /* error */
            }
        }
        else
        {
            /* error */
        }
    }

/* Function to modify the event name */
NATEXPORT jint NATCALL NATXTVSI_natSetEventName(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator, jstring jEventName)
    {
        jint            jRet                            = JNI_ERROR     ;
        XSTATUS         xstatus                         = XSTATUS_ERROR ;
        LOCATOR         loc                             = {0}           ;
        UBYTE           event_name[MW_MAX_EVENT_NAME + PREFIX_AND_TER_LEN]  = {0};

        JavaStringToDVBCUBYTEArray(env, jEventName, event_name, MW_MAX_EVENT_NAME,
            ENGAPIXTVEIMGetDefaultVODAssetEncodingType());

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimSetEventName(&loc, (XSTRING)event_name);

            if(xstatus == XSTATUS_OK)
            {
                jRet = JNI_OK;
            }
        }
        return jRet;
    }

#ifdef FEATURE_HEADEND_PURCHASE_HISTORY
NATEXPORT jint NATCALL NATXTVSI_natRequestHistory(NatEnv *env, jclass thisClass,
                                jobject jObjHistoryInfoFilter, jobject jObjhandle)
{
    STATUS status = ERROR;
    jint jRet = JNI_ERROR;
    ULONG handle = 0; /* invalid handler */
    JNI_INTEGER *jni_handle = NULL;
    HEP_HISTORY_INFO_FILTER hep_history_info_filter = {{0}};

    status = DeSerialiseHEPHistoryInfoFilterObj(env, jObjHistoryInfoFilter, &hep_history_info_filter);
    if (OK == status)
    {
        status = ENGAPIHepHistoryRequestPurchaseHistory(&hep_history_info_filter, &handle);
        if (OK == status)
        {
            jni_handle = (JNI_INTEGER *)GET_OBJPTR(env, jObjhandle);
            if (NULL != jni_handle)
            {
                jni_handle->jValue = handle;
                jRet = JNI_OK;
            }
        }
    }

    return jRet;
}

static STATUS DeSerialiseHEPHistoryInfoFilterObj(void *env,
         jobject jObjHEPHistoryInfoFilter, HEP_HISTORY_INFO_FILTER *hep_history_info_filter)
{
    STATUS status = ERROR;
    JNI_HEP_HISTORY_INFO_FILTER *jni_hep_history_info_filter   = NULL;

    jni_hep_history_info_filter = (JNI_HEP_HISTORY_INFO_FILTER *)GET_OBJPTR(env, jObjHEPHistoryInfoFilter);
    if (jni_hep_history_info_filter != NULL)
    {
        status = DeSerialiseHistoryInfoFilterImplObj(env, jni_hep_history_info_filter->historyInfoFilterObj, &(hep_history_info_filter->history_info_filter));

        JavaStringToDVBCUBYTEArray(env, jni_hep_history_info_filter->jURI,
                                  hep_history_info_filter->uri,
                                  HISTORY_QUERY_URI_LEN, CHARSET_ANSI);

        hep_history_info_filter->history_type = jni_hep_history_info_filter->jHistoryType;

    }

    return status;
}

NATEXPORT void NATCALL NATXTVSI_natSetPurchaseHistoryCallback(NatEnv *env, jclass thisClass, jobject callbackObject)
{
    Class *clsp = NULL;

    if (callbackObject == 0)
    {
        ENGAPIHepHistoryRegisterPurchaseHistoryCallback(NULL);
        if (PurchaseHistoryCallbackObj != 0)
        {
            clear_persistent_flag((Globals *)env, PurchaseHistoryCallbackObj);
        }
        PurchaseHistoryCallbackMeth    = NULL;
        PurchaseHistoryCallbackObj     = 0;;
    }
    else
    {
        clsp = GET_CLASS((Globals *)env, GET_OBJTYPE(callbackObject));
        PurchaseHistoryCallbackObj = callbackObject;
        PurchaseHistoryCallbackMeth = get_method(GET_CLSP_FDBUF((Globals *)env, clsp), clsp->first_method_index);
        set_persistent_flag((Globals *)env, PurchaseHistoryCallbackObj);

        ENGAPIHepHistoryRegisterPurchaseHistoryCallback(NotifyJava_PurchaseHistoryEvent);
    }
}

void NotifyJava_PurchaseHistoryEvent(ULONG handle, ULONG status, ULONG reason_code,
        ULONG num_records, ULONG total_records,
        UBYTE is_first_page, UBYTE is_last_page)
{
    i32 ret;

    if (PurchaseHistoryCallbackMeth != NULL)
    {
        ret = CallVoidMethod(PurchaseHistoryCallbackMeth,
                                PurchaseHistoryCallbackObj,
                                0,   /* refs mask */
                                7,   /* num params */
                                (jint)handle, (jint)status,
                                (jint)reason_code,
                                (jint)num_records,  (jint)total_records,
                                (jint)is_first_page, (jint)is_last_page);
        CheckCallVoidMethodReturn(ret);
    }
}

NATEXPORT jint NATCALL NATXTVSI_natDestroyHistoryResponse(NatEnv *env,
            jclass thisClass, jint jHistoryHandle)
{
    jint jRet = JNI_ERROR;

    if (OK == ENGAPIHepHistoryDestroyHistoryResponse(jHistoryHandle))
    {
        jRet = JNI_OK;
    }
    return jRet;
}

NATEXPORT jint NATCALL NATXTVSI_natGetHEPHistoryInfoList(NatEnv *env,
            jclass thisClass, jint jHistoryHandle, jobjectArray jObjectArray,
            jint jNumOfElements)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    HEP_HISTORY_INFO *history_list = NULL;
    if (jObjectArray == 0)
    {
        EPGE_ERROR_DBG(("NATXTVSI_natGetHEPHistoryInfoList: Invalid parameters."));
        return jRet;
    }

    if (jNumOfElements > 0)
    {
        history_list = (HEP_HISTORY_INFO *)APIMalloc(sizeof(HEP_HISTORY_INFO) * jNumOfElements);

        if (history_list != NULL)
        {
            memset(history_list, 0, (sizeof(HEP_HISTORY_INFO) * jNumOfElements));

            status = ENGAPIHepHistoryGetHepHistoryInfoList(jHistoryHandle, jNumOfElements, history_list);

             if (status == OK)
            {
                /* Serialize the HEP history list. */
                status = PopulateHEPHistoryList(env, jNumOfElements,
                    history_list, jObjectArray);
            }
            else
            {
                EPGE_ERROR_DBG(("NATXTVSI_natGetHEPHistoryInfoList: EPGAPIXTV_GetHEPHistoryInfoList"
                    " failed."));
            }
            APIFree(history_list);
            history_list = NULL;
        }
        else
        {
            EPGE_ERROR_DBG(("NATXTVSI_natGetHEPHistoryInfoList: malloc failed for the size = %d",
                (sizeof(HEP_HISTORY_INFO) * jNumOfElements)));
        }
    }
    if(status == OK)
    {
        jRet = JNI_OK;
    }
    return jRet;
}

static STATUS PopulateHEPHistoryList(NatEnv *env, jint jNumOfElements,
        HEP_HISTORY_INFO *history_list, jobjectArray jObjectArray)
{
    STATUS status = OK;
    USHORT count = 0;

    /* Get the individual object and serialize them. */
    for (count = 0; (count < jNumOfElements) && (status == OK); count++)
    {
        status = SerialiseHEPHistoryInfo(env, jObjectArray, &history_list[count], count);
    }
    return status;
}

static STATUS SerialiseHEPHistoryInfo(NatEnv *env, _out_ jobjectArray jObjectArray,
        _in_ HEP_HISTORY_INFO *history_list, _in_ jint jListIndex)
{
    STATUS status = ERROR;
    JNI_HEP_HISTORY_INFO *jniHEPHistoryInfo = NULL;
    jobject *jObjHEPHistoryInfoList = NULL;
    jobject jHEPHistoryInfoObj = 0;
    jstring jtempEventName = 0;
    jstring jtempPrice = 0;
    jstring jtempDeviceID = 0;
    jstring jtempPurchaseID = 0;
    jstring jtempStartDate = 0;
    jstring jtempPurchaseDate = 0;
    jstring jtempExpirationDate = 0;
    jstring jtempAuthorizationType = 0;
    USHORT num_obj = 0;
    USHORT length = 0;

    jObjHEPHistoryInfoList = JARRAY_OBJREF_DATA(env, jObjectArray);
    if (jObjHEPHistoryInfoList != NULL)
    {
        num_obj = JARRAY_LEN(env, jObjectArray);
        if (jListIndex < num_obj)
        {
            jHEPHistoryInfoObj = jObjHEPHistoryInfoList[jListIndex];

            if (jHEPHistoryInfoObj != 0)
            {
                if(history_list->history_info.event_name != NULL &&
                    (APIStrLen(history_list->history_info.event_name ,&length) == OK) && (length > 1))
                {
                   CREATE_TEMP_JAVA_STRING(env, jtempEventName, history_list->history_info.event_name);
                }
                else if(history_list->history_info.utf8_event_name != NULL &&
                    (APIStrLen(history_list->history_info.utf8_event_name ,&length) == OK) && (length > 1))
                {
                   CREATE_TEMP_UTF8_JAVA_STRING(env, jtempEventName, history_list->history_info.utf8_event_name);
                }

                CREATE_TEMP_JAVA_STRING(env, jtempPrice, history_list->history_info.price_array);
                CREATE_TEMP_JAVA_STRING(env, jtempDeviceID, history_list->device_id);
                CREATE_TEMP_JAVA_STRING(env, jtempPurchaseID, history_list->purchase_id);
                CREATE_TEMP_JAVA_STRING(env, jtempStartDate, history_list->md_start_date);
                CREATE_TEMP_JAVA_STRING(env, jtempPurchaseDate, history_list->purchase_date);
                CREATE_TEMP_JAVA_STRING(env, jtempExpirationDate, history_list->md_end_date);
                CREATE_TEMP_JAVA_STRING(env, jtempAuthorizationType, history_list->authorization_type);

                jniHEPHistoryInfo = (JNI_HEP_HISTORY_INFO *)GET_OBJPTR(env, jHEPHistoryInfoObj);
                if(jniHEPHistoryInfo != NULL)
                {
                    jniHEPHistoryInfo->jEventName= jtempEventName;
                    jniHEPHistoryInfo->jPrice = jtempPrice;
                    jniHEPHistoryInfo->jDeviceID = jtempDeviceID;
                    jniHEPHistoryInfo->jPurchaseID = jtempPurchaseID;
                    jniHEPHistoryInfo->jStartDate = jtempStartDate;
                    jniHEPHistoryInfo->jPurchaseDateEx = jtempPurchaseDate;
                    jniHEPHistoryInfo->jExpirationDateEx = jtempExpirationDate;
                    jniHEPHistoryInfo->jAuthorizationType = jtempAuthorizationType;
                    jniHEPHistoryInfo->jOfferID.lo = history_list->offer_id;
                    jniHEPHistoryInfo->jOfferID.hi = 0;
                    jniHEPHistoryInfo->jIdType = history_list->id_type;
                    jniHEPHistoryInfo->jPurchaseStatus = history_list->iteam_status;
                    jniHEPHistoryInfo->jSmsID = history_list->sms_id;
                    jniHEPHistoryInfo->jPaymentType = history_list->payment_type;
                    status = OK;
                }
                RELEASE_TEMP_JAVA_STRING(env, jtempEventName);
                RELEASE_TEMP_JAVA_STRING(env, jtempPrice);
                RELEASE_TEMP_JAVA_STRING(env, jtempDeviceID);
                RELEASE_TEMP_JAVA_STRING(env, jtempPurchaseID);
                RELEASE_TEMP_JAVA_STRING(env, jtempStartDate);
                RELEASE_TEMP_JAVA_STRING(env, jtempPurchaseDate);
                RELEASE_TEMP_JAVA_STRING(env, jtempExpirationDate);
                RELEASE_TEMP_JAVA_STRING(env, jtempAuthorizationType);
            }
        }
    }
    return status;
}
#endif /* FEATURE_HEADEND_PURCHASE_HISTORY */

NATEXPORT jint NATCALL NATXTVSI_natSetOfferID(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator, jlong jOfferId)
{
    jint    jRet    = JNI_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR loc     = {0};
    ULONG offerID = 0;

    xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
    offerID = NAT_GET_LONG_LO(jOfferId);
    if (xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvEimSetOfferID(&loc, offerID);
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }
    }
    return jRet;
}

NATEXPORT jlong NATCALL NATXTVSI_natGetOfferID(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator)
    {
        jlong                  jOfferId       = {0}             ;
        XSTATUS           xstatus        = XSTATUS_ERROR         ;
        LOCATOR           loc               = {0};
        ULONG               offerId         = 0;

        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
        if(xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimGetOfferID(&loc, &offerId);
            if(xstatus == OK)
            {
                NAT_SET_LONG_VAL(jOfferId, 0, offerId);
            }
        }
        return jOfferId;
    }

NATEXPORT jint NATCALL NATXTVSI_natSetFECM(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator,jbyteArray jFecm)
{
    jint              jRet              = JNI_ERROR;
    XSTATUS     xstatus         = XSTATUS_ERROR;
    jsize           jFecm_size      = (jsize)NAT_GET_ARRAY_LEN(env, jFecm );
    UBYTE       *fecm               = NULL;
    LOCATOR     loc                 = {0};
    ULONG        fecm_length     = 0;

    if(jFecm != 0)
    {
        fecm = APIMalloc(jFecm_size);
        if(fecm != NULL)
        {
            JavaByteArrayToCUBYTEArray(env, jFecm, fecm,jFecm_size);
            xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
            fecm_length = (ULONG) jFecm_size;
            if(xstatus == XSTATUS_OK)
            {
                xstatus = ENGAPIXtvEimSetfecm(&loc,fecm,fecm_length);
                jRet = (xstatus == XSTATUS_OK) ? JNI_OK : JNI_ERROR;
            }
            APIFree(fecm);
        }
    }
    return jRet;
}

NATEXPORT jint NATCALL NATXTVSI_natSetESTEventFlag(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator, jboolean jESTEvent)
{
    jint    jRet    = JNI_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR loc     = {0};

    xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
    if (xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvEimSetESTEventFlag(&loc, (XBOOL)jESTEvent);
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }
    }
    return jRet;
}

NATEXPORT jboolean NATCALL NATXTVSI_natGetESTEventFlag(NatEnv *env, jclass thisClass, jobject jXTVEventLocator)
{
    jboolean        retVal      = JNI_FALSE;
    XSTATUS     xstatus         = XSTATUS_ERROR;
    LOCATOR     loc             = {0};
    BOOLEAN     is_ESTEvent = FALSE;

    xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jXTVEventLocator, &loc);

    if(xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvEimGetESTEventFlag(&loc, &is_ESTEvent);

        if(xstatus == OK)
        {
            retVal = (jboolean)is_ESTEvent;
        }
    }
    return retVal;
}

NATEXPORT jint NATCALL NATXTVSI_natConvertEvent(NatEnv *env, jclass thisClass,
        jobject jFromEventLocator, jobject jToEventLocator, jint jBookingType,
        jobject jConvertedLocator)
{
    jint jRet = JNI_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR from_loc = {0};
    LOCATOR to_loc = {0};
    LOCATOR xtv_loc = {0};

    if (jFromEventLocator)
    {
        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jFromEventLocator, &from_loc);
        if (jToEventLocator)
        {
            xstatus |= NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jToEventLocator, &to_loc);
        }
        else
        {
            /*Assigning the locator type to UNKNOWN so that we can check
              for locator type, in case of non connected scenario and create
              a dummy locator with UCRID value*/
            to_loc.loc_type = LOCATOR_TYPE_UNKNOWN;
        }
    }
    if (xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvEimConvertEvent(&from_loc, &to_loc, (XULONG) jBookingType, &xtv_loc);
        xstatus |= NATLOCATOR_SerialiseLocatorFromEngineLocator (env, jConvertedLocator, &xtv_loc);
        jRet = (xstatus == XSTATUS_OK) ? JNI_OK : JNI_ERROR;
    }
    return jRet;
}

NATEXPORT jint NATCALL NATXTVSI_natGetXTVEventStorageLocation(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator)
{
    jint     jRet    = (jint)INTERNAL_DISK;
#ifdef FEATURE_HDD_EXTENDER_SUPPORT
    XSTATUS  xstatus = XSTATUS_ERROR;
    LOCATOR  loc     = {0};
    XTV_EVENT_STORAGE_LOCATION eventLocation = INTERNAL_DISK;


    xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
    if(xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvEimGetXTVEventStorageLocation(loc, &eventLocation);
    }

    if(xstatus == XSTATUS_OK)
    {
        jRet = (jint)eventLocation;
    }
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */
    return jRet;
}

NATEXPORT jint NATCALL NATXTVSI_natGetClientBits(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jobject jObjXTVEventLocator)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR ;
    LOCATOR loc = {0};
    CLIENT_BIT_MASK client_bit_mask = 0;

    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
    if(status == OK)
    {
        xstatus = ENGAPIXtvEimGetClientBits(&loc, &client_bit_mask);
        if(xstatus == XSTATUS_OK)
        {
            jRet = (jint)client_bit_mask;
        }
    }
    return jRet;
}

NATEXPORT void NATCALL NATXTVSI_natUpdateClientBits(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jobject jObjXTVEventLocator, _in_ jint jClientBitMask, _in_ jboolean jSet)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR ;
    LOCATOR loc = {0};

    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
    if(status == OK)
    {
        xstatus = ENGAPIXtvEimUpdateClientBits(&loc, (CLIENT_BIT_MASK)jClientBitMask, (BOOLEAN) jSet);
    }
}

NATEXPORT jboolean NATCALL NATXTVSI_natIsTempEvent(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jobject jObjXTVEventLocator)
{
    LOCATOR loc = {0};
    BOOLEAN temp_booking = FALSE;

    if(OK == NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc))
    {
        ENGAPIXtvEimIsTempEvent(&loc, &temp_booking);
    }
    return temp_booking;
}


NATEXPORT jint NATCALL NATXTVSI_natGetPurchaseAuxData(NatEnv* env, jclass thisClass,
    jobject jEventLocator, jobject jPurchaseAuxiliaryData)
{
    jint            retVal          = JNI_ERROR;
    PURCHASE_INFO   purchase        = {0};
    STATUS          status          = ERROR;

    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jEventLocator, &(purchase.xtv_event_locator));

    if (OK == status)
    {
        status  = ENGAPIPurchaseGetEventPurchaseAuxiliaryData(&purchase);
    }

    if (OK == status)
    {
        status = NATPURCHASE_SerializePurchaseAuxiliaryData(env, jPurchaseAuxiliaryData, &(purchase.ppv_aux_data));
    }

    if (OK == status)
    {
        retVal = JNI_OK;
    }
    return retVal;
}

NATEXPORT jint NATCALL NATXTVSI_natSetPurchaseAuxData(NatEnv* env, jclass thisClass,
    jobject jEventLocator, jobject jPurchaseAuxiliaryData)
{
    jint            retVal          = JNI_ERROR;
    PURCHASE_INFO   purchase        = {0};
    STATUS          status          = ERROR;

    status = NATPURCHASE_DeSerializePurchaseAuxiliaryData(env, jPurchaseAuxiliaryData, &(purchase.ppv_aux_data));
    if (OK == status)
    {
        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jEventLocator, &(purchase.xtv_event_locator));
        status  |= ENGAPIPurchaseSetEventPurchaseAuxiliaryData(&purchase);
        if (OK == status)
        {
            retVal = JNI_OK;
        }
    }
    return retVal;
}

NATEXPORT jboolean NATCALL NATXTVSI_natIsGroupLocked(NatEnv* env, jclass thisClass, jobject jLocator,
    jint groupType)
{
    LOCATOR  locator = {0};
    XSTATUS  xstatus = XSTATUS_ERROR;
    BOOLEAN  is_locked = FALSE;
    jboolean jRet = JNI_FALSE;

    if (jLocator != 0)
    {
        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jLocator, &locator);
    }
    if (xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvSignupIsGroupLocked(&locator, groupType, &is_locked);
        if (xstatus == XSTATUS_OK)
        {
            jRet = (jboolean)is_locked;
        }
    }
    return jRet;
}

NATEXPORT void NATCALL NATXTVSI_natSetGroupEventCancelListener(NatEnv *env, jclass thisClass, jobject callbackObject)
{
    int meth_index = 0;

    if (callbackObject == 0)
    {
        if(GroupEventCancelMonitorCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, GroupEventCancelMonitorCallbackObj);
        }
        GroupEventCancelMonitorCallbackMeth = NULLVAL;
        GroupEventCancelMonitorCallbackObj = 0;
        ENGAPIXtvSimRegisterGroupEventCancelNotificationHandler(NULL);
    }
    else
    {
        NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
        if(clsp != NULL)
        {
            GroupEventCancelMonitorCallbackObj = callbackObject;
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            GroupEventCancelMonitorCallbackMeth =  NAT_GET_METHOD(env, clsp, meth_index, "groupEventCancelEvent", "(III)V");
            if(GroupEventCancelMonitorCallbackObj != (jobject)0)
            {
                GroupEventCancelMonitorCallbackObj = NAT_SET_PERSIST_OBJECT(env, GroupEventCancelMonitorCallbackObj);
            }
            gEnv = env;
            ENGAPIXtvSimRegisterGroupEventCancelNotificationHandler(NotifyJava_GroupEventCancelEvent);
        }
    }
}

static void NotifyJava_GroupEventCancelEvent(_in_ LOCATOR *locator)
{
    jstring jContentIdentifier = 0;
    if (GroupEventCancelMonitorCallbackMeth != NULLVAL)
    {
        if (locator->content_identifier != NULL)
        {
            /* Convert the plain string to the buffer */
            jContentIdentifier = JavaStringFromCByteArray(gEnv, locator->content_identifier);
            SET_PERSISTENT_FLAG(gEnv, jContentIdentifier);
        }
        CALL_VOID_METHOD_NPARAMS(gEnv, GroupEventCancelMonitorCallbackMeth, GroupEventCancelMonitorCallbackObj, 1, 3, jContentIdentifier,
            (jint)locator->loc_type, (jint)locator->origin_type);
        if (jContentIdentifier != 0)
        {
            /* Clear the persistence flag */
            CLEAR_PERSISTENT_FLAG(gEnv, jContentIdentifier);
        }
    }
}

#ifdef FEATURE_PPVR_SUPPORT
/* Refer : PopulateJNIXTVEvent */
static XSTATUS
    PopulateJNIXTVEventObj(NatEnv *env, LOCATOR *loc, JNI_XTV_EVENT_IMPL_OBJREF jni_xtv_event_impl)
    {
        STATUS status = XSTATUS_ERROR;
        DP_XTV_EVENT_IMPL dp_xtv_event_obj = {{0}};
        UBYTE   si_content = 0;
        UBYTE   si_data             = 0             ;
        UBYTE   si_flags            = 0             ;
        UBYTE   genre               = 0;
        jstring jEventName = 0;
#ifdef FEATURE_XTV_TWO_STEP_INIT
        BOOLEAN is_ca_compatible = FALSE;
#endif/* FEATURE_XTV_TWO_STEP_INIT */

        status = ENGAPIXtvEimGetXTVEventInfo(loc, &dp_xtv_event_obj);

        if(status == XSTATUS_OK)
        {
            /* If LCN is zero it means this is 3rd party service.
             * Get LCN from onsim.c module
             */
            if(!dp_xtv_event_obj.evtSvcChannelNumber)
            {
                DVB_SERVICE_INFO srv_info = {0};
                LOCATOR srvloc = {0};

                srvloc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                srvloc.loc.srv_ref.service_id = dp_xtv_event_obj.serviceLocator.loc.evt_ref.service_id;
                srvloc.loc.srv_ref.transport_stream_id = dp_xtv_event_obj.serviceLocator.loc.evt_ref.transport_stream_id;
                srvloc.loc.srv_ref.original_network_id = dp_xtv_event_obj.serviceLocator.loc.evt_ref.original_network_id;
                srvloc.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;
                srvloc.extra_info.cache_info.cache_index = 0;

                if (OK == ENGAPIOnSimGetServiceInfo(&srvloc, &srv_info))
                    dp_xtv_event_obj.evtSvcChannelNumber = srv_info.pseudo_ch;
            }

            if(jni_xtv_event_impl != NULLVAL)
            {
                genre = (UBYTE) dp_xtv_event_obj.genre;
                NATSI_SerialiseGenericEventCategoryImplObj(env,
                NAT_GET_OBJECT(env, jni_xtv_event_impl, evtCategory, "Lcom/nds/core/epg/si/event/DVBEventCategoryImpl;"),
                                                 &genre);

                NAT_SET_INT(env, jni_xtv_event_impl, evtStratTime, dp_xtv_event_obj.evtStratTime);
                NAT_SET_INT(env, jni_xtv_event_impl, evtRating, dp_xtv_event_obj.evtRating);
                NAT_SET_INT(env, jni_xtv_event_impl, evtDuration, dp_xtv_event_obj.evtDuration);

                /* Record start time & duration. */
                NAT_SET_INT(env, jni_xtv_event_impl, recordStartTime, dp_xtv_event_obj.recordStartTime);
            }
            si_data = dp_xtv_event_obj.evtContent;
            ENGAPIDvbEimGetEventContent(&si_data, &si_content);
            ENGAPIDvbEimGetEventSIFlags(&si_data, &si_flags);

            NAT_SET_INT(env, jni_xtv_event_impl, evtUserNibble, si_data);   /*CQ175957*/
            NAT_SET_INT(env, jni_xtv_event_impl, evtContent, si_content);
            NAT_SET_INT(env, jni_xtv_event_impl, evtPPVFlag, ((jint)si_flags) & CONTENT_BIT_PPV_FLAG);
            NAT_SET_INT(env, jni_xtv_event_impl, evtFECMFlag,((jint)si_flags) & CONTENT_BIT_FECM_EXISTS_FLAG);
            NAT_SET_INT(env, jni_xtv_event_impl, evtMultiLangFlag, ((jint)si_flags) & CONTENT_BIT_MULTI_LANGUAGE);
            NAT_SET_INT(env, jni_xtv_event_impl, evtSvcChannelNumber, dp_xtv_event_obj.evtSvcChannelNumber);

            NAT_SET_LONG_FROM_CINT(env, jni_xtv_event_impl,evtBookingPriority, dp_xtv_event_obj.evtBookingPriority) ;
            NAT_SET_LONG_FROM_CINT(env, jni_xtv_event_impl,finalExpirationDate,dp_xtv_event_obj.finalExpirationDate);
            NAT_SET_LONG_FROM_CINT(env, jni_xtv_event_impl,expirationDate, dp_xtv_event_obj.expirationDate);

            NAT_SET_INT(env, jni_xtv_event_impl, evtBookingTime, dp_xtv_event_obj.evtBookingTime);
            NAT_SET_INT(env, jni_xtv_event_impl, evtBookingType,dp_xtv_event_obj.evtBookingType);

            NAT_SET_INT(env, jni_xtv_event_impl, isSeriesEvent, (dp_xtv_event_obj.isSeriesEvent)? JNI_TRUE : JNI_FALSE);
            NAT_SET_INT(env, jni_xtv_event_impl, eventResolutionType, dp_xtv_event_obj.eventResolutionType);
            NAT_SET_INT(env, jni_xtv_event_impl, evtServiceType,
                        (dp_xtv_event_obj.dvbServiceType == SRVC_TYPE_DIGITAL_RADIO) || \
                        (dp_xtv_event_obj.dvbServiceType == SRVC_TYPE_FM_RADIO) ? \
                        SRVC_TYPE_DIGITAL_RADIO : SRVC_TYPE_DIGITAL_TV);

            /* UTC offset for Manual recording */
            NAT_SET_INT(env, jni_xtv_event_impl, evtUTCOffset, (jint)dp_xtv_event_obj.evtStratTime);

            /* Serialize the service locator */
            NATLOCATOR_SerialiseLocatorFromEngineLocator(env,
                                    NAT_GET_OBJECT(env,
                                    jni_xtv_event_impl,
                                    serviceLocator,
                                    "Lcom/nds/core/epg/si/service/DVBServiceLocatorImpl;"),
                                             &(dp_xtv_event_obj.serviceLocator));
            /* Check if channel name is NULL - This is because if channel name is NULL
            then jEventName will be a blank string and the same is passed to application.
            This will be a problem while retrieving channelName since application requests
            for it only if evtChannelName is null */
            if (dp_xtv_event_obj.evtChannelName[0] != '\0')
            {
                jEventName = JavaStringFromCByteArray(env, dp_xtv_event_obj.evtChannelName);
                NAT_SET_OBJECT(env, jni_xtv_event_impl, evtChannelName, "Ljava/lang/String;",jEventName);
            }
            NAT_SET_INT(env, jni_xtv_event_impl, contentSourcetype, CONTENT_SOURCE_TYPE_RECORDED_EVENT);
            NAT_SET_INT(env, jni_xtv_event_impl, offerType,dp_xtv_event_obj.offerType);
#ifdef FEATURE_XTV_TWO_STEP_INIT
            ENGAPIXtvEimIsCACompatible(loc, &is_ca_compatible);
            dp_xtv_event_obj.isCACompatible = is_ca_compatible;
            NAT_SET_BOOLEAN(env, jni_xtv_event_impl, isCACompatible, dp_xtv_event_obj.isCACompatible);
#endif/* FEATURE_XTV_TWO_STEP_INIT */

            /* update service_type in the object member */
            NAT_SET_INT(env, jni_xtv_event_impl, dvbServiceType, (jint)dp_xtv_event_obj.dvbServiceType);

            dp_xtv_event_obj.isCatchupAvailable = ENGAPIXTVEimIsCatchUpAvailable(loc);
            NAT_SET_INT(env, jni_xtv_event_impl, evtCatchupFlag,(jint)dp_xtv_event_obj.isCatchupAvailable);
            NAT_SET_INT(env, jni_xtv_event_impl, evtSeriesLinked, (jint)dp_xtv_event_obj.evtSeriesLinked);

            NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env,NAT_GET_OBJECT(env,
                                                          jni_xtv_event_impl,
                                                          evtNameDvbStr,
                                                          "Lcom/nds/core/epg/appbase/DVBStringImpl;"),
                                                          &dp_xtv_event_obj.evtNameDvbStr);

            jEventName = JavaStringFromCByteArray(env, dp_xtv_event_obj.evtName);
            NAT_SET_OBJECT(env, jni_xtv_event_impl, evtName, "Ljava/lang/String;",jEventName);
            NAT_SET_INT(env, jni_xtv_event_impl, isViewed,(jint)dp_xtv_event_obj.isViewed);
       }
        return status;
    }
#endif

NATEXPORT jint NATCALL NATXTVSI_natSetEventContentType(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator, jint jValue)
{
    jint    jRet    = JNI_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR loc     = {0};

    xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
    if (xstatus == XSTATUS_OK)
    {
        xstatus = ENGAPIXtvEimSetEventContentType(&loc, jValue);
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }
    }
    return jRet;
}

NATEXPORT jint NATCALL NATXTVSI_natSetEventOfferType(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator, jint jValue)
{
    jint    jRet    = JNI_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR loc     = {0};
    UBYTE offer_type = 0;

    xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
    if (xstatus == XSTATUS_OK)
    {
        offer_type = jValue;
        xstatus = ENGAPIXtvEimSetEventOfferType(&loc, offer_type);
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }
    }
    return jRet;
}


NATEXPORT void NATCALL NATXTVSI_natGetBookingLocator(
                                        NatEnv      *env,
                                        jclass      thisClass,
                                        jobject     jObjEventLocator,
                                        jint        userCtx)
{
#ifdef FEATURE_MRDVR_SRS_CLIENT
    STATUS  status  = ERROR;
    LOCATOR loc     = {0};

    status = ENGAPIDLNAGetBookingLocator(userCtx, &loc);
    if (OK == status)
    {
        status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env,
                                                    jObjEventLocator, &loc);
    }
#endif
}

static STATUS DeSerialiseContentOffsetInfo(_in_ NatEnv *env, _in_ jobjectArray jArrContentObject,
        _out_ CONTENT_OFFSET_INFO_LIST *offset_info_list)
{
    STATUS                          status = ERROR;
    JNI_CONTENT_OFFSET_INFO_OBJREF  jni_offset_info = NULLVAL;
    CONTENT_OFFSET_INFO            *offset_info = NULL;
    USHORT                          idx = 0;

    if((NULL != env) && (0 != jArrContentObject) && (NULL != offset_info_list))
    {
        offset_info_list->num_of_offsets = NAT_GET_ARRAY_LEN(env,jArrContentObject);
        if(0 < offset_info_list->num_of_offsets)
        {
            offset_info_list->offset_info = (CONTENT_OFFSET_INFO *)APIMalloc(offset_info_list->num_of_offsets * sizeof(CONTENT_OFFSET_INFO));
            if(NULL != offset_info_list->offset_info)
            {
                offset_info = offset_info_list->offset_info;
                status = OK;

#ifdef SAFEC_LIB_SUPPORT
                memzero_s((void*)offset_info,
                         (rsize_t)(offset_info_list->num_of_offsets * sizeof(CONTENT_OFFSET_INFO)));
#else /* !SAFEC_LIB_SUPPORT */
                memset((void *)offset_info, (int)0x00,
                       (offset_info_list->num_of_offsets * sizeof(CONTENT_OFFSET_INFO)));
#endif /* SAFEC_LIB_SUPPORT */

                for(idx = 0; idx < offset_info_list->num_of_offsets; idx++)
                {
                    jni_offset_info = (JNI_CONTENT_OFFSET_INFO_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECTARRAY_ELEMENT(env,jArrContentObject,idx));
                    if(NULLVAL != jni_offset_info)
                    {
                        offset_info[idx].offset_type = (USHORT)NAT_GET_INT(env, jni_offset_info, offsetType);
                        offset_info[idx].offset_value = (ULONG)NAT_GET_INT(env, jni_offset_info, offsetValue);
                    }
                    else
                    {
                        offset_info_list->num_of_offsets = 0;
                        APIFree(offset_info_list->offset_info);
                        offset_info_list->offset_info = NULL;
                        status = ERROR;
                        break;
                    }
                }
            }
        }
    }

    return status;
}

static STATUS SerialiseContentOffsetInfo(_in_ NatEnv *env,
        _out_ jobjectArray jArrContentObject,
        _in_ CONTENT_OFFSET_INFO_LIST offset_info_list)
{
    STATUS status = ERROR;
    USHORT idx = 0;
    JNI_CONTENT_OFFSET_INFO_OBJREF jcontent_offset_info_list = NULLVAL;
    jobject contentInfoArrayElement = 0;

    if(0 != jArrContentObject)
    {
        status = OK;
        for(idx = 0; idx < offset_info_list.num_of_offsets; idx++)
        {
            contentInfoArrayElement =  NAT_GET_OBJECTARRAY_ELEMENT(env, jArrContentObject, idx);
            if(0 != contentInfoArrayElement)
            {
                jcontent_offset_info_list = (JNI_CONTENT_OFFSET_INFO_OBJREF)NAT_GET_OBJREF(env, contentInfoArrayElement);
                if(NULLVAL != jcontent_offset_info_list)
                {
                    NAT_SET_INT(env, jcontent_offset_info_list, offsetType, (jint)offset_info_list.offset_info[idx].offset_type);
                    NAT_SET_INT(env, jcontent_offset_info_list, offsetValue, (jint)offset_info_list.offset_info[idx].offset_value);
                }
                else
                {
                    status = ERROR;
                    break;
                }
            }
        }
    }

    return status;
}

NATEXPORT jint NATCALL NATXTVSI_natSetOffsetInfo(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator, jobjectArray jArrContentObject)
{
    STATUS  status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR loc     = {0};
    jint    jRet    = JNI_ERROR;
    CONTENT_OFFSET_INFO_LIST offset_info_list = {0};

    if((NULL != env) && (NULL != jObjXTVEventLocator))
    {
        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
        if (OK == status)
        {
            status = DeSerialiseContentOffsetInfo(env, jArrContentObject, &offset_info_list);
        }
    }

    if(OK == status)
    {
        xstatus = ENGAPIXTVEIMSetContentOffsetInfo(&loc, &offset_info_list);
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }

        if(NULL != offset_info_list.offset_info)
        {
            APIFree(offset_info_list.offset_info);
        }
    }

    return jRet;
}

NATEXPORT jint NATCALL NATXTVSI_natGetOffsetInfo(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator, jobjectArray jArrContentObject)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS  status = ERROR;
    CONTENT_OFFSET_INFO_LIST offset_info_list = {0};
    LOCATOR loc = {0};

    if(NULL != env)
    {
        offset_info_list.num_of_offsets = NAT_GET_ARRAY_LEN(env,jArrContentObject);

        if(0 < offset_info_list.num_of_offsets)
        {
            xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
            if(XSTATUS_OK == xstatus)
            {
                offset_info_list.offset_info = (CONTENT_OFFSET_INFO *)APIMalloc(offset_info_list.num_of_offsets * sizeof(CONTENT_OFFSET_INFO));
                if(NULL != offset_info_list.offset_info)
                {
#ifdef SAFEC_LIB_SUPPORT
                    memzero_s((void*)offset_info_list.offset_info,
                              (rsize_t)(offset_info_list.num_of_offsets * sizeof(CONTENT_OFFSET_INFO)));
#else /* !SAFEC_LIB_SUPPORT */
                    memset((void *)offset_info_list.offset_info, (int)0x00,
                           (offset_info_list.num_of_offsets * sizeof(CONTENT_OFFSET_INFO)));
#endif /* SAFEC_LIB_SUPPORT */
                    xstatus = ENGAPIXTVEIMGetContentOffsetInfo(&loc, &offset_info_list);
                    if(XSTATUS_OK == xstatus)
                    {
                        status = SerialiseContentOffsetInfo(env, jArrContentObject, offset_info_list);
                    }

                    APIFree(offset_info_list.offset_info);
                }
            }
        }
    }

    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATXTVSI_natGetNumOfOffsetInfoList(NatEnv *env, jclass thisClass, jobject jObjXTVEventLocator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR loc = {0};
    USHORT num_of_offsets = 0;

    if(NULL != env)
    {
        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjXTVEventLocator, &loc);
        if(XSTATUS_OK == xstatus)
        {
            xstatus = ENGAPIXTVEIMGetNumOfOffsets(&loc, &num_of_offsets);
            if(XSTATUS_OK != xstatus)
            {
                num_of_offsets = 0;
            }
        }
    }

    return (jint)num_of_offsets;
}

