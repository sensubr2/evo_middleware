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
 *
 * File :        mock_cat.c
 * Description : This file contains a mock implementation of a UMS client's
 *               Catalogue module.
 *
 */

#include <string.h>

#include "ixml.h"
#include "convert_utils.h"
#include "xml_utils.h"
#include "ums_test.h"
#include "ums_cat.h"
#include "mock_cat.h"
#include "ustring.h"

#define MAX_NUM_ALLOC_RESOURCES 100

/* Maps to UMS_CAT_LIST_HANDLE. There are two types of mock CAT list.
 *
 * Bookings and signups lists which are used when performing an SRS browse. Their
 * contents depend on what's defined in the catalogue XML test file and so do not
 * dynamically change. These lists are created when the catalogue is loaded into
 * the mock and destroyed when the mock is terminated. Therefore UMS_CAT_FreeList()
 * has no effect on these lists. doc is set to NULL in this case.
 *
 * The second type of list is used by the SRS Last Change interfaces to inform
 * UMS of changes to booking and signups. These lists are dynamically created
 * by the test suites and are freed by UMS_CAT_FreeList(). doc contains the
 * document that was created in order to extract the node_list for the list.
 */
struct mock_cat_list
{
    bool is_last_change_list;
    IXML_Document *doc;
    IXML_NodeList *node_list;
    uint32_t node_list_len;
};

/* Maps a day string to the corresponding BM bitmap value */
struct day_map
{
    const char *day_str;
    uint8_t bm_day;
};

/* Dynamically allocated resource types */
enum alloc_type
{
    BOOKING_INFO,
    SIGNUP_INFO,
    LIST,
    BOOKINGS_IN_SIGNUP
};

/* Dynamically allocated CAT resource and type */
struct cat_resource
{
    enum alloc_type alloc_type;
    void *resource;
};

/* Structure to store the update schedule params */
struct update_sch_params
{
    struct UMS_CAT_RecSchID sch_id;
    struct UMS_CAT_Sch_Update *upd_list;
    uint32_t upd_list_size;
};

/* Catalogue database document */
static IXML_Document *f_cat_db_doc = NULL;

/* List of all bookings from Catalogue database document */
static IXML_NodeList *f_all_bookings_list = NULL;
static uint32_t f_all_bookings_list_len = 0;

/* List of bookings that are not part of a signup */
static IXML_Document *f_bookings_only_doc = NULL;
static IXML_NodeList *f_bookings_only_list = NULL;
static uint32_t f_bookings_only_list_len = 0;

/* List of signups from Catalogue database document */
static IXML_NodeList *f_signups_list = NULL;
static uint32_t f_signups_list_len = 0;

/* Callback return statuses that can be set by a test case */
static struct cat_cbs_ret_status f_cbs_ret_status;

/* The list access functions such as UMS_CAT_GetBookingId will return a failure
 * status if the list index passed in is equal to this value. This is so that
 * callback failure can be tested for particular list entries. */
static uint32_t f_list_fail_index = NO_LIST_INDEX_FAILURE;

/* List of allocated resources held by UMS and to be freed */
struct cat_resource f_alloc_resources[MAX_NUM_ALLOC_RESOURCES];

/* List of updatable SRS properties */
enum ums_srs_property f_updatable_props[] = {UMS_PROP_SRS_DES_QUALITY,
                                             UMS_PROP_SRS_RECURRENCE,
                                             UMS_PROP_SRS_BOOKING_SAVE_OPTION,
                                             UMS_PROP_SRS_REC_DST_PREF};

/* Boolean to return zero SRS properties as updatable */
bool f_zero_updatable_props = false;

/* Expected update schedule callback params */
static struct update_sch_params f_exp_update_sch_params;

/* Expected callback upnp error code */
static uint32_t f_exp_upnp_error_code = 0u;

/* Local functions */

/* Creates a CAT list handle */
static UMS_CAT_LIST_HANDLE create_list_handle(bool is_last_change_list,
                                              IXML_Document *doc,
                                              IXML_NodeList *node_list)
{
    struct mock_cat_list *mock_list;
    UMS_CAT_LIST_HANDLE list_handle = UMS_CAT_NULL_LIST_HANDLE;

    mock_list = malloc(sizeof(*mock_list));

    if (mock_list != NULL)
    {
        mock_list->is_last_change_list = is_last_change_list;
        mock_list->doc = doc;
        mock_list->node_list = node_list;
        mock_list->node_list_len = ixmlNodeList_length(node_list);
        list_handle = (UMS_CAT_LIST_HANDLE)mock_list;
    }
    else
    {
        DBG(("create_list_handle - malloc failed"));
    }

    return list_handle;
}

/* Destroys a CAT list handle */
static void destroy_list_handle(UMS_CAT_LIST_HANDLE list)
{
    free((void *)list);
}

/* Checks whether it is a valid list i.e. it has previously been allocated */
static bool is_valid_list(UMS_CAT_LIST_HANDLE list)
{
    uint32_t idx;
    bool valid_list = false;
    struct mock_cat_list *mock_list = (struct mock_cat_list *)list;

    if (mock_list != NULL)
    {
        for (idx = 0u; idx < MAX_NUM_ALLOC_RESOURCES; idx++)
        {
            if ((f_alloc_resources[idx].alloc_type == LIST) &&
                (f_alloc_resources[idx].resource == mock_list))
            {
                valid_list = true;
                break;
            }
        }
    }

    return valid_list;
}

/* Records resource allocated by the CAT mock and held by UMS */
static void alloc_resource(enum alloc_type alloc_type, void *resource)
{
    uint32_t idx;
    bool result = false;

    for (idx = 0u; idx < MAX_NUM_ALLOC_RESOURCES; idx++)
    {
        if (f_alloc_resources[idx].resource == NULL)
        {
            f_alloc_resources[idx].alloc_type = alloc_type;
            f_alloc_resources[idx].resource = resource;
            result = true;
            break;
        }
    }

    if (result == false)
    {
        CU_FAIL("add_resource failed");
    }
}

/* Removes resource freed by UMS from allocated list */
static void free_resource(enum alloc_type alloc_type, void *resource)
{
    uint32_t idx;
    bool res_found = false;

    if (resource == NULL)
    {
        CU_FAIL("Trying to free NULL");
    }
    else
    {
        for (idx = 0u; idx < MAX_NUM_ALLOC_RESOURCES; idx++)
        {
            if (f_alloc_resources[idx].resource == resource)
            {
                if (f_alloc_resources[idx].alloc_type == alloc_type)
                {
                    f_alloc_resources[idx].resource = NULL;
                }
                else
                {
                    CU_FAIL("Resource freed with incorrect API");
                }
                res_found = true;
                break;
            }
        }

        if (res_found == false)
        {
            CU_FAIL("Unexpected free");
        }
    }
}

/* Get named child element */
static IXML_Node *get_child_ele(IXML_Node *parent, const DOMString ele_name)
{
    IXML_NodeList *list;
    IXML_Node *child_ele = NULL;

    list = ixmlElement_getElementsByTagName((IXML_Element *)parent, ele_name);

    if (list != NULL)
    {
        if (ixmlNodeList_length(list) == 1u)
        {
            child_ele = ixmlNodeList_item(list, 0u);
            ixmlNodeList_free(list);
        }
    }

    return child_ele;
}

/* Get named child element's value */
static const DOMString get_child_ele_value(IXML_Node *parent, const DOMString ele_name)
{
    IXML_Node *child_ele;
    const DOMString value = NULL;

    child_ele = get_child_ele(parent, ele_name);

    if (child_ele != NULL)
    {
        IXML_Node *text_node = ixmlNode_getFirstChild(child_ele);

        if (text_node != NULL)
        {
            if (ixmlNode_getNodeType(text_node) == eTEXT_NODE)
            {
                value = ixmlNode_getNodeValue(text_node);
            }
        }
    }

    return value;
}

