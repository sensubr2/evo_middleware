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
*  File Name           :  natPurchase.c                                       *
*  Author              :  Latish Gianchandani                                 *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG CAManager                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.4  $$Author:   latishg  $$Date:   Oct 16 2006 20:19:52  $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apigui.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
#include "api_dvci.h"
#include "natdavinci.h"
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* CASM specific headers */
#include "api_cmm.h"
#include "apicagen.h"
#include "apicaprv.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "parental.h"
#include "purchase.h"
#include "videoguard.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif
#include "natdata.h"
#include "natutil.h"
#include "natlocator.h"
#include "natpurchase.h"
#include "nds_comm.h"

#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
	#define EPGE_DBG(params)  EPGE_VIDEOGUARD_DBG(params)
#else
	#define EPGE_DBG(params)
#endif

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
ULONG f_nativecanvas = 0;
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

static NatEnv * gEnv = NULLVAL;
static jobject   PurchaseCallbackObj    = 0;
static NAT_METHOD PurchaseCallbackMeth   = NULLVAL;
#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
/* QR Code response call back methods */
static jobject   QRCodeResponseCallbackObj = 0;
static NAT_METHOD QRCodeResponsCallbackMeth = NULLVAL;
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */
static STATUS SerializePurchaseOption    (NatEnv * env, jobject jPurchaseOptionData, PURCHASE_OPTION* purchase_option);

static STATUS DeSerializePurchaseOptionFilter(NatEnv * env, jobject jPurchaseOptionFilter, PURCHASE_OPTION_FILTER* filter);
static STATUS SerializeCAAccountInfo         (NatEnv * env, jobject jCAAccountInfo, CA_ACCOUNT_DATA* account_info);
static STATUS DeSerializeCAAccountInfo       (NatEnv * env, jobject jCAAccountInfo, CA_ACCOUNT_DATA* account_info);

static STATUS SerializePurchaseOptionIndex   (NatEnv  *env, jobject jPurchaseOptionObject, PURCHASE_INDEX_TYPE *option_index);

static void NotifyJava_PurchaseEvent(ULONG offer_id, ULONG xprog_id, USHORT purchase_type,
            USHORT purchase_status, USHORT reason);

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT

static void QRCodeResponseShutdown(void);
static void NotifyJava_QRCodeResponse(USHORT status, USHORT requestType, ULONG native_canvas);

#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

#ifdef FEATURE_ENABLE_HEP_SUPPORT
static STATUS DeSerializeAuthorizationAuxData(NatEnv* env, jobject jAuthorizationAuxiliaryData, ULONG* num_of_element,
                             AUTHORIZATION_EXCLUSIVE_MASK *exclusion_criteria_mask, void* data_ptr, PURCHASE_DEVICE_INFO *device_info);

static STATUS SerializeAuthorizationStatusInfo(NatEnv* env, jobjectArray jStatusList,
                        ULONG* num_of_element, void* data_ptr);
#endif /* FEATURE_ENABLE_HEP_SUPPORT */

void com_nds_core_epg_purchase_shutdown(void);

void com_nds_core_epg_purchase_shutdown(void)
{
    PurchaseCallbackObj    = 0;
    PurchaseCallbackMeth   = NULLVAL;

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
    QRCodeResponseShutdown();
#endif

    ENGAPIPurchaseRegisterPurchaseCallback(NULL);
}

NATEXPORT jint NATCALL NATPURCHASE_natCreatePurchaseOptionList(NatEnv* env, jclass thisClass, jobject jEventLocator,
        jobject jPurchaseOptionFilter)
    {
        jint            retVal      = JNI_ERROR ;
        LOCATOR         locator     = {0}       ;
        STATUS          status      = ERROR     ;

        PURCHASE_OPTION_LIST    option_list     = {0};
        PURCHASE_OPTION_FILTER  filter       = {0};

        status = DeSerializePurchaseOptionFilter(env, jPurchaseOptionFilter, &filter);
        status |= NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jEventLocator, &locator);

        if (OK == status)
        {
            status = ENGAPIPurchaseGetPurchaseOptionList(&locator, &filter, &option_list);
            if (OK == status)
            {
                retVal = option_list.size;
            }
        }

        return retVal;
    }


NATEXPORT jint NATCALL NATPURCHASE_natGetPurchaseOptionList(NatEnv* env, jclass thisClass, jobject jEventLocator,
        jobject jPurchaseOptionFilter, jobjectArray jOptionList,
        jint jStartIdx, jint jNumPpvOption)
    {
        jint        retVal          = JNI_ERROR;
		STATUS      status          = ERROR;
        jint      purchase_index           = 0;
        LOCATOR     event_locator   = {0};

        PURCHASE_OPTION_LIST    option_list = {0};
        PURCHASE_OPTION_FILTER  filter       = {0};

        if (jOptionList != 0)
        {
            status = DeSerializePurchaseOptionFilter(env, jPurchaseOptionFilter, &filter);
            status |= NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jEventLocator, &event_locator);

            if(status == OK)
            {

            	status = ENGAPIPurchaseGetPurchaseOptionList(&event_locator, &filter, &option_list);
            }
        }

        if(status == OK)
        {
            for (purchase_index = jStartIdx; ((purchase_index < jNumPpvOption) && (purchase_index < option_list.size)); purchase_index++)
            {
                if (jOptionList != (jobjectArray)0)
                {
          			status = SerializePurchaseOptionIndex(env,NAT_GET_OBJECTARRAY_ELEMENT(env, jOptionList, purchase_index), &(option_list.index_list[purchase_index]));
                    if(status != OK)
                    {
                        break;
                    }
                }

            }

            if (OK == status)
            {
                retVal = JNI_OK;
            }
        }



        return retVal;
    }

NATEXPORT jint NATCALL NATPURCHASE_natDestroyPurchaseOptionList(NatEnv* env, jclass thisClass, jobject jEventLocator,
        jobject jPurchaseOptionFilter)
    {
        jint                    retVal   = JNI_ERROR ;
        LOCATOR                 locator = {0}       ;
        STATUS                  status  = ERROR     ;
        PURCHASE_OPTION_FILTER  filter  = {0};

        status = DeSerializePurchaseOptionFilter(env, jPurchaseOptionFilter, &filter);
        status |= NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jEventLocator, &locator);

        if (OK == status)
        {
            status = ENGAPIPurchaseDestoryPurchaseOptionList(&locator, &filter);
            if (OK == status)
            {
                retVal = JNI_OK;
            }
        }

        return retVal;
    }

