/*****************************************************************************
*  Copyright (c) 2003  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EP Engine
*  Task/Module Name    :  CA Videoguard Infrastructure
*  File Name           :  Purchase.h
*  Author              :  Latish Gianchandani
*  Originated          :
*
*  Description         :  Purchase related functionaliy.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   latishg  $$Date:   Oct 16 2006 15:37:12  $
*
******************************************************************************/
#ifndef PUSCHASE_INCLUDED
#define PUSCHASE_INCLUDED

#include "apisienq.h"
#include "apidbm.h"
#include "service_common.h"
#include "lpsapi_common.h"
#include "lpsapi_book.h"

#define MAX_NUM_PURCHASE_OPTIONS    (20)

#define PURCHASE_PRIMARY_COMPONENT_FOR_ENHANCED_TV          (CA_STREAM_TYPE_VIDEO_MASK | CA_STREAM_TYPE_AUDIO_MASK)
#define PURCHASE_PRIMARY_COMPONENT_FOR_PURE_INTERACTIVE     CA_STREAM_TYPE_DSMCC_MASK

/* PURCHASE related SHOW STOPPER problems   */
#define PURCHASE_PROBLEM_SHOW_STOPPERS  (CA_PROBLEM_NOT_RELEVANT_OPTION_MASK        | \
                                         CA_PROBLEM_ALL_ACCOUNT_SLOTS_FULL_MASK     | \
                                         CA_PROBLEM_PURCHASE_WINDOW_CLOSED          | \
                                         CA_PROBLEM_NON_IPPV_SUBSCRIBER_MASK        | \
                                         CA_PROBLEM_NO_CSS_CONNECTION_MASK          | \
                                         CA_PROBLEM_NO_IPPV_PURCHASE_ALLOWED_MASK   | \
                                         CA_PROBLEM_CREDIT_LIMIT_EXCEEDED_MASK      | \
                                         CA_PROBLEM_NO_CALL_BACK_ABILITY_MASK       | \
                                         CA_PROBLEM_CARD_NOT_PAIRED_MASK            | \
                                         CA_PROBLEM_MASTER_STB_NOT_DEFINED_MASK     | \
                                         CA_PROBLEM_NO_AUTH_FROM_MASTER_STB_MASK    | \
                                         CA_PROBLEM_CURRENCY_INFO_UNAVAILABLE       | \
                                         CA_PROBLEM_INVALID_CA_PACKET_MASK          | \
                                         CA_PROBLEM_CARD_NOT_AUTHORISED_MASK        | \
                                         CA_PROBLEM_CARD_ALREADY_CHAINED_MASK       )

/* VIEWING SHOW STOPPER problems    */
#define PURCHASE_VIEWING_PROBLEM_SHOW_STOPPERS  (CA_PROBLEM_UNSPECIFIED_LIMIT_MASK          |   \
                                                 CA_PROBLEM_CARD_NOT_AUTHORISED_MASK        |   \
                                                 CA_PROBLEM_CARD_NOT_PAIRED_MASK            |   \
                                                 CA_PROBLEM_BLACKOUT_ACTIVE_MASK            |   \
                                                 CA_PROBLEM_NO_IPPV_PURCHASE_ALLOWED_MASK   |   \
                                                 CA_PROBLEM_SERVICE_NOT_AUTHORISED_MASK     |   \
                                                 CA_PROBLEM_DEEP_FREEZE_MASK                |   \
                                                 CA_PROBLEM_POWER_UP_CALLBACK_MASK          |   \
                                                 CA_PROBLEM_UNSPECIFIED_MASK                |   \
                                                 CA_PROBLEM_MASTER_STB_NOT_DEFINED_MASK     |   \
                                                 CA_PROBLEM_NO_AUTH_FROM_MASTER_STB_MASK    |   \
                                                 CA_PROBLEM_PURCHASE_WINDOW_CLOSED          |   \
                                                 CA_PROBLEM_CREDIT_LIMIT_EXCEEDED_MASK      |   \
                                                 CA_PROBLEM_ALL_ACCOUNT_SLOTS_FULL_MASK     |   \
                                                 CA_PROBLEM_NO_CALL_BACK_ABILITY_MASK       |   \
                                                 CA_PROBLEM_CARD_ALREADY_CHAINED_MASK   )

