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
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Javascript iVG Purchase Option object
*  File Name           :  jsivgpo.c
*  Author              :  Will Gibson
*
*  Description         :  This module implements the Javascript iVG Purchase
*                         Option object
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   gibsonw  $$Date:   Oct 26 2004 17:12:32  $
*
******************************************************************************/

#include "brow_cfg.h"

#if defined(JSIVG_SUPPORTED) && defined(JSIVGCS_SUPPORTED) && defined(JSIVGPO_SUPPORTED)

/* JS includes */
#include "jsapi.h"
#include "jsobj.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apiofs.h"
#include "apigui.h"
#include "jsivg.h"
#include "jsivgpo.h"
#include "brow_lib.h"
#include "frame.h"
#include "browser.h"
#include "apicagen.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

/* iVG interface header */
#include "n3t309.h"

/* Length of iVG price property */
#define PRICE_PROPERTY_SIZE                         (6)

/* Size of buffer allocated for handling price strings.  IMPORTANT: This
   must also be large enough to hold all data associated with the purchase
   information; purchase response and purchase slot buffers used when purchasing
   an option i.e. 9 bytes - see comments below for JSiVGPurchOpt_Purchase() */
#define MAX_PRICE_STRING_LENGTH                     (30)

/* Constants for spending limit problem */
#define JSIVG_INDIVIDUAL_LIMIT_EXCEEDED             (1)
#define JSIVG_CUMULATIVE_LIMIT_EXCEEDED             (2)

/* IMPORTANT: THIS IS A TEMPORARY ENTITLEMENT TYPE ID WHICH MUST EVENTUALLY BE ADDED
   TO THE N3T309 INTERFACE HEADER ONCE AGREED BY NDS ISRAEL.  THE VALUE OF THIS ID
   MUST NOT CONFLICT WITH THE CURRENT ENTITLEMENT TYPES SUPPORTED BY THIS HEADER i.e.
   IVG_PAY_PER_VIEW.  PLEASE ENSURE HOWEVER THIS VALUE MATCHES THE IVG_XTV_RENT
   DEFINITION USED BY THE WINDOWS SIMULATOR (CA_IVG.C) */
#define IVG_XTV_RENT                                (11)

typedef struct jsivgpo_private_data
{
    ULONG requestHandle;
    UBYTE optionIndex;
} JSIVGPO_PRIVATE_DATA;

enum jsivgpo_instance_prop_ids
{
	JSIVG_IPROP_ENTITLEMENT        = -1,
    JSIVG_IPROP_PURCHASESTATUS     = -2,
    JSIVG_IPROP_CREDLIMITEXCEEDED  = -3,
    JSIVG_IPROP_PARRATINGEXCEEDED  = -4,
    JSIVG_IPROP_SPENDLIMITEXCEEDED = -5,
    JSIVG_IPROP_SPENDLIMITPROBLEM  = -6,
    JSIVG_IPROP_PRICE              = -7,
    JSIVG_IPROP_CAOSDNUMBER        = -8
};

enum jsivgpo_static_prop_ids
{
    JSIVG_SPROP_ENTITLEMENTPAYPERVIEW = -1,
    JSIVG_SPROP_ENTITLEMENTXTVRENT    = -2,
    JSIVG_SPROP_PURCHASEALLOWED       = -3,
    JSIVG_SPROP_PURCHASENOTALLOWED    = -4,
    JSIVG_SPROP_PURCHASENEGOTIABLE    = -5,
    JSIVG_SPROP_INDIVIDUALSPENDLIMIT  = -6,
    JSIVG_SPROP_CUMULATIVESPENDLIMIT  = -7
};