NATEXPORT jint NATCALL NATPURCHASE_natGetPurchaseOption(NatEnv* env, jclass thisClass, jobject jPurchaseOption)
    {
        jint                jRet                = JNI_ERROR;
        STATUS              status              = ERROR;
        PURCHASE_OPTION     purchase_option     = {0};


        status = NATPURCHASE_DeSerializePurchaseOption(env, jPurchaseOption, &purchase_option);

        if(status == OK)
        {
            status = ENGAPIPurchaseGetPurchaseOption(&purchase_option);
            if(status == OK)
            {
                status = SerializePurchaseOption(env, jPurchaseOption, &purchase_option);
            }
        }

        if (OK == status)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }


NATEXPORT jint NATCALL NATPURCHASE_natPurchase(NatEnv* env, jclass thisClass, jint jPurchaseMethod, jobject jPurchaseOption, jobject jPurchase)
    {
        jint            retVal          = JNI_ERROR;
        PURCHASE_OPTION purchase_option = {0};
        PURCHASE_INFO   purchase        = {0};
        STATUS          status          = ERROR;
        PURCHASE_MODE purchase_method = (PURCHASE_MODE)jPurchaseMethod;

        status = NATPURCHASE_DeSerializePurchaseOption(env, jPurchaseOption, &purchase_option);

        if ( (OK == status) && (jPurchase != 0) )
        {
            status  = ENGAPIPurchaseMakeEventPurchase(purchase_method , &purchase_option, &purchase);
            if (OK == status)
            {
                status = NATPURCHASE_SerializePurchase(env, jPurchase, &purchase);
            }
        }

        if (OK ==status)
        {
            retVal = JNI_OK;
        }

        return retVal;
    }

NATEXPORT jint NATCALL NATPURCHASE_natPurchaseEx(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jint jPurchaseMode, _in_ jobject jPurchaseOption,
    _in_ jobject jPurchaseAuxiliaryData, _in_ jboolean jPinOverriddenRequired)
{
    jint retVal = JNI_ERROR;
    STATUS status = ERROR;
    PURCHASE_OPTION purchase_option = {0};
    PURCHASE_AUXILIARY_DATA aux_data = {0};
    PURCHASE_MODE purchase_mode = (PURCHASE_MODE)jPurchaseMode;

        status = NATPURCHASE_DeSerializePurchaseAuxiliaryData(env, jPurchaseAuxiliaryData, &aux_data);
    EPGE_DBG(("NATPURCHASE_DeSerializePurchaseAuxiliaryData status %u", status));
    if (OK == status)
    {
        status = NATPURCHASE_DeSerializePurchaseOption(env, jPurchaseOption, &purchase_option);
        EPGE_DBG(("NATPURCHASE_DeSerializePurchaseOption status %u", status));
        if (OK == status)
        {
            status = ENGAPIPurchaseMakeEventPurchaseEx(purchase_mode, &purchase_option,
                &aux_data, (BOOLEAN)jPinOverriddenRequired);
            EPGE_DBG(("ENGAPIPurchaseMakeEventPurchaseEx status %u", status));
        }
#ifdef FEATURE_ENABLE_HEP_SUPPORT
        /* Adding temporarily to handle the case of direct HEP purchase since the purchase option scope not yet defined for the same yet */
        else if (aux_data.action_type == PURCHASE_TYPE_HEP)
        {
                 status = ENGAPIPurchaseMakeEventPurchaseEx(purchase_mode, NULL,
                &aux_data, (BOOLEAN)jPinOverriddenRequired);
    }
        else
        {
            /* Do nothing */
        }
#endif /* FEATURE_ENABLE_HEP_SUPPORT */
    }

    if (OK == status)
    {
        retVal = JNI_OK;
    }

    return retVal;

}

NATEXPORT void NATCALL NATPURCHASE_natSetPurchaseEventCallback(NatEnv *env, jclass thisClass, jobject callbackObject)
{
	int meth_index = 0;
    NAT_CLASSREF                   clsp               = NULLVAL             ;

    if (callbackObject == 0)
    {
        ENGAPIPurchaseRegisterPurchaseCallback(NULL);
        if (PurchaseCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, PurchaseCallbackObj);
        }
        PurchaseCallbackMeth    = NULLVAL;
        PurchaseCallbackObj     = 0;;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
	if(clsp != NULLVAL)
	{
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
	gEnv = env;
        PurchaseCallbackObj = callbackObject;
        PurchaseCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index,"event","(IIIII)V");
        PurchaseCallbackObj = NAT_SET_PERSIST_OBJECT(env, PurchaseCallbackObj);

        ENGAPIPurchaseRegisterPurchaseCallback(NotifyJava_PurchaseEvent);
	}
    }
}

NATEXPORT jint NATCALL NATPURCHASE_natGetPurchaseInfo(NatEnv* env, jclass thisClass, jobject jPurchase)
    {
        jint            retVal          = JNI_ERROR;
        PURCHASE_INFO   purchase        = {0};
        STATUS          status          = ERROR;

        status = NATPURCHASE_DeSerializePurchase(env, jPurchase, &purchase);
        if (OK == status)
        {
            status  = ENGAPIPurchaseGetEventPurchasedInfo(&purchase);

            if (OK == status)
            {
                status = NATPURCHASE_SerializePurchase(env, jPurchase, &purchase);
            }
        }

        if (OK == status)
        {
            retVal = JNI_OK;
        }

        return retVal;
    }

NATEXPORT jint NATCALL NATPURCHASE_natSetPurchaseInfo(NatEnv* env, jclass thisClass, jobject jPurchase)
    {
        jint            retVal          = JNI_ERROR;
        PURCHASE_INFO   purchase        = {0};
        STATUS          status          = ERROR;

        status = NATPURCHASE_DeSerializePurchase(env, jPurchase, &purchase);
        if (OK == status)
        {
            status  = ENGAPIPurchaseSetEventPurchasedInfo(&purchase);
            if (OK == status)
            {
                retVal = JNI_OK;
            }
        }

        return retVal;
    }

NATEXPORT jint NATCALL NATPURCHASE_natGetPurchaseInfoEx(NatEnv* env, jclass thisClass, jobject jPurchase)
{
    PURCHASE_INFO   *purchase_info        = NULL;
    STATUS          status          = ERROR;
    jint            retVal          = JNI_ERROR;

    status = ENGAPIPurchaseGetEventPurchasedInfoEx(&purchase_info);
    if (OK == status)
    {
        status = NATPURCHASE_SerializePurchase(env, jPurchase, purchase_info);
        if(OK == status)
        {
            retVal = JNI_OK;
    }
}
    return retVal;
}

