/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  CaTable.h
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Table handler for NDS Jupiter N3T009 based CA Module
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  08.01.96 - v1.0    Initial version.
*
*  $Revision:   1.13  $$Author:   felixj  $$Date:   Dec 25 2005 23:10:52  $
*
******************************************************************************/

#ifndef CA_TABLE_H
#define CA_TABLE_H


#define SEM_POSTED                      (0)
#define SEM_PENDING                     (1)
#define WAIT_JUPITER_FECM_ACQ           (250 * 2) /* 250ticks * 20ms/tick = 5 * 2 = 10 seconds double the cycle time of FECM table */
#define INVALID_ALARM_HANDLE            (NULL)
#define EVENT_SEC_TO_START              (5)
#define SECONDS_PER_DAY                 (60 * 60 * 24)
#define MJD_01JAN1970                   (40587)  /* Modified Julian Date representation */
#define BCD_MASK	                    (0xf)
#define	BCD_SHIFT	                    (4)
#define BCD_SEC	                        (1)
#define BCD_TENS_SEC	                (10)
#define BCD_MIN	                        (60)
#define BCD_TENS_MIN	                (600)
#define BCD_HOURS	                    (3600)
#define BCD_TENS_HOURS	                (36000)



typedef USHORT FECM_ID;



typedef struct price_format
{
    UBYTE pre_symbol[5];
    UBYTE post_symbol[5];
    UBYTE decimal_char;
    UBYTE thousands_char;
    BYTE decimal_places;
}PRICE_FORMAT;

typedef struct
{
    int value;
    PRICE_FORMAT format;
} PRICE;

typedef enum request_type
{
    UNUSED,
    EVENT_ENQUIRY,
    PURCHASE_BUNDLE
}REQUEST_TYPE;

#define EVENT_ENQUIRY_SLOT  (0)
#define FIRST_PB_SLOT       (1)

typedef struct alarm_class
{
	REQUEST_TYPE req_type;
	HANDLE alarm_handle;
}ALARM_CLASS;
extern USHORT GetCASystemId(void);
BOOLEAN CaTableCurrencyInfoAvailable(void);
void CaTableMultiPricingTableAcquired(TAG table_tag);
void CaTableEnableMultiPricingTable(USHORT currency_id);
GCA_STATUS CaTableGetPrice(USHORT token_price, PRICE *price);
GCA_STATUS CaTableGetTokens(PRICE *price, USHORT *token_price);
GCA_STATUS CaTablePFTableAcquired(TAG table_tag);
GCA_STATUS CaTableGetDvbEventRef(DVB_EVENT_REF *event_ref, TAG connection);
void CaTableEnableEITPFActual(void *payload);
void CaTableDisableEITPFActual(void *payload);

USHORT CaTableEnableFecm(void *connection, const DVB_EVENT_REF *event_ref, REQUEST_TYPE req_type);
void CaTableDisableFecm(UBYTE indx);
USHORT CaTableLockFecmPtr(HANDLE fecm_handle);
UBYTE *CaTableGetFECM(USHORT fecm_id);
USHORT CaTableFECMGetEventId(USHORT fecm_id);
USHORT CaTableFECMGetServiceId(USHORT fecm_id);
USHORT CaTableFECMGetNetworkId(USHORT fecm_id);

void CaTableStartFecmTimer(UBYTE indx);
void CaTableKillFecmTimer(UBYTE indx);
GCA_STATUS  CheckNewPfAcquired (HANDLE current_eitpf_hdl);
GCA_STATUS	GetRequestTypeFromRequestId(USHORT fecm_request_id, REQUEST_TYPE* req_type);
void FormatPurchaseDataBundle(USHORT fecm_id);
GCA_STATUS FindFreeAlarmObject(UBYTE *indx);
UBYTE FindIndexWithRequestID(USHORT fecm_request_id);
UBYTE FindIndexWithAlarmHandle(HANDLE handle);
void SendEmptyPurchaseDataBundleToCore(UBYTE fecm_index);
USHORT CreateFecmID(USHORT indx);
void ActionCaGetPurchaseBundle(void *payload);
TAG GetEitPfConnection(HANDLE eitpf_handle);

#endif

