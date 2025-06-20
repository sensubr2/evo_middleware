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
*  Project Name        :  AppEngine
*  Task/Module Name    :  Parsing of HEP History
*  File Name           :  hephistoryparser.c
*  Author              :  Goklakrishnan R
*  Originated          :
*
*  Description         :  Parsing of HEP history
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/

#include "string.h"
#include "type.h"
#ifdef FEATURE_XMLDOM_PARSER
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apicontext.h"
#include "ieng_cfg.h"

#include "ixml.h"

#include "apiinit.h"
#include "apiprov.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "memcfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "corestubs.h"
#include "istorage.h"
#include "favourites.h"
#include "transportstream.h"
#include "onsim.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "hephistoryparser.h"

#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_HEPHISTORYPARSER_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*
* this tag are used to get the HEP history info
* from the XML file received from server
*/
#define TAG_HEP_PURCHASE_HISTORY_RESPONSE   "hep:purchaseHistoryResponse"
#define TAG_RECORD                          "record"
#define TAG_HEP_HOUSEHOLDID                 "hep:householdId"
#define TAG_HEP_NUM_RECORDS                 "hep:numRecords"
#define TAG_HEP_TOTAL_RECORDS               "hep:totalRecords"
#define TAG_HEP_IS_FIRST_PAGE               "hep:isFirstPage"
#define TAG_HEP_IS_LAST_PAGE                "hep:isLastPage"

#define TAG_PURCHASE_ID                     "purchaseId"
#define TAG_ITEM_STATUS                     "itemStatus"
#define TAG_PURCHASED                       "purchased"

#define TAG_PURCHASING_DEVICE               "purchasingDevice"
#define TAG_DEVICE_ID                       "deviceId"
#define TAG_ID_TYPE                         "idType"
#define TAG_DEVICE_TYPE                     "deviceType"

#define TAG_OFFER_ID                        "offerId"
#define TAG_PURCHASE_DATE                   "purchaseDate"
#define TAG_START_DATE                      "startDate"
#define TAG_EXPIRATION_DATE                 "expirationDate"
#define TAG_PRICE                           "price"

#define TAG_BILLING_RECORD                  "billingRecord"
#define TAG_ASSET_BILLING_RECORD            "assetBillingRecord"
#define TAG_PROVIDER_ID                     "providerId"
#define TAG_ASSET_ID                        "assetId"
#define TAG_PROVIDER_CODE                   "providerCode"
#define TAG_ASSET_TITLE                     "assetTitle"
#define TAG_PARENTAL_RATING                 "parentalRating"

#define TAG_META_DATA                       "metadata"
#define TAG_AUTHORIZATION_TYPE              "authorizationType"
#define TAG_END_DATE                        "endDate"
#define TAG_SMS_ID                          "smsId"

#define TAG_PAYMENT_INFO                    "paymentInfo"
#define TAG_PAYMENT_TYPE                    "paymentType"

typedef enum _HISTORY_LIST_ERROR{
    LIST_OK,
    LIST_ERROR,
    LIST_EMPTY,
    LIST_NULL
}HISTORY_LIST_ERROR;

/* Function prototypes */

static STATUS ProcessPurchaseHistoryResponse(_in_ IXML_Node* node,
        _in_out_ PURCHASE_HISTORY_LIST** history_list,
        _in_ PURCHASE_HISTORY_PAGE_INFO *history_page_info);

static STATUS ProcessRecord(_in_ IXML_Node* node, _out_ PURCHASE_HISTORY_RECORD* record);

static STATUS ProcessPaymentInfo(_in_ IXML_Node* node, _out_ PAYMENT_INFO** payment_info);

static STATUS ProcessMetaData(_in_ IXML_Node* node, _out_ META_DATA** meta_data);

static STATUS ProcessAssetBillingRecord(_in_ IXML_Node* node,
        _out_ ASSET_BILLING_RECORD** asset_billing_record);

static STATUS ProcessCDataBillingRecord(_in_ UBYTE *xml_data,
        _out_ BILLING_RECORD** billing_record);

static STATUS ProcessBillingRecord(_in_ IXML_Node* node,
        _out_ BILLING_RECORD** billing_record);

static STATUS ProcessPurchasingDevice(_in_ IXML_Node* node,
        _out_ PURCHASING_DEVICE_INFO** device_info);

