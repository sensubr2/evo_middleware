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
*  Project Name        :  Statistic Engine                                    *
*  Task/Module Name    :  Statistic Engine Services Module                    *
*  File Name           :  seconfig.c                                          *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Implementation of Statistic Engine's configuration  *
*                         module, configuration will be done by client.       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/
#include <stdio.h>
#include <string.h>

#include "seevent.h"
#include "setypes.h"
/*#include "seinit.h"*/
#include "hp.h"
#include "sequery.h"
#include "sedbm.h"
#include "selog.h"
#include "seconfig.h"
#include "config.h"
#include "seutil.h"
#include "sefeeder.h"

#include "sepersistentstore.h"
#include "senvramservices.h"

#include "setask.h"

/***************************** Statistics Engine's Configuration Data *****************************/
_PRIVATE_ SE_CFG_SERVICE_SUPPRESS
    f_se_cfg_service_suppress = {0, NULL};

_PRIVATE_ SE_CFG_SERVICE_GENRE_SUPPRESS
    f_se_cfg_service_genre_suppress = {0, NULL};

_PRIVATE_ SE_CFG_SERVICE_TYPE_SUPPRESS
    f_se_cfg_service_type_suppress = {0, NULL};

_PRIVATE_ SE_CH_CHANGE_WEIGHTAGE
    f_se_ch_change_weightage = {SE_CH_CHANGE_MASK_NONE};

_PRIVATE_ SEULONG
    f_min_duration_threshold = SEDBM_ONE_MINUTE;

_PRIVATE_ SEULONG
    f_max_idle_time = SE_STANDBY_TIMER_DELAY;

_PRIVATE_ SEUBYTE
    f_ch_change_data_override_duration = DEFAULT_CH_CHANGE_DATA_OVERRIDE_DURATION_NONE;

_PRIVATE_ SE_CH_CHANGE_WEEK_IMPORTANCE
    f_h_change_week_importance = {0};

_PRIVATE_ SE_NVRAM_ENABLE_MODE
    f_se_enable_mode = {0};

_PRIVATE_ SEUBYTE
    f_active_user_id = 0;

_PRIVATE_ SEUBYTE
    f_min_persist_duration = 0;

_PRIVATE_ SE_CFG_ALL_GENRE_COMBOS
    f_se_all_genre_combos = {0,0};

_PRIVATE_ SE_SUSPEND_LOG
    f_suspend_log = {0};

/******************************************************************************************/

_PRIVATE_ SEULONG
    f_file_handle_wr = 0;

_PRIVATE_ SuppressionListUpdateClBk
    f_service_suppression_list_update_clbk = NULL;

_PRIVATE_ SuppressionListUpdateClBk
    f_service_genre_suppression_list_update_clbk = NULL;

_PRIVATE_ SE_BOOLEAN
    isNewSuppressionListIsSameAsOlder(SE_SUPPRESSION_TYPE type, void *new_supp_list);

_PRIVATE_ SESTATUS
    updateServiceSuppressionList(SE_CFG_SERVICE_SUPPRESS *se_cfg_service_suppress, SE_BOOLEAN *data_changed);

_PRIVATE_ SESTATUS
    updateServiceGenreSuppressionList(SE_CFG_SERVICE_GENRE_SUPPRESS *se_cfg_service_genre_suppress, SE_BOOLEAN *data_changed);

_PRIVATE_ SESTATUS
    updateServiceTypeSuppressionList(SE_CFG_SERVICE_TYPE_SUPPRESS *se_cfg_service_type_suppress, SE_BOOLEAN *data_changed);

_PRIVATE_ SESTATUS
    retrieveServiceSuppressionList(SE_CFG_SERVICE_SUPPRESS *se_cfg_service_suppress);

_PRIVATE_ SESTATUS
    retrieveGenreSuppressionList(SE_CFG_SERVICE_GENRE_SUPPRESS *se_cfg_service_suppress);

_PRIVATE_ SESTATUS
    retrieveServiceTypeSuppressionList(SE_CFG_SERVICE_TYPE_SUPPRESS *se_cfg_service_type_suppress);

_PRIVATE_ SESTATUS
    updateDurationThreshold(SEULONG *threshold);

_PRIVATE_ SESTATUS
    retrieveDurationThreshold(SEULONG *threshold);

_PRIVATE_ SESTATUS
    retrieveIdleTime(SEULONG *idle_time);

_PRIVATE_ SESTATUS
    updateIdleTime(SEULONG *idle_time);

_PRIVATE_ SESTATUS
    retrieveChChangeDataOverrideDuration(SEUBYTE *override_ur);

_PRIVATE_ SESTATUS
    updateChChangeDataOverrideDuration(SEUBYTE *override_ur);

_PRIVATE_ SESTATUS
    updateChChangeWeightage(SE_CH_CHANGE_WEIGHTAGE *param);

_PRIVATE_ SESTATUS
    retrieveChChangeWeightage(SE_CH_CHANGE_WEIGHTAGE *param);

_PRIVATE_ SESTATUS
    updateChChangeTabWeekImportance(SE_CH_CHANGE_WEEK_IMPORTANCE *param);

