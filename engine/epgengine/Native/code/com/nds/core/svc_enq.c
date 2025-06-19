/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Karakatoa
*  Task/Module Name    :  VM native methods
*  File Name           :  svc_enq.c
*  Author              :  James Wilson
*  Originated          :
*
*  Description         :  Implementation of com.nds.core.ServiceEnquiry native methods
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.23  $$Author:   avinashp  $$Date:   08 Nov 2006 14:18:44  $
*
******************************************************************************/

#include <stdio.h>  /* for sprintf */
#include <string.h> /* for strncpy */
#include <time.h>

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
#include "xtv1_037.h"
#endif

#include "device.h"
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apigui.h"
#include "apirtc.h"
#include "apievent.h"
#include "apiinit.h"
#include "api_cmm.h"
#include "appmgr.h"
#include "natdata.h"
#include "com_nds.h"
#include "nds_comm.h"
#include "nat.h"
#include "applog.h"

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
#include "locator.h"
#include "memcfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "caservicemapping.h"
#endif

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_SERVICE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifndef DIRECTV /* Java_com_nds_core_ServiceEvent_natStartEPGBookingProcess() not ifdeffed out */

#define MAX_SIENQ_TEXT_LEN    (255)   /* Generic buffers for description, service name, etc */

        /* CQ14412 JS SI Enquiry cannot handle NextCh beyond 999
         * Extend LAST_PSEUDO_CHANNEL to 1999 (DBS use up to 1010)
         */
#define LAST_PSEUDO_CHANNEL   (1999)
#define FIRST_PSEUDO_CHANNEL  (1)

#define NEXT        (0)
#define PREV        (1)

#define SECS_PER_DAY    (86400L)

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
/* The ServiceEnquiry context is to set 'subscribed channel list',fetch
when application sets this channel number. */
#define SUBSCRIBED_SERVICE              65534
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */

/* Action IDs */
#define ACTION_GET_COMPONENT_STATUS     (0x01)
#define ACTION_GET_SERVICE_STATUS       (0x02)
#define ACTION_ENABLE_COMPONENT         (0x03)
#define ACTION_DISABLE_COMPONENT        (0x04)

/* Entity IDs */
#define ENTITY_VIDEO_COMPONENT          (0x01)
#define ENTITY_AUDIO_COMPONENT          (0x02)
#define ENTITY_DSMCC_COMPONENT          (0x03)
#define ENTITY_DATA_COMPONENT           (0x04)
#define ENTITY_SUBTITLES_COMPONENT      (0x05)
#define ENTITY_TELETEXT_COMPONENT       (0x06)

#define CONTENT_BIT_IS_IPPV_FLAG        (0x80)
/* native definition of the layout of a ServiceEnquiry object */
typedef struct
{
    jstring name;
    jstring provider;
    jstring nat_url_string;
    jobject url;
    jstring networkName;
    jint serviceType;
    jint eitPfFlag;
    jint eitScFlag;
    jint freeCaMode;
    jint pseudoChannelNumber;
    jint subscriptionStatus;
} JAVA_SERVICE_ENQUIRY;

#ifndef FEATURE_STANDARD_JNI
	typedef JAVA_SERVICE_ENQUIRY * JAVA_SERVICE_ENQUIRY_OBJREF;
#else
	typedef jobject JAVA_SERVICE_ENQUIRY_OBJREF;
#endif
/* The native representation of the natServiceEvent class defined as private
   in ServiceEnquiry class */
typedef struct
{
    jstring name;
    jstring description;
    jint padding;
    jlong date;
    jint rating;
    jint genre;
    jint content;
    jint seconds;
} JAVA_NAT_SERVICE_EVENT;
#ifndef FEATURE_STANDARD_JNI
	typedef JAVA_NAT_SERVICE_EVENT * JAVA_NAT_SERVICE_EVENT_OBJREF;
#else
	typedef jobject JAVA_NAT_SERVICE_EVENT_OBJREF;
#endif

/* Native definition of the layout of fields within the Java ServiceEnquiry
   class that we need to access.  Any changes to the Java class will need
   to be reflected in this definition. */
typedef struct
{
    /* These fields are not used but need to appear in this structure
       due to the ordering of static class fields i.e. objects first */
    jobject  eventListener;
    jobject  eventHandlerEx;
	jobject  handler;

    /* This field is used to return values to the java class */
    jboolean returnBool;
} JAVA_SERVICE_ENQUIRY_FIELD_LAYOUT;


#ifndef FEATURE_STANDARD_JNI
	typedef JAVA_SERVICE_ENQUIRY_FIELD_LAYOUT* JAVA_SERVICE_ENQUIRY_FIELD_LAYOUT_CLASSREF;
#else
	typedef jclass JAVA_SERVICE_ENQUIRY_FIELD_LAYOUT_CLASSREF;
#endif

typedef struct _SUBSCRIBED_SERVICE_LIST
{
    SERVICE_REF *service_list;
    USHORT service_cnt;                 /* number of services in BAT */
    USHORT subscribed_service_cnt;      /* number of subscribed services in BAT */
    USHORT current_refered_index;       /* Current index in App Navigation */
}SUBSCRIBED_SERVICE_LIST;

static UBYTE f_temp_sienq_buffer[MAX_SIENQ_TEXT_LEN+1];
static jobject f_callbackObject = 0;
static NAT_METHOD f_callbackMethod = NULLVAL;
/* Stored object and method of the registered booking reminder listener */
static jobject f_bookingCallbackObject = 0;
static NAT_METHOD f_bookingCallbackMethod = NULLVAL;

/* Details of the event that will be booked via the EPG booking process */
static SERVICE_REF f_bookingServiceRef;
static USHORT f_bookingEventId;

static NatEnv *gEnv = NULL;

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
static BOOLEAN f_subscribed_service_request_flag = FALSE;
static SUBSCRIBED_SERVICE_LIST f_subscribed_list = {0};
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */

static jint getEventInformation(NatEnv *env, jint pseudoChannelNum, jboolean next, jobject natServiceEvent, jlong date, jobject natEventID, jobject natContentIdentifier);
static STATUS coreServiceStatusToJavaValue(SERVICE_STATUS coreServiceStatus, jint *javaServiceStatus);
static STATUS coreComponentStatusToJavaValue(COMPONENT_STATUS coreComponentStatus, jint *javaComponentStatus);
static STATUS coreComponentTypeToJavaValue(COMPONENT_TYPE coreComponentType, jint *javaComponentType);
static STATUS entityIdToCoreComponentType(SHORT entityId, COMPONENT_TYPE *componentType);
static STATUS HandleBookingReminder(void);
static jlong convertByteArrayToLong(UBYTE *array_ptr);

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
static STATUS CreateSubscribedBATServiceList(void);
static void  ResetSubscribedBatServiceList(void);
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */

/*****************************************************************************
*
* Function Name : com_nds_core_servenq_shutdown
* Description   : Called by platform code on shutdown
*
* Parameters    :
* Changes       : f_callbackObject
*                 f_callbackMethod
* Returns       :
*
*****************************************************************************/
void com_nds_core_servenq_shutdown(void)
{
    EPGE_ENTRY_DBG(("core_servenq_shutdown"));
    f_callbackObject = 0;
    f_callbackMethod = NULLVAL;
    f_bookingCallbackObject = 0;
    f_bookingCallbackMethod = NULLVAL;
    APPMGRCleanupBookingReminders();
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
    /*Free the memory allocated previously, if any*/
    ResetSubscribedBatServiceList();
#endif
    gEnv = NULL;
    EPGE_EXIT_DBG(("core_servenq_shutdown"));
}