NATEXPORT jint NATCALL NATPURCHASE_natCancelPurchase(NatEnv* env, jclass thisClass, jobject jPurchase)
    {
        STATUS          status          = ERROR;
        jint            retVal          = JNI_ERROR;
        PURCHASE_INFO   purchase_info   = {0};

        status = NATPURCHASE_DeSerializePurchase(env, jPurchase, &purchase_info);
        if (OK == status)
        {
            status = ENGAPIPurchaseCancelEventPurchase(&purchase_info);
            if(OK == status)
            {
                retVal = JNI_OK;
            }
        }

        return retVal;
    }


NATEXPORT jint NATCALL NATPURCHASE_natGetCAAccountInfo(NatEnv* env, jclass thisClass, jobject jCAAcountInfo)
    {
        STATUS          status          = ERROR;
        jint            retVal          = JNI_ERROR;
        CA_ACCOUNT_DATA account_info    = {0};

        status =  DeSerializeCAAccountInfo(env, jCAAcountInfo, &account_info);
        if (OK == status)
        {
            status = ENGAPIPurchaseGetCAAccountInfo(&account_info);
            if (OK == status)
            {
                SerializeCAAccountInfo(env, jCAAcountInfo, &account_info);
            }
        }

        if (OK == status)
        {
            retVal = JNI_OK;
        }

        return retVal;
    }

static STATUS
    SerializePurchaseOption(NatEnv* env, jobject jPurchaseOption, PURCHASE_OPTION* purchase_option)
    {
        STATUS                  status              = ERROR;
	    JNI_PURCHASE_OPTION_OBJREF  jni_purchase_option = NULLVAL;
		jstring jtempPrice = 0;
        jintArray jtempPurchaseProlem = 0;
        if (jPurchaseOption != 0)
        {
		 jni_purchase_option =(JNI_PURCHASE_OPTION_OBJREF)NAT_GET_OBJREF(env, jPurchaseOption);
        }

        if ( (jni_purchase_option != NULLVAL) && (purchase_option != NULL) )
        {
		jtempPrice = JavaStringFromCByteArray(env,purchase_option->price_array);
		       jni_purchase_option =(JNI_PURCHASE_OPTION_OBJREF)NAT_GET_OBJREF(env, jPurchaseOption);
			if (jni_purchase_option != NULLVAL)
            {
			NAT_SET_OBJECT(env, jni_purchase_option, price, "Ljava/lang/String;", jtempPrice);

			NAT_SET_LONG_FROM_CINT(env, jni_purchase_option, endOfBlackout, purchase_option->extra_info.end_of_blackout);
            if((jint)(purchase_option->extra_info.rent_duration) > 0){
			    NAT_SET_LONG_FROM_CINT(env, jni_purchase_option, rentDuration, purchase_option->extra_info.rent_duration);
            }
            NAT_SET_LONG_FROM_CINT(env, jni_purchase_option, expirationDate, purchase_option->extra_info.expiration_date);

            NAT_SET_LONG_FROM_CINT(env, jni_purchase_option, purchaseDate, (purchase_option->purchase_id_extra_data).purchase_date);
			NAT_SET_LONG_FROM_CINT(env, jni_purchase_option, finalExpirationDate, purchase_option->extra_info.final_expiry_date);

			NAT_SET_INT(env, jni_purchase_option, index, (jint)(purchase_option->index));
			jtempPurchaseProlem = JavaIntArrayFromCLongArray(env,
			  (purchase_option->extra_info.problem),(CA_MAX_NUM_PROBLEM_BYTES/sizeof(ULONG)));

			jni_purchase_option =(JNI_PURCHASE_OPTION_OBJREF)NAT_GET_OBJREF(env, jPurchaseOption);
                if (jni_purchase_option != NULLVAL)
                {
		NAT_SET_OBJECT(env, jni_purchase_option, purchaseProblem, "[I", jtempPurchaseProlem);// TO DO CHECK
		NAT_SET_INT(env, jni_purchase_option, entitlementType, (jint)(purchase_option->entitlement_type));
		NAT_SET_INT(env, jni_purchase_option, entitlementStatus, (jint)(purchase_option->entitlement_status));
		NAT_SET_INT(env, jni_purchase_option, componentTypes, (jint)(purchase_option->extra_info.stream_types));
		NAT_SET_INT(env, jni_purchase_option, optionID, (jint)(purchase_option->option_tag));
		NAT_SET_INT(env, jni_purchase_option, CAServiceID, (jint)(purchase_option->extra_info.ca_service_id));
		NAT_SET_INT(env, jni_purchase_option, accountTag, (jint)(purchase_option->extra_info.series_slot_id));
		NAT_SET_INT(env, jni_purchase_option, entitlementLocation, (jint)(purchase_option->extra_info.entitlement_location));
		NAT_SET_INT(env, jni_purchase_option, entitlementSlotNumber, (jint)(purchase_option->extra_info.entitlement_slot_number));
		NAT_SET_INT(env, jni_purchase_option, purchaseType, (jint)(purchase_option->ppv_type));

	NAT_SET_INT(env, jni_purchase_option, thresholdExceeded, (jint)(purchase_option->extra_info.threshold_exceeded));
	NAT_SET_INT(env, jni_purchase_option, ppvSlotsAlmostFull, (jint)(purchase_option->extra_info.ppv_slot_table_almost_full));
	NAT_SET_INT(env, jni_purchase_option, overridden, (jint)(purchase_option->restrictions_overridden));
	NAT_SET_INT(env, jni_purchase_option, purchaseSlotNumber, (jint)(purchase_option->purchase_slot_number));


	            status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env,
                                                                  NAT_GET_OBJECT(env, jni_purchase_option, eventLocator, "Lcom/nds/epg/si/event/EventLocator;"),
                                                                  &(purchase_option->event_locator));
                }
            }

        }
        return status;

    }


