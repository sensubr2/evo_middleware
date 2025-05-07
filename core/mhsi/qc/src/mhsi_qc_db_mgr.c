/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name                : MHSI
*  Task/Module Name            : Database Manager / Query Controller
*  File Name                   : mhsi_qc_db_mgr.c
*  Author                      : Srinivasa Gopala.P.K.
*  Originated                  : 06/05/2010
*
*  Description                 : This source file implements the functionality
*                                required to manage the databases like
*                                maintaining the db_list.
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>
#include <assert.h>
#include <limits.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemconfig.h"
#include "systemstring.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif

/* API Includes  */
#include "apimhsi.h"
#include "dbengine_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_iftocc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_cc_internal.h"
#include "mhsi_cc_utility.h"
#include "mhsi_log.h"
#include "mhsi_memman.h"

#define MHSI_QC_ISO_LANGUAGE_CODE_NUMBER_CHARS          (4U)

/* Assuming maximum columns per table not exceed this value */
#define MAX_COLUMNS_PER_TABLE                (50U)

/*
 * Maximum number of files - Supporting in 8K
 * Each slot size is 172 Bytes, So 47 slots can be created with 8K
 * The same is reduced from the MHSI POOL SIZE which was dynamic
 */
#define MHSI_MAXIMUM_NUMBER_OF_FILE_SLOTS    (47U)

/*!
 * The below structure represents async file which has to be released in the
 * case of QC releasing the files in async when the file is inc reation state
 */
typedef struct ASYNC_FILES_RELEASE_TAG
{
    char async_file_to_release[MHSI_MAX_FILE_NAME_LENGTH];
    MHSI_INT_FILE_TYPE file_type;
}ASYNC_FILES_RELEASE;

/* Initialize to default values */
ASYNC_FILES_RELEASE file_to_release = {{0}, MHSI_INT_FILE_TYPE_START};

/*!
 * \brief  Array of file slot nodes which will be pushed into mhsi free stack.
 */
static MHSI_QC_DB_SLOT f_mhsi_file_slot_info[MHSI_MAXIMUM_NUMBER_OF_FILE_SLOTS];

/*!
 * \brief  Stack holds the free list of file slots
 */
static MHSI_STACK f_free_mhsi_file_slot_info;


static MHSI_QC_DB_SLOT* f_mhsi_qc_event_list = NULL;
static MHSI_QC_DB_SLOT* f_mhsi_qc_string_list = NULL;
static MHSI_QC_DB_SLOT* f_mhsi_qc_rich_meta_data_string_list = NULL;
static MHSI_QC_DB_SLOT* f_mhsi_qc_service_list = NULL;

static MHSI_INT_STATUS MHSI_QC_CreateSlot(
                                    MHSI_INT_FILE_TYPE db_type,
                                    MHSI_QC_DB_SLOT** db_slot,
                                    const MHSI_QC_SLOT_CRITERION* slot_crit,
                                    MHSI_CC_FILE_INFO* file_info);

static MHSI_INT_STATUS MHSI_QC_AddToDBList(
                            MHSI_INT_FILE_TYPE db_type,
                            MHSI_QC_DB_SLOT* slot);

static MHSI_INT_STATUS MHSI_QC_FindInDBList(
                                    const MHSI_QC_SLOT_CRITERION* slot_crit,
                                    MHSI_INT_FILE_TYPE db_type,
                                    MHSI_QC_DB_SLOT** slot);

static MHSI_INT_STATUS MHSI_QC_LockSegStateMutex(void);

static MHSI_INT_STATUS MHSI_QC_UnlockSegStateMutex(void);

static MHSI_INT_STATUS MHSI_QC_LockListMutex(void);

static MHSI_INT_STATUS MHSI_QC_UnlockListMutex(void);

extern MHSI_QC_CONTEXT_MGMT g_mhsi_qc_resource_mgmt;

extern uint32_t g_mhsi_mru_file_index;

/******************************************************************************
 *  Function Name : MHSI_QC_LockCrtSlotMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex used while creating the db_slot.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_LockCrtSlotMutex(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_LockCrtSlotMutex");

    if(SYSTEMUTIL_STATUS_OK ==
                SYSTEMUTIL_THR_MutexLock(&(g_mhsi_qc_resource_mgmt.crt_slot_mutex)))
    {
        status = MHSI_INT_STATUS_OK;
    }

    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_UnlockCrtSlotMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex used while creating the db_slot.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_UnlockCrtSlotMutex(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UnlockCrtSlotMutex");

    if(SYSTEMUTIL_STATUS_OK ==
                SYSTEMUTIL_THR_MutexUnlock(&(g_mhsi_qc_resource_mgmt.crt_slot_mutex)))
    {
        status = MHSI_INT_STATUS_OK;
    }

    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_FileSlot_Reset
 *****************************************************************************/
 /*!
 *  \brief         This interface will initialise the file slots
 *
 *  \pre           Either MW has requested MHSI to Initialise or Terminate
 *
 *  \post          file slot structure is initialised to default values
 *****************************************************************************/
void MHSI_QC_FileSlot_Reset(void)
{
    uint8_t loop_index;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_Reset");
    MHSI_LOG_FN_ENTRY();

    /* Initialise File Stack */
    MHSI_StackInitialise(&f_free_mhsi_file_slot_info);

    /* Initialse File List and Push it into the stack */
    for(loop_index = 0U; loop_index < MHSI_MAXIMUM_NUMBER_OF_FILE_SLOTS; loop_index++)
    {
        /* push all the files into stack */
        if ( f_free_mhsi_file_slot_info.Push != NULL )
        {
            (f_free_mhsi_file_slot_info.Push)(&f_free_mhsi_file_slot_info,
                           &f_mhsi_file_slot_info[loop_index]);
        }
    }
}


/******************************************************************************
 *  Function Name : MHSI_QC_IsSlotInCreationState
 *****************************************************************************/
 /*!
 *  \brief         This funtion is to find out whether a slot is in creation or not
 *
 *  @param[in]     file_name - file name to bematched in the list based on db type
 *  @param[in]     db_type - type of file to add.
 *
 *  @return         Returns bool value.
 *                  Possible values are
 *                  true - if in creation state.
 *                  false - if not in creation state.
 *****************************************************************************/
bool MHSI_QC_IsSlotInCreationState(const char *file_name, MHSI_INT_FILE_TYPE db_type)
{
    MHSI_QC_DB_SLOT* list_head = NULL;
    bool db_found = (bool)true;
    bool isslotincreation = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_IsSlotInCreationState");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_LOG_ERROR(("For %s %u", file_name, db_type));

    if(MHSI_INT_STATUS_OK == MHSI_QC_LockListMutex())
    {
        file_name = file_name;
        switch(db_type)
        {
            case MHSI_INT_FILE_TYPE_EVENT:
            {
                list_head = f_mhsi_qc_event_list;
            }
            break;

            case MHSI_INT_FILE_TYPE_STRING:
            {
                list_head = f_mhsi_qc_string_list;
            }
            break;

            case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
            {
                list_head = f_mhsi_qc_rich_meta_data_string_list;
            }
            break;

            case MHSI_INT_FILE_TYPE_SERVICE:
            {
                list_head = f_mhsi_qc_service_list;
            }
            break;

            default:
            {
                MHSI_QC_LOG_ERROR(("Invalid db_type value."));
            }
            break;
        }

        while(list_head != NULL)
        {
            MHSI_QC_LOG_ERROR(("Matching File %s %u",
                        list_head->db_mgmt.file_name, list_head->segment_state));
            /* Cross check with "new" as it is default name and if any file does not
             * match with this name then check for the state of the slot
             * Return if it is in creation state
             */
            db_found = (bool)strcmp(
                                    list_head->db_mgmt.file_name,
                                    "new");

            MHSI_QC_LOG_ERROR(("Matching File DB_Found %u", db_found));
            if(db_found)
            {
                if(list_head->segment_state == MHSI_QC_SEG_STATE_CREATION)
                {
                    isslotincreation = true;
                    MHSI_QC_LOG_ERROR(("it matched with me %s %s", list_head->db_mgmt.file_name, file_name));
                    break;
                }
            }
            list_head = list_head->next;
        }
        if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockListMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockListMutex failed."));
        }
    }

    MHSI_QC_LOG_FN_EXIT(isslotincreation);
    return isslotincreation;
}