/* Parses a booking state string and returns equivalent UMS_CAT_State enum */
static enum UMS_CAT_State parse_booking_state(const DOMString value)
{
    /* indexed by UMS_CAT_State */
    static const char *states_str[] =
    {
        NULL,
        "IDLE_READY",
        "IDLE_ATRISK",
        "ACT_TRANS_FROMST",
        "ACT_TRANS_RESTRT",
        "ACT_REC_FROMST_OK",
        "ACT_REC_FROMST_ATRSK",
        "ACT_REC_RESTRT_OK",
        "ACT_REC_RESTRT_ATRSK",
        "ACT_NOTRECORDING",
        "DONE_FULL",
        "DONE_PARTIAL",
        "DONE_EMPTY"
    };

    enum UMS_CAT_State state;

    for (state = UMS_CAT_ST_IDLE_READY; state < UMS_CAT_ST_LASTVALUE; state++)
    {
        if (strcmp(states_str[state], (char *)value) == 0)
        {
            break;
        }
    }

    if (state == UMS_CAT_ST_LASTVALUE)
    {
        DBG(("Unrecognised booking state %s\n", value));
        state = UMS_CAT_ST_UNDEF;
    }

     return state;
}

/* Parses a booking state string and returns equivalent UMS_CAT_State enum */
static enum UMS_CAT_SRS_ScheduleState parse_schedule_state(const DOMString value)
{
    enum UMS_CAT_SRS_ScheduleState state;

    if (strcmp((char *)value, "OPERATIONAL") == 0)
    {
        state = UMS_CAT_SRS_SCH_STATE_OPER;
    }
    else if (strcmp((char *)value, "COMPLETED") == 0)
    {
        state = UMS_CAT_SRS_SCH_STATE_COMP;
    }
    else if (strcmp((char *)value, "ERROR") == 0)
    {
        state = UMS_CAT_SRS_SCH_STATE_ERROR;
    }
    else
    {
        state = UMS_CAT_SRS_SCH_STATE_UNDEF;
    }

    return state;
}

/* Parses the SRS low level state node and returns equivalent bit map */
static uint32_t parse_low_level_state(IXML_Node *low_level_state_node)
{
    /* indexed by UMS_CAT_LST_ values (0-7) */
    static const char *state_names[] =
    {
        "last_bits_rec",
        "first_bits_rec",
        "end_date_time_met",
        "start_date_time_met",
        "fatal_error",
        "some_bits_missing",
        "some_bits_rec",
        "recording"
    };

    uint32_t low_level_state = 0u;

    IXML_NodeList *states_list = ixmlNode_getChildNodes(low_level_state_node);

    /* if no low level states have been defined then they default to all off (0) */
    if (states_list != NULL)
    {
        uint32_t num_list_entries = ixmlNodeList_length(states_list);
        uint32_t idx;

        for (idx = 0u; idx < num_list_entries; idx++)
        {
            IXML_Node *state_node = ixmlNodeList_item(states_list, idx);

            if (state_node != NULL)
            {
                const DOMString state_name = ixmlNode_getNodeName(state_node);

                if (state_name != NULL)
                {
                    uint32_t state;
                    bool state_name_found = false;
                    const DOMString state_value_str;

                    for (state = 0u; state <= UMS_CAT_LST_RECORDING; state++)
                    {
                        if (strcmp(state_name, state_names[state]) == 0)
                        {
                            state_name_found = true;
                            break;
                        }
                    }

                    if (state_name_found)
                    {
                        state_value_str = get_child_ele_value(low_level_state_node,
                                                              state_name);

                        if (strcmp(state_value_str, "on") == 0)
                        {
                            low_level_state |= UMS_CAT_SET_LST(state, UMS_CAT_LST_NB_ON);
                        }
                        else if (strcmp(state_value_str, "off") == 0)
                        {
                            low_level_state |= UMS_CAT_SET_LST(state, UMS_CAT_LST_NB_OFF);
                        }
                        else if (strcmp(state_value_str, "any") == 0)
                        {
                            low_level_state |= UMS_CAT_SET_LST(state, UMS_CAT_LST_NB_ANY);
                        }
                        else
                        {
                            DBG(("Unrecognised state value %s=%s\n",
                                 state_name, state_value_str));
                        }

                    }

                }
            }

        }
    }

    return low_level_state;
}

/* Parses a srs class string and returns equivalent UMS_CAT_SRS_Class enum */
static enum UMS_CAT_SRS_Class parse_srs_class(const DOMString value)
{
    /* indexed by UMS_CAT_SRS_Class */
    static const char *classes_str[] =
    {
        NULL,
        "CDSEPG",
        "CDSNONEPG",
        "CONTENTID",
        "PROGRAMCODE",
    };

    enum UMS_CAT_SRS_Class srs_class;

    for (srs_class = UMS_CAT_SRS_CLASS_CDSEPG; srs_class < UMS_CAT_SRS_CLASS_LASTVALUE; srs_class++)
    {
        if (strcmp(classes_str[srs_class], (char *)value) == 0)
        {
            break;
        }
    }

    if (srs_class == UMS_CAT_SRS_CLASS_LASTVALUE)
    {
        DBG(("Unrecognised srs class %s\n", value));
        srs_class = UMS_CAT_SRS_CLASS_UNDEF;
    }

     return srs_class;
}

/* Parses a task error string and returns equivalent UMS_CAT_TASK_ERR enum */
static enum UMS_CAT_TASK_ERR parse_task_error(const DOMString value)
{
    /* indexed by UMS_CAT_TASK_ERR */
    static const char *task_err_str[] =
    {
        NULL,
        "CONFLICT_TUNER",
        "CONFLICT_DISK_QUOTA",
        "CONFLICT_RB_DISK_QUOTA",
        "PPV",
    };

    enum UMS_CAT_TASK_ERR task_err = UMS_CAT_TASK_ERR_UNDEF;

    /* task_error may not be present */
    if (value != NULL)
    {
        for (task_err = UMS_CAT_TASK_ERR_CNF_TUNER;
             task_err < UMS_CAT_TASK_ERR_LASTVALUE;
             task_err++)
        {
            if (strcmp(task_err_str[task_err], (char *)value) == 0)
            {
                break;
            }
        }

        if (task_err == UMS_CAT_TASK_ERR_LASTVALUE)
        {
            DBG(("Unrecognised task_error %s\n", value));
        }
    }

     return task_err;
}

/* finds the child node with the matching id */
static IXML_Node *get_matching_child(uint32_t id,
                                     IXML_NodeList *list,
                                     uint32_t list_len)
{
    uint32_t idx;
    IXML_Node *matching_node = NULL;
    char id_str[STR_FORMATTED_UINT_STORAGE];

    (void)snprintf(id_str, sizeof(id_str), "%u", id);

    for (idx = 0u; idx < list_len; idx++)
    {
        IXML_Node *node = ixmlNodeList_item(list, idx);

        if (node != NULL)
        {
            const DOMString id_attr = ixmlElement_getAttribute((IXML_Element *)node, "id");

            if (strcmp((char *)id_attr, id_str) == 0)
            {
                matching_node = node;
                break;
            }
        }
    }

    return matching_node;
}

/* Extracts booking info from a Catalogue booking node */
static SYSTEM_STATUS read_booking_info(IXML_Node *node,
                                       struct UMS_CAT_Booking_Info *booking)
{
    IXML_Node *low_level_state;
    SYSTEM_STATUS ret_status = UMS_CAT_STATUS_OK;
    const DOMString value;
    uint32_t is_hd;
    uint32_t signup_id;

    value = get_child_ele_value(node, "srs_class");
    booking->srs_class = parse_srs_class(value);

    value = get_child_ele_value(node, "title");
    booking->title = (UMS_String)value;

