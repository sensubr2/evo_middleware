/*******************************************************************************
 *            Copyright (c) 2014       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lpsapi_remotesrsaction.h
 *  \brief SRS Remote action Handling.
 *
 *  Handles remote UPNP SRS commands from companion device.
 *
 *  \author Chinnusamy R
 *
 */

#ifndef _LPSAPI_REMOTESRSACTION_H
#define _LPSAPI_REMOTESRSACTION_H

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define SRS_GET_SIGNUP_IDS_DESC_LENGTH 5
#define SRS_GET_BOOKINGS_IN_SIGNUP_DESC_LENGTH 4
#define SRS_BOOK_PDL_EVENT_DESC_LENGTH 10
#define SRS_CONFIRM_PDL_PURCHASE_DESC_LENGTH 10

#define SRS_NOTIFICATION_DESC_SZ 64
#define SRS_REPLY_SIGNUP_DETAILS_DESC_SZ (MAX_SERIES_EVENT_NAME + 48)
#define SRS_REPLY_SIGNUP_LIST_DESC_SZ \
    ((EPGE_MAX_NUM_COLLECTION_SIGNUP + EPGE_MAX_NUM_PUSH_SIGNUP) * sizeof(ULONG) + 24)

#define SRS_REPLY_BOOKING_LIST_DESC_STATIC_PAYLOAD_SZ 20

/*************************************Enums************************************/

/*************************************Structures*******************************/
/*! \brief Structure to book series events. It is assigned after passing SRS series
 *         booking payload
 */
typedef struct _SRS_SERIES_BOOKING_PAYLOAD
{
    ULONG series_id;
    ULONG xtv_prog_id;
    ULONG max_num_of_recs;
    ULONG active_period_start_time;
    ULONG active_period_end_time;
}SRS_SERIES_BOOKING_PAYLOAD;

typedef struct _SRS_CANCEL_BOOKING_PAYLOAD
{
    union {
        ULONG xtv_prog_id;
        XSIGNUP_ID xsignup_id;
    }cancel_item;

    XTV_EVENT_CANCEL_OPTION xtv_cancel_option;
    /* cancel item can be done using xtv_prog_id/xsignup_id, so this flag used
    to mention for using signup from the union 'cancel_item'*/
    BOOLEAN is_signup_item;
}SRS_CANCEL_BOOKING_PAYLOAD;

/*! \brief Structure to have the response data for SRS action
 */
typedef struct _SRS_ACTION_REPLY_DATA
{
    union
    {
        ULONG xtv_prog_id;
        XSIGNUP_ID xtv_signup_id;
    }data;

    ULONG private_data;
    ULONG action_status;
    USHORT requested_action_id;
    BOOLEAN is_signup_reply;
}SRS_ACTION_REPLY_DATA;

typedef struct _SRS_REPLY_SIGNUP_DETAILS
{
    XSIGNUP_ID xsignup_id;
    union
    {
        ULONG series_id;
        ULONG push_id;
        SERVICE_REF serv_ref;
    }refs;

    ULONG max_num_of_recordings;
    ULONG num_of_bookings;
    ULONG active_perid_start_time;
    ULONG active_perid_end_time;

    BOOKING_FREQUENCY srs_freq_type;
    SIGNUP_TYPE signup_type;

    USHORT title_length;
    UBYTE signup_state;
    UBYTE status_code;

    BOOLEAN abnormal_booking_exist;

    UBYTE title_name[MAX_SERIES_EVENT_NAME];
}SRS_REPLY_SIGNUP_DETAILS;

/***************External API declarations**************************************/

/*! \brief handles the action requests of SRS event
 *
 * \param[IN] : *payload: Actual payload buffer from SRS
 *
 * \retVal : Returns OK if success else ERROR
 *            Also it is an Event handler caller of this API has to
 *            return OK always unless otherwise required
 */
STATUS LPS_API_REMOTESRSACTION_Handler(_in_ void *payload);

/*! \brief Process SRS actions like book, remove, transcode etc.
 *
 * \param[IN] : action_id: Action required to be processed
 * \param[IN] : desc_buffer: Descriptor associated with the action
 * \param[IN] : desc_length: Descriptor length
 * \param[IN] : private_data : private data
 *
 * \retVal : Returns OK if success else ERROR
 */
STATUS LPS_API_REMOTESRSACTION_ProcessActions(_in_ USHORT action_id,
    _in_ UBYTE *desc_buffer, _in_ USHORT desc_length, _in_ ULONG private_data);

/*! \brief Process the resumption of recording/book an event for recording
 *
 * \param[IN] : xtv_event_loc: locator
 * \param[IN/OUT] : xtv_booked_prog_id: Prog id of booked event
 * \param[OUT] : srs_error_code: Error code
 *
 * \retVal : Returns OK if success else ERROR
 */
XSTATUS LPS_API_REMOTESRSACTION_ProcessResumeRecording(
    _in_ LOCATOR *xtv_event_loc, _in_out_ ULONG *xtv_booked_prog_id, _out_ ULONG *srs_error_code);

/*! \brief CAncel the booking
 *
 * \param[IN] : cancel_cmd_payload: cancel payload
 * \param[OUT] : srs_cancelling_status: CAncellation Error code
 *
 * \retVal : None
 */
void LPS_API_REMOTESRSACTION_CancelBookingOptions(
    _in_ SRS_CANCEL_BOOKING_PAYLOAD *cancel_cmd_payload, _out_ ULONG *srs_cancelling_status);


/*! \brief Parse the resume recording payload
 *
 * \param[IN] : srs_desc_payload: SRS descriptor
 * \param[IN] : desc_length: Descriptor length
 * \param[OUT] : booked_prog_id: Prog ID of booked event
 *
 * \retVal : Returns OK if success else ERROR
 */
