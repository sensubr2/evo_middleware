/*******************************************************************************
*           Copyright (c) Synamedia Limited 2019                               *
*                                                                              *
*           P R O P R I E T A R Y & C O N F I D E N T I A L                    *
********************************************************************************
* The copyright of this code and related documentation together with           *
* any other associated intellectual property rights are vested in              *
* Synamedia Limited and may not be used except in accordance with the terms    *
* of the licence that you have entered into with Synamedia Limited.            *
* Use of this material without an express license from Synamedia Limited       *
* shall be an infringement of copyright and any other intellectual             *
* property rights that may be incorporated with this material.                 *
*******************************************************************************/

/*! \file lpsapi_remotecdsaction.h
 *  \brief CDS Remote action Handling.
 *
 *  Handles remote UPNP CDS commands from companion device.
 *  Refer doc. NDS_MW_CORE_PVR_PLUGIN_API_Reference_Manual.
 *
 *  \author Chinnusamy R
 *
 */

#ifndef _LPSAPI_REMOTECDSACTION_H
#define _LPSAPI_REMOTECDSACTION_H

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/* Mininum CDS payload length */
#define MIN_CDS_LEN 4
/* Minimum update object buffer length */
#define MIN_UPDATE_OBJ_LEN 5
/* Minimum update decurity check object buffer length */
#define MIN_UPDATE_SK_OBJ_LEN 13
/* Update object header buffer length */
#define UPDATE_OBJ_HDR_LEN 4
/* Private data field size */
#define PRIV_DATA_FIELD_SIZE 4
/* Program Id field size */
#define PROG_ID_FIELD_SIZE 4
/* reported_viewed property length*/
#define REPORTED_VIEWED_PROP_LEN (16)

/***************Macro Defines**************************************************/
/**
* In brief- TRANSFROM ACTION REQUEST IN PROGRESS,NOT YET COMPLETED.
*
* It occurs when the transform action requestes are processed asynchronously.
* [ex:Queue managment transform actions].   If this status is returned while
* processing the TFM action requests , the action reply will not be notified
* to UMS-DM plugin,  the action status will be notified  asynchronously,once
* the TFM request is processed completely.
**/
#define REQUEST_IN_PROGRESS                     (0xFF)

#define USER_PROBLEM_MASK_NONE                  (0x00)
#define USER_PROBLEM_MASK_VOD_PIN_ENABLED       (0x01)

/***************Structures*****************************************************/
/*! \brief Common structure of CDS action descriptor
 */
typedef struct _CDS_ACTION_DESCRIPTOR_DATA
{
    ULONG program_id;
    ULONG private_data;
    ULONG queue_position;
    ULONG queue_size;

    /* The below are specific to offer data */
    UBYTE entitlement_type;
    UBYTE entitlement_status;
    UBYTE currency_code[CURRENCY_CODE_STR_LEN + 1]; /* ISO4217 currency code */
    UBYTE price_array[EPGE_MAX_PRICE_STRING_LENGTH];
    ULONG problem[(CA_MAX_NUM_PROBLEM_BYTES/sizeof(ULONG))];/* problem bytes to be set for various problems */
    ULONG extra_info; /* Can be used for generic purpose */
    ULONG user_problem; /* problem set by user for purchase like VOD pin enabled */
    BOOLEAN pin_required; /* TRUE if pin needed by STB for purchase */

    USHORT action_id;
    UBYTE action_status;
}CDS_ACTION_DESCRIPTOR_DATA;

/***************External API declarations**************************************/
/*! \brief Handler for the remote cds actions
 *
 * \param[IN] : event: actual event id
 * \param[IN] : payload: action payload buffer
 *
 * \retVal : Returns OK if success else ERROR
 *            Also it is an Event handler caller of this API has to
 *            return OK always unless otherwise required
 */
STATUS LPS_API_REMOTECDSACTION_Handler (_in_ void *payload);

/*! \brief Construct and notify actions response
 *
 * \param[IN] : reply_desc_data: resonse buffer o be notified
 *
 * \retVal : Returns OK if success else ERROR
 */
STATUS LPS_API_REMOTECDSACTION_ConstructAndNotifyActionReply(
    _in_ CDS_ACTION_DESCRIPTOR_DATA *reply_desc_data);

/*! \brief Delete the content
 *
 * \param[IN] : action_id: required action
 * \param[IN] : payload: associated payload
 * \param[IN] : desc_length: descriptor length
 *
 * \retVal : Returns OK if success else ERROR
 */
UBYTE LPS_API_REMOTECDSACTION_ProcessDestroyObject(
    _in_ USHORT action_id, _in_ UBYTE *payload, _in_ USHORT desc_length);

/*! \brief Process transcode actions, start, stop transcoding
 *
 * \param[IN] : payload: associated payload
 * \param[IN] : action_desc: action descriptor
 * \param[IN] : desc_length: descriptor length
 *
 * \retVal : Returns OK or Error code
 */
UBYTE LPS_API_REMOTECDSACTION_ProcessTranscodeActions(
    _in_ UBYTE *payload, _in_ USHORT desc_length, _in_out_ CDS_ACTION_DESCRIPTOR_DATA *action_desc);

/*! \brief Update property
 *
 * \param[IN] : payload: associated payload
 * \param[IN] : xtv_event_loc: locator
 * \param[IN] : xtv_booking_type: booking type
 *
 * \retVal : Returns XSTATUS_OK if success else XSTATUS_ERROR
 */
XSTATUS LPS_API_REMOTECDSACTION_UpdateProperties(_in_ UBYTE *payload,
    _in_ LOCATOR *xtv_event_loc, _in_ XTV_BOOKING_TYPE xtv_booking_type);

/*! \brief Validate Security key
 *
 * \param[IN] : payload: associated payload
 * \param[OUT] : length: playload length
 *
 * \retVal : Returns cds_error_code
 */
UBYTE LPS_API_REMOTECDSACTION_ValidateSecurityKeyFromPayload(
    _in_ UBYTE** payload,_out_ USHORT *length);

/*! \brief MAp xtv status to CDS error codes
 *
 * \param[IN] : xstatus: xtv status
 *
 * \retVal : CDS error code
 */
UBYTE LPS_API_REMOTECDSACTION_MapXstatusErrorCodes(_in_ XSTATUS xstatus);

#endif /* _LPSAPI_REMOTECDSACTION_H */

