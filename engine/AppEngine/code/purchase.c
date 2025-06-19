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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Video Guard Module                                  *
*  File Name           :  Purchase.c                                          *
*  Author              :  Latish Gianchandani                                 *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Video Guard              *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.10  $$Author:   adityaa  $$Date:   Apr 12 2007 14:50:50  $ *
*                                                                             *
******************************************************************************/

#include <string.h>

#include "type.h"
#include "device.h"

/* XTV include */
#include "xtv1_037.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

/* Middleware includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* MSP includes */
#include "mspif.h"
/*LPS*/
#include "lpsapi_util.h"
/* AppEngine */
#include "appbase.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "corestubs.h"
#include "system.h"
#include "streamstate.h"
#include "onsim.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "session.h"
#include "data2ird.h"
#include "xtvappengclient.h"
#include "clientdef.h"
#ifdef FEATURE_ENABLE_HEP_SUPPORT
#include "appevent.h"
#endif /*FEATURE_ENABLE_HEP_SUPPORT*/

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif

/* For Logger */
#include "applog.h"

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_common.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_PURCHASE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define ENTITLEMENT_TYPES_FOR_REMIND    \
    CA_ENTITLEMENT_PPV                  |\
    CA_ENTITLEMENT_OPPV                 |\
    CA_ENTITLEMENT_SUBSCRIPTION         |\
    CA_ENTITLEMENT_FREE_PREVIEW


#define ENTITLEMENT_TYPES_FOR_RECORD    \
    CA_ENTITLEMENT_OPPV                 |\
    CA_ENTITLEMENT_XTV_RENT             |\
    CA_ENTITLEMENT_SUBSCRIPTION         |\
    CA_ENTITLEMENT_FREE_PREVIEW

typedef struct
    _EVENT_PURCHASE_OPTION_LIST
    {
        BOOLEAN                 is_valid;
        PURCHASE_OPTION_FILTER  filter;
        PURCHASE_OPTION_LIST    purchase_option_list;
    }EVENT_PURCHASE_OPTION_LIST;

/* These are the list of problems that EPG validated before doing a purchase */
#define PROBLEMS_TO_CHECK_BEFORE_PURCHASE (CA_PROBLEM_CARD_NOT_AUTHORISED_MASK | \
    CA_PROBLEM_ALL_ACCOUNT_SLOTS_FULL_MASK | \
    CA_PROBLEM_CARD_NOT_PAIRED_MASK | \
    CA_PROBLEM_CARD_ALREADY_CHAINED_MASK | \
    CA_PROBLEM_NON_IPPV_SUBSCRIBER_MASK | \
    CA_PROBLEM_NO_CALL_BACK_ABILITY_MASK | \
    CA_PROBLEM_NO_CSS_CONNECTION_MASK | \
    CA_PROBLEM_DEEP_FREEZE_MASK | \
    CA_PROBLEM_NO_IPPV_PURCHASE_ALLOWED_MASK | \
    CA_PROBLEM_CREDIT_LIMIT_EXCEEDED_MASK)

#define RESOLVE_PURCHASE_PROBLEM(x) (x & PROBLEMS_TO_CHECK_BEFORE_PURCHASE)

#define EPG_REPORT_BACK_ALL_PROG_ID (0xFFFFFFFF)

#ifdef FEATURE_ENABLE_HEP_SUPPORT
#define AUTHORIZATION_REQ_TAG_LIST_SIZE (1)

#define AUTHORIZATION_REQUEST_PARAM_SIZE     (2) /* device id + (either offer id list or asset id list), increase the size whenever new param is added in the request call */
#define HE_PURCHASE_REQUEST_PARAM_SIZE       (5) /* device id + offer id + productName + productPrice + paymentType, increase the size whenever new param is added in the request call */
#define CA_PURCHASE_REQUEST_PARAM_SIZE       (3) /* option tag + (either sc purchase info or HE purchase info), increase the size whenever new param is added in the request call */

#define ELEMENT_ZERO        (0) /* defined to avoid using magic number */
#define ELEMENT_ONE      (1) /* defined to avoid using magic number */
#define ELEMENT_TWO      (2) /* defined to avoid using magic number */
#define ELEMENT_THREE    (3) /* defined to avoid using magic number */
#define ELEMENT_FOUR     (4) /* defined to avoid using magic number */
#endif /* FEATURE_ENABLE_HEP_SUPPORT */

/*************** ENUMS  **************************/

typedef enum
    _COMPARE_RESULT
    {
        CURRENT_OPTION_BEST,
        CURRENT_OPTION_BETTER,
        PREVIOUS_OPTION_BETTER
    }COMPARE_RESULT;

typedef enum
    _OPTION_SUITABILITY
    {
        SUITABILITY_LEAST           = 0,
        SUITABILITY_NO_SHOWSTOPPER  = 1,
        SUITABILITY_PURCHASABLE     = 2,
        SUITABILITY_AUTHORIZED      = 3,
        /* The best should be sum of the rest   */
        SUITABILITY_BEST            = 6
    }OPTION_SUITABILITY;


/******************  STATIC DATA  *****************************/

static USHORT
    f_option_index_array[MAX_NUM_PURCHASE_OPTIONS] = {0};

static PURCHASE_OPTION_LIST
    f_purchase_options_list = {0, NULL, {0}};

static EVENT_PURCHASE_OPTION_LIST
    f_event_purchase_options_list = {FALSE, {0}, {0}};

static PurchaseEventHandler NotifyPurchaseEventHandler = NULL;
static PURCHASE_INFO f_purchase_info = {0};

#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
/* Information to be maintained to do the silent purchase */
static PDL_SILENT_PURCHASE_INFO f_pdl_purchase_info;
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */

/* 
 * The macro FEATURE_ENABLE_HEP_SUPPORT was used both in epg/app engine layer in the below listed context,
 *1. New functions/modification required to support direct HE purchase added under this macro
 *2. Code modification related to unified  purchase CASM interface was put under this macro.
 *3. Code modification related to unified  purchase history CASM interface was put under this macro.
 *4. This macro is being defined in native & appengine make file if corresponding feature macro defined in defines.mk
 */
#ifdef FEATURE_ENABLE_HEP_SUPPORT
static CASM_REQUEST_TAG    f_casm_request_tag[AUTHORIZATION_REQ_TAG_LIST_SIZE] = {CASM_INVALID_REQUEST_TAG};
#endif /* FEATURE_ENABLE_HEP_SUPPORT */

/***************  STATIC INTERNAL FUNCTIONS    *****************/

static PURCHASE_OPTION_STATUS
    GetPurchaseOption(_in_ PURCHASE_OPTION_FIRST_NEXT first_next,
        _in_ DVB_EVENT_REF* event_ref, _out_ PURCHASE_OPTION* purchase_option);

static COMPARE_RESULT
    ComparePurchaseOptions(_in_ PURCHASE_OPTION* option1, _in_ PURCHASE_OPTION* option2);

static OPTION_SUITABILITY
    GetPurchaseOptionSuitability(_in_ PURCHASE_OPTION* purchase_option);

static STATUS
    GetBestOptionByType(_in_ LOCATOR* event_locator,
    _out_ USHORT* option_index, _in_ USHORT option_type);

static STATUS
    GetBestPurchaseOptions(EVENT_PURCHASE_OPTION_LIST* event_purchase_option_list);

static STATUS
    GetAllPurchaseOptions (EVENT_PURCHASE_OPTION_LIST* event_purchase_option_list);

static void
    InitialisePurchaseInfo(_in_ PURCHASE_OPTION* purchase_option,
        _in_out_ PURCHASE_INFO* purchase_info);

static void
    InitialisePPVType(_in_out_ PURCHASE_OPTION* purchase_option);

static USHORT
    GetEntitlementTypeFromOptionType(_in_ USHORT option_type);

static UBYTE
    GetCAPurchaseMode (_in_ PURCHASE_MODE purchase_mode);

static BOOLEAN
    IsValidPurchaseOptionList(
        _in_ EVENT_PURCHASE_OPTION_LIST* event_purchase_option_list);

static BOOLEAN
    IsEqualPurchaseOptionFilter(_in_ PURCHASE_OPTION_FILTER* first_filter,
        _in_ PURCHASE_OPTION_FILTER* second_filter);

static void
    InitializePurchaseOptionList(
        _in_out_ EVENT_PURCHASE_OPTION_LIST* event_purchase_option_list,
        _in_ LOCATOR* event_locator,
        _in_ PURCHASE_OPTION_FILTER* option_filter,
        _in_ PURCHASE_OPTION_LIST* option_list);

static STATUS
    createPurchaseOptionList(
        _in_out_ EVENT_PURCHASE_OPTION_LIST* event_purchase_option_list);

static BOOLEAN
    isShowStoperProblem(ULONG* problem);

static void InitialiseCAPurchaseInfo(_in_ PURCHASE_MODE purchase_mode,
    _in_ PURCHASE_AUXILIARY_DATA *aux_data, _in_ BOOLEAN pin_overridden_required,
    _out_ CA_PURCHASE_INFO *ca_purchase_info);

#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
static XSTATUS DoSilentPurchase(_in_ PURCHASE_OPTION *purchase_option,
                _in_ PURCHASE_INFO   *purchase_info);

static STATUS HandleCreditCheckFailure(_in_ LOCATOR         *ip_event_locator,
                                       _in_ PURCHASE_INFO   *purchase_info,
                                       _in_ ULONG           *problem);

static void SuspendSession(XPROGRAM_ID xprog_id, ULONG* problem);

static BOOLEAN IsSessionSuspendedForSilentPurchase(XPROGRAM_ID xprog_id);

static void ResumeSuspendedSessions(XPROGRAM_ID xprog_id);

static BOOLEAN ValidatePurchaseProblem(_in_ ULONG *problem);

static void SetDownloadedEventPurchaseStatus(_in_ XPROGRAM_ID xprog_id,
             _in_ BOOLEAN purchase_failed);

static STATUS RequestPurchaseOption(_in_out_ LOCATOR* locator,
            _in_ UBYTE* data, _in_ PURCHASE_REQUEST_CALLER caller);

static void DestroyPurchaseFailedList(void);

static STATUS DoPurchaseDenialCallback(_in_ ULONG asset_id,
             _in_ UBYTE *event_name, _in_ ULONG ca_service_id,
             _in_ USHORT ca_account_id);

static BOOLEAN isIPPVContent(XPROGRAM_ID xprog_id);

static void UpdatePurchaseFailedList(void);

static STATUS ResumeHandlingAfterPurchaseCompleted(
        _in_ PURCHASE_INFO *purchase_info, _in_ USHORT purchase_status,
        _in_ USHORT purchase_reason, ULONG problem);

static BOOLEAN IsIPPVSilentPurchaseProcessInProgress(void);
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */


#ifdef FEATURE_ENABLE_HEP_SUPPORT

static STATUS MakeHEPurchase(_in_ PURCHASE_AUXILIARY_DATA* aux_data);

static STATUS MakeCAPurchase(_in_ DVB_EVENT_REF     *event_ref,
                             _in_ PURCHASE_OPTION   *purchase_option,
                             _in_ CA_PURCHASE_INFO  *ca_purchase_data);

static void InitAuthorizationRequestTagList(void);

static STATUS StoreAuthorizationRequestTag(ULONG request_tag);

static STATUS ResetAuthorizationRequestTag(ULONG request_tag);

static CASM_PURCHASE_TYPE ConvertEnginePurchaseTypeToCasmType (
         _in_ PURCHASE_ACTION_TYPE purchase_type);

/* Call back routine to be called by CASM on hitting authorization response from HEPC */
static GCA_STATUS AppAuthorizationVerficationCB(_in_ CASM_REQUEST_TAG request_tag, 
         _in_ CASM_USER_TAG user_tag, _in_ CASM_CHECK_AUTHORIZATION_RESPONSE *response);

/* Call back routine to be called by CASM on hitting purchase response from HEPC or verifier */
static GCA_STATUS AppMakePurchaseCB(_in_ CASM_REQUEST_TAG request_tag, 
         _in_ CASM_USER_TAG user_tag, _in_ CASM_PURCHASE_RESPONSE *response);

/* Call back routine to be called by CASM on hitting pull emm response from verifier */
static GCA_STATUS AppRequestPullEmmCB ( _in_ CASM_USER_TAG user_tag, \
        _in_ CASM_PULLEMM_RESPONSE *response);

#endif /* FEATURE_ENABLE_HEP_SUPPORT */

#ifdef FEATURE_AMS
static void LogAmsVodPurchaseEvent(_in_ ULONG offer_id, _in_ AMS_VOD_PURCHASE_STATUS purchase_status);
#endif

/*************************************/

/*
Create the purchase options for the given event, filtered by the specified option types i.e.,
REMIND/RECORD and whether only the best (or ALL) options  are to be given. Creates an array of
indexes of purchase options based on the filtering criteria specified.
*/
STATUS
    ENGAPIPurchaseGetPurchaseOptionList(_in_ LOCATOR* event_locator,
        _in_ PURCHASE_OPTION_FILTER* filter, _out_ PURCHASE_OPTION_LIST* option_list)
    {
        STATUS  status      = ERROR;
        BOOLEAN is_valid    = FALSE;
        BOOLEAN is_equal    = FALSE;
        LOCATOR *loc        = NULL ;

     EPGE_ENTRY_DBG(("ENGAPIPurchaseGetPurchaseOptionList"));
        EPGE_DBG(("INPUT: Locator: type = %d, event id = %d, service id = %d, TS id = %d, NW id = %d \n \
                          Filter: type = %d, best option = %d", \
                          event_locator->loc_type, event_locator->loc.evt_ref.event_id, \
                          event_locator->loc.evt_ref.service_id, event_locator->loc.evt_ref.transport_stream_id,    \
                          event_locator->loc.evt_ref.original_network_id,   \
                          filter->type, filter->best_option));

        is_valid = IsValidPurchaseOptionList(&f_event_purchase_options_list);

        EPGE_DBG(("Purchase Option List is_valid = %d", is_valid));

        if(is_valid == TRUE)
        {
            loc = &(f_event_purchase_options_list.purchase_option_list.event_locator);
            ENGAPIAppBaseEqualLocator(loc, event_locator, &is_equal);

            EPGE_DBG(("Purchase Option List Locator is_equal = %d", is_equal));

            if(is_equal == TRUE)
            {
                is_equal = IsEqualPurchaseOptionFilter(&(f_event_purchase_options_list.filter),
                                                        filter);
                EPGE_DBG(("Purchase Option List Filter is_equal = %d", is_equal));
            }
        }

        if(is_equal == FALSE)
        {
            InitializePurchaseOptionList(&f_event_purchase_options_list,
                                          event_locator,
                                          filter,
                                          &f_purchase_options_list);
            status = createPurchaseOptionList(&f_event_purchase_options_list);
        }
        else
        {
            EPGE_DBG((" ENGAPIPurchaseGetPurchaseOptionList ::: Purchase Option filter is same as existing filter"));
            status = OK;
        }


        if(status == OK)
        {
            *option_list = f_event_purchase_options_list.purchase_option_list;
        }

    EPGE_DBG(("ENGAPIPurchaseGetPurchaseOptionList: Status = %u", status));
    EPGE_EXIT_DBG(("ENGAPIPurchaseGetPurchaseOptionList"));

        return status;
    }

/*
Invalidate the purchase option list that has been created.
*/
STATUS
    ENGAPIPurchaseDestoryPurchaseOptionList(_in_ LOCATOR* event_locator,
        _in_ PURCHASE_OPTION_FILTER* filter)
    {
        EPGE_ENTRY_DBG(("ENGAPIPurchaseDestoryPurchaseOptionList"));
        f_event_purchase_options_list.is_valid = FALSE;

        EPGE_EXIT_DBG(("ENGAPIPurchaseDestoryPurchaseOptionList"));
        return OK;
    }

/*
Get the purchase option from the purchase locator(event ref and option index).
*/
STATUS
    ENGAPIPurchaseGetPurchaseOption(_in_out_ PURCHASE_OPTION* purchase_option)
    {
        STATUS                      status                  = OK;
        DVB_EVENT_REF               event_ref               = {0};
        CA_DATA                     price                   = {0};
        TAG                         slot_number             = (TAG)INVALID_CARD_SLOT_NUMBER;
        BOOLEAN                     is_purchased            = FALSE;
        BOOLEAN                     is_present              = FALSE;
        CA_IPPV_ACCOUNT_SLOT_DATA   data                    = {0};
        LOCATOR                     loc                     = {0};
        UBYTE                       event_rating            = 0;
        UBYTE                       ca_parental_rating      = 0;
        USHORT                      request_id              = INVALID_REQUEST_ID;
        USHORT                      slot_idx                = 0;
        CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID   purchase_id_extra_data = {0};

        EPGE_ENTRY_DBG(("ENGAPIPurchaseGetPurchaseOption"));
        EPGE_DBG(("INPUT: purchase_option address = 0x%x", purchase_option));

        if (purchase_option != NULL)
        {
            price.buffer        = purchase_option->price_array;
            price.buffer_length = EPGE_MAX_PRICE_STRING_LENGTH;

            if ((purchase_option->event_locator.loc_type == LOCATOR_TYPE_IP_EVENT) ||
                (purchase_option->event_locator.loc_type == LOCATOR_TYPE_GROUP_CONTENT))
            {
                EPGE_DBG(("INPUT: purchase_option index = %d, Locator: type = %d \
                        program id = %d, catalog id = %d, group program id = %d",\
                        purchase_option->index, purchase_option->event_locator.loc_type, \
                        purchase_option->event_locator.loc.ip_evt_loc.programme_id, \
                        purchase_option->event_locator.loc.ip_evt_loc.catalogue_id, \
                        purchase_option->event_locator.loc.ip_evt_loc.group_programme_id));
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
                EPGE_DBG(("INPUT: purchase Option content identifier [%s]",\
                                    purchase_option->event_locator.content_identifier));
#endif
                EPGE_DBG(("Purchase Option Input Locator is of type LOCATOR_TYPE_IP_EVENT"));
                is_present = VIDEOGUARD_IsLocatorPresentInRequestTable(
                                &purchase_option->event_locator, &request_id, &slot_idx);
                if (TRUE == is_present)
                {
                    VIDEOGUARD_MapRequestIdToEventRef(request_id, &event_ref);
                    EPGE_DBG(("GetBestOptionByType: VIDEOGUARD_MapRequestIdToEventRef[%d]", request_id));
                }
                else
                {
                    status = ERROR;
                }
            }
            else
            {
                event_ref = purchase_option->event_locator.loc.evt_ref;
                EPGE_DBG(("INPUT: purchase_option index = %d, Locator: type = %d \
                        event id = %d, service id = %d, TS id = %d, NW id = %d", \
                        purchase_option->index, purchase_option->event_locator.loc_type, \
                        event_ref.event_id, event_ref.service_id, \
                        event_ref.transport_stream_id, event_ref.original_network_id));
            }

            if (OK == status)
            {
                status = APIGetPurchaseOptionFromIndexByType(&event_ref, purchase_option->index,
                             &(purchase_option->option_tag),
                             &(purchase_option->entitlement_type),
                             &(purchase_option->entitlement_status),
                             &price,
                             TYPE_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA,
                             &(purchase_option->extra_info));

                EPGE_DBG(("APIGetPurchaseOptionFromIndexByType return status = %d. \
                    Output tag = 0x%x, ",  status, purchase_option->option_tag));

                if (TRUE == CLIENT_IsParentalRatingHandledbyMW())
                {
                    event_rating = purchase_option->extra_info.rating;
                    if ((OK == STORAGE_GetParentalRating (CA_SUPER_USER_ID, &ca_parental_rating))
                        && (event_rating > ca_parental_rating))
                    {
                        purchase_option->extra_info.problem[0]|= CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK;
                    }
                    EPGE_DBG(("Rating From Purchase %d  ca_parental_rating %d\n", event_rating, ca_parental_rating));
                }
                else if(CLIENT_IsParentalRatingNotHandledByCA() == TRUE)
                {
                    loc.loc_type    = LOCATOR_TYPE_DVB_EVENT;
                    loc.loc.evt_ref = event_ref;

                    status = DVBEIM_GetSIParentalRating(&loc, &event_rating);
                    status|= STORAGE_GetParentalRating (CA_SUPER_USER_ID, &ca_parental_rating);
                    if(status == OK && (event_rating >= ca_parental_rating))
                    {
                        purchase_option->extra_info.problem[0]|= CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK;
                    }
                }
                else
                {
                    EPGE_DBG(("Parental rating is handled By Verfifer for purchase scenario"));
                }

                EPGE_DBG((" purchase problem[0] = %ld, purchase problem[1] = %ld, \
                    purchase problem[2] = %ld, purchase problem[3] = %ld",
                    purchase_option->extra_info.problem[0],
                    purchase_option->extra_info.problem[1],
                    purchase_option->extra_info.problem[2],
                    purchase_option->extra_info.problem[3]));

                is_purchased = PURCHASE_IsEventPurchased(*purchase_option);

                EPGE_DBG(("Purchase Option: Is purchased = %d, Entitlement Type: %ld, \
                            Entitlement Status = %ld", is_purchased, \
                            purchase_option->entitlement_type, purchase_option->entitlement_status));

                /* update the slot number and expiration date if already purchased */
                if((TRUE == is_purchased) && ((purchase_option->entitlement_type == CA_ENTITLEMENT_PPV) ||
                                              (purchase_option->entitlement_type == CA_ENTITLEMENT_XTV_RENT)))
                {
                    EPGE_DBG(("Purchase Option is already purchased, updating data from card"));
                    EPGE_DBG(("Entitlement Location = %ld", \
                                (purchase_option->extra_info).entitlement_location));

                    /* Get slot number from CASM if the entitlment specific info is available.
                       For P1 cards the entitlment specific info is not available   */
                    if((purchase_option->extra_info).entitlement_location != INVALID_ENTITLEMENT_LOCATION)
                    {
                        slot_number = (TAG)((ULONG)((purchase_option->extra_info).entitlement_slot_number));
                    }
                    /* If the entitlment specific info is not available then get the slot from XTV */
                    else
                    {
                        XTVSIM_GetCardSlotFromCAServiceID((purchase_option->extra_info).ca_service_id,
                                                           &slot_number);
                    }

                    EPGE_DBG(("Got Slot Number = %d", slot_number));

                    /* Update the expiration date if valid slot number is determined */
                    if(slot_number != (TAG)INVALID_CARD_SLOT_NUMBER)
                    {
                        EPGE_DBG(("Calling APICaReadCardSlot with params type = CA_ACCOUNT_SLOT_PPV," \
                                   " slot = %d, data(out param) , extra info type = 0," \
                                    "extra info ptr = NULL", slot_number));

                        if (OK == APICaReadCardSlot(CA_ACCOUNT_SLOT_PPV, slot_number, &data,
                            TYPE_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID, (void *)&(purchase_id_extra_data)))
                        {
                            EPGE_DBG(("ENGAPIPurchaseGetPurchaseOption APICaReadCardSlot: Output - Extra Data: Purchase Method = %ld,"
                                        " Purchase Date = %ld, Cancellation Date = %ld, CA Service ID = %ld,"
                                        " Series slot ID = %d",
                                        purchase_id_extra_data.purchase_method, purchase_id_extra_data.purchase_date,
                                        purchase_id_extra_data.cancellation_date, purchase_id_extra_data.ca_service_id,
                                        purchase_id_extra_data.series_slot_id));
                            EPGE_DBG(("APICaReadCardSlot returned OK. Output expiration date = %ld ,"\
                                       "viewed %ld, cancelled %ld reported %ld reported %ld," \
                                       "extra_authorisation %ld",\
                                        data.expiration_date, data.viewed,
                                        data.cancelled, data.reported,
                                        data.extra_authorisation));
                            purchase_option->extra_info.expiration_date = data.expiration_date;
                            purchase_option->purchase_id_extra_data   = purchase_id_extra_data;
                        }
                        else
                        {
                            EPGE_DBG(("WARNING: APICaReadCardSlot returned ERROR"));
                        }
                    }
                }

                purchase_option->purchase_slot_number = slot_number;

                if (OK == status)
                {
                    InitialisePPVType(purchase_option);

                    if (purchase_option->extra_info.entitlement_location == CA_ENTITLEMENT_OPPV)
                    {
                        EPGE_DBG(("Purchase Option of type OPPV, overriding expiration date to %ld", \
                                    purchase_option->extra_info.oppv_expiration_date));

                        purchase_option->extra_info.expiration_date =
                            purchase_option->extra_info.oppv_expiration_date;
                    }
                    purchase_option->restrictions_overridden = FALSE;
                    purchase_option->extra_info.rent_duration *= (NUMBER_OF_MILLISECONDS_PER_SEC);

                }
            }
        }

        EPGE_DBG(("ENGAPIPurchaseGetPurchaseOption: Status = %u", status));
        EPGE_EXIT_DBG(("ENGAPIPurchaseGetPurchaseOption"));
        return status;
    }