    value = get_child_ele_value(node, "channel");
    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Create((uint8_t *)value, &booking->channel)))
    {
        booking->channel = SYSTEMLOCATOR_NULL_HANDLE;
        ret_status = UMS_CAT_STATUS_FAILED;
        DBG(("channel - SYSTEMLOCATOR_Create failed\n"));
    }

    value = get_child_ele_value(node, "time");
    UMSTest_parseUtcTime((char *)value, &booking->time);

    value = get_child_ele_value(node, "duration");
    if (sscanf((const char *)value, "%u", &booking->duration) != 1)
    {
        booking->duration = 0u;
        ret_status = UMS_CAT_STATUS_FAILED;
        DBG(("Parse of duration failed\n"));
    }

    value = get_child_ele_value(node, "recording_storage_unit");
    booking->recording_storage_unit = (UMS_String)value;

    value = get_child_ele_value(node, "recording_media_type");
    booking->recording_media_type = (UMS_String)value;

    value = get_child_ele_value(node, "desired_rec_quality");
    booking->desired_rec_quality = (UMS_String)value;

    value = get_child_ele_value(node, "booking_state");
    booking->booking_state.state = parse_booking_state(value);

    value = get_child_ele_value(node, "task_error");
    booking->booking_state.task_err = parse_task_error(value);

    low_level_state = get_child_ele(node, "low_level_state");

    if (low_level_state != NULL)
    {
        booking->booking_state.low_level_state_bit_arr = parse_low_level_state(low_level_state);
    }
    else
    {
        DBG(("low_level_state missing\n"));
        booking->booking_state.low_level_state_bit_arr = 0u;
    }

    value = get_child_ele_value(node, "signup_id");
    if (sscanf((const char *)value, "%u", &signup_id) != 1)
    {
        signup_id = UMS_CAT_UNDEFINED_SIGNUP_ID;
        ret_status = UMS_CAT_STATUS_FAILED;
        DBG(("Parse of signup_id failed\n"));
    }

    value = get_child_ele_value(node, "is_hd");
    if (sscanf((const char *)value, "%u", &is_hd) != 1)
    {
        booking->is_hd = false;
        ret_status = UMS_CAT_STATUS_FAILED;
        DBG(("Parse of is_hd failed\n"));
    }
    else
    {
        if (is_hd > 1u)
        {
            booking->is_hd = false;
            ret_status = UMS_CAT_STATUS_FAILED;
            DBG(("Parse of is_hd failed - expecting 0 or 1\n"));
        }
        else
        {
            booking->is_hd = is_hd;
        }
    }

    if (booking->srs_class == UMS_CAT_SRS_CLASS_CDSNONEPG)
    {
        booking->u.cds_non_epg.signup_id = signup_id;

        value = get_child_ele_value(node, "rbuff_loc");
        if (value == NULL)
        {
            booking->u.cds_non_epg.review_buff_loc = SYSTEMLOCATOR_NULL_HANDLE;
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Create((uint8_t *)value,
                                                           &booking->u.cds_non_epg.review_buff_loc)))
            {
                booking->u.cds_non_epg.review_buff_loc = SYSTEMLOCATOR_NULL_HANDLE;
                ret_status = UMS_CAT_STATUS_FAILED;
                DBG(("review_buff_loc - SYSTEMLOCATOR_Create failed\n"));
            }
        }
    }
    else if (booking->srs_class == UMS_CAT_SRS_CLASS_CDSEPG)
    {
        value = get_child_ele_value(node, "event");
        if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Create((uint8_t *)value,
                                                       &booking->u.cds_epg.event)))
        {
            booking->u.cds_epg.event = SYSTEMLOCATOR_NULL_HANDLE;
            ret_status = UMS_CAT_STATUS_FAILED;
            DBG(("event - SYSTEMLOCATOR_Create failed\n"));
        }
    }
    else if (booking->srs_class == UMS_CAT_SRS_CLASS_PROGRAMCODE)
    {
        booking->u.program_code.signup_id = signup_id;
        value = get_child_ele_value(node, "program_code");
        booking->u.program_code.code = (UMS_String)value;
    }
    else if (booking->srs_class == UMS_CAT_SRS_CLASS_CONTENTID)
    {
        booking->u.content_id.signup_id = signup_id;
        booking->u.content_id.id = 0u;
        booking->u.content_id.type = UMS_CAT_CT_UNDEF;

        value = get_child_ele_value(node, "series_id");

        if (value != NULL)
        {
            booking->u.content_id.type = UMS_CAT_CT_SERIES;
        }
        else
        {
            value = get_child_ele_value(node, "push_id");
            if (value != NULL)
            {
                booking->u.content_id.type = UMS_CAT_CT_PUSH;
            }
        }

        if (value != NULL)
        {
            if (sscanf((const char *)value, "%u", &booking->u.content_id.id) != 1)
            {
                ret_status = UMS_CAT_STATUS_FAILED;
                DBG(("Booking: parse of content_id failed\n"));
            }
        }
        else
        {
            ret_status = UMS_CAT_STATUS_FAILED;
            DBG(("Booking: no content_id defined\n"));
        }
    }
    else
    {
        CU_FAIL("Invalid srs class");
    }

    return ret_status;
}

static SYSTEM_STATUS read_signup_info(IXML_Node *node,
                                      struct UMS_CAT_Signup_Info *signup)
{
    /* indexed by UMS_BM_FREQ*/
    static char *freq_str[UMS_BM_FREQ_LASTVALUE] =
    {
        "",
        "DAILY",
        "WEEKLY",
        "ANNUALLY",
        "ONCE"
    };

    static struct day_map day_map[] =
    {
        {"MON", UMS_BM_DAY_MON},
        {"TUE", UMS_BM_DAY_TUE},
        {"WED", UMS_BM_DAY_WED},
        {"THU", UMS_BM_DAY_THU},
        {"FRI", UMS_BM_DAY_FRI},
        {"SAT", UMS_BM_DAY_SAT},
        {"SUN", UMS_BM_DAY_SUN},
    };

    SYSTEM_STATUS ret_status = UMS_CAT_STATUS_OK;
    uint32_t abnormal_tasks_exist;
    const DOMString value;

    value = get_child_ele_value(node, "srs_class");
    signup->srs_class = parse_srs_class(value);

    value = get_child_ele_value(node, "title");
    signup->title = (UMS_String)value;

    value = get_child_ele_value(node, "recording_storage_unit");
    signup->recording_storage_unit = (UMS_String)value;

    value = get_child_ele_value(node, "recording_media_type");
    signup->recording_media_type = (UMS_String)value;

    value = get_child_ele_value(node, "desired_rec_quality");
    signup->desired_rec_quality = (UMS_String)value;

    value = get_child_ele_value(node, "schedule_state");
    signup->scheduleState = parse_schedule_state(value);

    value = get_child_ele_value(node, "abnormal_tasks_exist");
    if (sscanf((const char *)value, "%u", &abnormal_tasks_exist) != 1)
    {
        signup->abnormal_tasks_exist = 0u;
        ret_status = UMS_CAT_STATUS_FAILED;
        DBG(("Parse of abnormal_tasks_exist failed\n"));
    }
    else
    {
        if (abnormal_tasks_exist == 0u)
        {
            signup->abnormal_tasks_exist = false;
        }
        else
        {
            signup->abnormal_tasks_exist = true;
        }
    }

    value = get_child_ele_value(node, "task_error");
    signup->task_err = parse_task_error(value);