STATUS
    NATPURCHASE_DeSerializePurchaseOption(NatEnv* env, jobject jPurchaseOption, PURCHASE_OPTION* purchase_option)
    {
        STATUS                  status               = ERROR;
	    JNI_PURCHASE_OPTION_OBJREF 	jni_purchase_option  = NULLVAL;
        jint*                  purchase_problem     = NULL;
        jsize                   problem_len          = 0;
	jintArray 			int_array = 0;

        if (jPurchaseOption != 0)
        {
		 jni_purchase_option = (JNI_PURCHASE_OPTION_OBJREF)NAT_GET_OBJREF(env, jPurchaseOption);
        }

        if ( (jni_purchase_option != NULLVAL) && (purchase_option != NULL) )
        {

	     purchase_option->extra_info.end_of_blackout =(ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_purchase_option, endOfBlackout));
            purchase_option->extra_info.rent_duration   = (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_purchase_option, rentDuration));
            purchase_option->extra_info.expiration_date = (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_purchase_option, expirationDate));
            purchase_option->extra_info.final_expiry_date = (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_purchase_option, finalExpirationDate));

            purchase_option->index                      = (PURCHASE_INDEX_TYPE)NAT_GET_INT(env, jni_purchase_option, index);
            purchase_option->entitlement_type           = (UBYTE)NAT_GET_INT(env, jni_purchase_option, entitlementType);
            purchase_option->entitlement_status         = (UBYTE)NAT_GET_INT(env, jni_purchase_option, entitlementStatus);
            purchase_option->extra_info.stream_types    = (ULONG)NAT_GET_INT(env, jni_purchase_option, componentTypes);
            purchase_option->option_tag                 = (TAG)NAT_GET_INT(env, jni_purchase_option, optionID);
            purchase_option->extra_info.ca_service_id   = (ULONG)NAT_GET_INT(env, jni_purchase_option, CAServiceID);
            purchase_option->extra_info.series_slot_id  = (USHORT)NAT_GET_INT(env, jni_purchase_option, accountTag);

            purchase_option->extra_info.entitlement_slot_number     = (USHORT)NAT_GET_INT(env, jni_purchase_option, entitlementSlotNumber);
            purchase_option->extra_info.entitlement_location        = (UBYTE)NAT_GET_INT(env, jni_purchase_option, entitlementLocation);
            purchase_option->extra_info.threshold_exceeded          = (UBYTE)NAT_GET_INT(env, jni_purchase_option, thresholdExceeded);
            purchase_option->extra_info.ppv_slot_table_almost_full  = (UBYTE)NAT_GET_INT(env, jni_purchase_option, ppvSlotsAlmostFull);
	     purchase_option->ppv_type                               = (PPV_TYPE)NAT_GET_INT(env, jni_purchase_option, purchaseType);
            purchase_option->restrictions_overridden                = (BOOLEAN)NAT_GET_INT(env, jni_purchase_option, overridden);
            purchase_option->purchase_slot_number 					= (TAG)NAT_GET_INT(env, jni_purchase_option, purchaseSlotNumber);

           JavaStringToCUBYTEArray(env,NAT_GET_OBJECT(env, jni_purchase_option, price, "Ljava/lang/String;"), purchase_option->price_array, EPGE_MAX_PRICE_STRING_LENGTH);

		int_array = NAT_GET_OBJECT(env, jni_purchase_option, purchaseProblem, "[I");
            problem_len =NAT_GET_ARRAY_LEN(env, NAT_GET_OBJECT(env, jni_purchase_option, purchaseProblem, "[I"));
            purchase_problem = NAT_GET_INTARRAY_ELEMENTS(env,int_array);
            if (purchase_problem != NULLVAL)
            {
                memcpy(&(purchase_option->extra_info.problem),purchase_problem,problem_len*sizeof(ULONG));
                NAT_RELEASE_INTARRAY_ELEMENTS(env, int_array, purchase_problem);
            }

            status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                                                                  NAT_GET_OBJECT(env, jni_purchase_option, eventLocator, "Lcom/nds/epg/si/event/EventLocator;"),
                                                                  &(purchase_option->event_locator));
        }

        return status;
    }


STATUS
    NATPURCHASE_SerializePurchase(NatEnv* env, jobject jPurchase, PURCHASE_INFO* purchase)
    {
        STATUS          status          = ERROR;
	    JNI_PURCHASE_OBJREF jni_purchase    = NULLVAL;
		jobject			jtempPrice		= 0;

        if(jPurchase != 0)
        {
		jni_purchase = (JNI_PURCHASE_OBJREF)NAT_GET_OBJREF(env, jPurchase);
        }

        if ((jni_purchase != NULLVAL) && (purchase != NULL))
        {
			jtempPrice = JavaStringFromCByteArray(env, purchase->price_array);
			jni_purchase = (JNI_PURCHASE_OBJREF)NAT_GET_OBJREF(env, jPurchase);
            if (jni_purchase != NULLVAL)
            {
                NAT_SET_OBJECT( env, jni_purchase, price,"Ljava/lang/String;",jtempPrice);
                NAT_SET_INT(env, jni_purchase, slotNumber, (jint)(purchase->purchase_slot_number));
                NAT_SET_INT(env, jni_purchase, CAServiceID, (jint)((purchase->purchase_id_extra_data).ca_service_id));
				NAT_SET_INT(env, jni_purchase, seriesID, (jint)((purchase->purchase_id_extra_data).series_slot_id));
                NAT_SET_LONG_FROM_CINT(env, jni_purchase, expirationDate, (jint)((purchase->purchase_id_data).expiration_date));
                NAT_SET_LONG_FROM_CINT(env, jni_purchase, purchaseDate, (jint)((purchase->purchase_id_extra_data).purchase_date));
                NAT_SET_LONG_FROM_CINT(env, jni_purchase, rentDuration, (jint)(purchase->rental_duration));
                NAT_SET_LONG_FROM_CINT(env, jni_purchase, finalExpirationDate, purchase->final_expiration_date);

                NAT_SET_INT(env, jni_purchase, cancelled, (jint)((purchase->purchase_id_data).cancelled));
                NAT_SET_INT(env, jni_purchase, reported, (jint)((purchase->purchase_id_data).reported));
                NAT_SET_INT(env, jni_purchase, viewed, (jint)((purchase->purchase_id_data).viewed));
                NAT_SET_INT(env, jni_purchase, purchaseType, (jint)(purchase->ppv_type));
                NAT_SET_INT(env, jni_purchase, entitlementType, (jint)(purchase->entitlement_type));
                NAT_SET_INT(env, jni_purchase, entitlementStatus, (jint)(purchase->entitlement_status));
                NAT_SET_INT(env, jni_purchase, nvramSlotNumber, (jint)(purchase->nvram_slot_number));

                NATLOCATOR_SerialiseLocatorFromEngineLocator(env, NAT_GET_OBJECT(env, jni_purchase, xtvEventLocator, "Lcom/nds/epg/si/event/EventLocator;"), &(purchase->xtv_event_locator));

                jni_purchase = (JNI_PURCHASE_OBJREF)NAT_GET_OBJREF(env, jPurchase);
                if (jni_purchase != NULLVAL)
                {
                    NATLOCATOR_SerialiseLocatorFromEngineLocator(env, 
                        NAT_GET_OBJECT(env, jni_purchase, locator, "Lcom/nds/epg/appbase/Locator;"), 
                        &(purchase->dvb_event_locator));
                }
                

			    status = OK;
            }
        }
        return status;
    }