static JSBool JSiVGPurchOptConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void JSiVGPurchOptFinalizer(JSContext *cx, JSObject *obj);
static JSBool JSiVGPurchOpt_GetInstanceProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSiVGPurchOpt_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSiVGPurchOpt_Purchase(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static STATUS GetOptionPrice(ULONG request_handle, UBYTE option_index, CA_DATA *price_string);

static JSPropertySpec f_jsiVGPurchOptInstanceProperties[] = {
    {"entitlement",            JSIVG_IPROP_ENTITLEMENT,        JSPROP_PERMANENT | JSPROP_READONLY, JSiVGPurchOpt_GetInstanceProperty, NULL},
    {"purchaseStatus",         JSIVG_IPROP_PURCHASESTATUS,     JSPROP_PERMANENT | JSPROP_READONLY, JSiVGPurchOpt_GetInstanceProperty, NULL},
    {"creditLimitExceeded",    JSIVG_IPROP_CREDLIMITEXCEEDED,  JSPROP_PERMANENT | JSPROP_READONLY, JSiVGPurchOpt_GetInstanceProperty, NULL},
    {"parentalRatingExceeded", JSIVG_IPROP_PARRATINGEXCEEDED,  JSPROP_PERMANENT | JSPROP_READONLY, JSiVGPurchOpt_GetInstanceProperty, NULL},
    {"spendingLimitExceeded",  JSIVG_IPROP_SPENDLIMITEXCEEDED, JSPROP_PERMANENT | JSPROP_READONLY, JSiVGPurchOpt_GetInstanceProperty, NULL},
    {"spendingLimitProblem",   JSIVG_IPROP_SPENDLIMITPROBLEM,  JSPROP_PERMANENT | JSPROP_READONLY, JSiVGPurchOpt_GetInstanceProperty, NULL},
    {"price",                  JSIVG_IPROP_PRICE,              JSPROP_PERMANENT | JSPROP_READONLY, JSiVGPurchOpt_GetInstanceProperty, NULL},
    {"caOsdNumber",            JSIVG_IPROP_CAOSDNUMBER,        JSPROP_PERMANENT | JSPROP_READONLY, JSiVGPurchOpt_GetInstanceProperty, NULL},
    {0}
};

static JSPropertySpec f_jsiVGPurchOptStaticProperties[] = {
    {"IVG_PAY_PER_VIEW",              JSIVG_SPROP_ENTITLEMENTPAYPERVIEW, JSPROP_PERMANENT | JSPROP_READONLY, JSiVGPurchOpt_GetStaticProperty, NULL},
    {"IVG_XTV_RENT",                  JSIVG_SPROP_ENTITLEMENTXTVRENT,    JSPROP_PERMANENT | JSPROP_READONLY, JSiVGPurchOpt_GetStaticProperty, NULL},
    {"IVG_PURCHASE_ALLOWED",          JSIVG_SPROP_PURCHASEALLOWED,       JSPROP_PERMANENT | JSPROP_READONLY, JSiVGPurchOpt_GetStaticProperty, NULL},
    {"IVG_PURCHASE_NOT_ALLOWED",      JSIVG_SPROP_PURCHASENOTALLOWED,    JSPROP_PERMANENT | JSPROP_READONLY, JSiVGPurchOpt_GetStaticProperty, NULL},
    {"IVG_PURCHASE_NEGOTIABLE",       JSIVG_SPROP_PURCHASENEGOTIABLE,    JSPROP_PERMANENT | JSPROP_READONLY, JSiVGPurchOpt_GetStaticProperty, NULL},
    {"IVG_INDIVIDUAL_LIMIT_EXCEEDED", JSIVG_SPROP_INDIVIDUALSPENDLIMIT,  JSPROP_PERMANENT | JSPROP_READONLY, JSiVGPurchOpt_GetStaticProperty, NULL},
    {"IVG_CUMULATIVE_LIMIT_EXCEEDED", JSIVG_SPROP_CUMULATIVESPENDLIMIT,  JSPROP_PERMANENT | JSPROP_READONLY, JSiVGPurchOpt_GetStaticProperty, NULL},
    {0}
};

static JSFunctionSpec f_jsiVGPurchOptInstanceMethods[] = {
    {"Purchase", JSiVGPurchOpt_Purchase, 1, 0, 0},
    {0}
};

static JSClass f_jsivgpo_class = {
    "iVG_PurchaseOption",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSiVGPurchOptFinalizer,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/* Object prototype */
static JSObject *f_jsivgpo_proto = NULL;


/*****************************************************************************
*
* Function Name : CreateJSiVGPurchaseOption
* Description   : Creates a new JS iVG_PurchaseOption object
*
* Parameters    : JSContext *, ULONG, UBYTE
* Changes       :
* Returns       : Pointer to a JS iVG_PurchaseOption object if successful
*
*****************************************************************************/
JSObject *CreateJSiVGPurchaseOption(JSContext *cx, ULONG requestHandle, UBYTE optionIndex)
{
    JSObject *jsPurchOpt = NULL;
    JSIVGPO_PRIVATE_DATA *pdata;

    jsPurchOpt = JS_NewObject(cx, &f_jsivgpo_class, f_jsivgpo_proto, NULL);

	if (jsPurchOpt != NULL)
	{
        pdata = JS_malloc(cx, sizeof(JSIVGPO_PRIVATE_DATA));

        if (pdata != NULL)
        {
            pdata->requestHandle = requestHandle;
            pdata->optionIndex = optionIndex;

            /* Store this information as private data */
			JS_SetPrivate(cx, jsPurchOpt, pdata);
		}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"CreateJSiVGPurchaseOption: pdata");
		}
    }

    return jsPurchOpt;
}