_PRIVATE_ SESTATUS
    retrieveChChangeTabWeekImportance(SE_CH_CHANGE_WEEK_IMPORTANCE *param);

_PRIVATE_ SESTATUS
    updateLoggingEnabledMode(SE_ENABLE_LOG *param);

_PRIVATE_ SESTATUS
    retrieveLoggingEnabledMode(SE_ENABLE_LOG *param);

_PRIVATE_ SESTATUS
    updateUserId(SEUBYTE *param);

_PRIVATE_ SESTATUS
    retrieveUserId(SEUBYTE *param);

_PRIVATE_ SESTATUS
    retrieveMinPersistDuration(SEUBYTE * param);

_PRIVATE_ SESTATUS
    updateMinPersistDuration(SEUBYTE *duration);

_PRIVATE_ SESTATUS
    updateAllGenreCombinations(SE_CFG_ALL_GENRE_COMBOS *genre_combos);

_PRIVATE_ SESTATUS
    retrieveAllGenreCombinations(SE_CFG_ALL_GENRE_COMBOS *genre_combos);

_PRIVATE_ SESTATUS
    LoadDataEnableModeFromPersistentStore(void);

_PRIVATE_ SESTATUS
    updateSuspendLogging(SE_SUSPEND_LOG *param);

_PRIVATE_ SESTATUS
    retrieveSuspendLogging(SE_SUSPEND_LOG *param);

_PUBLIC_ SESTATUS
    SECONFIGAPI_Init(void)
    {
        LoadDataEnableModeFromPersistentStore();

        return SESTATUS_OK;
    }

_PUBLIC_ SESTATUS
    SECONFIGAPI_Handler(SEULONG event, void *payload)
    {
        SE_ENABLE_LOG *se_enable_log = NULL;

        switch(event)
        {
            case SE_EV_ENABLE_LOGGING:
            {
                se_enable_log = (SE_ENABLE_LOG *)payload;
                if(NULL != se_enable_log)
                {
                    /* Clear the stored data from db module */
                    SEDBM_ClearAllRecords();
                }
            }
            break;

            case SE_EV_SUSPEND_LOGGING:
            {
                if(NULL != payload)
                {
                    SEDBM_HandleSuspendLogging(payload);
                }
            }
            break;
        }
        return SESTATUS_OK;
    }

_PUBLIC_ SESTATUS
    SECONFIGAPI_RegisterSuppressionListUpdateHandler(SE_SUPPRESSION_TYPE type, SuppressionListUpdateClBk handler)
    {
        switch(type)
        {
            case SE_SUPPRESSION_TYPE_SERVICE:
                f_service_suppression_list_update_clbk = handler;
            break;
            case SE_SUPPRESSION_TYPE_SERVICE_GENRE:
                f_service_genre_suppression_list_update_clbk = handler;
            break;
        }

        return SESTATUS_OK;
    }

_PUBLIC_ SESTATUS
    SECONFIGAPI_SetConfigParam(_in_ SE_CFG_TYPE cfg_type, _in_ void *param)
    {
        SESTATUS sestatus = SESTATUS_ERROR;
        SE_SUPRESSION_LIST_UPDATE suppression_list_update = {0};

        switch(cfg_type)
        {
        case SE_CFG_SERVICE_SUPPRESSION:
            {
                SE_BOOLEAN data_changed = SE_FALSE;
                sestatus = updateServiceSuppressionList((SE_CFG_SERVICE_SUPPRESS *)param, &data_changed);
                if(sestatus == SESTATUS_OK && data_changed == SE_TRUE)
                {
                    suppression_list_update.se_suppresion_list_type = SE_SUPPRESSION_TYPE_SERVICE;
                    SEAPI_SendSelfEvent(SE_EV_SUPPRESSION_LIST_UPDATE, &suppression_list_update, sizeof(SE_SUPRESSION_LIST_UPDATE));
                }
            }
            break;
        case SE_CFG_SERVICE_GENRE_SUPPRESSION:
            {
                SE_BOOLEAN data_changed = SE_FALSE;
                sestatus = updateServiceGenreSuppressionList((SE_CFG_SERVICE_GENRE_SUPPRESS *)param, &data_changed);
                if(sestatus == SESTATUS_OK && data_changed == SE_TRUE)
                {
                    suppression_list_update.se_suppresion_list_type = SE_SUPPRESSION_TYPE_SERVICE_GENRE;
                    SEAPI_SendSelfEvent(SE_EV_SUPPRESSION_LIST_UPDATE, &suppression_list_update, sizeof(SE_SUPRESSION_LIST_UPDATE));
                }
            }
            break;
        case SE_CFG_MIN_THRESHOLD_TIME:
            sestatus = updateDurationThreshold((SEULONG *)param);
            break;
        case SE_CFG_MAX_IDLE_TIME:
            sestatus = updateIdleTime((SEULONG *)param);
            break;
        case SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION:
            sestatus = updateChChangeDataOverrideDuration((SEUBYTE *)param);
            break;
        case SE_CFG_CH_CHANGE_WEIGHTAGE:
            sestatus = updateChChangeWeightage((SE_CH_CHANGE_WEIGHTAGE *)param);
            break;
        case SE_CFG_CH_CHANGE_TAB_FIELD_IMPORTANCE:
            sestatus = updateChChangeTabWeekImportance((SE_CH_CHANGE_WEEK_IMPORTANCE*)param);
            if(sestatus == SESTATUS_OK)
            {
                SE_BOOLEAN loaded = SE_FALSE;
                SEUSHORT   active_table_index = 0;

                SEDBM_IsLoaded(&loaded);
                if(loaded == SE_TRUE)
                {
                    SEDBM_GetCurrentWeek(&active_table_index);
                    SECONFIGAPI_ConstructWeekImportance(active_table_index);
                }
            }
            break;
        case SE_CFG_ENABLE_LOGGING:
            sestatus = updateLoggingEnabledMode((SE_ENABLE_LOG *)param);
            break;
        case SE_CFG_USER_ID:
            sestatus = updateUserId((SEUBYTE *)param);
            break;
        case SE_CFG_MIN_PERSIST_DURATION:
            sestatus = updateMinPersistDuration((SEUBYTE *)param);
            break;
        case SE_CFG_ALL_GENRE_COMBINATIONS:
            sestatus = updateAllGenreCombinations((SE_CFG_ALL_GENRE_COMBOS*)param);
            break;          
        case SE_CFG_SERVICE_TYPE_SUPPRESSION:
            {
                SE_BOOLEAN data_changed = SE_FALSE;
                sestatus = updateServiceTypeSuppressionList((SE_CFG_SERVICE_TYPE_SUPPRESS *)param, &data_changed);
                if(sestatus == SESTATUS_OK && data_changed == SE_TRUE)
                {
                    suppression_list_update.se_suppresion_list_type = SE_SUPPRESSION_TYPE_SERVICE_TYPE;
                    SEAPI_SendSelfEvent(SE_EV_SUPPRESSION_LIST_UPDATE, &suppression_list_update, sizeof(SE_SUPRESSION_LIST_UPDATE));
                }
            }
            break;
        case SE_CFG_SUSPEND_LOGGING:
            sestatus = updateSuspendLogging((SE_SUSPEND_LOG*)param);
            break;
        }

        return sestatus;
    }

