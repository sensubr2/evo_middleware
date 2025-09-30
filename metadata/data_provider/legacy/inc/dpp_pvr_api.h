/*****************************************************************************
*  Copyright (c) 2013       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS/CISCO Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Data Provider PPS Query
*  Task/Module Name     : DP PPS query
*  File Name                  : dpp_pvr_api.h
*  Author                      : Sourav Dutta
*  Originated                 : 1-Feb-2016
*
*  Description               : This file provides the interfaces required by the
*                                    clients to interact with the data provider for content info
*
******************************************************************************/


#ifndef __INC_DP_LEGACY_PVR_API__
#define __INC_DP_LEGACY_PVR_API__


#ifdef __cplusplus
 extern  "C"
 {
#endif

#define DP_PVR_CATALOG_OBJ_MAX_LENGTH             (64U)
#define DP_PVR_CATALOG_OBJ_MAX_SYNOPSIS_LENGTH    (255U)
#define DP_PVR_CATALOG_OBJ_MAX_REC_ERROR_LENGTH     (128U)
#define DP_PVR_PLANNER_BOOKING_MD5DIGEST_LEN        (33)
#define DP_PVR_PLANNER_SHOW_ID_LEN                  (64)

 typedef enum _DP_PVR_BOOKING_TYPE
 {
     DP_PVR_BOOKING_TYPE_UNDEF,             /*Undefined type        (0) */
     DP_PVR_BOOKING_TYPE_REMIND,            /*reminder                 (1) */
     DP_PVR_BOOKING_TYPE_RECORD,            /*recording                (2) */
     DP_PVR_BOOKING_TYPE_DOWNLOAD,          /*download                (3) */
     DP_PVR_BOOKING_TYPE_LAST
 }DP_PVR_BOOKING_TYPE;

 typedef enum _DP_PVR_BOOKING_STRATEGY
 {
     DP_PVR_BOOKING_STRATEGY_UNDEF,             /*Undefined type       (0) */
     DP_PVR_BOOKING_STRATEGY_TIME,              /*TBR                       (1) */
     DP_PVR_BOOKING_STRATEGY_SCHEDULE,          /*schedule                (2) */
     DP_PVR_BOOKING_STRATEGY_ONDEMAND,          /*ondemand              (3) */
     DP_PVR_BOOKING_STRATEGY_LAST
 }DP_PVR_BOOKING_STRATEGY;

 typedef enum _DP_PVR_BOOKING_RECURRANCE
 {
     DP_PVR_BOOKING_RECURRANCE_UNDEF,             /*Undefined type          (0) */
     DP_PVR_BOOKING_RECURRANCE_SINGLE,            /*single Occurrence      (1) */
     DP_PVR_BOOKING_RECURRANCE_MULTIPLE,          /*multiple Occurrence   (2) */
     DP_PVR_BOOKING_RECURRANCE_LAST
 }DP_PVR_BOOKING_RECURRANCE;

 typedef enum _DP_PVR_DB_TYPE_
 {
     DP_PVR_DB_TYPE_PLANNER = 0,
     DP_PVR_DB_TYPE_SIGNUP,
 } DP_PVR_DB_TYPE;

 typedef enum _DP_PVR_RECORDING_STATUS_ {
     DP_PVR_RECORDING_STATUS_ILLEGAL          = 0,    /* No available status*/
     DP_PVR_RECORDING_STATUS_BOOKED           = 1,    /* Event booked for recording*/
     DP_PVR_RECORDING_STATUS_STARTING         = 2,    /* Event is starting record process*/
     DP_PVR_RECORDING_STATUS_IN_PROGRESS      = 3,    /* Event is currently recording */
     DP_PVR_RECORDING_STATUS_ENDING           = 4,    /* Event is ending recording process*/
     DP_PVR_RECORDING_STATUS_ENDED            = 5,    /* Event recording has ended */
     DP_PVR_RECORDING_STATUS_SUSPENDED        = 6,    /* Event recording is temporarily suspended */
     DP_PVR_RECORDING_STATUS_LAST                     /* Dummy last value */
 } DP_PVR_RECORDING_STATUS;

 /*content details obj for catalog item*/
 typedef struct _DP_PVR_DETAILED_CONTENT_OBJ_
 {
     UBYTE      synopsis[DP_PVR_CATALOG_OBJ_MAX_SYNOPSIS_LENGTH];               /*synopsis for catalog item*/
     USHORT     rating;                                                         /*parental rating of catalog item*/
     UBYTE      genre;                                                          /*genre of catalog item*/
     UBYTE      sub_genre;                                               /*subgenre of catalog item*/
     /*Can be extended for other properties*/
 }DP_PVR_DETAILED_CONTENT_OBJ;

 /*channel info*/
 typedef struct _DP_PVR_CHANNEL_OBJ_
 {
    ULONG       logical_channel_no;
    UBYTE       locator[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    UBYTE       channel_name[DP_PVR_CATALOG_OBJ_MAX_LENGTH];
    UBYTE       channel_type[DP_PVR_CATALOG_OBJ_MAX_LENGTH];
 }DP_PVR_CHANNEL_OBJ;

 /*catalog item details*/
 typedef struct _DP_PVR_CATALOG_ITEM_DETAILS_
 {
    ULONG                               time_created;                                               /*UTC time when item was created, convert to date-time format for JSON res*/
    ULONG                               time_lastmodified;                                          /*UTC time when item was modified, convert to date-time format for JSON res*/
    ULONG                               start_time;                                                 /*start time of catalog item in UTC, convert to date-time format for JSON res*/
    ULONG                               duration;                                                   /*duration of catalog item, convert to time format for JSON res*/
    ULONG                               booking_start_time;                                         /*schedule start time in UTC, convert to date-time format for JSON res*/
    ULONG                               booking_duration;                                           /*schedule duration of catalog item, convert to time format for JSON res*/
    ULONG                               size_on_disk;                                               /*disk occupied */
    ULONG                               last_viewed_position;                                       /*last viewed position,  convert to time format for JSON res viewed obj*/
    DP_PVR_BOOKING_TYPE                 event_type;                                                 /*booking type of the event*/
    DP_PVR_BOOKING_STRATEGY             booking_strategy;                                           /*booking strategy of the event*/
    DP_PVR_BOOKING_RECURRANCE           booking_recurrence;                                         /*booking recurrence of the event*/
    UBYTE                               type[DP_PVR_CATALOG_OBJ_MAX_LENGTH];                        /*Type of item - LINEAR-RECORDING, REMINDER, PDL, RECURRENCE*/
    UBYTE                               booking_type[DP_PVR_CATALOG_OBJ_MAX_LENGTH];                /*booking type - EVENT/TIME*/
    UBYTE                               state[DP_PVR_CATALOG_OBJ_MAX_LENGTH];                       /*State of item - BOOKED, RECORDING, RECORDED, DOWNLOADING, DOWNLOADED, FAILED, DELETED, EXPIRED, ACTIVE*/
    UBYTE                               recurrence[DP_PVR_CATALOG_OBJ_MAX_LENGTH];                  /*type of recurrence - SERIES, DAILY, WEEKLY etc.*/
    UBYTE                               title[DP_PVR_CATALOG_OBJ_MAX_LENGTH];                       /*Title of catalog item*/
    UBYTE                               error[DP_PVR_CATALOG_OBJ_MAX_REC_ERROR_LENGTH];                       /*The reason catalog item has the state FAILED*/
    UBYTE                               uri[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];                /*uri for PVR catalog item*/
    UBYTE                               channel_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];         /*dvb url for catalog item*/
    UBYTE                               scheduleInstance[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];   /*Schedule Instance details*/
    UBYTE                               series_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];          /*series id for catalog item*/
    DP_PVR_DETAILED_CONTENT_OBJ         content;                                                    /*content details for catalog item*/
    DP_PVR_CHANNEL_OBJ                  channel;
    BOOLEAN                             playable;                                                   /*is asset playable - PDL*/
    BOOLEAN                             keep;                                                       /*keep flag for content in disk*/
    /*Can be extended for PVR obj, error for failure reason*/
 }DP_PVR_CATALOG_ITEM_DETAILS;


 typedef struct _DP_PVR_PLANNER_PROPS_VALUES_
 {
     ULONG is_show;
     ULONG sync_flags;
     ULONG event_start_time;
     ULONG event_duration;
     ULONG booking_status;
     ULONG booking_type;
     ULONG content_status;
     ULONG rec_reason;
     ULONG rec_start_time;
     ULONG rec_duration;
     ULONG signup_hdl;
     DVB_EVENT_REF   event_ref;
     UBYTE show_id[DP_PVR_PLANNER_SHOW_ID_LEN];
     UBYTE md5_digest[DP_PVR_PLANNER_BOOKING_MD5DIGEST_LEN];
     ULONG is_download_event;
     ULONG series_id;
 } DP_PVR_PLANNER_PROPS_VALUES;

 typedef struct _DP_PVR_SIGNUP_PROPS_VALUES_
 {
     ULONG sync_flags;
     ULONG series_id;
     UBYTE show_id[DP_PVR_PLANNER_SHOW_ID_LEN];
 } DP_PVR_SIGNUP_PROPS_VALUES;

 typedef struct _DP_PVR_PLANNER_DELETE_TABLE_PROPS_
 {
     ULONG program_id;
 } DP_PVR_PLANNER_DELETE_TABLE_PROPS;

 typedef struct _DP_PVR_SIGNUP_DELETE_TABLE_PROPS_
 {
     ULONG signup_hdl;
     ULONG series_id;
     UBYTE show_id[DP_PVR_PLANNER_SHOW_ID_LEN];
 } DP_PVR_SIGNUP_DELETE_TABLE_PROPS;

 typedef struct _DP_PVR_PLANNER_QUERY_PARAMS_
 {
    /* Input param: filter -> record status  --> Events filtered based on recording status */
    DP_PVR_RECORDING_STATUS *record_status_list;
    /* Input param: filter -> no_of_record_status --> variable tells the list of DP_PVR_RECORDING_STATUS */
    ULONG   no_of_record_status;

    /* Input param: filter -> Sync flag --> Events filltered based on sync flags */
    ULONG   sync_flag_mask;

    /* Input param: filter --> Time boundary --> Events filltered based current time + query_all_events_time_from_cur_time*/
    LONG   query_all_events_time_from_cur_time;

    /* Input param: this variable tells the size of planner_pgm_list buffer */
    ULONG   max_planner_items;

    /* Output param: planner_pgm_list --> this buffer contains list of programs which will be filtered
                                          based on above filter(s) */
    DP_PVR_PLANNER_DELETE_TABLE_PROPS   *planner_pgm_list;

    /* Output param: filled_items_count --> this variable tell no.of DP_PVR_PLANNER_DELETE_TABLE_PROPS filled
                                            based on above filter(s) */
    ULONG   filled_items_count;

} DP_PVR_PLANNER_QUERY_PARAMS;

 /*****************************************************************************
  *  Function Name : DPPPVR_API_GetLocatedProgramInfo
  *****************************************************************************/
  /*!
  *  \brief              get prog info based on prog id
  *
  *  \param[IN]      XPROGRAM_ID prog_id
  *
  *  \param[OUT]   DP_PVR_CATALOG_ITEM_DETAILS *catalog_item
  *
  *  \return          DP_API_STATUS_OK - Upon success,
  *                      DP_API_STATUS_NO_DATA - no data for located prog.
  *                      DP_API_STATUS_INTERNAL_SERVER_ERROR - otherwise.
  *
  *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_GetLocatedProgramInfo(DP_PVR_CATALOG_ITEM_DETAILS *catalog_item, ULONG prog_id);

/*****************************************************************************
 *  Function Name : DPPPVR_API_GetPlannerInfoFromProgramID
 *****************************************************************************/
 /*!
 *  \brief          This api used to retrieve required planner.db entries based on given program_id
 *                  This generic api populate columns present in sql query "SQL_STMT_RETRIEVE_PLANNER_PROP" and
 *                  client can use what are all required
 *
 *  \param[IN]      prog_id - program id which is present in planner.db
 *
 *  \param[OUT]     planner_info - data copied from planner.db which are mentioned in SQL_STMT_RETRIEVE_PLANNER_PROP query
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_GetPlannerInfoFromProgramID(ULONG program_id, DP_PVR_PLANNER_PROPS_VALUES *planner_info);

/*****************************************************************************
 *  Function Name : DPPPVR_API_UpdateShowID
 *****************************************************************************/
 /*!
 *  \brief          This api used to update given show id in planner/signup db for the respective given program/signup id
 *
 *  \param[IN]      dpp_table_type - DP_PVR_DB_TYPE -  Table Selection, on which table show id needs to be inserted
 *                                                  ( whether DP_PVR_DB_TYPE_PLANNER or DP_PVR_DB_TYPE_SIGNUP)
 *  \param[IN]      prog_id - program id/signup id which is present in planner/signup db
 *
 *  \param[IN]      show_id - which is to be updated in planner/signup db
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_UpdateShowID(DP_PVR_DB_TYPE dpp_table_type, ULONG program_id, uint8_t* show_id);

/*****************************************************************************
 *  Function Name : DPPPVR_API_InsertIntoDeletedTable
 *****************************************************************************/
 /*!
 *  \brief          This api used to insert given data( mentioned in delete_table_prop)
 *
 *  \param[IN]      delete_table_type - DP_PVR_DB_TYPE -  Table Selection, on which table data needs to be inserted into deleted table
 *                                                  ( whether DP_PVR_DB_TYPE_PLANNER or DP_PVR_DB_TYPE_SIGNUP)
 *
 *  \param[IN]      delete_table_prop- properties will be inserted into DELETED TABLE based on DBP_DB_TYPE
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_InsertIntoDeletedTable(DP_PVR_DB_TYPE delete_table_type, void *delete_table_prop);

/*****************************************************************************
 *  Function Name : DPPPVR_API_GetProgramIDFromShowID
 *****************************************************************************/
 /*!
 *  \brief          This api used to retrieve program id using show id and record status
 *
 *  \param[IN]      show_id - show id given to get program id which is present in planner.db
 *
 *  \param[IN]      rec_status_min_value - this is the minmum value of record status (see #DBP_BOOKING_STATUS enum)
 *
 *  \param[IN]      rec_status_max_value - this is the maximum value of record status refer (see #DBP_BOOKING_STATUS enum)
 *
 *  \param[OUT]     program_id - program id which is present in planner.db
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_GetProgramIDFromShowID( UBYTE *show_id, USHORT rec_status_min_value, USHORT rec_status_max_value, ULONG *program_id);

/*****************************************************************************
 *  Function Name : DPPPVR_API_GetSignupInfoFromSignupID
 *****************************************************************************/
 /*!
 *  \brief          This api used to retrieve required signup.db entries based on given signup ID
 *                  This generic api populate columns present in sql query "SQL_STMT_RETRIEVE_SIGNUP_PROP" and
 *                  client can use what are all required and client can add also
 *
 *  \param[IN]      signup_id - program id which is present in signup.db. Based on this, details will be extraced
 *
 *  \param[OUT]     signup_info - data copied from signup.db which are mentioned in SQL_STMT_RETRIEVE_SIGNUP_PROP query
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_GetSignupInfoFromSignupID(ULONG signup_id, DP_PVR_SIGNUP_PROPS_VALUES *signup_info);

/*****************************************************************************
 *  Function Name : DPPPVR_API_GetAllDeleteTableItems
 *****************************************************************************/
 /*!
 *  \brief          This api used to retrieve all deleted table content from planner/signup db
 *                  This generic api populate deleted table content into delete_table_array.
 *
 *  \param[IN]      delete_table_type - on which table we need deleted table content
 *
 *  \param[IN]      delete_table_array - deleted table content will be filled in this.
 *
 *  \param[IN]      max_array_items - max buffer size of delete_table_array
 *
 *  \param[OUT]     filled_items_count - valid data filled in delete_table_array
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_GetAllDeleteTableItems(
                            DP_PVR_DB_TYPE delete_table_type, void *delete_table_array, ULONG max_array_items, ULONG *filled_items_count);

/*****************************************************************************
 *  Function Name : DPPPVR_API_DeleteFromDeletedTable
 *****************************************************************************/
 /*!
 *  \brief          This api used to delete given entries from  mentioned in table (delete_table_type)
 *
 *  \param[IN]      delete_table_type - DP_PVR_DB_TYPE -  Table Selection, on which table data needs to be inserted into deleted table
 *                                                  ( whether DP_PVR_DB_TYPE_PLANNER or DP_PVR_DB_TYPE_SIGNUP)
 *
 *  \param[IN]      delete_table_prop- properties will be deleted from DELETED TABLE based on DBP_DB_TYPE
 *
 *  \param[IN]      no_of_items- no of items to be deleted from DELETED table of planner/signup db
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_DeleteFromDeletedTable(DP_PVR_DB_TYPE delete_table_type, void *delete_table_prop, ULONG no_of_items);

/*****************************************************************************
 *  Function Name : DPPPVR_API_GetPlannerInfoByRecordingStatus
 *****************************************************************************/
 /*!
 *  \brief          This api used to retrieve list of program id using given list of filters present in planner_params
 *
 *  \param[IN/OUT]  planner_params - structure contains list of query filters and also output buffer
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_GetPlannerInfoByRecordingStatus(DP_PVR_PLANNER_QUERY_PARAMS *planner_params);

#ifdef __cplusplus
}
#endif


#endif