/*****************************************************************************
*
* Function Name : InitJSiVGPurchOptClass
* Description   : Initialises the JS iVG_PurchaseOption object class
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : Initialised class prototype
*
*****************************************************************************/
JSObject *InitJSiVGPurchOptClass(JSContext *cx, JSObject *obj)
{
    f_jsivgpo_proto = JS_InitClass(cx,
                                   obj,
                                   NULL,
                                   &f_jsivgpo_class,
                                   JSiVGPurchOptConstruct,            /* Constructor */
                                   0,                                 /* No args for constructor */
                                   f_jsiVGPurchOptInstanceProperties, /* Instance properties */
                                   f_jsiVGPurchOptInstanceMethods,    /* Instance methods */
                                   f_jsiVGPurchOptStaticProperties,   /* Static properties */
                                   NULL);
    return f_jsivgpo_proto;
}

/*****************************************************************************
*
* Function Name : JSiVGPurchOptConstruct
* Description   : Constructor for the iVG_PurchaseOption object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_FALSE always.  iVG_PurchaseOption objects can only be
*                 created by calling the GetPurchaseOption() method of the
*                 iVG_CaStatus object.
*
*****************************************************************************/
static JSBool JSiVGPurchOptConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
#ifdef REPORT_WARNINGS
    Browser_ReportWarning("JS iVG_PurchaseOption objects cannot be created using the \"new xxx()\" construct\n");
#endif
    return JS_FALSE;
}

/*****************************************************************************
*
* Function Name : JSiVGPurchOptFinalizer
* Description   : Destructor for the iVG_PurchaseOption object
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static void JSiVGPurchOptFinalizer(JSContext *cx, JSObject *obj)
{
    JSIVGPO_PRIVATE_DATA *pdata = JS_GetPrivate(cx, obj);

    /* Free all private data */
    if (pdata != NULL)
    {
        JS_free(cx, pdata);
    }
}

