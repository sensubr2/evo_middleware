/******************************************************************************
*           Copyright (c) 2008       : NDS - News Digital Systems
*
*            P R O P R I E T A R Y       C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name         :  AppStore
*  Task/Module Name     :  Parsing of HEP History
*  File Name            :  hephistoryparser.h
*  Author               :  Gokulakrishnan R
*  Originated           :
*
*  Description          :  Application Information management for AppStore
*
*
*******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
******************************************************************************/

#ifdef FEATURE_HEADEND_PURCHASE_HISTORY
#ifndef _HEP_HISTORY_PARSER_H_
#define _HEP_HISTORY_PARSER_H_


#define NULL_TER_LEN    (2)

typedef enum _E_ID_TYPE
{
    CARD_ID = 1
}E_ID_TYPE;

typedef enum _E_DEVICE_TYPE
{
    STB_SC = 1
}E_DEVICE_TYPE;

typedef enum _E_ITEM_STATUS
{
    PURCHASE_COMPLETED = 1
}E_ITEM_STATUS;

typedef struct _PURCHASING_DEVICE_INFO
{
    UBYTE* id;
    E_ID_TYPE id_type;
    E_DEVICE_TYPE device_type;
}PURCHASING_DEVICE_INFO;

typedef struct _ASSET_BILLING_RECORD
{
    UBYTE *providerId;
    UBYTE *asset_id;
    ULONG provider_code;
    UBYTE *asset_title;
    UBYTE parental_rating;
}ASSET_BILLING_RECORD;

typedef struct _BILLING_RECORD
{
    ASSET_BILLING_RECORD *asset_billing_record;
}BILLING_RECORD;

typedef struct _META_DATA
{
    UBYTE* authorization_type;
    UBYTE* start_date;
    UBYTE* end_date;
    USHORT sms_id;
    UBYTE* asset_title;
}META_DATA;

typedef struct _PAYMENT_INFO
{
    USHORT payment_type;
}PAYMENT_INFO;

typedef struct _PURCHASE_HISTORY_RECORD
{
    UBYTE *purchase_id;
    ULONG iteam_status;
    PURCHASING_DEVICE_INFO *device_info;
    ULONG offer_id;
    UBYTE* purchase_date;
    UBYTE* price;
    BILLING_RECORD *billing_record;
    META_DATA* meta_data;
    PAYMENT_INFO *payment_info;
}PURCHASE_HISTORY_RECORD;

typedef struct _PURCHASE_HISTORY_NODE{
    PURCHASE_HISTORY_RECORD* record;
    struct _PURCHASE_HISTORY_NODE* next;
    struct _PURCHASE_HISTORY_NODE* prev;
}PURCHASE_HISTORY_NODE;

typedef struct _PURCHASE_HISTORY_LIST{
    PURCHASE_HISTORY_NODE* head;
    PURCHASE_HISTORY_NODE* tail;
    ULONG list_size;
}PURCHASE_HISTORY_LIST;

typedef struct _PURCHASE_HISTORY_INFO
{
    ULONG handle;
    PURCHASE_HISTORY_LIST *list;
}PURCHASE_HISTORY_INFO;

#ifdef FEATURE_XMLDOM_PARSER
/*******************************************************************************
 * Function:        HEPHISTORYPARSER_ProcessXMLData
 *
 * Description:     Parse the XML and create the history list.
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      list        _IN_OUT_: the history data need to be store
 *                  xml_data    _IN_: xml buffer
 *                  size        _IN_: buffer size
 *                  page_info   _OUT_: page info retrieved from XML
 *******************************************************************************/
STATUS HEPHISTORYPARSER_ProcessXMLData(_in_out_ PURCHASE_HISTORY_LIST **list,
            _in_ UBYTE *xml_data, _in_ ULONG size,
            _out_ PURCHASE_HISTORY_PAGE_INFO *history_page_info);

/*******************************************************************************
 * Function:        HEPHISTORYPARSER_GetHistoryList
 *
 * Description:     Get the history info form history list.
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      list        _IN_: the history list
 *                  num_of_elements  _IN_: number of elements need to be filled
 *                  history_info _IN_OUT_: the history info need to fill from list
 *******************************************************************************/
STATUS HEPHISTORYPARSER_GetHistoryList(_in_ PURCHASE_HISTORY_LIST *list,
            _in_ ULONG num_of_elements, _in_out_ HEP_HISTORY_INFO *history_info);


/*******************************************************************************
 * Function:        HEPHistoryList_FreeList
 *
 * Description:     Free the memory of History list.
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      list    _IN_: the history list
 *******************************************************************************/
STATUS HEPHistoryList_FreeList(_in_ PURCHASE_HISTORY_LIST* list);
#endif /* FEATURE_XMLDOM_PARSER */

#endif /* _HEP_HISTORY_PARSER_H_ */
#endif /* FEATURE_HEADEND_PURCHASE_HISTORY */