static HISTORY_LIST_ERROR HEPHistoryList_Create(_out_ PURCHASE_HISTORY_LIST** list);

static HISTORY_LIST_ERROR HEPHistoryList_AddElement(_in_ PURCHASE_HISTORY_LIST* list,
        _in_ PURCHASE_HISTORY_RECORD* record);

static void FreeRecord(_in_ PURCHASE_HISTORY_RECORD* record);

static void FreeDeviceInfo(_in_ PURCHASING_DEVICE_INFO* device_info);

static void FreeAssetBillingRecord(_in_ ASSET_BILLING_RECORD* asset_billing_record);

static void FreeBillingRecord(_in_ BILLING_RECORD* billing_record);

static void FreeMataData(_in_ META_DATA* meta_data);

static void FreePaymentInfo(_in_ PAYMENT_INFO* payment_info);

static void CloneString(_out_ UBYTE** dst, _in_ UBYTE* src);

static LONG safeStrCmp(_in_ const UBYTE* dst, _in_ const UBYTE* src);

/* Helper functions */
static LONG safeStrCmp(_in_ const UBYTE* dst, _in_ const UBYTE* src)
{
    if (src && dst)
    {
        return(strcmp((const char *)src,(const char *)dst));
    }
    return 1;
}

static void CloneString(_out_ UBYTE** dst, _in_ UBYTE* src)
{
    if (!src)
    {
        *dst = NULL;
        return;
    }
    *dst = APIMalloc((strlen((const char *)src) + NULL_TER_LEN));
    if (!(*dst))
    {
        return;
    }
    memset(*dst, 0, (strlen((const char *)src) + NULL_TER_LEN));
    strcpy((char *)*dst, (const char *)src);
}

static STATUS ProcessPurchaseHistoryResponse(_in_ IXML_Node* node,
    _in_out_ PURCHASE_HISTORY_LIST** history_list, _in_ PURCHASE_HISTORY_PAGE_INFO *history_page_info)
{
    STATUS status = OK;
    ULONG node_count = 0;
    UBYTE *str = NULL;
    PURCHASE_HISTORY_LIST* list = NULL;
    PURCHASE_HISTORY_RECORD* record = NULL;

    HEPHistoryList_Create(&list); /* need to free it for 2nd if loop */
    if (!list)
    {
        EPGE_DBG(("ProcessPurchaseHistoryResponse() <HEPHistoryList_Create failed>"));
        *history_list = NULL;
        return ERROR;
    }

    str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
    if (safeStrCmp((const UBYTE *)str, (const UBYTE *)TAG_HEP_PURCHASE_HISTORY_RESPONSE))
    {
        EPGE_DBG(("ProcessPurchaseHistoryResponse() <ERROR: could not find hep:purchaseHistoryResponse in xml> "));
        *history_list = NULL;
        return ERROR;
    }

    node = iengine_ixmlNode_getFirstChild(node);
    str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
    while (safeStrCmp((const UBYTE*)str,(const UBYTE*)TAG_RECORD))
    {
        if (!node)
        {
            EPGE_DBG(("ProcessPurchaseHistoryResponse() <node is null> "));
            break;
        }

        if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)TAG_HEP_HOUSEHOLDID))
        {
            str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
            APPBASE_Atoi((UBYTE *)str, &history_page_info->house_hold_id);
            EPGE_DBG(("ProcessPurchaseHistoryResponse() <house_hold_id = %u>",
                 history_page_info->house_hold_id));
        }
        else if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)TAG_HEP_NUM_RECORDS))
        {
            str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
            APPBASE_Atoi((UBYTE *)str, &history_page_info->num_records);
            node_count = history_page_info->num_records;
            EPGE_DBG(("ProcessPurchaseHistoryResponse() <num_records = %u>", node_count));
        }
        else if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)TAG_HEP_TOTAL_RECORDS))
        {
            str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
            APPBASE_Atoi((UBYTE *)str, &history_page_info->total_records);
            EPGE_DBG(("ProcessPurchaseHistoryResponse() <total_records>",
                history_page_info->total_records));
        }
        else if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)TAG_HEP_IS_FIRST_PAGE))
        {
            str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
            history_page_info->is_first_page = (!safeStrCmp((const UBYTE *)str, (const UBYTE*)"true")) ? TRUE : FALSE;
            EPGE_DBG(("ProcessPurchaseHistoryResponse() <is_first_page = %d>", history_page_info->is_first_page));
        }
        else if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)TAG_HEP_IS_LAST_PAGE))
        {
            str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
            history_page_info->is_last_page = (!safeStrCmp((const UBYTE *)str, (const UBYTE*)"true"))? TRUE : FALSE;
            EPGE_DBG(("ProcessPurchaseHistoryResponse() <is_last_page = %d>", history_page_info->is_last_page));
        }
        node = iengine_ixmlNode_getNextSibling(node);
        str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
        if (str)
        {
            EPGE_DBG(("ProcessPurchaseHistoryResponse() <str = %s>", str));
        }
    }

    while ((node_count) && (NULL != node))
    {
        if (safeStrCmp((const UBYTE*)str,(const UBYTE*)TAG_RECORD))
        {
            EPGE_DBG(("ProcessPurchaseHistoryResponse() <ERROR: could not find record in xml> "));
            break;
        }

        record = APIMalloc(sizeof(PURCHASE_HISTORY_RECORD));
        if (!record)
        {
            EPGE_ERROR_DBG(("ProcessPurchaseHistoryResponse() <Malloc failed> size = %d", sizeof(PURCHASE_HISTORY_RECORD)));
            break;
        }
        memset(record,0,sizeof(PURCHASE_HISTORY_RECORD));
        status = ProcessRecord(node, record);
        EPGE_DBG(("ProcessPurchaseHistoryResponse() <ProcessRecord() status = %d>", status));

        if (status != OK)
        {
            MEM_FREE(&record);
            break;
        }
        HEPHistoryList_AddElement(list, record);
        node_count--;
        node = iengine_ixmlNode_getNextSibling(node);
        str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
    }
    *history_list = list;
    return status;
}