/*
    Purchase the event specified by purchase option.
*/
STATUS
    ENGAPIPurchaseMakeEventPurchase(_in_ PURCHASE_MODE purchase_mode, _in_ PURCHASE_OPTION* option,
                           _out_ PURCHASE_INFO* purchase_info)
    {
        DVB_EVENT_REF           event_ref   = {0};
        CA_EXTRA_PURCHASE_INFO  info        = {0};
        ULONG                   problem     = 0;
        STATUS                  status      = OK;
        BOOLEAN                 flag        = FALSE;
        BOOLEAN                 is_present  = FALSE;
        USHORT                  request_id  = INVALID_REQUEST_ID;
        USHORT                  slot_idx    = MAX_NUM_OF_REQUESTS;
        UBYTE                   restriction = 0;
        GCA_STATUS              gca_status  = GCA_CARD_ERROR;

        CA_IPPV_ACCOUNT_SLOT_DATA                   purchase_id_data;
        CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID   purchase_id_extra_data;

        EPGE_ENTRY_DBG(("ENGAPIPurchaseMakeEventPurchase"));
        EPGE_DBG(("INPUT: mode = %ld, Purchase Option: Address = 0x%x, Output Info address = 0x%x", \
                    purchase_mode, option, purchase_info));

        if ( (option != NULL) && (purchase_info != NULL) )
        {
            EPGE_DBG(("INPUT: Purchase Option: Tag = 0x%x, PPV Type = %d, \
                        Purchase Porblem = 0x%x, Restrictions Overriden = %d", \
                        option->option_tag, option->ppv_type,   \
                        option->extra_info.problem[0], option->restrictions_overridden));

            info.purchase_method    = GetCAPurchaseMode(purchase_mode);
            event_ref               = option->event_locator.loc.evt_ref;

            InitialisePurchaseInfo(option, purchase_info);

            if (ENGAPIPurchaseIsPurchasable(option))
            {
                EPGE_DBG(("Purchase Option: is Purchasable = TRUE"));

                /* Disable the user restrictions if required */
                APICaUserRequestRestrictionsStatus(&restriction);
                EPGE_DBG(("APICaUserRequestRestrictionsStatus returned. Output: restriction = %d", restriction));

                if ((restriction == CA_USER_RESTRICTIONS_ENABLED) &&
                        (option->restrictions_overridden == TRUE))
                {
                    EPGE_DBG(("Calling APICaUserDisableRestrictions"));
                    APICaUserDisableRestrictions();
                    flag = TRUE;
                }

                if ((option->event_locator.loc_type == LOCATOR_TYPE_IP_EVENT) ||
                    (option->event_locator.loc_type == LOCATOR_TYPE_GROUP_CONTENT))
                {
                    EPGE_DBG(("Purchase Option: Locator is of type LOCATOR_TYPE_IP_EVENT || LOCATOR_TYPE_GROUP_CONTENT "));
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
                    EPGE_DBG(("Purchase Option: Locator is of type [%x] content_identifier [%s] ",
                                                            option->event_locator.loc_type,
                                                            option->event_locator.content_identifier));
#endif
                    is_present = VIDEOGUARD_IsLocatorPresentInRequestTable(
                                    &option->event_locator, &request_id, &slot_idx);
                    if (TRUE == is_present)
                    {
                        VIDEOGUARD_MapRequestIdToEventRef(request_id, &event_ref);
                        EPGE_DBG(("GetBestOptionByType: VIDEOGUARD_MapRequestIdToEventRef[%d]", request_id));
                    }
                    else
                    {
                        status = ERROR;
                    }
                }

                if (OK == status)
                {
                    /* Purchase the event */
                    EPGE_DBG(("Calling APICaEventPurchase with params: Purchase Option Tag = 0x%x, \
                                event ref: event id = %d, service id =%d, TS id = %d, NW id = %d, \
                                Purchase Method = %d", \
                                option->option_tag, event_ref.event_id, event_ref.service_id, \
                                event_ref.transport_stream_id, event_ref.original_network_id, \
                                info.purchase_method));

                    gca_status = APICaEventPurchase(&event_ref, option->option_tag,
                                            (TAG *)&(purchase_info->purchase_slot_number),
                                            &problem, &info);

                    EPGE_DBG(("APICaEventPurchase returned: Status = %d, Output: slot num = %d, \
                                Problem = 0x%x", gca_status, purchase_info->purchase_slot_number, problem));

                    if(GCA_OK == gca_status)
                    {
                        EPGE_DBG(("Calling APICaReadCardSlot with params type = CA_ACCOUNT_SLOT_PPV, \
                                    slot = %d, data(out param) , extra info type =  \
                                    TYPE_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID, extra info ptr ", \
                                    purchase_info->purchase_slot_number));

                        gca_status = APICaReadCardSlot(CA_ACCOUNT_SLOT_PPV, purchase_info->purchase_slot_number,
                                        (void *)(&purchase_id_data),
                                        TYPE_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID,
                                        (void *)&(purchase_id_extra_data));

                        EPGE_DBG(("APICaReadCardSlot returned. Status = %d. Output - Data: Expiration date = %ld, \
                                    viewed = %d, cancelled = %d, reproted = %d, extra authorisation = %d", \
                                    gca_status, purchase_id_data.expiration_date, purchase_id_data.viewed, \
                                    purchase_id_data.cancelled, purchase_id_data.reported, \
                                    purchase_id_data.extra_authorisation));

                        EPGE_DBG(("APICaReadCardSlot: Output - Extra Data: Purchase Method = %ld, \
                                    Purchase Date = %ld, Cancellation Date = %ld, CA Service ID = %ld, \
                                    Series slot ID = %d", \
                                    purchase_id_extra_data.purchase_method, purchase_id_extra_data.purchase_date, \
                                    purchase_id_extra_data.cancellation_date, purchase_id_extra_data.ca_service_id, \
                                    purchase_id_extra_data.series_slot_id));

                        if(gca_status == GCA_OK)
                        {
                                /* Once purchase has been done successfully, the information needs to be stored in the NVRAM.
                                    Procedure that follows:
                                        1) Find free nvram slot.
                                        2) Update Purchase information on the allocated slot.
                                            [purchase date,expiry date, price,viewed, reported]
                                        3) Return nvram slot to EPG as a part of the purchase info object.
                                */
                            purchase_info->purchase_id_data         = purchase_id_data;
                            purchase_info->purchase_id_extra_data   = purchase_id_extra_data;

                            /* Check to avoid the set purchase history info call for the project, who doesn't want to set the PPV histroy info into the NVRAM */
                            if (((ULONG)(purchase_info->purchase_slot_number)) < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)
                            {
                                /*
                                Updates the purchase information in NVRAM. Rest of the Event details,
                                event_name, program_id, content_type, catalogue_id will be udpated
                                when EPG goes for event booking.
                                */
                                EPGE_DBG(("Calling ENGAPIXTVEIMSetPurchaseHistoryInfo with Purchase Info"));
                                status = ENGAPIXTVEIMSetPurchaseHistoryInfo(purchase_info, NULL, 0, NULL, 0);
                                EPGE_DBG(("ENGAPIXTVEIMSetPurchaseHistoryInfo returned status = %d", status));
                            }
                            else
                            {
                             /*Since purchase is happened and project doesn't want to store PPV history
                               in NVRAM, makr the status as OK*/
                                status = OK;
                                EPGE_DBG(("No need to store the PPV history info in NVRAM"));
                            }

                            EPGE_DBG(("Calling VIDEOGUARD_UpdatePurchaseStatus if the purchase is successful"));
                            VIDEOGUARD_UpdatePurchaseStatus(&event_ref);

                        }
                        else
                        {
                            EPGE_ERROR_DBG(("APICaReadCardSlot FAILED: Status %d", gca_status));
                            status = ERROR;
                        }
                    }
                    else
                    {
                            EPGE_ERROR_DBG(("APICaEventPurchase FAILED: Status %d", gca_status));
                            status = ERROR;
                    }

                    /* If the restrictions have been disabled for future event, then enable them again */
                    if (flag)
                    {
                        EPGE_DBG(("Calling APICaUserEnableRestrictions to restore restrictions"));
                        APICaUserEnableRestrictions();
                    }
                }
            }
        }
        EPGE_DBG(("ENGAPIPurchaseMakeEventPurchase: Status = %u", status));
        EPGE_EXIT_DBG(("ENGAPIPurchaseMakeEventPurchase"));
        return status;
    }

/* common function support both HEP and regular purchase */
STATUS ENGAPIPurchaseMakeEventPurchaseEx(
    _in_ PURCHASE_MODE purchase_mode, _in_ PURCHASE_OPTION* purchase_option,
    _in_ PURCHASE_AUXILIARY_DATA* aux_data, _in_ BOOLEAN pin_overridden_required)
{
    DVB_EVENT_REF event_ref = {0};
    CA_PURCHASE_INFO ca_purchase_info = {0};
    STATUS status = OK;
    GCA_STATUS gca_status = GCA_CARD_ERROR;
    BOOLEAN flag = FALSE;
    BOOLEAN is_present = FALSE;
    USHORT request_id = INVALID_REQUEST_ID;
    USHORT slot_idx = MAX_NUM_OF_REQUESTS;
    UBYTE restriction = 0;

    EPGE_ENTRY_DBG(("ENGAPIPurchaseMakeEventPurchaseEx"));
    EPGE_DBG(("ENGAPIPurchaseMakeEventPurchaseEx <INPUT> mode = %ld, Purchase Option:"
        "Address = 0x%x, aux_data address = 0x%x pin_overridden_required = %d action_type = %d",
        purchase_mode, purchase_option, aux_data, pin_overridden_required, (aux_data != NULL) ? aux_data->action_type : 0));

    InitialisePurchaseInfo(purchase_option, &f_purchase_info);


#ifdef FEATURE_ENABLE_HEP_SUPPORT
    if ((aux_data != NULL) && (PURCHASE_TYPE_HEP == aux_data->action_type))
    {
        EPGE_DBG(("ENGAPIPurchaseMakeEventPurchaseEx: MW Based HEP"));
        status = MakeHEPurchase(aux_data);
    }
    else
#endif
    if (NULL != purchase_option)
    {
        EPGE_DBG(("INPUT: Purchase Option: Tag = 0x%x, PPV Type = %d, Purchase Porblem = 0x%x, Restrictions Overriden = %d",
                    purchase_option->option_tag, purchase_option->ppv_type,
                    purchase_option->extra_info.problem[0], purchase_option->restrictions_overridden));

        event_ref = purchase_option->event_locator.loc.evt_ref;
        InitialiseCAPurchaseInfo(purchase_mode, aux_data, pin_overridden_required,
            &ca_purchase_info);

        if (ENGAPIPurchaseIsPurchasable(purchase_option))
        {
            EPGE_DBG(("Purchase Option: is Purchasable = TRUE"));

            if ((aux_data != NULL) && (PURCHASE_ACTION_TYPE_HEADEND == aux_data->action_type))
            {
                EPGE_DBG(("ENGAPIPurchaseMakeEventPurchaseEx: resetting "
                    "restrictions_overridden as it is not used in HEADEND purchase"));

                purchase_option->restrictions_overridden = FALSE;
            }

            /* Disable the user restrictions if required */
            APICaUserRequestRestrictionsStatus(&restriction);
            EPGE_DBG(("APICaUserRequestRestrictionsStatus returned. Output: restriction = %d", restriction));

            if ((restriction == CA_USER_RESTRICTIONS_ENABLED) &&
                    (purchase_option->restrictions_overridden == TRUE))
            {
                EPGE_DBG(("Calling APICaUserDisableRestrictions"));
                APICaUserDisableRestrictions();
                flag = TRUE;
            }

            EPGE_DBG(("Purchase Option: Locator is of type[%x]", purchase_option->event_locator.loc_type));
            if ((purchase_option->event_locator.loc_type == LOCATOR_TYPE_IP_EVENT) ||
                (purchase_option->event_locator.loc_type == LOCATOR_TYPE_GROUP_CONTENT))
            {
                is_present = VIDEOGUARD_IsLocatorPresentInRequestTable(
                                &purchase_option->event_locator, &request_id, &slot_idx);
                if (TRUE == is_present)
                {
                    VIDEOGUARD_MapRequestIdToEventRef(request_id, &event_ref);
                    EPGE_DBG(("GetBestOptionByType: VIDEOGUARD_MapRequestIdToEventRef[%d]", request_id));
                }
                else
                {
                    status = ERROR;
                }
            }

            if (OK == status)
            {
                /* Purchase the event */
                EPGE_DBG(("Calling APICaEventPurchaseEx with params: Purchase Option Tag = 0x%x, "
                            "event ref: event id = %d, service id =%d, TS id = %d, NW id = %d",
                            purchase_option->option_tag, event_ref.event_id, event_ref.service_id,
                            event_ref.transport_stream_id, event_ref.original_network_id));

#ifdef FEATURE_ENABLE_HEP_SUPPORT
                    gca_status = MakeCAPurchase(&event_ref, purchase_option, &ca_purchase_info);
#else
                /* This else part shall be removed later once we ensured that new modification is working fine across all the projects. */
                gca_status = APICaEventPurchaseEx(&event_ref,
                                    purchase_option->option_tag,
                                    &ca_purchase_info);
#endif/* FEATURE_ENABLE_HEP_SUPPORT */

                EPGE_DBG(("APICaEventPurchaseEx returned: Status = %d", gca_status));

                if(GCA_OK != gca_status)
                {
                    EPGE_ERROR_DBG(("APICaEventPurchaseEx FAILED: Status %d", gca_status));
                    status = ERROR;
                }

                /* If the restrictions have been disabled for future event, then enable them again */
                if (flag)
                {
                    EPGE_DBG(("Calling APICaUserEnableRestrictions to restore restrictions"));
                    APICaUserEnableRestrictions();
                }
            }
        }
    }

    EPGE_DBG(("ENGAPIPurchaseMakeEventPurchaseEx Exit status %u", status));

    return status;

}

/*
    Cancel the purchase represented by slot.
*/
STATUS
    ENGAPIPurchaseCancelEventPurchase(_in_ PURCHASE_INFO* purchase_info)
    {
        STATUS  status  = ERROR;
        TAG     slot    = purchase_info->purchase_slot_number;

        GCA_STATUS gca_status = GCA_UNSPECIFIED;

        EPGE_ENTRY_DBG(("ENGAPIPurchaseCancelEventPurchase"));

        EPGE_DBG(("INPUT: Purchase Info: slot number = %d, Event Ref: event id = %d, \
                    service id = %d, TS id = %d, NW id = %d", \
                    purchase_info->purchase_slot_number, \
                    purchase_info->dvb_event_locator.loc.evt_ref.event_id, \
                    purchase_info->dvb_event_locator.loc.evt_ref.service_id,
                    purchase_info->dvb_event_locator.loc.evt_ref.transport_stream_id,
                    purchase_info->dvb_event_locator.loc.evt_ref.original_network_id));

        EPGE_DBG(("Calling APICaEventCancelPurchase with params: slot = %ld", slot));
        gca_status = APICaEventCancelPurchase(slot);
        EPGE_DBG(("APICaEventCancelPurchase returned status = %d", gca_status));

        /* Call CASM API to cancel the Purchase */
        if(GCA_OK == gca_status)
        {
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("APICaEventCancelPurchase Failed!!! Status = 0x%x", status));
        }
        EPGE_EXIT_DBG(("ENGAPIPurchaseCancelEventPurchase: Return status = %u",status));

        return status;
    }

/*
 Get the purchase info with Catalog for the event specified in the xtv_event_locator of
 the purchase_info argument.
*/
STATUS
    ENGAPIPurchaseGetEventPurchasedInfo(_in_out_ PURCHASE_INFO* purchase_info)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIPurchaseGetEventPurchasedInfo"));
        status = ENGAPIXtvEimGetXTVEventPpvInfo(purchase_info);
        EPGE_EXIT_DBG(("ENGAPIPurchaseGetEventPurchasedInfo: Return Status = %u",status));
        return status;
    }

/*
 Set the purchase info with Catalog for the event specified in the xtv_event_locator of
 the purchase_info argument.
*/
STATUS
    ENGAPIPurchaseSetEventPurchasedInfo(_in_ PURCHASE_INFO *purchase_info)
    {
        STATUS status = XSTATUS_ERROR;

        EPGE_ENTRY_DBG(("ENGAPIPurchaseSetEventPurchasedInfo"));
        status = ENGAPIXtvEimSetXTVEventPpvInfo(purchase_info);
        EPGE_EXIT_DBG(("ENGAPIPurchaseSetEventPurchasedInfo: Return status = %u",status));
        return status;
    }

STATUS
    ENGAPIPurchaseSetEventPurchaseAuxiliaryData(_in_ PURCHASE_INFO *purchase_info)
    {
        STATUS status = ERROR;
        
        EPGE_ENTRY_DBG(("ENGAPIPurchaseSetEventPurchaseAuxiliaryData"));
        status = XTVEIM_SetXTVEventPpvAuxInfo(purchase_info);
        EPGE_EXIT_DBG(("ENGAPIPurchaseSetEventPurchaseAuxiliaryData: Return status = %u",status));
        
        return status;    
    }

