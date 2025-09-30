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
*  File Name           :  CaTable.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Table handler for NDS Jupiter N3T009 based CA Module
*                       :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*    08.01.96 - v1.0        Initial version.
*
*  $Revision:   1.29  $$Author:   alexj  $$Date:   Jul 17 2006 17:35:40  $
*
******************************************************************************/
/*lint -e10*/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"


/* Intramodule includes */
#include "_n3t008.h"
#include "n3t009.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "ca_core.h"
#include "can3app.h"
#include "caprvtab.h"
#include "catable.h"
#include "cautil.h"
#include "caerr.h"
#include "caoshndl.h"
#include "casm_ev.h"
#include "cappv.h"
#include "pmtclass.h"
#include "cappvopt.h"
#include "cmi_cmm.h"
#include "coredbg.h"
#include "sub_mon.h"

#define INVALID_INDEX (0xFF)
#define MAX_USHORT  (0xFFFF)
/* CQ: 863468 */
#define EXP_BASE_HALF(val, exp)     ((exp < 0 ? (val) << -exp : ((val + (1 << (exp - 1)))) >> exp)) /* exponentiate to the base half */
#define EXP_BASE_2(val, exp)        ((exp < 0 ? (val + (1 << (-exp - 1))) >> -exp : (val) << exp))

/*lint +e10*/


extern HANDLE f_default_price_tag;

/* typedef's used to parse NDS private tables - multiple currency and FECM's */
typedef struct
{
    UBYTE table_id[1];
    UBYTE section_length[2];
    UBYTE event_id[2];
    UBYTE version_current_next[1]; /* version bits 1 - 5, current_next bit 0 */
    UBYTE section_number[1];
    UBYTE last_section_number[1];
    UBYTE service_id[2];
    UBYTE original_network_id[2];
    UBYTE outer_descriptors_loop_length[2];
    UBYTE outer_descriptors[1];
} FECM_SECTION_HEADER;

#define BITS_IN_DESCRIPTORS_LOOP_LENGTH 12

typedef struct
{
    UBYTE CA_system_id[2];
    UBYTE user_bytes[2];
    UBYTE inner_descriptors_loop_length[2];
    UBYTE descriptors[1];
} FECM_SECTION_BODY;


typedef struct
{
    UBYTE table_id[1];
    UBYTE section_length[2];
    UBYTE currency_id[2];
    UBYTE reserved[7];
    UBYTE currency_descriptors_loop_length[2];
    UBYTE descriptors[1];
} CURRENCY_AND_PRICE_SECTION_HEADER;

typedef struct
{
    UBYTE tag;
    UBYTE length;
    UBYTE symbols[1];
} CURRENCY_DESCRIPTOR_HEADER;

typedef struct
{
    UBYTE length;
    UBYTE symbol_char[1];
} CURRENCY_DESCRIPTOR_SYMBOL;

#define SIZEOF_LENGTH_IN_CURRENCY_DESCRIPTOR 1

typedef struct
{
    UBYTE thousand_char;
    UBYTE decimal_char;
    BYTE decimal_places;
    BYTE exponent;
    UBYTE mantissa[2];
} CURRENCY_DESCRIPTOR_FOOTER;

#define SIZEOF_CURRENCY_DESCRIPTOR_FOOTER   6

typedef struct
{
    UBYTE tag;
    UBYTE length;
    UBYTE token_value_list[1];
} SPECIFIC_PRICE_DESCRIPTOR_HEADER;

typedef struct
{
    UBYTE tokens[2];
    UBYTE value[3];
} SPECIFIC_PRICE_DESCRIPTOR_TOKEN_VALUE;


#define SIZEOF_TOKEN_VALUE_PAIR 5   /* 5 bytes */
#define BITS_IN_CURRENCY_TOKEN_VALUE 24

typedef struct
{
    UBYTE tag;
    UBYTE length;
    UBYTE FECM_data[1];
} FECM_PAYLOAD_DESCRIPTOR;

typedef struct
{
    UBYTE tag;
    UBYTE length;
    UBYTE master_ca_system_id[2];
    /* We do not know how many ca_system_id there will be, we have 1 here, so the compiler knows how to access them */
    UBYTE ca_system_id[1][2];
} CA_GROUP_DESCRIPTOR;

typedef struct
{
    HANDLE handle;
    UBYTE *section;
    FECM_ID id;
    UBYTE *payload;
    REQUEST_TYPE req_type;
    TAG connection;
    DVB_EVENT_REF event_ref;
    HANDLE alarm_handle;
    ULONG fecm_oob_req_id;
    MEMORY_TAG fecm_oob_res_tag;
} FECM_SUBTABLE;

typedef struct
{
    USHORT req_id;
    MEMORY_TAG fecm_data_tag;
}CA_FECM_RESULT_OOB;

typedef struct
{
    HANDLE eitpf_handle;
    TAG connection;
}CA_EIT_PF_HANDLE;



/* Q: Why 12 bits if the fecm_id is 16 bits (UHSORT)? */
/* A: shifted right to accomodate 4 bit index into FECM_SUBTABLE array */
#define MAX_12_BIT  0xFFF
#define MAX_FECM_REQUESTS (4)

#ifndef MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS
#define MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS 0
#endif

#ifdef ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED
/*PROJECT_DEFINES+=MAX_NUM_SIMULTANEOUS_RECORDINGS =value     need to be defined in defines.mk*/
#define MAX_EIT_PF_EVENTS   (4 + MAX_NUM_SIMULTANEOUS_RECORDINGS + MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS)
#else
#define MAX_EIT_PF_EVENTS   (4 + MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS)
#endif

static USHORT f_fecm_request_index = 1; /* always non-zero */

static FECM_SUBTABLE f_fecm[MAX_FECM_REQUESTS] = {
                                    {NULL, NULL, 0, NULL, EVENT_ENQUIRY, NULL, {0,0,0,0}, (HANDLE)INVALID_ALARM_HANDLE, 0, 0},
                                    {NULL, NULL, 0, NULL, UNUSED, NULL, {0,0,0,0}, (HANDLE)INVALID_ALARM_HANDLE, 0, 0},
                                    {NULL, NULL, 0, NULL, UNUSED, NULL, {0,0,0,0}, (HANDLE)INVALID_ALARM_HANDLE, 0, 0},
                                    {NULL, NULL, 0, NULL, UNUSED, NULL, {0,0,0,0}, (HANDLE)INVALID_ALARM_HANDLE, 0, 0}
                                 };
static HANDLE f_currency_handle = NULL;
static TAG f_currency_tag = NULL;

static CA_EIT_PF_HANDLE f_eitpf_handle[MAX_EIT_PF_EVENTS] = {{0}};


/* VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF is added for CQ207412 */
#ifdef VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF
static DVB_EVENT_REF f_current_eitpf_event = {0};
#endif /* VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF */

static UBYTE *GetFECM(UBYTE *FECM_section);
static int GetPrice(const UBYTE *currency_and_price_section, USHORT token, PRICE *price);
static int exp_base_10(int val, BYTE exp);
static GCA_STATUS GetToken(UBYTE *currency_and_price_section, const PRICE *price, USHORT *token);
static GCA_STATUS GetFreeFECMIndex(UBYTE *indx);
static ULONG BcdTimeToSec(ULONG bcd);
static GCA_STATUS GetEventRefFromFecmIndex(UBYTE indx, DVB_EVENT_REF* event_ref);

static TAG CaTableGetConnection(UBYTE fecm_index);

static void ClearEitPfHandle(TAG connection);
static void SetEitPfHandle(HANDLE eitpf_hdl,TAG connection);
HANDLE GetEitPfHandle(TAG connection);

extern void CaFecmAcquiredOob(CA_FECM_RESULT_OOB *payload);

#ifdef IP_CMDC_LINEAR_OFFERS
extern void CaOfferPayloadRmd(void *payload, int payload_size);
#endif

UBYTE FindFecmIndexWithConnection(TAG connection);

static GCA_STATUS GetFreeFECMIndex(UBYTE *indx)
{
    UBYTE fecm_index;
    GCA_STATUS status = NOT_OK;
    *indx = INVALID_INDEX;

    for(fecm_index = FIRST_PB_SLOT; fecm_index < MAX_FECM_REQUESTS; fecm_index++)
    {
        if(f_fecm[fecm_index].req_type ==  (REQUEST_TYPE)UNUSED && status != OK)
        {
            f_fecm[fecm_index].req_type = PURCHASE_BUNDLE;
            *indx = fecm_index;
            status = OK;
            break;
        }
    }
    return status;
}