_PUBLIC_ SESTATUS
    SECONFIGAPI_GetConfigParam(_in_ SE_CFG_TYPE cfg_type, _out_ void *param)
    {
        SESTATUS sestatus = SESTATUS_ERROR;

        switch(cfg_type)
        {
        case SE_CFG_SERVICE_SUPPRESSION:
            sestatus = retrieveServiceSuppressionList((SE_CFG_SERVICE_SUPPRESS *)param);
            break;
        case SE_CFG_SERVICE_GENRE_SUPPRESSION:
            sestatus = retrieveGenreSuppressionList((SE_CFG_SERVICE_GENRE_SUPPRESS *)param);
            break;
        case SE_CFG_MIN_THRESHOLD_TIME:
            sestatus = retrieveDurationThreshold((SEULONG *)param);
            break;
        case SE_CFG_MAX_IDLE_TIME:
            sestatus = retrieveIdleTime((SEULONG *)param);
            break;
        case SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION:
            sestatus = retrieveChChangeDataOverrideDuration((SEUBYTE *)param);
            break;
        case SE_CFG_CH_CHANGE_WEIGHTAGE:
            sestatus = retrieveChChangeWeightage((SE_CH_CHANGE_WEIGHTAGE *)param);
            break;
        case SE_CFG_CH_CHANGE_TAB_FIELD_IMPORTANCE:
            sestatus = retrieveChChangeTabWeekImportance((SE_CH_CHANGE_WEEK_IMPORTANCE *)param);
            break;
        case SE_CFG_ENABLE_LOGGING:
            sestatus = retrieveLoggingEnabledMode((SE_ENABLE_LOG *)param);
            break;
        case SE_CFG_USER_ID:
            sestatus = retrieveUserId((SEUBYTE *)param);
            break;
        case SE_CFG_MIN_PERSIST_DURATION:
            sestatus = retrieveMinPersistDuration((SEUBYTE *)param);
            break;
        case SE_CFG_ALL_GENRE_COMBINATIONS:
            sestatus = retrieveAllGenreCombinations((SE_CFG_ALL_GENRE_COMBOS*)param);
            break;
        case SE_CFG_SERVICE_TYPE_SUPPRESSION:
            sestatus = retrieveServiceTypeSuppressionList((SE_CFG_SERVICE_TYPE_SUPPRESS *)param);
            break;
        case SE_CFG_SUSPEND_LOGGING:
            sestatus = retrieveSuspendLogging((SE_SUSPEND_LOG *)param);
            break;
        }

        return sestatus;
    }