#define PURCHASE_PROBLEM_INDEX0_SHOW_STOPPERS	(PURCHASE_VIEWING_PROBLEM_SHOW_STOPPERS|PURCHASE_PROBLEM_SHOW_STOPPERS)
#define PURCHASE_PROBLEM_INDEX1_SHOW_STOPPERS	(CA_UL_INDEX1_PROBLEM_FINAL_EXPIRY_DATE_MASK)

/* Info from N3-T009 Jupiter Verifier interface */
#define PPV_GRACE_PERIOD_EXPIRY_TIME_CORRECTION  (3600*24*1000)
#define IPPV_RECORD_HANDLE_DESCRIPTOR_TAG       (0x21)
#define IPPV_RECORD_HANDLE_DESCRIPTOR_LENGTH    (6)
#define CA_SERV_DATA_LENGTH                     (8)
#define CA_SERV_ID_LENGTH                     	  (4)

#define OPTION_TYPE_REMIND  (0x01)
#define OPTION_TYPE_RECORD  (0x02)
#define OPTION_TYPE_ALL     (0xFF)

/* Content rating's (UBYTE) bit number which stores is_ppv_flag (whether it is ppv only or not) */
#define CONTENT_BIT_IS_PPV_FLAG     (0x80)
#define MAX_PURCHASE_BUNDLE_SIZE (1024)
#define MAX_PURCHASE_DATA_SIZE   (300)
#define INVALID_CARD_SLOT_NUMBER (0xFFFFFFFF)

#define INVALID_ENTITLEMENT_LOCATION (0xFF)

#define PURCHASE_SUCCESS  (0)
#define PURCHASE_FAILURE  (1)

#define REASON_PURCHASE_SUCCESS (0)
#define REASON_PURCHASE_FAILURE_UNKNOWN  (0xFF)

#define INVALID_OFFER_ID (-1)

#define CONVERT_GCA_ERROR_TO_ENGINE_ERROR(_ca_status_)        ((_ca_status_ == GCA_OK)? OK : NOT_OK)

typedef struct
    _PURCHASE_OPTION_FILTER
    {
        USHORT type;
        BOOLEAN best_option;
    } PURCHASE_OPTION_FILTER;

/* Should match with PurchaseStatus.java */
typedef enum
    _PURCHASE_STATUS
    {
        PURCHASE_STATUS_NONE                = 0,
        PURCHASE_STATUS_NO_INFO_AVAILABLE   = 1,
        PURCHASE_STATUS_PURCHASABLE         = 2
    } PURCHASE_STATUS;

/* Add the Request based on the priority, Last is the highest priority */
typedef enum
    _PURCHASE_REQUEST_CALLER
{
        PURCHASE_REQUEST_CALLER_INVALID         = -1,
        PURCHASE_REQUEST_CALLER_SESSION_START   = 0,
        PURCHASE_REQUEST_CALLER_PLAYABLE_NOTIFY = 1,
        PURCHASE_REQUEST_CALLER_EMM_RETRY       = 2,
        PURCHASE_REQUEST_CALLER_EPG_PURCHASE    = 3,
        PURCHASE_REQUEST_CALLER_EPG_FECM_QUERY  = 4,
        PURCHASE_REQUEST_CALLER_LAST            = 5
} PURCHASE_REQUEST_CALLER;

typedef enum
    _CATALOG_PURCHASE_FAIL_STATE_INFO
{
        CATALOG_PURCHASE_FAIL_STATE_NONE = 0,
        CATALOG_PURCHASE_FAIL_STATE_FAILED = 1,
        CATALOG_PURCHASE_FAIL_STATE_LAST = 2
} CATALOG_PURCHASE_FAIL_STATE_INFO;

typedef struct
    _CA_ACCOUNT_DATA
    {
        TAG     account_tag;
        UBYTE   limit    [EPGE_MAX_PRICE_STRING_LENGTH];
        UBYTE   balance  [EPGE_MAX_PRICE_STRING_LENGTH];
        UBYTE   bonus    [EPGE_MAX_PRICE_STRING_LENGTH];
        UBYTE   purchased[EPGE_MAX_PRICE_STRING_LENGTH];
    }CA_ACCOUNT_DATA;

