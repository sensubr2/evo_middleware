/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_dp_list.c
 *  \brief LPS event listing.
 *
 *  This module is responsible for legacy zapper event listing in LPS
 *
 *  \see lpsapi_list.h
 *  \see lps_list.h
 *
 *  $$Author: $
 */
/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include "string.h"
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xsignup.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apidld.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"
#include "service_common.h"
#include "system_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "dp_api.h"
#include "dp_db_planner.h"
#include "content_util.h"
#include "pvr_db.h"

#include "lpsapi_common.h"
#include "lpsapi_signup.h"
#include "lpsapi_list.h"
#include "lpsapi_book.h"
#include "lpsapi_init.h"
#include "lpsapi_corestubs.h"
#include "lpsapi_util.h"

#include "lps_list.h"
#include "lps_init.h"
#include "lps_debug.h"
#include "lps_util.h"
#include "lps_dp_xctlgser.h"
#include "lps_signup.h"
#include "lps_dvbeim.h"
#include "lps_service.h"
#include "lps_dp_book.h"
#include "lps_dp_filters.h"
#ifdef FEATURE_FOLDER_SUPPORT
#include "lps_tag.h"
#endif /* FEATURE_FOLDER_SUPPORT */

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/

/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/
static SYSTEM_STATUS createEventList(_in_ XTV_EVENT_FILTER *xtv_evt_filter,
    _out_ XTV_EVENT_LIST *xtv_evt_list);

static STATUS
    UpdateSavedCurrencyFormat(UBYTE *currency_format_slot,
                              CA_PRICE_DISPLAY off_air_currency_format);

/* static function Used to SET the PPV History Info in NVRAM*/
static BOOLEAN
    CompareCurrencyFormats(NVRAM_CURRENCY_FORMAT *nvram_currency_format,
                           CA_PRICE_DISPLAY off_air_currency_format);

SYSTEM_STATUS GetXTVEventList(_in_out_ XTV_EVENT_LIST *xtv_evt_list,
    _in_ XTV_EVENT_FILTER *xtv_evt_filter);

static SYSTEM_STATUS GetXTVEventListSize(_in_ XTV_EVENT_FILTER *xtv_evt_filter,
    _in_out_ ULONG *total_size);

static SYSTEM_STATUS FilterListByXTVLocatorMask(_in_out_ XTV_EVENT_LIST *xtv_evt_list,
                               _in_ XTV_EVENT_FILTER *xtv_evt_filter);

/*******************************************************************************
 *                        Public Function Definition                           *
 ******************************************************************************/

XSTATUS LPS_API_GetEventList(_in_ XTV_EVENT_FILTER *xtv_evt_filter,
    _out_ XTV_EVENT_LIST *xtv_evt_list)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;

    if ((NULL == xtv_evt_filter) || (NULL == xtv_evt_list) || (NULL == xtv_evt_list->xtv_event_id_list))
    {
        return XSTATUS_ERROR;
    }
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPS_API_GetEventList", "Entry"));
    LPS_MUTEX_LOCK;

    sstatus = createEventList(xtv_evt_filter, xtv_evt_list);

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetEventList", "Exit"));
    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}

XSTATUS LPS_API_GetActualEventListSize(_in_ XTV_EVENT_FILTER *xtv_evt_filter, _out_ XULONG *event_list_size)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG total_size = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_GetActualEventListSize", "Entry"));
    LPS_MUTEX_LOCK;

    if((xtv_evt_filter != NULL) && (event_list_size != NULL))
    {
        xtv_evt_filter->xtv_evt_filter_mask &= ~XTV_EVENT_FILTER_NUM_EVENT_MASK;

        if (SYSTEM_STATUS_IS_OK(GetXTVEventListSize(xtv_evt_filter, &total_size)))
        {
            *event_list_size = total_size;
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetActualEventListSize: ",
        "return status = %u, event_list_size = %lu",xstatus,*event_list_size));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_GetActualEventListSize", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_TotalBookedXTVEventInfo(XULONG *total_booked_event)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XTV_EVENT_FILTER xtv_evt_filter = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_TotalBookedXTVEventInfo", "Entry"));
    LPS_MUTEX_LOCK;

    if(total_booked_event != NULL)
    {
        /* Getting only booked events count */
        xtv_evt_filter.xtv_evt_filter_mask = XTV_EVENT_FILTER_XFILTER_MASK;
        xtv_evt_filter.xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_BOOKED;

        xstatus = SYSTEM_STATUS_TO_XSTATUS(GetXTVEventListSize(&xtv_evt_filter, total_booked_event));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_TotalBookedXTVEventInfo", "Exit"));
    return xstatus;
}