/*****************************************************************************
*
* Function Name : ComponentStatusHandler
* Description   : Handler for EV_COMPONENT_STATUS events.  This triggers use
*                 of any active com.nds.core.ComponentStatusListener.
*
* Parameters    : IN : event   - Event ID
*                 IN : payload - Pointer to PL_COMPONENT_STATUS payload
* Changes       :
* Returns       : STATUS_DEFER_DEFAULT always
*
*****************************************************************************/
STATUS ComponentStatusHandler(ULONG event, void *payload)
{
    PL_COMPONENT_STATUS *pl = (PL_COMPONENT_STATUS *)payload;
    jint componentStatus;
    jint componentType;
    STATUS status;
    EPGE_ENTRY_DBG(("ComponentStatusHandler"));

    if ((pl != NULL) && (f_callbackMethod != NULLVAL))
    {
        status = coreComponentTypeToJavaValue(pl->component, &componentType);

        if (status == OK)
        {
            status = coreComponentStatusToJavaValue(pl->status, &componentStatus);

            if (status == OK)
            {
                CALL_VOID_METHOD_NPARAMS(gEnv, f_callbackMethod, f_callbackObject, 0, 2,componentType, componentStatus);
            }
        }
    }
    EPGE_EXIT_DBG(("ComponentStatusHandler"));
    return STATUS_DEFER_DEFAULT;
}

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
/*****************************************************************************
*
* Function Name : CreateSubscribedBATServiceList
* Description   : Creates the list of Subscribed services from BAT.
* Parameters    : void
* Returns       : STATUS
*
*****************************************************************************/
static STATUS CreateSubscribedBATServiceList(void)
{
    STATUS                      status = ERROR;
    STATUS                      ca_status = ERROR;
    USHORT                      service_index = 0;
    LOCATOR                     service_locator = {0};
    SERVICE_SUBSCRIPTION_STATUS srv_status = SERVICE_SUBSCRIPTION_STATUS_UNKNOWN;

    /* Free the memory allocated previously, if any*/
    ResetSubscribedBatServiceList();

    /* get the number of services in BAT*/
    f_subscribed_list.service_cnt = DVBSIM_GetNumberOfService();
    EPGE_DBG(("CreateSubscribedBATServiceList:number_of_services=%d",f_subscribed_list.service_cnt));

    if (f_subscribed_list.service_cnt > 0)
    {
        f_subscribed_list.service_list = (SERVICE_REF *)(APIMalloc(sizeof(SERVICE_REF) * f_subscribed_list.service_cnt));
        f_subscribed_list.subscribed_service_cnt = 0;

        for (service_index = 0; service_index < f_subscribed_list.service_cnt; service_index++)
        {
            /*Get service locator at index */
            if ((status =  DVBSIM_GetServiceLocatorAtIndex(service_index, &service_locator)) == OK)
            {
                ca_status = ENGAPICaServiceMappingGetServiceCAStatus(&service_locator,&srv_status);

                if ((srv_status == SERVICE_SUBSCRIPTION_STATUS_AUTHORIZED) ||
                    (srv_status == SERVICE_SUBSCRIPTION_STATUS_FREE) ||
                    (srv_status == SERVICE_SUBSCRIPTION_STATUS_UNKNOWN))
                {
                    /* Adding to list */
                    f_subscribed_list.service_list[f_subscribed_list.subscribed_service_cnt] = service_locator.loc.srv_ref;
                    f_subscribed_list.subscribed_service_cnt++;
                }
            }
        }
    }
    EPGE_DBG(("CreateSubscribedBATServiceList:subscribed service_count=%d",f_subscribed_list.subscribed_service_cnt));

    return status;
}

static void  ResetSubscribedBatServiceList(void)
{
    if (f_subscribed_list.service_list != NULL)
    {
        APIFree(f_subscribed_list.service_list);
        f_subscribed_list.service_list = NULL;
        f_subscribed_list.subscribed_service_cnt = 0;
        f_subscribed_list.service_cnt = 0;
        f_subscribed_list.current_refered_index = 0;
    }
}
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */

/*****************************************************************************
*
* Function Name : Java_com_nds_core_ServiceEnquiry_setCallback
* Description   : Native implementation of
*                 com.nds.core.ServiceEnquiry.setCallback()
*
* Parameters    : IN : env            - Pointer to run time environment
*                 IN : callbackObject - Java event handler object
* Changes       : f_callbackObject
*                 f_callbackMethod
* Returns       :
*
*****************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_ServiceEnquiry_setCallback(NatEnv *env, jclass thisClass, jobject callbackObject)
{
	int meth_index = 0;
 	NAT_CLASSREF clsp= NULLVAL;
    EPGE_ENTRY_DBG(("core_ServiceEnquiry_setCallback"));
    if (callbackObject == 0)
    {
        f_callbackObject = 0;
        f_callbackMethod =  NULLVAL;
    }
    else
    {
	     clsp = NAT_GET_OBJCLASSREF(env,callbackObject);
		if(clsp != NULL)
		{
        f_callbackObject = callbackObject;
		 		gEnv = env;
		 		#ifndef FEATURE_STANDARD_JNI
					meth_index = clsp->first_method_index;
				#endif
		        f_callbackMethod = NAT_GET_METHOD(env, clsp, meth_index, "componentStatusEvent", "(II)V");
		}
		else
		{
		        f_callbackObject = 0;
		        f_callbackMethod = NULLVAL;
		}
    }
    EPGE_EXIT_DBG(("core_ServiceEnquiry_setCallback"));
}

/*****************************************************************************
*
* Function Name : Java_com_nds_core_ServiceEnquiry_setBookingCallback
* Description   : Native implementation of
*                 com.nds.core.ServiceEnquiry.setBookingCallback()
*
* Parameters    : IN : env            - Pointer to run time environment
*                 IN : callbackObject - Java event handler object
* Changes       : f_bookingCallbackObject
*                 f_bookingCallbackMethod
* Returns       : nothing
*
*****************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_BookingReminderHelper_setBookingCallback(NatEnv *env, jclass thisClass, jobject callbackObject)
{
	int meth_index = 0;
	NAT_CLASSREF clsp=NULLVAL;

    EPGE_ENTRY_DBG(("core_BookingReminderHelper_setBookingCallback"));
    if (callbackObject == 0)
    {
        f_bookingCallbackObject = 0;
        f_bookingCallbackMethod = NULLVAL;
    }
    else
    {
        EPGE_DBG((" callback object is null "));
	 clsp = NAT_GET_OBJCLASSREF(env,callbackObject);
	 if(clsp != NULL)
	 {
        f_bookingCallbackObject = callbackObject;
		gEnv = env;
		#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
		#endif
		 f_bookingCallbackMethod= NAT_GET_METHOD(env, clsp, meth_index, "bookingReminderEvent", "(IILIIIIII)V");
	 }
	 else
 	{
	        f_bookingCallbackObject = 0;
	        f_bookingCallbackMethod = NULLVAL;
 	}
    }
    EPGE_EXIT_DBG(("core_BookingReminderHelper_setBookingCallback"));
}


/**
 * Step forward or backward to next service in list
 *
 * @param   NextPrev    IN      direction of step (NEXT/PREV)
 * @param   service     IN/OUT  current service on entry, modified with new service on return
 *
 * @return  TRUE on success, otherwise FALSE.
 * originated from Simon Kings JavaScript native methods for SI enquiries.
 */