static UBYTE *GetFECM(UBYTE *FECM_section)
{
    FECM_SECTION_HEADER *FECM_header = (FECM_SECTION_HEADER *)(void*)FECM_section;
    CA_GROUP_DESCRIPTOR *CA_group_descriptor;
    FECM_SECTION_BODY *FECM_body;
    int i, ca_system_id_list_length;
    const UBYTE *end_of_section, *pFECM_descriptor;
    USHORT descriptors_loop_length, FECM_CA_system_id, master_ca_system_id = MAX_USHORT;

    end_of_section = FECM_section + TRIM_USHORT(FECM_header->section_length, BITS_IN_SECTION_LENGTH)
        - SIZEOF_CRC_32;
    descriptors_loop_length = TRIM_USHORT(FECM_header->outer_descriptors_loop_length,
        BITS_IN_DESCRIPTORS_LOOP_LENGTH);

    /* Process CA group descriptor */
    if ((CA_group_descriptor = (CA_GROUP_DESCRIPTOR *)FindDescriptor(FECM_header->outer_descriptors,
        descriptors_loop_length, DT_CA_GROUP)) != NULL)
    {
        ca_system_id_list_length = (int)(CA_group_descriptor->length - SIZEOF_CA_SYSTEM_ID) >> 1;
        for (i = 0; i < ca_system_id_list_length; i++)
        {
            if (GET_USHORT( CA_group_descriptor->ca_system_id[i] ) == GetCASystemId())
            {
                master_ca_system_id = GET_USHORT(CA_group_descriptor->master_ca_system_id);
                break;
            }
        }
    }

    /* Process FECM payload descriptor */
    FECM_section = FECM_header->outer_descriptors + descriptors_loop_length;
    while (FECM_section < end_of_section)
    {
        FECM_body = (FECM_SECTION_BODY *)(void*)FECM_section;
        descriptors_loop_length = TRIM_USHORT(FECM_body->inner_descriptors_loop_length,
                BITS_IN_DESCRIPTORS_LOOP_LENGTH);
        FECM_CA_system_id = GET_USHORT(FECM_body->CA_system_id);
        if ( (FECM_CA_system_id == GetCASystemId()) || (FECM_CA_system_id == master_ca_system_id) )
        {
            if ((pFECM_descriptor = FindDescriptor(FECM_body->descriptors, descriptors_loop_length,
                DT_FECM_PAYLOAD)) != NULL)
            {
                return ((FECM_PAYLOAD_DESCRIPTOR *)(void*)pFECM_descriptor)->FECM_data;
            }
        }
        FECM_section = FECM_body->descriptors + descriptors_loop_length;
    }
    return NULL;
}


static int GetPrice(const UBYTE *currency_and_price_section, USHORT token, PRICE *price)
{
    CURRENCY_AND_PRICE_SECTION_HEADER *currency_and_price_header =
        (CURRENCY_AND_PRICE_SECTION_HEADER *)(void*)currency_and_price_section;
    CURRENCY_DESCRIPTOR_HEADER *currency_descriptor;
    CURRENCY_DESCRIPTOR_SYMBOL *pre_symbol, *post_symbol;
    CURRENCY_DESCRIPTOR_FOOTER *currency_descriptor_footer;
    SPECIFIC_PRICE_DESCRIPTOR_HEADER *price_descriptor;
    SPECIFIC_PRICE_DESCRIPTOR_TOKEN_VALUE *token_value_pair;
    UBYTE *p_token_value_pair;
    USHORT descriptors_loop_length;

    descriptors_loop_length = TRIM_USHORT(currency_and_price_header->currency_descriptors_loop_length,
        BITS_IN_DESCRIPTORS_LOOP_LENGTH);

    if ((currency_descriptor = (CURRENCY_DESCRIPTOR_HEADER *)(void*)FindDescriptor(
        currency_and_price_header->descriptors, descriptors_loop_length, DT_CURRENCY)) != NULL)
    {
        pre_symbol = (CURRENCY_DESCRIPTOR_SYMBOL *)currency_descriptor->symbols;
        post_symbol = (CURRENCY_DESCRIPTOR_SYMBOL *)(void*)(currency_descriptor->symbols +
            pre_symbol->length + SIZEOF_LENGTH_IN_CURRENCY_DESCRIPTOR);

        (void)memcpy(price->format.pre_symbol, pre_symbol->symbol_char, pre_symbol->length);
        price->format.pre_symbol[pre_symbol->length] = 0; /* add terminating null */
        (void)memcpy(price->format.post_symbol, post_symbol->symbol_char, post_symbol->length);
        price->format.post_symbol[post_symbol->length] = 0; /* add terminating null */

        currency_descriptor_footer = (CURRENCY_DESCRIPTOR_FOOTER *)(void*)(post_symbol->symbol_char +
            post_symbol->length);
        price->format.decimal_char = currency_descriptor_footer->decimal_char;
        price->format.thousands_char = currency_descriptor_footer->thousand_char;
        price->format.decimal_places = currency_descriptor_footer->decimal_places;

        if ((price_descriptor = (SPECIFIC_PRICE_DESCRIPTOR_HEADER *)(void*)FindDescriptor(
            currency_and_price_header->descriptors, descriptors_loop_length, DT_SPECIFIC_PRICE))
            != NULL)
        {
            for (
                p_token_value_pair = price_descriptor->token_value_list;
                p_token_value_pair < price_descriptor->token_value_list + price_descriptor->length;
                /* advance ptr to next token value pair */
                p_token_value_pair += SIZEOF_TOKEN_VALUE_PAIR
                )
            {
                token_value_pair = (SPECIFIC_PRICE_DESCRIPTOR_TOKEN_VALUE *)p_token_value_pair;
                if (GET_USHORT(token_value_pair->tokens) == token)
                {
                    price->value = GET_24BIT(token_value_pair->value);
                    return TOKEN_MATCH_OK;
                }
            }
        }

        /* specific price descriptor not present in Currency and Price Table */
        /* interpret token with mantissa and exponent fields? */

        price->value = EXP_BASE_2((ULONG)((ULONG)token * GET_USHORT(currency_descriptor_footer->mantissa)), currency_descriptor_footer->exponent);

        return price_descriptor ? TOKEN_NOT_IN_CURRENCY_TABLE :
            SPECIFIC_PRICE_DESCRIPTOR_NOT_AVAILABLE;
    }

    return NOT_OK;
}


static int exp_base_10(int val, BYTE exp) /* exponentiate to base 10 */
/*** WARNING: THIS FUNCTION IS NOT EFFICIENT FOR LARGE VALUES OF exp ***/
{
    if (exp > 0)
    {
        while (exp)
        {
            val *= 10;
            exp--;
        }
    }
    else
    {
        while (exp)
        {
            val /= 10;
            exp++;
        }
    }

    return val;
}