STATUS
    ENGAPIPurchaseGetEventPurchaseAuxiliaryData(_in_out_ PURCHASE_INFO *purchase_info)
    {
        STATUS status = ERROR;
        
        EPGE_ENTRY_DBG(("ENGAPIPurchaseGetEventPurchaseAuxiliaryData"));
        status = XTVEIM_GetXTVEventPpvAuxInfo(purchase_info);
        EPGE_EXIT_DBG(("ENGAPIPurchaseGetEventPurchaseAuxiliaryData: Return status = %u",status));
        
        return status;
    }

STATUS
    ENGAPIPurchaseGetCAAccountInfo(_in_out_ CA_ACCOUNT_DATA* account_data)
    {
        STATUS                      status              = ERROR;
        GCA_STATUS                  gca_status          = GCA_NOT_SUPPORTED;
        CA_SERIES_ACCOUNT_SLOT_DATA account_slot_data   = {0};
        CA_DATA                     price               = {0};
        ULONG                       balance             = 0;
        USHORT                      max_num_accounts    = 0;

        ULONG                       account_id          = 0;

        EPGE_ENTRY_DBG(("ENGAPIPurchaseGetCAAccountInfo"));
        EPGE_DBG(("IN_OUT: account_data address = 0x%x", account_data));

        if(account_data != NULL)
        {
            EPGE_DBG(("IN_OUT: account data: Account Tag = 0x%x", account_data->account_tag));
            max_num_accounts = CLIENT_GetNumCASubscriberAccounts();
            account_id = (ULONG)(account_data->account_tag);
            status = OK;
        }

        EPGE_DBG(("Account ID = %d, Max Accounts = %d", account_id, max_num_accounts));

        if ((status == OK) && (account_id< max_num_accounts))
        {
            EPGE_DBG(("Calling APICaReadCardSlot with params: Slot Type = \
                        CA_ACCOUNT_SLOT_SERIES_ACCOUNT, Account Tag = 0x%x, Account Data = \
                        (outparam), Extra Info Type = 0, Extra Info ptr = NULL", \
                        account_id));

            /* Get the Account Slot Series Data */
            gca_status = APICaReadCardSlot(CA_ACCOUNT_SLOT_SERIES_ACCOUNT,
                                           (TAG)account_id, &account_slot_data, 0, NULL);

            EPGE_DBG(("APICaReadCardSlot returned Status = %d. Output: Slot Data - \
                        Limit = %ld, Balance = %ld, Bonus = %ld, Currency ID = %d, \
                        Decimal Point Place = %d", \
                        gca_status, account_slot_data.account_limit, account_slot_data.account_balance, \
                        account_slot_data.bonus_points_balance, account_slot_data.currency_id, \
                        account_slot_data.decimal_point_place));

            if (GCA_OK == gca_status)
            {
                status = OK;
                /* Get the credit limit string */
                price.buffer = account_data->limit;
                price.buffer_length = EPGE_MAX_PRICE_STRING_LENGTH;

                EPGE_DBG(("Calling APICaGetPriceString with Param: Limit = %ld",
                            account_slot_data.account_limit));
                APICaGetPriceString(account_slot_data.account_limit, &price);
                EPGE_DBG(("APICaGetPriceString returned. Output price string = %s", price.buffer));

                /* Get the amount purchased. Note that from casm this is actually called balance */
                price.buffer = account_data->purchased;
                price.buffer_length = EPGE_MAX_PRICE_STRING_LENGTH;

                EPGE_DBG(("Calling APICaGetPriceString with Param: Balance (Purchased) = %ld",
                            account_slot_data.account_balance));
                APICaGetPriceString(account_slot_data.account_balance, &price);
                EPGE_DBG(("APICaGetPriceString returned. Output price string = %s", price.buffer));

                /* Get the amount of bonus points */
                price.buffer = account_data->bonus;
                price.buffer_length = EPGE_MAX_PRICE_STRING_LENGTH;

                EPGE_DBG(("Calling APICaGetPriceString with Param: Bonus = %ld",
                            account_slot_data.bonus_points_balance));
                APICaGetPriceString(account_slot_data.bonus_points_balance, &price);
                EPGE_DBG(("APICaGetPriceString returned. Output price string = %s", price.buffer));

                /* Get the amount of purchased left */
                balance = (account_slot_data.account_limit) - (account_slot_data.account_balance);
                price.buffer = account_data->balance;
                price.buffer_length = EPGE_MAX_PRICE_STRING_LENGTH;

                EPGE_DBG(("Calling APICaGetPriceString with Param: Balance (Remaining) = %ld", balance));
                APICaGetPriceString(balance, &price);
                EPGE_DBG(("APICaGetPriceString returned. Output price string = %s", price.buffer));

            }
            else
            {
                status = ERROR;
                EPGE_ERROR_DBG(("ENGAPIPurchaseGetCAAccountInfo: APICaReadCardSlot Failed gca_status= %u",gca_status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIPurchaseGetCAAccountInfo: Invalid Params"));
        }

        EPGE_DBG(("ENGAPIPurchaseGetCAAccountInfo: Return Status = %d",status));
        EPGE_EXIT_DBG(("ENGAPIPurchaseGetCAAccountInfo"));

        return status;
    }

BOOLEAN
    ENGAPIPurchaseIsPurchasable(_in_ PURCHASE_OPTION* option)
    {
        BOOLEAN purchasable         = FALSE;
        UBYTE   entitlement_status  = 0;

        if (option != NULL)
        {
            entitlement_status = option->entitlement_status;

            EPGE_DBG(("ENGAPIPurchaseIsPurchasable: Input - Entitlement Status = %d", entitlement_status));

            purchasable = (BOOLEAN)( ((entitlement_status & CA_EVENT_STATUS_PURCHASE_POSSIBLE_MASK) ==
                                                    CA_EVENT_STATUS_PURCHASE_POSSIBLE_MASK)
                        &&  ((entitlement_status & CA_EVENT_STATUS_AUTHORISED_MASK) !=
                                                    CA_EVENT_STATUS_AUTHORISED_MASK)
                        &&  ((entitlement_status & CA_EVENT_STATUS_VIEWING_PURCHASED_MASK) !=
                                                    CA_EVENT_STATUS_VIEWING_PURCHASED_MASK)
                        &&  ((entitlement_status & CA_EVENT_STATUS_TAPING_PURCHASED_MASK) !=
                                                    CA_EVENT_STATUS_TAPING_PURCHASED_MASK));
        }
        EPGE_DBG(("ENGAPIPurchaseIsPurchasable: return value = %u ", purchasable));
        return purchasable;
    }

/**************** STATIC INTERNAL FUNCTIONS DEFINITION **************************/

/*
    Fills the options array, max 2 elements can be added (when type = REMIND|RECORD):
        1) Best REMIND option and
        2) Best RECORD option.
    Filling of options array and updating the count (size) is done here only...
*/
/*
    The function called below uses sub function, to find the best option for each type i.e., seperately for
    REMIND and RECORD types. If the desired type is REMIND|RECORD then two best options, one each for REMIND
    and RECORD will be seperately searched and merged, becuase combining the logic to find two best options
    would be complex. Hence, the sub function GetBestPurchaseOptionByType should not be passed REMIND|RECORD.
*/
static STATUS
    GetBestPurchaseOptions(EVENT_PURCHASE_OPTION_LIST* event_purchase_option_list)
    {
        STATUS  status  = ERROR;
        USHORT  count   = 0;
        USHORT  purchase_index   = 0;

        PURCHASE_OPTION_LIST *option_list   = &(event_purchase_option_list->purchase_option_list);
        LOCATOR* event_locator              = &(option_list->event_locator);
        USHORT type                         = event_purchase_option_list->filter.type;

        EPGE_DBG(("GetBestPurchaseOptions: Input - Type = %d", type));

        if (type == (OPTION_TYPE_REMIND | OPTION_TYPE_RECORD))
        {
            EPGE_DBG(("GetBestPurchaseOptions: Type=(OPTION_TYPE_REMIND|OPTION_TYPE_RECORD). \
                        Getting Best Option of both types one-by-one"));
            status = GetBestOptionByType(event_locator, &purchase_index, OPTION_TYPE_REMIND);

            if (status == OK)
            {
                ((option_list->index_list)[count]) = purchase_index;
                EPGE_DBG(("GetBestPurchaseOptions: Best Option of OPTION_TYPE_REMIND is option \
                            at index = %d, being set at index %d of Best Purchase option List", \
                            purchase_index, count));
                count++;
            }

            status = GetBestOptionByType(event_locator, &purchase_index, OPTION_TYPE_RECORD);
            if (status == OK)
            {
                if ((count > 0) && (option_list->index_list[count-1] != purchase_index))
                {
                    option_list->index_list[count] = purchase_index;
                    EPGE_DBG(("GetBestPurchaseOptions: Best Option of OPTION_TYPE_RECORD is option \
                            at index = %d, being set at index %d of Best Purchase option List", \
                            purchase_index, count));
                    count++;
                }
            }

        }
        else if ((type == OPTION_TYPE_REMIND) || (type == OPTION_TYPE_RECORD) || (type == OPTION_TYPE_ALL))
        {
            status = GetBestOptionByType(event_locator, &purchase_index, type);

            if (status == OK)
            {
                ((option_list->index_list)[count]) = purchase_index;
                EPGE_DBG(("GetBestPurchaseOptions: Best Option of type %d is option \
                            at index = %d, being set at index %d of Best Purchase option List", \
                            type, purchase_index, count));
                count++;
            }
        }

        if (count > 0)
        {
            EPGE_DBG(("GetBestPurchaseOptions: Best Purchase Option List Size = %d", count));
            option_list->size = count;
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("GetBestPurchaseOptions: Best Purchase Option List Size is 0"));
        }

        return status;
    }

/*
    Takes the option_type individually, for REMIND and RECORD, but not REMIND|RECORD.
    Merging the two types would complicate the logic
*/
static STATUS
    GetBestOptionByType(_in_ LOCATOR* event_locator, _out_ USHORT* option_index, _in_ USHORT option_type)
    {
        STATUS                  status          = OK;
        USHORT                  entitlement_mask= 0;
        BOOLEAN                 found           = FALSE;
        BOOLEAN                 is_present      = FALSE;
        USHORT                  best_index      = 0;
        USHORT                  purchase_index  = 0;
        USHORT                  request_id      = INVALID_REQUEST_ID;
        USHORT                  slot_idx        = MAX_NUM_OF_REQUESTS;
        COMPARE_RESULT          result          = (COMPARE_RESULT)0;
        PURCHASE_OPTION         best_option     = {0};
        PURCHASE_OPTION         current_option  = {0};
        PURCHASE_OPTION_STATUS  option_status   = PURCHASE_OPTION_STATUS_ERROR;
        PURCHASE_OPTION_FIRST_NEXT  first_next = PURCHASE_OPTION_FIRST;

        DVB_EVENT_REF   event_ref   = {0};

        EPGE_DBG(("GetBestOptionByType: Option Type = %d, Locator Type = %d", \
                    option_type, event_locator->loc_type));

        entitlement_mask = GetEntitlementTypeFromOptionType(option_type);

        EPGE_DBG(("GetBestOptionByType: Entitlement Mask = 0x%x", entitlement_mask));

        if ((event_locator->loc_type == LOCATOR_TYPE_IP_EVENT) ||
            (event_locator->loc_type == LOCATOR_TYPE_GROUP_CONTENT))
        {
            EPGE_DBG(("INPUT: Locator: type = %d, program id = %d, catalog id = %d,"
                        "group program id = %d",
                        event_locator->loc_type,
                        event_locator->loc.ip_evt_loc.programme_id,
                        event_locator->loc.ip_evt_loc.catalogue_id,
                        event_locator->loc.ip_evt_loc.group_programme_id));
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
            EPGE_DBG(("GetBestOptionByType: content_identifier [%s]", event_locator->content_identifier));
#endif

            is_present = VIDEOGUARD_IsLocatorPresentInRequestTable(event_locator, &request_id, &slot_idx);
            if (TRUE == is_present)
            {
                VIDEOGUARD_MapRequestIdToEventRef(request_id, &event_ref);
                EPGE_DBG(("GetBestOptionByType: VIDEOGUARD_MapRequestIdToEventRef[%d]", request_id));
            }
            else
            {
                status = ERROR;
            }
        }
        else
        {
            event_ref = event_locator->loc.evt_ref;
        }

        if (OK == status)
        {
            do
            {
                option_status = GetPurchaseOption(first_next, &event_ref, &current_option);

                if (option_status == PURCHASE_OPTION_STATUS_ERROR)
                {
                    EPGE_ERROR_DBG(("GetBestOptionByType: ERROR in Getting Purchase Option"));
                    break;
                }

                if ((current_option.entitlement_type != CA_ENTITLEMENT_TYPE_NOT_AVAILABLE) &&
                    (entitlement_mask & current_option.entitlement_type))
                {
                    if(found == FALSE)
                    {
                        found            = TRUE;
                        result           = CURRENT_OPTION_BETTER;
                    }
                    else
                    {
                        result = ComparePurchaseOptions(&best_option, &current_option);
                    }

                    if(result == CURRENT_OPTION_BEST)
                    {
                        best_option      = current_option;
                        best_index       = purchase_index;
                        break;
                    }
                    else if(result == CURRENT_OPTION_BETTER)
                    {
                        best_option      = current_option;
                        best_index       = purchase_index;
                    }

                }

                purchase_index++;
                first_next = PURCHASE_OPTION_NEXT;

            } while(option_status == PURCHASE_OPTION_STATUS_CONTINUE);


            if(found == TRUE)
            {
                EPGE_DBG(("GetBestOptionByType. Found Best Option at Index = %d", best_index));
                *option_index = best_index;
            }
            else
            {
                EPGE_ERROR_DBG(("GetBestOptionByType: Unable to find Best Option"));
                status = ERROR;
            }
        }

        EPGE_DBG(("GetBestOptionByType: Return Status = %d", status));
        return status;
    }

/*
Fills the options array, depending on the type:
    When the type is REMIND gets all the REMIND options and fills the "options" with the indices of the these options.
    Similarly for RECORD.
    If the option type is REMIND|RECORD, it would get all the Purchase Options in the "options" array.
*/
static STATUS
    GetAllPurchaseOptions(EVENT_PURCHASE_OPTION_LIST* event_purchase_option_list)
    {
        STATUS                  status           = OK;
        USHORT                  entitlement_mask = 0;
        USHORT                  purchase_index   = 0;
        USHORT                  found_index      = 0;
        USHORT                  request_id       = INVALID_REQUEST_ID;
        USHORT                  slot_idx         = MAX_NUM_OF_REQUESTS;
        BOOLEAN                 found            = FALSE;
        BOOLEAN                 is_present       = FALSE;
        PURCHASE_OPTION         current_option   = {0};
        PURCHASE_OPTION_STATUS  option_status    = PURCHASE_OPTION_STATUS_ERROR;
        PURCHASE_OPTION_FIRST_NEXT  first_next   = PURCHASE_OPTION_FIRST;

        PURCHASE_OPTION_LIST *option_list   =  &(event_purchase_option_list->purchase_option_list);
        LOCATOR* locator              = &(option_list->event_locator);
        USHORT type                         = event_purchase_option_list->filter.type;

        DVB_EVENT_REF   event_ref   = {0};

        EPGE_DBG(("GetAllPurchaseOptions: Locator Type = %d. Option Type = %d", locator->loc_type, type));
        entitlement_mask = GetEntitlementTypeFromOptionType(type);
        EPGE_DBG(("GetAllPurchaseOptions: Entitlement Mask = 0x%x", entitlement_mask));

        if ((locator->loc_type == LOCATOR_TYPE_IP_EVENT) ||
            (locator->loc_type == LOCATOR_TYPE_GROUP_CONTENT))
        {
            EPGE_DBG(("INPUT: Locator: type = %d, program id = %d, catalog id = %d"
                        "group program id = %d",
                        locator->loc_type,
                        locator->loc.ip_evt_loc.programme_id,
                        locator->loc.ip_evt_loc.catalogue_id,
                        locator->loc.ip_evt_loc.group_programme_id));
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
            EPGE_DBG(("GetAllPurchaseOptions: content_identifier [%s]", locator->content_identifier));
#endif

            is_present = VIDEOGUARD_IsLocatorPresentInRequestTable(locator, &request_id, &slot_idx);
            if (TRUE == is_present)
            {
                VIDEOGUARD_MapRequestIdToEventRef(request_id, &event_ref);
                EPGE_DBG(("GetBestOptionByType: VIDEOGUARD_MapRequestIdToEventRef[%d]", request_id));
            }
            else
            {
                status = ERROR;
            }
        }
        else
        {
            event_ref = locator->loc.evt_ref;
        }

        if (OK == status)
        {
            do
            {
                option_status = GetPurchaseOption(first_next, &event_ref, &current_option);

                if (option_status != PURCHASE_OPTION_STATUS_ERROR)
                {
                    if ((current_option.entitlement_type != CA_ENTITLEMENT_TYPE_NOT_AVAILABLE) &&
                        (entitlement_mask & current_option.entitlement_type))
                    {
                        found            = TRUE;
                        option_list->index_list[found_index] = purchase_index;
                        found_index++;
                    }
                }

                purchase_index++;
                first_next = PURCHASE_OPTION_NEXT;

            } while(option_status == PURCHASE_OPTION_STATUS_CONTINUE);

            if (found == TRUE)
            {
                EPGE_DBG(("GetAllPurchaseOptions. Found %d Options", found_index));
                option_list->size = found_index;
            }
            else
            {
                status = ERROR;
            }
        }
        EPGE_DBG(("GetAllPurchaseOptions: Return Status = %d", status));
        return status;
    }

/*
    Get the entitlement types from the given option type(REMIND/RECORD).
*/
static USHORT
    GetEntitlementTypeFromOptionType(_in_ USHORT option_type)
    {
        USHORT entitlement_type = 0;

        EPGE_DBG(("GetEntitlementTypeFromOptionType: Input - Option Type = %d", option_type));

        if ((option_type & OPTION_TYPE_REMIND) == OPTION_TYPE_REMIND)
        {
            entitlement_type |= ENTITLEMENT_TYPES_FOR_REMIND;
        }

        if ((option_type & OPTION_TYPE_RECORD) == OPTION_TYPE_RECORD)
        {
            entitlement_type |= ENTITLEMENT_TYPES_FOR_RECORD;
        }
        if ((option_type & OPTION_TYPE_ALL) == OPTION_TYPE_ALL)
        {
            entitlement_type = (ENTITLEMENT_TYPES_FOR_REMIND | ENTITLEMENT_TYPES_FOR_RECORD);
        }
        EPGE_DBG((" GetEntitlementTypeFromOptionType :::  entitlement_type  = %d",entitlement_type));
        return entitlement_type;
    }

static void
    InitialisePPVType(_in_out_ PURCHASE_OPTION* purchase_option)
    {
        LOCATOR         locator         = {0};
        SCHEDULE_EVENT  event_info = {{0}};
        UBYTE           si_data         = 0;
        UBYTE           si_flags        = 0;

        purchase_option->ppv_type = PPV_TYPE_UNKNOWN;

        locator = purchase_option->event_locator;

        EPGE_DBG(("InitialisePPVType: Input: Locator Type = %d. Entitlement Location = 0x%x", \
                    locator.loc_type, purchase_option->extra_info.entitlement_location));

        if ((locator.loc_type != LOCATOR_TYPE_IP_EVENT) &&
            (locator.loc_type != LOCATOR_TYPE_GROUP_CONTENT))
        {

            EPGE_DBG(("InitialisePPVType: Locator is NOT of type LOCATOR_TYPE_IP_EVENT, \
                        Getting DVB Event Info"));

            if(locator.loc_type == LOCATOR_TYPE_XTV_EVENT)
            {
                EPGE_DBG(("InitialisePPVType: Locator is of type LOCATOR_TYPE_XTV_EVENT, \
                    Getting Event Info"));

                ENGAPIXtvEimGetXTVEventSchedulerEventInfo(&locator, &event_info);
            }
            else
            {
                ENGAPIDvbEimGetEventInfo(&locator, &event_info);
            }

            if((locator.loc_type == LOCATOR_TYPE_DVB_EVENT) || (locator.loc_type == LOCATOR_TYPE_XTV_EVENT))
            {
                si_data = event_info.evt_grid_item.event_content;
            }
            else if(locator.loc_type == LOCATOR_TYPE_DVB_REF_EVENT)
            {
                si_data = event_info.nvod_evt_grid_item.event_content;
            }
            else if(locator.loc_type == LOCATOR_TYPE_DVB_TS_EVENT)
            {
                si_data = event_info.nvod_ts_grid_item.ts_event_content;
            }
            EPGE_DBG(("InitialisePPVType: From DVB Event Info, Got Event Content (SI Data) = 0x%x", si_data));
            ENGAPIDvbEimGetEventSIFlags(&si_data, &si_flags);
            EPGE_DBG(("InitialisePPVType: For si_data = 0x%x, got si_flags =0x%x", si_data, si_flags));

            if (si_flags & CONTENT_BIT_PPV_FLAG)
            {
                if (si_flags & CONTENT_BIT_MULTI_EVENT_PPV_FLAG)
                {
                    EPGE_DBG(("InitialisePPVType: Is a Multi Event PPV Event"));

                    if (purchase_option->extra_info.entitlement_location == CA_ENTITLEMENT_OPPV)
                    {
                        EPGE_DBG(("InitialisePPVType: Event is of Type MOPPV"));
                        purchase_option->ppv_type = PPV_TYPE_MOPPV;
                    }
                    else
                    {
                        EPGE_DBG(("InitialisePPVType: Event is of Type MIPPV"));
                        purchase_option->ppv_type = PPV_TYPE_MIPPV;
                    }
                }
                else
                {
                    EPGE_DBG(("InitialisePPVType: Is NOT a Multi Event PPV Event"));

                    if (purchase_option->extra_info.entitlement_location == CA_ENTITLEMENT_OPPV)
                    {
                        EPGE_DBG(("InitialisePPVType: Event is of Type OPPV"));
                        purchase_option->ppv_type = PPV_TYPE_OPPV;
                    }
                    else
                    {
                        EPGE_DBG(("InitialisePPVType: Event is of Type IPPV"));
                        purchase_option->ppv_type = PPV_TYPE_IPPV;
                    }

                }
            }
            else
            {
                EPGE_DBG(("WARNING: InitialisePPVType: si_flags - CONTENT_BIT_PPV_FLAG Bit Not Set"));
            }
        }
        else
        {
            EPGE_DBG(("InitialisePPVType: Locator is of type LOCATOR_TYPE_IP_EVENT, Cannot get \
                        DVB Event Info. Decide using entitlement locatin only"));

            if (purchase_option->extra_info.entitlement_location == CA_ENTITLEMENT_OPPV)
            {
                EPGE_DBG(("InitialisePPVType: Event is of Type OPPV"));
                purchase_option->ppv_type = PPV_TYPE_OPPV;
            }
            else
            {
                EPGE_DBG(("InitialisePPVType: Event is of Type IPPV"));
                purchase_option->ppv_type = PPV_TYPE_IPPV;
            }
        }
        EPGE_DBG(("InitialisePPVType: purchase_option->ppv_type = %d",purchase_option->ppv_type));

    }

/* internal function to get the first purchase option   */
static PURCHASE_OPTION_STATUS
    GetPurchaseOption  (_in_ PURCHASE_OPTION_FIRST_NEXT first_next, _in_ DVB_EVENT_REF* event_ref, _out_ PURCHASE_OPTION* purchase_option)
    {

        PURCHASE_OPTION_STATUS  status      = PURCHASE_OPTION_STATUS_ERROR;
        GCA_STATUS              gca_status  = GCA_NOT_SUPPORTED;
        CA_DATA                 price       = {0};
        LOCATOR                 loc         = {0};
        UBYTE                   event_rating  = 0;
        UBYTE                   ca_parental_rating  = 0;

        price.buffer         = purchase_option->price_array;
        price.buffer_length = EPGE_MAX_PRICE_STRING_LENGTH;

        if (first_next == PURCHASE_OPTION_FIRST)
        {
            EPGE_DBG(("Calling APICaEventGetFirstPurchaseOptionByTypeEx: Input: Event Ref: Event ID = %d, \
                        Service ID = %d, TS id = %d, NW id = %d", event_ref->event_id, event_ref->service_id, \
                        event_ref->transport_stream_id, event_ref->original_network_id));

            gca_status = APICaEventGetFirstPurchaseOptionByTypeEx ( event_ref, &(purchase_option->option_tag),
                                                                  &(purchase_option->entitlement_type),
                                                                  &(purchase_option->entitlement_status),
                                                                  &price,
                                                                  TYPE_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA,
                                                                  &(purchase_option->extra_info) );

            EPGE_DBG(("APICaEventGetFirstPurchaseOptionByTypeEx return status = %d, Option Tag = 0x%x, \
                        Purchase Problem[0] = 0x%x, Purchase Problem[1] = 0x%x, Entitlement Type = %d, Entitlement Status = %d, FED = %ld", \
                        gca_status, purchase_option->option_tag, purchase_option->extra_info.problem[0], \
                        purchase_option->extra_info.problem[1], \
                        purchase_option->entitlement_type, purchase_option->entitlement_status,purchase_option->extra_info.final_expiry_date));
        }
        else if (first_next == PURCHASE_OPTION_NEXT)
        {
            EPGE_DBG(("Calling APICaEventGetNextPurchaseOptionByTypeEx: Input: Event Ref: Event ID = %d, \
                        Service ID = %d, TS id = %d, NW id = %d", event_ref->event_id, event_ref->service_id, \
                        event_ref->transport_stream_id, event_ref->original_network_id));

            gca_status = APICaEventGetNextPurchaseOptionByTypeEx ( event_ref, &(purchase_option->option_tag),
                                                                 &(purchase_option->entitlement_type),
                                                                 &(purchase_option->entitlement_status),
                                                                 &price,
                                                                 TYPE_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA,
                                                                 &(purchase_option->extra_info) );

            EPGE_DBG(("APICaEventGetNextPurchaseOptionByTypeEx return status = %d, Option Tag = 0x%x, \
                       Purchase Problem[0] = 0x%x, Purchase Problem[1] = 0x%x, Entitlement Type = %d, Entitlement Status = %d, FED = %ld", \
                       gca_status, purchase_option->option_tag, purchase_option->extra_info.problem[0], \
                       purchase_option->extra_info.problem[1], \
                       purchase_option->entitlement_type, purchase_option->entitlement_status,purchase_option->extra_info.final_expiry_date));
        }


        /* CQ#539759: return status GCA_ACTION_FAILED, indicating that the API call has failed to return the
        purchase option information for the reason or reasons specified in the problem purchase_option->extra_info
        return parameter. Thus Engine should handle this as success inorder to return the 'purchase option object'
        with the problems returned by CASM. It is always guaranteed that there will be atleast one show stopper problem
        like CA_PROBLEM_CURRENCY_INFO_UNAVAILABLE, CA_PROBLEM_INVALID_CA_PACKET_MASK, CA_PROBLEM_CARD_NOT_AUTHORISED_MASK,
        CA_PROBLEM_CARD_ALREADY_CHAINED_MASK, when the return status is GCA_ACTION_FAILED */
        if ( (GCA_OK_MORE_OPTIONS_AVAILABLE == gca_status) ||
             (GCA_OK_NO_MORE_OPTIONS_AVAILABLE == gca_status) ||
             (GCA_ACTION_FAILED == gca_status) )
        {

        if (TRUE == CLIENT_IsParentalRatingHandledbyMW())
        {
            event_rating = purchase_option->extra_info.rating;
            if ((OK == STORAGE_GetParentalRating (CA_SUPER_USER_ID, &ca_parental_rating))
                && (event_rating > ca_parental_rating))
            {
                purchase_option->extra_info.problem[0]|= CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK;
            }
            EPGE_DBG(("Rating From Purchase %d  ca_parental_rating %d\n", event_rating, ca_parental_rating));
        }
            else if(CLIENT_IsParentalRatingNotHandledByCA() == TRUE)
            {
                loc.loc_type    = LOCATOR_TYPE_DVB_EVENT;
                loc.loc.evt_ref = *event_ref;
                status = DVBEIM_GetSIParentalRating(&loc, &event_rating);
                status|= STORAGE_GetParentalRating (CA_SUPER_USER_ID, &ca_parental_rating);

                if(status == OK && (event_rating >= ca_parental_rating))
                {
                    purchase_option->extra_info.problem[0] |= CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK;
                }
            }
            else
            {
                EPGE_DBG(("Parental rating is handled By Verfifer for purchase scenario"));
            }

            EPGE_DBG((" purchase problem[0] = %ld, purchase problem[1] = %ld, \
                purchase problem[2] = %ld, purchase problem[3] = %ld",
                purchase_option->extra_info.problem[0],
                purchase_option->extra_info.problem[1],
                purchase_option->extra_info.problem[2],
                purchase_option->extra_info.problem[3]));

            memcpy(&purchase_option->event_locator.loc.evt_ref, event_ref, sizeof(DVB_EVENT_REF));

            /* .. set the return status accordingly */
            if ((GCA_OK_MORE_OPTIONS_AVAILABLE == gca_status))
            {
                status = PURCHASE_OPTION_STATUS_CONTINUE;
            }
            else
            {
                status = PURCHASE_OPTION_STATUS_OK;
            }

        }
        else
        {
            EPGE_ERROR_DBG(("GetPurchaseOption: Error in Getting Purchase Options"));
        }

        EPGE_DBG(("GetPurchaseOption: Return Status = %u", status));

        return status;
    }

/*
    Return PREVIOUS_OPTION_BETTER  if previous is better than current option.
    Return CURRENT_OPTION_BETTER   if current is better than previous option.
    Return CURRENT_OPTION_BEST     if the current option is the best.
*/
static COMPARE_RESULT ComparePurchaseOptions(_in_ PURCHASE_OPTION* previous, _in_ PURCHASE_OPTION* current)
{
    STATUS status = ERROR;
    COMPARE_RESULT return_value = (COMPARE_RESULT)0;
    OPTION_SUITABILITY previous_suitability = GetPurchaseOptionSuitability(previous);
    OPTION_SUITABILITY current_suitability  = GetPurchaseOptionSuitability(current);
    ULONG current_msg_priority = 0;
    ULONG previous_msg_priority = 0;
    ULONG previous_msg_number = 0;
    ULONG current_msg_number = 0;

    EPGE_DBG(("ComparePurchaseOptions: Previous Option Suitability = %d", previous_suitability));
    EPGE_DBG(("ComparePurchaseOptions: Current Option Suitability = %d", current_suitability));

    /* If the current one is the best, do not proceed further   */
    if (current_suitability == SUITABILITY_BEST)
    {
        return_value = CURRENT_OPTION_BEST;
    }
    else if (current_suitability > previous_suitability)
    {
        return_value = CURRENT_OPTION_BETTER;
    }
    else if (previous_suitability > current_suitability)
    {
        return_value = PREVIOUS_OPTION_BETTER;
    }
    /* If current_suitability == previous_suitability */
    else
    {
        status = VIDEOGUARD_GetCAPurchaseProblemCAMsgPriority( previous->extra_info.problem,
            (CA_MAX_NUM_PROBLEM_BYTES/sizeof(ULONG)), &previous_msg_priority, &previous_msg_number);
        status |= VIDEOGUARD_GetCAPurchaseProblemCAMsgPriority( current->extra_info.problem,
            (CA_MAX_NUM_PROBLEM_BYTES/sizeof(ULONG)), &current_msg_priority, &current_msg_number);
        if (status == OK)
        {
            if (current_msg_priority <= previous_msg_priority)
            {
                return_value = CURRENT_OPTION_BETTER;
            }
            else
            {
                return_value = PREVIOUS_OPTION_BETTER;
            }
        }
    }
    EPGE_DBG((" ComparePurchaseOptions ::: return value = %d",return_value));
    return return_value;
}

/*
    The higher the return value the better the suitability. Return value SUITABILITY_BEST means the best
    option has been found, no need to look for further purchase options.
*/
static
    OPTION_SUITABILITY GetPurchaseOptionSuitability(_in_ PURCHASE_OPTION* purchase_option)
    {
        BOOLEAN showstopper_problem = FALSE;
        BOOLEAN authorized          = FALSE;
        BOOLEAN is_primary          = FALSE;
        BOOLEAN is_purchasable      = FALSE;
        OPTION_SUITABILITY  suitability = SUITABILITY_LEAST;

        EPGE_DBG(("GetPurchaseOptionSuitability: Input Purchase Option: Tag = 0x%x, \
                    Problem[0] = 0x%x, Problem[0] = 0x%x, Entitlement Status = %d, Entitlement Type = %d",\
                    purchase_option->option_tag, purchase_option->extra_info.problem[0], \
                    purchase_option->extra_info.problem[1],\
                    purchase_option->entitlement_status, purchase_option->entitlement_type));

        showstopper_problem = isShowStoperProblem(purchase_option->extra_info.problem);

        if ((((purchase_option->entitlement_status) & (CA_EVENT_STATUS_AUTHORISED_MASK)) != 0) &&
            (showstopper_problem == FALSE))
        {
            authorized = TRUE;
        }

        if (((purchase_option->entitlement_status) & (CA_EVENT_STATUS_PURCHASE_POSSIBLE_MASK)) != 0)
        {
            is_purchasable = TRUE;
        }
        /* Consider the purchase option for an event only if at-least one primary component is purchasable */
        is_primary = VIDEOGUARD_IsPreferredComponent(&(purchase_option->event_locator),
                                                (purchase_option->extra_info).stream_types);

        EPGE_DBG(("GetPurchaseOptionSuitability: Is Primary = %d", is_primary));

        if(is_primary == TRUE)
        {
            if(purchase_option->entitlement_type == CA_ENTITLEMENT_SUBSCRIPTION)
            {
                /*
                    For subscription type add the option only when it is marked as authorized and NOT expired.
                    For this type of entitlement bit 0 (CA_EVENT_STATUS_VIEWED_MASK) is to be interpreted as expired bit
                */
                if( (authorized == TRUE) && ((purchase_option->entitlement_status & CA_EVENT_STATUS_VIEWED_MASK) == 0) )
                {
                    suitability = SUITABILITY_BEST;
                }
            }
            /* Latish - commented when Problems on PDL were observed with, no need to check for entitlement type */
            else /*if( purchase_option->entitlement_type == CA_ENTITLEMENT_PPV )*/
            {
                if (showstopper_problem == FALSE)
                {
                    suitability += SUITABILITY_NO_SHOWSTOPPER;
                }
                if (authorized == TRUE)
                {
                    suitability += SUITABILITY_AUTHORIZED;
                }
                if(is_purchasable == TRUE)
                {
                    suitability += SUITABILITY_PURCHASABLE;
            }
        }
     }
    EPGE_DBG((" GetPurchaseOptionSuitability ::: suitability = %d",suitability));
        return suitability;
    }

static BOOLEAN
    isShowStoperProblem(ULONG* problem)
{
    BOOLEAN showstopper_problem = FALSE;

    if(problem[0] & PURCHASE_PROBLEM_INDEX0_SHOW_STOPPERS)
    {
        showstopper_problem = TRUE;
    }
    else if(problem[1] & PURCHASE_PROBLEM_INDEX1_SHOW_STOPPERS)
    {
        showstopper_problem = TRUE;
    }

    return showstopper_problem;
}

static void
    InitialisePurchaseInfo(_in_ PURCHASE_OPTION* purchase_option,
    _in_out_ PURCHASE_INFO* purchase_info)
{
    if (NULL != purchase_option)
    {
        EPGE_DBG(("InitialisePurchaseInfo: Input - Option: Tag = 0x%x, PPV Type = %d, \
            Rental Duration = %ld, Price = %s, Entitlement Location = %d", \
            purchase_option->option_tag, purchase_option->ppv_type, \
            purchase_option->extra_info.rent_duration, \
            purchase_option->price_array, \
            purchase_option->extra_info.entitlement_location));

        EPGE_DBG(("InitialisePurchaseInfo: Input - Option: Loc Type[%d] Event Ref: \
            Event ID = [%d], Service ID = [%d], TS ID = [%d], NW ID = [%d]", \
            purchase_option->event_locator.loc_type, \
            purchase_option->event_locator.loc.evt_ref.event_id, \
            purchase_option->event_locator.loc.evt_ref.service_id, \
            purchase_option->event_locator.loc.evt_ref.transport_stream_id ,\
            purchase_option->event_locator.loc.evt_ref.original_network_id));

        purchase_info->ppv_type                         = purchase_option->ppv_type;
        purchase_info->entitlement_type = purchase_option->entitlement_type;
        purchase_info->entitlement_status = purchase_option->entitlement_status;
        purchase_info->rental_duration                  = purchase_option->extra_info.rent_duration;
        purchase_info->dvb_event_locator = purchase_option->event_locator;
        purchase_info->nvram_slot_number = INVALID_NVRAM_SLOT_NUMBER;
        purchase_info->final_expiration_date = purchase_option->extra_info.final_expiry_date;

       memcpy((char *)(purchase_info->price_array),
              (const char *)(purchase_option->price_array), EPGE_MAX_PRICE_STRING_LENGTH);

       if (purchase_option->extra_info.entitlement_location == CA_ENTITLEMENT_OPPV)
       {
            EPGE_DBG(("InitialisePurchaseInfo: Entitlement Loc = CA_ENTITLEMENT_OPPV. \
                        Setting Expiration Date =%ld", purchase_option->extra_info.expiration_date));

           purchase_option->extra_info.oppv_expiration_date = purchase_option->extra_info.expiration_date;
        }
    }
}

/* Maps the engine purchase method to that given by CASM */
static UBYTE
    GetCAPurchaseMode(_in_ PURCHASE_MODE purchase_mode)
    {
        UBYTE ca_purchase_mode = 0;
        EPGE_DBG(("GetCAPurchaseMode: Purchase mode = %u", purchase_mode));

        switch(purchase_mode)
        {
            case PURCHASE_FROM_SUBSCRIBER_ACCOUNT:
                EPGE_DBG(("GetCAPurchaseMode: Return value: Mode = CA_PURCHASE_VIA_ACCOUNT_SLOT"));
                ca_purchase_mode = CA_PURCHASE_VIA_ACCOUNT_SLOT;
                break;

            case PURCHASE_FROM_CREDIT_CARD:
                EPGE_DBG(("GetCAPurchaseMode: Return value: Mode = CA_PURCHASE_VIA_CREDIT_CARD"));
                ca_purchase_mode = CA_PURCHASE_VIA_CREDIT_CARD;
                break;

            case PURCHASE_FROM_BONUS_ACCOUNT:
                EPGE_DBG(("GetCAPurchaseMode: Return value: Mode = CA_PURCHASABLE_VIA_BONUS_POINTS_MASK"));
                ca_purchase_mode = CA_PURCHASABLE_VIA_BONUS_POINTS_MASK;
                break;

            default:
          EPGE_ERROR_DBG((" Invalid purchase mode"));
                break;
        }

        return ca_purchase_mode;
    }

static BOOLEAN
    IsValidPurchaseOptionList(
        _in_ EVENT_PURCHASE_OPTION_LIST* event_purchase_option_list)
    {
        return (event_purchase_option_list->is_valid);
    }

static BOOLEAN
    IsEqualPurchaseOptionFilter(_in_ PURCHASE_OPTION_FILTER* first_filter,
        _in_ PURCHASE_OPTION_FILTER* second_filter)
    {
        BOOLEAN is_equal = FALSE;
        EPGE_DBG(("IsEqualPurchaseOptionFilter: Input - Filter 1: Best Option = %d, \
                    Filter Type = %d", first_filter->best_option, first_filter->type));

        EPGE_DBG(("IsEqualPurchaseOptionFilter: Input - Filter 2: Best Option = %d, \
                    Filter Type = %d", second_filter->best_option, second_filter->type));

        if ((first_filter->best_option  == second_filter->best_option) &&
            (first_filter->type         == second_filter->type))
        {
            is_equal = TRUE;
        }
        EPGE_DBG((" IsEqualPurchaseOptionFilter is_equal = %d",is_equal));
        return is_equal;
    }

static void
    InitializePurchaseOptionList(
        _in_out_ EVENT_PURCHASE_OPTION_LIST* event_purchase_option_list,
        _in_ LOCATOR* event_locator,
        _in_ PURCHASE_OPTION_FILTER* option_filter,
        _in_ PURCHASE_OPTION_LIST* option_list)
    {
        EPGE_DBG(("InitializePurchaseOptionList: Called"));
        event_purchase_option_list->filter = *option_filter;
        event_purchase_option_list->is_valid = FALSE;
        option_list->event_locator = *event_locator;
        option_list->index_list = f_option_index_array;
        option_list->size = 0;
        event_purchase_option_list->purchase_option_list = *option_list;

    }

static STATUS
    createPurchaseOptionList(_in_out_ EVENT_PURCHASE_OPTION_LIST* event_purchase_option_list)
    {

        STATUS                  status          = ERROR;
        PURCHASE_OPTION_FILTER  *option_filter  = NULL;


        option_filter   = &(event_purchase_option_list->filter);

        EPGE_DBG((" createPurchaseOptionList Is best option = %d ", option_filter->best_option));
        if (option_filter->best_option)
        {
            EPGE_DBG(("createPurchaseOptionList: Getting Best Purchase Options"));
            status = GetBestPurchaseOptions(event_purchase_option_list);
        }
        else
        {
            EPGE_DBG(("createPurchaseOptionList: Getting All Purchase Options"));
            status = GetAllPurchaseOptions(event_purchase_option_list);
        }

        if(status == OK)
        {
            event_purchase_option_list->is_valid = TRUE;
        }

        EPGE_DBG(("createPurchaseOptionList: Return Status = %d", status));
        return status;
    }

 BOOLEAN PURCHASE_IsEventPurchased(_in_ PURCHASE_OPTION purchase_option)
    {
        BOOLEAN is_purchased = FALSE;

        if(((purchase_option.entitlement_type & CA_ENTITLEMENT_SUBSCRIPTION)
            == CA_ENTITLEMENT_SUBSCRIPTION)
            && ((purchase_option.entitlement_status & CA_EVENT_STATUS_AUTHORISED_MASK)
            == CA_EVENT_STATUS_AUTHORISED_MASK))
        {
              is_purchased = TRUE;
        }
        else if(((purchase_option.entitlement_status & CA_EVENT_STATUS_AUTHORISED_MASK)
            == CA_EVENT_STATUS_AUTHORISED_MASK)
            && (((purchase_option.entitlement_status & CA_EVENT_STATUS_VIEWING_PURCHASED_MASK)
            == CA_EVENT_STATUS_VIEWING_PURCHASED_MASK)
            || ((purchase_option.entitlement_status & CA_EVENT_STATUS_TAPING_PURCHASED_MASK)
            == CA_EVENT_STATUS_TAPING_PURCHASED_MASK)))
        {
              is_purchased = TRUE;
        }

        return is_purchased;
    }

STATUS PURCHASE_PurchaseExHandler(_in_ PL_CA_PURCHASE_COMPLETED *payload)
{
    CA_IPPV_ACCOUNT_SLOT_DATA purchase_id_data = {0};
    CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID purchase_id_extra_data = {0};
    GCA_STATUS gca_status = GCA_NOT_SUPPORTED;
    ULONG offer_id = 0;
    ULONG xprog_id = 0;
    USHORT purchase_status = PURCHASE_FAILURE;
    USHORT reason = ERROR;
    STATUS status = ERROR;
    UBYTE purchase_type = PURCHASE_ACTION_TYPE_PPV;
    CA_PURCHASE_DATA_REQ purchase_data={0};
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG ems_msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    EPGE_DBG(("PURCHASE_PurchaseExHandler: tag[%d]", payload->tag));

    if (NULL != payload)
    {
        if (SMARTCARD_PURCHASE_TAG == payload->tag)
        {
            EPGE_DBG(("PURCHASE_PurchaseExHandler() PURCHASE_ACTION_TYPE_PPV"));
            purchase_type = PURCHASE_ACTION_TYPE_PPV;
            gca_status = APICaReadCardSlot(CA_ACCOUNT_SLOT_PPV,
                        (TAG)((ULONG)payload->purchase_status_descriptor.sc_purchase_status_descriptor.slot_number),
                        (void *)(&purchase_id_data),
                        TYPE_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID,
                        (void *)&(purchase_id_extra_data));

            EPGE_DBG(("APICaReadCardSlot returned. Status = %d. Output - Data: Expiration date = %ld, "
                        "viewed = %d, cancelled = %d, reproted = %d, extra authorisation = %d",
                        gca_status, purchase_id_data.expiration_date, purchase_id_data.viewed,
                        purchase_id_data.cancelled, purchase_id_data.reported,
                        purchase_id_data.extra_authorisation));

            EPGE_DBG(("APICaReadCardSlot: Output - Extra Data: Purchase Method = %ld, "
                        "Purchase Date = %ld, Cancellation Date = %ld, CA Service ID = %ld, "
                        "Series slot ID = %d",
                        purchase_id_extra_data.purchase_method, purchase_id_extra_data.purchase_date,
                        purchase_id_extra_data.cancellation_date, purchase_id_extra_data.ca_service_id,
                        purchase_id_extra_data.series_slot_id));

            if(gca_status == GCA_OK)
            {
                /* update the purchase status and reason as success */
                purchase_status = PURCHASE_SUCCESS;
                reason = REASON_PURCHASE_SUCCESS;

                    /* Once purchase has been done successfully, the information needs to be stored in the NVRAM.
                        Procedure that follows:
                            1) Find free nvram slot.
                            2) Update Purchase information on the allocated slot.
                                [purchase date,expiry date, price,viewed, reported]
                            3) Return nvram slot to EPG as a part of the purchase info object.
                    */
                f_purchase_info.purchase_id_data = purchase_id_data;
                f_purchase_info.purchase_id_extra_data = purchase_id_extra_data;
                f_purchase_info.purchase_slot_number = (TAG)((ULONG)payload->purchase_status_descriptor.sc_purchase_status_descriptor.slot_number);

                /* Check to avoid the set purchase history info call for the project, who doesn't want to set the PPV histroy info into the NVRAM */
                if (((ULONG)(f_purchase_info.purchase_slot_number)) < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)
                {
                    /*
                    Updates the purchase information in NVRAM. Rest of the Event details,
                    event_name, program_id, content_type, catalogue_id will be udpated
                    when EPG goes for event booking.
                    */
                    EPGE_DBG(("Calling ENGAPIXTVEIMSetPurchaseHistoryInfo with Purchase Info"));
                    status = ENGAPIXTVEIMSetPurchaseHistoryInfo(&f_purchase_info, NULL, 0, NULL, 0);
                    EPGE_DBG(("ENGAPIXTVEIMSetPurchaseHistoryInfo returned status = %d", status));
                }
                else
                {
                    /* Since purchase is happened and project doesn't want to store PPV history
                    in NVRAM, makr the status as OK */
                    status = OK;
                    EPGE_DBG(("No need to store the PPV history info in NVRAM"));
                }

                EPGE_DBG(("Calling VIDEOGUARD_UpdatePurchaseStatus if the purchase is successful"));
                VIDEOGUARD_UpdatePurchaseStatus(&(payload->purchase_status_descriptor.sc_purchase_status_descriptor.event_ref));
            }
            else
            {
                /* update the purchase status and reason as failure */
                purchase_status = PURCHASE_FAILURE;
                reason = REASON_PURCHASE_FAILURE_UNKNOWN;
                EPGE_DBG(("APICaReadCardSlot FAILED: Status %d", gca_status));
            }
            status = OK;
        }
        else if (HEADEND_PURCHASE_TAG == payload->tag)
        {
            EPGE_DBG(("PURCHASE_PurchaseExHandler() PURCHASE_ACTION_TYPE_HEADEND"));
            purchase_type = PURCHASE_ACTION_TYPE_HEADEND;

            offer_id = payload->purchase_status_descriptor.hep_status_descriptor.offer_id;
            purchase_status = payload->purchase_status_descriptor.hep_status_descriptor.purchase_status;
            reason = payload->purchase_status_descriptor.hep_status_descriptor.purchase_error_code;
#ifdef FEATURE_AMS
             LogAmsVodPurchaseEvent(offer_id, purchase_status);
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
            if(EMS_RunLevelState_IsRunning())
            {
                ems_msg.msg_class = E_EMS_SRV_CLASS_VOD_STATUS;
                ems_msg.type = E_EMS_SRV_MSG_CLASS_TYPE_VOD_PURCHASE;
                ems_msg.info.vod_purchase_data.offer_id = offer_id;
                ems_msg.info.vod_purchase_data.purchase_status = purchase_status;
            }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

            status = OK;
        }
#ifdef FEATURE_ENABLE_HEP_SUPPORT
        else if (HEP_PURCHASE_TAG == payload->tag) /* the direct hep purchase data, not via verifier*/
        {
            EPGE_DBG(("PURCHASE_PurchaseExHandler() PURCHASE_TYPE_HEP"));
            purchase_type = PURCHASE_TYPE_HEP;
            offer_id = payload->purchase_status_descriptor.hep_data.offer_id;
            EPGE_DBG(("PURCHASE_PurchaseExHandler PURCHASE_TYPE_HEP error_code = %u", payload->purchase_status_descriptor.hep_data.error_code));
            purchase_status = (payload->purchase_status_descriptor.hep_data.error_code == GCA_OK) ? OK : NOT_OK;
            if (purchase_status == PURCHASE_SUCCESS)
            {
                if (OK == CLIENT_UpdateCumulativeBalance())
                {
                    purchase_data.offer_id = offer_id;
                    purchase_data.price_length = strlen(f_purchase_info.price_array);
                    purchase_data.price = f_purchase_info.price_array;
                    if(GCA_OK != APICaActionRequestPurchaseData(&purchase_data))
                    {
                        EPGE_DBG(("PURCHASE_PurchaseExHandler() PURCHASE CUMULATIVE BALANCE UPDATE FAILED !!!! "));
                    }
                    else
                    {
                        EPGE_DBG(("PURCHASE_PurchaseExHandler() PURCHASE CUMULATIVE BALANCE UPDATE SUCCESS !!!! "));
                    }
                }
            }
            reason = payload->purchase_status_descriptor.hep_data.error_code;
            f_purchase_info.final_expiration_date = payload->purchase_status_descriptor.hep_data.expiration_date;
            status = OK;
        }
#endif /* FEATURE_ENABLE_HEP_SUPPORT */
        else
        {
            EPGE_DBG(("PURCHASE_PurchaseExHandler() <Invalid Tag> payload->tag = 0x%x",
                payload->tag));
        }

        if (OK == status)
        {
#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
            if (IsIPPVSilentPurchaseProcessInProgress() == TRUE)
            {
                ResumeHandlingAfterPurchaseCompleted(&f_purchase_info,
                    purchase_status, reason,
                    payload->purchase_status_descriptor.sc_purchase_status_descriptor.problem);
            }
            else
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */
            if (NULL!= NotifyPurchaseEventHandler)
            {
                EPGE_DBG(("PURCHASE_PurchaseExHandler() <Notified to EPG> offer_id = 0x%x purhcase_status = 0x%x reason = 0x%x",
                    offer_id, purchase_status, reason));
                EPGE_DBG(("PURCHASE_PurchaseExHandler calling EPG handler"));
                NotifyPurchaseEventHandler(offer_id, xprog_id, purchase_type, purchase_status, reason);
            }
        }
    }

    EPGE_DBG(("PURCHASE_PurchaseExHandler Exit return_status = %u", status));

    return status;

}

void ENGAPIPurchaseRegisterPurchaseCallback(_in_ PurchaseEventHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIPurchaseRegisterPurchaseCallback()"));
    NotifyPurchaseEventHandler = handler;
    EPGE_DBG(("ENGAPIPurchaseRegisterPurchaseCallback() <event =0x%x>", handler));
    EPGE_EXIT_DBG(("ENGAPIPurchaseRegisterPurchaseCallback()"));
}

STATUS ENGAPIPurchaseGetEventPurchasedInfoEx(_out_ PURCHASE_INFO **purchase_info)
{
    EPGE_ENTRY_DBG(("ENGAPIPurchaseGetEventPurchasedInfoEx()"));
    if (NULL != purchase_info)
    {
        *purchase_info = &f_purchase_info;
    }
    EPGE_EXIT_DBG(("ENGAPIPurchaseGetEventPurchasedInfoEx()"));
    return OK;
}

static void InitialiseCAPurchaseInfo(_in_ PURCHASE_MODE purchase_mode,
    _in_ PURCHASE_AUXILIARY_DATA *aux_data, _in_ BOOLEAN pin_overridden_required,
    _out_ CA_PURCHASE_INFO *ca_purchase_info)
{
    PURCHASE_INFO *purchase_info = NULL;
    UBYTE *magic_pin = NULL;
    UBYTE pin_length = 0;

    if ((NULL != aux_data) && (aux_data->action_type == PURCHASE_ACTION_TYPE_HEADEND))
    {
        ENGAPIPurchaseGetEventPurchasedInfoEx(&purchase_info);

        ca_purchase_info->tag = HEADEND_PURCHASE_TAG;
        ca_purchase_info->info.hep_info.purchase_method = GetCAPurchaseMode(purchase_mode);

        ca_purchase_info->info.hep_info.offer_id = aux_data->offer_id;
        ca_purchase_info->info.hep_info.purchase_type = aux_data->purchase_type; /* device or domine */
        ca_purchase_info->info.hep_info.purchasable_entity = aux_data->entity_type;
        ca_purchase_info->info.hep_info.price = purchase_info->price_array;
        ca_purchase_info->info.hep_info.price_length = strlen ((const char *)(ca_purchase_info->info.hep_info.price));
        ca_purchase_info->info.hep_info.pin_length = 0;
        ca_purchase_info->info.hep_info.pin = NULL;
    }
    else
    {
        ca_purchase_info->tag = SMARTCARD_PURCHASE_TAG;

        ca_purchase_info->info.sc_purchase_info.purchase_method = GetCAPurchaseMode(purchase_mode);

        /* Appending the Magic PIN code for making silent purchase success from all password
        related operations. This magic PIN code should not be used for other reqular purchase. */
        if ((TRUE == pin_overridden_required)
            && (CLIENT_GetMagicPINCode(&magic_pin, &pin_length) == OK))
        {
            ca_purchase_info->info.sc_purchase_info.pin_length = pin_length;
            ca_purchase_info->info.sc_purchase_info.pin = magic_pin;

            EPGE_DBG(("InitialiseCAPurchaseInfo: CLIENT_GetMagicPINCode: len[%d] pin[%x %x %x %x]",
                       pin_length, ca_purchase_info->info.sc_purchase_info.pin[0],
                       ca_purchase_info->info.sc_purchase_info.pin[1],
                       ca_purchase_info->info.sc_purchase_info.pin[2],
                       ca_purchase_info->info.sc_purchase_info.pin[3]));
        }
        else
        {
            ca_purchase_info->info.sc_purchase_info.pin_length = 0;
            ca_purchase_info->info.sc_purchase_info.pin = NULL;
        }
    }
}

#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
void PURCHASE_NotifyPurchaseStatus(_in_ ULONG offer_id,
        _in_ ULONG xprog_id, _in_ USHORT purchase_type,
        _in_ USHORT purchase_status, _in_ USHORT reason)
{
    EPGE_DBG(("PURCHASE_NotifyPurchaseStatus: offer_id = %d xprog_id = %d, type = %d status = %d reason = %d",
              offer_id, xprog_id, purchase_type, purchase_status, reason));

    if(NotifyPurchaseEventHandler != NULL)
    {
        NotifyPurchaseEventHandler(offer_id, xprog_id, purchase_type, purchase_status, reason);
    }
    else
    {
        EPGE_DBG(("NOTICE: cannot notify Purchase Status to app, as handler is not registered"));
    }
}

STATUS PURCHASE_HandlePurchaseDenialEMM(_in_ UBYTE *payload)
{
    USHORT payload_offset = 0;
    PURCHASE_DENIAL_EMM_DATA emm_data = {0};
    LOCATOR xtv_evt_locator = {0};

    EPGE_ENTRY_DBG(("PURCHASE_HandlePurchaseDenialEMM"));

    EPGE_DBG(("PURCHASE_HandlePurchaseDenialEMM: payload[%02X%02X%02X%02X%02X%02X%02X%02X%02X]",
        *(payload), *(payload + 1), *(payload + 2), *(payload + 3),*(payload + 4),
        *(payload + 5), *(payload + 6), *(payload + 7), *(payload + 8)));

    /*
    * Payload Details
    * 1 Byte - Action type (Not used below)
    * 1 Byte - Length of the payload (Not used below)
    * 2 Bytes - A number assigned by SMS (Not used now)
    * 1 Byte - Command to process (0 - Resume; 1 - Delete)
    * 4 Bytes - Program Id (0xFFFFFFFF - All)
    */

    /* Getting the action type */
    PAYLOAD_COPY(&(emm_data.action_type), (payload + payload_offset), payload_offset, (sizeof(UBYTE)));

    /* Getting the length */
    PAYLOAD_COPY(&(emm_data.length), (payload + payload_offset), payload_offset, (sizeof(UBYTE)));

    /* Getting the command id */
    PAYLOAD_COPY(&(emm_data.command_id), (payload + payload_offset), payload_offset, (sizeof(USHORT)));
    APPBASE_ChangeEndianShort(&(emm_data.command_id));

    /* Getting the command type */
    PAYLOAD_COPY(&(emm_data.command_type), (payload + payload_offset), payload_offset, (sizeof(UBYTE)));

    /* Getting the Program Id */
    PAYLOAD_COPY(&(emm_data.program_id), (payload + payload_offset), payload_offset, (sizeof(ULONG)));
    APPBASE_ChangeEndianLong(&(emm_data.program_id),sizeof(ULONG));

    EPGE_DBG(("PURCHASE_HandlePurchaseDenialEMM: command_id[0x%X] command[0x%X] program_id[0x%X]",
        emm_data.command_id, emm_data.command_type, emm_data.program_id));

    /* Process only for new EMM */
    if ((f_pdl_purchase_info.emm_data.command_type != emm_data.command_type) ||
        (f_pdl_purchase_info.emm_data.program_id != emm_data.program_id))
    {
        /* cache the EMM value */
        f_pdl_purchase_info.emm_data.command_type = emm_data.command_type;
        f_pdl_purchase_info.emm_data.program_id = emm_data.program_id;
        if (emm_data.command_type == EPG_REPORT_BACK_COMMAND_RESUME)
        {
            if (emm_data.program_id == EPG_REPORT_BACK_ALL_PROG_ID)
            {
                UpdatePurchaseFailedList();
            }
            else
            {
                /* Resume for specific program_id is not handled */
                EPGE_DBG(("PURCHASE_HandlePurchaseDenialEMM :: Resuming a specific session is not handled for now"));
            }

            /* Query for purchasing the failed assets starting with first index */
            if (f_pdl_purchase_info.failed_xtv_event_list.data != NULL)
            {
                xtv_evt_locator.loc.xtv_prog_id = f_pdl_purchase_info.failed_xtv_event_list.data[
                    f_pdl_purchase_info.failed_xtv_event_list.index];
                    xtv_evt_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;

                PURCHASE_QueryPurchaseOption(&xtv_evt_locator, NULL,
                    PURCHASE_REQUEST_CALLER_EMM_RETRY);
            }
            else
            {
                ResumeSuspendedSessions(XPROGRAM_ID_ILLEGAL);
            }
        }
        else if (emm_data.command_type == EPG_REPORT_BACK_COMMAND_DELETE)
        {
            /* Delete is not handled now */
            EPGE_DBG(("PURCHASE_HandlePurchaseDenialEMM :: Deletion of specific session is not handled now"));
        }
    }

    EPGE_EXIT_DBG(("PURCHASE_HandlePurchaseDenialEMM"));
    return OK;
}

PDL_SILENT_PURCHASE_INFO* PURCHASE_getPDLPurchaseInfo(void)
{
    return &f_pdl_purchase_info;
}

static void UpdatePurchaseFailedList(void)
{
    /* Getting the failed items from catalog */
    XSTATUS             xstatus         = XSTATUS_ERROR;
    USHORT              loop_count      = 0;
    XTV_EVENT_FILTER    xtv_evt_filter  = {0};
    XTV_EVENT_LIST      xtv_evt_list    = {0};
    UBYTE               epg_prop_data   = CATALOG_PURCHASE_FAIL_STATE_FAILED;

    xtv_evt_filter.xtv_evt_filter_mask = (XTV_EVENT_FILTER_XTV_EPG_PRIVATE_DATA |
        XTV_EVENT_FILTER_XFILTER_MASK |XTV_EVENT_FILTER_XSORT_MASK);
    xtv_evt_filter.xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD_REGULAR_EVENTS;
    xtv_evt_filter.xtv_evt_filter_xsort_type = XTV_EVENT_XSORT_TYPE_START_TIME;
    xtv_evt_filter.xtv_evt_filter_epg_prop_data_id = XTV_EPG_PURCHASE_FAIL_INFO;
    xtv_evt_filter.xtv_evt_filter_epg_prop_data = &epg_prop_data;

    /* Query the list of items marked with CATALOG_PURCHASE_FAIL_STATE_FAILED from XTV */
    xstatus = ENGAPIXtvEimGetEventList(&xtv_evt_filter, &xtv_evt_list);
    EPGE_DBG(("ENGAPIXtvEimGetEventList() xstatus[%d] size[%d]",
        xstatus, xtv_evt_list.xtv_event_id_list_size));

    if ((xstatus == XSTATUS_OK) && (xtv_evt_list.xtv_event_id_list_size > 0))
    {
        /* Allocate memory for the list of items which are failed */
        f_pdl_purchase_info.failed_xtv_event_list.data =
            (ULONG *) APIMalloc(sizeof(ULONG) * xtv_evt_list.xtv_event_id_list_size);

        if (f_pdl_purchase_info.failed_xtv_event_list.data != NULL)
        {
            for (loop_count = 0; loop_count < xtv_evt_list.xtv_event_id_list_size; loop_count ++)
            {
                f_pdl_purchase_info.failed_xtv_event_list.data[loop_count] =
                    xtv_evt_list.xtv_event_id_list[loop_count];
                EPGE_DBG(("UpdatePurchaseFailedList: loop[%d] xprog_id[%d]",
                    loop_count, f_pdl_purchase_info.failed_xtv_event_list.data[loop_count]));
            }
        }
    }

    f_pdl_purchase_info.failed_xtv_event_list.index = 0;
    f_pdl_purchase_info.failed_xtv_event_list.no_of_item =
        xtv_evt_list.xtv_event_id_list_size;

    ENGAPIXtvEimDestoryEventList(&xtv_evt_filter);
}

STATUS PURCHASE_QueryPurchaseOption(_in_out_ LOCATOR* locator,
            _in_ UBYTE* data, _in_ PURCHASE_REQUEST_CALLER caller)
{
    STATUS  status  = ERROR;

    EPGE_ENTRY_DBG(("PURCHASE_QueryPurchaseOption"));

    if ((caller < PURCHASE_REQUEST_CALLER_SESSION_START) ||
        (caller >= PURCHASE_REQUEST_CALLER_LAST) || (locator == NULL) ||
        (locator->loc_type == LOCATOR_TYPE_IP_EVENT && data == NULL) ||
        (locator->loc_type == LOCATOR_TYPE_GROUP_CONTENT && data == NULL) ||
        (locator->loc_type == LOCATOR_TYPE_XTV_EVENT && locator->loc.xtv_prog_id == XPROGRAM_ID_ILLEGAL))
    {
        EPGE_DBG(("PURCHASE_QueryPurchaseOption: Request is not valid, caller[%d] loc_type[%d] data[%x]",
            caller, ((locator != NULL) ? locator->loc_type : LOCATOR_TYPE_UNKNOWN), data));
        return status;
    }

    EPGE_DBG(("PURCHASE_QueryPurchaseOption caller[%d] loc_type[%d]",
        caller, locator->loc_type));

    /* Avoid processing if already the session is in suspended state */
    if ((caller == PURCHASE_REQUEST_CALLER_PLAYABLE_NOTIFY) &&
        (IsSessionSuspendedForSilentPurchase(locator->loc.xtv_prog_id) == TRUE))
    {
        SetDownloadedEventPurchaseStatus(locator->loc.xtv_prog_id, TRUE);
        EPGE_DBG(("PURCHASE_QueryPurchaseOption: Already session is suspended"));
        return OK;
    }

    /* Engine need not to do credit check/purchase for non-iPPV events */
    if (((caller == PURCHASE_REQUEST_CALLER_SESSION_START) ||
        (caller == PURCHASE_REQUEST_CALLER_PLAYABLE_NOTIFY)) &&
        (isIPPVContent(locator->loc.xtv_prog_id) == FALSE))
    {
        EPGE_DBG(("PURCHASE_QueryPurchaseOption: No need to query Purchase option for Non-iPPV events"));
        return OK;
    }

    /*
    * CQ:ULive00993798
    * If the active caller and received caller is EPG FECM Query, then don't
    * wait for the PurchaseStatus notification, Just override the new request.
    * The previous request will be canceled by the verifier and new request
    * will be processed. There is some delay in getting the purchase status
    * notification from verifier for some events and If user tries with the
    * another asset, we should allow the request.
    */
    if ((f_pdl_purchase_info.active_request_caller == PURCHASE_REQUEST_CALLER_INVALID) ||
        ((f_pdl_purchase_info.active_request_caller == PURCHASE_REQUEST_CALLER_EPG_FECM_QUERY) &&
        (caller == PURCHASE_REQUEST_CALLER_EPG_FECM_QUERY)))
    {
        status = RequestPurchaseOption(locator, data, caller);

        /* Setting the active request caller and locator */
        if (status == OK)
        {
            f_pdl_purchase_info.active_request_caller = caller;
            f_pdl_purchase_info.purchase_request_cache[caller].locator = *locator;
        }
    }
    else
    {
        EPGE_DBG(("PURCHASE_QueryPurchaseOption: Some request is in progress"));

        if ( (locator->loc_type == LOCATOR_TYPE_IP_EVENT) || (locator->loc_type == LOCATOR_TYPE_GROUP_CONTENT) )
        {
            /* cache the fecm for the next request handling. This allocated memory
            will be freed one the request is being handled */
            if (f_pdl_purchase_info.purchase_request_cache[caller].fecm == NULL)
            {
                f_pdl_purchase_info.purchase_request_cache[caller].fecm =
                    (UBYTE*)APIMalloc((sizeof(UBYTE) * CASM_MAX_PURCHASE_BUNDLE_SIZE));
            }

            if (f_pdl_purchase_info.purchase_request_cache[caller].fecm != NULL)
            {
                EPGE_DBG(("PURCHASE_QueryPurchaseOption: cache the FECM as it is required for handling"));
                memcpy(f_pdl_purchase_info.purchase_request_cache[caller].fecm,
                    data, (sizeof(UBYTE) * CASM_MAX_PURCHASE_BUNDLE_SIZE));
            }
        }
        /* Cache the Locator for handling, it will be handled once the request in
        progress has been handled.In case of IP locator, cache it only if malloc succeeds.*/
        if ((locator->loc_type != LOCATOR_TYPE_IP_EVENT) ||
            (f_pdl_purchase_info.purchase_request_cache[caller].fecm != NULL))
        {
            f_pdl_purchase_info.purchase_request_cache[caller].locator = *locator;
            status = OK;
        }
    }
    EPGE_DBG(("PURCHASE_QueryPurchaseOption() status [%d]", status));
    EPGE_EXIT_DBG(("PURCHASE_QueryPurchaseOption"));

    return status;
}

void PURCHASE_InitialisePDLSilentPurchaseInfo(void)
{
    USHORT loop_count;

    EPGE_ENTRY_DBG(("PURCHASE_InitialisePDLSilentPurchaseInfo"));
    f_pdl_purchase_info.active_request_caller = PURCHASE_REQUEST_CALLER_INVALID;
    f_pdl_purchase_info.emm_data.command_type = EPG_REPORT_BACK_COMMAND_INVALID;
    f_pdl_purchase_info.failed_xtv_event_list.data = NULL;
    f_pdl_purchase_info.failed_xtv_event_list.no_of_item = 0;
    f_pdl_purchase_info.failed_xtv_event_list.index = 0;
    for (loop_count = 0; loop_count < PURCHASE_REQUEST_CALLER_LAST; loop_count++)
    {
        f_pdl_purchase_info.purchase_request_cache[loop_count].locator.loc_type = LOCATOR_TYPE_UNKNOWN;
    }
    EPGE_EXIT_DBG(("PURCHASE_InitialisePDLSilentPurchaseInfo"));
}

STATUS PURCHASE_HandleIPPVSilentPurchase(_in_ LOCATOR *ip_locator,
            _in_ PURCHASE_STATUS purchase_status, _in_ PURCHASE_OPTION *purchase_option)
{
    STATUS          status              = OK;
    XSTATUS         xstatus             = XSTATUS_ERROR;
    XPROGRAM_ID     xprog_id            = XPROGRAM_ID_ILLEGAL;
    PURCHASE_INFO   purchase_info       = {0};
    USHORT          reason              = REASON_PURCHASE_FAILURE_UNKNOWN;
    BOOLEAN         purchase_problem    = TRUE;
    BOOLEAN         do_callback         = TRUE;
    BOOLEAN         purchase_in_progress = FALSE;


    EPGE_DBG(("HandleIPPVSilentPurchase: active_caller[%d] purchase_status[%d]",
        f_pdl_purchase_info.active_request_caller, purchase_status));

    /* Proceed for credit check/purchase for other than EPG FECM query caller */
    if (purchase_status == PURCHASE_STATUS_PURCHASABLE)
    {
        /* Take the XTV prog id from the cache for the current caller */
        xprog_id = f_pdl_purchase_info.purchase_request_cache[f_pdl_purchase_info.active_request_caller].locator.loc.xtv_prog_id;

        /* Filling the XTV locator */
        purchase_info.xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        purchase_info.xtv_event_locator.loc.xtv_prog_id = xprog_id;

        /* Proceed for purchase if it is purchasable */
        if (ENGAPIPurchaseIsPurchasable(purchase_option))
        {
            /* Do Credit check */
            purchase_problem = ValidatePurchaseProblem(purchase_option->extra_info.problem);
            EPGE_DBG(("HandleIPPVSilentPurchase: problem[%d] xprog_id[%d]",
                purchase_problem, xprog_id));

            if (purchase_problem == FALSE)
            {
                if ((f_pdl_purchase_info.active_request_caller == PURCHASE_REQUEST_CALLER_PLAYABLE_NOTIFY) ||
                    (f_pdl_purchase_info.active_request_caller == PURCHASE_REQUEST_CALLER_EMM_RETRY) ||
                    (f_pdl_purchase_info.active_request_caller == PURCHASE_REQUEST_CALLER_EPG_PURCHASE))
                {
                    status = DoSilentPurchase(purchase_option, &purchase_info);

                    /* Purchase process not completed, so avoid callback */
                    if (status == OK)
                    {
                        purchase_in_progress = TRUE;
                        do_callback = FALSE;
                    }
                }
                else
                {
                    EPGE_DBG(("HandleIPPVSilentPurchase : Credit check passed & Purchase not required now"));
                    do_callback = FALSE;
                }
            }
            else
            {
                EPGE_DBG(("HandleIPPVSilentPurchase : Credit check failed. So callback required"));
            }

            if (do_callback == TRUE)
            {
                HandleCreditCheckFailure(ip_locator, &purchase_info, purchase_option->extra_info.problem);

                /* Since EPG is waiting for Purchase Callback on requesting
                 * for Purchase, we are notifying as Purchase failed on credit
                 * check failure scenario
                 */
                if ((purchase_problem == TRUE) &&
                    (f_pdl_purchase_info.active_request_caller == PURCHASE_REQUEST_CALLER_EPG_PURCHASE))
                {
                    PURCHASE_NotifyPurchaseStatus(INVALID_OFFER_ID, xprog_id,
                        PURCHASE_WHEN_EPG_REQUEST, PURCHASE_FAILURE, reason);
                }
            }
        }
        else
        {
            /* If it is already authorized thorugh OPPV, update the FED with XTV */
            if ((purchase_option->extra_info.entitlement_location == CA_ENTITLEMENT_OPPV) &&
                ((f_pdl_purchase_info.active_request_caller == PURCHASE_REQUEST_CALLER_PLAYABLE_NOTIFY) ||
                (f_pdl_purchase_info.active_request_caller == PURCHASE_REQUEST_CALLER_EMM_RETRY) ||
                (f_pdl_purchase_info.active_request_caller == PURCHASE_REQUEST_CALLER_EPG_PURCHASE)))
            {
                /* Sets the final expiry date acquired from the FECM */
                xstatus = LPS_API_XCtlgSetXTVEventFinalExpirationDate(
                    &(purchase_info.xtv_event_locator), purchase_option->extra_info.expiration_date);
                EPGE_DBG(("PURCHASE_HandleIPPVSilentPurchase: "
                    "LPS_API_XCtlgSetXTVEventFinalExpirationDate: xstatus[%d] "
                    "expiration_date[%d], xprog_id[%d]", xstatus, purchase_option->extra_info.expiration_date, xprog_id));
            }
        }
    }

    if (purchase_in_progress == FALSE)
    {
        /* If any purchase request is in pending, do the request */
        PURCHASE_DoNextPurchaseRequest();
    }

    return status;
}

static XSTATUS DoSilentPurchase(_in_ PURCHASE_OPTION *purchase_option,
                                _in_ PURCHASE_INFO   *purchase_info)
{
    STATUS  status  = ERROR;
    PURCHASE_AUXILIARY_DATA aux_data = {0};

    EPGE_DBG(("DoSilentPurchase: xtv_prog_id[%d]",
                purchase_info->xtv_event_locator.loc.xtv_prog_id));

    aux_data.action_type = PURCHASE_ACTION_TYPE_PPV;
    aux_data.entity_type = 0; /* PPV */
    aux_data.offer_id = 0; /* Invalid */
    aux_data.purchase_type = 0; /* Domain */

    /* Filling the XTV locator */
    f_purchase_info.xtv_event_locator.loc_type = purchase_info->xtv_event_locator.loc_type;
    f_purchase_info.xtv_event_locator.loc.xtv_prog_id = purchase_info->xtv_event_locator.loc.xtv_prog_id;

    /*Here forth parameter tells that whether pin overridden is required or not and in case of
    silent booking case pin shall be always overridden so the value is TRUE */
    status = ENGAPIPurchaseMakeEventPurchaseEx(
        PURCHASE_FROM_SUBSCRIBER_ACCOUNT, purchase_option, &aux_data, TRUE);

    EPGE_DBG(("DoSilentPurchase : ENGAPIPurchaseMakeEventPurchaseEx status[%d]",
        status));

    return status;
}

/* Handling the cases of credit check/purchase failure.
1. Need to suspend the session if already running/scheduled.
2. Set the failed status with Catalog.
3. Send the purchase denial callback to HE.
Note : always the problem array will be of length 4*/
static STATUS HandleCreditCheckFailure(_in_ LOCATOR         *ip_event_locator,
                                       _in_ PURCHASE_INFO   *purchase_info,
                                       _in_ ULONG           *problem)
{
    STATUS  status              = ERROR;
    XSTATUS xstatus             = XSTATUS_ERROR;
    USHORT  title_length        = MW_MAX_EVENT_NAME;
    UBYTE   title[MW_MAX_EVENT_NAME]    = {0};

    EPGE_DBG(("HandleCreditCheckFailure: xtv_prog_id[%d]",
                purchase_info->xtv_event_locator.loc.xtv_prog_id));

    /* Suspend the current session */
    SuspendSession(purchase_info->xtv_event_locator.loc.xtv_prog_id, problem);

    /* If the request is from the playback possible notification or EPG request,
       then only the event need to be marked as failed because in case of EMM,
       already it would have been set as failed. */
    if ((f_pdl_purchase_info.active_request_caller == PURCHASE_REQUEST_CALLER_PLAYABLE_NOTIFY) ||
        (f_pdl_purchase_info.active_request_caller == PURCHASE_REQUEST_CALLER_EPG_PURCHASE))
    {
        SetDownloadedEventPurchaseStatus(
            purchase_info->xtv_event_locator.loc.xtv_prog_id, TRUE);
    }

    /* Get the Asset title from Catalog */
    xstatus = ENGAPIXtvEimGetXTVEventName(&purchase_info->xtv_event_locator,
                FALSE, title, &title_length);
    EPGE_DBG(("HandleCreditCheckFailure : ENGAPIXtvEimGetXTVEventName xstatus[%d] title[%s]",
        xstatus, title));

    if (xstatus == XSTATUS_OK)
    {
        status = DoPurchaseDenialCallback(
            ip_event_locator->loc.ip_evt_loc.programme_id,
            title,
            purchase_info->purchase_id_extra_data.ca_service_id,
            purchase_info->purchase_id_extra_data.series_slot_id);
        EPGE_DBG(("HandleCreditCheckFailure : DoPurchaseDenialCallback status[%d]", status));
    }

    EPGE_DBG(("HandleCreditCheckFailure: status[%d]", status));

    return status;
}

/* Suspended the session and mark the reason */
static void SuspendSession(XPROGRAM_ID xprog_id, ULONG* problem)
{
    MSP_STATUS              msp_status      = MSP_STATUS_ERR;
    MEDIA_SESSION_HANDLE    session_handle  = INVALID_HANDLE_VALUE;
    MEDIA_SESSION_STATE     session_state   = E_SESSION_STATE_UNDEF;
    MEDIA_SESSION_SUSPEND_REASON suspend_reason = E_SUSPEND_REASON_INSUFFICIENT_CREDIT;
    USHORT total_no_problems = 0;
    USHORT problem_index = 0;


    EPGE_DBG(("SuspendSessionAsInsufficientCredit: xtv_prog_id[%d]", xprog_id));

    SESSION_GetSessionHandleFromXProgId(xprog_id, &session_handle);
    EPGE_DBG(("SuspendSessionAsInsufficientCredit: SESSION_GetSessionHandleFromXProgId, session_handle[%d]",
                session_handle));

    if (session_handle != INVALID_HANDLE_VALUE)
    {
        /* Suspend the session which is active or queued or schduled */
        msp_status = MSP_GetMediaSessionProperty(session_handle,
            E_SESSION_PROP_STATE, (void *)&session_state);
        EPGE_DBG(("SuspendSession: MSP_GetMediaSessionProperty msp_status[%d] session_state[%d]",
            msp_status, session_state));

        if ((msp_status == MSP_STATUS_OK) && ((session_state == E_SESSION_STATE_QUEUED) ||
            (session_state == E_SESSION_STATE_ACTIVE) ||
            (session_state == E_SESSION_STATE_SCHEDULED)))
        {
            if (problem != NULL)
            {
                total_no_problems = CA_MAX_NUM_PROBLEM_BYTES / sizeof(ULONG);
                for(; problem_index < total_no_problems; problem_index++)
                {
                    EPGE_DBG(("SuspendSession: problem[%d] = [%u] res[%u]",problem_index,  problem[problem_index], (problem[problem_index] & CA_PROBLEM_ALL_ACCOUNT_SLOTS_FULL_MASK)));
                    if ((problem[problem_index] & CA_PROBLEM_ALL_ACCOUNT_SLOTS_FULL_MASK) == CA_PROBLEM_ALL_ACCOUNT_SLOTS_FULL_MASK)
                    {
                        EPGE_DBG(("SuspendSession: Suspending the session as Slot full"));
                        suspend_reason = E_SUSPEND_REASON_IPPV_SLOT_FULL;
                        break;
                    }
                }
            }

            EPGE_DBG(("SuspendSession: Suspending the session suspend_reason[%d]",suspend_reason));

            /*Suspend the session if the session is in active or in queued or in scheduled state*/
            ENGAPISessionPerformSessionOperation(session_handle, SESSION_OPERATION_PAUSE,
                suspend_reason);
        }
    }
}

/* Check for the session suspended reason and will return TRUE if the
session is suspended for Insufficient credit */
static BOOLEAN IsSessionSuspendedForSilentPurchase(XPROGRAM_ID xprog_id)
{
    MSP_STATUS                      msp_status      = MSP_STATUS_ERR;
    MEDIA_SESSION_HANDLE            session_handle  = INVALID_HANDLE_VALUE;
    MEDIA_SESSION_SUSPEND_REASON    suspend_reason  = E_SUSPEND_REASON_UNKNOWN;
    MEDIA_SESSION_STATE             session_state   = E_SESSION_STATE_UNDEF;
    BOOLEAN                         flag            = FALSE;

    SESSION_GetSessionHandleFromXProgId(xprog_id, &session_handle);

    if (session_handle != INVALID_HANDLE_VALUE)
    {
        msp_status = MSP_GetMediaSessionProperty(session_handle,
            E_SESSION_PROP_STATE,
            (void *)&session_state);
        EPGE_DBG(("IsSessionSuspendedForSilentPurchase: msp_status[%d] session_handle[%ld] session_state[%d]",
            msp_status, session_handle));

        msp_status = MSP_GetMediaSessionProperty(session_handle,
            E_SESSION_PROP_SUSPEND_REASON,
            (void *)&suspend_reason);
        EPGE_DBG(("IsSessionSuspendedForSilentPurchase: msp_status[%d] suspend_reason[%d]",
            msp_status, session_handle));

        if ((msp_status == MSP_STATUS_OK) &&
            (session_state == E_SESSION_STATE_SUSPENDED) &&
            ((suspend_reason == E_SUSPEND_REASON_INSUFFICIENT_CREDIT) ||
            (suspend_reason == E_SUSPEND_REASON_IPPV_SLOT_FULL)))
        {
            flag = TRUE;
            EPGE_DBG(("IsSessionSuspendedForSilentPurchase: Session is suspended Internally by "
                      "Engine suspend_reason[%d]", suspend_reason));
        }
    }

    return flag;
}

/* Resuming the suspended sessions
1. If EMM comes for group of suspended asset, start all sessions after
purchase request has happened for all assets.
2. If EMM comes for a particular asset, then start the particular
suspended session */
static void ResumeSuspendedSessions(XPROGRAM_ID xprog_id)
{
    MEDIA_SESSION_HANDLE    session_handle  = INVALID_HANDLE_VALUE;

    if (xprog_id != XPROGRAM_ID_ILLEGAL)
    {
        SESSION_GetSessionHandleFromXProgId(xprog_id, &session_handle);
    }

    /* Ensuring all failed items are retried for the EMM, before resuming the session */
    if ((f_pdl_purchase_info.failed_xtv_event_list.no_of_item == 0) ||
        (f_pdl_purchase_info.failed_xtv_event_list.index == (f_pdl_purchase_info.failed_xtv_event_list.no_of_item - 1)))
    {
        /* Destroy the failed list as the handling is done for all the events in the list */
        DestroyPurchaseFailedList();

        if (f_pdl_purchase_info.emm_data.program_id == EPG_REPORT_BACK_ALL_PROG_ID)
        {
            /* ULive01918757 [LIVE] Asset booked for downloading is not seen in Download manager tab after roll forward
         Pass the client Id MSP_CLIENT_ID_ALL so that MSP given all the notification which belongs 
         to LPS client ID [with LPS build] and AppEngine client ID [without LPS build] */
            MSP_StartSuspendedSessions(MSP_CLIENT_ID_ALL,E_SUSPEND_REASON_INSUFFICIENT_CREDIT);
        }
        else
        {   /* As of now we dont get EMM for resuming specific session, so it is not implemented now */
            EPGE_DBG(("ResumeSuspendedSessions : Resuming an specific session is not available now"));
            if (session_handle != INVALID_HANDLE_VALUE)
            {
                ENGAPISessionPerformSessionOperation(session_handle,
                    SESSION_OPERATION_START, E_SESSION_START_IN_TURN);
            }
        }
        /* This field becomes TRUE if any of the failed event is successfully purchased. If this field
           TRUE, then the suspended sessions will be resumed. Here, after the resumption of sessions,
           this field will reset to FALSE inorder to handle the next EMM*/
        f_pdl_purchase_info.failed_xtv_event_list.is_any_purchased = FALSE;
    }
}

static BOOLEAN ValidatePurchaseProblem(_in_ ULONG *problem)
{
    USHORT total_no_problems = (CA_MAX_NUM_PROBLEM_BYTES/sizeof(ULONG));
    USHORT problem_index;
    BOOLEAN purchase_problem = FALSE;

    for (problem_index = 0; problem_index < total_no_problems; problem_index++)
    {
        if (RESOLVE_PURCHASE_PROBLEM(problem[problem_index]))
        {
            purchase_problem = TRUE;
            break;
        }
    }

    return purchase_problem;
}

static void SetDownloadedEventPurchaseStatus(_in_ XPROGRAM_ID xprog_id,
                                             _in_ BOOLEAN purchase_failed)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR xtv_event_locator = {0};
    CATALOG_PURCHASE_FAIL_STATE_INFO data = 0;

    xtv_event_locator.loc.xtv_prog_id = xprog_id;
    xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;

    data = (purchase_failed == TRUE) ? CATALOG_PURCHASE_FAIL_STATE_FAILED :
        CATALOG_PURCHASE_FAIL_STATE_NONE;
    xstatus = ENGAPIXtvEimSetXTVEventPrivateData(&xtv_event_locator,
        XTV_EPG_PURCHASE_FAIL_INFO, (UBYTE *)&data,
        EPGE_MAX_EPG_PURCHASE_FAIL_INFO_LEN);
    EPGE_DBG(("SetDownloadedEventPurchaseStatus xstatus[%d] data[%d]", xstatus, data));
}

/* Get the FECM data and EVENT_REF and query to CASM for getting purchase_status */
static STATUS RequestPurchaseOption(_in_out_ LOCATOR* locator,
                                    _in_ UBYTE* data,
                                    _in_ PURCHASE_REQUEST_CALLER caller)
{
    XSTATUS         xstatus             = XSTATUS_ERROR;
    STATUS          status              = ERROR;
    DVB_EVENT_REF   evt_ref             = {0};
    LOCATOR         ip_event_locator    = {0};
    LOCATOR         xtv_event_locator   = {0};
    UBYTE           *fecm               = NULL;
    USHORT          length              = CASM_MAX_PURCHASE_BUNDLE_SIZE;
    BOOLEAN         mem_free_required   = FALSE;
    BOOLEAN         is_ip_event         = FALSE;

    if ( (locator->loc_type == LOCATOR_TYPE_IP_EVENT) || (locator->loc_type == LOCATOR_TYPE_GROUP_CONTENT) )
    {
        EPGE_DBG(("Input received as LOCATOR_TYPE_IP_EVENT"));

        /* Use the same FECM and get the event ref from IP locator */
        fecm = data;
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
        EPGE_DBG(("RequestPurchaseOption. Input - Locator Type:[%d],"
            "Content Identifier:[%s]", locator->loc_type, locator->content_identifier));
#endif
        status = VIDEOGUARD_AddEntryInRequestTable(locator, NULL, &evt_ref);
        EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiryFECM:"
            "VIDEOGUARD_CreateEntryInRequestTable Status = %u", status));
        
        /* If the FECM cache is valid then mark it for free & use it */
        if (f_pdl_purchase_info.purchase_request_cache[caller].fecm != NULL)
        {
            mem_free_required = TRUE;
            f_pdl_purchase_info.purchase_request_cache[caller].fecm = NULL;
        }

        /* Converting the locator to XTV locator for internal processing while purchase */
        if ( (caller == PURCHASE_REQUEST_CALLER_EPG_PURCHASE) && (locator->loc_type == LOCATOR_TYPE_IP_EVENT) )
        {
            xstatus = XTVEIM_GetXTVLocatorFromIPLocator(locator, &xtv_event_locator);
            if (xstatus == XSTATUS_OK)
            {
                *locator = xtv_event_locator;
                EPGE_DBG(("Storing as XTV locator xtv_prog_id[%d]",locator->loc.xtv_prog_id));
            }
        }
        else
        {
            xstatus = XSTATUS_OK;
        }
    }
    else if (locator->loc_type == LOCATOR_TYPE_XTV_EVENT)
    {
        EPGE_DBG(("Input received as LOCATOR_TYPE_XTV_EVENT xprog_id[%d]",
            locator->loc.xtv_prog_id));
        fecm = (UBYTE*)APIMalloc((sizeof(UBYTE) * CASM_MAX_PURCHASE_BUNDLE_SIZE));

        if (fecm != NULL)
        {
            mem_free_required = TRUE;

            memset(fecm, 0, (sizeof(UBYTE) * CASM_MAX_PURCHASE_BUNDLE_SIZE));
            xstatus = ENGAPIXtvEimQueryFecm(locator, fecm, &length);
            EPGE_DBG(("RequestPurchaseOption: ENGAPIXtvEimQueryFecm xstatus[%d]", xstatus));
            if ((ENGAPIXtvEimIsDownloadEvent(locator, &is_ip_event)) == XSTATUS_OK)
            {
                /* This piece of code has to happen for the downloaded PDL asset but failed
                   This need to be skipped if the purchase option has been queried for
                   purchasable XPUSH events */
                if (is_ip_event == TRUE)
                {
                    xstatus |= ENGAPIXtvEimGetIPEventLocator(locator, &ip_event_locator);
                    EPGE_DBG(("RequestPurchaseOption: ENGAPIXtvEimGetIPEventLocator xstatus[%d]", xstatus));

                    /* Get the event ref from IP locator */
                    if (xstatus == XSTATUS_OK)
                    {
                        status = VIDEOGUARD_AddEntryInRequestTable(&ip_event_locator, NULL, &evt_ref);
                        EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiryFECM:"
                            "VIDEOGUARD_CreateEntryInRequestTable Status = %u", status));                       
                    }
                }
                else
                {
                    /* ULive01494920 : The event ref should have the prog_id in event_id field, so that
                       on handling the purchase status notification, Engine can get this
                       prog_id to process*/
                    evt_ref = locator->loc.evt_ref;
                }
            }
        }
    }

    /* Querying for the purchase option based on type */
    /* APICaEventEnquiry should be called only for the current event which is there in SI
       or only if purchase option is requested with DVB_EVENT_REF and without FECM*/
    if ((locator->loc_type == LOCATOR_TYPE_DVB_EVENT) && (data == NULL))
    {
        status = APICaEventEnquiry(&(locator->loc.evt_ref));
        EPGE_DBG(("RequestPurchaseOption APICaEventEnquiry status[%d]",
            status));
    }
    else if (xstatus == XSTATUS_OK) /* To ensure evt_ref is valid */
    {
        status = APICaContentEnquiry(NULL, &evt_ref, fecm);
        EPGE_DBG(("RequestPurchaseOption APICaContentEnquiry status[%d]",
            status));
    }

    /* Free the memory, if it is allocated by AppEngine */
    if ((fecm != NULL) && (mem_free_required == TRUE))
    {
        APIFree(fecm);
        EPGE_DBG(("RequestPurchaseOption Memory is freed as it is allocated by AppEngine"));
    }

    return status;
}