static STATUS ProcessRecord(_in_ IXML_Node* node, _out_ PURCHASE_HISTORY_RECORD* record)
{
    STATUS status = ERROR;
    UBYTE* str = NULL;

    node = iengine_ixmlNode_getFirstChild(node);
    str = (UBYTE*)iengine_ixmlNode_getNodeName(node);

    while(node)
    {
        if (!safeStrCmp((const UBYTE*)str, (const UBYTE*)TAG_PURCHASE_ID))
        {
            str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
            CloneString((UBYTE **)&(record->purchase_id), (UBYTE *)str);
            EPGE_DBG(("ProcessRecord() <purchase_id = %s>", record->purchase_id));
        }
        else if (!safeStrCmp((const UBYTE*)str, (const UBYTE*)TAG_ITEM_STATUS))
        {
            str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
            if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)TAG_PURCHASED))
            {
                record->iteam_status = PURCHASE_COMPLETED;
            }
            EPGE_DBG(("ProcessRecord() <iteam_status = %d>", record->iteam_status));
        }
        else if (!safeStrCmp((const UBYTE*)str, (const UBYTE*)TAG_PURCHASING_DEVICE))
        {
            status = ProcessPurchasingDevice(node, &(record->device_info));
            EPGE_DBG(("ProcessRecord() <ProcessPurchasingDevice() status =%d>", status));
        }
        else if (!safeStrCmp((const UBYTE*)str, (const UBYTE*)TAG_OFFER_ID))
        {
            str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
            APPBASE_Atoi((UBYTE *)str, &record->offer_id);
            EPGE_DBG(("ProcessRecord() <offer_id = %u>", record->offer_id));
        }
        else if (!safeStrCmp((const UBYTE*)str, (const UBYTE*)TAG_PURCHASE_DATE))
        {
            str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
            CloneString((UBYTE **)&(record->purchase_date), (UBYTE *)str);
            EPGE_DBG(("ProcessRecord() <purchase_date = %s>", record->purchase_date));
        }
        else if (!safeStrCmp((const UBYTE*)str, (const UBYTE*)TAG_PRICE))
        {
            str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
            CloneString((UBYTE **)&(record->price), (UBYTE *)str);
            EPGE_DBG(("ProcessRecord() <price = %s>", record->price));
        }
        else if (!safeStrCmp((const UBYTE*)str, (const UBYTE*)TAG_BILLING_RECORD))
        {
            status = ProcessBillingRecord(node, &(record->billing_record));
            EPGE_DBG(("ProcessRecord() <ProcessBillingRecord() status = %d>", status));
        }
        else if (!safeStrCmp((const UBYTE*)str, (const UBYTE*)TAG_META_DATA))
        {
            status = ProcessMetaData(node, &(record->meta_data));
            EPGE_DBG(("ProcessRecord() <ProcessMetaData() status =%d>", status));
        }
        else if (!safeStrCmp((const UBYTE*)str, (const UBYTE*)TAG_PAYMENT_INFO))
        {
            status = ProcessPaymentInfo(node, &(record->payment_info));
            EPGE_DBG(("ProcessRecord() <ProcessPaymentInfo() status =%d>", status));
        }

        node = iengine_ixmlNode_getNextSibling(node);
        str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
        if (str)
        {
            EPGE_DBG(("ProcessRecord() <str = %s>", str));
        }
    }
    return status;
}