    if (signup->srs_class == UMS_CAT_SRS_CLASS_CDSNONEPG)
    {
        struct UMS_CAT_SignupCdsNonEpg *cds_non_epg = &signup->u.cds_non_epg;

        cds_non_epg->mdate.freq = UMS_BM_FREQ_UNDEF;
        value = get_child_ele_value(node, "signup_freq");

        if (value != NULL)
        {
            enum UMS_BM_Freq idx;

            for (idx = UMS_BM_FREQ_DAILY; idx <= UMS_BM_FREQ_ONCE; idx++)
            {
                if (strcmp(value, freq_str[idx]) == 0)
                {
                    cds_non_epg->mdate.freq = idx;
                    break;
                }
            }
        }

        cds_non_epg->mdate.days = UMS_BM_DAY_UNDEF;

        /* This is a comma separated list of 3 char days e.g. MON,WED,FRI */
        value = get_child_ele_value(node, "signup_days");

        if (value != NULL)
        {
            const char *days = (const char *)value;
            const char *end_of_days = days + strlen(days);
            uint32_t idx;

            while (days < end_of_days)
            {
                for (idx = 0u; idx < ARRAY_SIZE(day_map); idx++)
                {
                    if (strncmp(days, day_map[idx].day_str, 3u) == 0)
                    {
                        cds_non_epg->mdate.days |= day_map[idx].bm_day;
                        /* skip to start of next day */
                        days += 4u;
                        break;
                    }
                }

                if (idx == ARRAY_SIZE(day_map))
                {
                    DBG(("Invalid day in %s", days));
                    cds_non_epg->mdate.days = UMS_BM_DAY_UNDEF;
                    break;
                }
            }
        }

        value = get_child_ele_value(node, "channel");
        if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Create((uint8_t *)value, &cds_non_epg->channel)))
        {
            cds_non_epg->channel = SYSTEMLOCATOR_NULL_HANDLE;
            ret_status = UMS_CAT_STATUS_FAILED;
            DBG(("channel - SYSTEMLOCATOR_Create failed\n"));
        }

        value = get_child_ele_value(node, "time");
        UMSTest_parseUtcTime((char *)value, &cds_non_epg->mdate.time);

        value = get_child_ele_value(node, "duration");
        if (sscanf((const char *)value, "%u", &cds_non_epg->duration) != 1)
        {
            cds_non_epg->duration = 0u;
            ret_status = UMS_CAT_STATUS_FAILED;
            DBG(("Parse of duration failed\n"));
        }

        value = get_child_ele_value(node, "max_num_rec");
        if (sscanf((const char *)value, "%u", &cds_non_epg->rec_limits.max_num_recordings) != 1)
        {
            cds_non_epg->rec_limits.max_num_recordings = 0u;
            ret_status = UMS_CAT_STATUS_FAILED;
            DBG(("Parse of max_num_rec failed\n"));
        }

        value = get_child_ele_value(node, "active_period_start");
        if (strcmp((char *)value, "NOW") == 0)
        {
            cds_non_epg->rec_limits.active_period_start = 0u;
        }
        else
        {
            UMSTest_parseUtcTime((char *)value, &cds_non_epg->rec_limits.active_period_start);
        }

        value = get_child_ele_value(node, "active_period_end");
        if (strcmp((char *)value, "INFINITY") == 0)
        {
            cds_non_epg->rec_limits.active_period_end = 0u;
        }
        else
        {
            UMSTest_parseUtcTime((char *)value, &cds_non_epg->rec_limits.active_period_end);
        }
    }
    else if (signup->srs_class == UMS_CAT_SRS_CLASS_PROGRAMCODE)
    {
        value = get_child_ele_value(node, "program_code");
        signup->u.program_code.code = (UMS_String)value;
    }
    else if (signup->srs_class == UMS_CAT_SRS_CLASS_CONTENTID)
    {
        struct UMS_CAT_SignupContentId *content_id = &signup->u.content_id;
        content_id->id = 0u;
        content_id->type = UMS_CAT_CT_UNDEF;

        value = get_child_ele_value(node, "series_id");

        if (value != NULL)
        {
            content_id->type = UMS_CAT_CT_SERIES;
        }
        else
        {
            value = get_child_ele_value(node, "push_id");
            if (value != NULL)
            {
                content_id->type = UMS_CAT_CT_PUSH;
            }
        }

        if (value != NULL)
        {
            if (sscanf((const char *)value, "%u", &content_id->id) != 1)
            {
                ret_status = UMS_CAT_STATUS_FAILED;
                DBG(("Signup: parse of content_id failed\n"));
            }
        }
        else
        {
            ret_status = UMS_CAT_STATUS_FAILED;
            DBG(("Signup: no content_id defined\n"));
        }

        value = get_child_ele_value(node, "max_num_rec");
        if (sscanf((const char *)value, "%u", &content_id->rec_limits.max_num_recordings) != 1)
        {
            content_id->rec_limits.max_num_recordings = 0u;
            ret_status = UMS_CAT_STATUS_FAILED;
            DBG(("Parse of max_num_rec failed\n"));
        }

        value = get_child_ele_value(node, "active_period_start");
        if (strcmp((char *)value, "NOW") == 0)
        {
            content_id->rec_limits.active_period_start = 0u;
        }
        else
        {
            UMSTest_parseUtcTime((char *)value, &content_id->rec_limits.active_period_start);
        }

        value = get_child_ele_value(node, "active_period_end");
        if (strcmp((char *)value, "INFINITY") == 0)
        {
            content_id->rec_limits.active_period_end = 0u;
        }
        else
        {
            UMSTest_parseUtcTime((char *)value, &content_id->rec_limits.active_period_end);
        }
    }
    else if (signup->srs_class == UMS_CAT_SRS_CLASS_CDSEPG)
    {
        /* Currently we don't expect signnups with this. A booking created by
         * CDSEPG will have been converted to a signup via CONTENTID so we don't
         * expect a signup with this class. */
        CU_FAIL("Unexpected signup class");
        ret_status = UMS_CAT_STATUS_FAILED;
    }
    else
    {
        CU_FAIL("Invalid srs class");
    }

    value = get_child_ele_value(node, "num_bookings");
    if (sscanf((const char *)value, "%u", &signup->n_bookings) != 1)
    {
        signup->n_bookings = 0u;
        ret_status = UMS_CAT_STATUS_FAILED;
        DBG(("Parse of num_bookings failed\n"));
    }

    return ret_status;
}

/* Loads catalogue from catalogue XML file */
static int load_catalogue(char *cat_db_filename)
{
    int err = 1;

    if (ixmlLoadDocumentEx(cat_db_filename, &f_cat_db_doc) == 0)
    {
        IXML_Node *top = ixmlNode_getFirstChild((IXML_Node *)f_cat_db_doc);

        if (top != NULL)
        {
            IXML_Node *bookings_node;
            IXML_Node *signups_node;
            bool list_create_failed = false;

            bookings_node = get_child_ele(top, "bookings");

            if (bookings_node != NULL)
            {
                f_all_bookings_list = ixmlNode_getChildNodes(bookings_node);

                if (f_all_bookings_list != NULL)
                {
                    f_all_bookings_list_len = ixmlNodeList_length(f_all_bookings_list);
                }
            }

            signups_node = get_child_ele(top, "signups");

            if (signups_node != NULL)
            {
                f_signups_list = ixmlNode_getChildNodes(signups_node);

                if (f_signups_list != NULL)
                {
                    f_signups_list_len = ixmlNodeList_length(f_signups_list);
                }
            }

            /* we also need a list of bookings that are not part of signup */
            if (f_all_bookings_list_len != 0u)
            {
                f_bookings_only_doc = ixmlDocument_createDocument();

                if (f_bookings_only_doc != NULL)
                {
                    uint32_t idx;
                    IXML_Element *root;

                    root = TH_XML_AppendNewChildElement((IXML_Node *)f_bookings_only_doc,
                                                        "root");

                    if (root != NULL)
                    {
                        /* we now need to iterate through the all bookings list finding
                         * bookings that are not part of series then import them into a
                         * new doc so we can then extract a node list. */
                        for (idx = 0u;
                             (idx < f_all_bookings_list_len) &&
                             (list_create_failed == false);
                             idx++)
                        {
                            IXML_Node *node = ixmlNodeList_item(f_all_bookings_list, idx);

                            if (node != NULL)
                            {
                                const DOMString value = get_child_ele_value(node,
                                                                            "signup_id");

                                if (value != NULL)
                                {
                                    if (strcmp((char *)value, "0") == 0)
                                    {
                                        IXML_Node *new_node;

                                        if (ixmlDocument_importNode(f_bookings_only_doc,
                                                                    node,
                                                                    false,
                                                                    &new_node) == 0)
                                        {
                                            if (ixmlNode_appendChild((IXML_Node *)root,
                                                                     new_node)
                                                != 0)
                                            {
                                                list_create_failed = true;
                                            }
                                        }
                                        else
                                        {
                                            list_create_failed = true;;
                                        }
                                    }
                                }
                                else
                                {
                                    list_create_failed = true;;
                                }
                            }
                        }
                    }

                    if (list_create_failed == false)
                    {
                        f_bookings_only_list = ixmlNode_getChildNodes((IXML_Node *)root);
                        if (f_bookings_only_list == NULL)
                        {
                            list_create_failed = true;
                        }
                        else
                        {
                            f_bookings_only_list_len = ixmlNodeList_length(f_bookings_only_list);
                        }
                    }
                }
            }

            if (list_create_failed == false)
            {
                /* we expect at least signups or bookings to have been defined */
                if ((f_all_bookings_list_len != 0u) || (f_signups_list_len != 0u))
                {
                    err = 0;
                }
            }
        }
    }

    if (err == 1)
    {
        DBG(("Failed to load catalogue\n"));
    }

    return err;
}

