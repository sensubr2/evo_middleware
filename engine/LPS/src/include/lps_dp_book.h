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

#ifndef _LPS_DP_BOOK_H_
#define _LPS_DP_BOOK_H_

/*******************************************************************************
 *                               Includes                                      *
 ******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

#define BOOK_MAX_NO_OF_UPDATE_PROP              52
#define STRATEGY_CHANGE_NO_OF_UPDATE_PROP       6
#define BOOK_NO_OF_UPDATE_PROP                  10
#define BOOK_MIN_NO_OF_UPDATE_PROP          1
#define BOOK_NO_OF_FILTER_PROP                  1
#define BOOK_SQL_STR_LEN                        64
#define SQL_QUERY_SIZE_512                     512
/*******************************************************************************
 *                            Typedefs                                         *
 ******************************************************************************/

/*******************************************************************************
 *                            Typedef enumerations                             *
 ******************************************************************************/
typedef enum
    _DP_XTV_EVENT_STATUS_INFO
    {
        DP_XTV_EVENT_STATUS_INFO_TYPE_BOOKING_STATUS = 0,
        DP_XTV_EVENT_STATUS_INFO_RECORD_STATUS     = 1,
        DP_XTV_EVENT_STATUS_INFO_REMIND            = 2,
        DP_XTV_EVENT_STATUS_INFO_RECORD_REASON     = 3,
        DP_XTV_EVENT_STATUS_INFO_VIEWING           = 4,
        DP_XTV_EVENT_STATUS_INFO_FULLY_VIEWED      = 5,
        DP_XTV_EVENT_STATUS_COPY_PROPERTY          = 6,
        DP_XTV_EVENT_STATUS_COPIED                 = 7,
        DP_XTV_EVENT_BOOKING_TYPE                  = 8,
        DP_XTV_EVENT_LAST_PLAYED_POSITION          = 9
    } DP_XTV_EVENT_STATUS_INFO_TYPE;

typedef enum
{
/* 0 */ DP_XTV_EVENT_STRING_TYPE_START,
/* 1 */ DP_XTV_EVENT_STRING_TYPE_EVENT_NAME,
/* 2 */ DP_XTV_EVENT_STRING_TYPE_EVENT_DESCR,
/* 3 */ DP_XTV_EVENT_STRING_TYPE_EXT_EVENT_DESCR,
/* 4 */ DP_XTV_EVENT_STRING_TYPE_SERVICE_NAME,
/*  */  DP_XTV_EVENT_STRING_TYPE_END
} DP_XTV_EVENT_STRING_TYPE;


 typedef enum
 _DP_RECORD_TIME_INFO
{
    DP_RECORD_TIME_INFO_START_TIME = 0,
    DP_RECORD_TIME_INFO_DURATION   = 1
} DP_RECORD_TIME_INFO;

typedef enum
 _DP_DISK_RECORD_INFO
 {
     DP_DISK_RECORD_INFO_ESTIMATED_SIZE     = 0,
     DP_DISK_RECORD_INFO_PROGRAM_SIZE_KB    = 1,
     DP_DISK_RECORD_INFO_PARTITION_TYPE     = 2,
     DP_DISK_RECORD_INFO_STORE_TYPE         = 3,
     DP_DISK_RECORD_INFO_SET_PARTION_TYPE   = 4,
     DP_DISK_RECORD_INFO_SET_STORE_TYPE     = 5
 } DP_DISK_RECORD_INFO;


/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ******************************************************************************/

/*! \brief To get string by prog id
 *
 * \param : xtv_prog_id
 * \param : DP_XTV_EVENT_STRING_TYPE
 * \param : size
 * \param : string
 *
 * \retVal : XSTATUS
 */

XSTATUS LPSBOOK_GetXTVEventStringByType(_in_ ULONG xtv_prog_id,
                                        _in_ DP_XTV_EVENT_STRING_TYPE type,
                                        _in_out_ USHORT *size,
                                        _out_ UBYTE *event_desc);

/*! brief Method to get the ServiceResolutionType from DVB_SERVICE_INFO which has addtional validation for 4K service with component type using EVO_DB
 *
 * \param_in: DVB_SERVICE_INFO *service_info
 * \param _out: xstream_type
 *
 * \retVal : void
 */
void LPSBOOK_GetXTVServiceResolutionTypeFromService(
                                                _in_ DVB_SERVICE_INFO *service_info,
                              _out_ XSTREAM_DEFINITION_TYPE* xstream_type);

/*! \brief to set content offset info
 *
 * \param : event_locator
 * \param : offset_info_list
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_SetContentOffsetInfo(_in_ LOCATOR *event_locator,
                                     _in_ CONTENT_OFFSET_INFO_LIST *offset_info_list);

/*! \brief to get content offset info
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

#ifdef ENABLE_IBSI_SUPPORT
/*! \brief get content identifier from ibsi db and update to planner prop
 *
 * \param : event_locator
 * \param : update content element
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_AddIBSIContentID(_in_ LOCATOR *event_loc,
                                _out_ DBP_CONTENT_ELEMENT *update_content);
#endif
#endif /*_LPS_DP_BOOK_H_*/