static STATUS ProcessPaymentInfo(_in_ IXML_Node* node, _out_ PAYMENT_INFO** payment_info)
{
    STATUS status = ERROR;
    UBYTE* str = NULL;

    *payment_info = (PAYMENT_INFO*) APIMalloc(sizeof(PAYMENT_INFO));
    if (*payment_info)
    {
        memset(*payment_info, 0, sizeof(PAYMENT_INFO));

        node = iengine_ixmlNode_getFirstChild(node);
        str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
        while(node)
        {
            if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)TAG_PAYMENT_TYPE))
            {
                str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
                APPBASE_Atoi((UBYTE *)str, (ULONG*)&(*payment_info)->payment_type);
                EPGE_DBG(("ProcessPaymentInfo() <payment_type = %u>", (*payment_info)->payment_type));
            }
            node = iengine_ixmlNode_getNextSibling(node);
            str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
            if (str)
            {
                EPGE_DBG(("ProcessPaymentInfo() <str = %s>", str));
            }
        }
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ProcessPaymentInfo() <Malloc failed> size = %d", sizeof(PAYMENT_INFO)));
    }

    return status;
}

static STATUS ProcessMetaData(_in_ IXML_Node* node, _out_ META_DATA** meta_data)
{
    STATUS status = ERROR;
    UBYTE* str = NULL;

    *meta_data = (META_DATA*) APIMalloc(sizeof(META_DATA));
    if(*meta_data)
    {
        memset(*meta_data, 0, sizeof(META_DATA));

        node = iengine_ixmlNode_getFirstChild(node);
        str = (UBYTE*)iengine_ixmlNode_getNodeName(node);

        while (node)
        {
            if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)TAG_AUTHORIZATION_TYPE))
            {
                str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
                CloneString((UBYTE **)&((*meta_data)->authorization_type), (UBYTE *)str);
                EPGE_DBG(("ProcessMetaData() <authorization_type = %s>", (*meta_data)->authorization_type));
            }
            else if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)TAG_START_DATE))
            {
                str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
                CloneString((UBYTE **)&((*meta_data)->start_date), (UBYTE *)str);
                EPGE_DBG(("ProcessMetaData() <start_date = %s>", (*meta_data)->start_date));
            }
            else if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)TAG_END_DATE))
            {
                str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
                CloneString((UBYTE **)&((*meta_data)->end_date), (UBYTE *)str);
                EPGE_DBG(("ProcessMetaData() <end_date = %s>", (*meta_data)->end_date));
            }
            else if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)TAG_SMS_ID))
            {
                str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
                APPBASE_Atoi((UBYTE *)str, (ULONG*)&(*meta_data)->sms_id);
                EPGE_DBG(("ProcessMetaData() <sms_id = %u>", (*meta_data)->sms_id));
            }
            else if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)TAG_ASSET_TITLE))
            {
                str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
                CloneString((UBYTE **)&((*meta_data)->asset_title), (UBYTE *)str);
                EPGE_DBG(("ProcessAssetBillingRecord() <asset_title = %s>", (*meta_data)->asset_title));
            }

            node = iengine_ixmlNode_getNextSibling(node);
            str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
            if (str)
            {
                EPGE_DBG(("ProcessMetaData() <str = %s>", str));
            }
        }
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ProcessMetaData() <Malloc failed> size = %d", sizeof(PAYMENT_INFO)));
    }
    return status;
}

