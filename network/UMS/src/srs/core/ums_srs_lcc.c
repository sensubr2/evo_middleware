/*
 * Copyright (c) NDS Limited 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>

#include "system_common.h"
#include "systemutil_xml.h"
#include "systemutil_xml_private.h"

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_diag.h"
#include "ums_conv.h"
#include "ums_ixml.h"
#include "ustring.h"

#include "ums_mem.h"

#include "ums_srs_st_vars.h"
#include "ums_srs_lcc.h"

/*****************/
/* Local Defines */
/*****************/

/** Booking time tuner conflict added. */
#define LCC_BTIME_TUNER_ADDED      U("BookingTimeTunerConflictAdded")

/** Booking time tuner conflict updated. */
#define LCC_BTIME_TUNER_UPDATED    U("BookingTimeTunerConflictUpdated")

/** Booking time tuner conflict removed. */
#define LCC_BTIME_TUNER_REMOVED    U("BookingTimeTunerConflictRemoved")

/** Imminent tuner conflict added. */
#define LCC_IMM_TUNER_ADDED      U("ImminentTunerConflictAdded")

/** Imminent tuner conflict updated. */
#define LCC_IMM_TUNER_UPDATED    U("ImminentTunerConflictUpdated")

/** Imminent tuner conflict removed. */
#define LCC_IMM_TUNER_REMOVED    U("ImminentTunerConflictRemoved")

/** Imminent disk conflict added. */
#define LCC_IMM_DISK_ADDED      U("ImminentDiskConflictAdded")

/** Imminent disk conflict updated. */
#define LCC_IMM_DISK_UPDATED    U("ImminentDiskConflictUpdated")

/** Imminent disk conflict removed. */
#define LCC_IMM_DISK_REMOVED    U("ImminentDiskConflictRemoved")

/* Attribute name for conflict session ID. */
#define LCC_SESS_ID             U("conflictSessionId")

/* Attribute name for conflict record task ID. */
#define LCC_RT_ID               U("recordTaskId")

/*******************/
/* Local Variables */
/*******************/

/** X_NDS_LastConflictChange document */
static SYSTEMUTIL_XML_Document_t f_lcc_doc = NULL;

/** X_NDS_LastConflictChange state variable name */
static const char *f_lcc_name = "X_NDS_LastConflictChange";

/** true if there has been any change in the state variable */
static bool f_lcc_doc_updated = true;

/*******************/
/* Local Functions */
/*******************/

/** Creates X_NDS_LastConflictChange document.
 *
 * @param[out] doc - X_NDS_LastConflictChange document.
 *
 * @retval #UMS_STATUS_OK - Document created.
 * @retval #UMS_STATUS_FAILED - Generic error.
 */
static SYSTEM_STATUS create_lcc_doc(SYSTEMUTIL_XML_Document_t *doc)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    SYSTEM_STATUS st;
    SYSTEMUTIL_XML_Document_t temp_doc = NULL;

    st = UMS_IXML_CreateDocument(&temp_doc);
    if (SYSTEM_STATUS_IS_OK(st))
    {
        st = UMS_IXML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t)temp_doc,
                                  U("ConflictEvent"), U("xmlns"),
                                  U("urn:schemas-nds-com:av:srs-conflict-ev"),
                                  NULL);

        if (SYSTEM_STATUS_IS_OK(st))
        {
            *doc = temp_doc;
            status = UMS_STATUS_OK;
        }
        else
        {
            SYSTEMUTIL_XML_Document_free(temp_doc);
        }
    }

    return status;
}

/** Get a comma separated list for an array of uint32_t values
 *
 * @param[in] array - Array of values.
 * @param[in] num_ele - Number of elements in the array.
 * @param[out] csv_list - Comma separated list. This must be freed with
 *             UMS_SV_free().
 *
 * @retval UMS_STATUS_OK - Successful in getting CSV list.
 * @retval UMS_STATUS_FAILED - Failed to get CSV list.
 */
static SYSTEM_STATUS get_csv_list_from_array(const uint32_t *array,
                                             uint32_t num_elem,
                                             UMS_String *csv_list)
{
    UMS_String dstr = NULL;
    SYSTEM_STATUS status = UMS_STATUS_OK;
    uint32_t idx = 0u;
    size_t buff_size = 0u;

    for (idx = 0u; (idx < num_elem) && (status == UMS_STATUS_OK); idx++)
    {
        /* Max. uint32_t hex value (includes null terminator) plus 4
         * (1 for comma and 3 for "RT:"). */
        uint8_t new_str[STR_FORMATTED_HEXUINT_STORAGE + 4];
        (void)snprintf((char *)new_str, sizeof(new_str), "RT:%08x,", array[idx]);

        buff_size += ustrlen(new_str);

        if (dstr == NULL)
        {
            /* For the first allocation, add additional space for the null
             * character. Since we use ustrcat, the buffer should contain a null
             * character as its first character.
             */
             buff_size++;
             dstr = UMS_SV_calloc(buff_size, sizeof(uint8_t));
        }
        else
        {
            dstr = UMS_SV_realloc(dstr, buff_size);
        }

        if (dstr != NULL)
        {
            (void)ustrcat(dstr, new_str);
        }
        else
        {
            status = UMS_STATUS_FAILED;
        }
    }

    if (dstr != NULL)
    {
        /* Remove trailing comma. */
        dstr[buff_size - 2u] = (uint8_t)'\0';
        *csv_list = dstr;
    }

    return status;
}