static GCA_STATUS GetToken(UBYTE *currency_and_price_section, const PRICE *price, USHORT *token)
{
    CURRENCY_AND_PRICE_SECTION_HEADER *currency_and_price_header =
        (CURRENCY_AND_PRICE_SECTION_HEADER *)(void*)currency_and_price_section;
    CURRENCY_DESCRIPTOR_HEADER *currency_descriptor;
    CURRENCY_DESCRIPTOR_FOOTER *currency_descriptor_footer;
    SPECIFIC_PRICE_DESCRIPTOR_HEADER *price_descriptor;
    SPECIFIC_PRICE_DESCRIPTOR_TOKEN_VALUE *token_value_pair;
    UBYTE *p_token_value_pair;
    int normalised_value, mantissa, actual_value, normalisation_adjust;
    ULONG token_value;
    USHORT descriptors_loop_length;

    descriptors_loop_length = TRIM_USHORT(currency_and_price_header->currency_descriptors_loop_length,
        BITS_IN_DESCRIPTORS_LOOP_LENGTH);

    if ((currency_descriptor = (CURRENCY_DESCRIPTOR_HEADER *)(void*)FindDescriptor(
        currency_and_price_header->descriptors, descriptors_loop_length, DT_CURRENCY)) != NULL)
    {
        currency_descriptor_footer = (CURRENCY_DESCRIPTOR_FOOTER *)(void*)(
            currency_descriptor->symbols + currency_descriptor->length -
            SIZEOF_CURRENCY_DESCRIPTOR_FOOTER
        );

        if ((price_descriptor = (SPECIFIC_PRICE_DESCRIPTOR_HEADER *)(void*)FindDescriptor(
            currency_and_price_header->descriptors, descriptors_loop_length, DT_SPECIFIC_PRICE))
            != NULL)
        {
            /* NORMALISE (w.r.t decimal places) value passed in price to
             * Specific Price Descriptor format */
            normalised_value = exp_base_10(price->value,
                currency_descriptor_footer->decimal_places - price->format.decimal_places);
            for (
                p_token_value_pair = price_descriptor->token_value_list;
                p_token_value_pair < price_descriptor->token_value_list + price_descriptor->length;
                /* advance ptr to next token value pair */
                p_token_value_pair += SIZEOF_TOKEN_VALUE_PAIR
            )
            {
                token_value_pair = (SPECIFIC_PRICE_DESCRIPTOR_TOKEN_VALUE *)p_token_value_pair;
                if (GET_24BIT(token_value_pair->value) == normalised_value)
                {
                    *token = GET_USHORT(token_value_pair->tokens);
                    return GCA_OK;
                }
            }
        }
        /*
         * EITHER failed to obtain token from specific price descriptor,
         * OR Specific price descriptor not present in currency and price section.
         */
        /* about to use mantissa and exponent fields of currency descriptor to evaluate token */
        mantissa = GET_USHORT(currency_descriptor_footer->mantissa);
        /* if decimal place adjustment is positive, perform normalisation now before
         * division operation to improve accuracy, otherwise multiply mantissa */
        normalisation_adjust = currency_descriptor_footer->decimal_places - price->format.decimal_places;
        if (normalisation_adjust > 0)
        {
            actual_value = exp_base_10(price->value, normalisation_adjust);
        }
        else
        {
            actual_value = price->value;
            mantissa = exp_base_10(mantissa, -normalisation_adjust);
        }

        if ((currency_descriptor_footer->exponent < 0) &&
            (actual_value > ((ULONG)(-1) >> -currency_descriptor_footer->exponent)))
        {
            /* overflow will occur */
            /* so divide by mantissa NOW */
            actual_value = (actual_value + (mantissa >> 1)) / mantissa;
            token_value = (EXP_BASE_HALF((ULONG)actual_value, currency_descriptor_footer->exponent));
        }
        else
        {
            token_value = (EXP_BASE_HALF((ULONG)actual_value, currency_descriptor_footer->exponent) +
                (mantissa >>1) ) / mantissa;
        }

        if (token_value <= MAX_USHORT)
        {
            *token = ((USHORT)token_value);
            return GCA_OK;
        }
        else
        {
            return GCA_INVALID_PARAMETERS;
        }
    }

    return GCA_UNSPECIFIED;
}



/******************************************************************************
 *
 *  Function Name : CaTableGetPrice
 *  Description   : Called to get a price and price format given tokens
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
GCA_STATUS CaTableGetPrice(USHORT token_price, PRICE *price)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    UBYTE *pdt = NULL;
    BOOLEAN unlock_default_price_tag = FALSE;

    do
    {
        if((NULL == f_currency_tag) && (NULL == f_default_price_tag))
        {
            CaAssert(CA_TABLE_NO_CURRENCY_TABLE_ERROR);
            break;
        }

        if (f_currency_tag)
        {
            pdt = CORE_LockSISubTable(f_currency_tag);
        }
        else if (f_default_price_tag)
        {
            pdt = CORE_MLock(f_default_price_tag);
            unlock_default_price_tag = TRUE;
        }

        if(NULL == pdt)
        {
            CaAssert(CA_TABLE_LOCK_CURRENCY_ERROR);
            unlock_default_price_tag = FALSE;
            break;
        }

        status = GetPrice(pdt, token_price, price);

        switch (status)
        {
            case OK:
            case TOKEN_NOT_IN_CURRENCY_TABLE:
            case SPECIFIC_PRICE_DESCRIPTOR_NOT_AVAILABLE:
                status = GCA_OK;
                break;
            default:
                CaAssert(CA_TABLE_GET_PRICE_ERROR);
                break;
        }

        if (f_currency_tag)
        {
            CORE_UnlockSISubTable(f_currency_tag);
        }

    } while (FALSE);

    if (unlock_default_price_tag)
            CORE_MUnlock(f_default_price_tag);

    return (status);
}

/******************************************************************************
 *
 *  Function Name : CaTableGetTokens
 *  Description   : Called to get tokens given the price format
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
GCA_STATUS CaTableGetTokens(PRICE *price, USHORT *token_price)
{
    GCA_STATUS status = GCA_UNSPECIFIED;
    UBYTE *pdt = NULL;
    BOOLEAN unlock_default_price_tag = FALSE;

    do
    {
        if((NULL == f_currency_tag) && (NULL == f_default_price_tag))
        {
            CaAssert(CA_TABLE_NO_CURRENCY_TABLE_ERROR);
            break;
        }

        if(f_currency_tag)
        {
            pdt = CORE_LockSISubTable(f_currency_tag);
        }

        else if(f_default_price_tag)
        {
            pdt = CORE_MLock(f_default_price_tag);
            unlock_default_price_tag = TRUE;
        }

        if(NULL == pdt)
        {
            CaAssert(CA_TABLE_LOCK_CURRENCY_ERROR);
            unlock_default_price_tag = FALSE;
            break;
        }

        status = GetToken(pdt, price, token_price);

        if(status != GCA_OK)
        {
            CaAssert(CA_TABLE_GET_TOKEN_ERROR);
        }

        if (f_currency_tag)
            CORE_UnlockSISubTable(f_currency_tag);

    } while (FALSE);
    if (unlock_default_price_tag)
        CORE_MUnlock(f_default_price_tag);

    return (status);
}

#ifdef IP_CMDC_LINEAR_OFFERS
typedef struct rmd_response_fecm
{
    MEMORY_TAG fecm_payload_tag;
    ULONG req_id;
}RMD_RESPONSE_FECM;
/******************************************************************************
 *
 *  Function Name : CaN3AppHandleRmdFecmAcquired
 *  Description   : Called when offer payload is received from RMD through util task
 *
 *  Parameters    : pl - event payload form RMD
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void CaN3AppHandleRmdFecmAcquired(void *pl)
{
    UBYTE indx = 0;
    GCA_STATUS status;
    USHORT fecm_request_id;
    UBYTE *fecm_data_ptr = NULL;
    REQUEST_TYPE req_type;
    RMD_RESPONSE_FECM fecm_data = {0, };

    if(NULL != pl)
    {
        fecm_data.req_id = ((RMD_RESPONSE_FECM *)pl)->req_id;
        fecm_data.fecm_payload_tag = ((RMD_RESPONSE_FECM *)pl)->fecm_payload_tag;
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CaN3AppHandleRmdFecmAcquired", " fecm_data.req_id = %lu, fecm_data.fecm_payload_tag = %p", fecm_data.req_id, fecm_data.fecm_payload_tag));
    }

    for(; indx < MAX_FECM_REQUESTS; indx++)
    {
        if( (f_fecm[indx].fecm_oob_req_id == fecm_data.req_id) && (fecm_data.fecm_payload_tag != NULL) )
        {
            /* FECM obtained from Rmd, will not be in table/section format */
            f_fecm[indx].section = NULL;

            f_fecm[indx].fecm_oob_res_tag = fecm_data.fecm_payload_tag;
            if((CMIMemoryLock(fecm_data.fecm_payload_tag, (void **)&fecm_data_ptr)) == OK)
            {
                f_fecm[indx].payload = fecm_data_ptr;
            }
            else
            {
                CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CaN3AppHandleRmdFecmAcquired", " CMIMemoryLock() failed " ));
            }

            fecm_request_id = f_fecm[indx].id;

            status = GetRequestTypeFromRequestId(fecm_request_id, &req_type);

             if(status == OK)
             {
                 if(req_type == EVENT_ENQUIRY)
                 {
                    CaTableKillFecmTimer(EVENT_ENQUIRY_SLOT);
                    PpvOptionsFecmAcquired(fecm_request_id);
                 }
                 else if(req_type == PURCHASE_BUNDLE)
                 {
                     CaTableKillFecmTimer(indx);
                     FormatPurchaseDataBundle(fecm_request_id);
                 }
             }
        }
    }
}

/******************************************************************************
 *
 *  Function Name : CaOfferPayloadRmd
 *  Description   : Called when offer payload is received in RMD
 *
 *  Parameters    : payload - event payload form RMD
 *                : payload_size - size of event payload form RMD
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void CaOfferPayloadRmd(void *payload, int payload_size)
{
    (void)CaOsEventSendToCasm(CASM_EV_PPD_OFFER_PAYLOAD_FROM_RMD, payload, payload_size);
}
#endif

/******************************************************************************
 *
 *  Function Name : CaTableEnableFecm
 *  Description   : Called to acquire a FECM
 *
 *  Parameters    :connection - Xconnection for the event
 *                evet_ref   - event reference of the requested event
 *              req_type   - says if the request is for an FECM or PURCHASE_BUNDLE
 *
 *  Changes       :none
 *  Returns       : fecm_id of the request stored in f_fecm
 *
 *
 *****************************************************************************/