/*Check for the validity of program id from NVRAM PPV History structure to xtv*/
XSTATUS LPS_API_IsValidXTVProgramID(_in_ ULONG xtv_program_id)
{
    DBP_CONTENT_ELEMENT filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    XSTATUS ret = XSTATUS_ERROR;
    ULONG count = 0;

    /* Get number of events */
    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
                                (ULONG)xtv_program_id, filter_content_element.num_of_properties);

    filter_content_element.content_property = &ppvr_property[0];

    sstatus = DBP_GetContentCount(&filter_content_element, &count);

    if((sstatus == DP_API_STATUS_OK) && (count))
    {
        /*This will ensure that prodID present in NVRAM is still valid*/
        ret = XSTATUS_OK;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_IsValidXTVProgramID: ",
        "sstatus[%d] count[%u]",sstatus,count));

    return ret;
}

/******************************* STATIC FUNCTION *******************************/

 /* Create XTV Event List */
 static SYSTEM_STATUS createEventList(_in_ XTV_EVENT_FILTER *xtv_evt_filter, _out_ XTV_EVENT_LIST *xtv_evt_list)
 {
     SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

     /* Set sort and filter to retreive */

     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "createEventList: ",
              "Zapper : xtv_evt_filter_mask[%d] ", xtv_evt_filter->xtv_evt_filter_mask));

    sstatus = GetXTVEventList(xtv_evt_list ,xtv_evt_filter);

     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "createEventList: ", "return status = %u", sstatus));

     return sstatus;
 }

/******************************************************************************
 *
 *  Function Name : CompareCurrencyFormats
 *  Description   : Cpmpare the currency format Number to store in NVRAM in PPV History
 *  Changes       :
 *  Returns       : XBOOL
 *
 *****************************************************************************/
static BOOLEAN CompareCurrencyFormats(NVRAM_CURRENCY_FORMAT *nvram_currency_format,
    CA_PRICE_DISPLAY off_air_currency_format)
{
    ULONG   symbol_index;
    BOOLEAN match = TRUE;

    if(   (nvram_currency_format->decimal_places !=  off_air_currency_format.decimal_places) ||
          (nvram_currency_format->thousands_char !=  off_air_currency_format.thousands_char) ||
          (nvram_currency_format->decimal_char   !=  off_air_currency_format.decimal_char) )
    {
        match = FALSE;
    }
    else
    {
        for (symbol_index=0; symbol_index<EPGE_NV_NUM_CURRENCY_FORMAT; symbol_index++)
        {
            if ((nvram_currency_format->pre_symbol[symbol_index] == 0) &&
                (off_air_currency_format.pre_symbol[symbol_index] == 0))
            {
                break;
            }
            else if (nvram_currency_format->pre_symbol[symbol_index] !=
                        off_air_currency_format.pre_symbol[symbol_index])
            {
                match = FALSE;
                break;
            }
        }

        for (symbol_index=0; symbol_index<EPGE_NV_NUM_CURRENCY_FORMAT; symbol_index++)
        {
            if ((nvram_currency_format->post_symbol[symbol_index] == 0) &&
                (off_air_currency_format.post_symbol[symbol_index] == 0))
            {
                break;
            }
            else if (nvram_currency_format->post_symbol[symbol_index] !=
                        off_air_currency_format.post_symbol[symbol_index])
            {
                match = FALSE;
                break;
            }
        }

    }

    return (match);
}

/******************************************************************************
 *
 *  Function Name : UpdateSavedCurrencyFormat
 *  Description   : Update the currency format in the NVRAM from PPV History Info
 *  Changes       :
 *  Returns       : XBOOL
 *
 *****************************************************************************/