/* Structure for purchase option    */
typedef struct
    _PURCHASE_OPTION
    {
        TAG                     option_tag;
        UBYTE                   entitlement_type;
        UBYTE                   entitlement_status;
        PPV_TYPE                ppv_type;
        USHORT                  index;
        LOCATOR                 event_locator;
        UBYTE                   price_array[EPGE_MAX_PRICE_STRING_LENGTH];
        BOOLEAN                 restrictions_overridden;
        TAG 					purchase_slot_number;
        CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA extra_info;
        CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID   purchase_id_extra_data;
    }PURCHASE_OPTION;

typedef struct
    _PURCHASE_OPTION_LIST
    {
        USHORT                  size;
        USHORT*                 index_list;
        LOCATOR                 event_locator;
    } PURCHASE_OPTION_LIST;

/* Whenever this is modified please update LPS_PURCHASE_ACTION_TYPE also */
/* This refers the PurchaseActionType.java constants */
typedef enum _PURCHASE_ACTION_TYPE
{
    PURCHASE_ACTION_TYPE_INVALID       = 0,
    PURCHASE_ACTION_TYPE_VIEW_ONLY     = 1,
    PURCHASE_ACTION_TYPE_VIEW_AND_TAPE = 2,
    PURCHASE_ACTION_TYPE_PPV           = 3,
    PURCHASE_ACTION_TYPE_HEADEND       = 4,
    PURCHASE_WHEN_PPC_NOTIFY    = 5,
    PURCHASE_WHEN_EMM_RETRY     = 6,
    PURCHASE_WHEN_EPG_REQUEST   = 7,
    /* 
     * this is to differentiate the direct HE purchase flow from existing HE 
     * purchase which is via verifier (PURCHASE_ACTION_TYPE_HEADEND) 
     */
    PURCHASE_TYPE_HEP   = 8
    
} PURCHASE_ACTION_TYPE;

/* Whenever this is modified please update LPS_PURCHASE_TYPE also */
typedef enum _PURCHASE_TYPE
{
    PURCHASE_TYPE_DOMAIN = 0,
    PURCHASE_TYPE_DEVICE = 1
}PURCHASE_TYPE;

/* Whenever this has to be modified please update LPS_PURCHASE_AUXILIARY_DATA */
typedef LPS_PURCHASE_AUXILIARY_DATA PURCHASE_AUXILIARY_DATA;


/* Structure for purchase related data  */
/* Important!!! this structure is moved to LPS for updating booking purchase history
 * in XCATALOG, so if any changes required in this structure, update LPS_BOOKING_PURCHASE_INFO
 */
typedef LPS_BOOKING_PURCHASE_INFO PURCHASE_INFO;

/* Purchase callback */
typedef void (*PurchaseEventHandler)(ULONG offer_id, ULONG xprog_id, USHORT purchase_type,
            USHORT purchase_status, USHORT reason);

typedef enum
    _PURCHASE_OPTION_FIRST_NEXT
    {
        PURCHASE_OPTION_FIRST,
        PURCHASE_OPTION_NEXT
    }PURCHASE_OPTION_FIRST_NEXT;

typedef enum
    _PURCHASE_OPTION_STATUS
    {
        PURCHASE_OPTION_STATUS_OK,
        PURCHASE_OPTION_STATUS_CONTINUE,
        PURCHASE_OPTION_STATUS_ERROR
    }PURCHASE_OPTION_STATUS;

/* Should be same as the values in PurchaseMode.java */
typedef enum
    _PURCHASE_MODE
    {
        PURCHASE_FROM_SUBSCRIBER_ACCOUNT    = 0,
        PURCHASE_FROM_CREDIT_CARD           = 1,
        PURCHASE_FROM_BONUS_ACCOUNT         = 2
    }PURCHASE_MODE;

