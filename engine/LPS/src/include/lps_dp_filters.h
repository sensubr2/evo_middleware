/******************************************************************************
 *  Copyright (c) 2015  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : lps_dp_filters.h
 *       Author       : Shrinivas Kamath,
 *       Created      : 08/03/2015 01:17:06 PM
 *       Originated   :
 *       Description  : DP query builder interfaces for listing support
 *
 ******************************************************************************/
#ifndef __LPS_DP_FILTERS_H__
#define __LPS_DP_FILTERS_H__

#define LPS_XFILTER_LIST_SQL_STR_LEN                (512)


/*! \brief         Get SQL query for given xtv event filter
 *
 *  \param[in]      xtv_evt_filter  : xtv event filter
 *  \param[in_out]  list_size       : size - to add 'Limit' in sql query
 *  \param[out]     sql_query       : sql query string (where clause) for given
 *                                   xtv filter
 *  \retval
 */
SYSTEM_STATUS LPS_DP_FILTER_GetSQLQuery(
                                XTV_EVENT_FILTER *xtv_evt_filter,
                                ULONG            *list_size,
                                UBYTE            *sql_query);

/*! \brief         Get SQL query for booked events filter
 *
 *  \param[out]     sql_query                   : sql query string (where clause) for given
 *                                                filters
 *  \retval
 */
SYSTEM_STATUS LPS_DP_FILTER_BookedEventsQueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);

/*! \brief         Get SQL query for given signup event filter
 *
 *  \param[in]      collection_filter           : collection_filter
 *  \param[in]      xtv_collection_event_filter : size - to add 'Limit' in sql query
 *  \param[in_out]  list_size                   : size - to add 'Limit' in sql query
 *  \param[out]     sql_query                   : sql query string (where clause) for given
 *                                                filters
 *  \retval
 */
SYSTEM_STATUS LPS_DP_FILTER_GetSignUpDBSQLQuery(
                                _in_        XTV_COLLECTION_FILTER *collection_filter,
                                _in_        XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter,
                                _in_out_    ULONG *list_size,
                                _out_       UBYTE *sql_query);

/*! \brief         Get SQL query only with collection type
 *
 *  \param[in]      collection_type             : collection_type
 *  \param[out]     sql_query                   : sql query string (where clause) for given
 *                                                filters
 *  \retval
 */
SYSTEM_STATUS LPS_DP_FILTER_AppendCollectionType(XTV_COLLECTION_TYPE collection_type, UBYTE *sql_query);

/*! \brief         Adding sql condition for checking the signup is not expired
 *
 *  \param[out]     sql_query                   : sql query string (where clause) for given
 *                                                filters
 *  \retval
 */
SYSTEM_STATUS LPS_DP_FILTER_AppendActiveSignupCheck(UBYTE *sql_query,XULONG xtv_evt_filter_data);

/*! \brief         Adding sql condition for checking the xpush recorded list
 *
 *  \param[out]    sql_query                   : sql query string (where clause) for given
 *                                                filters
 *  \retval
 */
SYSTEM_STATUS LPS_DP_FILTER_AppendXPushEvents(UBYTE *sql_query, XULONG xtv_evt_filter_data);
#endif /*__LPS_DP_FILTERS_H__*/