STATUS
    NATPURCHASE_DeSerializePurchase(NatEnv* env, jobject jPurchase, PURCHASE_INFO* purchase)
    {
        STATUS          status          = ERROR;
	    JNI_PURCHASE_OBJREF jni_purchase    = NULLVAL;

        if(jPurchase != 0)
        {
		 jni_purchase = (JNI_PURCHASE_OBJREF)NAT_GET_OBJREF(env, jPurchase);
        }

        if ((jni_purchase != NULLVAL) && (purchase != NULL))
        {
			purchase->purchase_slot_number                  = (TAG)NAT_GET_INT(env, jni_purchase, slotNumber);
			purchase->purchase_id_extra_data.ca_service_id  = (ULONG)NAT_GET_INT(env, jni_purchase, CAServiceID); 
			purchase->purchase_id_extra_data.series_slot_id = (USHORT)NAT_GET_INT(env, jni_purchase, seriesID); 
			purchase->rental_duration                       =  (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_purchase, rentDuration));
			purchase->purchase_id_data.expiration_date      = (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_purchase, expirationDate));
			purchase->purchase_id_extra_data.purchase_date  = (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_purchase, purchaseDate));
                  purchase->final_expiration_date = (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_purchase, finalExpirationDate));

			purchase->purchase_id_data.cancelled            = (UBYTE)NAT_GET_INT(env, jni_purchase, cancelled);
			purchase->purchase_id_data.reported             = (UBYTE)NAT_GET_INT(env, jni_purchase, reported);
			purchase->purchase_id_data.viewed               = (UBYTE)NAT_GET_INT(env, jni_purchase, viewed);

			purchase->ppv_type                         		= (PPV_TYPE)NAT_GET_INT(env, jni_purchase, purchaseType);
			purchase->nvram_slot_number				        = (UBYTE)NAT_GET_INT(env, jni_purchase, nvramSlotNumber);
			purchase->entitlement_type                      = NAT_GET_INT(env, jni_purchase, entitlementType);
			purchase->entitlement_status                    = NAT_GET_INT(env, jni_purchase, entitlementStatus);

			NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,NAT_GET_OBJECT(env, jni_purchase, xtvEventLocator,"Lcom/nds/epg/si/event/EventLocator;"), &(purchase->xtv_event_locator));
			NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,NAT_GET_OBJECT(env, jni_purchase, locator,"Lcom/nds/epg/appbase/Locator;"), &(purchase->dvb_event_locator));

			JavaStringToCUBYTEArray(env,NAT_GET_OBJECT(env,jni_purchase, price, "Ljava/lang/String;"), purchase->price_array, EPGE_MAX_PRICE_STRING_LENGTH);

			JavaByteArrayToCUBYTEArray(env,  NAT_GET_OBJECT(env, jni_purchase, exPurchaseData, "[B"), purchase->ex_purchase_data,EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE);

			status = OK;
        }
        return status;
    }

/* ULive01726462-[Engine]-Extending QR Code feature for OPPV mode */
#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT

NATEXPORT jint NATCALL NATPURCHASE_natRequestQRCode(NatEnv *env,
                                    jclass thisClass, jint jRequestType, jobject jPurchaseOption)
{
    jint            jRet            = JNI_ERROR;
    STATUS          status          = ERROR;
    PURCHASE_OPTION purchase_option = {0};

    if ((env != NULL) && (jPurchaseOption != 0))
    {
        status = NATPURCHASE_DeSerializePurchaseOption(env, jPurchaseOption, &purchase_option);


        if ((status == OK) &&
            (OK == ENGAPIVideoguardRequestQRCode((USHORT)jRequestType,
            &purchase_option.option_tag, purchase_option.event_locator.loc.evt_ref)))
        {
            jRet = JNI_OK;
        }
    }

    return jRet;
}

NATEXPORT void NATCALL NATPURCHASE_natAddQRCodeListener(NatEnv *env,
                                    jclass thisClass, jobject listener)
{
    int meth_index = 0;
    NAT_CLASSREF clsp = NULLVAL;

    clsp = NAT_GET_OBJCLASSREF(env, listener);
    if(clsp != NULLVAL)
    {
#ifndef FEATURE_STANDARD_JNI
        meth_index = clsp->first_method_index;
#endif
        gEnv = env;
        QRCodeResponseCallbackObj = listener;
        QRCodeResponsCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "qrCodeResponse", "(II)V");
        QRCodeResponseCallbackObj = NAT_SET_PERSIST_OBJECT(env, QRCodeResponseCallbackObj);
        ENGAPIVideoGuardRegisterQRCodeResponseHandler(NotifyJava_QRCodeResponse);
    }
}

NATEXPORT jint NATCALL NATPURCHASE_natGetNativeCanvasReference(NatEnv *env,
                                    jclass thisClass, jobject obj)
{
    STATUS rc = ERROR;
    DavinciCanvas **canvas = NULL;
    GET_JNI_CANVAS_OBJPTR(obj, jniCanvasRef);

    IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ILLEGALARGS, "invalid canvas ref", (MCErrGrp_nds | ERR_DAVINCI_BADPARAM));
        return (jint)rc;
    }

    /* Get a pointer to the native canvas structure */
    canvas = &(GET_DAVINCI_CANVAS_REF(jniCanvasRef));
    /* destroying the canvas instance of Java Canvas object */
    rc = APIDavinci_DestroyCanvas(canvas);
    /* Associating the native canvas structure to the Java Object */
    *canvas = (DavinciCanvas *)f_nativecanvas;

    return (jint)rc;
}

static void NotifyJava_QRCodeResponse(USHORT status, USHORT requestType, ULONG native_canvas)
{
    if ((QRCodeResponsCallbackMeth != NULLVAL) && (QRCodeResponseCallbackObj != 0))
    {
        f_nativecanvas = native_canvas;

        CALL_VOID_METHOD_NPARAMS(gEnv, QRCodeResponsCallbackMeth,
                                 QRCodeResponseCallbackObj,
                                 0, 2, (jint)status,
                                 (jint)requestType);
        NAT_CLEAR_PERSIST_OBJECT(gEnv, QRCodeResponseCallbackObj);
        /* Remove the listener */
        QRCodeResponseShutdown();
    }
}

static void QRCodeResponseShutdown(void)
{
    QRCodeResponseCallbackObj = 0;
    QRCodeResponsCallbackMeth = NULLVAL;
    ENGAPIVideoGuardRegisterQRCodeResponseHandler(NULL);
}
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