USHORT CaTableEnableFecm(void *connection, const DVB_EVENT_REF *event_ref, REQUEST_TYPE req_type)
{
    SUB_TABLE_ID sub_table_id = {0};
    UBYTE fecm_handle_index = 0;
    USHORT ret_val = 0;
    USHORT nds_pdt_pid = 0xFFFF;
#ifdef ENABLE_OOB_SUPPORT
    ULONG req_id = 0;
#elif defined IP_CMDC_LINEAR_OFFERS
    ULONG req_id = 0;
#endif /* ENABLE_OOB_SUPPORT */

    /*If we already have a fecm table scheduled then disable the old one. Disabling is done only for Event_Enquiry slot assuming that,
    we won't get more than two simultaneous requests of type PURCHASE_BUNDLE. Hence no need to disable the  other two slots
    They will either be timed out or will be acquired and then cleared*/
    if(req_type == (REQUEST_TYPE)EVENT_ENQUIRY)
    {
        CaTableDisableFecm(EVENT_ENQUIRY_SLOT);
        CaTableKillFecmTimer(EVENT_ENQUIRY_SLOT);
    }
    else
    {
        fecm_handle_index = FindFecmIndexWithConnection((TAG)connection);
        if((INVALID_INDEX != fecm_handle_index) &&
           (req_type == f_fecm[fecm_handle_index].req_type)) /* PURCHASE_BUNDLE */
        {
            /* If the request is already made for PURCHASE_BUNDLE,
             * cancel existing request and trigger new request.
             */
            CaTableDisableFecm(fecm_handle_index);
            CaTableKillFecmTimer(fecm_handle_index);
        }
        /* Reseting the local variable for future use */
        fecm_handle_index = 0;
    }

    sub_table_id.sub_table_id_mask = EXTENSIONS_123;
    sub_table_id.table_id = FIRST_FECM_TABLE_ID;
    sub_table_id.table_id_extensions.extension_1 = event_ref->event_id;
    sub_table_id.table_id_extensions.extension_2 = event_ref->service_id;
    sub_table_id.table_id_extensions.extension_3 = event_ref->original_network_id;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CaTableEnableFecm"," ev_id %d, srv_id %d, NW_id %d  ",event_ref->event_id,event_ref->service_id,event_ref->original_network_id));

    if(req_type !=  (REQUEST_TYPE)EVENT_ENQUIRY)
    {
           GetFreeFECMIndex(&fecm_handle_index);
    }
    else
    {
           fecm_handle_index = EVENT_ENQUIRY_SLOT;
    }

    if(INVALID_INDEX != fecm_handle_index)
    {
        f_fecm[fecm_handle_index].event_ref.event_id = event_ref->event_id;
        f_fecm[fecm_handle_index].event_ref.service_id = event_ref->service_id;
        f_fecm[fecm_handle_index].event_ref.transport_stream_id = event_ref->transport_stream_id;
        f_fecm[fecm_handle_index].event_ref.original_network_id = event_ref->original_network_id;
        f_fecm[fecm_handle_index].connection = connection;

#ifdef ENABLE_OOB_SUPPORT

        f_fecm[fecm_handle_index].handle = NULL;

        (void)OOB_RequestFecm(event_ref, GetCASystemId(), &req_id);
        f_fecm[fecm_handle_index].fecm_oob_req_id = req_id;
        CaTableStartFecmTimer(fecm_handle_index);
#elif defined IP_CMDC_LINEAR_OFFERS
        f_fecm[fecm_handle_index].handle = NULL;
        (void)Util_RequestFecmRmd((DVB_EVENT_REF *)event_ref, &req_id);
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CaTableEnableFecm", " req_id = %d", req_id));

        f_fecm[fecm_handle_index].fecm_oob_req_id = req_id;
        CaTableStartFecmTimer(fecm_handle_index);
#else /* !ENABLE_OOB_SUPPORT */
        /* CQ779742 */
        nds_pdt_pid = CORE_GetNdsPdtPid();

        f_fecm[fecm_handle_index].handle = CORE_EnableSISubTable(
        connection, nds_pdt_pid, &sub_table_id, CaN3AppCallbackFecmAcquired);
        CaTableStartFecmTimer(fecm_handle_index);

        if (f_fecm[fecm_handle_index].handle == NULL)
        {
            if (fecm_handle_index != EVENT_ENQUIRY_SLOT)
            {
                f_fecm[fecm_handle_index].req_type = UNUSED;
            }

            CaAssert(CA_TABLE_ACQUIRE_FECM_ERROR);
            return(0);
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CaTableEnableFecm"," FECM Handle [0x%x]",f_fecm[fecm_handle_index].handle));
        }
#endif /* ENABLE_OOB_SUPPORT */

        /*
         * Multiple FECM handling *
         * fecm_handle_index = GetFECMHandle();
         */

        f_fecm[fecm_handle_index].id = CreateFecmID(fecm_handle_index);


        ret_val = f_fecm[fecm_handle_index].id;
    }

    return ret_val;
}

/******************************************************************************
 *
 *  Function Name : CreateFecmID
 *  Description   : Called to create an fecm_id
 *
 *  Parameters    : index - index in f_fecm
 *
 *  Changes       : none
 *  Returns       : fecm_id that is created
 *
 *
 *****************************************************************************/

USHORT CreateFecmID(USHORT indx)
{
    USHORT id=0;
    f_fecm_request_index = (f_fecm_request_index + 2) & MAX_12_BIT;
    id = (f_fecm_request_index << 4) + indx;
    return id;
}

/******************************************************************************
 *
 *  Function Name : CaTableLockFecmPtr
 *  Description   : Called to lock a ptr to the FECM
 *
 *  Parameters    : fecm_handle - HANDLE to search in f_fecm
 *
 *  Changes       : none
 *  Returns       : fecm_id
 *
 *
 *****************************************************************************/
USHORT CaTableLockFecmPtr(HANDLE fecm_handle)
{
    UBYTE  indx;
    USHORT fecm_id = 0;
    BOOLEAN b_invalid_fecm = FALSE;

    /* update handle to reflect SUB_TABLE_AVAILABLE flag */

    /* find handle amongst supported FECM_SUBTABLE's */
    for(indx=0; indx<MAX_FECM_REQUESTS; indx++)
    {
        if (HANDLE_CMP(fecm_handle, f_fecm[indx].handle) == 0)
        {
            if((f_fecm[indx].section = CORE_LockSISubTable(fecm_handle)) != NULL)
            {
                /* Get pointer to FECM data carried in section */
                if ((f_fecm[indx].payload = GetFECM(f_fecm[indx].section))== NULL)
                {
                    /* CQ1716454 : Unlock the FECM section if no payload
                         obtained to avoid hang scenarios. */
                    CORE_UnlockSISubTable(fecm_handle);
                    CaAssert(CA_TABLE_LOCATE_FECM_ERROR);
                    b_invalid_fecm = TRUE;
                }
                break;
            }
            else
            {
                CaAssert(CA_TABLE_LOCK_FECM_ERROR);
                b_invalid_fecm = TRUE;
                break;
            }
        }
    }

    /*Verify the value of param 'index' */
    if ((MAX_FECM_REQUESTS != indx) && (b_invalid_fecm != TRUE))
    {
        fecm_id = f_fecm[indx].id;
    }

    return fecm_id;

}

