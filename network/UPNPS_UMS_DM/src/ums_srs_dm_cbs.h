/****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Companion Device
*  Task/Module Name  : Scheduled Recording Service(SRS)
*  File Name         : ums_srs_dm_cbs.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This contains the declarations of all the callbacks of SRS
*                      and common data structures used by all the callbacks
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#define BITS_IN_ONEBYTE     8
#define BITS_IN_TWOBYTES    16
#define BITS_IN_FOURBYTES   32
#define ONE_BIT             1
#define TWO_BITS            2
#define THREE_BITS          3
#define FOUR_BITS           4
#define FIVE_BITS           5
#define SIX_BITS            6
#define SEVEN_BITS          7
#define RESERVED_DATA       0

#ifndef MAX_ULONG_VALUE
#define MAX_ULONG_VALUE (0xFFFFFFFFUL)
#endif

#define DESC_HEADER_LENGTH                  4   /*Length of tag and descriptor length field*/

#define BOOK_BY_SCHED_DESC_LENGTH           17
#define BOOK_BY_TIME_DESC_LENGTH            37 /*Title length to be added to this*/
#define BOOK_REVIEW_BUFFER_DESC_LENGTH      16
#define BOOK_PDL_EVENT_DESC_LENGTH          16
#define BOOK_SERIES_DESC_LENGTH             28
#define REMOVE_BOOKING_DESC_LENGTH          12
#define UNSUBSCRIBE_SERIES_DESC_LENGTH      13
#define STOP_SAVE_DESC_LENGTH               12
#define RESUME_RECORDING_DESC_LENGTH        12
#define UNLINK_BOOKING_DESC_LENGTH          12
#define GET_SIGNUP_IDS_DESC_LENGTH          9
#define GET_SIGNUP_DETAILS_DESC_LENGTH      12
#define GET_BOOKINGS_IN_SIGNUP_DESC_LENGTH  12
#define CONFIRM_PURCHASE_DESC_LENGTH        15
#define TRANSCODER_PROFILE_ID_LENGTH        4 /* Length of TRANSFORM Profile ID*/
#define UPDATE_SCHEDULE_DESC_LENGTH        256 /* Max memory allocated to update property values dynamically*/

typedef struct _tag_ums_srs_dm_pcdb_search_info
{
    XULONG actual_num_results;
    PCDB_SEARCH_STATUS search_status;
    PCDB_SESSION_HANDLE search_handle;
}UMS_SRS_DM_PCDB_SEARCH_INFO;

typedef enum _UMS_SRS_DM_PCDB_NOTIFICATION_LIST_TYPE_
{
    PCDB_INVALID_EVENT_LIST,
    PCDB_ADDED_EVENT_LIST,
    PCDB_UPDATED_EVENT_LIST,
    PCDB_DELETED_EVENT_LIST
}UMS_SRS_DM_PCDB_NOTIFICATION_LIST_TYPE;

typedef struct
{
    uint32_t signup_id;
    struct UMS_CAT_Signup_Bookings *signup;
    UBYTE signup_search_status;
}UMS_SRS_DM_GET_SIGNUP_BOOKINGS_PRIV_DATA;

typedef struct
{
    struct UMS_CAT_Signup_Info *signup_info;
    UBYTE signup_search_status;
    ULONG signup_id;
}UMS_SRS_DM_GET_SIGNUP_INFO_PRIV_DATA;


/**Booking Manager callbacks*/
SYSTEM_STATUS UMS_DM_BM_BookBySched(const struct UMS_BM_BookSchedParams *booking_params,void *priv);


SYSTEM_STATUS UMS_DM_BM_BookByTime(const struct UMS_BM_BookTimeParams *booking_params,
                                           void *priv);

SYSTEM_STATUS  UMS_DM_BM_BookReviewBuffer(const struct UMS_BM_BookReviewBuffParams *booking_params,
                                                 void *priv);

SYSTEM_STATUS UMS_DM_BM_BookByProgramCode(const struct UMS_BM_BookProgCodeParams *booking_params,
                                                 void *priv);

SYSTEM_STATUS UMS_DM_BM_BookSeries(const struct UMS_BM_BookSeriesParams *booking_params,
                                   void *priv);

SYSTEM_STATUS UMS_DM_BM_RemoveBooking(const struct UMS_BM_RemoveSchedParams *remove_params,void *priv);

SYSTEM_STATUS UMS_DM_BM_UnsubscribeSeries(uint32_t signup_id, uint8_t option, void *priv);

SYSTEM_STATUS UMS_DM_BM_StopAndSave(uint32_t booking_id,void *priv);

SYSTEM_STATUS UMS_DM_BM_ResumeRecording(uint32_t booking_id,void *priv);

SYSTEM_STATUS UMS_DM_BM_UnlinkBooking(uint32_t booking_id,void *priv);

 SYSTEM_STATUS UMS_DM_BM_ConfirmPurchase(uint32_t booking_id,
                                            uint8_t * fecm,
                                            uint16_t fecm_length,
                                            UBYTE *pin,
                                            UBYTE pin_length,
                                            void *priv);