typedef enum _AUTHORIZATION_EXCLUSIVE_MASK
{
	AUTHORIZATION_EXCLUSIVE_MASK_INVALID = 0x00,
	AUTHORIZATION_EXCLUSIVE_MASK_OFFER_ID = 0x01,
	AUTHORIZATION_EXCLUSIVE_MASK_ASSET_ID = 0x02,
	AUTHORIZATION_EXCLUSIVE_MASK_HFECM = 0x04,
	AUTHORIZATION_EXCLUSIVE_MASK_LAST = 0x08
}AUTHORIZATION_EXCLUSIVE_MASK;

#ifdef PURCHASE_DATA_WITH_BUNDLE
typedef struct _FECM_INFO
{
    UBYTE purchase_data[MAX_PURCHASE_BUNDLE_SIZE];
} FECM_INFO;
#else
typedef struct _FECM_INFO
{
    UBYTE  purchase_data[MAX_PURCHASE_DATA_SIZE];
} FECM_INFO;
#endif /* PURCHASE_DATA_WITH_BUNDLE */

typedef struct _PURCHASE_FAILED_EVENT_LIST
{
    ULONG   *data;
    USHORT  no_of_item;
    USHORT  index;
    BOOLEAN is_any_purchased; /* becomes TRUE if any of the failed asset is purchased susscessfully
                              on EMM retry and this field is used to resume the suspended sessions*/
} PURCHASE_FAILED_EVENT_LIST;

typedef struct _PURCHASE_DENIAL_EMM_DATA
{
    UBYTE   action_type;    /* 0x97 - Purchase denial EMM data */
    UBYTE   length;         /* Length of the payload data */
    USHORT  command_id;     /* A number assigned by SMS */
    UBYTE   command_type;   /* 00 - Resume, 01 - Delete */
    ULONG   program_id;     /* 0xFFFFFFFF - All, Others for specific */
} PURCHASE_DENIAL_EMM_DATA;

typedef struct _PURCHASE_REQUEST_CACHE
{
    LOCATOR locator;
    UBYTE *fecm; /* This is valid only if the locator is IP locator */
}PURCHASE_REQUEST_CACHE;

typedef struct _PDL_SILENT_PURCHASE_INFO
{
    PURCHASE_REQUEST_CACHE          purchase_request_cache[PURCHASE_REQUEST_CALLER_LAST];
    PURCHASE_REQUEST_CALLER         active_request_caller;
    PURCHASE_FAILED_EVENT_LIST      failed_xtv_event_list;
    PURCHASE_DENIAL_EMM_DATA        emm_data;
} PDL_SILENT_PURCHASE_INFO;

#ifdef FEATURE_ENABLE_HEP_SUPPORT
typedef struct _PURCHASE_HEP_AUTHORIZATION_INFO
{
    ULONG          purchase_type;
    AUTHORIZATION_EXCLUSIVE_MASK         mask;
    PURCHASE_DEVICE_INFO      device_info;
    void*        data_ptr;
    ULONG        num_of_elements;
} PURCHASE_HEP_AUTHORIZATION_INFO;
#endif /* FEATURE_ENABLE_HEP_SUPPORT */


/************************************************************************************************************************
 * Function:        ENGAPIPurchaseGetPurchaseOptionList
 *
 * Description:     Create the purchase options for the given event, filtered by the specified option types i.e.,
 *                  REMIND/RECORD and whether only the best (or ALL) options  are to be given. Creates an array of
 *                  indexes of purchase options based on the filtering criteria specified.
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:
 *                  LOCATOR* event_locator          IN : event locator of the desired event.
 *                  PURCHASE_OPTION_FILTER filter   IN : purchase option filter determining which options are to be got
 *                  PURCHASE_OPTION_LIST            OUT: the purchase option list struct.
 *
 ************************************************************************************************************************/
STATUS
    ENGAPIPurchaseGetPurchaseOptionList(_in_ LOCATOR* event_locator, _in_ PURCHASE_OPTION_FILTER* filter,
        _out_ PURCHASE_OPTION_LIST* option_list);

/************************************************************************************************************************
 * Function:        ENGAPIPurchaseDestoryPurchaseOptionLocatorList
 *
 * Description:     Invalidate the purchase option list that has been created.
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      LOCATOR                 IN : The event that is being quried.
 *                  PURCHASE_OPTION_FILTER  IN : The purchase option filter.
 *
 ************************************************************************************************************************/