static STATUS UpdateSavedCurrencyFormat(UBYTE *currency_format_slot,
    CA_PRICE_DISPLAY off_air_currency_format)
{
    NVRAM_GENERAL_SETTINGS  general_settings        = {0};
    NVRAM_CURRENCY_FORMAT   nvram_currency_format   = {0};
    ULONG                   symbol_index            = 0;
    UBYTE                   slot                    = 0;
    UBYTE                   currency_format         = 0;
    STATUS                  status                  = OK;
    BOOLEAN                 UpdateCurrency          = FALSE;

    status = STORAGE_API_GetGeneralSettings(&general_settings);
    /* To avoid warning */
    currency_format = EPGE_NV_NUM_CURRENCY_FORMAT;
    if(currency_format  != 0)
    {
        slot = (UBYTE)(general_settings.current_currency_format_num % currency_format);
    }

    status |= STORAGE_API_GetCurrencyFormat(&nvram_currency_format, slot);

    if (status == OK || status == NSTATUS_ERROR_EMPTY || status == NSTATUS_ERROR_CSUM)
    {
        if (status == OK && CompareCurrencyFormats(&nvram_currency_format, off_air_currency_format) == FALSE)
        {
            slot++;
            UpdateCurrency = TRUE;
        }
        if (status == NSTATUS_ERROR_EMPTY || status == NSTATUS_ERROR_CSUM)
        {
            UpdateCurrency = TRUE;
        }

        if (UpdateCurrency)
        {
            if( currency_format != 0)
            {
                slot = (UBYTE)(slot % currency_format);
            }

            nvram_currency_format.decimal_places = off_air_currency_format.decimal_places;
            nvram_currency_format.thousands_char = off_air_currency_format.thousands_char;
            nvram_currency_format.decimal_char = off_air_currency_format.decimal_char;

            for (symbol_index=0; symbol_index<NVRAM_MAX_SYMBOL_CHARS; symbol_index++)
            {
                nvram_currency_format.pre_symbol[symbol_index]  = off_air_currency_format.pre_symbol[symbol_index];
                nvram_currency_format.post_symbol[symbol_index] = off_air_currency_format.post_symbol[symbol_index];
            }

            general_settings.current_currency_format_num = slot;
            STORAGE_API_PutGeneralSettings (&general_settings);

            STORAGE_API_PutCurrencyFormat(&nvram_currency_format, slot);
        }
    }

    *currency_format_slot = slot;

    return (status);
}

static SYSTEM_STATUS GetXTVEventListSize(_in_ XTV_EVENT_FILTER *xtv_evt_filter,
    _in_out_ ULONG *total_size)
{
    ULONG num_items_found = 0;
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    UBYTE filter_stmt[LPS_XFILTER_LIST_SQL_STR_LEN] = {0};

    /* To make limit as Maximum entries in SQL query */
    *total_size = XCATALOG_MAX_SIZE;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetXTVEventListSize: ",
             "Mask[0x%X] Filter[%d] Sort[%d] \n",
             xtv_evt_filter->xtv_evt_filter_mask,
             xtv_evt_filter->xtv_evt_filter_xfilter_type,
             xtv_evt_filter->xtv_evt_filter_xsort_type));

    /* 1. Forming the SQL query based on the filters passed by application */
    sstatus = LPS_DP_FILTER_GetSQLQuery(xtv_evt_filter, total_size, filter_stmt);

    if (SYSTEM_STATUS_IS_OK(sstatus))
    {
       sstatus = DBP_GetContentCountByFilter(filter_stmt, &num_items_found);
    }

    *total_size = num_items_found;

    return sstatus;
}