/******************************************************************************
 *  Function Name : MHSI_QC_AddToDBList
 *****************************************************************************/
 /*!
 *  @brief          Function to add db_slot into the global list.
 *
 *  @param[in]      db_type - type of file to add.
 *  @param[in]      slot - identifies the type of the database slot as
 *                              EVENT, STRING.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_AddToDBList(
                            MHSI_INT_FILE_TYPE db_type,
                            MHSI_QC_DB_SLOT* slot)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_DB_SLOT* list_head = NULL;
    MHSI_QC_DB_SLOT** list_ptr = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_AddToDBList");
    MHSI_QC_LOG_FN_ENTRY();

    if(MHSI_INT_STATUS_OK == MHSI_QC_LockListMutex())
    {

        if(MHSI_INT_FILE_TYPE_EVENT == db_type)
        {
            list_head = f_mhsi_qc_event_list;
            list_ptr = &f_mhsi_qc_event_list;
        }

        else
        if(MHSI_INT_FILE_TYPE_STRING == db_type)
        {
            list_head = f_mhsi_qc_string_list;
            list_ptr = &f_mhsi_qc_string_list;
        }

        else
        if(MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING== db_type)
        {
            list_head = f_mhsi_qc_rich_meta_data_string_list;
            list_ptr = &f_mhsi_qc_rich_meta_data_string_list;
        }

        else
        if(MHSI_INT_FILE_TYPE_SERVICE == db_type)
        {
            list_head = f_mhsi_qc_service_list;
            list_ptr = &f_mhsi_qc_service_list;
        }

        else
        {
            MHSI_QC_LOG_ERROR(("Invalid db_type value."));
        }

        if(list_ptr != NULL)
        {
            while(list_head != NULL)
            {
                list_ptr = &(list_head->next);
                list_head = list_head->next;
            }

            *list_ptr = slot;
            slot->next = NULL;

            status = MHSI_INT_STATUS_OK;
        }

        if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockListMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockListMutex failed."));
             status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    else
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_LockListMutex failed."));
         status = MHSI_INT_STATUS_NOT_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/******************************************************************************
 *  Function Name : MHSI_QC_FindInDBList
 *****************************************************************************/
 /*!
 *  @brief          Function to find the db_slot in global dblist.
 *
 *  @param[in]      slot_crit - pointer to the structure holding the criterion
 *                              based on which the database is to be located.
 *  @param[in]      db_type - identifies the type of the database slot as
 *                            EVENT, STRING.
 *  @param[out]     slot - pointer to the slot which is to be added to the
 *                            list.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_FindInDBList(
                                    const MHSI_QC_SLOT_CRITERION* slot_crit,
                                    MHSI_INT_FILE_TYPE db_type,
                                    MHSI_QC_DB_SLOT** slot)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_DB_SLOT* list_head = NULL;
    bool flag = false;
    char *substring = NULL;
    char lang_used_crit[MHSI_QC_ISO_LANGUAGE_CODE_NUMBER_CHARS] ={0};
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    char *p = NULL;
    char preferred_lang[MHSI_QC_ISO_LANGUAGE_CODE_NUMBER_CHARS] ={0};
    char lang[MHSI_QC_ISO_LANGUAGE_CODE_NUMBER_CHARS] ={0};
#endif
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FindInDBList");
    MHSI_QC_LOG_FN_ENTRY();

#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    MHSI_CC_IFToQC_GetPrefLanguage(preferred_lang);
    strncpy(lang,(const char*)preferred_lang,MHSI_QC_ISO_LANGUAGE_CODE_NUMBER_CHARS - 1);
    lang[MHSI_QC_ISO_LANGUAGE_CODE_NUMBER_CHARS - 1] = 0U;
#endif

    if(MHSI_INT_STATUS_OK == MHSI_QC_LockListMutex())
    {
        do
        {
            switch(db_type)
            {
                case MHSI_INT_FILE_TYPE_EVENT:
                {
                    list_head = f_mhsi_qc_event_list;
                }
                break;

                case MHSI_INT_FILE_TYPE_STRING:
                {
                    list_head = f_mhsi_qc_string_list;
                }
                break;

                case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
                {
                    list_head = f_mhsi_qc_rich_meta_data_string_list;
                }
                break;

                case MHSI_INT_FILE_TYPE_SERVICE:
                {
                    list_head = f_mhsi_qc_service_list;
                }
                break;

                default:
                {
                    MHSI_QC_LOG_ERROR(("Invalid db_type value."));
                }
                break;
            }

            *slot = (void*)NULL;

            switch(slot_crit->scour_crit)
            {
                case MHSI_QC_SCOUR_CRITERION_START:
                case MHSI_QC_SCOUR_CRITERION_END:
                {
                    MHSI_QC_LOG_FATAL(("Invalid Request Type "));
                }
                break;

                case MHSI_QC_SCOUR_CRITERION_KEY:
                {
                    while(list_head != NULL)
                    {
                        MHSI_QC_LOG_INFO2(("FN %s S %u E %u P %u S %u K %u RK %u",
                                    list_head->db_mgmt.file_name,
                                    list_head->db_mgmt.start_date_time,
                                    list_head->db_mgmt.end_date_time,
                                    list_head->prep_state,
                                    list_head->segment_state,
                                    list_head->db_mgmt.key_start,
                                    slot_crit->db_crit.key));
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
                        /* Added below condition to check correct lang db as per box language */
                        if(db_type == MHSI_INT_FILE_TYPE_STRING)
                        {
                            p = strstr(list_head->db_mgmt.file_name,lang);
                            if(p == NULL)
                            {
                                list_head = list_head->next;
                                continue;
                            }
                        }