/******************************************************************************
 *
 *  Function Name : FindIndexWithRequestID
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
UBYTE FindIndexWithRequestID(USHORT fecm_request_id)
{
    UBYTE indx;
    for( indx = 0; indx < MAX_FECM_REQUESTS; indx++)
    {
        if(fecm_request_id == f_fecm[indx].id)
        {
            break;
        }
    }
    if(indx < MAX_FECM_REQUESTS)
    {
        return indx;
    }
    else
    {
        return INVALID_INDEX;
    }
}

/******************************************************************************
 *
 *  Function Name : GetEventRefFromFecmIndex
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
static GCA_STATUS GetEventRefFromFecmIndex(UBYTE indx, DVB_EVENT_REF* event_ref)
{
    event_ref->event_id = f_fecm[indx].event_ref.event_id;
    event_ref->service_id = f_fecm[indx].event_ref.service_id;
    event_ref->transport_stream_id = f_fecm[indx].event_ref.transport_stream_id;
    event_ref->original_network_id = f_fecm[indx].event_ref.original_network_id;
    return OK;
}

/******************************************************************************
 *
 *  Function Name : CaTableGetFECM
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
UBYTE *CaTableGetFECM(USHORT fecm_request_id)
{
    UBYTE indx;

    indx = FindIndexWithRequestID(fecm_request_id);
    if(indx != INVALID_INDEX)
    {
        return(f_fecm[indx].payload);
    }
    else
    {
        return NULL;
    }
}

/******************************************************************************
 *
 *  Function Name : CaTableFECMGetEventId
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
USHORT CaTableFECMGetEventId(USHORT fecm_request_id)
{
    UBYTE indx;
    FECM_SECTION_HEADER *FECM_header = NULL;
    USHORT event_id = 0xFFFF;

    indx = FindIndexWithRequestID(fecm_request_id);
    /*CQ:1270863*/
    if(indx != INVALID_INDEX)
    {
        FECM_header = (FECM_SECTION_HEADER *)(void*)f_fecm[indx].section;

        if(FECM_header)
        {
            event_id = (GET_USHORT(FECM_header->event_id));
        }
        else
        {
            /* FECM section will be NULL, in case FECM is fetched out from out of band */
            event_id = (f_fecm[indx].event_ref.event_id);
        }
    }

    return event_id;
}

/******************************************************************************
 *
 *  Function Name : CaTableFECMGetServiceId
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
USHORT CaTableFECMGetServiceId(USHORT fecm_request_id)
{
    UBYTE indx;
    FECM_SECTION_HEADER *FECM_header=NULL;
    USHORT service_id = 0xFFFF;

    indx = FindIndexWithRequestID(fecm_request_id);
    /*CQ:1270863*/
    if(indx != INVALID_INDEX)
    {
        FECM_header = (FECM_SECTION_HEADER *)(void*)f_fecm[indx].section;
        if(FECM_header)
        {
            service_id = (GET_USHORT(FECM_header->service_id));
        }
        else
        {
            /* FECM section will be NULL, in case FECM is fetched out from out of band */
            service_id = (f_fecm[indx].event_ref.service_id);
        }
    }

    return service_id;
}

/******************************************************************************
 *
 *  Function Name : CaTableFECMGetNetworkId
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
USHORT CaTableFECMGetNetworkId(USHORT fecm_request_id)
{
    UBYTE indx;
    FECM_SECTION_HEADER *FECM_header = NULL;
    USHORT original_network_id = 0xFFFF;

    indx = FindIndexWithRequestID(fecm_request_id);
    /*CQ:1270863*/
    if(indx != INVALID_INDEX)
    {
        FECM_header = (FECM_SECTION_HEADER *)(void*)f_fecm[indx].section;

        if(FECM_header)
        {
            original_network_id = (GET_USHORT(FECM_header->original_network_id));
        }
        else
        {
            /* FECM section will be NULL, in case FECM is fetched out from out of band */
            original_network_id = (f_fecm[indx].event_ref.original_network_id);
        }
    }

    return original_network_id;
}

/******************************************************************************
 *
 *  Function Name :
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
static TAG CaTableGetConnection(UBYTE fecm_index)
{
     return f_fecm[fecm_index].connection;
}

/******************************************************************************
 *
 *  Function Name : CaTableDisableFecm
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void CaTableDisableFecm(UBYTE fecm_index)
{
#ifdef ENABLE_OOB_SUPPORT
    if(fecm_index !=INVALID_INDEX)
    {
        if(f_fecm[fecm_index].fecm_oob_res_tag)
        {
            (void)CMIMemoryUnlock(f_fecm[fecm_index].fecm_oob_res_tag);
            (void)CMIMemoryRelease(f_fecm[fecm_index].fecm_oob_res_tag);
        }

        if(fecm_index != EVENT_ENQUIRY_SLOT)
        {
            f_fecm[fecm_index].req_type = UNUSED;
        }
    }
#elif defined IP_CMDC_LINEAR_OFFERS
    if(fecm_index !=INVALID_INDEX)
    {
        /* Notify Util task */
        (void)Util_DisableFecm(f_fecm[fecm_index].fecm_oob_req_id);

        /* Release f_fecm[fecm_index].fecm_oob_res_tag */
        if(f_fecm[fecm_index].fecm_oob_res_tag)
        {
            (void)CMIMemoryUnlock(f_fecm[fecm_index].fecm_oob_res_tag);
            (void)CMIMemoryRelease(f_fecm[fecm_index].fecm_oob_res_tag);
        }

        if(fecm_index != EVENT_ENQUIRY_SLOT)
        {
            f_fecm[fecm_index].req_type = UNUSED;
        }
    }
#else /* !ENABLE_OOB_SUPPORT */
    if(f_fecm[fecm_index].handle != NULL && fecm_index !=INVALID_INDEX )
    {
        CORE_UnlockSISubTable(f_fecm[fecm_index].handle);
        CORE_DisableSISubTable(f_fecm[fecm_index].handle);

        f_fecm[fecm_index].handle = NULL;

        if(fecm_index != EVENT_ENQUIRY_SLOT)
        {
            f_fecm[fecm_index].req_type = UNUSED;
        }
    }
#endif /* ENABLE_OOB_SUPPORT */
}

/******************************************************************************
 *
 *  Function Name : SendEmptyPurchaseDataBundleToCore
 *  Description   : Called to post the an empty Purchase Data Bundle to Core
 *                  when the request has failed
 *
 *  Parameters    : fecm_index - slot to which the request belongs to
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void SendEmptyPurchaseDataBundleToCore(UBYTE fecm_index)
{

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendEmptyPurchaseDataBundleToCore", "fecm_index [%d]",fecm_index));

    CORE_PurchaseDataBundle(f_fecm[fecm_index].event_ref.event_id, f_fecm[fecm_index].event_ref.service_id,
                                f_fecm[fecm_index].event_ref.transport_stream_id,
                                f_fecm[fecm_index].event_ref.original_network_id,NULL,f_fecm[fecm_index].connection);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendEmptyPurchaseDataBundleToCore",
        "event_id [%d], service_id [%d], transport_stream_id [%d], original_network_id [%d], connection [%d]\n", \
        f_fecm[fecm_index].event_ref.event_id, \
        f_fecm[fecm_index].event_ref.service_id, \
        f_fecm[fecm_index].event_ref.transport_stream_id, \
        f_fecm[fecm_index].event_ref.original_network_id,\
        f_fecm[fecm_index].connection));
}
/******************************************************************************
 *
 *  Function Name : CaTableEnableMultiPricingTable
 *  Description   : Called to acquire Currency table
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void CaTableEnableMultiPricingTable(USHORT currency_id)
{
  void *connection = CA_XCONNECTION_INVALID;
  SUB_TABLE_ID sub_table_id = {0};
  USHORT nds_pdt_pid = 0xFFFF;

  /*Need to know the present live xconnection here TBD*/

  /*If we already have a currency table scheduled then disable this old one*/
  if(f_currency_handle != NULL)
  {
    CORE_DisableSISubTable(f_currency_handle);
    f_currency_tag = NULL;
    f_currency_handle = NULL;
  }

  sub_table_id.sub_table_id_mask = EXTENSIONS_1;
  sub_table_id.table_id = MULTI_PRICING_TABLE_ID;
  sub_table_id.table_id_extensions.extension_1 = currency_id;
  /* CQ779742 */
  nds_pdt_pid = CORE_GetNdsPdtPid();
  /*Get the currency table*/
  if((f_currency_handle = CORE_EnableSISubTable(connection, nds_pdt_pid, &sub_table_id, CaTableMultiPricingTableAcquired)) == NULL)
  {
    CaAssert(CA_TABLE_ACQUIRE_CURRENCY_ERROR);
  }
}