STATUS LPS_API_REMOTESRSACTION_ParseResumeRecordingPayload(
    _in_ UBYTE *srs_desc_payload, _in_ USHORT desc_length, _out_ ULONG* booked_prog_id);

/*! \brief Parse the remove book payload
 *
 * \param[IN] : desc_payload: SRS descriptor
 * \param[IN] : desc_length: Descriptor length
 * \param[OUT] : cancel_cmd_payload: Cancel payload
 *
 * \retVal : Returns OK if success else ERROR
 */
STATUS LPS_API_REMOTESRSACTION_ParseRemoveBookPayload(
    _in_ UBYTE *desc_payload, _in_ USHORT desc_length,
    _out_ SRS_CANCEL_BOOKING_PAYLOAD *cancel_cmd_payload);

/*! \brief Parse Remove Book Payload Ex Get NumBookings
 *
 * \param[IN] : desc_payload: SRS descriptor
 * \param[IN] : desc_length: Descriptor length
 * \param[OUT] : num_bookings: number of bookings.
 *
 * \retVal : Returns OK if success else ERROR
 */
STATUS LPS_API_REMOTESRSACTION_ParseRemoveBookPayloadExGetNumBookings(
    _in_ UBYTE *desc_payload, _in_ USHORT desc_length,
    _out_ USHORT *num_bookings);

/*! \brief Parse Remove Book Payload Ex Get Bookings
 *
 * \param[IN] : desc_payload: SRS descriptor
 * \param[IN] : desc_length: Descriptor length
 * \param[IN] : num_bookings: number of bookings
 * \param[OUT] : xtv_prog_list: list of program ids.
 *
 * \retVal : Returns OK if success else ERROR
 */
STATUS LPS_API_REMOTESRSACTION_ParseRemoveBookPayloadExGetBookings(
    _in_ UBYTE *desc_payload, _in_ USHORT desc_length,
    _in_ USHORT num_bookings, _out_ ULONG **xtv_prog_list);

/*! \brief      Notify sign up actions to CD
 *
 * \param[IN]   : signup_id          - sign up id
 * \param[IN]   : signup_action_done - Sign up added / deleted
 * \param[IN]   : collection_type    - series / xpush
 *
 * \retVal : STATUS - OK/ ERROR
 */
STATUS LPS_API_REMOTESRSACTION_NotifySignupActions(_in_ XSIGNUP_ID signup_id,
    _in_ USHORT signup_action_done, _in_ XTV_COLLECTION_TYPE collection_type);


/*! \brief      Map collection type to SRS signup type
 *
 * \param[IN]   : collection_type          - collecgtion type
 * \param[OUT]   : srs_signup_type - SRS signup type
 *
 * \retVal : None
 */
void LPS_API_REMOTESRSACTION_MapXTVColectionTypeToSRSSignupType(
    _in_ XTV_COLLECTION_TYPE collection_type, _out_ SIGNUP_TYPE *srs_signup_type);

/*! \brief      Map manual record frequency to SRS booking type
 *
 * \param[IN]   : man_rec_freq  - manual record frequency
 * \param[OUT]   : srs_type - SRS bookgin type
 *
 * \retVal : None
 */
void LPS_API_REMOTESRSACTION_MapManualRecFreqXTVToSRS(
    _in_ MANUAL_RECORD_FREQUENCY man_rec_freq, _out_ BOOKING_FREQUENCY *srs_type);

/*! \brief Book a schedule event
 *
 * \param[IN] : LOCATOR* : source event locator
 * \param[IN] :  XTV_BOOKING_TYPE: Booking type of source event
 * \param[OUT] : ULONG* :srs error code to be notified to cd
 * \param[OUT] : ULONG* :Booking id from from xtv to be notified to SRS-DM
 *
 * \retVal : Returns OK if success else ERROR
 */
XSTATUS LPSREMOTESRSACTION_BookScheduleEvent(_in_ LOCATOR *evt_locator,
    _in_ XTV_BOOKING_TYPE booking_type, _out_ ULONG *srs_error_code,
    _out_ ULONG *xtv_prog_id);

/*! \brief Book a series event
 *
 * \param[IN] : SRS_SERIES_BOOKING_PAYLOAD* : series booking info
 * \param[IN] :  REMOTE_BOOKING_STATUS: Booking status
 * \param[OUT] : XSIGNUP_ID * : Signup id
 *
 * \retVal : Returns OK if success else ERROR
 */
XSTATUS LPSREMOTESRSACTION_BookSeries(_in_ SRS_SERIES_BOOKING_PAYLOAD *cmd_payload,
    _out_ REMOTE_BOOKING_STATUS *remote_booking_status, _out_ XSIGNUP_ID *xsignup_id);

/*! \brief Update the SRS action status to srs dm plugin
 *
 * \param[IN] : SRS_ACTION_REPLY_DATA* : srs action reply data to be
 *                         notified to SRS-DM for requested SRS actions
 *
 * \retVal : Returns OK if success else ERROR
 */
STATUS LPS_API_REMOTESRSACTION_UpdateSRSActionReply(
    _in_ SRS_ACTION_REPLY_DATA *reply_data);

/*! \brief Map Xstatus to SRS error codes
 *
 * \param[IN] : XSTATUS : xstatus
  * \param[OUT] : ULONG * : srs_error_code
 *
 * \retVal : None
 */
void LPSREMOTESRSACTION_MapXstatusToSRSErrorCodes( _in_ XSTATUS xstatus,
    _in_ REMOTE_DELETION_FAILURE_REASON reason_code, _out_ ULONG *srs_error_code);

#endif /* _LPSAPI_REMOTESRSACTION_H */