static
    STATUS DeSerializePurchaseOptionFilter(NatEnv* env, jobject jPurchaseOptionFilter, PURCHASE_OPTION_FILTER* filter)
    {
        STATUS                      status                      = ERROR;
	JNI_PURCHASE_OPTION_FILTER_OBJREF jni_purchase_option_filter  = NULLVAL;

        if (jPurchaseOptionFilter != 0)
        {
		  jni_purchase_option_filter = (JNI_PURCHASE_OPTION_FILTER_OBJREF)NAT_GET_OBJREF(env, jPurchaseOptionFilter);
        }

        if ( (jni_purchase_option_filter != NULLVAL) && (filter != NULL) )
        {

            filter->best_option = (BOOLEAN)NAT_GET_INT(env, jni_purchase_option_filter, bestOption);
            filter->type        = (USHORT)NAT_GET_INT(env, jni_purchase_option_filter, optionType);
            status = OK;
        }

        return status;
    }


static
    STATUS SerializeCAAccountInfo(NatEnv * env, jobject jCAAccountInfo, CA_ACCOUNT_DATA* account_info)
    {
        STATUS                  status              = ERROR;
    JNI_CA_ACCOUNT_INFO_OBJREF jni_ca_account_info = NULLVAL;
        jstring                 jtempBalance        = 0;
        jstring                 jtempBonus          = 0;
        jstring                 jtempLimit          = 0;
        jstring                 jtempPurchased      = 0;
        jstring                 jLocalBalance       = 0;
        jstring                 jLocalBonus         = 0;
        jstring                 jLocalLimit         = 0;


        if (jCAAccountInfo != 0)
        {
            jni_ca_account_info = (JNI_CA_ACCOUNT_INFO_OBJREF)NAT_GET_OBJREF(env, jCAAccountInfo);
        }

        if ((jni_ca_account_info != NULLVAL) && (account_info != NULL))
        {
            jtempBalance = JavaStringFromCByteArray(env, account_info->balance);
            jLocalBalance = NAT_SET_PERSIST_OBJECT(env, jtempBalance);

            jtempBonus = JavaStringFromCByteArray(env, account_info->bonus);
            jLocalBonus = NAT_SET_PERSIST_OBJECT(env, jtempBonus);

            jtempLimit = JavaStringFromCByteArray(env, account_info->limit);
            jLocalLimit = NAT_SET_PERSIST_OBJECT(env, jtempLimit);

            jtempPurchased = JavaStringFromCByteArray(env, account_info->purchased);

            jni_ca_account_info = (JNI_CA_ACCOUNT_INFO_OBJREF)NAT_GET_OBJREF(env, jCAAccountInfo);
            if (jni_ca_account_info != NULLVAL)
            {
                NAT_SET_INT(env, jni_ca_account_info, accountId, (jint)(account_info->account_tag));

                NAT_SET_OBJECT( env, jni_ca_account_info, balance,"Ljava/lang/String;", jtempBalance);
                NAT_SET_OBJECT( env, jni_ca_account_info, bonus,"Ljava/lang/String;", jtempBonus);
                NAT_SET_OBJECT( env, jni_ca_account_info, limit,"Ljava/lang/String;", jtempLimit);
                NAT_SET_OBJECT( env, jni_ca_account_info, purchased,"Ljava/lang/String;", jtempPurchased);

                status = OK;
            }
            NAT_CLEAR_PERSIST_OBJECT(env, jLocalBalance);
            NAT_CLEAR_PERSIST_OBJECT(env, jLocalBonus);
            NAT_CLEAR_PERSIST_OBJECT(env, jLocalLimit);
        }

        return status;
    }

static
    STATUS DeSerializeCAAccountInfo(NatEnv * env, jobject jCAAccountInfo, CA_ACCOUNT_DATA* account_info)
    {
        STATUS                  status              = ERROR;
	JNI_CA_ACCOUNT_INFO_OBJREF  jni_ca_account_info = NULLVAL;

        if (jCAAccountInfo != 0)
        {
	        jni_ca_account_info = (JNI_CA_ACCOUNT_INFO_OBJREF)NAT_GET_OBJREF(env, jCAAccountInfo);
        }

        if ((jni_ca_account_info != NULLVAL) && (account_info != NULL))
        {
           account_info->account_tag       =(TAG)NAT_GET_INT(env, jni_ca_account_info, accountId);// to do check

            JavaStringToCUBYTEArray(env,NAT_GET_OBJECT( env, jni_ca_account_info, balance,"Ljava/lang/String;"),account_info->balance,  EPGE_MAX_PRICE_STRING_LENGTH);
            JavaStringToCUBYTEArray(env,NAT_GET_OBJECT( env, jni_ca_account_info, bonus,"Ljava/lang/String;"),account_info->bonus,    EPGE_MAX_PRICE_STRING_LENGTH);
            JavaStringToCUBYTEArray(env,NAT_GET_OBJECT( env, jni_ca_account_info, limit,"Ljava/lang/String;"),account_info->limit,    EPGE_MAX_PRICE_STRING_LENGTH);
            JavaStringToCUBYTEArray(env,NAT_GET_OBJECT( env, jni_ca_account_info, purchased,"Ljava/lang/String;"),account_info->purchased,EPGE_MAX_PRICE_STRING_LENGTH);

            status = OK;
        }

        return status;
    }


static
    STATUS SerializePurchaseOptionIndex(NatEnv *env, jobject jPurchaseOptionObject, PURCHASE_INDEX_TYPE *option_index)
    {
        STATUS status = ERROR;
	NAT_INT_OBJREF jni_integer = NULLVAL;


        if (jPurchaseOptionObject != 0)
        {
                jni_integer = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jPurchaseOptionObject);
        }

        if((jni_integer != NULLVAL) && (option_index != NULL))
        {
		NAT_SET_INT(env, jni_integer, value, *option_index);
            status = OK;
        }

        return status;
    }

STATUS NATPURCHASE_SerializePurchaseAuxiliaryData(NatEnv* env, jobject jPurchaseAuxiliaryData, PURCHASE_AUXILIARY_DATA* aux_data)
{
    STATUS status = ERROR;
    JNI_PURCHASE_AUXILIARY_DATA_OBJREF jni_aux_data = NULLVAL;

    if(jPurchaseAuxiliaryData != 0)
    {
        jni_aux_data = (JNI_PURCHASE_AUXILIARY_DATA_OBJREF)NAT_GET_OBJREF(env, jPurchaseAuxiliaryData);
    }

    if ((jni_aux_data != NULLVAL) && (aux_data != NULL))
    {
       NAT_SET_LONG_FROM_CINT(env, jni_aux_data, offerId, (jint)(aux_data->offer_id));
       NAT_SET_INT(env, jni_aux_data, entityType, (jint)(aux_data->entity_type));   
       NAT_SET_INT(env,jni_aux_data,purchaseType,(jint)(aux_data->purchase_type));
       NAT_SET_INT(env,jni_aux_data,actionType,(jint)(aux_data->action_type)); 
       status = OK;
    }
    return status;
}