void PURCHASE_DoNextPurchaseRequest(void)
{
    SHORT   req_index   = PURCHASE_REQUEST_CALLER_INVALID;
    LOCATOR locator     = {0};
    UBYTE   *fecm       = NULL;

    /* Put the next locator of the EMM in the cache, so that it will be handled if there is
    no higher priority(from EPG) request */
    if ((f_pdl_purchase_info.active_request_caller == PURCHASE_REQUEST_CALLER_EMM_RETRY) &&
        (f_pdl_purchase_info.failed_xtv_event_list.index <
        (f_pdl_purchase_info.failed_xtv_event_list.no_of_item - 1)))
    {
        f_pdl_purchase_info.purchase_request_cache[f_pdl_purchase_info.active_request_caller].locator.loc_type =
            LOCATOR_TYPE_XTV_EVENT;
        f_pdl_purchase_info.purchase_request_cache[f_pdl_purchase_info.active_request_caller].locator.loc.xtv_prog_id =
            f_pdl_purchase_info.failed_xtv_event_list.data[++f_pdl_purchase_info.failed_xtv_event_list.index];
        f_pdl_purchase_info.purchase_request_cache[f_pdl_purchase_info.active_request_caller].fecm = NULL;
    }
    else if (f_pdl_purchase_info.active_request_caller != PURCHASE_REQUEST_CALLER_INVALID)
    {
        /* Resetting the locator */
        f_pdl_purchase_info.purchase_request_cache[f_pdl_purchase_info.active_request_caller].locator.loc_type = LOCATOR_TYPE_UNKNOWN;

        /* Resetting the FECM field */
        f_pdl_purchase_info.purchase_request_cache[f_pdl_purchase_info.active_request_caller].fecm = NULL;
    }

    /* Make the current request in progress to invalid as the current request is handled and hence the
    next pending request can be handled */
    f_pdl_purchase_info.active_request_caller = PURCHASE_REQUEST_CALLER_INVALID;

    /* Starting from last index, since the last indexed request is the highest priority */
    for (req_index = PURCHASE_REQUEST_CALLER_LAST - 1;
        req_index >= PURCHASE_REQUEST_CALLER_SESSION_START; req_index--)
    {
        if (f_pdl_purchase_info.purchase_request_cache[req_index].locator.loc_type != LOCATOR_TYPE_UNKNOWN)
        {
            locator = f_pdl_purchase_info.purchase_request_cache[req_index].locator;
            if ((locator.loc_type == LOCATOR_TYPE_IP_EVENT) || (locator.loc_type == LOCATOR_TYPE_GROUP_CONTENT) )
            {
                fecm = f_pdl_purchase_info.purchase_request_cache[req_index].fecm;
            }
            break;
        }
    }

    if (req_index != PURCHASE_REQUEST_CALLER_INVALID)
    {
        EPGE_DBG(("DoNextPurchaseRequest: req_index[%d]", req_index));

        PURCHASE_QueryPurchaseOption(&locator, fecm, req_index);
    }
}