STATUS
    ENGAPIPurchaseDestoryPurchaseOptionList(_in_ LOCATOR* event_locator,
        _in_ PURCHASE_OPTION_FILTER* filter);

/************************************************************************************************************************
 * Function:        ENGAPIPurchaseGetPurchaseOption
 *
 * Description:     Get the purchase option (from event ref and option index).
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      _in_out_ PURCHASE_OPTION* purchase_option : The purchase option data.
 *                  gets the purchase option data based on event_locator and index fields of
 *                  the purchase_option. NOTE: Index is 0 - based
 *
 ************************************************************************************************************************/
STATUS
    ENGAPIPurchaseGetPurchaseOption(_in_out_ PURCHASE_OPTION* purchase_option);

/************************************************************************************************************************
 * Function:        ENGAPIPurchaseMakeEventPurchase
 *
 * Description:     Purchase the event specified by purchase option.
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      _in_ PURCHASE_MODE purchase_mode    : purchase mode, see PURCHASE_MODE
 *                  _in_ PURCHASE_OPTION* option        : Option to be purchased.
 *                  _out_ PURCHASE_INFO* purchase       : Purchase information, if the purchase is sucessful
 *
 ************************************************************************************************************************/
STATUS
    ENGAPIPurchaseMakeEventPurchase(_in_ PURCHASE_MODE purchase_mode, _in_ PURCHASE_OPTION* option,
                           _out_ PURCHASE_INFO* purchase_info);

/************************************************************************************************************************
 * Function:        ENGAPIPurchaseCancelEventPurchase
 *
 * Description:     Cancel the purchase represented by purchase_slot_number field of purchase info.
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      PURCHASE_INFO* purchase_info
 *                  IN: the purchase information of the event to be cancelled.
 *
 ************************************************************************************************************************/
STATUS
    ENGAPIPurchaseCancelEventPurchase(_in_ PURCHASE_INFO* purchase_info);

/************************************************************************************************************************
 * Function:        ENGAPIPurchaseGetEventPurchasedInfo
 *
 * Description:     Get the purchase info from Catalog for the event specified in the xtv_event_locator of
 *                  the purchase_info argument.
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      PURCHASE_INFO IN OUT  : The purchase info structure that gets filled, for the event specifed in
 *                                          xtv_event_locator of purchase_info
 *
 ************************************************************************************************************************/
STATUS
    ENGAPIPurchaseGetEventPurchasedInfo(_in_out_ PURCHASE_INFO* purchase_info);

/************************************************************************************************************************
 * Function:        ENGAPIPurchaseSetEventPurchasedInfo
 *
 * Description:     Set the purchase info with Catalog for the event specified in the xtv_event_locator of
 *                  the purchase_info argument.
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      PURCHASE_INFO IN : The purchase info structure that holds the data to be set with Catalog.
 *
 ************************************************************************************************************************/
STATUS
    ENGAPIPurchaseSetEventPurchasedInfo(_in_ PURCHASE_INFO *purchase_info);

/************************************************************************************************************************
 * Function:        ENGAPIPurchaseGetCAAccountInfo
 *
 * Description:     Get the account information for the account identifed by slot - account_tag
 *                  field of account_data
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      CA_ACCOUNT_DATA*    _IN_OUT: The account data for the specified slot, based on account tag.
 ************************************************************************************************************************/
STATUS
    ENGAPIPurchaseGetCAAccountInfo(_in_out_ CA_ACCOUNT_DATA* account_data);

/************************************************************************************************************************
 * Function:        PURCHASE_PurchaseExHandler
 *
 * Description:     Handle the purchase event from Core.
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      payload*    _IN_: purchase event payload
 ************************************************************************************************************************/
STATUS PURCHASE_PurchaseExHandler(_in_ PL_CA_PURCHASE_COMPLETED *payload);

/************************************************************************************************************************
 * Function:        ENGAPIPurchaseRegisterPurchaseCallback
 *
 * Description:     Notification handler for Purchase event
 *
 * Returns: void
 * Parameters:      PurchaseEventHandler    _IN_: Function pointer to handler.
 ************************************************************************************************************************/