static SYSTEM_STATUS validateUpdateScheduleParams(const struct UMS_CAT_RecSchID *sch_id,
                                                  const struct UMS_CAT_Sch_Update *upd_list,
                                                  uint32_t upd_list_size)
{
    SYSTEM_STATUS ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;

    if (f_exp_update_sch_params.upd_list_size == upd_list_size)
    {
        if (f_exp_update_sch_params.sch_id.is_signup == sch_id->is_signup)
        {
            if (f_exp_update_sch_params.sch_id.sch_id == sch_id->sch_id)
            {
                uint32_t indx = 0u;
                ret_status = UMS_CAT_STATUS_OK;
                for (; ((indx < upd_list_size) && (ret_status == UMS_CAT_STATUS_OK)); indx++)
                {
                    if (f_exp_update_sch_params.upd_list[indx].curr_tv.ums_srs_prop_id != upd_list[indx].curr_tv.ums_srs_prop_id)
                    {
                        ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
                    }
                    else
                    {
                        if ((f_exp_update_sch_params.upd_list[indx].curr_tv.val != NULL) &&
                            (upd_list[indx].curr_tv.val != NULL))
                        {
                            if (ustrcmp(f_exp_update_sch_params.upd_list[indx].curr_tv.val,
                                        upd_list[indx].curr_tv.val) != 0)
                            {
                                ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
                            }
                        }
                    }

                    if (f_exp_update_sch_params.upd_list[indx].new_tv.ums_srs_prop_id != upd_list[indx].new_tv.ums_srs_prop_id)
                    {
                        ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
                    }
                    else
                    {
                        if ((f_exp_update_sch_params.upd_list[indx].new_tv.val != NULL) &&
                            (upd_list[indx].new_tv.val != NULL))
                        {
                            if (ustrcmp(f_exp_update_sch_params.upd_list[indx].new_tv.val,
                                        upd_list[indx].new_tv.val) != 0)
                            {
                                ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
                            }
                        }
                    }
                }
            }
        }
    }

    return ret_status;
}

/***********************************************************************
 *  The following functions are mock implementations of Catalogue
 *  functions. See ums_cat.h for a full description of their prototypes.
 ***********************************************************************/

static SYSTEM_STATUS cat_start_session(void)
{
    return f_cbs_ret_status.start_session_status;
}

static SYSTEM_STATUS cat_stop_session(void)
{
    return f_cbs_ret_status.stop_session_status;
}

static SYSTEM_STATUS cat_get_booking_info(UMS_CAT_LIST_HANDLE list,
                                          uint32_t booking_id,
                                          struct UMS_CAT_Booking_Info *booking)
{
    IXML_Node *node;
    SYSTEM_STATUS ret_status = f_cbs_ret_status.get_booking_info_status;

    if (ret_status == UMS_CAT_STATUS_OK)
    {
        if (booking == NULL)
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("cat_get_booking_info NULL booking");
        }
        else if (list != UMS_CAT_NULL_LIST_HANDLE)
        {
            if (!is_valid_list(list))
            {
                ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
                CU_FAIL("Invalid list");
            }
        }

        if (ret_status == UMS_CAT_STATUS_OK)
        {
            node = get_matching_child(booking_id,
                                      f_all_bookings_list,
                                      f_all_bookings_list_len);

            if (node != NULL)
            {
                ret_status = read_booking_info(node, booking);
                alloc_resource(BOOKING_INFO, booking);
            }
            else
            {
                ret_status = UMS_CAT_STATUS_BOOKING_NOT_FOUND;
            }
        }
    }

    return ret_status;
}

static SYSTEM_STATUS cat_free_booking_info(struct UMS_CAT_Booking_Info *booking)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.free_booking_info_status;

    if (booking == NULL)
    {
        ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
        CU_FAIL("cat_free_booking_info NULL booking");
    }
    else
    {
        free_resource(BOOKING_INFO, booking);

        if (booking->channel != SYSTEMLOCATOR_NULL_HANDLE)
        {
            if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Delete(booking->channel)))
            {
                CU_FAIL("cat_free_booking_info - invalid channel");
            }
        }

        if (booking->srs_class == UMS_CAT_SRS_CLASS_CDSEPG)
        {
            if (booking->u.cds_epg.event != SYSTEMLOCATOR_NULL_HANDLE)
            {
                if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Delete(booking->u.cds_epg.event)))
                {
                    CU_FAIL("cat_free_booking_info - invalid event");
                }
            }
        }

        if (booking->srs_class == UMS_CAT_SRS_CLASS_CDSNONEPG)
        {
            if (booking->u.cds_non_epg.review_buff_loc != SYSTEMLOCATOR_NULL_HANDLE)
            {
                if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Delete(booking->u.cds_non_epg.review_buff_loc)))
                {
                    CU_FAIL("cat_free_booking_info - invalid review_buff_loc");
                }
            }
        }
    }

    return ret_status;
}

static SYSTEM_STATUS cat_get_signup_info(UMS_CAT_LIST_HANDLE list,
                                         uint32_t signup_id,
                                         struct UMS_CAT_Signup_Info *signup)
{
    IXML_Node *node;
    SYSTEM_STATUS ret_status = f_cbs_ret_status.get_signup_info_status;

    if (ret_status == UMS_CAT_STATUS_OK)
    {
        if (signup == NULL)
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("cat_get_signup_info NULL signup");
        }
        else if (list != UMS_CAT_NULL_LIST_HANDLE)
        {
            if (!is_valid_list(list))
            {
                ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
                CU_FAIL("Invalid list");
            }
        }

        if (ret_status == UMS_CAT_STATUS_OK)
        {
            node = get_matching_child(signup_id, f_signups_list, f_signups_list_len);

            if (node != NULL)
            {
                ret_status = read_signup_info(node, signup);
                alloc_resource(SIGNUP_INFO, signup);
            }
            else
            {
                ret_status = UMS_CAT_STATUS_SIGNUP_NOT_FOUND;
            }
        }
    }

    return ret_status;
}

static SYSTEM_STATUS cat_free_signup_info(struct UMS_CAT_Signup_Info *signup)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.free_signup_info_status;

    if (signup == NULL)
    {
        ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
        CU_FAIL("cat_free_signup_info NULL booking");
    }
    else
    {
        free_resource(SIGNUP_INFO, signup);

        if ((signup ->srs_class == UMS_CAT_SRS_CLASS_CDSNONEPG) &&
            (signup->u.cds_non_epg.channel != SYSTEMLOCATOR_NULL_HANDLE))
        {
            if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Delete(signup->u.cds_non_epg.channel)))
            {
                CU_FAIL("cat_free_signup_info - invalid channel");
            }
        }
    }

    return ret_status;
}