static STATUS ProcessPurchasingDevice(_in_ IXML_Node* node, _out_ PURCHASING_DEVICE_INFO** device_info)
{
    STATUS status = ERROR;
    UBYTE* str = NULL;

    *device_info = (PURCHASING_DEVICE_INFO*) APIMalloc(sizeof(PURCHASING_DEVICE_INFO));
    if (*device_info)
    {
        memset(*device_info, 0, sizeof(PURCHASING_DEVICE_INFO));

        node = iengine_ixmlNode_getFirstChild(node);
        str = (UBYTE*)iengine_ixmlNode_getNodeName(node);

        while (node)
        {
            if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)TAG_DEVICE_ID))
            {
                str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
                CloneString((UBYTE **)&((*device_info)->id), (UBYTE *)str);
                EPGE_DBG(("ProcessPurchasingDevice() <deviceId = %s>", (*device_info)->id));
            }
            else if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)TAG_ID_TYPE))
            {
                str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
                if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)"CARD_ID"))
                {
                    (*device_info)->id_type = CARD_ID;
                }
                EPGE_DBG(("ProcessPurchasingDevice() <id_type = %d>", (*device_info)->id_type));
            }
            else if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)TAG_DEVICE_TYPE))
            {
                str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
                if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)"STB-SC"))
                {
                    (*device_info)->device_type = STB_SC;
                }
                EPGE_DBG(("ProcessPurchasingDevice() <device_type =%d>", (*device_info)->device_type));
            }

            node= iengine_ixmlNode_getNextSibling(node);
            str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
            if (str)
            {
                EPGE_DBG(("ProcessPurchasingDevice() <str = %s>", str));
            }
        }
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ProcessPurchasingDevice() <Malloc failed> size = %d", sizeof(PAYMENT_INFO)));
    }
    return status;
}

static STATUS ProcessBillingRecord(_in_ IXML_Node* node, _out_ BILLING_RECORD** billing_record)
{
    STATUS status = ERROR;
    UBYTE* str = NULL;
    UBYTE* xml_data = NULL;

    node = iengine_ixmlNode_getFirstChild(node);
    str = (UBYTE*)iengine_ixmlNode_getNodeName(node);

    if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)"#cdata-section"))
    {
        EPGE_DBG(("ProcessBillingRecord() <found Billing Record in CDATA format>"));
        str = (UBYTE*)iengine_ixmlNode_getNodeValue(node);
        CloneString(&xml_data, str);

        status = ProcessCDataBillingRecord(xml_data, billing_record);
        EPGE_DBG(("ProcessBillingRecord() <ProcessCDataBillingRecord() status = %d>", status));

        /* free the memory once parsing is done */
        MEM_FREE(&xml_data);
    }

    return status;
}

static STATUS ProcessCDataBillingRecord(_in_ UBYTE *xml_data, _out_ BILLING_RECORD** billing_record)
{
    STATUS status = ERROR;
    IXML_Document* doc = NULL;
    IXML_Node *node = NULL;
    UBYTE* str = NULL;

    if (iengine_ixmlParseBufferEx((const char *)xml_data, &doc))
    {
        EPGE_DBG(("ProcessCDataBillingRecord() <iengine_ixmlParseBufferEx is failed>"));
        status = ERROR;
        goto clean_up;
    }

    node = (IXML_Node *) doc;
    if(!node)
    {
        EPGE_DBG(("ProcessCDataBillingRecord() <node is Null>"));
        status = ERROR;
        goto clean_up;
    }

    node = iengine_ixmlNode_getFirstChild(node);
     if(!node)
    {
        EPGE_DBG(("ProcessCDataBillingRecord() <iengine_ixmlNode_getFirstChild is returned Null>"));
        status = ERROR;
        goto clean_up;
    }
     *billing_record = (BILLING_RECORD*) APIMalloc(sizeof(BILLING_RECORD));
     if (*billing_record)
     {
        memset(*billing_record, 0, sizeof(BILLING_RECORD));
        str = (UBYTE*)iengine_ixmlNode_getNodeName(node);

        while (node)
        {
            if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)TAG_ASSET_BILLING_RECORD))
            {
                status = ProcessAssetBillingRecord(node, &((*billing_record)->asset_billing_record));
                EPGE_DBG(("ProcessCDataBillingRecord() <ProcessAssetBillingRecord() status = %d>", status));
            }

            node= iengine_ixmlNode_getNextSibling(node);
            str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
            if (str)
            {
                EPGE_DBG(("ProcessCDataBillingRecord() <str = %s>", str));
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ProcessCDataBillingRecord() <Malloc failed> size = %d", sizeof(BILLING_RECORD)));
    }

    EPGE_DBG(("ProcessCDataBillingRecord() <status = %d>", status));

    clean_up:
    iengine_ixmlDocument_free(doc);

    EPGE_EXIT_DBG(("ProcessCDataBillingRecord()"));
    return status;
}