static BOOLEAN GetServiceUpDown(UBYTE NextPrev, SERVICE_REF *service, BOOLEAN bMatchServiceType )
{

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION

    BOOLEAN     rc = FALSE;

    rc = APPMGRGetServiceUpDown((NextPrev == NEXT)?TRUE:FALSE, service, bMatchServiceType);

    return rc;

#else

    STATUS status;
    UBYTE       originalType;
    USHORT      originalChannel;
    UBYTE       currentType;
    USHORT      currentChannel;
    BOOLEAN     rc = FALSE;
    UBYTE       loopCount = 0;
    EPGE_ENTRY_DBG(("GetServiceUpDown"));

    if (APICommenceServiceEnquiry() == OK)
    {
        APPMGREnquiryGetServiceType(service, &originalType );
        APPMGREnquiryServiceRefToPseudoCh(service, &originalChannel, BAT );

        currentChannel = originalChannel;

        if( NextPrev == NEXT )
        {
            currentChannel++;
            if ( currentChannel > LAST_PSEUDO_CHANNEL ) currentChannel = FIRST_PSEUDO_CHANNEL;
        }
        else
        {
            /* PREV */
            currentChannel--;
            if ( currentChannel < FIRST_PSEUDO_CHANNEL ) currentChannel = LAST_PSEUDO_CHANNEL;
        }

        /* CQ14412 JS SI Enquiry cannot handle NextCh beyond 999
         * Extend LAST_PSEUDO_CHANNEL to 1999 (DBS use up to 1010)
         * loopCount: ensure we don't have some extreme pseudo channel that is outside
         * the LAST_PSEUDO_CHANNEL range resulting in an infinite loop.
         *
         * Case 1:
         * ch = 12345;
         * starts at 1, loop count = 0
         * gets to 1999, loop = 1
         *
         * Case 2:
         * ch = 100
         * starts at 101, loop = 0
         * gets to 1999, loop = 1, ch = 1
         * gets back round to 101 & exists.
         * want to keep LAST_PSEUDO_CHANNEL manageable to avoid hugh loops but big enough
         * to catch most cases.
         */
        while ( currentChannel != originalChannel )
        {
            SERVICE_REF ref;
            status = APIPseudoChToServiceRef(currentChannel, &ref, BAT );
            if (status == OK)
            {
                APPMGREnquiryGetServiceType(&ref, &currentType );

                /* If bMatchServiceType then we are looking for the next service of
                 * the same Service Type, otherwise just get the next service in the bouquet
                 */
                if ((!bMatchServiceType) || (currentType == originalType))
                {
                    /* found match */
                    rc = TRUE;
                    *service = ref;
                    break;
                }
            }

            if( NextPrev == NEXT )
            {
                currentChannel++;
                if ( currentChannel > LAST_PSEUDO_CHANNEL )
                {
                    currentChannel = FIRST_PSEUDO_CHANNEL;
                    loopCount++;
                }
            }
            else    /* PREV */
            {
                currentChannel--;
                if ( currentChannel < FIRST_PSEUDO_CHANNEL )
                {
                    currentChannel = LAST_PSEUDO_CHANNEL;
                    loopCount++;
                }
            }
        }

        if ((currentChannel == originalChannel) || (loopCount >= 2))
        {
            rc = FALSE;
        }

        APIFinishServiceEnquiry();
    }
    EPGE_EXIT_DBG(("GetServiceUpDown"));
    return rc;
#endif
}

/* Given a Java ServiceEnquiry object, fill it in with the service details. */
static void fillInServiceEnquiryObject (void *env, jobject jServiceEnquiry, SERVICE_REF ref)
{
    STATUS              status = ERROR;
    SERV_INFO           service_info;
    UBYTE               service_type;
    USHORT              pseudo_channel_number;
    jstring jtempname = 0;
    jstring jtempProvider = 0;
    jstring jtempNetworkName = 0;
    jstring jtempnat_url_string = 0;
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
    LOCATOR service_locator = {0};
    SERVICE_SUBSCRIPTION_STATUS srv_status = SERVICE_SUBSCRIPTION_STATUS_UNKNOWN;
#endif

    JAVA_SERVICE_ENQUIRY_OBJREF obj;

    EPGE_ENTRY_DBG(("fillInServiceEnquiryObject"));
    if(jServiceEnquiry != (jobject)0)
    {
        sprintf((char *)f_temp_sienq_buffer,
        "dvb://%04X.%04X.%04X",
        ref.original_network_id,
        ref.transport_stream_id,
        ref.service_id );
		
#ifdef FEATURE_CHANNEL_SUBSCRIPTION       
        service_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        service_locator.loc.srv_ref = ref;
#endif
        jtempnat_url_string = allocateJavaStringFromDVBString(env, f_temp_sienq_buffer);

        obj=(JAVA_SERVICE_ENQUIRY_OBJREF)NAT_GET_OBJREF(env,jServiceEnquiry);

        NAT_SET_OBJECT( env, obj, nat_url_string,"Ljava/lang/String;", jtempnat_url_string);

    status = APICommenceServiceEnquiry();
    if ( status == OK )
    {
        status = APPMGREnquiryGetServiceName(&ref, f_temp_sienq_buffer, MAX_SIENQ_TEXT_LEN);
        if (status == OK)
        {
        	jtempname = allocateJavaStringFromDVBString(env, f_temp_sienq_buffer);
        }

        status = APPMGREnquiryGetServiceProvider(&ref, f_temp_sienq_buffer, MAX_SIENQ_TEXT_LEN);
        if (status == OK)
        {
			jtempProvider = allocateJavaStringFromDVBString(env, f_temp_sienq_buffer);
        }



        status = APINetworkName(f_temp_sienq_buffer, MAX_SIENQ_TEXT_LEN);
        if (status == OK)
        {
           jtempNetworkName = allocateJavaStringFromDVBString(env, f_temp_sienq_buffer);

        }
			obj=(JAVA_SERVICE_ENQUIRY_OBJREF)NAT_GET_OBJREF(env,jServiceEnquiry);

			NAT_SET_OBJECT( env, obj, name,"Ljava/lang/String;", jtempname);
			NAT_SET_OBJECT( env, obj, provider,"Ljava/lang/String;", jtempProvider);
			NAT_SET_OBJECT( env, obj, networkName,"Ljava/lang/String;", jtempNetworkName);

        status = APPMGREnquiryGetServiceType(&ref, &service_type);
        if (status == OK)
        {
				NAT_SET_INT(env, obj, serviceType, (jint)service_type);
        }

        status = APPMGREnquiryGetServiceInfo(&ref, &service_info);
        if (status == OK)
        {
				NAT_SET_INT(env, obj, eitPfFlag, service_info.eitpf_flag);
				NAT_SET_INT(env, obj, eitScFlag, service_info.eitsc_flag) ;
				NAT_SET_INT(env, obj, freeCaMode, service_info.free_ca_mode) ;
        }



        status = APPMGREnquiryServiceRefToPseudoCh(&ref, &pseudo_channel_number, BAT);
        if ( status != OK )
        {
            status = APPMGREnquiryServiceRefToPseudoCh(&ref, &pseudo_channel_number, NIT);
        }
        if (status == OK)
        {
				NAT_SET_INT(env, obj, pseudoChannelNumber, pseudo_channel_number);
        }
        APIFinishServiceEnquiry();
		
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
        status = ENGAPICaServiceMappingGetServiceCAStatus(&service_locator, &srv_status);
        if (status == OK)
        {
            if (srv_status == SERVICE_SUBSCRIPTION_STATUS_FREE)
            {
                srv_status = SERVICE_SUBSCRIPTION_STATUS_AUTHORIZED;
            }
            NAT_SET_INT(env, obj, subscriptionStatus, srv_status);
        }
#endif
    }
	}
    EPGE_EXIT_DBG(("fillInServiceEnquiryObject"));
}