static void DestroyPurchaseFailedList(void)
{
    if (f_pdl_purchase_info.failed_xtv_event_list.data != NULL)
    {
        APIFree(f_pdl_purchase_info.failed_xtv_event_list.data);
        f_pdl_purchase_info.failed_xtv_event_list.data = NULL;
    }
}

static STATUS DoPurchaseDenialCallback(_in_ ULONG asset_id,
                                       _in_ UBYTE *event_name,
                                       _in_ ULONG ca_service_id,
                                       _in_ USHORT ca_account_id)
{
    STATUS  status      = ERROR;
    USHORT   casm_status = 0;
    CA_CALLBACK_FOR_LIMIT_EXCEED limit_exceeded = {0};

    EPGE_DBG(("DoPurchaseDenialCallback asset_id[%ld] ca_serv_id[%ld] ca_acc_id[%d] title[%s]",
        asset_id, ca_service_id, ca_account_id, event_name));

    limit_exceeded.ca_account_id = ca_account_id;
    limit_exceeded.ca_service_id = ca_service_id;
    limit_exceeded.program_id = asset_id;
    strcpy(limit_exceeded.title_name, event_name);

    status = ENGAPIVideoguardInitiateCACallback(
        EPG_REPORTBACK_TYPE_CREDIT_LIMIT_EXCEEDED, (void*)&limit_exceeded, &casm_status);

    if (status == OK)
    {
        /* Resetting the emm data as callback sent successfully */
        f_pdl_purchase_info.emm_data.command_type = EPG_REPORT_BACK_COMMAND_INVALID;
    }
    EPGE_DBG(("DoPurchaseDenialCallback status[%d]", status));
    return status;
}