#endif
                        if((MHSI_CFG_IsDefaultLangStringDbToBeCollected() == true) &&
                           (db_type == MHSI_INT_FILE_TYPE_STRING))
                        {
                            if (slot_crit->lang_crit == MHSI_QC_LANG_CRITERION_DEFAULT_LANG)
                            {
                                MHSI_CC_IFToQC_GetDefaultLanguage(lang_used_crit);
                            }
                            else
                            {
                                MHSI_CC_IFToQC_GetPrefLanguage(lang_used_crit);
                            }
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                            if (EOK != strstr_s(list_head->db_mgmt.file_name, MHSI_MAX_FILE_NAME_LENGTH, lang_used_crit, MHSI_QC_ISO_LANGUAGE_CODE_NUMBER_CHARS, &substring))
#else
                            substring = strstr(list_head->db_mgmt.file_name, lang_used_crit);
                            if(substring == NULL)
#endif
                            {
                                list_head = list_head->next;
                                continue;
                            }
                        }

                        if (IS_KEY_WITHIN_SEGMENT_BOUNDARY(slot_crit->db_crit.key,
                                                         list_head->db_mgmt.key_start,
                                                         list_head->db_mgmt.key_end,
                                                         db_type))
                        {
                            *slot = (void*)list_head;
                            break;
                        }

                        list_head = list_head->next;
                    }
                }
                break;

                case MHSI_QC_SCOUR_CRITERION_DATE_TIME:
                {
                    while(list_head != NULL)
                    {
                        MHSI_QC_LOG_INFO2(("FN %s S %u E %u P %u S %u RS %u",
                                    list_head->db_mgmt.file_name,
                                    list_head->db_mgmt.start_date_time,
                                    list_head->db_mgmt.end_date_time,
                                    list_head->prep_state,
                                    list_head->segment_state,
                                    slot_crit->db_crit.date_time));
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
                        /* Added below condition to check correct lang db as per box language */
                        if(db_type == MHSI_INT_FILE_TYPE_STRING)
                        {
                            p = strstr(list_head->db_mgmt.file_name,lang);
                            if(p == NULL)
                            {
                                list_head = list_head->next;
                                continue;
                            }
                        }
#endif
                        if((MHSI_CFG_IsDefaultLangStringDbToBeCollected() == true) &&
                           (db_type == MHSI_INT_FILE_TYPE_STRING))
                        {
                            if (slot_crit->lang_crit == MHSI_QC_LANG_CRITERION_DEFAULT_LANG)
                            {
                                MHSI_CC_IFToQC_GetDefaultLanguage(lang_used_crit);
                            }
                            else
                            {
                                MHSI_CC_IFToQC_GetPrefLanguage(lang_used_crit);
                            }
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                            if (EOK != strstr_s(list_head->db_mgmt.file_name, MHSI_MAX_FILE_NAME_LENGTH, lang_used_crit, MHSI_QC_ISO_LANGUAGE_CODE_NUMBER_CHARS, &substring))
#else
                            substring = strstr(list_head->db_mgmt.file_name, lang_used_crit);
                            if(substring == NULL)
#endif
                            {
                                list_head = list_head->next;
                                continue;
                            }
                        }

                        if((list_head->db_mgmt.start_date_time
                                               <= slot_crit->db_crit.date_time) &&
                            (list_head->db_mgmt.end_date_time
                                                >= slot_crit->db_crit.date_time))
                        {
                            *slot = (void*)list_head;
                            g_mhsi_mru_file_index = list_head->db_mgmt.file_index;
                            break;
                        }
                        list_head = list_head->next;
                    }
                }
                break;

                case MHSI_QC_SCOUR_CRITERION_INDEX:
                {
                    while(list_head != NULL)
                    {
                        MHSI_QC_LOG_INFO2(("FN %s S %u E %u P %u S %u I %u RI %u",
                                    list_head->db_mgmt.file_name,
                                    list_head->db_mgmt.start_date_time,
                                    list_head->db_mgmt.end_date_time,
                                    list_head->prep_state,
                                    list_head->segment_state,
                                    list_head->db_mgmt.file_index,
                                    slot_crit->db_crit.file_index));
                        if(list_head->db_mgmt.file_index
                                                   == slot_crit->db_crit.file_index)
                        {
                            *slot = (void*)list_head;
                            break;
                        }

                        list_head = list_head->next;
                    }
                }
                break;

                default:
                break;

            }

            if(NULL != *slot)
            {
                status = MHSI_INT_STATUS_OK;
            }

            else
            {
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }while(flag);

        if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockListMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockListMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }
    else
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_LockListMutex failed."));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_RemoveFromDBList
 *****************************************************************************/
 /*!
 *  @brief          Remove the db_slot from the global dblist.
 *
 *  @param[in]      file_name - filename of the Database to be removed from
 *                              list.
 *  @param[in]      db_type - identifies the type of the database slot as
 *                              EVENT, STRING.
 *  @param[in]      release_direct = release slot only, release file also if the slot is not in
 *                  creation state. If this is true, it means that the segment state is not
 *                  required to modify. Can irectly go and delete slot and file.
 *  @param[in]      file_slot_already_present - its nothing but the file with the same information
 *                  as in our slots has been returned by CC as the request could be either
 *                  earlier to the start date time of 1st DB's or after the end date time of
 *                  last DB. So, the duplicate slot only to be removed not the file
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_RemoveFromDBList(
                                         MHSI_INT_FILE_TYPE db_type,
                                         const char* file_name,
                                         bool release_direct,
                                         bool file_slot_already_present)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_DB_SLOT* list_head = NULL;
    MHSI_QC_DB_SLOT* slot = NULL;
    MHSI_QC_DB_SLOT** head_list_ptr = NULL;
    bool db_not_found = (bool)true;
    bool flag = false;
    bool go_for_remove_slot = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_RemoveFromDBList");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_LOG_INFO1(("db_type: %u | file_name: %s",
                       db_type,
                       file_name));

    if(MHSI_INT_STATUS_OK == MHSI_QC_LockListMutex())
    {
        do
        {
            if(!(file_name))
            {
                MHSI_QC_LOG_ERROR(("file_name is Null."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            switch(db_type)
            {
                case MHSI_INT_FILE_TYPE_EVENT:
                {
                    list_head = f_mhsi_qc_event_list;
                    head_list_ptr = &f_mhsi_qc_event_list;
                }
                break;

                case MHSI_INT_FILE_TYPE_STRING:
                {
                    list_head = f_mhsi_qc_string_list;
                    head_list_ptr = &f_mhsi_qc_string_list;
                }
                break;

                case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
                {
                    list_head = f_mhsi_qc_rich_meta_data_string_list;
                    head_list_ptr = &f_mhsi_qc_rich_meta_data_string_list;
                }
                break;

                case MHSI_INT_FILE_TYPE_SERVICE:
                {
                    list_head = f_mhsi_qc_service_list;
                    head_list_ptr = &f_mhsi_qc_service_list;
                }
                break;

                default:
                {
                    MHSI_QC_LOG_ERROR(("Invalid db_type value."));
                }
                break;
            }

            if(NULL == head_list_ptr)
            {
                MHSI_QC_LOG_ERROR(("head_list_ptr NULL."));
                break;
            }

            while(list_head != NULL)
            {
                MHSI_QC_LOG_INFO2(("list_head->db_mgmt.file_name: %s",
                                list_head->db_mgmt.file_name));

                db_not_found = (bool)strcmp(
                                        list_head->db_mgmt.file_name,
                                        file_name);

                if(!db_not_found)
                {
                    /* This is to remove slot of the file which is created next to the actual one */
                    /* The below code identifies and removes the exact duplicate slot only */
                    /* becoz the actual slot is in list first and then the duplicate with only file name */
                    if(file_slot_already_present &&
                                (list_head->segment_state > MHSI_QC_SEG_STATE_CREATION))
                    {
                        go_for_remove_slot = false;
                    }
                    else
                    {
                        go_for_remove_slot = true;
                    }
                    if(go_for_remove_slot)
                    {
                        if(!release_direct)
                        {
                            status = MHSI_QC_ChangeSegState(
                                                &(list_head->segment_state),
                                                MHSI_QC_SEG_STATE_RELEASE,
                                                &(list_head->user_count),
                                                &(list_head->awaiting_release));
                        }
                        else
                        {
                            status = MHSI_INT_STATUS_OK;
                            MHSI_QC_LOG_INFO1(("Its a direct release remove slot %u",
                                            list_head->segment_state));
                        }

                        if(MHSI_INT_STATUS_OK == status)
                        {
                            if(NULL == slot)
                            {
                                slot = list_head;
                                list_head = list_head->next;
                                *head_list_ptr = list_head;
                            }

                            else
                            {
                                slot->next = list_head->next;
                                slot = list_head;
                            }
                            if(!release_direct)
                            {
                                status = MHSI_QC_FinaliseStmt(db_type, slot);

                                if(MHSI_INT_STATUS_OK != status)
                                {
                                    MHSI_QC_LOG_ERROR(("MHSI_QC_FinaliseStmt Failed."));
                                    break;
                                }

                                (void)SYSTEMUTIL_THR_MutexDestroy(
                                                              &(slot->db_mutex));


                                /*
                                 *  The Grid Cache is emptied every time an Event segment is
                                 *  released for an update.
                                 */

                                (void)MHSI_QC_PurgeGridCache();

                            }
                            if((!file_slot_already_present) && (slot->segment_state > MHSI_QC_SEG_STATE_CREATION))
                            {
                                (void)MHSI_CC_IFToQC_ReleaseFile(file_name);
                            }
                            memset(slot, 0, sizeof(MHSI_QC_DB_SLOT));
                            (f_free_mhsi_file_slot_info.Push)
                                    (&f_free_mhsi_file_slot_info, slot);
                            MHSI_QC_LOG_INFO1(("%s released.",file_name));

                        }

                        else
                        if(MHSI_INT_STATUS_ASYNC == status)
                        {
                            MHSI_QC_LOG_WARN(("%s is under execution;"
                            "to be released asynchronously",file_name));
                        }

                        else
                        {
                            MHSI_QC_LOG_ERROR(("Misdemeanour."));
                        }
                        break;
                    }
                }
                slot = list_head;
                list_head = list_head->next;
            }

        }while(flag);

        if(db_not_found)
        {
            MHSI_QC_LOG_WARN(("File %s not found in DB list. Probably not accessed by QC at all or already removed.", file_name));
            /* It is safe to return status as OK as the file anyway is already removed or not accessed */
            status = MHSI_INT_STATUS_OK;
        }

        if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockListMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockListMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_LocateDatabase
 *****************************************************************************/
 /*!
 *  @brief          Locates the database from the global db_slot list.
 *                  On successful location, the state of the slot is set to
 *                  MHSI_QC_SEG_STATE_EXEC to mark it as being under execution.
 *
 *  @param[in]      slot_crit - pointer to the structure holding the criterion
 *                              based on which the database is to be located.
 *  @param[in]      db_type - identifies the type of the database slot as
 *                            EVENT, STRING.
 *  @param[out]     db_slot - pointer to the slot which is to be added to the
 *                            list.
 *
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_LocateDatabase(
                                    const MHSI_QC_SLOT_CRITERION* slot_crit,
                                    MHSI_INT_FILE_TYPE db_type,
                                    MHSI_QC_DB_SLOT** db_slot)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_LocateDatabase");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        status = MHSI_QC_FindInDBList(
                                slot_crit,
                                db_type,
                                db_slot);

        if((MHSI_INT_STATUS_OK == status) && ((*db_slot)->segment_state))
        {
            status = MHSI_QC_ChangeSegState(
                                        &((*db_slot)->segment_state),
                                        MHSI_QC_SEG_STATE_EXEC,
                                        &((*db_slot)->user_count),
                                        &((*db_slot)->awaiting_release));
            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ChangeSegState failed."));
                *db_slot = NULL;
                break;
            }
        }
        else
        {
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_DeleteDBList
 *****************************************************************************/
 /*!
 *  @brief          Delete the complete global db_list.
 *
 *  @param[in]      db_type - identifies the type of the database slot as
 *                            EVENT, STRING.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_DeleteDBList(MHSI_INT_FILE_TYPE db_type,
                                     MHSI_INT_STATUS delete_status_req)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_DB_SLOT* list_head = NULL;
    bool async = (bool)false;
    bool awaiting_rel = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_DeleteDBList");
    MHSI_QC_LOG_FN_ENTRY();

        switch(db_type)
        {
            case MHSI_INT_FILE_TYPE_EVENT:
            {
                list_head = f_mhsi_qc_event_list;
            }
            break;

            case MHSI_INT_FILE_TYPE_STRING:
            {
                list_head = f_mhsi_qc_string_list;
            }
            break;

            case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
            {
                list_head = f_mhsi_qc_rich_meta_data_string_list;
            }
            break;

            case MHSI_INT_FILE_TYPE_SERVICE:
            {
                list_head = f_mhsi_qc_service_list;
            }
            break;


            default:
            {
                MHSI_QC_LOG_ERROR(("Invalid db_type value."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            break;
        }

        while(list_head)
        {
            /* ULive01465718
                       * Ok comes when CC asked for full update
                       * memory not availabel coems when QC wants memory for decompresing a new file
                       * So, when Qc asks the particular new file will be in creation state,
                       * so we should consider that file. thats why there is a condition
                       */
            if((delete_status_req == MHSI_INT_STATUS_OK) ||
               ((delete_status_req == MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE) &&
                (list_head->segment_state != MHSI_QC_SEG_STATE_CREATION)))
            {
                MHSI_QC_LOG_INFO1(("File to delete %s", list_head->db_mgmt.file_name));
                awaiting_rel = list_head->awaiting_release;

                /* MHSI_QC_RemoveFromDBList clears and pops the DB slot.
                 * Hence lock create slot mutex so that if a creation is in progress,
                 * it completes before we try to remove it.
                 */
                (void)MHSI_QC_LockCrtSlotMutex();

                status = MHSI_QC_RemoveFromDBList(db_type,
                                            list_head->db_mgmt.file_name,
                                            (bool)false,
                                            (bool)false);

                (void)MHSI_QC_UnlockCrtSlotMutex();

                if(MHSI_INT_STATUS_OK == status)
                {
                    /* list will be modified, so head_ptr modified */
                    switch(db_type)
                    {
                        case MHSI_INT_FILE_TYPE_EVENT:
                        {
                            list_head = f_mhsi_qc_event_list;
                        }
                        break;

                        case MHSI_INT_FILE_TYPE_STRING:
                        {
                            list_head = f_mhsi_qc_string_list;
                        }
                        break;

                        case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
                        {
                            list_head = f_mhsi_qc_rich_meta_data_string_list;
                        }
                        break;

                        case MHSI_INT_FILE_TYPE_SERVICE:
                        {
                            list_head = f_mhsi_qc_service_list;
                        }
                        break;

                        default:
                        {
                        }
                        break;
                    }
                }

                else
                if(MHSI_INT_STATUS_ASYNC == status)
                {
                    async = (bool)true;
                    if(delete_status_req == MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE)
                    {
                        MHSI_QC_LOG_ERROR(("Memory Not Available for this file"));
                        if((!awaiting_rel) && (list_head->awaiting_release))
                        {
                            MHSI_QC_LOG_ERROR(("So move to awaiting false"));
                            list_head->awaiting_release = false;
                            async = false;
                        }
                    }
                    else
                    {
                        /* ULive01465718 - capture the async files to be released and release it afterwards */
                        if(list_head->awaiting_release)
                        {
                            MHSI_QC_LOG_INFO1(("Going for MHSI_QC_AddFileToAsyncList"));
                            MHSI_QC_AddFileToAsyncList(
                                                    list_head->db_mgmt.file_name,
                                                    db_type);

                            MHSI_QC_LOG_INFO1(("Gone for MHSI_QC_AddFileToAsyncList\n"));
                        }
                        else
                        {
                            MHSI_QC_LOG_ERROR(("File cant be added to async list await %u type %u nm %s",
                                                list_head->awaiting_release,
                                                db_type,
                                                list_head->db_mgmt.file_name));
                        }
                    }
                    list_head = list_head->next;
                }

                else
                if(MHSI_INT_STATUS_NOT_OK == status)
                {
                    status = MHSI_INT_STATUS_OK;
                    MHSI_QC_LOG_ERROR(("%s could not be released.",
                                        list_head->db_mgmt.file_name));
                    break;
                }

                else
                {
                    status = status;        /* To deal with Klocwork */
                }
            }
            else
            {
                MHSI_QC_LOG_INFO1(("##########################\n"));
                MHSI_QC_LOG_INFO1(("File to delete %s but in Creation state %u %u",
                            list_head->db_mgmt.file_name,
                            list_head->segment_state,
                            list_head->prep_state));
                list_head = list_head->next;
            }
        }

        if(MHSI_INT_STATUS_NOT_OK != status)
        {
            if(async)
            {
                MHSI_QC_LOG_WARN(("One or more database segments to "
                                "be released asynchronously."));
                status = MHSI_INT_STATUS_ASYNC;
            }
        }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/******************************************************************************
 *  Function Name : MHSI_QC_ChangeSegState
 *****************************************************************************/
 /*!
 *  @brief          This function is used to set the state of a database
 *                  segment to -
 *                  MHSI_QC_SEG_STATE_IDLE - if the database is not in use.
 *                  MHSI_QC_SEG_STATE_EXEC - if the database is under execution.
 *                  MHSI_QC_SEG_STATE_RELEASE - if the database is slated for
 *                                              release to facilitate an update.
 *
 *  @param[in/out]  state - the state of the database slot.
 *  @param[in]      intended_state - the state to which the database slot is
 *                                   to be switched.
 *  @param[in/out]  exec_count - a count of the number of users operating on
 *                               database.
 *  @param[in/out]  awaiting_release - indicates if the database is due for
 *                                     an update.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_ChangeSegState(
                            MHSI_QC_SEGMENT_STATE* state,
                            MHSI_QC_SEGMENT_STATE intended_state,
                            uint8_t* exec_count,
                            bool* awaiting_release)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ChangeSegState");

    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_LOG_INFO1(("state:%d | intended:%d | "
                       "exec_count:%d | await_rel:%d ",*state,
                       intended_state, *exec_count,*awaiting_release));
    do
    {
        if(NULL == state)
        {
            MHSI_QC_LOG_ERROR(("state is NULL."));
            break;
        }

        if(NULL == exec_count)
        {
            MHSI_QC_LOG_ERROR(("exec_count is NULL."));
            break;
        }

        if(MHSI_INT_STATUS_OK != MHSI_QC_LockSegStateMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockSegStateMutex failed."));
            break;
        }

        switch(*state)
        {
            case MHSI_QC_SEG_STATE_CREATION:
            {
                /* If the file is in creation state and if the same file is
                 * asked to release then it should be sent as ASYNC
                 * and releasing this file should be handled as below
                 * If the request is by QC itself for gaining memory then the
                 * awaiting release should be set back to false, as the file
                 * should nto be release
                 * If teh request is by CC then the file should be released,
                 * this can happen when CC asks for replecement of the same
                 * segment. So, it should be added to the async list of QC which
                 * should be croass verified and released after create slot call
                 */
                if(MHSI_QC_SEG_STATE_RELEASE == intended_state)
                {
                    *awaiting_release = (bool)true;
                    status = MHSI_INT_STATUS_ASYNC;
                }
            }
            break;

            case MHSI_QC_SEG_STATE_IDLE:
            {
                if(MHSI_QC_SEG_STATE_EXEC == intended_state)
                {
                    if((bool)false == *awaiting_release)
                    {
                        (*exec_count)++;
                        *state = intended_state;
                        status = MHSI_INT_STATUS_OK;
                    }
                }

                else
                if(MHSI_QC_SEG_STATE_IDLE == intended_state)
                {
                    *state = intended_state;
                    *exec_count = (uint8_t)0;
                    status = MHSI_INT_STATUS_OK;
                }

                else
                if(MHSI_QC_SEG_STATE_RELEASE == intended_state)
                {
                    *state = intended_state;
                    status = MHSI_INT_STATUS_OK;
                }

                else
                {
                    status = MHSI_INT_STATUS_NOT_OK;
                }
            }
            break;

            case MHSI_QC_SEG_STATE_EXEC:
            {
                if(MHSI_QC_SEG_STATE_EXEC == intended_state)
                {
                    if((bool)false == *awaiting_release)
                    {
                        (*exec_count)++;
                        status = MHSI_INT_STATUS_OK;
                    }
                    else
                    {
                        /* return Busy so that caller will take care whether to
                         * wait for the file or not
                         */
                        status = MHSI_INT_STATUS_BUSY;
                    }
                }

                else
                if(MHSI_QC_SEG_STATE_IDLE == intended_state)
                {
                    (*exec_count)--;

                    if((uint8_t)0 == *exec_count)
                    {
                        if((bool)true == *awaiting_release)
                        {
                            *state = MHSI_QC_SEG_STATE_RELEASE;
                        }

                        else
                        {
                            *state = intended_state;
                        }
                    }

                    status = MHSI_INT_STATUS_OK;
                }

                else
                if(MHSI_QC_SEG_STATE_RELEASE == intended_state)
                {
                    *awaiting_release = (bool)true;
                    status = MHSI_INT_STATUS_ASYNC;
                }

                else
                {
                    status = MHSI_INT_STATUS_NOT_OK;
                }
            }
            break;

            case MHSI_QC_SEG_STATE_RELEASE:
            {
                if(MHSI_QC_SEG_STATE_RELEASE == intended_state)
                {
                    status = MHSI_INT_STATUS_OK;
                }

                else
                {
                    if(*awaiting_release)
                    {
                        /* return Busy so that caller will take care whether to
                         * wait for the file or not
                         */
                        status = MHSI_INT_STATUS_BUSY;
                    }
                    else
                    {
                        status = MHSI_INT_STATUS_NOT_OK;
                    }
                }
            }
            break;

            default:
            {
                MHSI_QC_LOG_ERROR(("Unknown State."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            break;
        }

        if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockSegStateMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockSegStateMutex failed."));
            break;
        }

    }while(flag);

    MHSI_QC_LOG_INFO2(("state:%d | intended_state:%d | "
                       "exec_count:%d | awaiting_release:%d | "
                       "status:%u",*state,intended_state,
                       *exec_count,*awaiting_release,status));

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/******************************************************************************
 *  Function Name : MHSI_QC_LockDBMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex used while creating the db_slot.
 *
 *  @param[in]      db_mutex - The mutex to be locked.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_LockDBMutex(
                                SYSTEMUTIL_THR_Mutex_t* db_mutex)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_LockDBMutex");

    if(SYSTEMUTIL_STATUS_OK ==
                SYSTEMUTIL_THR_MutexLock(db_mutex))
    {
        status = MHSI_INT_STATUS_OK;
    }

    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_UnlockDBMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex used while creating the db_slot.
 *
 *  @param[in]      db_mutex - The mutex to be unlocked.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_UnlockDBMutex(
                                SYSTEMUTIL_THR_Mutex_t* db_mutex)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UnlockDBMutex");

    if(SYSTEMUTIL_STATUS_OK ==
                SYSTEMUTIL_THR_MutexUnlock(db_mutex))
    {
        status = MHSI_INT_STATUS_OK;
    }

    return status;
}


/******************************************************************************
 *  Function Name : MHSI_QC_LockSegStateMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex that is used to lock the segments [ie., db_slots]
 *                  before any query operation is performed.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_LockSegStateMutex(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_LockSegStateMutex");

    if(SYSTEMUTIL_STATUS_OK ==
                SYSTEMUTIL_THR_MutexLock(&(g_mhsi_qc_resource_mgmt.seg_state_mutex)))
    {
        status = MHSI_INT_STATUS_OK;
    }

    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_UnlockSegStateMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex that is used to unlock the segments [ie., db_slots]
 *                  after any query operation is performed.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_UnlockSegStateMutex(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UnlockSegStateMutex");

    if(SYSTEMUTIL_STATUS_OK ==
                SYSTEMUTIL_THR_MutexUnlock(&(g_mhsi_qc_resource_mgmt.seg_state_mutex)))
    {
        status = MHSI_INT_STATUS_OK;
    }

    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_LockChkVarMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex used on those databases that is initialised only
 *                  once [eg: SLT & Group]
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_LockChkVarMutex(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_LockChkVarMutex");

    if(SYSTEMUTIL_STATUS_OK ==
                SYSTEMUTIL_THR_MutexLock(&(g_mhsi_qc_resource_mgmt.chk_var_mutex)))
    {
        status = MHSI_INT_STATUS_OK;
    }

    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_UnlockChkVarMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex used on those databases that is initialised only
 *                  once [eg: SLT & Group]
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_UnlockChkVarMutex(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UnlockChkVarMutex");

    if(SYSTEMUTIL_STATUS_OK ==
                SYSTEMUTIL_THR_MutexUnlock(&(g_mhsi_qc_resource_mgmt.chk_var_mutex)))
    {
        status = MHSI_INT_STATUS_OK;
    }

    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_LockListMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex used on those databases that is initialised only
 *                  once [eg: SLT & Group]
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_LockListMutex(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_LockListMutex");

    if(SYSTEMUTIL_STATUS_OK ==
                SYSTEMUTIL_THR_MutexLock(&(g_mhsi_qc_resource_mgmt.list_mutex)))
    {
        status = MHSI_INT_STATUS_OK;
    }

    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_UnlockListMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex used on those databases that is initialised only
 *                  once [eg: SLT & Group]
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_UnlockListMutex(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UnlockListMutex");

    if(SYSTEMUTIL_STATUS_OK ==
                SYSTEMUTIL_THR_MutexUnlock(&(g_mhsi_qc_resource_mgmt.list_mutex)))
    {
        status = MHSI_INT_STATUS_OK;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_DBErrorMsg
 ******************************************************************************/
 /*!
 *  @brief          Returns the last error value on corresponding db.
 *
 *  @param[in]      db_handle - handle of the database.
 *
 *  @return         error message
 ******************************************************************************/