/* channel: Pseudo channel to get details of. channel has special cases as follows:
-1 fill with current service details
-2 fill with details of next pseudo channel numbers service of same type
-3 fill with details of previous pseudo channel numbers service of same type
-4 fill with details of last EPG service
-5 fill with details of next pseudo channel numbers service of any type
-6 fill with details of previous pseudo channel numbers service of any type

return values :
0 OK
*/
NATEXPORT jint NATCALL Java_com_nds_core_ServiceEnquiry_natGetServiceDetails(NatEnv *env, jobject jServiceEnquiry, jint jPseudoChannelID)
{
    STATUS              status = ERROR;
    SERVICE_REF         ref;
    SERVICE_STATUS      sstatus;
    jint                ret = 1;
    TAG                 tempConn;

    if(jServiceEnquiry != (jobject)0)
    {
        JAVA_SERVICE_ENQUIRY_OBJREF JAVA_ServiceEnquiry = (JAVA_SERVICE_ENQUIRY_OBJREF)NAT_GET_OBJREF(env,jServiceEnquiry);
        EPGE_ENTRY_DBG(("core_ServiceEnquiry_natGetServiceDetails"));
        if (JAVA_ServiceEnquiry != NULLVAL)
        {
            switch (jPseudoChannelID)
            {
                case -1:
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
                    f_subscribed_service_request_flag = FALSE;
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */
                    /* Get details of current service */
                    APPMGRGetCurrentXConnection (&tempConn);
                    status = APPMGRServiceCurrentServiceStatus(&ref, &sstatus, tempConn);
                    break;

                case -2:
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
                    if (f_subscribed_service_request_flag == TRUE)
                    {
                        EPGE_DBG(("f_subscribed_list.current_refered_index=%d",f_subscribed_list.current_refered_index));
                        f_subscribed_list.current_refered_index++;
                        if (f_subscribed_list.current_refered_index < f_subscribed_list.subscribed_service_cnt)
                        {
                            ref = f_subscribed_list.service_list[f_subscribed_list.current_refered_index];
                            status = OK;
                        }
                        else
                        {
                            f_subscribed_list.current_refered_index--;
                            status = ERROR;
                        }
                    }
                    else
                    {
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */
                    /* Get details of service associated with next pseudo channel */
                    status = APIPseudoChToServiceRef((USHORT)NAT_GET_INT(env, JAVA_ServiceEnquiry, pseudoChannelNumber), &ref, BAT);
                    if (status != OK)
                    {
                        /* If BAT lookup failed, try the NIT */
                        EPGE_DBG((" BAT lookup failed. trying for NIT "));
                        status = APIPseudoChToServiceRef((USHORT)NAT_GET_INT(env, JAVA_ServiceEnquiry, pseudoChannelNumber), &ref, NIT);
                    }
                    GetServiceUpDown(NEXT, &ref, TRUE);
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
                    }
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */
                    break;

                case -3:
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
                    if (f_subscribed_service_request_flag == TRUE)
                    {
                        if (f_subscribed_list.current_refered_index > 0)
                        {
                            f_subscribed_list.current_refered_index--;
                            ref = f_subscribed_list.service_list[f_subscribed_list.current_refered_index];
                            status = OK;
                        }
                        else
                        {
                            status = ERROR;
                        }
                    }
                    else
                    {
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */
                    /* Get details of service associated with previous pseudo channel */
                    status = APIPseudoChToServiceRef((USHORT)NAT_GET_INT(env, JAVA_ServiceEnquiry, pseudoChannelNumber), &ref, BAT);
                    if (status != OK)
                    {
                        /* If BAT lookup failed, try the NIT */
                        EPGE_DBG((" BAT lookup failed. trying for NIT "));
                        status = APIPseudoChToServiceRef((USHORT)NAT_GET_INT(env, JAVA_ServiceEnquiry, pseudoChannelNumber), &ref, NIT);
                    }
                    GetServiceUpDown(PREV, &ref, TRUE);
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
                    }
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */
                    break;

                case -4:
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
                    if (f_subscribed_service_request_flag == TRUE)
                    {
                        status = ERROR;
                    }
                    else
                    {
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */
                    /* Get details of last EPG service */
                    status = APPMGREnquireLastEPGServiceViewed( &ref );
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
                    }
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */
                    break;

                case -5:
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
                    if (f_subscribed_service_request_flag == TRUE)
                    {
                        status = ERROR;
                    }
                    else
                    {
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */
                    /* Get details of service associated with next pseudo channel */
                    status = APIPseudoChToServiceRef((USHORT)NAT_GET_INT(env, JAVA_ServiceEnquiry, pseudoChannelNumber), &ref, BAT);
                    if (status != OK)
                    {
                        /* If BAT lookup failed, try the NIT */
                        EPGE_DBG((" BAT lookup failed. trying for NIT "));
                        status = APIPseudoChToServiceRef((USHORT)NAT_GET_INT(env, JAVA_ServiceEnquiry, pseudoChannelNumber), &ref, NIT);
                    }
                    GetServiceUpDown(NEXT, &ref, FALSE);
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
                    }
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */
                    break;

                case -6:
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
                    if (f_subscribed_service_request_flag == TRUE)
                    {
                        status = ERROR;
                    }
                    else
                    {
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */
                    /* Get details of service associated with previous pseudo channel */
                    status = APIPseudoChToServiceRef((USHORT)NAT_GET_INT(env, JAVA_ServiceEnquiry, pseudoChannelNumber), &ref, BAT);
                    if (status != OK)
                    {
                        /* If BAT lookup failed, try the NIT */
                        EPGE_DBG((" BAT lookup failed. trying for NIT "));
                        status = APIPseudoChToServiceRef((USHORT)NAT_GET_INT(env, JAVA_ServiceEnquiry, pseudoChannelNumber), &ref, NIT);
                    }
                    GetServiceUpDown(PREV, &ref, FALSE);
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
                    }
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */
                    break;

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
                case SUBSCRIBED_SERVICE:
                    f_subscribed_service_request_flag = TRUE;
                    status = CreateSubscribedBATServiceList();
                    if (status == OK)
                    {
                        f_subscribed_list.current_refered_index = 0;
                        ref = f_subscribed_list.service_list[0];
                    }
                    break;
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */

                default:
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
                    f_subscribed_service_request_flag = FALSE;
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */
                    /* Get details of specified pseudo channels service. Look in the BAT first */
                    status = APIPseudoChToServiceRef((USHORT)jPseudoChannelID, &ref, BAT);
                    if (status != OK)
                    {
                        /* If BAT lookup failed, try the NIT */
                        EPGE_DBG((" BAT lookup failed. trying for NIT "));
                        status = APIPseudoChToServiceRef((USHORT)jPseudoChannelID, &ref, NIT);
                    }
                    break;
            }

            if (status == OK)
            {
                fillInServiceEnquiryObject (env, jServiceEnquiry, ref);
                ret = 0;
            }
            else
            {
                EPGE_DBG((" lookup failed "));
                ret = 1;
            }
        }
    }
    EPGE_EXIT_DBG(("core_ServiceEnquiry_natGetServiceDetails"));
    return ret;
}

/* Fill in the service objects fields with details of the first
   service of the specified type.
   return 0 on success
*/
NATEXPORT jint NATCALL Java_com_nds_core_ServiceEnquiry_natGetFirstOfType(NatEnv *env, jobject jServiceEnquiry, jint type)
{
    SERVICE_REF             ref;
    STATUS                  status;
    jint ret;
    EPGE_ENTRY_DBG(("core_ServiceEnquiry_natGetFirstOfType"));
    status = APIServiceRef((UBYTE)type, 0, &ref );
    if (status == OK)
    {
        fillInServiceEnquiryObject (env, jServiceEnquiry, ref);
        ret = 0;
    }
    else
    {
        ret = 1;
    }
    EPGE_EXIT_DBG(("core_ServiceEnquiry_natGetFirstOfType"));
    return ret;
}

/*
@param pseudoChannelNumber - channel to enquire about event on
@param next - true=get next event, false=get current event
@param eventObj - the natServiceEvent object to be filled in
@param secsSinceEpoch - the date of the event to get
@param natEventID - the eventID of the event that was acquired
@return 0 on success
*/
NATEXPORT jint NATCALL Java_com_nds_core_ServiceEnquiry_natGetEventInformationWithID(NatEnv *env, jclass thisClass, jint pseudoChannelNum, jboolean next, jobject natServiceEvent, jlong date, jobject natEventID, jobject natContentIdentifier)
{
    jint rc;
    EPGE_ENTRY_DBG(("core_ServiceEnquiry_natGetEventInformationWithID"));
    rc =getEventInformation (env,
                                pseudoChannelNum,
                                next,
                                natServiceEvent,
                                date,
                                natEventID,
                                natContentIdentifier);
    EPGE_DBG((" core_ServiceEnquiry_natGetEventInformationWithID => returning %d\n ", rc));
    EPGE_EXIT_DBG(("core_ServiceEnquiry_natGetEventInformationWithID"));
    return rc;
}

    /*donot use, donot modify and donot delete above native function*/
    /*above native function is kept to support compatibility for non-incremental fdrs built against vmengine 2.0.7A or earlier*/