SYSTEM_STATUS GetXTVEventList(_in_out_ XTV_EVENT_LIST *xtv_evt_list,
                               _in_ XTV_EVENT_FILTER *xtv_evt_filter)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP    pvr_prop_id[1] = {EMD_PLANNER_PROP_PROGRAMID};
    DBP_CONTENT_RES_PROP_VALUE *ppvr_result_prop = NULL;
    UBYTE filter_stmt[LPS_XFILTER_LIST_SQL_STR_LEN] = {0};
    ULONG num_items_found = 0;
    USHORT user_list_size = 0;
    USHORT event_index = 0;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetXTVEventList: ",
             "Mask[0x%X] Filter[%d] Sort[%d] \n",
             xtv_evt_filter->xtv_evt_filter_mask,
             xtv_evt_filter->xtv_evt_filter_xfilter_type,
             xtv_evt_filter->xtv_evt_filter_xsort_type));

    /* *To avoid warning */
    num_items_found = xtv_evt_list->xtv_event_id_list_size;
    /* 1. Forming the SQL query based on the filters passed by application */
    sstatus = LPS_DP_FILTER_GetSQLQuery(xtv_evt_filter, &num_items_found, filter_stmt);

    xtv_evt_list->xtv_event_id_list_size = num_items_found;

    user_list_size = xtv_evt_list->xtv_event_id_list_size;
    xtv_evt_list->xtv_event_id_list_size = 0;

    if (SYSTEM_STATUS_IS_OK(sstatus))
    {
        num_items_found = 0;
        sstatus = DBP_GetContentCountByFilter(filter_stmt, &num_items_found);
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetXTVEventList: ",
                 "Filter[%d] Sort[%d], is not yet supported returning empty list!",
                 xtv_evt_filter->xtv_evt_filter_xfilter_type,
                 xtv_evt_filter->xtv_evt_filter_xsort_type));
        /* To return Empty list */
        sstatus = DP_API_STATUS_OK;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "GetXTVEventList: ", "sstatus = [0x%x] num_items_found[%d] user_list_size[%d]",
             sstatus, num_items_found, user_list_size));

    /* This is safe check only, this shouldn't happen as LIMIT in SQL query is user list size,
     * So 'num_items_found' shouldn't exceed for that.
     */
    if (num_items_found > user_list_size)
    {
        num_items_found = user_list_size;
    }

    if (SYSTEM_STATUS_IS_OK(sstatus) && (num_items_found > 0) && (NULL != xtv_evt_list->xtv_event_id_list))
    {
        /* Initialize the request properties */
        content_request.content_req_prop.num_props = sizeof(pvr_prop_id)/sizeof(pvr_prop_id[0]) ;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];

        /* Initialize the filter properties */
        content_request.filter_str = &filter_stmt[0];

        ppvr_result_prop = (DBP_CONTENT_RES_PROP_VALUE *)APIMalloc(num_items_found * sizeof(DBP_CONTENT_RES_PROP_VALUE));

        sstatus = DP_API_STATUS_NOT_OK;

        if (ppvr_result_prop)
        {
            memset(ppvr_result_prop, 0, (num_items_found * sizeof(DBP_CONTENT_RES_PROP_VALUE)));

            /* Initialize the result properties */
            for (event_index = 0; (event_index < num_items_found); event_index++)
            {
                ppvr_result_prop[event_index].integer_value = (ULONG *)&xtv_evt_list->xtv_event_id_list[event_index];
            }

            content_request.num_of_req_results = event_index;
            content_result.content_res_props = &ppvr_result_prop[0];

            sstatus = DBP_GetContent(&content_request, &content_result);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "GetXTVEventList: ", "num_of_results_filled[%d]", content_result.num_of_results_filled));
        }

        if (content_result.num_of_results_filled > 0)
        {
            xtv_evt_list->xtv_event_id_list_size = content_result.num_of_results_filled;
        }

        /* For handling only 'XTV_EVENT_FILTER_XTV_LOCATOR_MASK' */
        if ((SYSTEM_STATUS_IS_OK(sstatus)) &&
            ((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_XTV_LOCATOR_MASK) ==
                    XTV_EVENT_FILTER_XTV_LOCATOR_MASK))
        {
            FilterListByXTVLocatorMask(xtv_evt_list, xtv_evt_filter);
        }
    }

    if (ppvr_result_prop)
        APIFree(ppvr_result_prop);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "GetXTVEventList: ", "xtv_event_id_list_size[%d] \n", xtv_evt_list->xtv_event_id_list_size));

    return sstatus;
}