void ENGAPIPurchaseRegisterPurchaseCallback(_in_ PurchaseEventHandler handler);

/************************************************************************************************************************
 * Function:        ENGAPIPurchaseGetEventPurchasedInfoEx
 *
 * Description:     Get the purchase info
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      purchase_info*    _OUT_: The purchase info.
 ************************************************************************************************************************/
STATUS ENGAPIPurchaseGetEventPurchasedInfoEx(_out_ PURCHASE_INFO **purchase_info);

/************************************************************************************************************************
 * Function:        ENGAPIPurchaseMakeEventPurchaseEx
 *
 * Description:     Purchase the event specified by purchase option and auxiliary data.
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      purchase_mode    _IN_: The account data for the specified slot, based on account tag.
 *                  purchase_option  _IN_: Option to be purchased.
 *                  aux_data         _IN_: Extra supportive purchase option details. Contains purchase type offer id details.
 *                  pin_overridden_required : _IN_: Whether the purchase pin has to be overridden or not.
 ************************************************************************************************************************/
STATUS ENGAPIPurchaseMakeEventPurchaseEx(
    _in_ PURCHASE_MODE purchase_mode, _in_ PURCHASE_OPTION* purchase_option,
    _in_ PURCHASE_AUXILIARY_DATA* aux_data, _in_ BOOLEAN pin_overridden_required);

/******************************************************************************/
/* Function:        ENGAPIPurchaseIsPurchasable                               */
/*                                                                            */
/* Description:     Check whether the purchase option is purchasable or not   */
/*                                                                            */
/* Returns:                                                                   */
/*   TRUE           If purchasable                                            */
/*   FALSE          Non purchasable                                           */
/*                                                                            */
/* Parameters:      PURCHASE_OPTION*    _IN_: Purchase option received for    */
/*                                            the event                       */
/******************************************************************************/
BOOLEAN
    ENGAPIPurchaseIsPurchasable(_in_ PURCHASE_OPTION* option);

#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
/******************************************************************************/
/* Function:        PURCHASE_NotifyPurchaseStatus                             */
/*                                                                            */
/* Description:     Notify the purchase status to EPG                         */
/*                                                                            */
/* Returns:         none                                                      */
/*                                                                            */
/* Parameters:      offer_id        _IN_: offer_id of purchase                */
/*                  xprog_id        _IN_: xprog_id of event to purchase       */
/*                  purchase_type   _IN_: type of purchase                    */
/*                  purchase_status _IN_: sucess or failure                   */
/*                  reason          _IN_: sucess or failure reason            */
/*                                                                            */
/******************************************************************************/
void PURCHASE_NotifyPurchaseStatus(_in_ ULONG offer_id,
        _in_ ULONG xprog_id, _in_ USHORT purchase_type,
        _in_ USHORT purchase_status, _in_ USHORT reason);

/******************************************************************************/
/* Function:        ENGAPIPurchaseIsPurchasable                               */
/*                                                                            */
/* Description:     Check whether the purchase option is purchasable or not   */
/*                                                                            */
/* Returns:                                                                   */
/*   TRUE           If purchasable                                            */
/*   FALSE          Non purchasable                                           */
/*                                                                            */
/* Parameters:      PURCHASE_OPTION*    _IN_: Purchase option received for    */
/*                                            the event                       */
/******************************************************************************/
PDL_SILENT_PURCHASE_INFO* PURCHASE_getPDLPurchaseInfo(void);

/*********************************************************************/
/* Function: PURCHASE_QueryPurchaseOption                          */
/*                                                                   */
/* Description: Request the CASM for the purchase status with the    */
/*              data based on the locator type received              */
/*                                                                   */
/* Returns:    status. OK in success case and ERROR in failure       */
/*                                                                   */
/* Parameters: _in_out_ LOCATOR* locator,                            */
/*              _in_ UBYTE *fecm,                                    */
/*              _in_ PURCHASE_REQUEST_CALLER caller                  */
/*********************************************************************/
STATUS PURCHASE_QueryPurchaseOption(_in_out_ LOCATOR* locator,
                                      _in_ UBYTE* data,
                                      _in_ PURCHASE_REQUEST_CALLER caller);