static BOOLEAN isIPPVContent(XPROGRAM_ID xprog_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XBOOL   is_ppv  = FALSE;

    xstatus = XTVEIM_IsPPVContent(xprog_id, &is_ppv);
    EPGE_DBG(("isIPPVContent: XTVEIM_IsPPVContent: xstatus[%d] is_ppv[%d]",
                xstatus, is_ppv));

    return is_ppv;
}

static STATUS ResumeHandlingAfterPurchaseCompleted(
        _in_ PURCHASE_INFO *purchase_info, _in_ USHORT purchase_status,
        _in_ USHORT purchase_reason, _in_ ULONG problem)
{
    STATUS  status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR ip_locator = {0};
    USHORT  purchase_type = PURCHASE_ACTION_TYPE_INVALID;
    ULONG   purchase_problem[(CA_MAX_NUM_PROBLEM_BYTES/sizeof(ULONG))] = {0};

    EPGE_DBG(("ResumeHandlingAfterPurchaseCompleted: xtvProgId[%d] purchase status[%d] reason[%d]",
               purchase_info->xtv_event_locator.loc.xtv_prog_id,
               purchase_status, purchase_reason));

    if (purchase_status == PURCHASE_SUCCESS)
    {
        /* Setting the purchase information with Catalog */
        xstatus = ENGAPIXtvEimSetXTVEventPpvInfo(purchase_info);
        EPGE_DBG(("ResumeHandlingAfterPurchaseCompleted: ENGAPIXtvEimSetXTVEventPpvInfo xstatus[%d]",
            xstatus));

        /* Resetting the purchase fail info with XTV, which would have been
        set as Failed at the time of insufficient credit or purchase failed */
        SetDownloadedEventPurchaseStatus(
            purchase_info->xtv_event_locator.loc.xtv_prog_id, FALSE);
        f_pdl_purchase_info.failed_xtv_event_list.is_any_purchased = TRUE;
    }

    switch (f_pdl_purchase_info.active_request_caller)
    {
        case PURCHASE_REQUEST_CALLER_PLAYABLE_NOTIFY:
            purchase_type = PURCHASE_WHEN_PPC_NOTIFY;
            break;

        case PURCHASE_REQUEST_CALLER_EMM_RETRY:
            purchase_type = PURCHASE_WHEN_EMM_RETRY;
            break;

        case PURCHASE_REQUEST_CALLER_EPG_PURCHASE:
            purchase_type = PURCHASE_WHEN_EPG_REQUEST;
            break;

        default:
            break;
    }

    /* Notify the purchase status to EPG */
    if (purchase_type != PURCHASE_ACTION_TYPE_INVALID)
    {
        PURCHASE_NotifyPurchaseStatus(0,
            purchase_info->xtv_event_locator.loc.xtv_prog_id, purchase_type,
            purchase_status, purchase_reason);
    }

    status = ENGAPIXtvEimGetIPEventLocator(
                &purchase_info->xtv_event_locator, &ip_locator);

    if ((status == OK) && (purchase_status == PURCHASE_FAILURE))
    {
        /* Make a purchase problem arary and pass it. */
        purchase_problem[0] = problem;
        HandleCreditCheckFailure(&ip_locator, purchase_info, purchase_problem);
    }

    /*
     * Start the suspended sessions when the Purchase of any of the failed asset is
     * success on EMM retry or EPG initiated purchase scenario.
     */
    if ((f_pdl_purchase_info.failed_xtv_event_list.is_any_purchased == TRUE) &&
        ((f_pdl_purchase_info.active_request_caller == PURCHASE_REQUEST_CALLER_EMM_RETRY) ||
        (f_pdl_purchase_info.active_request_caller == PURCHASE_REQUEST_CALLER_EPG_PURCHASE)))
    {
        if (IsSessionSuspendedForSilentPurchase(purchase_info->xtv_event_locator.loc.xtv_prog_id) == TRUE)
        {
            ResumeSuspendedSessions(purchase_info->xtv_event_locator.loc.xtv_prog_id);
        }
    }

    /* If any purchase request is in pending, do the request */
    PURCHASE_DoNextPurchaseRequest();

    return status;
}