_PUBLIC_ SE_BOOLEAN
    SECONFIGAPI_IsChannelSuppressed(_in_ SE_SERVICE_REF *svc)
    {
        SE_BOOLEAN              suppressed      = SE_FALSE;
        SEUBYTE                 svc_index       = 0;
        SE_CFG_SERVICE_SUPPRESS *supp_list      = &f_se_cfg_service_suppress;
        SE_SERVICE_REF          *svc_2          = NULL;

        if((supp_list->size > 0) && (NULL != svc))
        {
            SE_ERROR_DBG(("\n SE :: SECONFIGAPI_IsChannelSuppressed svc->service_id %d, svc->transport_stream_id %d, svc->original_network_id %d", svc->service_id, svc->transport_stream_id, svc->original_network_id));
            for(svc_index = 0; svc_index<supp_list->size; svc_index++)
            {
                svc_2 = &(supp_list->se_service_ref[svc_index]);
                SE_ERROR_DBG(("\n SE :: SECONFIGAPI_IsChannelSuppressed svc_2->service_id %d, svc_2->transport_stream_id %d, svc_2->original_network_id %d", svc_2->service_id, svc_2->transport_stream_id, svc_2->original_network_id));
                if(EQUAL_SERVICE_REF(svc, svc_2))
                {
                    suppressed = SE_TRUE;
                    break;
                }
            }
        }

        return suppressed;
    }

_PUBLIC_ SE_BOOLEAN
    SECONFIGAPI_IsGenreSuppressed(_in_ SEUBYTE genre)
    {
        SE_BOOLEAN              suppressed      = SE_FALSE;
        SEUBYTE                 svc_index       = 0;
        SE_CFG_SERVICE_GENRE_SUPPRESS *supp_list    = &f_se_cfg_service_genre_suppress;

        if(supp_list->size > 0)
        {
            for(svc_index = 0; svc_index<supp_list->size; svc_index++)
            {
                if(genre == supp_list->genre[svc_index])
                {
                    suppressed = SE_TRUE;
                    break;
                }
            }
        }

        return suppressed;
    }

_PUBLIC_ SE_BOOLEAN
    SECONFIGAPI_IsServiceTypeSuppressed(_in_ SEUBYTE service_type)
    {
        SE_BOOLEAN              suppressed      = SE_FALSE;
        SEUBYTE                 svc_index       = 0;
        SE_CFG_SERVICE_TYPE_SUPPRESS *supp_list = &f_se_cfg_service_type_suppress;
        
        if(supp_list->size > 0)
        {
            for(svc_index = 0; svc_index<supp_list->size; svc_index++)
            {
                if(service_type == supp_list->service_type[svc_index])
                {
                    suppressed = SE_TRUE;
                    break;
                }
            }
        }
        
        return suppressed;
    }


_PRIVATE_ SE_BOOLEAN
    isNewSuppressionListIsSameAsOlder(SE_SUPPRESSION_TYPE type, void *new_supp_list)
    {
        SE_BOOLEAN              same            = SE_FALSE;
        SEUBYTE                 svc_index_a     = 0;
        SEUBYTE                 svc_index_b     = 0;

        SEUSHORT                old_list_size   = 0;
        SEUSHORT                new_list_size   = 0;

        void                    *old_supp_list  = NULL;;

        switch(type)
        {
            case SE_SUPPRESSION_TYPE_SERVICE:
                old_supp_list   = (void*)&f_se_cfg_service_suppress;
                old_list_size = ((SE_CFG_SERVICE_SUPPRESS*)old_supp_list)->size;
                new_list_size = ((SE_CFG_SERVICE_SUPPRESS*)new_supp_list)->size;
                break;
            case SE_SUPPRESSION_TYPE_SERVICE_GENRE:
                old_supp_list   = (void*)&f_se_cfg_service_genre_suppress;
                old_list_size = ((SE_CFG_SERVICE_GENRE_SUPPRESS*)old_supp_list)->size;
                new_list_size = ((SE_CFG_SERVICE_GENRE_SUPPRESS*)new_supp_list)->size;
                break;
            case SE_SUPPRESSION_TYPE_SERVICE_TYPE:
                old_supp_list   = (void*)&f_se_cfg_service_type_suppress;
                old_list_size = ((SE_CFG_SERVICE_TYPE_SUPPRESS*)old_supp_list)->size;
                new_list_size = ((SE_CFG_SERVICE_TYPE_SUPPRESS*)new_supp_list)->size;
                break;
                
        }

        if((old_list_size > 0) && (new_list_size > 0) && (new_list_size <= old_list_size))
        {
            same = SE_TRUE;
            for(svc_index_a = 0; (same == SE_TRUE)&&(svc_index_a<new_list_size); svc_index_a++)
            {
                same = SE_FALSE;
                for(svc_index_b = 0; svc_index_b<old_list_size; svc_index_b++)
                {
                    switch(type)
                    {
                        case SE_SUPPRESSION_TYPE_SERVICE:
                            same = EQUAL_SERVICE_REF((&(((SE_CFG_SERVICE_SUPPRESS*)new_supp_list)->se_service_ref[svc_index_a])), \
                                (&(((SE_CFG_SERVICE_SUPPRESS*)old_supp_list)->se_service_ref[svc_index_b]))) ? SE_TRUE : SE_FALSE;
                            break;
                        case SE_SUPPRESSION_TYPE_SERVICE_GENRE:
                            same = ((SE_CFG_SERVICE_GENRE_SUPPRESS*)new_supp_list)->genre[svc_index_a] ==
                                ((SE_CFG_SERVICE_GENRE_SUPPRESS*)old_supp_list)->genre[svc_index_b] ? SE_TRUE : SE_FALSE;
                            break;
                        case SE_SUPPRESSION_TYPE_SERVICE_TYPE:
                            same = ((SE_CFG_SERVICE_TYPE_SUPPRESS*)new_supp_list)->service_type[svc_index_a] ==
                                ((SE_CFG_SERVICE_TYPE_SUPPRESS*)old_supp_list)->service_type[svc_index_b] ? SE_TRUE : SE_FALSE;
                            break;
                            
                    }
                    if(same == SE_TRUE)
                    {
                        break;
                    }
                }
            }
        }

        SE_ERROR_DBG(("isNewSuppressionListIsSameAsOlder returns same [%d] ",same));
        return same;
    }