/*
@param pseudoChannelNumber - channel to enquire about event on
@param next true - get next event, false=get current event
@param eventObj - the natServiceEvent object to be filled in
@param secsSinceEpoch - the date of the event to get
@return 0 on success
*/
NATEXPORT jint NATCALL Java_com_nds_core_ServiceEnquiry_natGetEventInformation(NatEnv *env, jclass thisClass, jint pseudoChannelNum, jboolean next, jobject natServiceEvent, jlong date)
{
    JAVA_NAT_SERVICE_EVENT_OBJREF JAVA_NatServiceEvent;
	GENRE_SCH_GRID_EVENT    grid_event;
    NDS_TIME                nds_date_time;
    STATUS                  status;
    SERVICE_REF             ref;
    struct tm               ansi_time;
    UBYTE                   desc_len;
    jint                    ret = 1;    /* default to bad return */
    jstring temp_string = 0;
    jlong temp_long = {0};

    if(natServiceEvent!= (jobject)0)
    {
	JAVA_NatServiceEvent = (JAVA_NAT_SERVICE_EVENT_OBJREF)NAT_GET_OBJREF(env, natServiceEvent);
    /* Convert the java long to an NDS date time - use a long as java int is signed, a long can
       be used to represent the same range as a native unsigned long */
     NDS_COMM_ConvertJavaTimeToNDSTime(NAT_GET_LONG_LO(date), &nds_date_time);

    /* Fill in the grid event struct with the date of the event we want info on */
    grid_event.event_start_day  = nds_date_time.mjd;
    grid_event.event_start_time = nds_date_time.mutc;
    grid_event.event_name = f_temp_sienq_buffer;
    grid_event.event_id = 0;

    /* Find the service reference of the passed pseudo channel number */
    status = APIPseudoChToServiceRef((USHORT)pseudoChannelNum, &ref, BAT);
    if (status != OK)
    {
        /* If BAT lookup failed, try the NIT */
        status = APIPseudoChToServiceRef((USHORT)pseudoChannelNum, &ref, NIT);
    }
    if (status == OK)
    {
        /* Do the event lookup */
		/* SK: Abstracted through app manager to cope with api3/4 differences
         * status = APIGenreSchGridEvent(ref, (UBYTE)next, MAX_SIENQ_TEXT_LEN, &grid_event);
         */
        status = APPMGRGenreSchEventEnq(&ref, (UBYTE)next, MAX_SIENQ_TEXT_LEN, &grid_event);
        if (status == OK)
        {
            /* Fill in the Java object */
	     temp_string = allocateJavaStringFromDVBString(env, grid_event.event_name);
	     NAT_SET_OBJECT(env, JAVA_NatServiceEvent, name, "Ljava/lang/String;", temp_string);
            /* COnvert the NDS date&time to secs since epoch */
            nds_date_time.mjd = grid_event.event_start_day;
            nds_date_time.mutc = grid_event.event_start_time;
            APIConvertNdsTimeToAnsiTime(&nds_date_time, &ansi_time);
	     NAT_SET_LONG_VAL(temp_long,0,(u32)mktime(&ansi_time));
	     NAT_SET_LONG(env, JAVA_NatServiceEvent, date, temp_long);
	     NAT_SET_INT(env, JAVA_NatServiceEvent, rating, grid_event.event_rating);
	     NAT_SET_INT(env, JAVA_NatServiceEvent, content, grid_event.event_content);
	     NAT_SET_INT(env, JAVA_NatServiceEvent, seconds, grid_event.event_duration);

            /* Now look up the event description */
            desc_len = MAX_SIENQ_TEXT_LEN;
            status = APPMGREnquirySchEventDescription( &ref,
                                             grid_event.event_id,
                                             &nds_date_time,
                                             f_temp_sienq_buffer,
                                             &desc_len,
                                             TRUE);
            if (status == OK)
            {
		     temp_string = allocateJavaStringFromDVBString(env, f_temp_sienq_buffer);
       	     NAT_SET_OBJECT(env, JAVA_NatServiceEvent, description, "Ljava/lang/String;", temp_string);
                /* Return good status if we managed to get all details */
                ret = 0;
            }
            }
        }
    }
    return ret;
}

jlong convertByteArrayToLong(UBYTE *array_ptr)
{
    jlong ret_value = {0};
    ULONG hi = (ULONG)array_ptr[4];
    ULONG lo = (((ULONG)array_ptr[3]) << 24)  |
            (((ULONG)array_ptr[2]) << 16)         |
            (((ULONG)array_ptr[1]) << 8)      |
            ((ULONG)array_ptr[0]);

      NAT_SET_LONG_VAL(ret_value, hi, lo);

    return ret_value;
}

static jint getEventInformation(NatEnv *env, jint pseudoChannelNum, jboolean next, jobject natServiceEvent, jlong date, jobject natEventID, jobject natContentIdentifier)
{
    GENRE_SCH_GRID_EVENT    grid_event;
    NDS_TIME                nds_date_time;
    STATUS                  status;
    SERVICE_REF             ref;
    UBYTE                   desc_len;
    jint                    ret = 1;    /* default to bad return */

	jstring jtempName = 0;
	jstring jtempdescription = 0;
	jlong temp_long = {0};
	NAT_INT_OBJREF pEventID = NULLVAL;
	NAT_LONG_OBJREF pContentIdentifier = NULLVAL;
	JAVA_NAT_SERVICE_EVENT_OBJREF JAVA_NatServiceEvent;
	if(natServiceEvent != (jobject)0)
	{
    /* Convert the java long to an NDS date time - use a long as java int is signed, a long can
       be used to represent the same range as a native unsigned long */
		NDS_COMM_ConvertJavaTimeToNDSTime(NAT_GET_LONG_LO(date), &nds_date_time);

    /* Fill in the grid event struct with the date of the event we want info on */
    grid_event.event_start_day  = nds_date_time.mjd;
    grid_event.event_start_time = nds_date_time.mutc;
    grid_event.event_name = f_temp_sienq_buffer;
    grid_event.event_id = 0;

    /* Find the service reference of the passed pseudo channel number */
    status = APIPseudoChToServiceRef((USHORT)pseudoChannelNum, &ref, BAT);
    if (status != OK)
    {
        /* If BAT lookup failed, try the NIT */
        EPGE_DBG((" BAT lookup failed. trying for NIT "));
        status = APIPseudoChToServiceRef((USHORT)pseudoChannelNum, &ref, NIT);
    }
    if (status == OK)
    {
        /* Do the event lookup */
        /* SK: Abstracted through app manager to cope with api3/4 differences
         * status = APIGenreSchGridEvent(ref, (UBYTE)next, MAX_SIENQ_TEXT_LEN, &grid_event);
         */
        status = APPMGRGenreSchEventEnq(&ref, (UBYTE)next, MAX_SIENQ_TEXT_LEN, &grid_event);
        if (status == OK)
        {
            /* Fill in the Java object */

			jtempName = allocateJavaStringFromDVBString(env, grid_event.event_name);
				JAVA_NatServiceEvent = (JAVA_NAT_SERVICE_EVENT_OBJREF)NAT_GET_OBJREF(env, natServiceEvent);
				NAT_SET_OBJECT( env, JAVA_NatServiceEvent, name,"Ljava/lang/String;", jtempName);
            /* COnvert the NDS date&time to secs since epoch */
            nds_date_time.mjd = grid_event.event_start_day;
            nds_date_time.mutc = grid_event.event_start_time;
 				NAT_SET_LONG_VAL(temp_long, 0,NDS_COMM_ConvertNDSTimeToJavaTime(&nds_date_time));
				NAT_SET_LONG(env, JAVA_NatServiceEvent, date, temp_long );
				NAT_SET_INT(env, JAVA_NatServiceEvent, rating, grid_event.event_rating);
				NAT_SET_INT(env, JAVA_NatServiceEvent, genre, grid_event.event_genre);
				NAT_SET_INT(env, JAVA_NatServiceEvent, content, grid_event.event_content);
				NAT_SET_INT(env, JAVA_NatServiceEvent, seconds, grid_event.event_duration);

				if (natEventID != (jobject)0)
            {
					pEventID=(NAT_INT_OBJREF)NAT_GET_OBJREF(env, natEventID);
					NAT_SET_INT(env, pEventID,value, (jint)(grid_event.event_id));
            }
				else
				{
					EPGE_DBG(("getEventInformation -> invalid object passed \n"));
				}

            /* Now look up the event description */
            desc_len = MAX_SIENQ_TEXT_LEN;
            status = APPMGREnquirySchEventDescription( &ref,
                                             grid_event.event_id,
                                             &nds_date_time,
                                             f_temp_sienq_buffer,
                                             &desc_len,
                                             TRUE);
            if (status == OK)
            {
				jtempdescription = allocateJavaStringFromDVBString(env, f_temp_sienq_buffer);
					JAVA_NatServiceEvent = (JAVA_NAT_SERVICE_EVENT_OBJREF)NAT_GET_OBJREF(env, natServiceEvent);
					NAT_SET_OBJECT( env, JAVA_NatServiceEvent, description,"Ljava/lang/String;", jtempdescription);
					NAT_SET_OBJECT( env, JAVA_NatServiceEvent, name,"Ljava/lang/String;", jtempName);
 			NAT_SET_LONG_VAL(temp_long, 0,NDS_COMM_ConvertNDSTimeToJavaTime(&nds_date_time));
			NAT_SET_LONG(env, JAVA_NatServiceEvent, date, temp_long);
					NAT_SET_INT(env, JAVA_NatServiceEvent, rating, grid_event.event_rating);
					NAT_SET_INT(env, JAVA_NatServiceEvent, genre, grid_event.event_genre);
					NAT_SET_INT(env, JAVA_NatServiceEvent, content, grid_event.event_content);
					NAT_SET_INT(env, JAVA_NatServiceEvent, seconds, grid_event.event_duration);
                /* Return good status if we managed to get all details */
                ret = 0;
            }
            if(grid_event.event_content & CONTENT_BIT_IS_IPPV_FLAG)
            {
                APPMGR_GET_CONTENT_IDENTIFIER_DATA data = {{0}};
                data.service_reference = ref;
                data.event_id = grid_event.event_id;
                status = APPMGRInvokeOperation(APPMGR_CB_GET_CONTENT_IDENTIFIER , (void*)&data);
                if(status == OK)
                {
						if(natContentIdentifier != (jobject)0)
						{
							pContentIdentifier=(NAT_LONG_OBJREF)NAT_GET_OBJREF(env, natContentIdentifier);
							NAT_SET_LONG(env, pContentIdentifier, value,convertByteArrayToLong(data.content_identifier));
                }
						else
						{
							EPGE_DBG(("getEventInformation -> invalid object passed \n"));
            }
					}
        }
			}
		}
	}
	else
	{
		EPGE_DBG(("getEventInformation -> invalid object passed \n"));
    }
    return ret;
}

