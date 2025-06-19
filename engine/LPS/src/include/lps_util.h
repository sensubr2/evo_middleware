/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_util.h
 *  \brief LPS Utilities module.
 *
 *  Internal interfaces to LPS utilities module
 *
 *  $$Author: $
 *
 */

#ifndef _LPS_UTIL_H_
#define _LPS_UTIL_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#define MATCH_GENRE(a, b, mask) ((a & 0x00FF) == 0) || (((b & 0x00FF) & (mask & 0x00FF)) == ((a & 0x00FF) & (mask & 0x00FF)))
#define GENRE_MASK              (0xFF)
#define FIRST_NIBBLE            (0x0F)
#define SIZE_OF_NIBBLE          (4)

/* Size of the buffer used for Group event lock and delete */
#define BUFFER_STR_SIZE 50

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

 /*******************************************************************************
 *                            Typedef functions                                *
 *******************************************************************************/
struct _TIMEUTIL_TIMER;

typedef STATUS (*TIMEUTIL_TIMER_PROC)(struct _TIMEUTIL_TIMER *timer);

typedef STATUS (*TIMER_CALLBACK)(void);

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */
typedef struct _TIMEUTIL_TIMER
{
   ULONG delay;
   TIMEUTIL_TIMER_PROC timer_proc;
   void *userdata;
}TIMEUTIL_TIMER;


/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */

/* Service compare between two SERVICE_REF */
BOOLEAN LPS_UTIL_CompareDVBServiceRef(_in_ SERVICE_REF *first_srv_ref,
    _in_ SERVICE_REF *second_srv_ref);

/* Event Compare between two DVB_EVENT_REF */
BOOLEAN LPS_UTIL_CompareDVBEventRef(_in_ DVB_EVENT_REF *first_evt_ref,
    _in_ DVB_EVENT_REF *second_ev_ref);

LONG LPS_TIMEUTIL_Diff(_in_ NDS_TIME time1, _in_ NDS_TIME time2);

BOOLEAN LPS_UTIL_IsEventExpired(_in_ NDS_TIME *event_start_time,
    _in_ ULONG event_duration);

void LPS_UTIL_GetServiceLocatorFromEventLocator(_in_ LOCATOR *loc, _out_ LOCATOR *srv_loc);

STATUS
    LPS_UTIL_GetServiceReferenceFromLocator(_in_ LOCATOR *locator, _out_ SERVICE_REF *serv_ref);

STATUS LPS_UTIL_GetCurrentUTCTimeAsLong(_out_ ULONG *ansi_time);

BOOLEAN LPS_UTIL_IsSystemTimeAvailable(void);

void LPS_UTIL_GetUtcNdsCurrentTime(NDS_TIME *nds_time);

STATUS LPS_UTIL_ConvertAnsiTimeToAnsiTM(_in_ ULONG ansi_time,
    _out_ ANSI_TIME *ansi_tm);

/*! brief Compares the locators
 *
 *  \note This interface can be moved to common util under MW SERVICES/CORE to use
 *  across the components(like AppEngine/LPS)
 *
 * \param : is_equal
 * \param : loc_1
 * \param : loc_2
 *
 * \retVal : STATUS -ERROR in case of invalid params elase OK
 */
STATUS LPS_UTIL_EqualLocator(_in_ LOCATOR *loc_1, _in_ LOCATOR *loc_2,
    BOOLEAN *is_equal);

    /*! brief To convert ULONG to a byte array
     *
     *  \note
     *
     * \param : in_data
     * \param : max_len
     * \param : *buff
     * \param : *copied_len
     *
     * \retVal : STATUS - BOOLEAN - TRUE if valid system time available.
     *                              FALSE otherwise.
     */
BOOLEAN LPS_UTIL_ConvertUlongToByteArray(_in_ ULONG in_data,
                                         _in_ ULONG max_len,
                                         _out_ UBYTE *buff,
                                         _out_ UBYTE *copied_len);

/*! brief To get byte array form a ULONG
 *
 *  \note
 *
 * \param : *in_buffer
 * \param : num_bytes
 * \param : *data
 *
 * \retVal : void
 */
void LPS_UTIL_GetUlongFromByteArray(_in_ UBYTE *in_buffer,
                                    _in_ USHORT num_bytes,
                                    _in_out_ ULONG *data);

STATUS LPS_UTIL_ConvertDelimiterToUTF8(_in_ USHORT buffer_size,
                                       _in_ UBYTE byte_len,
                                       _out_ ULONG *string_length,
                                       _in_out_ UBYTE *buffer);

STATUS LPS_TIMEUTIL_SetTimer(TIMEUTIL_TIMER *timer);

STATUS LPS_TIMEUTIL_ClearTimer(TIMEUTIL_TIMER *timer);

BOOLEAN LPS_TIMEUTIL_IsTimeExpired(_in_ ULONG ansi_time);

XTV_EVENT_RECORD_STATUS
LPS_UTIL_GetXTVEventRecordStatusFromParams(
                            _in_ XCONTENT_STATUS content_status,
                            _in_ XRECORD_BOOKING_STATUS  xrecord_booking_status,
                            _in_ XBOOL                   is_failed);

#ifdef FEATURE_PPVR_SUPPORT
    XSTATUS LPSDP_SecondHandler(void);
#endif

XSTATUS LPS_API_UTIL_GetSeriesId(_in_ LOCATOR *xtv_locator, _out_ XULONG *series_id);

#endif /* _LPS_UTIL_H_ */