/*****************************************************************************
*
* Function Name : JSiVGPurchOpt_GetInstanceProperty
* Description   : Gets an instance property of the iVG_PurchaseOption object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
* Changes       :
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVGPurchOpt_GetInstanceProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal = JS_TRUE;
    UBYTE data[MAX_PRICE_STRING_LENGTH];
    JSIVGPO_PRIVATE_DATA *pdata;
    int length = sizeof(data);
    BOOLEAN bFlag = FALSE;  /* General purpose flag */
    CA_DATA price_string;
    int ivg_status;
    STATUS status;
    jsint slot;

    if (JSVAL_IS_INT(id))
    {
        /* Initialise the return value to undefined */
        *vp = JSVAL_VOID;

        pdata = JS_GetPrivate(cx, obj);

        if (pdata != NULL)
        {
            slot = JSVAL_TO_INT(id);

            switch (slot)
            {
                case JSIVG_IPROP_ENTITLEMENT:

                    ivg_status = iVG_GetPurchaseInfo((unsigned long)(pdata->requestHandle), (int)pdata->optionIndex, IVG_ENTITLEMENT_TYPE, &length, (unsigned char *)data);

#ifdef OUTPUT_DEBUG_INFO
		            DEBUG_OutputDebugString("iVG_GetPurchaseInfo(%d, %d, %s, &%d, %02x) => %s\n",
                                            pdata->requestHandle,
                                            pdata->optionIndex,
                                            "IVG_ENTITLEMENT_TYPE",
                                            length,
                                            data[0],
                                            DebugiVGErrorCodeString(ivg_status));
#endif

                    if (ivg_status == IVG_STATUS_OK)
                    {
                        *vp = INT_TO_JSVAL(data[0]);
                    }
                    break;

                case JSIVG_IPROP_PURCHASESTATUS:
                    ivg_status = iVG_GetPurchaseInfo((unsigned long)(pdata->requestHandle), (int)pdata->optionIndex, IVG_PURCHASE_STATUS, &length, (unsigned char *)data);

#ifdef OUTPUT_DEBUG_INFO
		            DEBUG_OutputDebugString("iVG_GetPurchaseInfo(%d, %d, %s, &%d, %02x) => %s\n",
                                            pdata->requestHandle,
                                            pdata->optionIndex,
                                            "IVG_PURCHASE_STATUS",
                                            length,
                                            data[0],
                                            DebugiVGErrorCodeString(ivg_status));
#endif

                    if (ivg_status == IVG_STATUS_OK)
                    {
                        *vp = INT_TO_JSVAL(data[0]);
                    }
                    break;

                case JSIVG_IPROP_CREDLIMITEXCEEDED:

                    ivg_status = iVG_GetPurchaseInfo((unsigned long)(pdata->requestHandle), (int)pdata->optionIndex, IVG_IS_CREDIT_LIMIT_EXCEEDED, &length, (unsigned char *)data);

#ifdef OUTPUT_DEBUG_INFO
		            DEBUG_OutputDebugString("iVG_GetPurchaseInfo(%d, %d, %s, &%d, %02x) => %s\n",
                                            pdata->requestHandle,
                                            pdata->optionIndex,
                                            "IVG_IS_CREDIT_LIMIT_EXCEEDED",
                                            length,
                                            data[0],
                                            DebugiVGErrorCodeString(ivg_status));
#endif

                    if (ivg_status == IVG_STATUS_OK)
                    {
                        if (data[0] == (UBYTE)IVG_CREDIT_LIMIT_EXCEEDED)
                        {
                            bFlag = TRUE;
                        }
                        *vp = BOOLEAN_TO_JSVAL(bFlag);
                    }
                    break;

                case JSIVG_IPROP_PARRATINGEXCEEDED:

                    ivg_status = iVG_GetPurchaseInfo((unsigned long)(pdata->requestHandle), (int)pdata->optionIndex, IVG_IS_RATING_LIMIT_EXCEEDED, &length, (unsigned char *)data);

#ifdef OUTPUT_DEBUG_INFO
		            DEBUG_OutputDebugString("iVG_GetPurchaseInfo(%d, %d, %s, &%d, %02x) => %s\n",
                                            pdata->requestHandle,
                                            pdata->optionIndex,
                                            "IVG_IS_RATING_LIMIT_EXCEEDED",
                                            length,
                                            data[0],
                                            DebugiVGErrorCodeString(ivg_status));
#endif

                    if (ivg_status == IVG_STATUS_OK)
                    {
                        if (data[0] == (UBYTE)IVG_RATING_LIMIT_EXCEEDED)
                        {
                            bFlag = TRUE;
                        }
                        *vp = BOOLEAN_TO_JSVAL(bFlag);
                    }
                    break;

                case JSIVG_IPROP_SPENDLIMITEXCEEDED:

                    ivg_status = iVG_GetPurchaseInfo((unsigned long)(pdata->requestHandle), (int)pdata->optionIndex, IVG_IS_SPENDING_LIMIT_EXCEEDED, &length, (unsigned char *)data);

#ifdef OUTPUT_DEBUG_INFO
		            DEBUG_OutputDebugString("iVG_GetPurchaseInfo(%d, %d, %s, &%d, %02x) => %s\n",
                                            pdata->requestHandle,
                                            pdata->optionIndex,
                                            "IVG_IS_SPENDING_LIMIT_EXCEEDED",
                                            length,
                                            data[0],
                                            DebugiVGErrorCodeString(ivg_status));
#endif

                    if (ivg_status == IVG_STATUS_OK)
                    {
                        if (data[0] != (UBYTE)IVG_NO_LIMIT_PROBLEM)
                        {
                            bFlag = TRUE;
                        }
                        *vp = BOOLEAN_TO_JSVAL(bFlag);
                    }
                    break;

                case JSIVG_IPROP_SPENDLIMITPROBLEM:

                    ivg_status = iVG_GetPurchaseInfo((unsigned long)(pdata->requestHandle), (int)pdata->optionIndex, IVG_IS_SPENDING_LIMIT_EXCEEDED, &length, (unsigned char *)data);

#ifdef OUTPUT_DEBUG_INFO
		            DEBUG_OutputDebugString("iVG_GetPurchaseInfo(%d, %d, %s, &%d, %02x) => %s\n",
                                            pdata->requestHandle,
                                            pdata->optionIndex,
                                            "IVG_IS_SPENDING_LIMIT_EXCEEDED",
                                            length,
                                            data[0],
                                            DebugiVGErrorCodeString(ivg_status));
#endif

                    if (ivg_status == IVG_STATUS_OK)
                    {
                        if (data[0] == (UBYTE)IVG_SPENDING_LIMIT_EXCEEDED)
                        {
                            *vp = INT_TO_JSVAL(JSIVG_INDIVIDUAL_LIMIT_EXCEEDED);
                        }
                        else if (data[0] == IVG_CUMMULATIVE_SPENDING_LIMIT_EXCEEDED)
                        {
                            *vp = INT_TO_JSVAL(JSIVG_CUMULATIVE_LIMIT_EXCEEDED);
                        }
                    }
                    break;

                case JSIVG_IPROP_PRICE:

                    price_string.buffer = data;
                    price_string.buffer_length = sizeof(data);

                    status = GetOptionPrice(pdata->requestHandle, pdata->optionIndex, &price_string);

                    if (status == OK)
                    {
                        *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)price_string.buffer));
                    }
                    break;

                case JSIVG_IPROP_CAOSDNUMBER:

                    ivg_status = iVG_GetPurchaseInfo((unsigned long)(pdata->requestHandle), (int)pdata->optionIndex, IVG_CA_OSD_NUMBER, &length, (unsigned char *)data);