SYSTEM_STATUS UMS_DM_BM_GetConflicts(uint32_t booking_id,
                                             enum UMS_BM_CNF_QUERY_TYPE query_type,
                                             void *ums_priv);

SYSTEM_STATUS UMS_DM_BM_GetConflictSessionHandle(uint32_t sign_up_id,
                                                         uint32_t booking_id,
                                                         void *ums_priv);

SYSTEM_STATUS UMS_DM_BM_TestConflictRes(uint32_t cnf_session_hdl,
                                                const uint32_t *booking_ids,
                                                uint32_t num_booking_ids,
                                                void *ums_priv);

SYSTEM_STATUS UMS_DM_BM_CommitConflictRes(uint32_t cnf_session_hdl,
                                                  const uint32_t *booking_ids,
                                                  uint32_t num_booking_ids,
                                                  bool auto_resolve,
                                                  bool must_resolve,
                                                  void *ums_priv);

SYSTEM_STATUS UMS_DM_BM_IgnoreConflict(uint32_t cnf_session_hdl,
                                               void *ums_priv);



/*Catalouge callbacks*/
SYSTEM_STATUS UMS_DM_CAT_StartSession(void);

SYSTEM_STATUS UMS_DM_CAT_StopSession(void);

SYSTEM_STATUS UMS_DM_CAT_GetBookingsList(enum UMS_CAT_BookingsFilter filter,UMS_CAT_LIST_HANDLE *list,uint32_t *n_bookings);

SYSTEM_STATUS UMS_DM_CAT_GetBookingId(UMS_CAT_LIST_HANDLE list,uint32_t booking_index,uint32_t *booking_id);

SYSTEM_STATUS UMS_DM_CAT_GetBookingInfo(UMS_CAT_LIST_HANDLE list_handle, uint32_t booking_id,struct UMS_CAT_Booking_Info *booking);

SYSTEM_STATUS UMS_DM_CAT_FreeBookingInfo(struct UMS_CAT_Booking_Info *booking);

SYSTEM_STATUS UMS_DM_CAT_GetSignupsList(UMS_CAT_LIST_HANDLE *list,uint32_t *n_signups);

SYSTEM_STATUS UMS_DM_CAT_GetSignupId(UMS_CAT_LIST_HANDLE list,uint32_t signup_index,uint32_t *signup_id);

SYSTEM_STATUS UMS_DM_CAT_GetBookingsInSignup(uint32_t signup_id,struct UMS_CAT_Signup_Bookings *signup);

SYSTEM_STATUS UMS_DM_CAT_FreeBookingsInSignup(struct UMS_CAT_Signup_Bookings *signup);

SYSTEM_STATUS UMS_DM_CAT_GetSignupInfo(UMS_CAT_LIST_HANDLE list_handle, uint32_t signup_id,struct UMS_CAT_Signup_Info *signup);

SYSTEM_STATUS UMS_DM_CAT_FreeSignupInfo(struct UMS_CAT_Signup_Info *signup);

SYSTEM_STATUS UMS_DM_CAT_GetBookingType(UMS_CAT_LIST_HANDLE list,uint32_t booking_index,enum UMS_CAT_BookingType *booking_type);

SYSTEM_STATUS UMS_DM_CAT_FreeList(UMS_CAT_LIST_HANDLE list);

SYSTEM_STATUS UMS_DM_CAT_GetUpdatableSchProps(enum ums_srs_property **properties_array,uint32_t *num_of_properties);

SYSTEM_STATUS UMS_DM_CAT_UpdateSchedule(const struct UMS_CAT_RecSchID *sch_id, const struct UMS_CAT_Sch_Update *upd_list,
                                                             uint32_t upd_list_size,void *ums_priv);
/*PCDB callbacks*/
XSTATUS UMS_SRS_PCDBNotifyUpdateCB(PCDB_SESSION_HANDLE session_handle,PCDB_NOTIFY_EVENT event,PCDB_CLIENT_USER_DATA user_data);

XSTATUS UMS_SRS_PCDBSearchStatusCB(PCDB_SESSION_HANDLE session_handle,PCDB_SEARCH_STATUS search_status,
                                   XULONG num_results,PCDB_CLIENT_USER_DATA user_data);

XSTATUS UMS_SRS_PCDBStopSearchCB ( PCDB_SESSION_HANDLE session_handle,PCDB_SEARCH_STATUS search_status,PCDB_CLIENT_USER_DATA user_data);

XSTATUS UMS_SRS_PCDBBatchUpdateCB(PCDB_SESSION_HANDLE session_handle,PCDB_UPDATE_SEQ_NO update_seq_no);

XSTATUS UMS_SRS_PCDBDbStatusCB(PCDB_DB_STATUS db_status);

/*Common functions used by callbacks*/
STATUS UMS_SRS_DM_PostEvent(void *payload,UBYTE payload_size,ULONG msg_ev);

/* private data validation routines */
void StorePrivateData(void *p_data);

/* clearing private data */
void ClearPrivateData(void);

/* validate private data */
STATUS ValidatePrivateData(void *p_data);


/* Callback to start the catalougue session */
SYSTEM_STATUS StopPCDBSearchSessionForSRS(void);

