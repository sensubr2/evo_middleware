/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : CORE
*  Task/Module Name         : MH.SI
*  File Name                : mhsi_qc_ext_evt.h
*  Author                   : KANNAN VELLAIAH
*  Originated               : 07Apr2014
*
*  Description              : API header file for MH.SI QC sub-component.
*                             It exposes all the data structures and functions
*                             of QC.
*
******************************************************************************/
#ifndef __MHSI_QC_EXT_EVT__
#define __MHSI_QC_EXT_EVT__

#ifdef __cplusplus
extern "C" {
#endif

/*!
 *  @brief  Type of queries that will be performed.
 */
typedef enum MHSI_QC_QUERY_TYPE_EVENT_EXT_TAG
{
    MHSI_QC_QUERY_TYPE_EVENT_EXT_UNDEF,
    MHSI_QC_QUERY_TYPE_EVENT_EXT_BY_EHANDLE,
    MHSI_QC_QUERY_TYPE_EVENT_EXT_BY_TIME_HANDLE,
    MHSI_QC_QUERY_TYPE_EVENT_EXT_BY_TIME_HANDLE_EX,
    MHSI_QC_QUERY_TYPE_EVENT_EXT_LASTVALUE
}MHSI_QC_QUERY_TYPE_EVENT_EXT;

/*!
 *  @brief  Structure to store the content and event information
 */
typedef struct  MHSI_INT_EVT_CONT_INFO_EXT_TAG
{
    uint32_t    event_id;               /*!< Event ID */
    uint32_t    duration;               /*!< Duration */
    uint32_t    genre_rating;           /*!< Genre Rating */
    uint32_t    flags;                  /*!< Flags */
    uint32_t    c_handle;               /*!< Content handle */
    uint16_t    cnt_binxml_frag_len;    /*!< Content Binxml Length */
    uint16_t    ent_binxml_frag_len;    /*!< Group Binxml Length */
    char        *cnt_binxml_frag;       /*!< Content Binxml  */
    char        *ent_binxml_frag;       /*!< Event Binxml  */

} MHSI_INT_EVT_CONT_INFO_EXT;

typedef struct  MHSI_INT_EVT_QUERY_INFO_EXT_TAG
{
    MHSI_INT_EVT_CONT_INFO_EXT *evt_cont_info;

    uint32_t     seg_start_time;        /*!< Start time of the segment */
    uint32_t     seg_end_time;          /*!< End time of the segment */
    bool         inclusive_start_time;  /*!< boolean flag to include event
                                             starting before the start time
                                             of the window */
    bool         inclusive_end_time;    /*!< boolean flag
                                             to include event ending after the
                                             end time of the window */

}MHSI_INT_EVT_QUERY_INFO_EXT;


/*!
 *  @brief  Structure to store parsed information of input param bag
 */
typedef struct MHSI_QC_INT_PARAM_INFO_EXT_TAG
{
    uint32_t param_bit_info;

    /*!< Some private flags associated with the MH.SI query input structure */
    uint32_t private_flags;

    /*!< MHSI_API_IN_PARAM_TYPE_I_EVENT_ID Event Identifier of an event */
    uint32_t event_id;

    /*!< MHSI_API_IN_PARAM_TYPE_A_START_TIME StartTime to look for events */
    uint32_t start_time;

    /*!< MHSI_API_IN_PARAM_TYPE_A_END_TIME EndTime to restrict lookup */
    uint32_t end_time;

    /*!< MHSI_API_IN_PARAM_TYPE_I_CURRENCY_ID Filter by CurrencyID */
    uint32_t currency_id;

    /*!< MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST Filter by
                service reference (MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST) */
    MHSI_API_SERVICE_REF *service_reference;
    uint32_t num_of_service_refs;

    /*!< MHSI_API_IN_PARAM_TYPE_A_START_TIME boolean
        inclusive to include the current running event or not */
    bool inclusive_start_time;

    /*!< MHSI_API_IN_PARAM_TYPE_A_END_TIME boolean inclusive to
     include the event whose end time is greater then the endtime asked */
    bool inclusive_end_time;

}MHSI_QC_INT_PARAM_INFO_EXT;


/*!
 *  @brief  Structure to all the information in single entity
 */
typedef struct MHSI_QC_INT_EVENT_CRITERIA_EXT_TAG
{
    MHSI_API_INPUT_EVENT_EXT    *event_criteria;    /*!< Event Criteria
                                                      given by client */
    MHSI_API_OUTPUT_EVENT_EXT   *output_events;    /*!< Output param
                                                      bag information */
    MHSI_QC_INT_PARAM_INFO_EXT  *in_param;            /*!< Input param parsed
                                                            information */
    uint32_t                    event_results_counts; /*<Event result counts */
    /* Add here if any additional field require */
}MHSI_QC_INT_EVENT_CRITERIA_EXT;

/*!
 *  @brief  structure holding the request fields for fetching complete event.
 */
typedef struct MHSI_QC_INT_EVENT_REQUEST_EXT_TAG
{
    uint32_t e_handle;          /*!< unique e_handle of particular segment */
    uint32_t seg_start_time;    /*!< epoch start time of the segment */
    uint32_t seg_end_time;      /*!< epoch end time of the segment */
}MHSI_QC_INT_EVENT_REQUEST_EXT;

/*!
 *  @brief  Structure to store the handle information from call back
 */
typedef struct MHSI_QC_INT_QUERIED_EVENT_EXT_TAG
{
    uint32_t e_handle; /*!<  e handle of an event */
    uint32_t c_handle; /*!<  c handle of an event */
    uint32_t event_id; /*!<  event id of an event */
    uint32_t start_time; /*!< start time of the event */
    uint32_t duration;   /*!< duration of the event */
}MHSI_QC_INT_QUERIED_EVENT_EXT;

/*!
 *  @brief  Structure to query information for each segment
 */
typedef struct MHSI_QC_INT_QUERY_INFO_EXT_TAG
{
    MHSI_QC_INT_QUERIED_EVENT_EXT *p_evtinfo; /*!< memory to store event
                                                            information */
    uint32_t max_event_count;      /*!< maximum information can be stored */
    uint32_t serv_hdl;             /*!< Service handle */
    uint32_t last_event_id;        /*!< Previous event stored */
    uint32_t num_handles;          /*!< number of event stored inside  */
    uint32_t seg_start_time;       /*!< Segment start time */
    uint32_t seg_end_time;         /*!< Segment end time */
    uint32_t win_start_time;       /*!< Window start time */
    uint32_t win_end_time;         /*!< Window end time */
    bool     inclusive_start_time;
    bool     inclusive_end_time;
}MHSI_QC_INT_QUERY_INFO_EXT;


/*!
 *  @brief  Structure to query information for each segment
 */
typedef struct MHSI_QC_INT_QUERY_EVENT_INFO_EXT_TAG
{
    MHSI_INT_EVT_CONT_INFO_EXT     *p_evtinfo;            /*!< memory to store event information */
    MHSI_QC_INT_EVENT_CRITERIA_EXT *p_input_criteria; /*!< memory to store event information */
    uint32_t max_event_count;      /*!< maximum information can be stored */
    uint32_t serv_hdl;             /*!< Service handle */
    uint32_t last_event_id;        /*!< Previous event stored */
    uint32_t seg_start_time;       /*!< Segment start time */
    uint32_t seg_end_time;         /*!< Segment end time */
    uint32_t win_start_time;       /*!< Window start time */
    uint32_t win_end_time;         /*!< Window end time */
    bool     inclusive_start_time;
    bool     inclusive_end_time;
} MHSI_QC_INT_QUERY_EVENT_INFO_EXT;

#ifdef __cplusplus
    }
#endif

#endif /* __MHSI_QC_EXT_EVT__ */