#endif /*DIRECTV*/

NATEXPORT jint NATCALL Java_com_nds_core_ServiceEvent_natStartEPGBookingProcess(NatEnv *env, jobject jthis, jint pseudoCh, jint eventID)
{
    SERVICE_REF serviceRef;
    STATUS      status;

    EPGE_ENTRY_DBG(("core_ServiceEvent_natStartEPGBookingProcess"));
    /* Find the service reference of the passed pseudo channel number */
    status = APIPseudoChToServiceRef((USHORT)pseudoCh, &serviceRef, BAT);
    if (status != OK)
    {
        /* If BAT lookup failed, try the NIT */
        status = APIPseudoChToServiceRef((USHORT)pseudoCh, &serviceRef, NIT);
    }
    if (status == OK)
    {
        /* Store details of the event to book */
        memcpy(&f_bookingServiceRef, &serviceRef, sizeof(SERVICE_REF));
        f_bookingEventId = (USHORT)eventID;

        /* Send ourselves a marker event to start the EPG booking process */
        status = APISetMarkerEvent(MARKER_START_EPG_BOOKING_PROCESS);
    }

    EPGE_EXIT_DBG(("core_ServiceEvent_natStartEPGBookingProcess"));
    return (status == OK) ? (jint)0 : (jint)1;
}

/*****************************************************************************
*
* Function Name : Java_com_nds_core_ServiceEnquiry_enableBookingReminders
* Description   : Alerts the EPG that we're interested in reminders, or not
*
* Parameters    : jboolean enable - TRUE to enable FALSE to disable
*
* Returns       : nothing
*
*****************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_ServiceEnquiry_enableBookingReminders(NatEnv * env, jclass thisClass, jboolean enable)
{
    BOOLEAN bEnable = (enable == NAT_TRUE) ? TRUE : FALSE;

    EPGE_ENTRY_DBG(("core_ServiceEnquiry_enableBookingReminders"));
    EPGE_DBG((" core_ServiceEnquiry_enableBookingReminders => enable = %d\n ", bEnable));
    APPMGRInvokeOperation(APPMGR_CB_BOOK_ENABLEREMINDERS, (void *)&bEnable);
    EPGE_EXIT_DBG(("core_ServiceEnquiry_enableBookingReminders"));
}


#ifndef DIRECTV

/*****************************************************************************
*
* Function Name : Java_com_nds_core_ServiceEnquiry_getCurrentServiceBlockStatus
* Description   : Determines whether the current service is blocked.
*
* Parameters    : env - Pointer to run time environment
* Changes       :
* Returns       : OK if successful;
*
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_ServiceEnquiry_getCurrentServiceBlockStatus(NatEnv *env, jclass thisClass)
{
	STATUS status;
	BOOLEAN isBlocked;
	jint ret = 1;

	JAVA_SERVICE_ENQUIRY_FIELD_LAYOUT_CLASSREF theClass;

	EPGE_ENTRY_DBG(("core_ServiceEnquiry_getCurrentServiceBlockStatus"));
	/* Get a pointer to the object class so that we can access private
	static fields that are used to return values */

#ifndef FEATURE_STANDARD_JNI
	thisClass =  ((Globals *)env)->methp->owner_cls;
#endif
	theClass = (JAVA_SERVICE_ENQUIRY_FIELD_LAYOUT_CLASSREF)NAT_GET_CLASS_STATIC_BUFFER(env, thisClass);
	status = APPMGRIsCurrentServiceBlocked(&isBlocked);

	if (status == OK)
	{
		NAT_SET_STATIC_BOOLEAN(env, theClass, returnBool, isBlocked ? NAT_TRUE : NAT_FALSE);
		ret = 0;
	}

	EPGE_DBG((" core_ServiceEnquiry_getCurrentServiceBlockStatus => returning = %d\n ", ret));
	EPGE_EXIT_DBG(("core_ServiceEnquiry_getCurrentServiceBlockStatus"));
	return ret;
}