/******************************************************************************
 *
 *  Function Name : CaTableMultiPricingTableAcquired
 *  Description   : Called when the multi pricing table is acquired
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void CaTableMultiPricingTableAcquired(TAG table_tag)
{
  f_currency_tag = table_tag;
}

/******************************************************************************
 *
 *  Function Name :CaTableCurrencyInfoAvailable
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
BOOLEAN CaTableCurrencyInfoAvailable(void)
{
    return((f_currency_tag || f_default_price_tag) ? TRUE : FALSE);
}

/******************************************************************************
 *
 *  Function Name : CaTableEnableEITPFActual
 *  Description   : Enable the PF table for acquisition
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void CaTableEnableEITPFActual(void *payload)
{
    CA_PL_SERVICE_ENABLED *pl_service_enabled = payload;
    SUB_TABLE_ID sub_table_id = {0};
    HANDLE eitpf_handle;
    CA_STREAM_OPERATION x_operation = STREAM_OP_INVALID;

    x_operation = GetXconnOperation(pl_service_enabled->connection);

#if CORE >= 40
    if(((ULONG)pl_service_enabled->connection) != STARTUP_XCONNECTION)
#endif
    {
        sub_table_id.sub_table_id_mask = EXTENSIONS_123;
        sub_table_id.table_id = EIT_PF_TABLE_ID;
        sub_table_id.table_id_extensions.extension_1 = pl_service_enabled->program_number;
        sub_table_id.table_id_extensions.extension_2 = pl_service_enabled->transport_stream_id;
        sub_table_id.table_id_extensions.extension_3 = pl_service_enabled->original_network_id;

#ifdef VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF
        if((x_operation != STREAM_OP_RECORD)  && (x_operation != STREAM_OP_LIVE_STREAMING_TO_VERTICAL_DEVICE))
        {
            /* Store the service reference for which EIT PF is needed */
            f_current_eitpf_event.service_id            = pl_service_enabled->program_number;
            f_current_eitpf_event.transport_stream_id   = pl_service_enabled->transport_stream_id;
            f_current_eitpf_event.original_network_id   = pl_service_enabled->original_network_id;
            f_current_eitpf_event.event_id              = 0xFFFF;
        }
#endif /* VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF */

        eitpf_handle= CORE_EnableSISubTable(pl_service_enabled->connection, REDUNDANT,
                                                     &sub_table_id, CaN3AppCallbackPFAcquired);

        SetEitPfHandle(eitpf_handle,pl_service_enabled->connection);
    }
}

/******************************************************************************
 *
 *  Function Name : CaTableDisableEITPFActual
 *  Description   : CDisable the acquisition of he PF table
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void CaTableDisableEITPFActual(void* payload)
{
    CA_PL_SERVICE_DISABLED *pl_service_disabled = payload;
    HANDLE curr_eitpf_hdl = NULL;
    CA_STREAM_OPERATION x_operation = STREAM_OP_INVALID;

    x_operation = GetXconnOperation(pl_service_disabled->connection);

#if CORE >= 40
    if(((ULONG)(pl_service_disabled->connection)) != STARTUP_XCONNECTION)
#endif /* NEVER */
    {
        curr_eitpf_hdl = GetEitPfHandle(pl_service_disabled->connection);
        if(curr_eitpf_hdl != NULL)
        {
            CORE_DisableSISubTable(curr_eitpf_hdl);
            ClearEitPfHandle(pl_service_disabled->connection);
        }

#ifdef VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF
        if((x_operation != STREAM_OP_RECORD)  && (x_operation != STREAM_OP_LIVE_STREAMING_TO_VERTICAL_DEVICE))
        {
            f_current_eitpf_event.service_id            = 0;
            f_current_eitpf_event.transport_stream_id   = 0;
            f_current_eitpf_event.original_network_id   = 0;
            f_current_eitpf_event.event_id              = 0;
        }
#endif /* VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF */
    }
}

/******************************************************************************
 *
 *  Function Name : CaTablePFTableAcquired
 *  Description   : Called from Core GCA when a new PF table aquired
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/

GCA_STATUS CaTablePFTableAcquired(TAG eitpf_handle)
{
  GCA_STATUS status = GCA_UNSPECIFIED;
  UBYTE hdl_idx;

  for(hdl_idx=0;hdl_idx<MAX_EIT_PF_EVENTS;hdl_idx++)
  {
  	if(HANDLE_CMP(f_eitpf_handle[hdl_idx].eitpf_handle, eitpf_handle) == 0)
  	{
	  	/* the handle checks out, so update status byte reported in eitpf_handle */
		f_eitpf_handle[hdl_idx].eitpf_handle = eitpf_handle;

		#ifdef ENABLE_LP64_SUPPORT
	  	if(
	        ((((uintptr_t)f_eitpf_handle[hdl_idx].eitpf_handle)&(SUB_TABLE_AVAILABLE))!= 0)
#ifdef VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF
	        ||((((uintptr_t)f_eitpf_handle[hdl_idx].eitpf_handle)&(SUB_TABLE_ERROR))!= 0)
#endif /* VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF */
	    	)
	    	#else
		if(
	        ((((int)f_eitpf_handle[hdl_idx].eitpf_handle)&(SUB_TABLE_AVAILABLE))!= 0)
#ifdef VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF
	        ||((((int)f_eitpf_handle[hdl_idx].eitpf_handle)&(SUB_TABLE_ERROR))!= 0)
#endif /* VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF */
	    	)
	    	#endif
		{
	      	status = GCA_OK;
			break;
		}
  	}
  }
  return (status);
}

/******************************************************************************
 *
 *  Function Name : CheckNewPfAcquired
 *  Description   : checks if new PF has been aquired by calculating
 *                  time to the next event start
 *
 *  Parameters    :      none
 *
 *  Changes       :
 *  Returns       :  GCA_OK if new PF has been aquired, GCA_UNSPECIFIED if not
 *
 *****************************************************************************/