/* Retaining as it is from legacy needs to be tested */
static SYSTEM_STATUS FilterListByXTVLocatorMask(_in_out_ XTV_EVENT_LIST *xtv_evt_list,
                               _in_ XTV_EVENT_FILTER *xtv_evt_filter)
{
    USHORT event_index = 0;
    USHORT loc_index = 0 ;
    USHORT event_id_list_size = 0;

    SHORT start = 0;
    SHORT end = 0;
    SHORT temp = 0;
    BOOLEAN user_loc_available = FALSE;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "GetXTVEventList: ", "xtv_evt_filter_mask[%d] xtv_evt_filter_list_order[%d] xtv_evt_filter_include_curr_loc[%d]",
        xtv_evt_filter->xtv_evt_filter_mask,
        xtv_evt_filter->xtv_evt_filter_list_order,
        xtv_evt_filter->xtv_evt_filter_include_curr_loc));

    if((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_XTV_LOCATOR_MASK) ==
        XTV_EVENT_FILTER_XTV_LOCATOR_MASK)
    {
        /* Remove as per applicaiton request and order it */
        for (event_index = 0;
            (event_index < xtv_evt_list->xtv_event_id_list_size);
            event_index++)
        {
            if (xtv_evt_list->xtv_event_id_list[event_index] == xtv_evt_filter->xtv_evt_filter_xtv_locator.loc.xtv_prog_id)
            {
                user_loc_available = TRUE;
                loc_index = event_index;
                break;
            }
        }

        if (user_loc_available)
        {
             if (xtv_evt_filter->xtv_evt_filter_list_order == XTV_EVENT_LIST_ORDER_NEXT)
             {
                 if (xtv_evt_filter->xtv_evt_filter_include_curr_loc == FALSE)
                     loc_index++;

                 for (; (event_index < xtv_evt_list->xtv_event_id_list_size);
                        event_index++, event_id_list_size++)
                 {
                    xtv_evt_list->xtv_event_id_list[event_index - loc_index] =
                        xtv_evt_list->xtv_event_id_list[event_index];
                 }

                 xtv_evt_list->xtv_event_id_list_size = event_id_list_size;
             }
             else if (xtv_evt_filter->xtv_evt_filter_list_order == XTV_EVENT_LIST_ORDER_PREVIOUS)
             {
                start = 0;
                end = event_index;

                if (xtv_evt_filter->xtv_evt_filter_include_curr_loc == FALSE)
                    --end;

                for (; (start < end); event_id_list_size += 2, start++, end--)
                {
                    temp = xtv_evt_list->xtv_event_id_list[start];
                    xtv_evt_list->xtv_event_id_list[start] = xtv_evt_list->xtv_event_id_list[end];
                    xtv_evt_list->xtv_event_id_list[end] = temp;
                }

                if (start == end) /* Odd */
                    event_id_list_size++;

                xtv_evt_list->xtv_event_id_list_size = event_id_list_size;
             }
        }
    }

    return DP_API_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name : GetPriceValueFromString
 *  Description   : Get the price value from price string to store in NVRAM
 *  Changes       :
 *  Returns       :
 *
 *****************************************************************************/
STATUS LPSLIST_GetPriceValueFromString(  UBYTE* pubBuffer, ULONG* pulPriceVal,
                                        UBYTE* currencyFormatNumber)
{
    ULONG   ulIndex  = 0;
    USHORT  ulLength = 0;

    CA_PRICE_DISPLAY displayFormat;

    STATUS  status = ERROR;

    status = APICaUserGetPriceDisplayFormat(&displayFormat);
    *pulPriceVal = 0;
    status |= APIStrLen(pubBuffer, &ulLength);

    if( status==OK && ulLength > 0 )
    {
        for( ulIndex = 0; ulIndex < ulLength; ++ulIndex )
        {
            if( displayFormat.decimal_char != *(pubBuffer + ulIndex ) &&
                                        *(pubBuffer +ulIndex) >= '0'   &&
                                        *(pubBuffer +ulIndex) <= '9')
            {
                if( *pulPriceVal != 0 )
                {
                    *pulPriceVal =  *pulPriceVal * 10 +(*(pubBuffer + ulIndex ) - (ULONG) '0');
                }
                else
                {
                    *pulPriceVal +=  ( *(pubBuffer + ulIndex ) - (ULONG) '0' );
                }
            }
        }
    }

    return(UpdateSavedCurrencyFormat(currencyFormatNumber, displayFormat));
}

/* Forms the price string from given price value and currency_format_num */
void LPSLIST_FormStringFromPriceValue(_in_  ULONG  price_value,
                                      _in_  UBYTE  currency_format_number,
                                      _out_ UBYTE* pub_buffer)
{
    NVRAM_CURRENCY_FORMAT currency_format = {0};
    CA_PRICE_DISPLAY    ca_currency_format   = {{0},{0},0,0,0};
    GCA_STATUS          gca_status           = GCA_NOT_SUPPORTED;
    CA_DATA             ca_data              = {0};
    STATUS              status               = ERROR;
    UBYTE   price_str[MAX_SPEND_LIMIT_STR]   = {0};

    if(pub_buffer != NULL)
    {
     status = STORAGE_API_GetCurrencyFormat(&currency_format, currency_format_number);
     if(status == OK)
     {
         memcpy(ca_currency_format.pre_symbol, currency_format.pre_symbol,PRE_SYMBOL_LENGTH);
         memcpy(ca_currency_format.post_symbol, currency_format.post_symbol,POST_SYMBOL_LENGTH);

         ca_currency_format.decimal_char     = currency_format.decimal_char;
         ca_currency_format.decimal_places   = currency_format.decimal_places;
         ca_currency_format.thousands_char   = currency_format.thousands_char;
         ca_data.buffer_length               = MAX_SPEND_LIMIT_STR;
         ca_data.buffer                      = price_str;

         gca_status = APICaFormPriceString(price_value, &ca_currency_format,&ca_data);

         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSLIST_FormStringFromPriceValue: ",
            "APICaFormPriceString gca_status= %x price_str = %s", gca_status,price_str));
     }

     if(gca_status == GCA_OK)
     {
         memcpy(pub_buffer, price_str, ca_data.data_length);
     }
     else
     {
         *pub_buffer = 0;
     }
    }
}