static SYSTEM_STATUS cat_get_bookings_list(enum UMS_CAT_BookingsFilter filter,
                                           UMS_CAT_LIST_HANDLE *list,
                                           uint32_t *n_bookings)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.get_bookings_list_status;

    if (ret_status == UMS_CAT_STATUS_OK)
    {
        if (list == NULL)
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("cat_get_bookings_list NULL list");
        }
        else if (n_bookings == NULL)
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("cat_get_bookings_list NULL n_signups");
        }
        else if (filter == UMS_CAT_BF_ALL_BOOKINGS)
        {
            *list = create_list_handle(false, NULL, f_all_bookings_list);
            alloc_resource(LIST, (void *)*list);
            *n_bookings = f_all_bookings_list_len;
        }
        else if (filter == UMS_CAT_BF_BOOKINGS_NOT_IN_SIGNUP)
        {
            if (f_bookings_only_list == NULL)
            {
                *list = UMS_CAT_NULL_LIST_HANDLE;
                *n_bookings = 0;
            }
            else
            {
                *list = create_list_handle(false, NULL, f_bookings_only_list);
                alloc_resource(LIST, (void *)*list);
                *n_bookings = f_bookings_only_list_len;
            }
        }
        else
        {
            CU_FAIL(("Unrecognised booking filter"));
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
        }
    }

    return ret_status;
}

static SYSTEM_STATUS cat_get_booking_id(UMS_CAT_LIST_HANDLE list,
                                       uint32_t booking_index,
                                       uint32_t *booking_id)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.get_booking_id_status;

    if (booking_index == f_list_fail_index)
    {
        ret_status = UMS_CAT_STATUS_FAILED;
    }

    if (ret_status == UMS_CAT_STATUS_OK)
    {
        struct mock_cat_list *mock_list = (struct mock_cat_list *)list;

        if (!is_valid_list(list))
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("Invalid list");
        }
        else
        {
            IXML_NodeList *node_list = (IXML_NodeList *)mock_list->node_list;

            if (booking_index >= mock_list->node_list_len)
            {
                ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
                CU_FAIL("cat_get_booking_id invalid booking index");
            }
            else if (booking_id == NULL)
            {
                ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
                CU_FAIL("cat_get_booking_id NULL booking_id");
            }
            else
            {
                IXML_Node *node = ixmlNodeList_item(node_list, booking_index);

                if (node != NULL)
                {
                    const DOMString id_attr = ixmlElement_getAttribute((IXML_Element *)node, "id");

                    if (sscanf((const char *)id_attr, "%u", booking_id) != 1)
                    {
                        ret_status = UMS_CAT_STATUS_FAILED;
                        DBG(("Parse of booking id failed\n"));
                    }
                }
            }
        }
    }

    return ret_status;
}

static SYSTEM_STATUS cat_get_signups_list(UMS_CAT_LIST_HANDLE *list,
                                          uint32_t *n_signups)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.get_signups_list_status;

    if (ret_status == UMS_CAT_STATUS_OK)
    {
        if (list == NULL)
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("cat_get_signups_list NULL list");
        }
        else if (n_signups == NULL)
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("cat_get_signups_list NULL n_signups");
        }
        else
        {
            *list = create_list_handle(false, NULL, f_signups_list);
            alloc_resource(LIST, (void *)*list);
            *n_signups = f_signups_list_len;
        }
    }

    return ret_status;
}

static SYSTEM_STATUS cat_free_list(UMS_CAT_LIST_HANDLE list)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.free_list_status;

    if (!is_valid_list(list))
    {
        ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
        CU_FAIL("Invalid list in cat_free_list");
    }
    else
    {
        struct mock_cat_list *mock_list = (struct mock_cat_list *)list;

        free_resource(LIST, (void *)list);

        /* Lists used with the SRS Last Change interfaces are freed here.
         * The other lists e.g. bookings list used when browsing, are used across
         * tests and are freed by mock_cat_term(). */
        if (mock_list->is_last_change_list == true)
        {
            ixmlNodeList_free(mock_list->node_list);
            ixmlDocument_free(mock_list->doc);
        }

        destroy_list_handle(list);
    }

    return ret_status;
}

static SYSTEM_STATUS cat_get_updatable_props(enum ums_srs_property **properties_array,
                                             uint32_t *num_of_properties)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.get_updatable_props_status;

    if (ret_status == UMS_CAT_STATUS_OK)
    {
        if (properties_array == NULL)
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("cat_get_updatable_props NULL list");
        }
        else if (num_of_properties == NULL)
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("cat_get_updatable_props NULL n_signups");
        }
        else if(f_zero_updatable_props == true)
        {
            *num_of_properties = 0u;
        }
        else
        {
            *properties_array = f_updatable_props;
            *num_of_properties = (uint32_t)sizeof(f_updatable_props)/sizeof(f_updatable_props[0]);
        }
    }

    return ret_status;
}

static SYSTEM_STATUS cat_free_updatable_props(enum ums_srs_property *properties_array)
{
    return UMS_CAT_STATUS_OK;
}

static uint32_t cat_update_schedule_cb(const struct UMS_CAT_RecSchID *sch_id,
                                       const struct UMS_CAT_Sch_Update *upd_list,
                                       uint32_t upd_list_size,
                                       void *ums_priv)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.update_schedule_status;
    SYSTEM_STATUS status = UMS_CAT_STATUS_OK;

    if (ret_status == UMS_CAT_STATUS_OK)
    {
        if (sch_id == NULL)
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("cat_update_schedule_cb NULL sch_id");
        }
        else if (upd_list == NULL)
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("cat_update_schedule_cb NULL upd_list");
        }
        else if (upd_list_size == 0u)
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("cat_update_schedule_cb zero upd_list_size");
        }
        else
        {
            status = validateUpdateScheduleParams(sch_id, upd_list, upd_list_size);
            CU_ASSERT_EQUAL(status, UMS_CAT_STATUS_OK);

            UMS_CAT_UpdateScheduleResponse(f_exp_upnp_error_code, ums_priv);
        }
    }

    return ret_status;
}

static SYSTEM_STATUS cat_get_signup_id(UMS_CAT_LIST_HANDLE list,
                                       uint32_t list_index,
                                       uint32_t *signup_id)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.get_signup_id_status;

    if (list_index == f_list_fail_index)
    {
        ret_status = UMS_CAT_STATUS_FAILED;
    }

    if (ret_status == UMS_CAT_STATUS_OK)
    {
        struct mock_cat_list *mock_list = (struct mock_cat_list *)list;

        if (!is_valid_list(list))
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("cat_get_signup_id invalid list");
        }
        else if (list_index >= mock_list->node_list_len)
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("cat_get_signup_id NULL n_signups");
        }
        else if (signup_id == NULL)
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("cat_get_signup_id NULL signup_id");
        }
        else
        {
            IXML_Node *node = ixmlNodeList_item(mock_list->node_list, list_index);

            if (node != NULL)
            {
                const DOMString signup_id_str;

                if (mock_list->is_last_change_list == false)
                {
                    signup_id_str = ixmlElement_getAttribute((IXML_Element *)node, "id");
                }
                else
                {
                    signup_id_str = get_child_ele_value(node, (const DOMString)"signup_id");
                }

                if (sscanf((const char *)signup_id_str, "%u", signup_id) != 1)
                {
                    ret_status = UMS_CAT_STATUS_FAILED;
                    DBG(("Parse of signup failed\n"));
                }
            }
        }
    }

    return ret_status;
}