GCA_STATUS  CheckNewPfAcquired (HANDLE current_eitpf_hdl)
{
    struct tm current_time_tm;
    ULONG current_time_mutc;
    ULONG event_start_mutc;
    ULONG current_time_sec;
    ULONG event_start_sec;
    USHORT current_time_mjd;
    USHORT event_start_mjd;
    LONG next_event_start;
    UBYTE *pft;
    USHORT event_id;
    GCA_STATUS status = GCA_UNSPECIFIED;

    pft = CORE_LockSISubTable(current_eitpf_hdl);

    if(pft != NULL)
    {
        event_id = GetUShortFromBigEndienDesc(&pft[14]);

        /* if event id is 0xFFFF (PseudoPF dummy event) return status as OK */
        if(event_id == 0xFFFF)
        {
            status = GCA_OK;
        }
        else
        {
            pft = CORE_NextSISubTableSection(current_eitpf_hdl);
            if(pft != NULL)
            {
                event_start_mjd = GetUShortFromBigEndienDesc(&pft[16]);
                event_start_mutc = BcdTimeToSec(GetValueFromBigEndienDesc(&pft[18], 3));
                event_start_sec = event_start_mutc + (event_start_mjd - MJD_01JAN1970) * SECONDS_PER_DAY;

                if (CORE_GetCurrentTime(&current_time_tm) == OK)
                {
                   current_time_mutc = (current_time_tm.tm_hour * 3600 +
                                        current_time_tm.tm_min * 60 +
                                        current_time_tm.tm_sec);
                   CasmYMDToMjd ( &current_time_mjd, current_time_tm.tm_year, current_time_tm.tm_mon,
                                     current_time_tm.tm_mday ) ;
                   current_time_sec = current_time_mutc    + (current_time_mjd - MJD_01JAN1970) * SECONDS_PER_DAY;

#ifdef CA_DEBUG
                   CaInfo("NEXT starts %d s", event_start_sec - current_time_sec);
#endif
                    next_event_start = event_start_sec - current_time_sec;
                    if(next_event_start > EVENT_SEC_TO_START)
                    {
                        status = GCA_OK;  /* > EVENT_SEC_TO_START sec to next event start - PF is updated */
                    }
                }
                else
                {
                    status = GCA_OK; /* if did not get current time - still return GCA_OK */
                }
            }
        }
        CORE_UnlockSISubTable(current_eitpf_hdl);
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : CasmYMDToMjd
 *  Description   : Converts year, month, day to number of days since 1900/01
 *                  till the current day
 *
 *  Parameters    :      year, month, day
 *
 *  Changes       :
 *  Returns       : pointer to local_mjd
 *****************************************************************************/
void CasmYMDToMjd ( USHORT *local_mjd, USHORT year, UBYTE month, UBYTE day )
{
    UBYTE L;

    if( 0 == month || 1 == month )
    {
        L = 1;
    }
    else
    {
        L = 0;
    }

    *local_mjd =  14956 + day;
    *local_mjd +=(USHORT) ( ((year - L) * 36525 ) / 100 );
    *local_mjd +=(USHORT) ( ((month + 2 + (L * 12)) * 306001 ) / 10000 ) ;

}

/******************************************************************************
 *
 *  Function Name : BcdTimeToSec
 *  Description   : Converts time in BCD format to binary
 *
 *
 *  Parameters    :      time in BCD format, i.e. 124500 as 12h45min00sec
 *
 *  Changes       :
 *  Returns       :   time in binary format
 *****************************************************************************/

ULONG BcdTimeToSec(ULONG bcd)
{
    ULONG binary_time;

    binary_time = (bcd & BCD_MASK);
    bcd >>= BCD_SHIFT;
    binary_time += ((bcd & BCD_MASK) * BCD_TENS_SEC);
    bcd >>= BCD_SHIFT;
    binary_time += ((bcd & BCD_MASK) * BCD_MIN);
    bcd >>= BCD_SHIFT;
    binary_time += ((bcd & BCD_MASK) * BCD_TENS_MIN);
    bcd >>= BCD_SHIFT;
    binary_time += ((bcd & BCD_MASK) * BCD_HOURS);
    bcd >>= BCD_SHIFT;
    binary_time += ((bcd & BCD_MASK) * BCD_TENS_HOURS);
    return (binary_time);
}


/******************************************************************************
 *
 *  Function Name : CaTableGetDvbEventRef
 *  Description   : Called to gat the DVB event ref
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
GCA_STATUS CaTableGetDvbEventRef(DVB_EVENT_REF *event_ref, TAG connection)
{
    GCA_STATUS status = GCA_UNSPECIFIED;
    UBYTE *pft;
    HANDLE curr_eitpf_handle = NULL;
    CA_STREAM_OPERATION x_operation = STREAM_OP_INVALID;

    x_operation = GetXconnOperation(connection);

    curr_eitpf_handle = GetEitPfHandle(connection);

    if(curr_eitpf_handle != NULL)
    {
    /*If the table tag has bit 1 set then it is in section memory*/
    /* CQ:863468*/
#ifdef ENABLE_LP64_SUPPORT
    if((((uintptr_t)curr_eitpf_handle)&(SUB_TABLE_AVAILABLE)) != 0)
#else
    if((((int)curr_eitpf_handle)&(SUB_TABLE_AVAILABLE)) != 0)
#endif
    {
        /*Get pointer to the PFT table*/
        pft = CORE_LockSISubTable(curr_eitpf_handle);

        if(pft != NULL)
        {
            event_ref->service_id = GetUShortFromBigEndienDesc(&pft[3]);           /*Bytes 3-4 service_id*/
            event_ref->transport_stream_id = GetUShortFromBigEndienDesc(&pft[8]);  /*Bytes 8-9 transport stream ID*/
            event_ref->original_network_id = GetUShortFromBigEndienDesc(&pft[10]); /*Bytes 10-11 network ID*/
            event_ref->event_id = GetUShortFromBigEndienDesc(&pft[14]);            /*Bytes 14-15 present event ID*/

            CORE_UnlockSISubTable(curr_eitpf_handle);
            status = GCA_OK;
        }
        else
        {
            CaAssert(CA_TABLE_LOCK_PF_ERROR);
        }
    }
#ifdef VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF
#ifdef ENABLE_LP64_SUPPORT
        else if ((((uintptr_t)curr_eitpf_handle)&(SUB_TABLE_ERROR)) != 0)
#else
        else if ((((int)curr_eitpf_handle)&(SUB_TABLE_ERROR)) != 0)
#endif
    {
        if((x_operation != STREAM_OP_RECORD) && (x_operation != STREAM_OP_LIVE_STREAMING_TO_VERTICAL_DEVICE))
        {
            event_ref->service_id           = f_current_eitpf_event.service_id;
            event_ref->transport_stream_id  = f_current_eitpf_event.transport_stream_id;
            event_ref->original_network_id  = f_current_eitpf_event.original_network_id;
            event_ref->event_id             = 0xFFFF;
            status = GCA_NOT_AVAILABLE;
        }
    }
#endif /* VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF */
    /*No longer considered error!*/
    /*else
    {

        CaAssert(CA_TABLE_NO_PF_TABLE_ERROR);
    }*/
    }

    return (status);
}



/******************************************************************************
 *
 *  Function Name : CaTableKillFecmTimer
 *  Description   : Kills the FECM Timer and invalidates the Handle
 *
 *  Parameters    : indx - indx in f_fecm
 *
 *  Changes       : none
 *  Returns       : void
 *
 *
 *****************************************************************************/
void CaTableKillFecmTimer(UBYTE indx)
{
    /*CQ:1270863*/
    if((indx != INVALID_INDEX) && (f_fecm[indx].alarm_handle != (HANDLE)INVALID_ALARM_HANDLE))
    {
        CORE_CancelAlarm(f_fecm[indx].alarm_handle);
        f_fecm[indx].alarm_handle = (HANDLE)INVALID_ALARM_HANDLE;
    }
}

/******************************************************************************
 *
 *  Function Name : CaTableStartFecmTimer
 *  Description   : Starts a new FECM Timer and stores the handle returned
 *                  Core in the corresponding indx
 *
 *  Parameters    : indx - indx in f_fecm
 *
 *  Changes       : none
 *  Returns       : none
 *
 *
 *****************************************************************************/
void CaTableStartFecmTimer(UBYTE indx)
{
    /*Set a timer for the FECM acquistion*/
    f_fecm[indx].alarm_handle = CORE_SetAlarm(WAIT_JUPITER_FECM_ACQ, PpvOptionsFecmTimedOut);
}

/******************************************************************************
 *
 *  Function Name : GetRequestTypeFromRequestId
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
GCA_STATUS  GetRequestTypeFromRequestId(USHORT fecm_request_id, REQUEST_TYPE* req_type)
{
    GCA_STATUS status = NOT_OK;
    UBYTE indx;

    /* CQ1716454: Avoid passing on wrong index in case of fecm req id being 0. */
    if(INVALID_FECM_REQUEST_ID != fecm_request_id )
    {
        indx = FindIndexWithRequestID(fecm_request_id);
        if(indx!= INVALID_INDEX)
        {
            *req_type = f_fecm[indx].req_type;
            status=OK;
        }
    }
    else
    {
#ifdef CA_DEBUG
        CaInfo("GetRequestTypeFromRequestId(): ERROR!!!: Received invalid fecm_request_id: %d\n", fecm_request_id);
#endif
    }

    return status;
}
/******************************************************************************
 *
 *  Function Name : FormatPurchaseDataBundle
 *  Description   : Formats the acquired FECM section into a Purchase Bundle
 *                  to be posted to Core
 *
 *  Parameters    : fecm_id - id to search for the FECM section in f_fecm
 *
 *  Changes       : None
 *  Returns       : void
 *
 *
 *****************************************************************************/
void FormatPurchaseDataBundle(USHORT fecm_id)
{
    HANDLE memory_tag_fecm;
    UBYTE *purchase_bundle;
    UBYTE *fecm_ptr;
    UBYTE indx;
    DVB_EVENT_REF event_ref;
    TAG xconn;

    indx = FindIndexWithRequestID(fecm_id);
    if(INVALID_INDEX != indx)
    {
        GetEventRefFromFecmIndex(indx, &event_ref);

        xconn = CaTableGetConnection(indx);

        memory_tag_fecm = CORE_MAlloc(CASM_MAX_PURCHASE_BUNDLE_SIZE);
        if (memory_tag_fecm != NULL)
        {
            /* now try to create and link object */
            purchase_bundle = (UBYTE *)CORE_MLock((const HANDLE)memory_tag_fecm);
            if (purchase_bundle != NULL)
            {
                fecm_ptr = CaTableGetFECM(fecm_id);
                if(fecm_ptr!=NULL)
                {
                    (void)memcpy(purchase_bundle, fecm_ptr, CASM_MAX_PURCHASE_BUNDLE_SIZE);
                    PrepareVerifierToSave( xconn,&event_ref, &purchase_bundle[0]);
                    CORE_MUnlock((const HANDLE)memory_tag_fecm);
                }
                else
                {
                    CORE_MUnlock((const HANDLE)memory_tag_fecm);
                    CORE_MFree((const HANDLE)memory_tag_fecm);
                    memory_tag_fecm = NULL;
                }
            }
            else
            {
                CORE_MFree((const HANDLE)memory_tag_fecm);
                memory_tag_fecm = NULL;
            }
        }

        /*We need to call CORE_PurchaseDataBundle even though if memory_tag_fecm = NULL.
          This is to force Core to request the Purchase bundle again*/

        CORE_PurchaseDataBundle(event_ref.event_id,event_ref.service_id,
                                event_ref.transport_stream_id,event_ref.original_network_id,
                                (void*)memory_tag_fecm,xconn);

        CaTableDisableFecm(indx);
    }
    else
    {
#ifdef CA_DEBUG
        CaInfo("FormatPurchaseDataBundle(): ERROR!!!: Received invalid Index for FECM id: %d\n", fecm_id);
#endif
    }
}