#ifdef OUTPUT_DEBUG_INFO
		            DEBUG_OutputDebugString("iVG_GetPurchaseInfo(%d, %d, %s, &%d, %02x) => %s\n",
                                            pdata->requestHandle,
                                            pdata->optionIndex,
                                            "IVG_CA_OSD_NUMBER",
                                            length,
                                            data[0],
                                            DebugiVGErrorCodeString(ivg_status));
#endif
                    if (ivg_status == IVG_STATUS_OK)
                    {
                        *vp = INT_TO_JSVAL(data[0]);
                    }
                    break;

                default:

                    jsbRetVal = JS_FALSE;
                    break;
            }
        }
    }
    else
    {
        jsbRetVal = JS_FALSE;
    }

    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name : JSiVGPurchOpt_GetStaticProperty
* Description   : Gets a static property of the iVG_PurchaseOption object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
* Changes       :
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVGPurchOpt_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal = JS_TRUE;
    jsint slot;

    if (JSVAL_IS_INT(id))
    {
        slot = JSVAL_TO_INT(id);

        switch (slot)
        {
            case JSIVG_SPROP_ENTITLEMENTPAYPERVIEW:
                *vp = INT_TO_JSVAL(IVG_PAY_PER_VIEW);
                break;

            case JSIVG_SPROP_ENTITLEMENTXTVRENT:
                *vp = INT_TO_JSVAL(IVG_XTV_RENT);
                break;

            case JSIVG_SPROP_PURCHASEALLOWED:
                *vp = INT_TO_JSVAL(IVG_PURCHASE_ALLOWED);
                break;

            case JSIVG_SPROP_PURCHASENOTALLOWED:
                *vp = INT_TO_JSVAL(IVG_PURCHASE_NOT_ALLOWED);
                break;

            case JSIVG_SPROP_PURCHASENEGOTIABLE:
                *vp = INT_TO_JSVAL(IVG_PURCHASE_NEGOTIABLE);
                break;

            case JSIVG_SPROP_INDIVIDUALSPENDLIMIT:
                *vp = INT_TO_JSVAL(JSIVG_INDIVIDUAL_LIMIT_EXCEEDED);
                break;

            case JSIVG_SPROP_CUMULATIVESPENDLIMIT:
                *vp = INT_TO_JSVAL(JSIVG_CUMULATIVE_LIMIT_EXCEEDED);
                break;

            default:
                *vp = JSVAL_VOID;
                break;
        }
    }
    else
    {
        jsbRetVal = JS_FALSE;
    }

    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name : JSiVGPurchOpt_Purchase