static SYSTEM_STATUS cat_get_booking_type(UMS_CAT_LIST_HANDLE list,
                                          uint32_t booking_index,
                                          enum UMS_CAT_BookingType *booking_type)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.get_booking_type_status;

    if (booking_index == f_list_fail_index)
    {
        ret_status = UMS_CAT_STATUS_FAILED;
    }

    if (ret_status == UMS_CAT_STATUS_OK)
    {
        struct mock_cat_list *mock_list = (struct mock_cat_list *)list;

        if (!is_valid_list(list))
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("cat_get_booking_type invalid list");
        }
        else if (booking_index >= mock_list->node_list_len)
        {
            ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
            CU_FAIL("cat_get_booking_type invalid booking index");
        }
        else
        {
            IXML_Node *node = ixmlNodeList_item(mock_list->node_list, booking_index);

            ret_status = UMS_CAT_STATUS_FAILED;

            if (node != NULL)
            {
                const DOMString bt;

                bt = get_child_ele_value(node, (const DOMString)"booking_type");

                if (bt != NULL)
                {
                    if (strcmp((char *)bt, "SINGLE_BOOKING") == 0)
                    {
                        *booking_type = UMS_CAT_BT_SINGLE_BOOKING;
                        ret_status = UMS_CAT_STATUS_OK;
                    }
                    else if (strcmp((char *)bt, "PART_OF_SIGNUP") == 0)
                    {
                        *booking_type = UMS_CAT_BT_PART_OF_SIGNUP;
                        ret_status = UMS_CAT_STATUS_OK;
                    }
                    else
                    {
                        if (strcmp((char *)bt, "UNDEFINED") == 0)
                        {
                            *booking_type = UMS_CAT_BT_UNDEF;
                            ret_status = UMS_CAT_STATUS_OK;
                        }
                    }
                }
            }

            if (ret_status != UMS_CAT_STATUS_OK)
            {
                CU_FAIL("cat_get_booking_type failed");
            }
        }
    }

    return ret_status;
}

static SYSTEM_STATUS cat_get_bookings_in_signup(uint32_t signup_id,
                                                struct UMS_CAT_Signup_Bookings *signup)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.get_bookings_in_signup_status;
    uint32_t idx;

    if (ret_status == UMS_CAT_STATUS_OK)
    {
        if (get_matching_child(signup_id,
                               f_signups_list,
                               f_signups_list_len) == NULL)

        {
            ret_status = UMS_CAT_STATUS_SIGNUP_NOT_FOUND;
        }
    }

    if (ret_status == UMS_CAT_STATUS_OK)
    {
        signup->n_bookings = 0u;
        signup->booking_ids = NULL;

        for (idx = 0u; idx < f_all_bookings_list_len; idx++)
        {
            IXML_Node *node = ixmlNodeList_item(f_all_bookings_list, idx);

            if (node != NULL)
            {
                uint32_t booking_signup_id;
                const DOMString value = get_child_ele_value(node, "signup_id");

                if (sscanf((const char *)value, "%u", &booking_signup_id) == 1)
                {
                    if (booking_signup_id == signup_id)
                    {
                        const DOMString id_attr;
                        uint32_t booking_id;

                        signup->n_bookings++;
                        signup->booking_ids = realloc(signup->booking_ids,
                                                      (signup->n_bookings *
                                                       sizeof(uint32_t)));

                        id_attr = ixmlElement_getAttribute((IXML_Element *)node, "id");

                        if (sscanf((const char *)id_attr, "%u", &booking_id) == 1)
                        {
                            signup->booking_ids[signup->n_bookings - 1u] = booking_id;
                        }
                        else
                        {
                            ret_status = UMS_CAT_STATUS_FAILED;
                            DBG(("cat_get_bookings_in_signup - parse of booking id failed\n"));
                        }
                    }
                }
                else
                {
                    ret_status = UMS_CAT_STATUS_FAILED;
                    DBG(("cat_get_bookings_in_signup - parse of signup id failed\n"));
                }
            }
        }
    }

    return ret_status;
}

static SYSTEM_STATUS cat_free_booking_in_signup(struct UMS_CAT_Signup_Bookings *signup)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.free_bookings_in_signup_status;

    if (ret_status == UMS_CAT_STATUS_OK)
    {
        if (signup->booking_ids == NULL)
        {
            ret_status = UMS_CAT_STATUS_FAILED;
            DBG(("cat_free_booking_in_signup - freeing NULL bookings list\n"));
        }
        else
        {
            free(signup->booking_ids);
        }
    }

    return ret_status;
}

int mock_cat_init(char *cat_db_filename)
{
    int err = 1;
    uint32_t idx;

    for (idx = 0u; idx < MAX_NUM_ALLOC_RESOURCES; idx++)
    {
        f_alloc_resources[idx].resource = NULL;
    }

    if (cat_db_filename != NULL)
    {
        load_catalogue(cat_db_filename);
    }

    if (UMS_CAT_Init() == UMS_CAT_STATUS_OK)
    {
        struct UMS_CAT_Callbacks cat_cbs;

        cat_cbs.start_session_cb = cat_start_session;
        cat_cbs.stop_session_cb = cat_stop_session;
        cat_cbs.get_booking_info_cb = cat_get_booking_info;
        cat_cbs.free_booking_info_cb = cat_free_booking_info;
        cat_cbs.get_signup_info_cb = cat_get_signup_info;
        cat_cbs.free_signup_info_cb = cat_free_signup_info;
        cat_cbs.get_signups_list_cb = cat_get_signups_list;
        cat_cbs.get_signup_id_cb = cat_get_signup_id;
        cat_cbs.get_bookings_in_signup_cb = cat_get_bookings_in_signup;
        cat_cbs.free_bookings_in_signup_cb = cat_free_booking_in_signup;
        cat_cbs.get_bookings_list_cb = cat_get_bookings_list;
        cat_cbs.get_booking_id_cb = cat_get_booking_id;
        cat_cbs.get_booking_type_cb = cat_get_booking_type;
        cat_cbs.free_list_cb = cat_free_list;
        cat_cbs.get_updatable_props_cb = cat_get_updatable_props;
        cat_cbs.free_updatable_props_cb = cat_free_updatable_props;
        cat_cbs.update_schedule_cb = cat_update_schedule_cb;

        if (UMS_CAT_RegisterCallbacks(&cat_cbs) == UMS_CAT_STATUS_OK)
        {
            struct cat_cbs_ret_status cbs_status;

            /* default all callback return statuses to ok */
            mock_cat_get_cbs_ret_status_ok(&cbs_status);
            mock_cat_set_cbs_ret_status(&cbs_status);
            err = 0;
        }
    }

    return err;
}

/* Terminate the Catalogue mock */
int mock_cat_term(void)
{
    int err = 0;
    uint32_t idx;

    /* Check UMS freed all allocated resources */
    for (idx = 0u; idx < MAX_NUM_ALLOC_RESOURCES; idx++)
    {
        if (f_alloc_resources[idx].resource != NULL)
        {
            err = 1;

            switch (f_alloc_resources[idx].alloc_type)
            {
                case BOOKING_INFO:
                    DBG(("UMS failed to free BOOKING_INFO\n"));
                    break;

                case SIGNUP_INFO:
                    DBG(("UMS failed to free SIGNUP_INFO\n"));
                    break;

                case LIST:
                    DBG(("UMS failed to free LIST\n"));
                    break;

                case BOOKINGS_IN_SIGNUP:
                    DBG(("UMS failed to free BOOKINGS_IN_SIGNUP\n"));
                    break;

                default:
                    DBG(("Unrecognised resource type\n"));
                    break;
            }
        }
    }

    if (UMS_CAT_Term() != UMS_CAT_STATUS_OK)
    {
        err = 1;
    }

    ixmlNodeList_free(f_all_bookings_list);
    f_all_bookings_list = NULL;
    f_all_bookings_list_len = 0;
    ixmlNodeList_free(f_bookings_only_list);
    f_bookings_only_list = NULL;
    f_bookings_only_list_len = 0;
    ixmlNodeList_free(f_signups_list);
    f_signups_list = NULL;
    f_signups_list_len = 0;

    ixmlDocument_free(f_cat_db_doc);
    f_cat_db_doc = NULL;
    ixmlDocument_free(f_bookings_only_doc);
    f_bookings_only_doc = NULL;
    return err;
}