/* Get the number of bookings in DB based on the given PPV Flag..if the ppv flag is FALSE,
   the below function  will get the number of Non-PPV bookings..if ppv flag is TRUE,the below
   function will get the number of PPV bookings */
USHORT LPSLIST_GetNumOfBookingsBasedonPPVFlag(_in_ BOOLEAN param_ppv_flag)
{
    UBYTE filter_stmt[LPS_XFILTER_LIST_SQL_STR_LEN] = {0};
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    ULONG count = 0;
    int32_t query_len = 0;
    ULONG xtv_evt_filter_data = 0 ;//ununsed 

    LPS_DP_FILTER_BookedEventsQueryFormatter(filter_stmt,xtv_evt_filter_data);
    query_len = (int32_t)strlen((const char *)filter_stmt);

    query_len += snprintf((char *)(filter_stmt + query_len), strlen(SQL_AND) + 1, SQL_AND ); // +1 added for updating the space at the end.
    PVRDB_AddInt(filter_stmt, EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV, (LONG)param_ppv_flag, SQL_AND);
    PVRDB_AddInt(filter_stmt, EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE, (LONG)CU_CONTENT_SOURCE_LOCAL, NULL);

    sstatus = DBP_GetContentCountByFilter(filter_stmt, &count);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSLIST_GetNumOfBookingsBasedonPPVFlag: ",
        "LPSXCTLGSER_IsIPPVBooking sstatus[%d] count[%u]",sstatus,count));

    return count;
}

STATUS LPS_API_GetCurrentXTVEventInfo(_in_  LOCATOR *evt_loc,
                                      _out_ BOOLEAN *event_scheduled,
                                      _out_ ULONG   *duration_to_start,
                                      _out_ ULONG   *event_duration)
{

    /* Get start time and duration */
#define GET_SCHEDULER_EVENT_INFO_PROP_NUM   (2)
    SYSTEM_STATUS sstatus                                                    = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_PROPERTY ppvr_res_content[GET_SCHEDULER_EVENT_INFO_PROP_NUM] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT result                                               = INITIALIZE_DBP_CONTENT_ELEMENT;
    LONG   time_diff                                                         = 0;
    ULONG current_time                                                       = 0 ;
    STATUS status                                                            = ERROR;
    ULONG time_to_start                                                      = 0;
    ULONG duration                                                           = 0;

    if (evt_loc != NULL) 
    {
        /*booking type info*/
        result.content_property =  &ppvr_res_content[0];

        ppvr_res_content[0].pvr_property_id = EMD_PLANNER_PROP_DURATION;
        ppvr_res_content[1].pvr_property_id = EMD_PLANNER_PROP_EVENT_START_TIME;
        result.num_of_properties = GET_SCHEDULER_EVENT_INFO_PROP_NUM;

        sstatus = DBP_GetContentProperties(evt_loc->loc.xtv_prog_id, &result);

        if (DP_API_STATUS_OK == sstatus)
        {
            duration = ppvr_res_content[0].property_value.integer_value;
            time_to_start = ppvr_res_content[1].property_value.integer_value;

            duration = (duration/NUMBER_OF_MILLISECONDS_PER_SEC);

            {
                LPS_UTIL_GetCurrentUTCTimeAsLong(&current_time);
                time_diff = time_to_start - current_time;
                if (time_diff < 0)
                {
                    if (current_time > (time_to_start + duration))
                    {
                        duration = 0;
                    }
                    else
                    {
                        duration+= time_diff;
                    }
                    time_diff = 0;
                }

                *duration_to_start = (ULONG) time_diff;
                *event_duration = duration;
            }

        }
    }

    status = (sstatus==DP_API_STATUS_OK)?OK:ERROR;
    LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_GetCurrentXTVEventInfo: ",
                "duration_to_start[%u] duration[%u] return[%d]",
                *duration_to_start, *event_duration, status));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_GetCurrentXTVEventInfo", "Exit"));

    return status;
}