STATUS NATPURCHASE_DeSerializePurchaseAuxiliaryData(void * env, jobject jPurchaseAuxiliaryData, PURCHASE_AUXILIARY_DATA *aux_data)
{
    STATUS status = ERROR;
    JNI_PURCHASE_AUXILIARY_DATA_OBJREF jni_aux_data = NULLVAL;

    if (jPurchaseAuxiliaryData != 0)
    {
        jni_aux_data = (JNI_PURCHASE_AUXILIARY_DATA_OBJREF)NAT_GET_OBJREF(env, jPurchaseAuxiliaryData);
        if ((jni_aux_data != NULLVAL) && (aux_data != NULL))
        {
            aux_data->offer_id = (ULONG)(NAT_GET_LONG_LO(NAT_GET_LONG(env,jni_aux_data,offerId)));
            aux_data->entity_type = NAT_GET_INT(env,jni_aux_data,entityType);
            aux_data->purchase_type = NAT_GET_INT(env,jni_aux_data,purchaseType);
            aux_data->action_type = NAT_GET_INT(env,jni_aux_data,actionType);
            aux_data->payment_type = NAT_GET_INT(env,jni_aux_data,paymentType);
            JavaStringToUTF8ByteArray(env,
                         NAT_GET_OBJECT( env, jni_aux_data, productName,"Ljava/lang/String;"),
                          aux_data->product_name,
                          EPGE_NV_MAX_EVENT_NAME_SIZE);

            JavaStringToUTF8ByteArray(env,
                         NAT_GET_OBJECT( env, jni_aux_data, productPrice,"Ljava/lang/String;"),
                          aux_data->product_price,
                          EPGE_MAX_PRICE_STRING_LENGTH);
            status = OK;
        }
    }
    else /* jPurchaseAuxiliaryData can be null for PPV purchase */
    {
        aux_data->action_type = PURCHASE_ACTION_TYPE_PPV;
        status = OK;
    }
    return status;
}

static void NotifyJava_PurchaseEvent(ULONG offer_id, ULONG xprog_id, USHORT purchase_type,
            USHORT purchase_status, USHORT reason)
{

    if (PurchaseCallbackMeth != NULL)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, PurchaseCallbackMeth,
                                 PurchaseCallbackObj,
                                 0,   /* refs mask */
                                 5,   /* num params */
                                 (jint)offer_id,
                                 (jint)xprog_id,
                                 (jint)purchase_type,
                                 (jint)purchase_status,
                                 (jint)reason);
    }
}

#ifdef FEATURE_ENABLE_HEP_SUPPORT

static STATUS DeSerializeAuthorizationAuxData(NatEnv* env, jobject jAuthorizationAuxiliaryData, ULONG* num_of_element,
                             AUTHORIZATION_EXCLUSIVE_MASK *exclusion_criteria_mask, void* data_ptr, PURCHASE_DEVICE_INFO *device_info)
{
        STATUS    status    = ERROR;
        JNI_AUTHORIZATION_AUXILIARY_DATA_OBJREF jni_authorization_aux_data  = NULLVAL;
        jlongArray jLongParams = 0;
        jlong *jParamArray = NULL;
        ULONG length = 0;
        ULONG count= 0;

        if (jAuthorizationAuxiliaryData != 0)
        {
            jni_authorization_aux_data = (JNI_AUTHORIZATION_AUXILIARY_DATA_OBJREF)NAT_GET_OBJREF(env, jAuthorizationAuxiliaryData);
        }

        if ( (jni_authorization_aux_data != NULLVAL) && (num_of_element != NULL) )
        {
            *device_info = (PURCHASE_DEVICE_INFO)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_authorization_aux_data, deviceIdInfo));
            *exclusion_criteria_mask = (AUTHORIZATION_EXCLUSIVE_MASK) NAT_GET_INT(env, jni_authorization_aux_data, exclusionCriteriaMask);
            switch( *exclusion_criteria_mask )
            {
                case AUTHORIZATION_EXCLUSIVE_MASK_OFFER_ID:
                    jLongParams = NAT_GET_OBJECT(env, jni_authorization_aux_data, offerIDs, "[L");
                    if (jLongParams != 0)
                    {
                        length = NAT_GET_ARRAY_LEN(env, jLongParams);
                    
                        jParamArray = ( jlong *)NAT_GET_LONGARRAY_ELEMENTS(env, jLongParams);
                        if ((jParamArray != NULL)&&(length > 0)&& (data_ptr != NULL))
                        {
                            for (count = 0;count < length;count++)
                            {
                                ((PURCHASE_OFFER_ID*)data_ptr)[count] = (PURCHASE_OFFER_ID)NAT_GET_LONG_LO(jParamArray[count]);
                            }
                        }
                        NAT_RELEASE_LONGARRAY_ELEMENTS(env, jLongParams, jParamArray);
                    }
                break;

                case AUTHORIZATION_EXCLUSIVE_MASK_ASSET_ID:
                    jLongParams = NAT_GET_OBJECT(env, jni_authorization_aux_data, assetIDs, "[L");
                    if (jLongParams != 0)
                    {
                        length = NAT_GET_ARRAY_LEN(env, jLongParams);
                    
                        jParamArray = ( jlong *)NAT_GET_LONGARRAY_ELEMENTS(env, jLongParams);
                        if ((jParamArray != NULL)&&(length > 0)&& (data_ptr != NULL))
                        {
                            for (count = 0;count < length;count++)
                            {
                                ((PURCHASE_ASSET_ID*)data_ptr)[count] = (PURCHASE_ASSET_ID)NAT_GET_LONG_LO(jParamArray[count]);
                            }
                        }
                        NAT_RELEASE_LONGARRAY_ELEMENTS(env, jLongParams, jParamArray);
                    }
                break;

                case AUTHORIZATION_EXCLUSIVE_MASK_INVALID:
                case AUTHORIZATION_EXCLUSIVE_MASK_HFECM:
                default:
                /* Add error print */
                    status = NOT_OK;
                break;
            }

            if(length > 0)
            {
                *num_of_element = length;
                status = OK;
            }
        }
    return status;

}