/*********************************************************************/
/* Function: PURCHASE_InitialisePDLSilentPurchaseInfo                */
/*                                                                   */
/* Description: Initializing the static members used for the process */
/*                                                                   */
/* Returns:   : None                                                 */
/*                                                                   */
/* Parameters : None                                                 */
/*********************************************************************/
void PURCHASE_InitialisePDLSilentPurchaseInfo(void);

/*********************************************************************/
/* Function: PURCHASE_HandleIPPVSilentPurchase                       */
/*                                                                   */
/* Description: Handle the silent purchase event from Core           */
/*                                                                   */
/* Returns:    status. OK in success case and ERROR in failure       */
/*                                                                   */
/* Parameters: _in_ LOCATOR* ip_locator                              */
/*              _in_ PURCHASE_STATUS   purchase status of the event  */
/*              _in_ PURCHASE_OPTION Purchase option received for    */
/*                                            the event              */
/*********************************************************************/
STATUS PURCHASE_HandleIPPVSilentPurchase(_in_ LOCATOR *ip_locator,
            _in_ PURCHASE_STATUS purchase_status,
            _in_ PURCHASE_OPTION *purchase_option);

/*********************************************************************/
/* Function: PURCHASE_HandlePurchaseDenialEMM                        */
/*                                                                   */
/* Description: Handling the purchase denial EMM request for retrying*/
/*              the purchase request for the failed items and        */
/*              resuming the suspended session                       */
/*                                                                   */
/* Returns:    status. OK in success case and ERROR in failure       */
/*                                                                   */
/* Parameters: _in_ UBYTE *payload                                   */
/*********************************************************************/
STATUS PURCHASE_HandlePurchaseDenialEMM(_in_ UBYTE *payload);

/*********************************************************************/
/* Function: PURCHASE_DoNextPurchaseRequest                          */
/*                                                                   */
/* Description: If any purchase request is in pending, the do the    */
/*              next purchase request                                */
/*                                                                   */
/* Returns:    status. OK in success case and ERROR in failure       */
/*                                                                   */
/* Parameters: none                                                  */
/*********************************************************************/
void PURCHASE_DoNextPurchaseRequest(void);
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */

/******************************************************************************/
/* Function:        PURCHASE_IsEventPurchased                               */
/*                                                                            */
/* Description:     Check whether the purchase option is purchased or not   */
/*                                                                            */
/* Returns:                                                                   */
/*   TRUE           If purchased                                            */
/*   FALSE          Not purchased                                           */
/*                                                                            */
/* Parameters:      PURCHASE_OPTION    _IN_: Purchase option received for    */
/*                                            the event                       */
/******************************************************************************/
 BOOLEAN PURCHASE_IsEventPurchased(_in_ PURCHASE_OPTION purchase_option);

/*****************************************************************************************
 * Function:        ENGAPIPurchaseSetEventPurchaseAuxiliaryData
 *
 * Description:     Store the auxiliary data for the given HEP asset.
 *
 * Returns:
 *   OK               on successfully updating the catalog.
 *   ERROR          otherwise.
 *
 * Parameters:      purchase_info    _IN_: The purchase auxiliary data associated with this asset.
 *****************************************************************************************/
STATUS ENGAPIPurchaseSetEventPurchaseAuxiliaryData(_in_ PURCHASE_INFO *purchase_info);

/*****************************************************************************************
 * Function:        ENGAPIPurchaseGetEventPurchaseAuxiliaryData
 *
 * Description:     Fetch the auxiliary data for the given HEP asset.
 *
 * Returns:
 *   OK               on successfuly retrieving the data from catalog.
 *   ERROR          otherwise.
 *
 * Parameters:      purchase_info    _IN_OUT_: The purchase auxiliary data associated with this asset.
 *****************************************************************************************/
STATUS ENGAPIPurchaseGetEventPurchaseAuxiliaryData(_in_out_ PURCHASE_INFO *purchase_info);