static STATUS ProcessAssetBillingRecord(_in_ IXML_Node* node, _out_ ASSET_BILLING_RECORD** asset_billing_record)
{
    STATUS status = ERROR;
    UBYTE* str = NULL;

    *asset_billing_record = (ASSET_BILLING_RECORD*) APIMalloc(sizeof(ASSET_BILLING_RECORD));
    if (*asset_billing_record)
    {
        memset(*asset_billing_record, 0, sizeof(ASSET_BILLING_RECORD));

        node = iengine_ixmlNode_getFirstChild(node);
        str = (UBYTE*)iengine_ixmlNode_getNodeName(node);

        while (node)
        {
            if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)TAG_PROVIDER_ID))
            {
                str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
                CloneString((UBYTE **)&((*asset_billing_record)->providerId), (UBYTE *)str);
                EPGE_DBG(("ProcessAssetBillingRecord() <providerId = %s>", (*asset_billing_record)->providerId));
            }
            else if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)TAG_ASSET_ID))
            {
                str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
                CloneString((UBYTE **)&((*asset_billing_record)->asset_id), (UBYTE *)str);
                EPGE_DBG(("ProcessAssetBillingRecord() <asset_id = %s>", (*asset_billing_record)->asset_id));
            }
            else if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)TAG_PROVIDER_CODE))
            {
                str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
                APPBASE_Atoi((UBYTE *)str, &(*asset_billing_record)->provider_code);
                EPGE_DBG(("ProcessAssetBillingRecord() <provider_code = %u>", (*asset_billing_record)->provider_code));
            }
            else if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)TAG_ASSET_TITLE))
            {
                str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
                CloneString((UBYTE **)&((*asset_billing_record)->asset_title), (UBYTE *)str);
                EPGE_DBG(("ProcessAssetBillingRecord() <asset_title = %s>", (*asset_billing_record)->asset_title));
            }
            else if (!safeStrCmp((const UBYTE *)str, (const UBYTE*)TAG_PARENTAL_RATING))
            {
                str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
                APPBASE_Atoi((UBYTE *)str, (ULONG*)&(*asset_billing_record)->parental_rating);
                EPGE_DBG(("ProcessAssetBillingRecord() <parental_rating = %u>", (*asset_billing_record)->parental_rating));
            }

            node= iengine_ixmlNode_getNextSibling(node);
            str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
            if (str)
            {
                EPGE_DBG(("ProcessAssetBillingRecord() <str = %s>", str));
            }
         }
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ProcessPurchasingDevice() <Malloc failed> size = %d", sizeof(PAYMENT_INFO)));
    }
    return status;
}


static HISTORY_LIST_ERROR HEPHistoryList_Create(_out_ PURCHASE_HISTORY_LIST** list)
{
    PURCHASE_HISTORY_LIST* history_list = NULL;

    EPGE_DBG(("HEPHistoryList_Create"));
    history_list = APIMalloc(sizeof(PURCHASE_HISTORY_LIST));
    if (history_list == NULL)
    {
        EPGE_DBG(("Failed to allocate memory for list"));
        *list = NULL;
        return LIST_NULL;
    }
    EPGE_DBG(("HEPHistoryList_Create() <created successfully>"));

    history_list->head = NULL;
    history_list->tail = NULL;
    history_list->list_size = 0;

    *list = history_list;
    return LIST_OK;
}