/** Append list of booking ids as a child element of the \p parent with name \p
 * name.
 *
 * @param[in,out] parent - Parent node.
 * @param[in] name - name for child node.
 * @param[in] booking_id_list - List of conflicting booking ids.
 * @param[in] num_ids - Number of elements in \p job_id_list.
 */
static SYSTEM_STATUS add_booking_id_list(SYSTEMUTIL_XML_Node_t parent,
                                         const UMS_String name,
                                         const uint32_t *booking_id_list,
                                         uint32_t num_ids)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    UMS_String csv_list = NULL;

    UMS_DECLARE_FN();

    if (get_csv_list_from_array(booking_id_list, num_ids,
                                &csv_list) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to convert bookings list into CSV list"));
    }
    else
    {
        SYSTEM_STATUS st = UMS_IXML_AppendChildElementAndTextNode(parent, name,
                                                                  csv_list, NULL);
        if (SYSTEM_STATUS_IS_OK(st))
        {
            status = UMS_STATUS_OK;
        }
        else
        {
            UMS_LOG_ERROR(("Failed to append to node %s, status [0x%08x]",
                           name, st));
        }

        if (csv_list != NULL)
        {
            (void)UMS_SV_free(csv_list);
        }
    }

    if (status != UMS_STATUS_OK)
    {
        /* Remove and free parent node from the document. */

        SYSTEMUTIL_XML_Element_t root = UMS_IXML_DocGetFirstElement(f_lcc_doc);

        if (parent != NULL)
        {
            (void)SYSTEMUTIL_XML_Node_removeChild((SYSTEMUTIL_XML_Node_t)root,
                                                  parent, &parent);
        }

        SYSTEMUTIL_XML_Element_free((SYSTEMUTIL_XML_Element_t)parent);
    }

    return status;
}

/** Adds an element to the supplied X_NDS_LastConflictChange document that
 * represents an update to a conflict session.
 *
 * @param[in,out] doc - X_NDS_LastConflictChange document.
 * @param[in] ele_name - element name to add.
 * @param[in] sess_id - conflict session id.
 * @param[in] rt_id - record task id.
 * @param[out] new_ele - pointer to hold new element.
 *
 * @ret_val #UMS_STATUS_OK - Element added.
 * @ret_val #UMS_STATUS_FAILED - Failed to add element.
 */
static SYSTEM_STATUS add_conflict_element(SYSTEMUTIL_XML_Document_t doc,
                                          const UMS_String ele_name,
                                          const UMS_String sess_id,
                                          const UMS_String rt_id,
                                          SYSTEMUTIL_XML_Element_t *new_ele)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    SYSTEM_STATUS status;
    SYSTEMUTIL_XML_Element_t conflict_event_ele;
    SYSTEMUTIL_XML_Element_t new_element_node;

    /* get child <ConflictEvent> element that we're going to append new
     * element on to.
     */
    conflict_event_ele = UMS_IXML_DocGetFirstElement(doc);

    if (conflict_event_ele != NULL)
    {
        status = SYSTEMUTIL_XML_Document_createElement(doc,
                                                       ele_name,
                                                       &new_element_node);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = SYSTEMUTIL_XML_Element_setAttribute(new_element_node,
                                                         LCC_SESS_ID,
                                                         sess_id);

            if (SYSTEM_STATUS_IS_OK(status))
            {
                status = SYSTEMUTIL_XML_Element_setAttribute(new_element_node,
                                                             LCC_RT_ID,
                                                             rt_id);

                if (SYSTEM_STATUS_IS_OK(status))
                {
                    status = SYSTEMUTIL_XML_Node_appendChild(
                                    (SYSTEMUTIL_XML_Node_t)conflict_event_ele,
                                    (SYSTEMUTIL_XML_Node_t)new_element_node);

                    if (SYSTEM_STATUS_IS_OK(status))
                    {
                        ret_status = UMS_STATUS_OK;
                        *new_ele = new_element_node;
                    }
                }
            }

            if (ret_status == UMS_STATUS_FAILED)
            {
                SYSTEMUTIL_XML_Element_free(new_element_node);
            }
        }
    }

    return ret_status;
}