NATEXPORT jlong NATCALL NATPURCHASE_natRequestAuthorization(
            NatEnv* env, jclass thisClass, jint jPurchaseActionType, jobject jAuthorizationAuxiliaryData)
    {
        jlong        requestTag    = {0};
        STATUS      status    = ERROR;
        CASM_REQUEST_TAG        req_tag = CASM_INVALID_REQUEST_TAG;
        ULONG size_to_allocate = 0;
        PURCHASE_HEP_AUTHORIZATION_INFO  req_info = {0};

        if ((jPurchaseActionType != 0) && (jAuthorizationAuxiliaryData != 0))
        {
            req_info.data_ptr = NULL;
            status = DeSerializeAuthorizationAuxData(env, jAuthorizationAuxiliaryData,
                                     &req_info.num_of_elements, &req_info.mask, req_info.data_ptr, &req_info.device_info);

            if( (status == OK) && (req_info.num_of_elements > 0))
            {
                /* Though as of now both offer id and asset id is taking ULONG type, in future it may differ */
                if(req_info.mask & AUTHORIZATION_EXCLUSIVE_MASK_OFFER_ID)
                {
                    size_to_allocate = (req_info.num_of_elements * (sizeof(PURCHASE_OFFER_ID)));
                }
                else
                {
                    size_to_allocate = (req_info.num_of_elements * (sizeof(PURCHASE_ASSET_ID)));
                }
                req_info.data_ptr = APIMalloc(size_to_allocate);
            
                if(req_info.data_ptr != NULL)
                {
                    status |= DeSerializeAuthorizationAuxData(env, jAuthorizationAuxiliaryData,
                                      &req_info.num_of_elements, &req_info.mask, req_info.data_ptr, &req_info.device_info);

                    if(status == OK)
                    {
                            req_info.purchase_type =  (ULONG) jPurchaseActionType;
                            status |= ENGAPIPurchaseCheckAuthorization(&req_info, &req_tag);
                    }
                            APIFree(req_info.data_ptr);
                    }
                }
           else
           {
                  EPGE_DBG(("NATPURCHASE_natRequestAuthorization ERROR in DeSerializeAuthorizationAuxData"));
           }
        }

         NAT_SET_LONG_LO( requestTag, req_tag);

    return requestTag;

}

static STATUS SerializeAuthorizationStatusInfo(
                                  NatEnv* env, jobjectArray jStatusList, ULONG* num_of_element, void* data_ptr)
{
        STATUS    status    = ERROR;
        CASM_PURCHASE_AUTHORIZE_STATUS_PARAM* ca_list = (CASM_PURCHASE_AUTHORIZE_STATUS_PARAM*) data_ptr;
        JNI_AUTHORIZATION_STATUS_OBJREF jni_authorization_status  = NULLVAL;
        ULONG length = 0;
        ULONG count= 0;
        
        if (jStatusList != 0)
        {
             length = NAT_GET_ARRAY_LEN(env, jStatusList);
            for (count = 0; count < length; count++)
            {
                jni_authorization_status = (JNI_AUTHORIZATION_STATUS_OBJREF)NAT_GET_OBJREF(env,
                NAT_GET_OBJECTARRAY_ELEMENT(env, jStatusList, count));

                if ((jni_authorization_status != NULLVAL) &&  ((ca_list+count)->param_type == AUTHORIZATION_STATUS_PARAM_TYPE_HEP_DATA))
                {
                    NAT_SET_INT(env, jni_authorization_status, authorizationStatus, (jint)((ca_list+count)->data.hep.status));
                    /* similarly asset id also should handled here when the requirement arise */
                    NAT_SET_LONG_FROM_CINT(env, jni_authorization_status, authorizeItemId, ((ca_list+count)->data.hep.offer_id));
                    NAT_SET_LONG_FROM_CINT(env, jni_authorization_status, expiryDate, ((ca_list+count)->data.hep.expiration_date));
                    EPGE_DBG(("SerializeAuthorizationStatusInfo  offer_id = %u", ((ca_list+count)->data.hep.offer_id)));
                    EPGE_DBG(("SerializeAuthorizationStatusInfo  status = %u", ((ca_list+count)->data.hep.status)));
                    EPGE_DBG(("SerializeAuthorizationStatusInfo  expiration_date = %u", ((ca_list+count)->data.hep.expiration_date)));
                 }
            }

            if(length > 0)
            {
                *num_of_element = length;
                status = OK;
            }
        }
return status;

}

NATEXPORT void NATCALL NATPURCHASE_natGetAuthorizationStatusInfo(
                                NatEnv* env, jclass thisClass, jlong jRequestTag, jint jnumOfResult, jobjectArray jStatusList)
    {
        jint        retVal          = JNI_ERROR;
        STATUS      status    = ERROR;
        ULONG       length     = 0;
        void* data_ptr = NULL;
        ULONG request_tag = 0;
        ULONG num_of_element = (ULONG) jnumOfResult;

         request_tag = NAT_GET_LONG_LO(jRequestTag);

        if ((jStatusList != 0) && (request_tag != 0) && (num_of_element > 0))
        {
            data_ptr = APIMalloc((num_of_element * sizeof (CASM_PURCHASE_AUTHORIZE_STATUS_PARAM)));
            if(data_ptr != NULL)
            {
                    memset(data_ptr,0,(num_of_element * sizeof (CASM_PURCHASE_AUTHORIZE_STATUS_PARAM)));
                    status = ENGAPIPurchaseGetAuthorizationStatus(request_tag, num_of_element, data_ptr );
                    status |= SerializeAuthorizationStatusInfo(env, jStatusList, &length, data_ptr);
                    APIFree(data_ptr);
            }
         }
        
         if(status == OK)
        {
            retVal = JNI_OK;
        }

}

NATEXPORT jint NATCALL NATPURCHASE_natCancelAuthorizationRequest(
                                NatEnv* env, jclass thisClass, jlong jRequestTag)
    {
        jint        retVal          = JNI_ERROR;
        STATUS      status    = ERROR;
        ULONG request_tag = 0;

        request_tag = NAT_GET_LONG_LO(jRequestTag);

        if (request_tag != 0)
        {
                status = ENGAPIPurchaseDestoryAuthorizationResponse(request_tag);
         }
        
         if(status == OK)
        {
            retVal = JNI_OK;
}
    return retVal;

}

NATEXPORT jint NATCALL NATPURCHASE_natRequestPullEmm ( NatEnv* env, jclass thisClass, jlong joffer_id)
{
    jint                jRet                = JNI_ERROR;
    STATUS              status              = ERROR;
    ULONG               offer_id            = 0;

    offer_id = NAT_GET_LONG_LO(joffer_id);

    status = ENGAPIRequestPullEmm(offer_id);

    if (OK == status)
    {
        jRet = JNI_OK;
    }

    return jRet;
}
#endif /*FEATURE_ENABLE_HEP_SUPPORT*/