* Description   : Purchase() method for the iVG_PurchaseOption object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE always
*
*****************************************************************************/
static JSBool JSiVGPurchOpt_Purchase(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbSuccess = JS_FALSE;
    UBYTE price_string_buffer[MAX_PRICE_STRING_LENGTH];
    UBYTE purchase_data[9];
    JSIVGPO_PRIVATE_DATA *pdata;
    BOOLEAN b_slot_available;
    UBYTE entitlement_type;
    UBYTE *szTitle = NULL;
    CA_DATA price_string;
    int slot_number = -1;
    int ivg_status;
    int length = 1;
    STATUS status;

    /* Check for a title string argument */
    if ((argc == 1) && JSVAL_IS_STRING(argv[0]))
    {
        /* Check whether there is a free NVRAM slot available to store a record
           of the interactive purchase */
        status = APPMGRIsPurchaseSlotFree(&b_slot_available);

        /* If there is a slot available */
        if ((status == OK) && (b_slot_available))
        {
            szTitle = (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0]));

            if (szTitle != NULL)
            {
                /* Ensure the title is not an empty string */
                if (*szTitle == '\0')
                {
                    szTitle = NULL;
                }
            }

            if (szTitle != NULL)
            {
                /* Get the request handle and option index for this object */
                pdata = JS_GetPrivate(cx, obj);

                if (pdata != NULL)
                {
                    price_string.buffer = price_string_buffer;
                    price_string.buffer_length = sizeof(price_string_buffer);

                    /* Get the option price string before we action the purchase as the
                       option will cease to exist for this request handle after the
                       purchase is complete. */
                    status = GetOptionPrice(pdata->requestHandle, pdata->optionIndex, &price_string);

                    if (status == OK)
                    {
                        /* Determine the entitlement type of the option */
                        ivg_status = iVG_GetPurchaseInfo((unsigned long)(pdata->requestHandle),
                                                         (int)pdata->optionIndex,
                                                         IVG_ENTITLEMENT_TYPE,
                                                         &length,
                                                         (unsigned char *)&entitlement_type);

#ifdef OUTPUT_DEBUG_INFO
		                DEBUG_OutputDebugString("iVG_GetPurchaseInfo(%d, %d, %s, &%d, %02x) => %s\n",
                                                pdata->requestHandle,
                                                pdata->optionIndex,
                                                "IVG_ENTITLEMENT_TYPE",
                                                length,
                                                entitlement_type,
                                                DebugiVGErrorCodeString(ivg_status));
#endif

                        if (ivg_status == IVG_STATUS_OK)
                        {
                            /* Setup the purchase information */
                            purchase_data[0] = 1;  /* Pete reckons this should be 1 - to be confirmed by Raquel */
                            purchase_data[1] = entitlement_type;

                            /* Request the purchase of this option using the data buffer to
                               store all data associated with the purchase information; purchase
                               response and purchase slot buffers.

                               Data buffer byte layout:

                                    XXYZZZZZZ   (9 bytes total size)

                               X = Purchase information buffer data
                               Y = Purchase response buffer data
                               Z = Purchase slot buffer data
                            */
                            ivg_status = iVG_PurchaseRequest((unsigned long)pdata->requestHandle,
                                                             (int)pdata->optionIndex,
                                                             purchase_data,
                                                             purchase_data + 2,
                                                             purchase_data + 3);

#ifdef OUTPUT_DEBUG_INFO
		                    DEBUG_OutputDebugString("iVG_PurchaseRequest(%d, %d, %02x%02x, %02x, %02x%02x%02x%02x%02x%02x) => %s\n",
                                                    pdata->requestHandle,
                                                    pdata->optionIndex,
                                                    purchase_data[0],
                                                    purchase_data[1],
                                                    purchase_data[2],
                                                    purchase_data[3],
                                                    purchase_data[4],
                                                    purchase_data[5],
                                                    purchase_data[6],
                                                    purchase_data[7],
                                                    purchase_data[8],
                                                    DebugiVGErrorCodeString(ivg_status));
#endif

                            if (ivg_status == IVG_STATUS_OK)
                            {
                                /* If the option has been successfully purchased */
                                if (purchase_data[2] == (UBYTE)IVG_PURCHASE_SUCCESS)
                                {
                                    /* Extract the slot number used */
                                    slot_number = purchase_data[3];
                                    slot_number <<= 8;
                                    slot_number |= purchase_data[4];

                                    /* Store a record of this purchase */
                                    status = APPMGRStorePurchaseRecord((USHORT)slot_number, szTitle, price_string.buffer);
#ifdef REPORT_WARNINGS
                                    if (status != OK)
                                    {
                                        Browser_ReportWarning("Failed to store purchase record (%s)\n", szTitle);
                                    }
#endif
                                }
                            } /* ivg_status == IVG_STATUS_OK */
                        } /* ivg_status == IVG_STATUS_OK */
                    } /* status == OK */
                } /* pdata != NULL */
            } /* szTitle != NULL */
#ifdef REPORT_WARNINGS
            else
            {
                Browser_ReportWarning("Failed to purchase option - no title provided\n");
            }
#endif
        }
        jsbSuccess = JS_TRUE;
    }
    /* Return the slot number used */
    *rval = INT_TO_JSVAL(slot_number);

    return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : GetOptionPrice
