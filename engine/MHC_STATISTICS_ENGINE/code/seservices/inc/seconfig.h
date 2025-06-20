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
*  Task/Module Name    :  Statistic Engine Services Module					  *
*  File Name           :  seconfig.h										  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface of Statistic Engine's configuration		  *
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


#ifndef _SE_CONFIG_H_
#define _SE_CONFIG_H_

#define	SE_CH_CHANGE_MASK_NONE 			(0x00)
#define	SE_CH_CHANGE_MASK_ALL 			(0x07)
#define	SE_CH_CHANGE_MASK_DURATION 		(0x01)
#define	SE_CH_CHANGE_MASK_HIT 			(0x02)
#define	SE_CH_CHANGE_MASK_START_TIME 	(0x04)

typedef enum
	_SE_CFG_TYPE_
	{
		SE_CFG_SERVICE_SUPPRESSION = 0, /* Read/Write, array of SE_SERVICE_REF.  Input to this event is SE_CFG_SERVICE_SUPPRESS */
		SE_CFG_SERVICE_GENRE_SUPPRESSION, /* Read/Write, array of SE_SERVICE_REF.  Input to this event is SE_CFG_SERVICE_SUPPRESS */
		SE_CFG_MIN_THRESHOLD_TIME, /* Read/Write, minium duration threshold time in SEULONG */
		SE_CFG_MAX_IDLE_TIME, /**/
		SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION, /* From 5th table */
		SE_CFG_CH_CHANGE_WEIGHTAGE,
		SE_CFG_CH_CHANGE_TAB_FIELD_IMPORTANCE,
		SE_CFG_ENABLE_LOGGING,
        SE_CFG_USER_ID
	}SE_CFG_TYPE;

typedef enum
	_SE_SUPPRESSION_TYPE_
	{
		SE_SUPPRESSION_TYPE_SERVICE = 0,
		SE_SUPPRESSION_TYPE_SERVICE_GENRE
	}SE_SUPPRESSION_TYPE;

typedef struct
	_SE_ENABLE_LOG
	{
		SE_BOOLEAN 		enable_mode;
		SE_BOOLEAN		clear_rec;
	}SE_ENABLE_LOG;

typedef struct
	_SE_CH_CHANGE_WEIGHTAGE_
	{
		SEUBYTE weightage_mask;
		SEUBYTE weightage_of_duration;
		SEUBYTE weightage_of_hit;
		SEUBYTE weightage_of_start_time;
	}SE_CH_CHANGE_WEIGHTAGE;

typedef struct
	_SE_CH_CHANGE_WEEK_IMPORTANCE_
	{
		SEUBYTE size;
		SEUBYTE week_importance[MAX_NUM_CH_TAB];
	}SE_CH_CHANGE_WEEK_IMPORTANCE;

typedef struct
	_SE_CFG_SERVICE_SUPPRESS_
	{
		SEUBYTE size;
		SE_SERVICE_REF *se_service_ref;
	}SE_CFG_SERVICE_SUPPRESS;

typedef struct
	_SE_CFG_SERVICE_GENRE_SUPPRESS_
	{
		SEUBYTE size;
		SEUBYTE *genre;
	}SE_CFG_SERVICE_GENRE_SUPPRESS;

typedef struct
_SE_AUTO_FAV_CONFIG_LOG_PL_
{
    SEUSHORT se_autofav_list_size;
    SEULONG  se_min_threshold_time;
    SEULONG  se_idle_time;
    SEUBYTE  se_data_overwrite_duration;
    SE_CH_CHANGE_WEIGHTAGE       se_change_weightage;
    SE_CH_CHANGE_WEEK_IMPORTANCE se_change_week_imp;
}SE_AUTO_FAV_CONFIG_LOG_PL;

typedef struct
_SE_SUPRESSION_LIST_UPDATE_
{
    SE_SUPPRESSION_TYPE se_suppresion_list_type;
} SE_SUPRESSION_LIST_UPDATE;

typedef void
    (*SuppressionListUpdateClBk)(SE_SUPPRESSION_TYPE type, void *new_suppression_list);

_PUBLIC_ SESTATUS
    SECONFIGAPI_RegisterSuppressionListUpdateHandler(SE_SUPPRESSION_TYPE type, SuppressionListUpdateClBk handler);

_PUBLIC_ SESTATUS
    SECONFIGAPI_Init(void);

_PUBLIC_ SESTATUS
    SECONFIGAPI_Handler(SEULONG event, void *payload);

_PUBLIC_ SESTATUS
	SECONFIGAPI_SetConfigParam(_in_ SE_CFG_TYPE cfg_type, _in_ void *param);

_PUBLIC_ SESTATUS
	SECONFIGAPI_GetConfigParam(_in_ SE_CFG_TYPE cfg_type, _out_ void *param);

_PUBLIC_ SE_BOOLEAN
	SECONFIGAPI_IsChannelSuppressed(_in_ SE_SERVICE_REF *svc);

_PUBLIC_ SE_BOOLEAN
	SECONFIGAPI_IsGenreSuppressed(_in_ SEUBYTE genre);

_PUBLIC_ void
	SECONFIGAPI_ConstructWeekImportance(_in_ SEUSHORT active_table_index);

_PUBLIC_ void
	SECONFIGAPI_ReArrangeWeekImportance(_in_ SEUSHORT active_table_index);

#endif /* _SE_CONFIG_H_ */