/*****************************************************************************
*
* Function Name : Java_com_nds_core_ServiceEnquiry_doNativeAction
* Description   : Generic interface for requesting that a particular action be
*                 performed by the native implementation of the ServiceEnquiry
*                 class.
*
* Parameters    : IN : env    - Pointer to run time environment
*                 IN : action - Action to perform. The top 16 bits of this
*                               integer specify an action ID - this describes
*                               the type of action to perform. The bottom 16
*                               bits of this integer specify an entity ID
*                               (if applicable) - this indicates an entity
*                               that should be associated with the action.
* Changes       :
* Returns       : Data value (if a value is to be returned) or -1 if
*                 unsuccessful
*
*****************************************************************************
*
* The following entity IDs are supported:
*
* Entity              | Entity ID
* --------------------|----------
* Video component     | 0x01
* Audio component     | 0x02
* DSMCC component     | 0x03
* Data component      | 0x04
* Subtitles component | 0x05
* Teletext component  | 0x06
*
* The following action IDs are supported:
*
* Action                     | Action ID | Entity IDs applicable for action
* ---------------------------|-----------|-----------------------------------
* Get component status       | 0x01      | 0x01, 0x02, 0x03, 0x04, 0x05, 0x06
* Get current service status | 0x02      | N/A
* Enable a component         | 0x03      | 0x01, 0x02, 0x03, 0x04, 0x05, 0x06
* Disable a component        | 0x04      | 0x01, 0x02, 0x03, 0x04, 0x05, 0x06
*
* NOTE: Do not change existing data IDs. Data IDs should only be added.
*
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_ServiceEnquiry_doNativeAction(NatEnv *env, jclass thisClass, jint action)
{
    jint ret = -1;
    STATUS status;
    SERVICE_REF serviceRef;
    COMPONENT_TYPE componentType;
    COMPONENT_STATUS componentStatus;
    SERVICE_STATUS serviceStatus;
    TAG xConnection;
    SHORT actionId;
    SHORT entityId;
    EPGE_ENTRY_DBG(("core_ServiceEnquiry_doNativeAction"));
    APPMGRGetCurrentXConnection(&xConnection);

    actionId = (SHORT)(action >> 16);
    entityId = (SHORT)action;

    switch(actionId)
    {
        case ACTION_GET_COMPONENT_STATUS:

            status = entityIdToCoreComponentType(entityId, &componentType);

            if (status == OK)
            {
                status = APPMGRServiceCurrentComponentStatus(&serviceRef, componentType, &componentStatus, xConnection);

                if (status == OK)
                {
                    coreComponentStatusToJavaValue(componentStatus, &ret);
                }
            }
            break;

        case ACTION_GET_SERVICE_STATUS:

            status = APPMGRServiceCurrentServiceStatus(&serviceRef, &serviceStatus, xConnection);

            if (status == OK)
            {
                coreServiceStatusToJavaValue(serviceStatus, &ret);
            }
            break;

        case ACTION_ENABLE_COMPONENT:

            status = entityIdToCoreComponentType(entityId, &componentType);

            if (status == OK)
            {
                APPMGRServiceEnableComponent(componentType, TRUE, xConnection);
            }
            break;

        case ACTION_DISABLE_COMPONENT:

            status = entityIdToCoreComponentType(entityId, &componentType);

            if (status == OK)
            {
                APPMGRServiceEnableComponent(componentType, FALSE, xConnection);
            }
            break;

        default:
            break;
    }
    EPGE_EXIT_DBG(("core_ServiceEnquiry_doNativeAction"));
    return ret;
}

/*****************************************************************************
*
* Function Name : coreServiceStatusToJavaValue
* Description   : Converts a Core service status to an equivalent Java value
*                 from the com.nds.core.ServiceEnquiry class.  The following
*                 Java values are supported:
*
*                 ServiceEnquiry.RS_OK      (0)
*                 ServiceEnquiry.RS_WAITING (1)
*                 ServiceEnquiry.RS_ERROR   (2)
*
* Parameters    : IN  : coreServiceStatus - Core service status to convert
*                 OUT : javaServiceStatus - Pointer to a jint to return the
*                                           equivalent Java value
* Changes       :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
static STATUS coreServiceStatusToJavaValue(SERVICE_STATUS coreServiceStatus,
                                           jint *javaServiceStatus)
{
    STATUS status = OK;

    switch(coreServiceStatus)
    {
        /* ServiceEnquiry.RS_OK */
        case SS_SERVICE_RUNNING:
            *javaServiceStatus = 0;
            break;

        /* ServiceEnquiry.RS_WAITING */
        case SS_STARTUP:
        case SS_AWAITING_SIGNAL_LOCK:
        case SS_AWAITING_SERVICE_INFORMATION:
            *javaServiceStatus = 1;
            break;

        /* ServiceEnquiry.RS_ERROR */
        case SS_NO_SIGNAL_LOCK:
        case SS_NO_SERVICE_SELECTED:
        case SS_SERVICE_UNAVAILABLE:
            *javaServiceStatus = 2;
            break;

        default:
            status = ERROR;
            break;
    }
    return status;
}

/*****************************************************************************
*
* Function Name : coreComponentStatusToJavaValue
* Description   : Converts a Core component status to an equivalent Java value
*                 from the com.nds.core.ServiceEnquiry class.  The following
*                 Java values are supported:
*
*                 ServiceEnquiry.RS_OK      (0)
*                 ServiceEnquiry.RS_WAITING (1)
*                 ServiceEnquiry.RS_ERROR   (2)
*                 ServiceEnquiry.RS_TIMEOUT   (3)
*
* Parameters    : IN  : coreComponentStatus - Core component status to convert
*                 OUT : javaComponentStatus - Pointer to a jint to return the
*                                             equivalent Java value
* Changes       :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
static STATUS coreComponentStatusToJavaValue(COMPONENT_STATUS coreComponentStatus,
                                             jint *javaComponentStatus)
{
    STATUS status = OK;

    switch(coreComponentStatus)
    {
        /* ServiceEnquiry.RS_OK */
        case CS_RUNNING:
            *javaComponentStatus = 0;
            break;

        /* ServiceEnquiry.RS_WAITING */
        case CS_AWAITING_CW_VALID:
        case CS_WAITING_RUNNING:
            *javaComponentStatus = 1;
            break;

        /* ServiceEnquiry.RS_ERROR */
        case CS_NOT_RUNNING:
        case CS_DESCRAMBLE_FAIL:
            *javaComponentStatus = 2;
            break;
        case CS_RUNNING_TIMEOUT:
            *javaComponentStatus = 3;
            break;
        default:
            status = ERROR;
            break;

    }
    return status;
}

/*****************************************************************************
*
* Function Name : coreComponentTypeToJavaValue
* Description   : Converts a Core component type to an equivalent Java value
*                 from the com.nds.core.ServiceEnquiry class.  The following
*                 Java values are supported:
*
*                 ServiceEnquiry.CT_VIDEO     (0)
*                 ServiceEnquiry.CT_AUDIO     (1)
*                 ServiceEnquiry.CT_DSMCC     (2)
*                 ServiceEnquiry.CT_DATA      (3)
*                 ServiceEnquiry.CT_SUBTITLES (4)
*                 ServiceEnquiry.CT_TELETEXT  (5)
*
* Parameters    : IN  : coreComponentType - Core component type
*                 OUT : javaComponentType - Pointer to a jint to return the
*                                           equivalent Java value.
*
* Changes       :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
static STATUS coreComponentTypeToJavaValue(COMPONENT_TYPE coreComponentType,
                                           jint *javaComponentType)
{
    STATUS status = OK;

    switch(coreComponentType)
    {
        case CT_VIDEO:
            *javaComponentType = 0;
            break;

        case CT_AUDIO:
            *javaComponentType = 1;
            break;

        case CT_DSMCC:
            *javaComponentType = 2;
            break;

        case CT_DATA:
            *javaComponentType = 3;
            break;

        case CT_SUBTITLES:
            *javaComponentType = 4;
            break;

        case CT_TELETEXT:
            *javaComponentType = 5;
            break;

        default:
            status = ERROR;
            break;
    }
    return status;
}

/*****************************************************************************
*
* Function Name : entityIdToCoreComponentType
* Description   : Converts an entity ID supported by the generic
*                 doNativeAction() to a Core component type.
*
* Parameters    : IN  : entityId      - Entity ID
*                 OUT : componentType - Pointer to a component type to return
*                                       the Core component type
* Changes       :
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
static STATUS entityIdToCoreComponentType(SHORT entityId, COMPONENT_TYPE *componentType)
{
    STATUS status = OK;

    switch(entityId)
    {
        case ENTITY_VIDEO_COMPONENT:
            *componentType = CT_VIDEO;
            break;

        case ENTITY_AUDIO_COMPONENT:
            *componentType = CT_AUDIO;
            break;

        case ENTITY_DSMCC_COMPONENT:
            *componentType = CT_DSMCC;
            break;

        case ENTITY_DATA_COMPONENT:
            *componentType = CT_DATA;
            break;

        case ENTITY_SUBTITLES_COMPONENT:
            *componentType = CT_SUBTITLES;
            break;

        case ENTITY_TELETEXT_COMPONENT:
            *componentType = CT_TELETEXT;
            break;

        default:
            status = ERROR;
            break;
    }
    return status;
}

/*****************************************************************************
*
* Function Name : BookingMarkerHandler
* Description   : Marker event handler.
*
* Arguments     : IN: event   - Event ID
*                 IN: payload - Event payload
* Modifies      :
* Returns       : OK always
*
*****************************************************************************/
STATUS BookingMarkerHandler(ULONG event, void *payload)
{
    PL_MARKER *pl = (PL_MARKER *)payload;

    switch(pl->marker)
    {
        case MARKER_START_EPG_BOOKING_PROCESS:

           {
                STATUS status;

            /* Start the EPG booking process */
            status = APPMGRStartEPGBookingProcess(&f_bookingServiceRef,
                                                  f_bookingEventId);

            if (status != OK)
            {
                EPGE_DBG(("Failed to start EPG booking process (dvb://%X.%X.%X, Event ID: %d)\n",
                          f_bookingServiceRef.original_network_id,
                          f_bookingServiceRef.transport_stream_id,
                          f_bookingServiceRef.service_id,
                          f_bookingEventId));
            }
            else
            {
                EPGE_DBG(("Started EPG booking process (dvb://%X.%X.%X, Event ID: %d)\n",
                          f_bookingServiceRef.original_network_id,
                          f_bookingServiceRef.transport_stream_id,
                          f_bookingServiceRef.service_id,
                          f_bookingEventId));
            }
           }
            break;

        case MARKER_BOOKING_REMINDER:

            {
                STATUS status;

            status = HandleBookingReminder();
            if (status != OK)
            {
                EPGE_DBG(("Java failed to handle a booking reminder\n"));
            }
            else
            {
                EPGE_DBG(("Java successfully handled a booking reminder\n"));
            }
            }
        default:
            break;
    }
    return OK;
}