static BOOLEAN IsIPPVSilentPurchaseProcessInProgress(void)
{
    BOOLEAN flag = FALSE;

    switch (f_pdl_purchase_info.active_request_caller)
    {
        case PURCHASE_REQUEST_CALLER_PLAYABLE_NOTIFY:
        case PURCHASE_REQUEST_CALLER_EMM_RETRY:
        case PURCHASE_REQUEST_CALLER_EPG_PURCHASE:
            flag = TRUE;
            break;

        default:
            break;
    }

    EPGE_DBG(("IsIPPVSilentPurchaseProcessInProgress: flag[%d]", flag));

    return flag;
}
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */

void Purchase_InitGlobals( void )
{

#ifdef FEATURE_ENABLE_HEP_SUPPORT
    InitAuthorizationRequestTagList();
#endif /*FEATURE_ENABLE_HEP_SUPPORT*/

}

STATUS PURCHASE_GetDeviceID(_out_ ULONG *device_id)
{
    CA_STB_IDENTITY_INFO stb_id = {{{0},}, 0, 0, {0}};
    DEVICE_ID_TYPE device_id_type = DEVICE_ID_TYPE_NONE;
    STATUS  status = ERROR;

    EPGE_ENTRY_DBG(("PURCHASE_GetDeviceID"));
    if (NULL == device_id)
    {
        EPGE_ERROR_DBG(("PURCHASE_GetDeviceID: Invalid parameter"));
        return ERROR;
    }

    if (GCA_OK == APICAGetSTBIdentity(&stb_id))
    {
        status = CLIENT_GetDeviceIDTypeForHECommunication(&device_id_type);
        EPGE_DBG(("PURCHASE_GetDeviceID: CLIENT_GetDeviceIDTypeForHECommunication status = [%d], device_id_type = [%d]",status, device_id_type));

        if (OK == status)
        {
            if (DEVICE_ID_TYPE_STB == device_id_type)
            {
                *device_id = stb_id.stb_id;
            }
            else if (DEVICE_ID_TYPE_CHIP == device_id_type)
            {
                *device_id = stb_id.chip_id;
            }
            else /* DEVICE_ID_TYPE_CARD */
            {
                status = VIDEOGUARD_GetSmartCardID(device_id);
            }
        }
    }

    EPGE_DBG(("PURCHASE_GetDeviceID: status [%d], device_id[%d]",status, device_id));
    EPGE_EXIT_DBG(("PURCHASE_GetDeviceID"));
    return status;
}

#ifdef FEATURE_ENABLE_HEP_SUPPORT

static CASM_PURCHASE_TYPE ConvertEnginePurchaseTypeToCasmType (
                                                                        _in_ PURCHASE_ACTION_TYPE purchase_type)
{
    CASM_PURCHASE_TYPE vg_purchase_type = CASM_PURCHASE_TYPE_INVALID;

    switch(purchase_type)
    {

        case PURCHASE_ACTION_TYPE_VIEW_ONLY:
        case PURCHASE_ACTION_TYPE_VIEW_AND_TAPE:
        case PURCHASE_ACTION_TYPE_PPV:
        case PURCHASE_WHEN_PPC_NOTIFY:
        case PURCHASE_WHEN_EMM_RETRY:
        case PURCHASE_WHEN_EPG_REQUEST:
            vg_purchase_type = CASM_PURCHASE_TYPE_SMART_CARD;
        break;

        case PURCHASE_ACTION_TYPE_HEADEND:
            vg_purchase_type = CASM_PURCHASE_TYPE_CA_HEP_PURCHASE;
        break;

        case PURCHASE_TYPE_HEP:
            vg_purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
        break;

        case PURCHASE_ACTION_TYPE_INVALID:
        default :
           vg_purchase_type = CASM_PURCHASE_TYPE_INVALID;;
        break;

    }

return vg_purchase_type;
}

static STATUS MakeHEPurchase(_in_ PURCHASE_AUXILIARY_DATA* aux_data)
{
    ULONG tag = 0;
    GCA_STATUS ca_status = GCA_ACTION_FAILED;
    STATUS status = ERROR;
    CASM_PURCHASE_REQ_BUY req_info = {0};
    CASM_PURCHASE_REQUEST_PARAM req_param[HE_PURCHASE_REQUEST_PARAM_SIZE] = {{0}};
    ULONG device_id = 0;

    status = PURCHASE_GetDeviceID(&device_id);
    EPGE_DBG(("MakeHEPurchase: PURCHASE_GetDeviceID: status = [%d]",status));

    if (OK == status)
    {
        req_param[ELEMENT_ZERO].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_DEVICE_INFO;
        req_param[ELEMENT_ZERO].data.device_info = device_id;

        req_param[ELEMENT_ONE].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_OFFER_ID;
        req_param[ELEMENT_ONE].data.offer_id = aux_data->offer_id;

        req_param[ELEMENT_TWO].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_PRODUCT_NAME;
        req_param[ELEMENT_TWO].data.product_name.ptr = aux_data->product_name;
        req_param[ELEMENT_TWO].data.product_name.length = EPGE_NV_MAX_EVENT_NAME_SIZE;

        req_param[ELEMENT_THREE].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_PRODUCT_PRICE;
        req_param[ELEMENT_THREE].data.product_price.ptr = aux_data->product_price;
        req_param[ELEMENT_THREE].data.product_price.length = strlen ((const char *)(req_param[ELEMENT_THREE].data.product_price.ptr));

        req_param[ELEMENT_FOUR].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_PAYMENT_TYPE;
        req_param[ELEMENT_FOUR].data.payment_type = aux_data->payment_type;

        req_info.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
        req_info.number_of_params = HE_PURCHASE_REQUEST_PARAM_SIZE;
        req_info.param = &req_param[0];

        ca_status = APICasmDoPurchase(&req_info,
                (CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER)AppMakePurchaseCB, &tag);

        status = CONVERT_GCA_ERROR_TO_ENGINE_ERROR((ca_status));
    }
    EPGE_DBG(("MakeHEPurchase status %u", status));

    return (status);
}