/** Process X_NDS_LastConflictChange state variable modification(add/update/
 * delete notification).
 *
 * @param[in] name - element name.
 * @param[in] sess_id - Conflict session id.
 * @param[in] booking_id - booking id.
 * @param[in] warn_list - array of booking ids from 'warnings' list.
 * @param[in] num_warn - number of elements in \p warn_list array.
 * @param[in] sugg_list - array of booking ids from 'suggestions' list.
 * @param[in] num_sugg - number of elements in \p sugg_list array.
 * @param[in] send_lists - true to send suggestions and warnings list, otherwise
 * false.
 *
 * @retval #UMS_STATUS_OK - successfully added element.
 * @retval #UMS_STATUS_FAILED - failed to add element.
 */
static SYSTEM_STATUS process_lcc_mod(const UMS_String name, uint32_t sess_id,
                                 uint32_t booking_id, const uint32_t *warn_list,
                                 uint32_t num_warn, const uint32_t *sugg_list,
                                 uint32_t num_sugg, bool send_lists)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    uint8_t session_id[STR_FORMATTED_UINT_STORAGE];
    uint8_t rt_id[STR_FORMATTED_HEXUINT_STORAGE + 3]; /* + 3 for 'RT:' */
    SYSTEMUTIL_XML_Element_t new_ele = NULL;

    UMS_DECLARE_FN();

    (void)snprintf((char *)session_id, sizeof(session_id), "%u", sess_id);
    (void)snprintf((char *)rt_id, sizeof(rt_id), "RT:%08x", booking_id);

    if (add_conflict_element(f_lcc_doc, name,
                             session_id, rt_id,
                             &new_ele) == UMS_STATUS_OK)
    {
        if (send_lists == true)
        {

            if (add_booking_id_list((SYSTEMUTIL_XML_Node_t)new_ele, U("warningList"),
                                    warn_list, num_warn) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to add warnings list"));

            }
            else if (add_booking_id_list((SYSTEMUTIL_XML_Node_t)new_ele,
                                         U("suggestionList"), sugg_list,
                                         num_sugg) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to add suggestions list"));
            }
            else
            {
                status = UMS_STATUS_OK;
            }
        }
        else
        {
            status = UMS_STATUS_OK;
        }
    }
    else
    {
        UMS_LOG_ERROR(("add_conflict_element failed"));
    }

    if (status == UMS_STATUS_OK)
    {
        f_lcc_doc_updated = true;
        if (UMS_SRSS_STVAR_stateVarUpdated(f_lcc_name, NULL) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_SRSS_STVAR_stateVarUpdated failed"));
        }
    }

    return status;
}

/** Callback function to retrieve X_NDS_LastConflictChange state variable.
 *
 * @param[in] st_var_priv - private data registered with UMS_SRSS_STVAR_registerStVar().
 * @param[out] buffer - buffer to contain escaped XML for
 * X_NDS_LastConflictChange state variable.
 */
static void get_lcc_value(void *st_var_priv, char **buffer)
{
    UNUSED(st_var_priv);

    if (f_lcc_doc_updated == true)
    {
        /* X_NDS_LastConflictChange is XML doc. This must be escaped before
         * passing to SSM.
         */
        *buffer = (char *)UMS_IXML_DocumentToString(f_lcc_doc);
    }
    else
    {
        *buffer = NULL;
    }
}

/** Callback function to initialise X_NDS_LastConflictChange state variable.
 *
 *  @param[in] st_var_priv - private data registered with UMS_SRSS_STVAR_registerStVar().
 */
static void init_lcc_value(void* st_var_priv)
{
    UMS_DECLARE_FN();

    UNUSED(st_var_priv);

    if (f_lcc_doc != NULL)
    {
        SYSTEMUTIL_XML_Document_free(f_lcc_doc);
        f_lcc_doc = NULL;
    }

    if (create_lcc_doc(&f_lcc_doc) == UMS_STATUS_OK)
    {
        f_lcc_doc_updated = true;
    }
    else
    {
        f_lcc_doc_updated = false;
        UMS_LOG_ERROR(("Failed to create X_NDS_LastConflictChange doc"));
    }

}

/** Free buffer containing escaped XML document for X_NDS_LastConflictChange as
 * #UMS_String.
 *
 *  @param[in] st_var_priv - private data registered with UMS_SRSS_STVAR_registerStVar().
 * @param[in] buffer - buffer containing escaped XML document.
 */