/* Sets return status of all callback functions to OK */
void mock_cat_get_cbs_ret_status_ok(struct cat_cbs_ret_status *cbs_status)
{
    cbs_status->start_session_status = UMS_CAT_STATUS_OK;
    cbs_status->stop_session_status = UMS_CAT_STATUS_OK;
    cbs_status->get_booking_info_status = UMS_CAT_STATUS_OK;
    cbs_status->free_booking_info_status = UMS_CAT_STATUS_OK;
    cbs_status->get_signup_info_status = UMS_CAT_STATUS_OK;
    cbs_status->free_signup_info_status = UMS_CAT_STATUS_OK;
    cbs_status->get_signups_list_status = UMS_CAT_STATUS_OK;
    cbs_status->get_signup_id_status = UMS_CAT_STATUS_OK;
    cbs_status->get_bookings_in_signup_status = UMS_CAT_STATUS_OK;
    cbs_status->free_bookings_in_signup_status = UMS_CAT_STATUS_OK;
    cbs_status->get_bookings_list_status = UMS_CAT_STATUS_OK;
    cbs_status->get_booking_id_status = UMS_CAT_STATUS_OK;
    cbs_status->get_booking_type_status = UMS_CAT_STATUS_OK;
    cbs_status->free_list_status = UMS_CAT_STATUS_OK;
    cbs_status->get_updatable_props_status = UMS_CAT_STATUS_OK;
    cbs_status->free_updatable_props_status = UMS_CAT_STATUS_OK;
    cbs_status->update_schedule_status = UMS_CAT_STATUS_OK;
}

/* Sets the callback statuses. Used by test suites to get particular calls to fail. */
void mock_cat_set_cbs_ret_status(struct cat_cbs_ret_status *cbs_status)
{
    f_cbs_ret_status = *cbs_status;
}

/* Sets a callback to fail for a particular list index. The list callbacks
 * such as UMS_CAT_GetBookingId() take a list index and for certain tests we
 * may want the call to fail for a particular list index. */
void mock_cat_set_list_index_fail(uint32_t fail_index)
{
    f_list_fail_index = fail_index;
}

void mock_cat_set_zero_updatable_props(bool flag)
{
    f_zero_updatable_props = flag;
}

/* Creates a list of bookings for use with LastChange UMS_CAT_BookingsXXXX functions */
UMS_CAT_LIST_HANDLE mock_cat_create_lc_bookings_list(struct booking_entry *bookings,
                                                     uint32_t num_bookings)
{
    UMS_CAT_LIST_HANDLE list = UMS_CAT_NULL_LIST_HANDLE;

    IXML_Document *doc = ixmlDocument_createDocument();

    if (doc != NULL)
    {
        IXML_Element *root = TH_XML_AppendNewChildElement((IXML_Node *)doc, "root");

        if (root != NULL)
        {
            uint32_t idx;
            bool failure = false;

            for (idx = 0u; (idx < num_bookings) && (failure == false); idx++)
            {
                IXML_Element *ele = TH_XML_AppendNewChildElement((IXML_Node *)root,
                                                                  "booking");

                if (ele == NULL)
                {
                    failure = true;
                }
                else
                {
                    char id[STR_FORMATTED_UINT_STORAGE];

                    (void)snprintf(id, sizeof(id), "%u", bookings[idx].booking_id);
                    if (ixmlElement_setAttribute(ele, "id", id) == (int)IXML_SUCCESS)
                    {
                        const char* bt = NULL;
                        char signup_id[STR_FORMATTED_UINT_STORAGE];

                        if (bookings[idx].booking_type == UMS_CAT_BT_SINGLE_BOOKING)
                        {
                            bt = "SINGLE_BOOKING";
                            signup_id[0] = '0';
                            signup_id[1] = 0;
                        }
                        else if (bookings[idx].booking_type == UMS_CAT_BT_PART_OF_SIGNUP)
                        {
                            bt = "PART_OF_SIGNUP";
                            (void)snprintf(signup_id, sizeof(signup_id), "%u",
                                           bookings[idx].signup_id);
                        }
                        else if (bookings[idx].booking_type == UMS_CAT_BT_UNDEF)
                        {
                            bt = "UNDEFINED";
                            signup_id[0] = '0';
                            signup_id[1] = 0;
                        }
                        else
                        {
                            failure = true;
                        }

                        if (failure == false)
                        {
                            failure = !TH_XML_AppendChildElementAndTextNode((IXML_Node *)ele,
                                                                            "booking_type",
                                                                            bt);

                            if (!failure)
                            {
                                failure = !TH_XML_AppendChildElementAndTextNode((IXML_Node *)ele,
                                                                                "signup_id",
                                                                                signup_id);
                            }
                        }
                        else
                        {
                            failure = true;
                        }

                    }
                    else
                    {
                        failure = true;
                    }
                }
            }

            if (failure == false)
            {
                IXML_NodeList *node_list;

                node_list = ixmlDocument_getElementsByTagName(doc, "booking");

                if (node_list != NULL)
                {
                    list = create_list_handle(true, doc, node_list);
                    alloc_resource(LIST, (void *)list);
                }
            }
        }

        if (list == UMS_CAT_NULL_LIST_HANDLE)
        {
            ixmlDocument_free(doc);
        }
    }

    if (list == UMS_CAT_NULL_LIST_HANDLE)
    {
        CU_FAIL("mock_cat_create_lc_bookings_list failed");
    }

    return list;
}

/* Creates a list of signups for use with LastChange UMS_CAT_SignupsXXXX functions */
UMS_CAT_LIST_HANDLE mock_cat_create_lc_signups_list(uint32_t *signups,
                                                    uint32_t num_signups)
{
    UMS_CAT_LIST_HANDLE list = UMS_CAT_NULL_LIST_HANDLE;

    IXML_Document *doc = ixmlDocument_createDocument();

    if (doc != NULL)
    {
        IXML_Element *root = TH_XML_AppendNewChildElement((IXML_Node *)doc, "root");

        if (root != NULL)
        {
            uint32_t idx;
            bool failure = false;

            for (idx = 0u; (idx < num_signups) && (failure == false); idx++)
            {
                IXML_Element *ele = TH_XML_AppendNewChildElement((IXML_Node *)root,
                                                                  "signup");

                if (ele == NULL)
                {
                    failure = true;
                }
                else
                {
                    char signup_id[STR_FORMATTED_UINT_STORAGE];

                    (void)snprintf(signup_id, sizeof(signup_id), "%u", signups[idx]);
                    failure = !TH_XML_AppendChildElementAndTextNode((IXML_Node *)ele,
                                                                    "signup_id",
                                                                    signup_id);
                }
            }

            if (failure == false)
            {
                IXML_NodeList *node_list;

                node_list = ixmlDocument_getElementsByTagName(doc, "signup");

                if (node_list != NULL)
                {
                    list = create_list_handle(true, doc, node_list);
                    alloc_resource(LIST, (void *)list);
                }
            }
        }

        if (list == UMS_CAT_NULL_LIST_HANDLE)
        {
            ixmlDocument_free(doc);
        }
    }

    if (list == UMS_CAT_NULL_LIST_HANDLE)
    {
        CU_FAIL("mock_cat_create_lc_signups_list failed");
    }

    return list;
}

void mock_cat_set_update_sch_exp_params(const struct UMS_CAT_RecSchID *sch_id,
                                        const struct UMS_CAT_Sch_Update *upd_list,
                                        uint32_t upd_list_size)
{
    f_exp_update_sch_params.sch_id.is_signup = sch_id->is_signup;
    f_exp_update_sch_params.sch_id.sch_id= sch_id->sch_id;
    f_exp_update_sch_params.upd_list = (struct UMS_CAT_Sch_Update *)upd_list;
    f_exp_update_sch_params.upd_list_size = upd_list_size;
}

void mock_cat_free_update_sch_exp_params(void)
{
    f_exp_update_sch_params.sch_id.is_signup = false;
    f_exp_update_sch_params.sch_id.sch_id = 0u;
    f_exp_update_sch_params.upd_list = NULL;
    f_exp_update_sch_params.upd_list_size = 0;
}

void mock_cat_set_exp_result(uint32_t upnp_err_code)
{
    f_exp_upnp_error_code = upnp_err_code;
}