_PRIVATE_ SESTATUS
    updateServiceSuppressionList(SE_CFG_SERVICE_SUPPRESS *se_cfg_service_suppress, SE_BOOLEAN *data_changed)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;
        SEUBYTE  svc_ref_index = 0;
        SE_SERVICE_REF *temp_memory = f_se_cfg_service_suppress.se_service_ref;

        if((NULL != se_cfg_service_suppress) && (NULL != data_changed))
        {
            sestatus = SESTATUS_ERROR;
            *data_changed = SE_FALSE;
            if(NULL != temp_memory)
            {
                if((f_se_cfg_service_suppress.size != 0) && (isNewSuppressionListIsSameAsOlder(SE_SUPPRESSION_TYPE_SERVICE, se_cfg_service_suppress) == SE_TRUE))
                {
                    return SESTATUS_OK;
                }
            }
        }

        if(sestatus != SESTATUS_ILLEGAL_PARAMETER)
        {
            if(se_cfg_service_suppress->size > 0)
            {
                temp_memory = (SE_SERVICE_REF*)SEHPAPI_Malloc((SEULONG)(se_cfg_service_suppress->size*sizeof(SE_SERVICE_REF)));
                if(temp_memory != NULL)
                {
                    SEHPAPI_Free(f_se_cfg_service_suppress.se_service_ref);
                    f_se_cfg_service_suppress.se_service_ref = temp_memory;
                    sestatus = SESTATUS_OK;
                }
             }
            else
            {
                sestatus = SESTATUS_OK;
            }
        }

        if(sestatus == SESTATUS_OK)
        {
            f_se_cfg_service_suppress.size = se_cfg_service_suppress->size;
            *data_changed = SE_TRUE;
            for(svc_ref_index = 0; svc_ref_index<f_se_cfg_service_suppress.size; svc_ref_index++)
            {
                f_se_cfg_service_suppress.se_service_ref[svc_ref_index].service_id =
                    se_cfg_service_suppress->se_service_ref[svc_ref_index].service_id;
                f_se_cfg_service_suppress.se_service_ref[svc_ref_index].transport_stream_id =
                    se_cfg_service_suppress->se_service_ref[svc_ref_index].transport_stream_id;
                f_se_cfg_service_suppress.se_service_ref[svc_ref_index].original_network_id =
                    se_cfg_service_suppress->se_service_ref[svc_ref_index].original_network_id;
            }
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    updateServiceGenreSuppressionList(SE_CFG_SERVICE_GENRE_SUPPRESS *se_cfg_service_genre_suppress, SE_BOOLEAN *data_changed)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;
        SEUBYTE  svc_ref_index = 0;
        SEUBYTE  *temp_memory = f_se_cfg_service_genre_suppress.genre;

        if((NULL != se_cfg_service_genre_suppress) && (NULL != data_changed))
        {
            sestatus = SESTATUS_ERROR;
            *data_changed = SE_FALSE;
            if(NULL != temp_memory)
            {
                if((f_se_cfg_service_genre_suppress.size != 0) &&
                    (isNewSuppressionListIsSameAsOlder(SE_SUPPRESSION_TYPE_SERVICE_GENRE, se_cfg_service_genre_suppress) == SE_TRUE))
                {
                    return SESTATUS_OK;
                }
            }
        }

        if(sestatus != SESTATUS_ILLEGAL_PARAMETER)
        {
            if(se_cfg_service_genre_suppress->size > 0)
            {
                temp_memory = (SEUBYTE*)SEHPAPI_Malloc((SEULONG)(se_cfg_service_genre_suppress->size*sizeof(SEUBYTE)));
                if(temp_memory != NULL)
                {
                    SEHPAPI_Free(f_se_cfg_service_genre_suppress.genre);
                    f_se_cfg_service_genre_suppress.genre = temp_memory;
                    sestatus = SESTATUS_OK;
                }
            }
            else
            {
                sestatus = SESTATUS_OK;
            }
        }

        if(sestatus == SESTATUS_OK)
        {
            f_se_cfg_service_genre_suppress.size = se_cfg_service_genre_suppress->size;
            *data_changed = SE_TRUE;
            for(svc_ref_index = 0; svc_ref_index<f_se_cfg_service_genre_suppress.size; svc_ref_index++)
            {
                f_se_cfg_service_genre_suppress.genre[svc_ref_index] =
                    se_cfg_service_genre_suppress->genre[svc_ref_index];
            }
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    updateServiceTypeSuppressionList(SE_CFG_SERVICE_TYPE_SUPPRESS *se_cfg_service_type_suppress, SE_BOOLEAN *data_changed)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;
        SEUBYTE  svc_ref_index = 0;
        SEUBYTE  *temp_memory = f_se_cfg_service_type_suppress.service_type;

        if((NULL != se_cfg_service_type_suppress) && (NULL != data_changed))
        {
            sestatus = SESTATUS_ERROR;
            *data_changed = SE_FALSE;
            if(NULL != temp_memory)
            {
                if((f_se_cfg_service_type_suppress.size != 0) &&
                    (isNewSuppressionListIsSameAsOlder(SE_SUPPRESSION_TYPE_SERVICE_TYPE, se_cfg_service_type_suppress) == SE_TRUE))
                {
                    return SESTATUS_OK;
                }
            }
        }

        if(sestatus != SESTATUS_ILLEGAL_PARAMETER)
        {
            if(se_cfg_service_type_suppress->size > 0)
            {
                temp_memory = (SEUBYTE*)SEHPAPI_Malloc((SEULONG)(se_cfg_service_type_suppress->size*sizeof(SEUBYTE)));
                if(temp_memory != NULL)
                {
                    SEHPAPI_Free(f_se_cfg_service_type_suppress.service_type);
                    f_se_cfg_service_type_suppress.service_type= temp_memory;
                    sestatus = SESTATUS_OK;
                }
            }
            else
            {
                sestatus = SESTATUS_OK;
            }
        }

        if(sestatus == SESTATUS_OK)
        {
            f_se_cfg_service_type_suppress.size = se_cfg_service_type_suppress->size;
            *data_changed = SE_TRUE;
            for(svc_ref_index = 0; svc_ref_index<f_se_cfg_service_type_suppress.size; svc_ref_index++)
            {
                f_se_cfg_service_type_suppress.service_type[svc_ref_index] =
                    se_cfg_service_type_suppress->service_type[svc_ref_index];
            }
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    retrieveServiceSuppressionList(SE_CFG_SERVICE_SUPPRESS *se_cfg_service_suppress)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;
        SEUBYTE  svc_ref_index = 0;

        if((NULL != se_cfg_service_suppress) && (se_cfg_service_suppress->size > 0) && (se_cfg_service_suppress->size <= f_se_cfg_service_suppress.size))
        {
            for(svc_ref_index = 0; svc_ref_index<se_cfg_service_suppress->size; svc_ref_index++)
            {
                se_cfg_service_suppress->se_service_ref[svc_ref_index].service_id =
                    f_se_cfg_service_suppress.se_service_ref[svc_ref_index].service_id;
                se_cfg_service_suppress->se_service_ref[svc_ref_index].transport_stream_id =
                    f_se_cfg_service_suppress.se_service_ref[svc_ref_index].transport_stream_id;
                se_cfg_service_suppress->se_service_ref[svc_ref_index].original_network_id =
                    f_se_cfg_service_suppress.se_service_ref[svc_ref_index].original_network_id;
            }
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    retrieveGenreSuppressionList(SE_CFG_SERVICE_GENRE_SUPPRESS *se_cfg_genre_suppress)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;
        SEUBYTE  svc_ref_index = 0;

        if((NULL != se_cfg_genre_suppress) && (se_cfg_genre_suppress->size > 0) && (se_cfg_genre_suppress->size <= f_se_cfg_service_genre_suppress.size))
        {
            for(svc_ref_index = 0; svc_ref_index<se_cfg_genre_suppress->size; svc_ref_index++)
            {
                se_cfg_genre_suppress->genre[svc_ref_index] = f_se_cfg_service_genre_suppress.genre[svc_ref_index];
            }
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    retrieveServiceTypeSuppressionList(SE_CFG_SERVICE_TYPE_SUPPRESS *se_cfg_type_suppress)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;
        SEUBYTE  svc_ref_index = 0;

        if((NULL != se_cfg_type_suppress) && (se_cfg_type_suppress->size > 0) && (se_cfg_type_suppress->size <= f_se_cfg_service_type_suppress.size))
        {
            for(svc_ref_index = 0; svc_ref_index<se_cfg_type_suppress->size; svc_ref_index++)
            {
                se_cfg_type_suppress->service_type[svc_ref_index] = f_se_cfg_service_type_suppress.service_type[svc_ref_index];
            }
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    updateDurationThreshold(SEULONG *threshold)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(NULL != threshold)
        {
            f_min_duration_threshold = *threshold;
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    retrieveDurationThreshold(SEULONG *threshold)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(NULL != threshold)
        {
            *threshold = f_min_duration_threshold;
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    updateChChangeDataOverrideDuration(SEUBYTE *override_ur)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(NULL != override_ur)
        {
            f_ch_change_data_override_duration = *override_ur;
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    retrieveChChangeDataOverrideDuration(SEUBYTE *override_ur)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(NULL != override_ur)
        {
            *override_ur = f_ch_change_data_override_duration;
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    updateIdleTime(SEULONG *idle_time)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(NULL != idle_time)
        {
            f_max_idle_time = *idle_time;
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    retrieveIdleTime(SEULONG *idle_time)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(NULL != idle_time)
        {
            *idle_time = f_max_idle_time;
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    updateChChangeTabWeekImportance(SE_CH_CHANGE_WEEK_IMPORTANCE *param)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER  ;
        SEUBYTE  i_index  = 0                           ;
        SEUBYTE  d_index  = 0                           ;

        if((param != NULL) && (param->size > 0) && (NULL != param->week_importance))
        {
            f_h_change_week_importance.size = (param->size < MAX_NUM_CH_TAB) ? param->size : MAX_NUM_CH_TAB;

            f_h_change_week_importance.week_importance[d_index++] = param->week_importance[0];
            for(i_index = (f_h_change_week_importance.size - 1); i_index > 0; i_index--, d_index++)
            {
                f_h_change_week_importance.week_importance[d_index] = param->week_importance[i_index];
            }
            sestatus = SESTATUS_OK;

        }
        return sestatus;
    }

_PUBLIC_ void
    SECONFIGAPI_ConstructWeekImportance(_in_ SEUSHORT active_table_index)
    {
        _PRIVATE_ SE_BOOLEAN            done     = SE_FALSE;
        SESTATUS                        sestatus = SESTATUS_ERROR;
        SE_CH_CHANGE_WEEK_IMPORTANCE    write_buffer     = {0};
        SEUSHORT                        i_index = 0;
        SEUSHORT                        d_index = 0;

        if((done == SE_FALSE) && (active_table_index > 0) && (active_table_index < MAX_NUM_CH_TAB))
        {
            write_buffer.size = f_h_change_week_importance.size;
            for (i_index = active_table_index, d_index = 0; d_index < write_buffer.size; d_index++, i_index=(++i_index)%write_buffer.size)
            {
                write_buffer.week_importance[i_index] = f_h_change_week_importance.week_importance[d_index];
            }
            /* Write back the data */
            for(i_index = 0; i_index<write_buffer.size; i_index++)
            {
                f_h_change_week_importance.week_importance[i_index] = write_buffer.week_importance[i_index];
            }
            done = SE_TRUE;
        }

#ifdef SE_DEBUG
        SE_INFO_DBG(("\nSE::SECONFIGAPI_ConstructWeekImportance\n"));
        for (i_index=0; i_index<(f_h_change_week_importance.size); i_index++)
        {
            SE_INFO_DBG(("f_h_change_week_importance.week_importance[%d]=%d\n", i_index,f_h_change_week_importance.week_importance[i_index]));
        }
#endif
    }

_PUBLIC_ void
    SECONFIGAPI_ReArrangeWeekImportance(_in_ SEUSHORT active_table_index)
    {
        SESTATUS                        sestatus            = SESTATUS_ERROR;
        SE_CH_CHANGE_WEEK_IMPORTANCE    write_buffer        = {0};
        SEUSHORT                        i_index             = 0;
        SEUSHORT                        d_index             = 0;
        SEUBYTE                         temp                = 0;

        if(active_table_index < MAX_NUM_CH_TAB)
        {
            write_buffer.size = f_h_change_week_importance.size;
            temp = f_h_change_week_importance.week_importance[write_buffer.size - 1];
            for(i_index = 1; i_index<write_buffer.size; i_index++)
            {
                write_buffer.week_importance[i_index] = f_h_change_week_importance.week_importance[(i_index-1)];
            }
            write_buffer.week_importance[0] = temp;

            /* Write back the data */
            for(i_index = 0; i_index<write_buffer.size; i_index++)
            {
                f_h_change_week_importance.week_importance[i_index] = write_buffer.week_importance[i_index];
            }
#ifdef SE_DEBUG
            SE_INFO_DBG(("\nSE::SECONFIGAPI_ReArrangeWeekImportance\n"));
            for (i_index=0; i_index < f_h_change_week_importance.size; i_index++)
            {
                SE_INFO_DBG(("f_h_change_week_importance.week_importance[%d]=%d\n", i_index,f_h_change_week_importance.week_importance[i_index]));
            }
#endif
        }
    }

_PRIVATE_ SESTATUS
    retrieveChChangeTabWeekImportance(SE_CH_CHANGE_WEEK_IMPORTANCE *param)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;
        SEUBYTE  i_index  = 0                           ;

        if((param != NULL) && (NULL != param->week_importance))
        {
            param->size = f_h_change_week_importance.size;

            for(i_index = 0; i_index<param->size; i_index++)
            {
                param->week_importance[i_index] = f_h_change_week_importance.week_importance[i_index];
            }
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    retrieveLoggingEnabledMode(SE_ENABLE_LOG *param)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(param != NULL)
        {
            param->enable_mode = f_se_enable_mode.enable;

            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    updateLoggingEnabledMode(SE_ENABLE_LOG *param)
    {
        SESTATUS        sestatus = SESTATUS_ILLEGAL_PARAMETER;
        SE_ENABLE_LOG   payload = {0};

        if(param != NULL)
        {
            payload.enable_mode = f_se_enable_mode.enable = param->enable_mode;
            payload.clear_rec = param->clear_rec;

            sestatus = SENVRAM_PutSEEnableMode(f_file_handle_wr, &f_se_enable_mode);

            if((f_se_enable_mode.enable == SE_FALSE) && (payload.clear_rec == SE_TRUE))
            {
                sestatus = SEAPI_SendSelfEvent(SE_EV_ENABLE_LOGGING, &payload, sizeof(SE_ENABLE_LOG));
            }
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    updateUserId(SEUBYTE *param)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(param != NULL)
        {
            f_active_user_id = *param;
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    retrieveUserId(SEUBYTE *param)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(param != NULL)
        {
            *param= f_active_user_id;
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    updateChChangeWeightage(SE_CH_CHANGE_WEIGHTAGE *param)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(param != NULL)
        {
            /*memcpy(&f_se_ch_change_weightage, param, sizeof(SE_CH_CHANGE_WEIGHTAGE));*/
            f_se_ch_change_weightage = *param;
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    retrieveChChangeWeightage(SE_CH_CHANGE_WEIGHTAGE *param)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(param != NULL)
        {
            /*memcpy(&f_se_ch_change_weightage, param, sizeof(SE_CH_CHANGE_WEIGHTAGE));*/
            *param = f_se_ch_change_weightage;
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    updateMinPersistDuration(SEUBYTE *duration)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(NULL != duration)
        {
            f_min_persist_duration = *duration;
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }


_PRIVATE_ SESTATUS
    retrieveMinPersistDuration(SEUBYTE * param)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(param != NULL)
        {
            *param = f_min_persist_duration;
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    updateAllGenreCombinations(SE_CFG_ALL_GENRE_COMBOS *genre_combos)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(NULL != genre_combos)
        {
            f_se_all_genre_combos.size = genre_combos->size;
            memcpy(&f_se_all_genre_combos.all_genres,genre_combos->all_genres, sizeof(SE_CFG_GENRE_SUBGENRE_COMBO)*SE_MAX_MAIN_GENRES);
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    retrieveAllGenreCombinations(SE_CFG_ALL_GENRE_COMBOS *param)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(param != NULL)
        {
            if(f_se_all_genre_combos.size > 0)
            {
                param->size = f_se_all_genre_combos.size;
                memcpy(param->all_genres, &f_se_all_genre_combos.all_genres, sizeof(SE_CFG_GENRE_SUBGENRE_COMBO)*SE_MAX_MAIN_GENRES);
                sestatus = SESTATUS_OK;
            }
            else
            {
                sestatus = SESTATUS_ERROR;
            }
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    LoadDataEnableModeFromPersistentStore(void)
    {
        SE_BOOLEAN  is_file_avl = SE_FALSE;
        SESTATUS    se_status   = SESTATUS_ERROR;

        is_file_avl = SEHPFS_IsFileAvailable(NVRAM);
        if(SE_TRUE == is_file_avl) /* File is available so read and initialize our table */
        {
            se_status = SEHPFS_OpenFile(NVRAM, SE_O_RDONLY, 0, SE_FALSE, &f_file_handle_wr);
            SE_ERROR_DBG(("\nSE:: LoadDataEnableModeFromPersistentStore SEHPFS_OpenFile status %d", se_status));
            if(se_status == SESTATUS_OK)
            {
                se_status = SENVRAM_GetSEEnableMode(f_file_handle_wr, &f_se_enable_mode);
                SE_ERROR_DBG(("\nSE:: LoadDataEnableModeFromPersistentStore SENVRAM_GetSEEnableMode f_se_enable_mode.enable %d status %d", f_se_enable_mode.enable, se_status));
                if(se_status != SESTATUS_OK)
                {
                    f_se_enable_mode._inuse_and_checksum = 0;
                    f_se_enable_mode.enable              = SE_TRUE;
                    se_status = SENVRAM_PutSEEnableMode(f_file_handle_wr, &f_se_enable_mode);
                    SE_ERROR_DBG(("\nSE:: LoadDataEnableModeFromPersistentStore status %d", se_status));
                }
            }
        }

        return se_status;
    }

_PRIVATE_ SESTATUS
    updateSuspendLogging(SE_SUSPEND_LOG *param)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(param != NULL)
        {
            if(param->suspend_logging == SE_TRUE)
            {
                /* add the current reason to the existing */
                f_suspend_log.reason |= param->reason;
                f_suspend_log.suspend_logging = SE_TRUE;
            }
            else
            {
                /*Resume logging*/
                if((param->reason == SE_SUSPEND_LOGGING_REASON_CH_VALIDATION) ||
                    (param->reason == SE_SUSPEND_LOGGING_REASON_STANDBY))
                {
                    f_suspend_log.reason = SE_SUSPEND_LOGGING_REASON_NONE;
                }
                else
                {
                    /* clear the current reason from the existing */
                    f_suspend_log.reason &= ~param->reason;
                }
                if(f_suspend_log.reason == SE_SUSPEND_LOGGING_REASON_NONE)
                {
                    f_suspend_log.suspend_logging = SE_FALSE;
                }
            }
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

_PRIVATE_ SESTATUS
    retrieveSuspendLogging(SE_SUSPEND_LOG *param)
    {
        SESTATUS sestatus = SESTATUS_ILLEGAL_PARAMETER;

        if(param != NULL)
        {
            *param = f_suspend_log;
            sestatus = SESTATUS_OK;
        }

        return sestatus;
    }