static STATUS MakeCAPurchase(_in_ DVB_EVENT_REF     *event_ref,
                             _in_ PURCHASE_OPTION   *purchase_option,
                             _in_ CA_PURCHASE_INFO  *ca_purchase_data)
{
    ULONG tag = 0;
    GCA_STATUS ca_status = GCA_ACTION_FAILED;
    STATUS status = ERROR;
    CASM_PURCHASE_REQ_BUY req_info = {0};
    CASM_PURCHASE_REQUEST_PARAM req_param[CA_PURCHASE_REQUEST_PARAM_SIZE] = {{0}};

    if (NULL != purchase_option)
    {
        req_param[ELEMENT_ZERO].param_type = CASM_PURCHASE_OPTION_PARAM_TYPE_DVB_EVENT_REF;
        memcpy(&req_param[ELEMENT_ZERO].data.event_ref, event_ref, sizeof(DVB_EVENT_REF));

        req_param[ELEMENT_ONE].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_CA_OPTION_TAG;
        req_param[ELEMENT_ONE].data.option_tag = purchase_option->option_tag;

        if( ca_purchase_data->tag == SMARTCARD_PURCHASE_TAG)
        {
             req_param[ELEMENT_TWO].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_CA_SC_PUR_INFO;
             req_param[ELEMENT_TWO].data.sc_purchase_info = ca_purchase_data->info.sc_purchase_info;
        }
        else
        {
            req_param[ELEMENT_TWO].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_CA_HE_PUR_INFO;
            req_param[ELEMENT_TWO].data.ca_hep_info = ca_purchase_data->info.hep_info;
        }

        req_info.purchase_type = CASM_PURCHASE_TYPE_SMART_CARD;
        req_info.number_of_params = CA_PURCHASE_REQUEST_PARAM_SIZE;
        req_info.param = &req_param[0];

        ca_status = APICasmDoPurchase(&req_info, (CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER)AppMakePurchaseCB, &tag);
        status = CONVERT_GCA_ERROR_TO_ENGINE_ERROR((ca_status));
    }
    EPGE_DBG(("MakeCAPurchase status %u tag %u", status, tag));
    return (status);
}

static void InitAuthorizationRequestTagList(void)
{
    ULONG count = 0;

    for(;count < AUTHORIZATION_REQ_TAG_LIST_SIZE; count++)
    {
        f_casm_request_tag[count] = CASM_INVALID_REQUEST_TAG;
    }
}

static STATUS StoreAuthorizationRequestTag(ULONG request_tag)
{
    ULONG count = 0;
    STATUS status = ERROR;

    for(;count < AUTHORIZATION_REQ_TAG_LIST_SIZE; count++)
    {
        EPGE_DBG(("StoreAuthorizationRequestTag count = %u value = %u", count, (f_casm_request_tag[count])));
        /*
         * f_casm_request_tag should be protected by lock, when it is accessed by >1 task context.
         * As of now, it is being accessed only by APP_TASK, so no lock implemented.
         */
        if (f_casm_request_tag[count] == CASM_INVALID_REQUEST_TAG)
        {
            f_casm_request_tag[count] = request_tag;
            status = OK;
            EPGE_DBG(("StoreAuthorizationRequestTag count = %u request_tag value = %u", count, (request_tag)));
            break;
        }
    }

    return (status);
}

static STATUS ResetAuthorizationRequestTag(ULONG request_tag)
{
    ULONG count = 0;
    STATUS status = ERROR;

    for(;count < AUTHORIZATION_REQ_TAG_LIST_SIZE; count++)
    {
        EPGE_DBG(("ResetAuthorizationRequestTag count = %u value = %u", count, (f_casm_request_tag[count])));
        /*
         * f_casm_request_tag should be protected by lock, when it is accessed by >1 task context.
         * As of now, it is being accessed only by APP_TASK, so no lock implemented.
         */
        if (f_casm_request_tag[count] == request_tag)
        {
            f_casm_request_tag[count] = CASM_INVALID_REQUEST_TAG;
            status = OK;
            break;
        }
    }

    return (status);
}

BOOLEAN Purchase_IsAuthorizationRequestTagMatches(ULONG request_tag)
{
    ULONG count = 0;
    BOOLEAN found_tag = FALSE;

    if(request_tag != CASM_INVALID_REQUEST_TAG)
    {
    for(;count < AUTHORIZATION_REQ_TAG_LIST_SIZE; count++)
    {
            /*
             * f_casm_request_tag should be protected by lock, when it is accessed by >1 task context.
             * As of now, it is being accessed only by APP_TASK, so no lock implemented.
             */
            if (f_casm_request_tag[count] == request_tag)
        {
            found_tag = TRUE;
            break;
        }
    }
    }
    return (found_tag);
}

STATUS ENGAPIPurchaseDestoryAuthorizationResponse(_in_ ULONG request_tag)
{
    STATUS  status = ERROR;
    GCA_STATUS ca_status = GCA_OK;

    EPGE_ENTRY_DBG(("ENGAPIPurchaseDestoryAuthorizationResponse Entry request_tag = %u", request_tag));

    ca_status = APICasmDestoryAuthorizationStatus(request_tag);
    status = CONVERT_GCA_ERROR_TO_ENGINE_ERROR((ca_status));
    if (OK == status)
    {
        status |= ResetAuthorizationRequestTag(request_tag);
    }

    EPGE_EXIT_DBG(("ENGAPIPurchaseDestoryAuthorizationResponse Exit status = %u", status));

    return (status);
}

STATUS ENGAPIPurchaseCheckAuthorization(_in_ PURCHASE_HEP_AUTHORIZATION_INFO *authorize_data,
                                    _out_ CASM_REQUEST_TAG* request_tag)
{
    GCA_STATUS ca_status = GCA_OK;
    STATUS status = ERROR;
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM input_info[AUTHORIZATION_REQUEST_PARAM_SIZE];
    CASM_AUTHORIZATION_CHECK_REQUEST request_data = {0};
    ULONG device_id = 0;

    EPGE_ENTRY_DBG(("ENGAPIPurchaseCheckAuthorization Entry authorize_data = %p request_tag = %p",
                                        authorize_data, request_tag));

    if((authorize_data != NULL) && (request_tag != NULL))
    {
        status = PURCHASE_GetDeviceID(&device_id);
        if (OK == status)
        {
            input_info[ELEMENT_ZERO].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_DEVICE_INFO;
            input_info[ELEMENT_ZERO].data.device_info = device_id;

            if(AUTHORIZATION_EXCLUSIVE_MASK_OFFER_ID & authorize_data->mask)
            {
                input_info[ELEMENT_ONE].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_OFFERID_LIST;
                input_info[ELEMENT_ONE].data.oid_list.offer_id = (PURCHASE_OFFER_ID*)authorize_data->data_ptr;
                input_info[ELEMENT_ONE].data.oid_list.num_of_offer_id = authorize_data->num_of_elements;
                status = OK;
            }
            else if (AUTHORIZATION_EXCLUSIVE_MASK_ASSET_ID & authorize_data->mask)
            {
                input_info[ELEMENT_ONE].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_ASSETID_LIST;
                input_info[ELEMENT_ONE].data.aid_list.asset_id = (PURCHASE_ASSET_ID*)authorize_data->data_ptr;
                input_info[ELEMENT_ONE].data.aid_list.num_of_asset_id = authorize_data->num_of_elements;
                status = OK;
            }
            else
            {
                status = ERROR;
            }
        }
        if(status == OK)
        {
            request_data.param = input_info;
            request_data.number_of_params = AUTHORIZATION_REQUEST_PARAM_SIZE;
            request_data.purchase_type = ConvertEnginePurchaseTypeToCasmType(
                    (PURCHASE_ACTION_TYPE)authorize_data->purchase_type);

            EPGE_DBG(("ENGAPIPurchaseCheckAuthorization: APICasmCheckAuthorization request_data = %p CbFunc= %p request_tag = %p",
                        &request_data, AppAuthorizationVerficationCB, request_tag));

            ca_status = APICasmCheckAuthorization(&request_data,
                    (CASM_API_AUTHORIZATION_RESPONSE_LISTENER)AppAuthorizationVerficationCB,request_tag);

            EPGE_DBG(("ENGAPIPurchaseCheckAuthorization: APICasmCheckAuthorization return status = %u request_tag value = %u", ca_status, (*request_tag)));
            if(ca_status != GCA_OK)
            {
                *request_tag = CASM_INVALID_REQUEST_TAG;
            }
            else
            {
                status = StoreAuthorizationRequestTag((*request_tag));
            }
        }
        status |= CONVERT_GCA_ERROR_TO_ENGINE_ERROR((ca_status));
    }

    EPGE_EXIT_DBG(("ENGAPIPurchaseCheckAuthorization Exit status = %u", status));

    return (status);
}

STATUS ENGAPIPurchaseGetAuthorizationStatus(
                    _in_ ULONG request_tag, _in_ ULONG num_of_element, _out_ void* data_ptr )
{

    GCA_STATUS ca_status = GCA_OK;
    STATUS status = ERROR; 
    CASM_GET_AUTHORIZATION_STATUS status_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIPurchaseGetAuthorizationStatus Entry request_tag = %u num_of_element = %u data_ptr = %p ",
                                                                      request_tag, num_of_element, data_ptr));

    if((data_ptr != NULL) && (request_tag != CASM_INVALID_REQUEST_TAG) && (num_of_element > 0))
    {
        status_info.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
        status_info.param = (CASM_PURCHASE_AUTHORIZE_STATUS_PARAM*)data_ptr;
        status_info.number_of_params = num_of_element;

        EPGE_DBG(("APICasmGetAuthorizationStatus Entry request_tag = %u", request_tag));

        /*
        * As of now, we are quering the response for all the offer id in one shot, so passing
        * OFFER_ID_LIST as NULL with enum type mentioned as CASM_OFFERID_LIST_REQUEST_TYPE_ALL 
        * Suppose, in future if the enum value is changed to anything else other than CASM_OFFERID_LIST_REQUEST_TYPE_ALL
        * Then, proper offer_id_list pointer should be passed as 3rd Arugment instead of NULL.
        */
        ca_status = APICasmGetAuthorizationStatus(request_tag, CASM_OFFERID_LIST_REQUEST_TYPE_ALL, NULL, &status_info);

        if(ca_status != GCA_OK)
        {
            status = NOT_OK;
        }
        else
        {
            /*
            * As of now, we are quering the response for all the offer id in one shot, so deleting the 
                * response here in success case. Suppose, in future if EPG wants to query the response 
                * as & when it needs, then destory authorization response control should be given to EPG 
                */
            status = ENGAPIPurchaseDestoryAuthorizationResponse(request_tag);
        }
        status |= CONVERT_GCA_ERROR_TO_ENGINE_ERROR((ca_status));
    }

    EPGE_EXIT_DBG(("ENGAPIPurchaseGetAuthorizationStatus Exit return_status = %u", status));

    return (status);
}


static GCA_STATUS AppAuthorizationVerficationCB(_in_ CASM_REQUEST_TAG request_tag, 
                                                    _in_ CASM_USER_TAG user_tag, _in_ CASM_CHECK_AUTHORIZATION_RESPONSE *response)
{
    PL_AUTHORIZATION_RESPONSE payload = {0};
    STATUS  status = ERROR;

    /* as of now user_tag set to NULL, not used */
    user_tag = user_tag;

    EPGE_ENTRY_DBG(("Engine:VG Received Check Authorization Callback request_tag= %u response = %p", request_tag, response));

    if((request_tag != CASM_INVALID_REQUEST_TAG) && (response != NULL)
                        && (response->param_type == CASM_CHECK_AUTHORIZATION_RES_PARAM_TYPE_HEP))
    {
        /* dont do the request tag validation here as CASM task priority is higher than APP_TASK */
        payload.request_tag = request_tag;
        payload.num_of_results = response->data.hep.num_of_results;
        payload.error_status = response->data.hep.status;

       EPGE_DBG(("Engine:VG Response Content num_of_results = %u error_status = %u",
                                                  response->data.hep.num_of_results, response->data.hep.status));

       status = APISendSelfEvent (AP_EV_PURCHASE_AUTHOR_RESPONSE, &payload, ((UBYTE)sizeof(PL_AUTHORIZATION_RESPONSE)));
        if(status != OK)
       {
              status = ENGAPIPurchaseDestoryAuthorizationResponse(request_tag);
       }
    }

    EPGE_EXIT_DBG(("Engine:VG APISendSelfEvent Posting STATUS = %u", status));

    return(status);
}

static GCA_STATUS AppMakePurchaseCB(_in_ CASM_REQUEST_TAG request_tag,
                                      _in_ CASM_USER_TAG user_tag, _in_ CASM_PURCHASE_RESPONSE *response)
{
    PL_CA_PURCHASE_COMPLETED payload = {0};
    STATUS  status = ERROR;

    /* as of now user_tag set to NULL, not used */
    user_tag = user_tag;

    EPGE_ENTRY_DBG(("Engine:VG Received AppMakePurchaseCB request_tag= %u response = %p param_type= %u"
                        , request_tag, response, response->param_type));
    EPGE_DBG(("Engine:VG Received AppMakePurchaseCB request_tag= %u response = %p param_type= %u"
                        , request_tag, response, response->param_type));

    if((response != NULL) && (response->param_type >= CASM_PURCHASE_RESPONSE_PARAM_TYPE_INVALID) 
                                                     && (response->param_type < CASM_PURCHASE_OPTION_PARAM_TYPE_LAST))
    {
        switch (response->param_type)
        {
             case CASM_PURCHASE_RESPONSE_PARAM_TYPE_CARD:
                  payload.tag = SMARTCARD_PURCHASE_TAG;
                  payload.purchase_status_descriptor.sc_purchase_status_descriptor.event_ref.event_id =  response->data.sc.event_ref.event_id;
                  payload.purchase_status_descriptor.sc_purchase_status_descriptor.event_ref.service_id =  response->data.sc.event_ref.service_id;
                  payload.purchase_status_descriptor.sc_purchase_status_descriptor.event_ref.transport_stream_id =  response->data.sc.event_ref.transport_stream_id;
                  payload.purchase_status_descriptor.sc_purchase_status_descriptor.event_ref.original_network_id =  response->data.sc.event_ref.original_network_id;
                  payload.purchase_status_descriptor.sc_purchase_status_descriptor.slot_number =  response->data.sc.slot_number;
                  payload.purchase_status_descriptor.sc_purchase_status_descriptor.problem =  response->data.sc.problem;
                  status = OK;
             break;

             case CASM_PURCHASE_RESPONSE_PARAM_TYPE_CA_HEP:
                 payload.tag = HEADEND_PURCHASE_TAG;
                 payload.purchase_status_descriptor.hep_status_descriptor.offer_id = response->data.ca_hep.offer_id;
                 payload.purchase_status_descriptor.hep_status_descriptor.purchase_status = response->data.ca_hep.purchase_status;
                 payload.purchase_status_descriptor.hep_status_descriptor.purchase_error_code = response->data.ca_hep.purchase_error_code;
                 payload.purchase_status_descriptor.hep_status_descriptor.purchase_receipt_length = response->data.ca_hep.purchase_receipt_length;
                 memcpy(payload.purchase_status_descriptor.hep_status_descriptor.purchase_receipt, 
                                          response->data.ca_hep.purchase_receipt, MAX_PURCHASE_RECEIPT_LENGTH);
                 status = OK;
             break;

             case CASM_PURCHASE_RESPONSE_PARAM_TYPE_HEP:
                  payload.tag = HEP_PURCHASE_TAG;
                  payload.purchase_status_descriptor.hep_data.offer_id = response->data.hep.offer_id;
                  /* purchase_id handling shall be included on need basis. as of now not required */
                  payload.purchase_status_descriptor.hep_data.rental_period = response->data.hep.rental_period;
                  payload.purchase_status_descriptor.hep_data.error_code = response->data.hep.error_code;
                  payload.purchase_status_descriptor.hep_data.request_tag = response->data.hep.request_tag;
                  payload.purchase_status_descriptor.hep_data.expiration_date = response->data.hep.expiration_date;
                  status = OK;
             break;

            default:
            case CASM_PURCHASE_RESPONSE_PARAM_TYPE_INVALID:
                 EPGE_DBG(("Engine:AppMakePurchaseCB input param type Invalid"));
                 status = ERROR;
            break;
        }

        if(status == OK)
        {
            status = APISendSelfEvent (AP_EV_PURCHASE_COMPLETED, &payload, ((UBYTE)sizeof(PL_CA_PURCHASE_COMPLETED)));
        }
    }

    EPGE_EXIT_DBG(("Engine:VG APISendSelfEvent Posting STATUS = %u", status));

    return(status);
}

STATUS ENGAPIRequestPullEmm( _in_ ULONG offer_id )
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPIRequestPullEmm"));
    EPGE_DBG(("ENGAPIRequestPullEmm <INPUT> offer_id = %ld", offer_id ));

    if ( 0 != offer_id )
    {
        if ( GCA_OK != APICasmRequestPullEmm( offer_id, AppRequestPullEmmCB) )
        {
            EPGE_ERROR_DBG(("ENGAPIRequestPullEmm : APICasmRequestPullEmm FAILED"));
            status = ERROR;
        }
    }

    EPGE_EXIT_DBG(("Engine:VG ENGAPIRequestPullEmm STATUS = %u", status));

    return status;
}

static GCA_STATUS AppRequestPullEmmCB ( _in_ CASM_USER_TAG user_tag, _in_ CASM_PULLEMM_RESPONSE *pullemm_response)
{
    PL_CA_PURCHASE_COMPLETED payload = {0};
    STATUS  status = ERROR;

    EPGE_ENTRY_DBG(("Engine:VG Received AppRequestPullEmmCB  response = %p ", pullemm_response));
    if((NULL != pullemm_response))
    {
        payload.tag = HEP_PURCHASE_TAG;
        payload.purchase_status_descriptor.hep_data.rental_period = 0;
        payload.purchase_status_descriptor.hep_data.offer_id = pullemm_response->offer_id;
        payload.purchase_status_descriptor.hep_data.error_code = pullemm_response->error_code;
        status = OK;
    }

    if(status == OK)
    {
        status = APISendSelfEvent(AP_EV_PURCHASE_COMPLETED, &payload, ((UBYTE)sizeof(PL_CA_PURCHASE_COMPLETED)));
        EPGE_DBG(("Post self event to app : AP_EV_PURCHASE_COMPLETED"));
    }
    EPGE_EXIT_DBG(("AppRequestPullEmmCB Engine:VG AppRequestPullEmmCB Posting STATUS = %u", status));

    return status;
}

#endif /*FEATURE_ENABLE_HEP_SUPPORT*/

#ifdef FEATURE_AMS
static void LogAmsVodPurchaseEvent(_in_ ULONG offer_id, _in_ AMS_VOD_PURCHASE_STATUS purchase_status)
{
    STATUS          status = ERROR;
    AMS_DATA_BUCKET ams_data = {{0}};

    ams_data.ams_log_info.data_type = AMS_DATA_TYPE_VOD_PURCHASE;
    ams_data.ams_log_info.component_id = AMS_COMPONENT_EPG;
    ams_data.data_set.vod_purchase_data.offer_id = offer_id;
    ams_data.data_set.vod_purchase_data.purchase_status = purchase_status;

    status = ENGAPIAMSDataMakePayloadAndLog(&ams_data);
    EPGE_DBG(("LogAmsVodPurchaseEvent: ENGAPIAMSDataMakePayloadAndLog status[%d] "
        "offerId[%d] purchase_status[%d]", status,
        ams_data.data_set.vod_purchase_data.offer_id,
        ams_data.data_set.vod_purchase_data.purchase_status));
}
#endif /* FEATURE_AMS */

STATUS PURCHASE_GetCurrencyCode(UBYTE *currency_code)
{
    USHORT currency_id = 0;

    if (NULL == currency_code)
    {
        return ILLEGAL_PARAMETER;
    }

    CA_GetCurrencyCode(&currency_id);
    APIGetCurrencyCodeFromCurrencyId(currency_id, currency_code);

    EPGE_DBG(("PURCHASE_GetCurrencyCode: currency_code[%c%c%c]",
        currency_code[0], currency_code[1], currency_code[2]));

    return OK;
}