* Description   : Gets the price string associated with a particular purchase
*                 option
*
* Parameters    : request_handle - Request handle
*                 option_index   - Option index number
*                 price_string   - Pointer to a CA_DATA structure for storing
*                                  the price string
* Changes       :
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
static STATUS GetOptionPrice(ULONG request_handle, UBYTE option_index, CA_DATA *price_string)
{
    STATUS status = ERROR;
    UBYTE data[PRICE_PROPERTY_SIZE];
    int length = sizeof(data);
    GCA_STATUS gca_status;
    ULONG token_price;
    int ivg_status;

    if (price_string != NULL)
    {
        ivg_status = iVG_GetPurchaseInfo((unsigned long)(request_handle), (int)option_index, IVG_PRICE, &length, (unsigned char *)&data[0]);

#ifdef OUTPUT_DEBUG_INFO
		DEBUG_OutputDebugString("iVG_GetPurchaseInfo(%d, %d, %s, &%d, %02x%02x%02x%02x%02x%02x) => %s\n",
                                request_handle,
                                option_index,
                                "IVG_PRICE",
                                length,
                                data[0],
                                data[1],
                                data[2],
                                data[3],
                                data[4],
                                data[5],
                                DebugiVGErrorCodeString(ivg_status));
#endif

        if (ivg_status == IVG_STATUS_OK)
        {
            /* Get the price in tokens */
            token_price = data[0];
            token_price <<= 8;
            token_price |= data[1];
            token_price <<= 8;
            token_price |= data[2];
            token_price <<= 8;
            token_price |= data[3];

            /* Ignore the currency ID returned. The Core does not support multiple
               currencies.  Therefore we must assume the currency in use for this
               option price is the currency whose currency table has been acquired
               by the Core. */

            /* Convert the token price to a price string */
            gca_status = APICaGetPriceString(token_price, price_string);

            if (gca_status == GCA_OK)
            {
                status = OK;
            }
        }
    }
    return status;
}

#else /* defined(JSIVG_SUPPORTED) && defined(JSIVGCS_SUPPORTED) && defined(JSIVGPO_SUPPORTED) */

/* Keep the build machine happy */
static int jsivgpo_dummy = 0;

#endif /* defined(JSIVG_SUPPORTED) && defined(JSIVGCS_SUPPORTED) && defined(JSIVGPO_SUPPORTED) */
