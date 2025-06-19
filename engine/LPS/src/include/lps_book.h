/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_book.h
 *  \brief LPS Booking.
 *
 *  Internal function for LPS booking
 *
 *  $$Author: $
 *
 */

#ifndef _LPS_BOOK_H_
#define _LPS_BOOK_H_

/*******************************************************************************
 *                               Includes                                      *
 ******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
#define INVALID_NVRAM_SLOT_NUMBER        (0xFF)  /* slot not in use*/

/*******************************************************************************
 *                            Typedefs                                         *
 ******************************************************************************/

/*******************************************************************************
 *                            Typedef enumerations                             *
 ******************************************************************************/

/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ******************************************************************************/


/*! brief Method to get the ServiceResolutionType from DVBService
 *
 * \param : serv_ref
 * \param : srv_type
 * \param : xstream_type
 *
 * \retVal : void
 */
void LPSBOOK_GetXTVServiceResolutionTypeFromDVBService(
						_in_ SERVICE_REF *serv_ref,
						_in_ SERVICE_TYPE srv_type,
						_out_ XSTREAM_DEFINITION_TYPE * xstream_type);

/*! brief Method to get the XTV program locator from scheduler event info
 *
 * \param : event_info
 * \param : event_loc
 * \param : prog_event_loc
 * \param : XSTATUS
 *
 * \retVal : xtv_booking_option
 */
XSTATUS LPSBOOK_GetXTVProgramLocatorFromSchedulerEventInfo(_in_ LOCATOR *event_loc,
    _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option, _in_ LPS_BOOKABLE_EVENT_INFO *event_info,
    _out_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc);

/*! \brief Sets the Service info properies into catalog
 *
 * \param : catalog_handle
 * \param : dvb_serv_info
 * \param : ext_dvb_serv_info
 * \param : program_handle
 *
 * \retVal : XSTATUS
 */
XSTATUS LPSBOOK_SetXTVBookingServiceInfoProperties(_in_ XCATHANDLE catalog_handle,
                _in_ XPROGHANDLE program_handle, _in_ DVB_SERVICE_INFO *dvb_serv_info,
                _in_ EXTENDED_DVB_SERVICE_INFO *ext_dvb_serv_info);

/*! \brief To retrieve the bookable info
 *
 * \param : xtv_bookable_event
 * \param : booking_option
 *
 * \retVal : XSTATUS
 */
XSTATUS LPSBOOK_GetXTVBookableEvent(_in_out_ XTV_BOOKABLE_EVENT *xtv_bookable_event,
    _in_ XTV_EVENT_BOOKING_OPTION *booking_option);


/*! \brief TO query RMD and Set in HDD
 *
 * \param : booked_xtv_event_loc
 * \param : xtv_booking_type
 *
 * \retVal : XSTATUS
 */
XSTATUS LPSBOOK_SetRMDinDisk(_in_ LOCATOR *booked_xtv_event_loc,
    _in_ XTV_BOOKING_TYPE xtv_booking_type);

/*! \brief TO get the XTV booking type
 *
 * \param : event_locator
 * \param : booking_type
 *
 * \retVal : XSTATUS
 */
XSTATUS LPSBOOK_GetXTVEventBookingType(_in_ LOCATOR *event_locator,
                                       _out_ XTV_BOOKING_TYPE *booking_type);

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
/*! \brief to set season and episode number
 *
 * \param : catalog_handle
 * \param : program_handle
 * \param : event_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPSBOOK_SetSeasonAndEpisodeNumber(_in_ XCATHANDLE catalog_handle,
                          _in_ XPROGHANDLE program_handle, _in_ LOCATOR *event_locator);
#endif

/*! \brief TO get the Event Image data
 *
 * \param : event_locator
 * \param : media_data
 *
 * \retVal : XSTATUS
 */

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
#ifdef FEATURE_PPVR_SUPPORT
XSTATUS LPSBOOK_GetEventImageData (_in_ LOCATOR *event_locator,
                                        _in_out_ DP_RMD_MEDIA_LIST* media_list);
#else
XSTATUS LPSBOOK_GetEventImageData (_in_ LOCATOR *event_locator,
                                        _in_out_ PCDB_RMD_MEDIA_DATA *media_data);
#endif /* FEATURE_PPVR_SUPPORT*/
#endif/* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

/*! \brief To set content offset info
 *
 * \param : event_locator
 * \param : offset_info_list
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_SetContentOffsetInfo(_in_ LOCATOR *event_locator,
                                     _in_ CONTENT_OFFSET_INFO_LIST *offset_info_list);

/*! \brief To get content offset info
 *
 * \param : event_locator
 * \param : offset_info_list
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetContentOffsetInfo(_in_ LOCATOR *event_locator,
                                     _out_ CONTENT_OFFSET_INFO_LIST *offset_info_list);

/*! \brief to get num of content offsets
 *
 * \param : event_locator
 * \param : num_of_offsets
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_GetNumOfContentOffsets(_in_ LOCATOR *event_locator,
                                       _out_ USHORT *num_of_offsets);
#endif /*_LPS_BOOK_H_*/