static HISTORY_LIST_ERROR HEPHistoryList_AddElement(_in_ PURCHASE_HISTORY_LIST* list, _in_ PURCHASE_HISTORY_RECORD* record)
{
    PURCHASE_HISTORY_NODE *node = NULL;
    PURCHASE_HISTORY_NODE *newnode = NULL;

    if(!list)
    {
        EPGE_DBG(("Empty List, cannot add element to list"));
        return LIST_ERROR;
    }
    node = list->head;
    newnode = APIMalloc(sizeof(PURCHASE_HISTORY_NODE));
    if (!newnode)
    {
        return LIST_ERROR;
    }

    newnode->record = record;

    if(list->head == NULL)              /* Empty List */
    {
        newnode->next = NULL;
        newnode->prev = NULL;
        list->head = newnode;
        list->tail = newnode;
        list->list_size++;
        EPGE_EXIT_DBG(("AppInfoList_AddElement"));
        return OK;
    }

    while(node)
    {
        node = node->next;
    }

    if(node == NULL)               /* Insert at end */
    {
        newnode->next = NULL;
        newnode->prev = list->tail;
        list->tail->next = newnode;
        list->tail = newnode;
    }
    list->list_size++;
    EPGE_EXIT_DBG(("HEPHistoryList_AddElement"));
    return OK;
}

static void FreeRecord(_in_ PURCHASE_HISTORY_RECORD* record)
{
    if (NULL != record)
    {
        MEM_FREE(&(record->purchase_id));

        FreeDeviceInfo(record->device_info);

        MEM_FREE(&(record->purchase_date));
        MEM_FREE(&(record->price));

        FreeBillingRecord(record->billing_record);
        FreeMataData(record->meta_data);
        FreePaymentInfo(record->payment_info);

        MEM_FREE(&record);
    }
}

static void FreeDeviceInfo(_in_ PURCHASING_DEVICE_INFO* device_info)
{
    if (NULL != device_info)
    {
        MEM_FREE(&(device_info->id));
        MEM_FREE(&device_info);
    }
}

static void FreeAssetBillingRecord(_in_ ASSET_BILLING_RECORD* asset_billing_record)
{
    if (NULL != asset_billing_record)
    {
        MEM_FREE(&(asset_billing_record->providerId));
        MEM_FREE(&(asset_billing_record->asset_id));
        MEM_FREE(&(asset_billing_record->asset_title));

        MEM_FREE(&asset_billing_record);
    }
}

static void FreeBillingRecord(_in_ BILLING_RECORD* billing_record)
{
    if (NULL != billing_record)
    {
        FreeAssetBillingRecord(billing_record->asset_billing_record);
        MEM_FREE(&billing_record);
    }
}

static void FreeMataData(_in_ META_DATA* meta_data)
{
    if (NULL != meta_data)
    {
        MEM_FREE(&(meta_data->authorization_type));
        MEM_FREE(&(meta_data->start_date));
        MEM_FREE(&(meta_data->end_date));
        MEM_FREE(&(meta_data->asset_title));

        MEM_FREE(&meta_data);
    }
}

static void FreePaymentInfo(_in_ PAYMENT_INFO* payment_info)
{
    MEM_FREE(&payment_info);
}

STATUS HEPHISTORYPARSER_ProcessXMLData(_in_out_ PURCHASE_HISTORY_LIST **list,
            _in_ UBYTE *xml_data, _in_ ULONG size,
            _out_ PURCHASE_HISTORY_PAGE_INFO *history_page_info)
{
    IXML_Document* doc = NULL;
    IXML_Node *node = NULL;
    STATUS status = OK;

    EPGE_ENTRY_DBG(("HEPHISTORYPARSER_ProcessXMLData()"));

    iengine_ixmlRelaxParser (XMLPARSER_RELAX_LEVEL);
    if (iengine_ixmlParseBufferEx((const char *)xml_data, &doc))
    {
        EPGE_DBG(("HEPHISTORYPARSER_ProcessXMLData() <iengine_ixmlParseBufferEx is failed>"));
        *list = NULL;
        status = ERROR;
        goto clean_up;
    }

    node = (IXML_Node *) doc;
    if(!node)
    {
        EPGE_DBG(("HEPHISTORYPARSER_ProcessXMLData() <node is Null>"));
        *list = NULL;
        status = ERROR;
        goto clean_up;
    }

    node = iengine_ixmlNode_getFirstChild(node);
     if(!node)
    {
        EPGE_DBG(("HEPHISTORYPARSER_ProcessXMLData() <iengine_ixmlNode_getFirstChild is returned Null>"));
        *list = NULL;
        status = ERROR;
        goto clean_up;
    }
    status = ProcessPurchaseHistoryResponse(node, list, history_page_info);
    EPGE_DBG(("HEPHISTORYPARSER_ProcessXMLData() <ProcessPurchaseHistoryResponse status = %d>", status));

    if (OK != status)
    {
        HEPHistoryList_FreeList(*list);
    }

clean_up:
    iengine_ixmlDocument_free(doc);
    EPGE_EXIT_DBG(("HEPHISTORYPARSER_ProcessXMLData()"));
    return status;
}