const char* MHSI_QC_DBErrorMsg(DBENGINE_API_DbContext *db_handle)
/******************************************************************************/
{
    char *errmsg;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_DBErrorMsg");

    (void)DBENGINE_API_Errmsg(db_handle, &errmsg);

#if defined(MHSI_SUPRESS_DBENGINE_ERROR)
    MHSI_QC_LOG_ERROR(("DBENGINE_Errmsg: %s", errmsg));
    (void)DBENGINE_API_Free(errmsg);
    errmsg = "";
#endif

    return errmsg;
}
/*******************************************************************************
 *  Function Name : MHSI_QC_DB_ExecPrepStmt
 ******************************************************************************/
 /*!
 *  @brief          Execute any SQL Prepared Statement,
 *                  Return the values particular to column type
 *
 *  @param[in]      pPrepStmt - pointer to prepared statement.
 *  @param[in]      pArg - input argument that is returned in callback.
 *  @param[in]      results - number of results found.
 *  @param[in]      xCallback - registered callback function.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_DB_ExecPrepStmt(
                            DBENGINE_API_Stmt *pPrepStmt,
                            void *pArg,
                            void *results,
                            MHSI_QC_DB_PrepStmtCallBack xCallBack)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    /*Caution: this function uses 600 bytes stack for local variables*/
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    int i = 0;
    uint32_t nCol = 0U;
    char *azVals[MAX_COLUMNS_PER_TABLE] = {0}; /*assuming number of columns
                                                   per table doesn't exceed 50
                                                   */
    int32_t izVals[MAX_COLUMNS_PER_TABLE] = {0};
    int32_t azLen[MAX_COLUMNS_PER_TABLE] = {0};
    DBENGINE_API_ColType col_type;
    DBENGINE_API_Stmt *pStmt = pPrepStmt;
    bool flag = true;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_DB_ExecPrepStmt");
    MHSI_QC_LOG_FN_ENTRY();

    pArg = pArg;
    results = results;

    (void)DBENGINE_API_CountColumns(pStmt, &nCol);
    if(nCol >= (uint32_t)MAX_COLUMNS_PER_TABLE)
    {
        flag = false;
        MHSI_QC_LOG_ERROR(("Number of columns in table are more than expected: %u", nCol));
    }

    while (flag)
    {
        db_status = DBENGINE_API_Step(pStmt);

        if (db_status == DBENGINE_API_STATUS_ROW)
        {
            for (i = 0; i < (int32_t)nCol; i++)
            {
                (void)DBENGINE_API_ColumnType(pStmt, i, &col_type);

                switch (col_type)
                {
                    case DBENGINE_API_ColTypeInteger:
                    {
                        (void)DBENGINE_API_ColumnInt(pStmt, i, &izVals[i]);
                    }
                    break;

                    case DBENGINE_API_ColTypeText:
                    {

                     /* In order to support UTF-16 Big Endian encoded DB (eg hindi string DB) in IBSI
                      * extarcting as a blob so that interpretation will happen only at higher level */
#ifndef ENABLE_IBSI_SUPPORT
                        (void)DBENGINE_API_ColumnText(pStmt, i, &azVals[i]);
#else
                        (void)DBENGINE_API_ColumnBlob(pStmt, i, (DBENGINE_API_Blob*)&azVals[i]);
#endif
                        (void)DBENGINE_API_ColumnBytes(pStmt, i, (int*)&azLen[i]);
                    }
                    break;

                    case DBENGINE_API_ColTypeBlob:
                    {
                        (void)DBENGINE_API_ColumnBlob(pStmt, i,
                                            (DBENGINE_API_Blob*)&azVals[i]);
                        (void)DBENGINE_API_ColumnBytes(pStmt, i, (int*)&azLen[i]);
                    }
                    break;

                    case DBENGINE_API_ColTypeNull:
                    {
                        izVals[i] = 0;
                    }
                    break;
                    case DBENGINE_API_ColTypeFloat:
                    {
                        MHSI_QC_LOG_INFO1(("unused col_type: %d", col_type));
                    }
                    break;

                    default :
                    {
                        MHSI_QC_LOG_ERROR(("unknown col_type: %d", col_type));
                    }
                    break;
                }
            }

            if (xCallBack)
            {
                status = xCallBack(pArg, (int32_t)nCol, (const char**)azVals,
                                        azLen, izVals, results);

#if defined(MHSI_SUPRESS_DBENGINE_ERROR)
                /*
                 * To free  the memory that is allocated by DBENGINE, only in
                 * case of FUSION
                 */
                for (i = 0; i < (int32_t)nCol; i++)
                {
                    (void)DBENGINE_API_ColumnType(pStmt, i, &col_type);
                    if (col_type == DBENGINE_API_ColTypeText)
                    {
                        (void)DBENGINE_API_Free(azVals[i]);
                    }
                }
#endif
                if (MHSI_INT_STATUS_OK != status)
                {
                    (void)DBENGINE_API_Reset(pStmt); /*reset don't finalise*/
                    status = MHSI_INT_STATUS_OK;
                    break;
                }
            }
        }
        else if (db_status == DBENGINE_API_STATUS_DONE)
        {
            (void)DBENGINE_API_Reset(pStmt); /*reset don't finalise*/
            status = MHSI_INT_STATUS_OK;
            break;
        }
        else
        {
            MHSI_QC_LOG_ERROR(("DBENGINE_API_Step failed 0x%08X", db_status));
            (void)DBENGINE_API_Reset(pStmt); /*reset don't finalise -
                                                  retain the status & return*/
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);

    return status;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_CreateSlot
 ******************************************************************************/
 /*!
 *  @brief          Function to create the db_slot a fresh if not exists.
 *                  QC should get free slot first and then add to Db list, then go to CC for
 *                  file. If the file request is success, then Open the DB file and then Initialize
 *                  the Mutex. And then only update the information to the slot and move the
 *                  state to Exec. If the information is updated with out init of Mutex, Box
 *                  crashes if the request comes ofr the same file by other thread.
 *
 *  @param[in]      db_type - type of the database.
 *  @param[out]     db_slot - pointer to output db_slot.
 *  @param[in]      slot_crit - slot criteria.
 *  @param[in]      file_info - structure holding file information.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_CreateSlot(
                                    MHSI_INT_FILE_TYPE db_type,
                                    MHSI_QC_DB_SLOT** db_slot,
                                    const MHSI_QC_SLOT_CRITERION* slot_crit,
                                    MHSI_CC_FILE_INFO* file_info)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_GET_FILE get_file_info = {0U};
    MHSI_CC_FILE_INFO file_information = {0U};
    MHSI_CC_FILE_INFO* file = file_info;
    MHSI_QC_SLOT_CRITERION slot_crit_loc;
    MHSI_QC_DB_SLOT* db_slot_loc = NULL;
    bool mutex_locked = (bool)false;
    bool release_triggered = (bool)false;
    bool flag = false;
    bool file_slot_already_present = false;
    char tmp_filename[MHSI_MAX_FILE_NAME_LENGTH] = {0};

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_CreateSlot");
    MHSI_QC_LOG_FN_ENTRY();

    /*
     * This lock is added to avoid problems when two threads request same / 
     * different file at a time. This makes the order of execution sequential.
     */

    if(MHSI_LockFileAcessMutex() != MHSI_INT_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Locking the File Acces Mutex"));
    }

    do
    {
        if(MHSI_INT_STATUS_OK != MHSI_QC_LockCrtSlotMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockCrtSlotMutex failed."));
            break;
        }

        mutex_locked = (bool)true;

        /*
         * The creation of database slots is serialised using the CrtSlot mutex.
         *
         * A task 'A' would try to locate the database, and on failure proceed
         * to create the slot.
         *
         * Whilst task 'A' proceeds, a second task, say task 'B' looking to
         * create a slot would be pending on the mutex.
         *
         * Once task 'A' is through and task 'B' locks the mutex, if task 'B'
         * were to be looking for the database added to the list by task 'A',
         * it would readily be able to locate it without attempting a second
         * open operation on the database. If, however, task 'B' needs to
         * operate on a different database, it would go on and try to add the
         * required database to the list.
         *
         */

        status = MHSI_QC_LocateDatabase(
                                        slot_crit,
                                        db_type,
                                        db_slot);

        if(MHSI_INT_STATUS_OK == status)
        {
            break;
        }

        file_information.decompressed_filename = tmp_filename;

        /* unlock create slot mutex because there might be deadlock situation with the
           file list mutex during MHSI_CC_IFToQC_GetFile and create slot mutex.
           e.g. if Service update occurs, in updation callback "MHSI_QC_PopulateServiceCache" shall be
           called therefore
           - file list mutex  - locked
           - create slot mutex - waiting
           Just before the create slot mutex lock above, if there is an event query occurs:
           - create slot mutex - locked
           - file list mutex - waiting (MHSI_CC_IFToQC_GetFile inside create slot)

           which create deadlock situation
           */
        if(mutex_locked)
        {
        	mutex_locked = false;
            if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockCrtSlotMutex())
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockCrtSlotMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }

        if(NULL == file_info)
        {
            file = &file_information;

            get_file_info.file_type = db_type;

            switch(slot_crit->scour_crit)
            {
                case MHSI_QC_SCOUR_CRITERION_DATE_TIME:
                {
                    get_file_info.request_type = MHSI_INT_FILE_INFO_BASED_ON_DATE_TIME;
                    get_file_info.file_details.date_and_time =
                                                        slot_crit->db_crit.date_time;
                    MHSI_QC_LOG_INFO1(("Create by Time %u\n",
                                            slot_crit->db_crit.date_time));
                }
                break;

                case MHSI_QC_SCOUR_CRITERION_KEY:
                {
                    get_file_info.request_type = MHSI_INT_FILE_INFO_BASED_ON_KEY;
                    get_file_info.file_details.key = slot_crit->db_crit.key;
                    MHSI_QC_LOG_INFO1(("Create by key %u",
                                            slot_crit->db_crit.key));
                }
                break;

                case MHSI_QC_SCOUR_CRITERION_INDEX:
                {
                    get_file_info.request_type = MHSI_INT_FILE_INFO_BASED_ON_INDEX;
                    get_file_info.file_details.file_index = slot_crit->db_crit.file_index;
                    MHSI_QC_LOG_INFO1(("Create by Index %u",
                                            slot_crit->db_crit.file_index));
                }
                break;

                default:
                {
                    MHSI_QC_LOG_ERROR(("Not handled %u",
                                            slot_crit->scour_crit));
                    break;
                }
            }

            switch(slot_crit->lang_crit)
            {
                case MHSI_QC_LANG_CRITERION_DEFAULT_LANG:
                {
                    get_file_info.lang_type = MHSI_INT_FILE_TYPE_LANG_DEFAULT;
                    MHSI_QC_LOG_INFO1(("Create by lang_type MHSI_INT_FILE_TYPE_LANG_DEFAULT"));
                }
                break;

                case MHSI_QC_LANG_CRITERION_PREF_LANG:
                default:
                {
                    get_file_info.lang_type = MHSI_INT_FILE_TYPE_LANG_PREF;
                    MHSI_QC_LOG_INFO1(("Create by lang_type MHSI_INT_FILE_TYPE_LANG_PREF"));
                }
                break;
            }

            while(MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE ==
                                (status = MHSI_CC_IFToQC_GetFile(
                                                        &get_file_info,
                                                        &file_information)))
            {
                if(!release_triggered)
                {
                    release_triggered = (bool)true;
                }

                else
                {
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                status = MHSI_QC_DeleteDBList(db_type,
                                    MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE);

                if(MHSI_INT_STATUS_NOT_OK == status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_DeleteDBList failed."));
                    break;
                }
            }

            if(MHSI_INT_STATUS_OK != MHSI_QC_LockCrtSlotMutex())
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockCrtSlotMutex failed."));
                break;
            }

            mutex_locked = (bool)true;

            if(MHSI_INT_STATUS_OK != status)
            {
                /*
                 * The status should be as it is, if the file is failed in the
                 * case of index. TBD: Need to think of handling for req by key
                 * in Future if any problem
                 */

                /*
                * in index case return the status as it is,
                * as client has to understand between FAILED
                * and NOT_OK and NOT_FOUND
                 */
                if((MHSI_INT_FILE_INFO_BASED_ON_DATE_TIME == get_file_info.request_type) &&
                        (status == MHSI_INT_STATUS_FILE_NOT_FOUND))
                {
                    status = MHSI_INT_STATUS_OK;
                    /* search for the same file with file information received */
                    slot_crit_loc.scour_crit = slot_crit->scour_crit;
                    slot_crit_loc.db_crit.date_time = file_information.start_date_time;
                    slot_crit_loc.lang_crit = slot_crit->lang_crit;

                    (void)MHSI_QC_FindInDBList(&slot_crit_loc,
                                          db_type,
                                         &db_slot_loc);
                    if(db_slot_loc)
                    {
                        MHSI_QC_LOG_ERROR(("Slot for file %s already exists",db_slot_loc->db_mgmt.file_name));
                        file_slot_already_present = true;
                        status = MHSI_INT_STATUS_NOT_OK;
                        break;
                    }
                }
                else
                {
                    MHSI_QC_LOG_INFO1(("MHSI_CC_IFToQC_GetFile failed for time %d",
                                       get_file_info.file_details.date_and_time));
                    break;
                }
            }
            else
            {
                if(MHSI_INT_FILE_INFO_BASED_ON_DATE_TIME == get_file_info.request_type)
                {
                    g_mhsi_mru_file_index = file->file_index;
                }
            }
        }

        /* Get a new free slot and populate it and add it to the list */

        *db_slot = (f_free_mhsi_file_slot_info.Pop)(&f_free_mhsi_file_slot_info);

        if(NULL == (*db_slot))
        {
            MHSI_QC_LOG_ERROR(("DB Slot Pop Failed Failed."));

            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        (*db_slot)->awaiting_release = (bool)false;
        (*db_slot)->segment_state = MHSI_QC_SEG_STATE_IDLE;
        (*db_slot)->user_count = 0U;
        (*db_slot)->prep_state = (uint32_t)false;
        (*db_slot)->prep_state_ex = (uint32_t)false;

        strncpy((*db_slot)->db_mgmt.file_name, tmp_filename, MHSI_MAX_FILE_NAME_LENGTH - 1U);
        (*db_slot)->db_mgmt.file_name[MHSI_MAX_FILE_NAME_LENGTH - 1U] = 0;

        MHSI_QC_LOG_INFO1(("FileName: %s moved to IDLE", (*db_slot)->db_mgmt.file_name));

        status = MHSI_QC_OpenDB(
                    &((*db_slot)->db_handle),
                    (*db_slot)->db_mgmt.file_name);

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_OpenDB failed. "));

            /* Release the file since QC cannot use it */
            (void)MHSI_CC_IFToQC_ReleaseFile((*db_slot)->db_mgmt.file_name);

            /*  push the db slot to stack since open db  is failing the resources shoud be freed up */
            memset((*db_slot), 0, sizeof(MHSI_QC_DB_SLOT));
                            (f_free_mhsi_file_slot_info.Push)
                                   (&f_free_mhsi_file_slot_info, (*db_slot));
            break;
        }

        MHSI_QC_SET_DB_ELEMENT_STATE((*db_slot)->prep_state,
                                  MHSI_QC_DB_OPEN);

        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexInit(
                                      &((*db_slot)->db_mutex),
                                      NULL,
                                      g_mhsi_qc_resource_mgmt.thread_context))
        {
            MHSI_QC_LOG_FATAL(("SYSTEMUTIL_THR_MutexInit Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        /* Set all slot properties */
        (*db_slot)->char_set = file->char_set;

        (*db_slot)->db_mgmt.start_date_time = file->start_date_time;
        (*db_slot)->db_mgmt.end_date_time = file->end_date_time;
        (*db_slot)->db_mgmt.key_start = file->key_start;
        (*db_slot)->db_mgmt.key_end = file->key_end;
        (*db_slot)->db_mgmt.file_index = file->file_index;

        status = MHSI_QC_ChangeSegState(
                                &((*db_slot)->segment_state),
                                MHSI_QC_SEG_STATE_EXEC,
                                &((*db_slot)->user_count),
                                &((*db_slot)->awaiting_release));

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ChangeSegState failed."));
        }
        else
        {
            MHSI_QC_LOG_INFO1(("Slot is execed seg_state:%u user_count:%u awaiting_release: %u",
                                (*db_slot)->segment_state,
                                (*db_slot)->user_count,
                                (*db_slot)->awaiting_release));

            status = MHSI_QC_AddToDBList(db_type, (*db_slot));

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_AddToDBList failed for db_slot = 0x%x. db_type = 0x%x Filename = %s",
                                   (*db_slot),
                                   db_type,
                                   (*db_slot)->db_mgmt.file_name));
            }
        }
    }while(flag);

    if(*db_slot)
    {
        if((MHSI_INT_STATUS_OK != status) || (file_slot_already_present))
        {
            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_INFO1(("Some problem In Slot prep_state:%u segment_state:%u awaiting_release:%u",
                    (*db_slot)->prep_state,
                    (*db_slot)->segment_state,
                    (*db_slot)->awaiting_release));
            }
            if(!(*db_slot)->awaiting_release)
            {
                (void)MHSI_QC_RemoveFromDBList(db_type,
                                        (*db_slot)->db_mgmt.file_name,
                                        (bool)true,
                                        file_slot_already_present);
            }
            *db_slot = NULL;
        }
    }

    if(file_slot_already_present)
    {
        /* search for the same file with file information received */
        slot_crit_loc.scour_crit = slot_crit->scour_crit;
        slot_crit_loc.db_crit.date_time = file_information.start_date_time;
        status = MHSI_QC_FindInDBList(&slot_crit_loc,
                              db_type,
                              db_slot);
        if(*db_slot)
        {
            if((MHSI_INT_STATUS_OK == status) && ((*db_slot)->segment_state))
            {
                status = MHSI_QC_ChangeSegState(
                                            &((*db_slot)->segment_state),
                                            MHSI_QC_SEG_STATE_EXEC,
                                            &((*db_slot)->user_count),
                                            &((*db_slot)->awaiting_release));
                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_ChangeSegState Failed,db_slot-  awaiting_release:%u user_count:%u seg_state:%u file:%s",
                                        (*db_slot)->awaiting_release,
                                        (*db_slot)->user_count,
                                        (*db_slot)->segment_state,
                                        (*db_slot)->db_mgmt.file_name));

                    *db_slot = NULL;
                }
            }
            else
            {
                status = MHSI_INT_STATUS_NOT_OK;
            }

        }
        else
        {
            MHSI_QC_LOG_ERROR(("File is still not found"));
        }
    }

    if(mutex_locked)
    {    
        mutex_locked = false;
        if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockCrtSlotMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockCrtSlotMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_ReleaseAsyncIfAny();

    if(MHSI_UnlockFileAcessMutex() != MHSI_INT_STATUS_OK)
    {
        MHSI_LOG_ERROR(("UnLocking the File Acces Mutex"));
    }

    MHSI_QC_LOG_FN_EXIT(status);

    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_FetchDB
 ******************************************************************************/
 /*!
 *  @brief          Function to fetch the db_slot if exists else a new slot
 *                  shall be created.
 *
 *  @param[in]      db_type - type of the database.
 *  @param[out]     db_slot - pointer to output db_slot.
 *  @param[in]      slot_crit - slot criteria.
 *  @param[in]      file_info - structure holding file information.

 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_FetchDB(
                            MHSI_INT_FILE_TYPE db_type,
                            MHSI_QC_DB_SLOT** db_slot,
                            const MHSI_QC_SLOT_CRITERION* slot_crit,
                            MHSI_CC_FILE_INFO* file_info)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FetchDB");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        *db_slot = NULL;

        status = MHSI_QC_LocateDatabase(
                                        slot_crit,
                                        db_type,
                                        db_slot);

        if(MHSI_INT_STATUS_OK != status)
        {

            MHSI_QC_LOG_INFO1(("Database type %u couldn't be located.", db_type));
            if(status == MHSI_INT_STATUS_BUSY)
            {
                /*
                 * Busy status represents that the same file has been asked for
                 * release - but , QC does not whether its for deleting or
                 * updating the same segment: It can be known by crosschecking
                 * with CC with the below function. If its for replacement QC
                 * can pend on the segment replacement Mutex which will be released
                 * by CC as soon as the segment is replaced. But, its possible
                 * that CC might lock this semaphore for some different segment
                 * also - but, it cant be avoided. This is to make sure that QC
                 * will never return NOT_OK to the user, unless the file is deleted
                 */
                if(MHSI_CC_IFToQC_IsSegmentReplacementInProgress())
                {
                    MHSI_LockSegmentReplacementMutex();
           /*
                    * Releasing mutex soon after acquiring as it is not
                    * advisable for CC to pend on this mutex for long
                    * if the replacement was happening at same time
                 */
                    MHSI_UnLockSegmentReplacementMutex();
                }
                else
                {
                    break;
                }
            }

            status = MHSI_QC_CreateSlot(
                                    db_type,
                                    db_slot,
                                    slot_crit,
                                    file_info);
            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_INFO1(("MHSI_QC_CreateSlot failed status: 0x%X. DB Type: %u,slot_criteria:%u, slot create start_date:%u, key:%u, file index:%u",
                                    status,
                                    db_type,
                                    ((slot_crit == NULL)?0:slot_crit->scour_crit),
                                    (((slot_crit != NULL) && (slot_crit->scour_crit == MHSI_QC_SCOUR_CRITERION_DATE_TIME))? slot_crit->db_crit.date_time: 0),
                                    (((slot_crit != NULL) && (slot_crit->scour_crit == MHSI_QC_SCOUR_CRITERION_KEY))? slot_crit->db_crit.key: 0),
                                    (((slot_crit != NULL) && (slot_crit->scour_crit == MHSI_QC_SCOUR_CRITERION_INDEX))? slot_crit->db_crit.file_index: 0)
                                    ));
            }

        }
    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/*******************************************************************************
 *  Function Name : MHSI_QC_ShedDB
 ******************************************************************************/
 /*!
 *  @brief          Function to close the db_slot and change the state to IDLE.
 *                  db_slot shall not be destroyed until RELEASE operation is
 *                  pending/declared.
 *
 *  @param[in]      db_type - type of the database.
 *  @param[out]     db_slot - pointer to existing db_slot.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_ShedDB(
                                MHSI_INT_FILE_TYPE db_type,
                                MHSI_QC_DB_SLOT* db_slot)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ShedDB");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_LOG_INFO2(("Entry %s",
                db_slot->db_mgmt.file_name));
    do
    {
        if(db_slot == NULL)
        {
            /* This is never expected to be NULL: Added for PC Lint */
            break;
        }
        status = MHSI_QC_ChangeSegState(
                                &(db_slot->segment_state),
                                MHSI_QC_SEG_STATE_IDLE,
                                &(db_slot->user_count),
                                &(db_slot->awaiting_release));

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ChangeSegState failed. %s",
                        db_slot->db_mgmt.file_name));
            break;
        }

        if(MHSI_QC_SEG_STATE_RELEASE == db_slot->segment_state)
        {
            MHSI_QC_LOG_INFO1(("File to delete %s", db_slot->db_mgmt.file_name));

            /* MHSI_QC_RemoveFromDBList clears and pops the DB slot.
            * Hence lock create slot mutex so that if a creation is in progress,
            * it completes before we try to remove it.
            */
            (void)MHSI_QC_LockCrtSlotMutex();

            status = MHSI_QC_RemoveFromDBList(db_type,
                            db_slot->db_mgmt.file_name,
                            (bool)false,
                            (bool)false);

            (void)MHSI_QC_UnlockCrtSlotMutex();

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_RemoveFromDBList failed."));
                break;
            }
        }
    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/******************************************************************************
 * Function Name : MHSI_QC_BindValues
 *****************************************************************************/
 /*!
 *  @brief              Binds values to a prepared statement.
 *
 *  @param[in]          db_handle - database handle holding the prepared statement.
 *
 *  @param[in]          stmt - the prepared statement.
 *
 *  @param[in]          num_binds - the number of values to bind.
 *
 *  @param[in]          binds - array of bind values in bind order.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MH SI was initialized and ready.
 *
 *  @post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_BindValues(
                        DBENGINE_API_DbContext* db_handle,
                        DBENGINE_API_Stmt* stmt,
                        int num_binds,
                        MHSI_QC_BIND *binds)
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_BIND *curr_bind;
    int bind_index;
    char str_bind[MHSI_INT_MAX_CHARS_IN_UINT32];
    int str_bind_len = 0;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_BindValues");

    db_handle = db_handle;

    for (bind_index = 1; bind_index <= num_binds; bind_index++)
    {
        curr_bind = &binds[bind_index - 1];

        switch (curr_bind->type)
        {
            case MHSI_QC_BIND_TYPE_NULL:
            {
                MHSI_QC_LOG_INFO2(("Binding %d : NULL ", bind_index));
                db_status = DBENGINE_API_BindNull(
                                stmt,
                                bind_index);
                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("Binding NULL at index %d failed. "
                                       "status: 0x%08X\n err_msg:%s",
                                       bind_index,
                                       db_status,
                                       MHSI_QC_DBErrorMsg(db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
            }
            break;

            case MHSI_QC_BIND_TYPE_INTEGER:
            {
                MHSI_QC_LOG_INFO2(("Binding %d : INTEGER (Signed %10d, Unsigned %10u)",
                                   bind_index,
                                   (int)curr_bind->value.integer,
                                   curr_bind->value.integer));

                db_status = DBENGINE_API_BindInt(
                                stmt,
                                bind_index,
                                (int)curr_bind->value.integer);
                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("Binding integer %u at index %d failed. "
                                       "status: 0x%08X\n err_msg:%s",
                                       curr_bind->value.integer,
                                       bind_index,
                                       db_status,
                                       MHSI_QC_DBErrorMsg(db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
            }
            break;

            case MHSI_QC_BIND_TYPE_UNSIGNED_INTEGER:
            {
                MHSI_QC_LOG_INFO2(("Binding %d : Unsigned INTEGER (%10u)",
                                   bind_index,
                                   (int)curr_bind->value.integer));

                /* Since DBENGINE_API_BindInt takes integer as input therefore
                   If the unsigned value is geater than "max positive int" value bind as text */
                if (curr_bind->value.integer <= (uint32_t)INT_MAX)
                {
                    db_status = DBENGINE_API_BindInt(
                                    stmt,
                                    bind_index,
                                    (int)curr_bind->value.integer);
                }
                else
                {
                    MHSI_QC_LOG_INFO2(("Binding %d : INTEGER (Unsigned %u) as Text as it exceeds the MAX integer limit[%u]",
                                        curr_bind->value.integer,
                                        (uint32_t)curr_bind->value.integer,
                                        (uint32_t)INT_MAX));

                    str_bind_len = snprintf(str_bind, MHSI_INT_MAX_CHARS_IN_UINT32, "%u",curr_bind->value.integer);

                    db_status = DBENGINE_API_BindText(
                                    stmt,
                                    bind_index,
                                    str_bind,
                                    str_bind_len);
                }
                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("Binding integer %u at index %d failed. "
                                       "status: 0x%08X\n err_msg:%s",
                                       curr_bind->value.integer,
                                       bind_index,
                                       db_status,
                                       MHSI_QC_DBErrorMsg(db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
            }
            break;

            case MHSI_QC_BIND_TYPE_STRING:
            {
                MHSI_QC_LOG_INFO2(("Binding %d : STRING (length %u)",
                                   bind_index, curr_bind->length));
                db_status = DBENGINE_API_BindText(
                                stmt,
                                bind_index,
                                (char *)curr_bind->value.string,
                                (int)curr_bind->length);
                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("Binding string at index %d failed. "
                                       "status: 0x%08X\n err_msg:%s",
                                       bind_index,
                                       db_status,
                                       MHSI_QC_DBErrorMsg(db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
            }
            break;

            case MHSI_QC_BIND_TYPE_BLOB:
            {
                MHSI_QC_LOG_INFO2(("Binding %d : BLOB (size %u)",
                                   bind_index, curr_bind->length));
                db_status = DBENGINE_API_BindBlob(
                                stmt,
                                bind_index,
                                (void*)curr_bind->value.blob,
                                (int)curr_bind->length);
                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("Binding blob at index %d failed. "
                                       "status: 0x%08X\n err_msg:%s",
                                       bind_index,
                                       db_status,
                                       MHSI_QC_DBErrorMsg(db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
            }
            break;

            default:
            {
                MHSI_QC_LOG_ERROR(("Invalid bind parameter type %d", curr_bind->type));
            }
            break;
        }
    }

    return (status);
}

/******************************************************************************
 * Function Name : MHSI_QC_AddFileToAsyncList
 *****************************************************************************/
 /*!
 *  @brief              Add files to async list
 *
 *  @param[in]          file name - name of the file to be added
 *
 *  @param[in]          file_type - name of the file to be added
 *
 *  @return             void
 *
 *****************************************************************************/

void MHSI_QC_AddFileToAsyncList(const char *file_name, MHSI_INT_FILE_TYPE file_type)
{
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_AddFileToAsyncList");
    MHSI_QC_LOG_FN_ENTRY();

    if(MHSI_QC_IsSlotInCreationState(
                                        file_name,
                                        file_type))
    {
        if(file_to_release.async_file_to_release[0] == '\0')
        {
            strncpy(file_to_release.async_file_to_release,
                    file_name,
                    (sizeof(file_to_release.async_file_to_release) - 1U));
            file_to_release.async_file_to_release[(sizeof(file_to_release.async_file_to_release) - 1U)] = 0;

            file_to_release.file_type = file_type;

            MHSI_QC_LOG_ERROR(("ASYNC Added to List %s",
                                file_to_release.async_file_to_release));
        }
    }
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ReleaseAsyncIfAny
 ******************************************************************************/
 /*!
 *  @brief          This function is used to release any async file
 *                  This particular state comes into picture only if CC calls
 *                  for release, but QC would have requested for teh same file
 *                  mean time
 *
 ******************************************************************************/
void MHSI_QC_ReleaseAsyncIfAny(void)
{
    MHSI_QC_RELEASE_FILE_INFO file_list;
    MHSI_INT_STATUS status;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ReleaseAsyncIfAny");
    MHSI_QC_LOG_FN_ENTRY();

    if(file_to_release.async_file_to_release[0] != '\0')
    {
        strcpy(file_list.file_name, file_to_release.async_file_to_release);
        file_list.file_type = file_to_release.file_type;
        MHSI_QC_LOG_ERROR(("ASYNC Added to List %s %s Type %u",
                            file_to_release.async_file_to_release,
                            file_list.file_name,
                            file_to_release.file_type));
        status = MHSI_QC_IFToCC_ReleaseFiles(1U, &file_list);
        if(status == MHSI_INT_STATUS_OK)
        {
            file_to_release.async_file_to_release[0] = '\0';
            file_to_release.file_type = MHSI_INT_FILE_TYPE_START;
        }
        else
        {
            MHSI_QC_LOG_ERROR(("This file could not be released"));
        }
    }
    else
    {
        MHSI_QC_LOG_INFO3(("There are no fiels to rel in async"));
    }
}

/*******************************************************************************
 *  Function Name : MHSI_QC_FetchEventDBInfo
 ******************************************************************************/
 /*!
 *  @brief          Function to fetch the event db info if exists based upon the
 *                  criteria - time window.
 *
 *  @param[in]      start_time   - start time criteria.
 *  @param[in]      end_time     - end time criteria.
 *  @param[out]     num_of_dbinfo- Number of db info fetched.
 *  @param[out]     db_info      - array of db info.

 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_FetchEventDBInfo(
                            uint32_t start_time,
                            uint32_t end_time,
                            uint32_t *num_of_dbinfo,
                            MHSI_QC_DB_MGMT **db_info)
{
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_DB_SLOT* db_slot;
    uint16_t db_info_ctr = 0U;
    bool loop_flag = true;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FetchEventDBInfo");
    MHSI_QC_LOG_FN_ENTRY();

    *db_info = NULL;
    *num_of_dbinfo = 0U;


    slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
    slot_crit.db_crit.date_time = start_time;
    slot_crit.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;

    do{
        if(MHSI_INT_STATUS_OK != MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_EVENT,
                                                 &db_slot,
                                                 &slot_crit,
                                                 (MHSI_CC_FILE_INFO*)NULL))
        {
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
            loop_flag = false;
        }
        else
        {
            *db_info = (MHSI_QC_DB_MGMT *)MHSI_QC_REALLOC(*db_info, ((db_info_ctr+1)*sizeof(MHSI_QC_DB_MGMT)));
            if (NULL == *db_info)
            {
                status = MHSI_INT_STATUS_NOT_OK;
                MHSI_QC_LOG_ERROR(("Malloc failed for db_info "));
                loop_flag = false;
            }
            else
            {
                /* If only one db_info is found there is probability that the NO DB file matches the
                   criteria and last event segment file has been set by default, therefore
                   checking that here, if that is the case then return no info found. */
                if ((*num_of_dbinfo == 0U) &&
                    (start_time > db_slot->db_mgmt.end_date_time))
                {
                    status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                    *num_of_dbinfo = 0U;
                    loop_flag = false;
                }
                else
                {
                    memcpy((*db_info+db_info_ctr),&(db_slot->db_mgmt), sizeof(MHSI_QC_DB_MGMT));
                    *num_of_dbinfo += 1U;

                    if ( (*db_info)[db_info_ctr].end_date_time > end_time)
                    {
                        /* Final iteration */
                        loop_flag = false;

                    }
                    else
                    {
                        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
                        slot_crit.db_crit.file_index = (*db_info)[db_info_ctr].file_index;
                        slot_crit.db_crit.file_index++;

                        db_info_ctr++;
                    }
                }
            }

            if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(
                                            MHSI_INT_FILE_TYPE_EVENT,
                                            db_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                loop_flag = false;
            }
            else
            {
                db_slot = NULL;
            }
        }

    }while(loop_flag);

    if ((MHSI_INT_STATUS_INFO_NOT_FOUND == status) && (*num_of_dbinfo > 0U))
    {
        status = MHSI_INT_STATUS_OK;
    }

    if ((MHSI_INT_STATUS_NOT_OK == status) && (NULL != *db_info))
    {
        MHSI_QC_FREE(*db_info);
        *db_info = NULL;
    }

    return status;
}