/*****************************************************************************
* Function Name : Purchase_InitGlobals
* Description   : This function initialize the data structure and other globals used by purchase 
*                 module in AppEngine, is called from AppTask Init.
* Parameters    : NA
* Returns       : void 
*****************************************************************************/
void Purchase_InitGlobals( void );

/*****************************************************************************************
 * Function:        Purchase_GetDeviceID
 *
 * Description:     Function to device ID value used for HEP transaction.
 *
 * Returns:
 *                  TRUE    if device id is retrived.
 *                  FALSE   otherwise.
 *
 * Parameters:      device_id  pointer
 *****************************************************************************************/

STATUS PURCHASE_GetDeviceID(_out_ ULONG *device_id);

#ifdef FEATURE_ENABLE_HEP_SUPPORT

/*****************************************************************************************
 * Function:        ENGAPIPurchaseCheckAuthorization
 *
 * Description:     Check whether offer id or asset id authorized or not  
 *
 * Returns:
 *   OK               if the authorization request is completed successfully.
 *   NOT_OK          otherwise.
 *
 * Parameters:      authorize_data    _IN_: contains information like offer id list, device info & etc.
 *                         request_tag    _OUT_: unique identifier for this request, value is valid only if status is OK.
 *****************************************************************************************/
STATUS ENGAPIPurchaseCheckAuthorization(_in_ PURCHASE_HEP_AUTHORIZATION_INFO *authorize_data, _out_ CASM_REQUEST_TAG* request_tag);

/*****************************************************************************************
 * Function:        ENGAPIPurchaseGetAuthorizationStatus
 *
 * Description:     provides the authorization status info for each offer id requested.
 *
 * Returns:
 *   OK               if valid data available and if request_tag valid.
 *   NOT_OK          otherwise.
 *
 * Parameters:      request_tag    _IN_: unique identifier for which the status info needed.
 *                         num_of_element    _IN_: total number of response needed.
 *                         data_ptr     _OUT_: the pointer to the buffer where the authorization status to be updated.
 *****************************************************************************************/
STATUS ENGAPIPurchaseGetAuthorizationStatus(_in_ ULONG request_tag, _in_ ULONG num_of_element, _out_ void* data_ptr );

/*****************************************************************************************
 * Function:        Purchase_IsAuthorizationRequestTagMatches
 *
 * Description:     method to validate the request tag value.
 *
 * Returns:
 *   TRUE request_tag value identified in the request_tag list cached.
 *   FALSE          otherwise.
 *
 * Parameters:      request_tag  the tag value to be validated/checked for match.
 *****************************************************************************************/
BOOLEAN Purchase_IsAuthorizationRequestTagMatches(ULONG request_tag);

/*****************************************************************************************
 * Function:        ENGAPIPurchaseDestoryAuthorizationResponse
 *
 * Description:     method exposed to VG module for destorying the authorization response
 *                         and to clear the tag value stored in cached list.
 * Returns:
 *    OK if CASM call succed.
 *   NOT_OK          otherwise.
 *
 * Parameters:      request_tag  the tag value corresponds to the response to be destoryed.
 *****************************************************************************************/

STATUS ENGAPIPurchaseDestoryAuthorizationResponse(_in_ ULONG request_tag);

/*****************************************************************************************
 * Function:        ENGAPIRequestPullEmm
 *
 * Description:     method exposed to VG module for retrying pull EMM
 *                         
 * Returns:
 *    OK if CASM call succeeded.
 *   NOT_OK          otherwise.
 *
 * Parameters:      offer_id corresponds to the asset purchased.
 *****************************************************************************************/
STATUS ENGAPIRequestPullEmm ( _in_ ULONG offer_id );

#endif /* FEATURE_ENABLE_HEP_SUPPORT */

/*****************************************************************************************
 * Function:        PURCHASE_GetCurrencyCode
 *
 * Description:     method to get the currency code
 *
 * Returns:
 *    OK            if succeeded.
 *   NOT_OK         otherwise.
 *
 * Parameters:      currency_code _out_ currency code
 *****************************************************************************************/
STATUS PURCHASE_GetCurrencyCode(_out_ UBYTE *currency_code);

#endif