STATUS HEPHISTORYPARSER_GetHistoryList(_in_ PURCHASE_HISTORY_LIST *list, _in_ ULONG num_of_elements, _in_out_ HEP_HISTORY_INFO *history_info)
{
    PURCHASE_HISTORY_NODE* node = NULL;
    PURCHASE_HISTORY_RECORD *record = NULL;
    ULONG temp_count  =0;
    UBYTE i = 0;

    if (NULL == history_info)
    {
        EPGE_DBG(("NULL history_info, cannot add element to list"));
        return ERROR;
    }

    if(!list)
    {
        EPGE_DBG(("NULL List, cannot real element from list"));
        return LIST_NULL;
    }
    temp_count = num_of_elements;
    node = list->head;

    while ((node) && (temp_count > 0))
    {
        record = node->record;

        if (record)
        {
            history_info[i].purchase_id = record->purchase_id;
            history_info[i].iteam_status = record->iteam_status;

            if (record->device_info)
            {
                history_info[i].device_id = record->device_info->id;
                history_info[i].id_type = record->device_info->id_type;
                history_info[i].device_type = record->device_info->device_type;
            }

            history_info[i].offer_id = record->offer_id;
            history_info[i].purchase_date = record->purchase_date;
            EPGE_DBG(("%d -> purchase_date = %s", i, history_info[i].purchase_date));
            /* This check added to avoid BOX crash while parsing price information which is not present */
            if (record->price)
            {
                memcpy(history_info[i].history_info.price_array, record->price,
                    EPGE_MAX_PRICE_STRING_LENGTH);
            }

            if (record->billing_record)
            {
                if (record->billing_record->asset_billing_record)
                {
                    history_info[i].provider_id = record->billing_record->asset_billing_record->providerId;
                    history_info[i].asset_id = record->billing_record->asset_billing_record->asset_id;
                    history_info[i].provider_code = record->billing_record->asset_billing_record->provider_code;
                    if(record->billing_record->asset_billing_record->asset_title != NULL)
                    {
                      memcpy(history_info[i].history_info.event_name,
                        record->billing_record->asset_billing_record->asset_title,
                        EPGE_NV_MAX_EVENT_NAME_SIZE);
                    }
                    EPGE_DBG(("%d -> event_name = %s", i, history_info[i].history_info.event_name));
                            history_info[i].parental_rating = record->billing_record->asset_billing_record->parental_rating;
                }
            }

            if (record->meta_data)
            {
                history_info[i].authorization_type = record->meta_data->authorization_type;
                history_info[i].md_start_date = record->meta_data->start_date;
                history_info[i].md_end_date = record->meta_data->end_date;
                history_info[i].sms_id = record->meta_data->sms_id;
                if(record->meta_data->asset_title != NULL)
                {
                    memcpy(history_info[i].history_info.utf8_event_name,
                         record->meta_data->asset_title,
                         EPGE_NV_MAX_EVENT_NAME_SIZE);
                    EPGE_DBG(("%d -> utf8_event_name = %s", i, history_info[i].history_info.utf8_event_name));
                }
            }

            if (record->payment_info)
            {
                history_info[i].payment_type = record->payment_info->payment_type;
            }
        }
        node = node->next;
        temp_count--;
        ++i;
    }
    return OK;
}

STATUS HEPHistoryList_FreeList(_in_ PURCHASE_HISTORY_LIST* list)
{
    PURCHASE_HISTORY_NODE* node = NULL;
    PURCHASE_HISTORY_NODE* temp = NULL;

    if (!list)
    {
        EPGE_DBG(("Empty List, cannot be freed"));
        return ERROR;
    }
    node = list->head;

    while (node)
    {
        temp = node;
        node = node->next;

        FreeRecord(temp->record);
        MEM_FREE(&temp);
    }

    return OK;
}
#endif /* FEATURE_XMLDOM_PARSER */