#endif /*DIRECTV*/

/*****************************************************************************
*
* Function Name : HandleBookingReminder
* Description   : Called when a Booking Reminder marker event is received.
*                 Takes a reminder from the list, extracts the information and
*                 passes it all to the bookingReminderEvent method of the
*                 BookingReminderHandler class.
* Parameters    : None
* Changes       : Retrives a reminder from the list
* Returns       : OK        - event handled successfully
*                 ERROR     - event not handled
*
*****************************************************************************/
static STATUS HandleBookingReminder(void)
{
#ifndef FEATURE_STANDARD_JNI
    i32 ret;
#endif
    APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA reminder_data;
    jlong date = {0};
    NDS_TIME nds_date_time;
    char *name, *description;
    UBYTE desc_len;
    unsigned short pseudo_channel_number;
    STATUS status = ERROR;

    /* If we have an iVG object with the onStatusEvent handler defined */
    if (f_bookingCallbackMethod != NULL)
    {
        if (APPMGRRetrieveBookingReminder(&reminder_data) == OK)
        {
            /* Convert the NDS date&time to secs since epoch */
            nds_date_time.mjd = reminder_data.event.event_start_day;
            nds_date_time.mutc = reminder_data.event.event_start_time;
	     NAT_SET_LONG_VAL(date,0,NDS_COMM_ConvertNDSTimeToJavaTime(&nds_date_time));
            status = APPMGREnquiryServiceRefToPseudoCh(&reminder_data.service_ref, &pseudo_channel_number, BAT);
            if ( status != OK )
            {
                status = APPMGREnquiryServiceRefToPseudoCh(&reminder_data.service_ref, &pseudo_channel_number, NIT);
            }
            if (status == OK)
            {
                /* We can't create java string objects here because we don't have a pointer
                 * to the java environment. So we're going to allocate some memory to store
                 * strings in then pass the pointers to this memory to java (as an int
                 * reference). The java app will then call getStringFromRef which will get
                 * an environment pointer so it can allocate java strings, pass them back
                 * and free our memory. It's a bit convoluted but the alternative would be
                 * to just grab the global, which as well as being nasty will break if
                 * there is ever more than one VM or one thread. */
                name = PDalloc(APPMGR_MAX_EVENT_NAME_LEN);
                description = PDalloc(MAX_SIENQ_TEXT_LEN);
                if ((name != NULL) && (description != NULL))
                {
                    strncpy(name, (char *)reminder_data.event.event_name, APPMGR_MAX_EVENT_NAME_LEN);

                    /* Now look up the event description */
                    desc_len = MAX_SIENQ_TEXT_LEN;
                    status = APPMGREnquirySchEventDescription(&reminder_data.service_ref,
                                                             reminder_data.event.event_id,
                                                             &nds_date_time,
                                                             (UBYTE *)description,
                                                             &desc_len,
                                                             TRUE);
                    if (status == OK)
                    {
#ifndef FEATURE_STANDARD_JNI
ret =
#endif

                        CALL_VOID_METHOD_NPARAMS(gEnv,
                        			         f_bookingCallbackMethod,
	                                            f_bookingCallbackObject,
	                                            0,
	                   /*
	                       Actual function parameters which are received by Java code are 9,
	                       But the native sends 10 parameters. This is because the Date (64bit)
	                       is splitted into 2 parameters (32bit each). This is required because
	                       in java, the date data is received in reverse (higher data as lower and vice versa).
	                       Called "magically" by native code.
	                       Fixed: CQ#115045

	                    */
	                                            10,
#ifdef ENABLE_LP64_SUPPORT
                                                (int)((uintptr_t)name - (uintptr_t)APIGetMallocBufferBase()),
                                                (int)((uintptr_t)description - (uintptr_t)APIGetMallocBufferBase()),
#else
	                                            (int)name,
	                                            (int)description,
#endif
	                                            NAT_GET_LONG_HI(date),
	                                            NAT_GET_LONG_LO(date),
	                                            reminder_data.event.event_rating,
	                                            reminder_data.event.event_content,
	                                            reminder_data.event.event_duration,
	                                            pseudo_channel_number,
	                                            reminder_data.event.event_id,
	                                            reminder_data.flags);

#ifndef FEATURE_STANDARD_JNI
                        if (ret!= EXIT_ACTION_OK)
                        {
                            status = ERROR;
                        }
#endif

                    }
                    PDfree(name);
                    name = NULL;
                    PDfree(description);
                    description = NULL;
                }
            }
        }
    }
    return status;
}


/*****************************************************************************
*
* Function Name : Java_com_nds_core_ServiceEnquiry_getStringFromRef
* Description   : Helper function for HandleBookingReminder. Takes a string
*                 reference (which is really a pointer), frees the native string,
*                 allocates a java string and returns it.
*                 This is a potentially dangerous function. Don't call it from
*                 anywhere other than BookingReminderHandler.
* Parameters    : void * env,
*                 jint stringRef
* Changes       : frees the memory at stringRef
* Returns       : java string
*
*****************************************************************************/
NATEXPORT jstring NATCALL Java_com_nds_core_BookingReminderHelper_getStringFromRef(NatEnv * env, jclass thisClass, jint stringRef)
{
    jstring retVal = 0;

    EPGE_ENTRY_DBG(("core_BookingReminderHelper_getStringFromRef"));
    if (stringRef != 0)
    {
#ifdef ENABLE_LP64_SUPPORT
        retVal = allocateJavaStringFromDVBString(env, (unsigned char *)((uintptr_t)stringRef + (uintptr_t)APIGetMallocBufferBase()));
#else
        retVal = allocateJavaStringFromDVBString(env, (unsigned char *)stringRef);
#endif
        /* CQ#279206 :: stringRef is the string source. Free should be done where allocation is done */
    }
    EPGE_EXIT_DBG(("core_BookingReminderHelper_getStringFromRef"));
    return retVal;
}


/*****************************************************************************
*
* Function Name : Java_com_nds_core_ServiceEvent_acceptBookingReminder
* Description   : native java method to call the accept booking reminder callback
*
* Parameters    : void * env
*                 jint action
*                 jint pseudoChannelNumber
*                 jint eventID
* Changes       :
* Returns       : true if successful, false otherwise
*
*****************************************************************************/
NATEXPORT jboolean NATCALL Java_com_nds_core_ServiceEvent_natAcceptBookingReminder(NatEnv * env, jobject jServiceEvent, jint action, jint pseudoChannelNumber, jint eventID)
{
    APPMGR_CB_BOOK_ACCEPTREMINDER_DATA data;
    SERVICE_REF serviceRef;
    STATUS      status;

    EPGE_ENTRY_DBG(("core_ServiceEvent_natAcceptBookingReminder"));
    /* Find the service reference of the passed pseudo channel number */
    status = APIPseudoChToServiceRef((USHORT)pseudoChannelNumber, &serviceRef, BAT);
    if (status != OK)
    {
        /* If BAT lookup failed, try the NIT */
        status = APIPseudoChToServiceRef((USHORT)pseudoChannelNumber, &serviceRef, NIT);
    }
    if (status == OK)
    {

        /* Fill in the request data */
        data.action = (UBYTE)action;
        data.service_ref = serviceRef;
        data.event_id = (USHORT)eventID;

        if (APPMGRInvokeOperation(APPMGR_CB_BOOK_ACCEPTREMINDER, &data) == OK)
        {
            EPGE_EXIT_DBG(("core_ServiceEvent_natAcceptBookingReminder"));
            return NAT_TRUE;
        }
    }
    EPGE_EXIT_DBG(("core_ServiceEvent_natAcceptBookingReminder"));
    return NAT_FALSE;
}