static void free_lcc_value(void *st_var_priv, char *buffer)
{
    UMS_DECLARE_FN();

    UNUSED(st_var_priv);

    if (buffer != NULL)
    {
        UMS_IXML_FreeUMS_String((uint8_t *)buffer);
    }

    (void) SYSTEMUTIL_XML_Document_free(f_lcc_doc);
    f_lcc_doc = NULL;
    f_lcc_doc_updated = false;

    /* create new document for next update */
    if (create_lcc_doc(&f_lcc_doc) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to create X_NDS_LastConflictChange document"));
    }
}

/** Callback for updating X_NDS_LastConflictChange.
 *
 *  @param[in] st_var_priv - private data registered with UMS_SRSS_STVAR_registerStVar().
 *  @param[in] state_update_id - StateUpdateID at time of change.
 *  @param[in] upd_var_priv - private data corresponding to update supplied via
 *             UMS_SRSS_STVAR_stateVarUpdated().
 */
static void update_lcc_value(void *st_var_priv,
                             uint32_t state_update_id,
                             void *upd_var_priv)
{
    UNUSED(st_var_priv);
    UNUSED(upd_var_priv);

    /* There's nothing to do as we don't need to use the StateUpdateID */
}

/**********************/
/* Exported functions */
/**********************/

SYSTEM_STATUS UMS_SRSS_LCC_Init(void)
{
    SYSTEM_STATUS status;

    UMS_DECLARE_FN();

    status = UMS_SRSS_STVAR_registerStVar(f_lcc_name,
                                          NULL,
                                          get_lcc_value,
                                          init_lcc_value,
                                          free_lcc_value,
                                          update_lcc_value);

    if (status != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_SRSS_STVAR_registerStVar failed"));
    }

    return status;
}

SYSTEM_STATUS UMS_SRSS_LCC_Term(void)
{
    if (f_lcc_doc != NULL)
    {
        SYSTEMUTIL_XML_Document_free(f_lcc_doc);
        f_lcc_doc = NULL;
    }

    return UMS_STATUS_OK;
}

SYSTEM_STATUS UMS_SRSS_LCC_TunerCnfChange(enum UMS_BM_LCC_TUNER_ACTION action,
                                          uint32_t sess_id,
                                          uint32_t booking_id)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;
    const UMS_String ele_name;
    UMS_DECLARE_FN();

    switch(action)
    {
        case UMS_BM_LCC_TUNER_BT_ADD:
            ele_name = LCC_BTIME_TUNER_ADDED;
            break;

        case UMS_BM_LCC_TUNER_BT_UPD:
            ele_name = LCC_BTIME_TUNER_UPDATED;
            break;

        case UMS_BM_LCC_TUNER_BT_REM:
            ele_name = LCC_BTIME_TUNER_REMOVED;
            break;

        case UMS_BM_LCC_TUNER_IMM_ADD:
            ele_name = LCC_IMM_TUNER_ADDED;
            break;

        case UMS_BM_LCC_TUNER_IMM_UPD:
            ele_name = LCC_IMM_TUNER_UPDATED;
            break;

        case UMS_BM_LCC_TUNER_IMM_REM:
            ele_name = LCC_IMM_TUNER_REMOVED;
            break;

        default:
            UMS_LOG_ERROR(("Unexpected action %d", action));
            ele_name = NULL;
            ret_status = UMS_STATUS_FAILED;
            break;
    }

    if (ret_status == UMS_STATUS_OK)
    {
        ret_status = process_lcc_mod(ele_name, sess_id, booking_id, NULL,
                                     0u, NULL, 0u, false);
    }

    return ret_status;
}

SYSTEM_STATUS UMS_SRSS_LCC_ImmDiskCnfAdd(uint32_t sess_id,
                                         uint32_t booking_id,
                                         const uint32_t *warn_list,
                                         uint32_t num_warn,
                                         const uint32_t *sugg_list,
                                         uint32_t num_sugg)
{
    return process_lcc_mod(LCC_IMM_DISK_ADDED, sess_id,
                           booking_id, warn_list,
                           num_warn, sugg_list,
                           num_sugg, true);
}

SYSTEM_STATUS UMS_SRSS_LCC_ImmDiskCnfRem(uint32_t sess_id, uint32_t booking_id)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

    status = process_lcc_mod(LCC_IMM_DISK_REMOVED, sess_id,
                             booking_id, NULL,
                             0u, NULL, 0u, false);

    return status;
}

SYSTEM_STATUS UMS_SRSS_LCC_ImmDiskCnfUpdate(uint32_t sess_id,
                                            uint32_t booking_id,
                                            const uint32_t *warn_list,
                                            uint32_t num_warn,
                                            const uint32_t *sugg_list,
                                            uint32_t num_sugg)
{
    return process_lcc_mod(LCC_IMM_DISK_UPDATED, sess_id,
                           booking_id, warn_list, num_warn,
                           sugg_list, num_sugg, true);
}