/******************************************************************************
 *
 *  Function Name : FindFecmIndexWithConnection
 *  Description   : Searches for the slot used by the Xconnection (connection)
 *
 *  Parameters    : connection - Xconnection in TAG format
 *
 *  Changes       : none
 *  Returns       : indx for f_fecm
 *
 *
 *****************************************************************************/
UBYTE FindFecmIndexWithConnection(TAG connection)
{
    UBYTE i;
    UBYTE indx = INVALID_INDEX;
    for(i = FIRST_PB_SLOT; i< MAX_FECM_REQUESTS; i++)
    {
        if(connection == f_fecm[i].connection)
        {
            indx = i;
            break;
        }
    }
    return indx;
}

/******************************************************************************
 *
 *  Function Name : FindIndexWithAlarmHandle
 *  Description   : Searches for the f_fecm slot with the given Alarm handle
 *
 *  Parameters    : handle - Alarm handle to search for
 *
 *  Changes       : none
 *  Returns       : indx for f_fecm
 *
 *
 *****************************************************************************/
UBYTE FindIndexWithAlarmHandle(HANDLE handle)
{
    UBYTE indx = INVALID_INDEX;
    UBYTE i;

    for(i=0; i<MAX_FECM_REQUESTS; i++)
    {
        if(f_fecm[i].alarm_handle == handle)
        {
            indx = i;
            break;
        }
    }
    return indx;
}
/******************************************************************************
 *
 *  Function Name : ActionCaGetPurchaseBundle
 *  Description   : Event handler for CA_EV_GET_PURCHASE_BUNDLE. Puts a request
 *                  for FECM from the stream
 *
 *  Parameters    : payload - Payload in CA_PL_GET_PURCHASE_BUNDLE format
 *
 *  Changes       : none
 *  Returns       : void
 *
 *
 *****************************************************************************/
void ActionCaGetPurchaseBundle(void *payload)
{
    CA_PL_GET_PURCHASE_BUNDLE *pl = (CA_PL_GET_PURCHASE_BUNDLE *)payload;
    (void)CaTableEnableFecm(pl->connection, (const DVB_EVENT_REF *)&(pl->event_ref), PURCHASE_BUNDLE);
}


/******************************************************************************
 *
 *  Function Name : CaN3AppHandleOobFecmAcquired
 *  Description   : This function is an event Handler for the event
 *                  CASM_EV_OOB_FECM_ACQUIRED
 *
 *  Parameters    : void *pl    pointer to msg payload
 *
 *****************************************************************************/
void CaN3AppHandleOobFecmAcquired(void *pl)
{
    UBYTE indx = 0;
    GCA_STATUS status;
    USHORT fecm_request_id;
    UBYTE *fecm_data_ptr = NULL;
    CA_FECM_RESULT_OOB *fecm_data = (CA_FECM_RESULT_OOB *)pl;
    REQUEST_TYPE req_type;

    for(; indx < MAX_FECM_REQUESTS; indx++)
    {
        if( (f_fecm[indx].fecm_oob_req_id == fecm_data->req_id) && (fecm_data->fecm_data_tag != NULL) )
        {
            /* FECM obtained from oob, will not be in table/section format */
            f_fecm[indx].section = NULL;

            f_fecm[indx].fecm_oob_res_tag = fecm_data->fecm_data_tag;
            if((CMIMemoryLock(fecm_data->fecm_data_tag, (void **)&fecm_data_ptr)) == OK)
            {
                f_fecm[indx].payload = fecm_data_ptr;
            }

            fecm_request_id = f_fecm[indx].id;

            status = GetRequestTypeFromRequestId(fecm_request_id, &req_type);

             if(status == OK)
             {
                 if(req_type == EVENT_ENQUIRY)
                 {
                    CaTableKillFecmTimer(EVENT_ENQUIRY_SLOT);
                    PpvOptionsFecmAcquired(fecm_request_id);
                 }
                 else if(req_type == PURCHASE_BUNDLE)
                 {
                     CaTableKillFecmTimer(indx);
                     FormatPurchaseDataBundle(fecm_request_id);
                 }
             }
        }
    }
}

/******************************************************************************
 *
 *  Function Name : CaFecmAcquiredOob
 *  Description   : Called upon arrival of FECM OOB
 *
 *  Parameters    : CA_FECM_RESULT_OOB *payload
 *
 *****************************************************************************/
void CaFecmAcquiredOob(CA_FECM_RESULT_OOB *payload)
{
    CA_FECM_RESULT_OOB fecm_paylod;

    fecm_paylod.req_id = payload->req_id;
    fecm_paylod.fecm_data_tag = payload->fecm_data_tag;

    (void)CaOsEventSendToCasm(CASM_EV_OOB_FECM_ACQUIRED, &fecm_paylod, sizeof(fecm_paylod));
}


/******************************************************************************
 *
 *  Function Name : ClearEitPfHandle
 *  Description   : Called to set EIT-PF handle corresponding to the xconnection
 *
 *  Parameters    : HANDLE eitpf_hdl,TAG connection
 *
 *****************************************************************************/
static void ClearEitPfHandle(TAG connection)
{
	UBYTE hdl_idx=0;

	for(hdl_idx=0;hdl_idx<MAX_EIT_PF_EVENTS;hdl_idx++)
	{
		if(f_eitpf_handle[hdl_idx].connection == connection)
		{
			f_eitpf_handle[hdl_idx].eitpf_handle = NULL;
			f_eitpf_handle[hdl_idx].connection = 0;
			break;
	  	}
	}
}

/******************************************************************************
 *
 *  Function Name : SetEitPfHandle
 *  Description   : Called to set EIT-PF handle corresponding to the xconnection
 *
 *  Parameters    : HANDLE eitpf_hdl,TAG connection
 *
 *****************************************************************************/
static void SetEitPfHandle(HANDLE eitpf_hdl,TAG connection)
{
	UBYTE hdl_idx = 0;
	UBYTE free_slot = MAX_EIT_PF_EVENTS;

	for(hdl_idx=0;hdl_idx<MAX_EIT_PF_EVENTS;hdl_idx++)
  	{
		if(f_eitpf_handle[hdl_idx].connection == connection)
		{
			f_eitpf_handle[hdl_idx].eitpf_handle = eitpf_hdl;
			free_slot = MAX_EIT_PF_EVENTS;
			break;
		}
	  	else if(CA_XCONNECTION_INVALID == f_eitpf_handle[hdl_idx].connection)
	  	{
			free_slot = hdl_idx;
	  	}
	}
	if(free_slot != MAX_EIT_PF_EVENTS)
	{
		f_eitpf_handle[free_slot].eitpf_handle = eitpf_hdl;
		f_eitpf_handle[free_slot].connection = connection;
	}
}

/******************************************************************************
 *
 *  Function Name : GetEitPfHandle
 *  Description   : Called to get  EIT-PF handle corresponding to the xconnection
 *
 *  Parameters    : TAG connection
 *  Returns	    : HANDLE eitpf_hdl
 *
 *****************************************************************************/
HANDLE GetEitPfHandle(TAG connection)
{
	UBYTE hdl_idx=0;
	HANDLE eitpf_hdl = NULL;

	for(hdl_idx=0;hdl_idx<MAX_EIT_PF_EVENTS;hdl_idx++)
  	{
	  if(f_eitpf_handle[hdl_idx].connection == connection)
	  {
		eitpf_hdl = f_eitpf_handle[hdl_idx].eitpf_handle;
		break;
	  }
	}
	return eitpf_hdl;
}

/******************************************************************************
 *
 *  Function Name : GetEitPfConnection
 *  Description   : Called to get connection by passing EIT-PF handle corresponding
 *                  to the xconnection
 *
 *  Parameters    : HANDLE eitpf_hdl
 *  Returns       : TAG connection
 *
 *****************************************************************************/
TAG GetEitPfConnection(HANDLE eitpf_handle)
{
    UBYTE hdl_idx=0;
    TAG connection = CA_XCONNECTION_INVALID;

    for(hdl_idx=0;hdl_idx<MAX_EIT_PF_EVENTS;hdl_idx++)
    {
        if((HANDLE_CMP(f_eitpf_handle[hdl_idx].eitpf_handle, eitpf_handle) == 0)
            && (CA_XCONNECTION_INVALID != f_eitpf_handle[hdl_idx].connection))
        {
            connection = f_eitpf_handle[hdl_idx].connection;
            break;
        }
    }
    return connection;
}

