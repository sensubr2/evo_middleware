/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA Navigator Plugin
*  Task/Module Name    : Internal Functions Implementation
*  File Name           :
*  Author              : Megha Gupta
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <stdlib.h>

#include "ucos.h"
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemutil_common.h"
#include "systemconfig.h"
#include "diag_log.h"
#include "semaphore.h"


#include "parambagtypes.h"
#include "parambagapi.h"

#include "gsa.h"
#include "gsa_plugin.h"

#include "navt_port.h"
#include "navitypes.h"
#include "naviapi.h"

#include "system_common.h"
#include "systemutil_xml.h"
#include "systemutil_ctx.h"

#include "navigator_xml.h"
#include "navigator_upnp_wrapper.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "navtools.h"

#include "content_util.h"

#include "navigator_internal.h"
#include "navigator_port.h"
#include "nav_plugin_util.h"
#include "nav_plugin_instance_mgr.h"
#include "nav_plugin_int.h"
#include "nav_plugin.h"



#define NAV_PGN_DFLT_PVR_CONTAINER_OBJ_ID   ("1")   /*CQ01461654*/

/*CAUTION: please add any new filters which are required in the response here;*/
#define NAV_PGN_CFG_MRDVR_FILTERS {NAV_FILTER_TITLE, NAV_FILTER_OBJECT_ID, NAV_FILTER_RECORD_START_DATETIME, \
    NAV_FILTER_HD_FLAG, NAV_FILTER_LINKED_FLAG, NAV_FILTER_IPPV_FLAG, NAV_FILTER_OPPV_FLAG, \
    NAV_FILTER_BOOKING_TYPE, NAV_FILTER_SERIES_ID, NAV_FILTER_DURATION, NAV_FILTER_GENRE, NAV_FILTER_SUB_GENRE,\
    NAV_FILTER_RATING, NAV_FILTER_RECORD_DURATION, NAV_FILTER_THUMBNAIL_URL, NAV_FILTER_REC_STATUS,\
    NAV_FILTER_CONTENT_STATUS, NAV_FILTER_IS_FAILED, NAV_FILTER_CHANNEL_ID, NAV_FILTER_PROGRAM_ID,\
    NAV_FILTER_CONTENT_FLAGS, NAV_FILTER_SERIES_TITLE, NAV_FILTER_CHANNEL_NR, NAV_FILTER_SIGNUP_ID, \
    NAV_FILTER_IS_COLLAPSED, NAV_FILTER_CHANNEL_NAME, NAV_FILTER_DISK_ESTIMATED_SIZE, NAV_FILTER_BOOKING_KEEP, \
    NAV_FILTER_IS_VIEWED, NAV_FILTER_PDL_CONTENT_TYPE, NAV_FILTER_SERVICE_TYPE, NAV_FILTER_PDL_DOWNLOAD_STATUS,\
    NAV_FILTER_REMINDER_STATUS, NAV_FILTER_BASE_TYPE, NAV_FILTER_BOOKING_SOURCE, NAV_FILTER_SCHD_START_TIME,\
    NAV_FILTER_SCHD_DURATION, NAV_FILTER_DOWNLOAD_ENDTIME, NAV_FILTER_BOOKING_SAVE, NAV_FILTER_IS_SERIES_LINKED,\
    NAV_FILTER_GROUP_TYPE, NAV_FILTER_EXPIRATION_TIME,NAV_FILTER_SRS_REC_SCHD_ID,NAV_FILTER_REC_EXCEPTION}

#ifndef NAV_PGN_CFG_MRDVR_FILTERS
#define NAV_PGN_CFG_MRDVR_FILTERS { NAV_FILTER_ALL }
#else
#endif

#define VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(__X__)  if(__X__ >  NAV_MAX_SRH_CRITERIA) \
                                                   { \
                                                       NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,"WARNING: Search criteria has reached max Proposed[%d] Max[%d]", __X__, NAV_MAX_SRH_CRITERIA)); \
                                                       break; \
                                                   }

#define RECORD_TASK_ID_FORMAT_SPECIFIER "RT:%08X"

static NAV_PARAM_FILTER_TYPE g_nav_pgn_mrdvr_filters[] = NAV_PGN_CFG_MRDVR_FILTERS;



/*STATIC FUCNTION DECLARATIONS START*/
static NAV_SRH_PGN_LIST_INFO* NAV_Plugin_INT_GetListInfoPtr(NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                            NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn);

static void NAV_Plugin_INT_HandleTitleProperty(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleSortProperty(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleContentID(
                NAV_IN    NAVT_REQUESTED_DATA_TYPES*  pProperty_data,
                NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleRecordStartDateTime(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleDVRCriteriaPDLAttribFlags(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleDVRCriteriaHDFlags(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleDVRCriteriaLinkedFlags(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleDVRCriteriaIPPVFlags(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleDVRCriteriaOPPVFlags(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleSeriesID(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleDuration(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleGenre(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleSubGenre(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleRating(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleRating(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleRecordDuration(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleThumbnailURI(
                    NAV_IN   NAVT_REQUESTED_DATA_TYPES* pProperty_data,
               NAV_OUT GSA_RESULT_ELEM* pGsa_result,
                NAV_IN   NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleRecStatus(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleContentStatus(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleIsFailed(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleChannelLocator(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleProgramLocator(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleContentFlags(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleGroupTitleProperty(
                        NAV_IN  NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                        NAV_OUT GSA_RESULT_ELEM* pGsa_result,
                        NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleGroupSortProperty(
                        NAV_IN  NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                        NAV_OUT GSA_RESULT_ELEM* pGsa_result,
                        NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleGroupSeriesID(
                NAV_IN    NAVT_REQUESTED_DATA_TYPES*  pProperty_data,
                NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleGroupSignUpAndContentID(
                NAV_IN    NAVT_REQUESTED_DATA_TYPES*  pProperty_data,
                NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleChannelNumber(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleChannelName(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleDiskEstimatedSize(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleBookingKeep(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleBookingType(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleIsViewed(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandlePDLCOntentTypeProperty(
                    NAV_IN   NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT  GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN   NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleServiceType(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleDownlaodStatus(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleReminderStatus(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleBaseType(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleBookingSource(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleScheduledDuration(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleScheduledStartTime(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleGroupBookingSaveProperty(
                        NAV_IN  NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                        NAV_OUT GSA_RESULT_ELEM* pGsa_result,
                        NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);

static void NAV_Plugin_INT_HandleGroupType(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES*  pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);/*ULive01736966*/

static void NAV_Plugin_INT_HandleDownloadEndTime(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
/*ULive01505195*/
typedef NAV_PGN_INT_STATUS (* ContentInstanceTypeHdlr)(NAV_UBYTE *, nav_pgn_int_srh_criteria_outtempstruct *,
                                         GSA_GROUP_TYPE_FLAG);

static void NAV_Plugin_INT_HandleExpirationTime(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleGroupSeriesFirst(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleGroupExpirationTime(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleGroupChannelNumber(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleDownloadedSize(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
#if defined(MRDVR_SRS_CLIENT)
static void NAV_Plugin_INT_HandleRecSchedID(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
#endif /* MRDVR_SRS_CLIENT */
static void NAV_Plugin_INT_HandleGroupChannelName(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);
static void NAV_Plugin_INT_HandleGroupViewedStatus(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);/*ULive01736966*/
static void NAV_Plugin_INT_HandleGroupSchdStartTime(
                    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    GSA_RESULT_ELEM* pGsa_result,
                    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession);

static NAV_ULONG NAV_Plugin_GetContentInstanceType(GSA_PARAMETER_BAG gsa_param_bag);

static GSA_GROUP_TYPE_FLAG NAV_Plugin_GetGroupByType(GSA_PARAMETER_BAG gsa_param_bag);

static void NAV_Plugin_SetGroupTypeProperty(
                    NAV_UBYTE* pnum_of_search_criteria,
                    nav_pgn_int_srh_criteria_outtempstruct* pout_structure,
                    GSA_GROUP_TYPE_FLAG group_by_type);

static void NAV_Plugin_SetValidSignUpFlag(
                    NAV_UBYTE* pnum_of_search_criteria,
                    nav_pgn_int_srh_criteria_outtempstruct* pout_structure);

static NAV_PGN_INT_STATUS NAV_Plugin_ContentInstanceGroupTypeHdlr(
                    NAV_UBYTE * pnum_of_search_criteria,
                    nav_pgn_int_srh_criteria_outtempstruct * pout_structure,
                    GSA_GROUP_TYPE_FLAG group_type);

static NAV_PGN_INT_STATUS NAV_Plugin_ContentInstanceNonGroupTypeHdlr(
                    NAV_UBYTE * pnum_of_search_criteria,
                    nav_pgn_int_srh_criteria_outtempstruct * pout_structure,
                    GSA_GROUP_TYPE_FLAG group_type);

static NAV_PGN_INT_STATUS NAV_Plugin_ContentInstanceGroupAndNonGroupTypeHdlr(
                    NAV_UBYTE * pnum_of_search_criteria,
                    nav_pgn_int_srh_criteria_outtempstruct * pout_structure,
                    GSA_GROUP_TYPE_FLAG group_type);

static void NAV_Plugin_SetValidSeriesFlag(
                    NAV_UBYTE* pnum_of_search_criteria,
                    nav_pgn_int_srh_criteria_outtempstruct* pout_structure);

static void NAV_Plugin_SetNonValidSeriesFlag(
                    NAV_UBYTE* pnum_of_search_criteria,
                    nav_pgn_int_srh_criteria_outtempstruct* pout_structure);

static void NAV_Plugin_SetNonValidSignUpFlag(
                    NAV_UBYTE* pnum_of_search_criteria,
                    nav_pgn_int_srh_criteria_outtempstruct* pout_structure);

static NAV_BOOL NAV_Plugin_IsGroupTypeValid(GSA_GROUP_TYPE_FLAG group_type);

static NAV_PGN_LIST_INDEX NAV_Plugin_GetMappedContentInstanceIndex(NAV_ULONG instance_type);

static void NAV_Plugin_INT_HandleGroupChannelLocator(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES     *pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM               *pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION    *pSrhSession);

static ContentInstanceTypeHdlr NAV_PGN_FP_ContentInstanceTypeHdlr[] =
                    {
                        NULL,
                        NAV_Plugin_ContentInstanceGroupTypeHdlr,
                        NAV_Plugin_ContentInstanceNonGroupTypeHdlr,
                        NAV_Plugin_ContentInstanceGroupAndNonGroupTypeHdlr,
                        NULL
                    };

/*STATIC FUCNTION DECLARATIONS END*/


nav_pgn_int_result_prop_temp_struct f_GSA_DVR_BASE_PROP_REQD[] =
{
    /*GSA DVR result elm result_name*/
    {PARAM_TYPE_TITLE,                   DATATYPE_SYSTEM_STRING,  NAV_Plugin_INT_HandleTitleProperty},

    /*GSA DVR result elm sort_name*/
    {PARAM_TYPE_TITLE,                   DATATYPE_SYSTEM_STRING,  NAV_Plugin_INT_HandleSortProperty},

    /*pGsa_result->content_id*/
    {PARAM_TYPE_OBJECT_ID,               DATATYPE_SYSTEM_STRING,  NAV_Plugin_INT_HandleContentID},

    /*GSA DVR result elm recorded_time*/
    {PARAM_TYPE_RECORD_START_DATETIME,   DATATYPE_SYSTEM_TIMEDATE, NAV_Plugin_INT_HandleRecordStartDateTime},

    /*GSA DVR result elm dvr_flag*/
    {PARAM_TYPE_HD_FLAG,                 DATATYPE_BOOL,           NAV_Plugin_INT_HandleDVRCriteriaHDFlags},
    {PARAM_TYPE_IS_SERIES_LINKED,             DATATYPE_BOOL,           NAV_Plugin_INT_HandleDVRCriteriaLinkedFlags},
    {PARAM_TYPE_IPPV_FLAG,               DATATYPE_BOOL,           NAV_Plugin_INT_HandleDVRCriteriaIPPVFlags},
    {PARAM_TYPE_OPPV_FLAG,               DATATYPE_BOOL,           NAV_Plugin_INT_HandleDVRCriteriaOPPVFlags},
    {PARAM_TYPE_BOOKING_TYPE,            DATATYPE_ULONG,          NAV_Plugin_INT_HandleDVRCriteriaPDLAttribFlags},

    /*GSA DVR result elm series_id*/
    {PARAM_TYPE_SERIES_ID,               DATATYPE_ULONG,          NAV_Plugin_INT_HandleSeriesID},

    /*GSA DVR result elm duration*/
    {PARAM_TYPE_DURATION,                DATATYPE_DURATION_TO_ULONG, NAV_Plugin_INT_HandleDuration},

    /*GSA DVR result elm genre*/
    {PARAM_TYPE_GENRE,                   DATATYPE_ULONG,           NAV_Plugin_INT_HandleGenre},

    /*GSA DVR result elm sub_genre*/
    {PARAM_TYPE_SUB_GENRE,               DATATYPE_ULONG,           NAV_Plugin_INT_HandleSubGenre},

    /*GSA DVR result elm parental_rating*/
    {PARAM_TYPE_RATING,                  DATATYPE_ULONG,           NAV_Plugin_INT_HandleRating},

    /*GSA DVR result elm actual_duration*/
    {PARAM_TYPE_RECORD_DURATION,         DATATYPE_DURATION_TO_ULONG, NAV_Plugin_INT_HandleRecordDuration},

    /*GSA DVR result elm thumbnail_url*/
    {PARAM_TYPE_THUMBNAIL_URL,           DATATYPE_SYSTEM_STRING,   NAV_Plugin_INT_HandleThumbnailURI},

    /*GSA DVR result elm record_status*/
    {PARAM_TYPE_REC_STATUS,              DATATYPE_ULONG,           NAV_Plugin_INT_HandleRecStatus},

    /*GSA DVR result elm content_status*/
    {PARAM_TYPE_CONTENT_STATUS,          DATATYPE_ULONG,           NAV_Plugin_INT_HandleContentStatus},

    /*GSA DVR result elm is_failed*/
    {PARAM_TYPE_IS_FAILED,               DATATYPE_BOOL,            NAV_Plugin_INT_HandleIsFailed},

    /*GSA DVR result elm channel_locator*/
    {PARAM_TYPE_CHANNEL_ID,              DATATYPE_SYSTEM_LOCATOR_SERVICE, NAV_Plugin_INT_HandleChannelLocator},

    /*GSA DVR result elm locator*/
    {PARAM_TYPE_PROGRAM_ID,              DATATYPE_SYSTEM_LOCATOR_PROGRAMME, NAV_Plugin_INT_HandleProgramLocator},

    /*GSA DVR result elm content*/
    {PARAM_TYPE_CONTENT_FLAGS,           DATATYPE_ULONG,          NAV_Plugin_INT_HandleContentFlags}
};

nav_pgn_int_result_prop_temp_struct f_GSA_GROUP_BASE_PROP_REQD[] =
{
    /*GSA GROUP result elm result_name*/
    {PARAM_TYPE_SERIES_TITLE,       DATATYPE_SYSTEM_STRING,  NAV_Plugin_INT_HandleGroupTitleProperty},

    /*GSA GROUP result elm sort_name*/
    {PARAM_TYPE_SERIES_TITLE,       DATATYPE_SYSTEM_STRING,  NAV_Plugin_INT_HandleGroupSortProperty},

    /*GSA GROUP result elm series ID and content ID*/
    {PARAM_TYPE_SERIES_ID,          DATATYPE_ULONG,          NAV_Plugin_INT_HandleGroupSeriesID},

    {PARAM_TYPE_SIGNUP_ID,          DATATYPE_ULONG,         NAV_Plugin_INT_HandleGroupSignUpAndContentID},

    /*ULive01505195*/
    {PARAM_TYPE_IS_SERIES_LINKED,   DATATYPE_BOOL,          NAV_Plugin_INT_HandleGroupSeriesFirst},

    /*ULive01736966*/
    {PARAM_TYPE_GROUP_TYPE,         DATATYPE_ULONG,         NAV_Plugin_INT_HandleGroupType},

    /* Appending Service locator for the group event */
    {PARAM_TYPE_CHANNEL_ID, DATATYPE_SYSTEM_LOCATOR_SERVICE, NAV_Plugin_INT_HandleGroupChannelLocator}
};

nav_pgn_int_result_prop_temp_struct f_GSA_DVR_EXTENDED_PROP_REQD[] =
{
    /*GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER*/
    {PARAM_TYPE_CHANNEL_NR,            DATATYPE_ULONG,         NAV_Plugin_INT_HandleChannelNumber},

    /*GSA_PARAM_TYPE_CHANNEL_NAME*/
    {PARAM_TYPE_CHANNEL_NAME,          DATATYPE_SYSTEM_STRING, NAV_Plugin_INT_HandleChannelName},

    /*GSA_PARAM_TYPE_DISK_ESTIMATED_SIZE*/
    {PARAM_TYPE_DISK_ESTIMATED_SIZE,   DATATYPE_ULONG,         NAV_Plugin_INT_HandleDiskEstimatedSize},

    /*GSA_PARAM_TYPE_DVR_KEEP_FLAG*/
    {PARAM_TYPE_BOOKING_KEEP,          DATATYPE_BOOL,          NAV_Plugin_INT_HandleBookingKeep},

    /*GSA_PARAM_TYPE_DVR_BOOKING_TYPE*/
    {PARAM_TYPE_BOOKING_TYPE,          DATATYPE_ULONG,         NAV_Plugin_INT_HandleBookingType},

    /*GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG*/
    {PARAM_TYPE_IS_VIEWED,             DATATYPE_BOOL,          NAV_Plugin_INT_HandleIsViewed},

    /*GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST*/
    {PARAM_TYPE_PDL_CONTENT_TYPE,      DATATYPE_ULONG,         NAV_Plugin_INT_HandlePDLCOntentTypeProperty},

    /*GSA_PARAM_TYPE_SERVICE_TYPE*/
    {PARAM_TYPE_SERVICE_TYPE,          DATATYPE_ULONG,         NAV_Plugin_INT_HandleServiceType},

    /*  GSA_PARAM_TYPE_PDL_DOWNLOAD_STATUS*/
    {PARAM_TYPE_PDL_DOWNLOAD_STATUS,   DATATYPE_ULONG,         NAV_Plugin_INT_HandleDownlaodStatus},

    /*GSA_PARAM_TYPE_DVR_REMINDER_STATUS*/
    {PARAM_TYPE_REMINDER_STATUS,       DATATYPE_ULONG,         NAV_Plugin_INT_HandleReminderStatus},

    /*GSA_PARAM_TYPE_DVR_BOOKING_MODE*/
    {PARAM_TYPE_BASE_TYPE,             DATATYPE_ULONG,         NAV_Plugin_INT_HandleBaseType},

    /*GSA_PARAM_TYPE_DVR_BOOKING_SOURCE*/
    {PARAM_TYPE_BOOKING_SOURCE,        DATATYPE_ULONG,         NAV_Plugin_INT_HandleBookingSource},

    /*GSA_PARAM_TYPE_DVR_BOOKING_SOURCE*/
    {PARAM_TYPE_SCHD_START_TIME,       DATATYPE_SYSTEM_TIMEDATE,  NAV_Plugin_INT_HandleScheduledStartTime},

    /*GSA_PARAM_TYPE_DVR_BOOKING_SOURCE*/
    {PARAM_TYPE_SCHD_DURATION,         DATATYPE_DURATION_TO_ULONG,    NAV_Plugin_INT_HandleScheduledDuration},

    {PARAM_TYPE_DOWNLOAD_ENDTIME,      DATATYPE_SYSTEM_TIMEDATE,     NAV_Plugin_INT_HandleDownloadEndTime},

    /*GSA_PARAM_TYPE_EXPIRATION_TIME*/ /*ULive01505195*/
    {PARAM_TYPE_EXPIRATION_TIME,       DATATYPE_ULONG,         NAV_Plugin_INT_HandleExpirationTime},

    /*GSA_PARAM_TYPE_DOWNLOAD_PERCENTAGE*/ /*ULive01505195*/
    {PARAM_TYPE_DOWNLOADED_SIZE,       DATATYPE_ULONG,         NAV_Plugin_INT_HandleDownloadedSize},

#if defined(MRDVR_SRS_CLIENT)
    /*GSA_PARAM_TYPE_REC_SCHED_ID*/ /*MRDVR 1.7 req*/
    {PARAM_TYPE_SRS_REC_SCHD_ID,       DATATYPE_SYSTEM_STRING, NAV_Plugin_INT_HandleRecSchedID},
#endif /* MRDVR_SRS_CLIENT */

};

/*MRDVR_PH2_GSA*/
nav_pgn_int_result_prop_temp_struct f_GSA_GROUP_EXTENDED_PROP_REQD[] =
{
    {PARAM_TYPE_SCHD_START_TIME, DATATYPE_SYSTEM_TIMEDATE,  NAV_Plugin_INT_HandleGroupSchdStartTime},

    {PARAM_TYPE_BOOKING_SAVE,       DATATYPE_BOOL,  NAV_Plugin_INT_HandleGroupBookingSaveProperty},

    /*GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER*/ /*ULive01505195*/
    {PARAM_TYPE_CHANNEL_NR, DATATYPE_ULONG, NAV_Plugin_INT_HandleGroupChannelNumber},

    /*GSA_PARAM_TYPE_EXPIRATION_TIME*/ /*ULive01505195*/
    {PARAM_TYPE_EXPIRATION_TIME, DATATYPE_ULONG, NAV_Plugin_INT_HandleGroupExpirationTime},

    /*GSA_PARAM_TYPE_CHANNEL_NAME*/ /*ULive01505195*/
    {PARAM_TYPE_CHANNEL_NAME, DATATYPE_SYSTEM_STRING, NAV_Plugin_INT_HandleGroupChannelName},

    /*GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG*/ /*ULive01736966*/
    {PARAM_TYPE_IS_VIEWED, DATATYPE_BOOL, NAV_Plugin_INT_HandleGroupViewedStatus}
};


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleGroupBookingSaveProperty
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_HandleGroupBookingSaveProperty(
                        NAV_IN  NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                        NAV_OUT GSA_RESULT_ELEM* pGsa_result,
                        NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleGroupBookingSaveProperty");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                                (NAV_UINT32)GSA_SEARCH_SOURCE_GROUP,
                                pGsa_result->elem.group_info.extended_info,
                                GSA_PARAM_TYPE_DVR_SIGNUP_RETENTION_FLAG,
                                &pProperty_data->bool_value);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULTGROUP Booking save value:[%x]\n",
                pProperty_data->bool_value));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleGroupSeriesID
*
******************************************************************************/
/*!
*  \brief:  This function fills the content ID field of GSA result structure with the input value.
*  \param[in]:   pProperty_data: The property data with proper field filled by NAVigator.
*                pGsa_result:      The GSA result structure.
*                pSrhSession:     The search session at plugin to which this result belongs.
*  \param[out]: pGsa_result:      GSA result structure with filled Content ID.
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleGroupSeriesID(
                NAV_IN    NAVT_REQUESTED_DATA_TYPES*  pProperty_data,
                NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{/*CQ01477913*/
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleGroupSeriesID");
    NAV_LOG_ENTRY();
    pGsa_result->elem.group_info.series_id =  pProperty_data->ulong_value;
    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT GROUP series ID:[%lu]\n",
                 pGsa_result->elem.group_info.series_id));
    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleGroupSignUpAndContentID
*
******************************************************************************/
/*!
*  \brief:  This function fills the content ID field of GSA result structure with the input value.
*  \param[in]:   pProperty_data: The property data with proper field filled by NAVigator.
*                pGsa_result:      The GSA result structure.
*                pSrhSession:     The search session at plugin to which this result belongs.
*  \param[out]: pGsa_result:      GSA result structure with filled Content ID.
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleGroupSignUpAndContentID(
                NAV_IN    NAVT_REQUESTED_DATA_TYPES*  pProperty_data,
                NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{/*CQ01477913*/
    CU_MRDVR_CONTENT_REF  content_ref;
    NAV_UBYTE udn[NAV_MAX_UDN_LEN];

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleGroupSignUpAndContentID");
    NAV_LOG_ENTRY();

    memset(&content_ref, 0x00, sizeof(CU_MRDVR_CONTENT_REF));
    memset(udn, 0x00, sizeof(NAV_MAX_UDN_LEN));

    content_ref.udn = udn;

    memcpy(content_ref.udn, pSrhSession->pgn_instance_handle->pgn_prop.server_udn, NAV_MAX_UDN_LEN);

    content_ref.group_content_id = &(pGsa_result->elem.group_info.series_id);
    content_ref.signup_id = &pProperty_data->ulong_value;


    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT GROUP SIGNUP ID:[%lu]\n",
                 pProperty_data->ulong_value));

    if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_CreateContentIdentifier(
                                                NAV_PLUGIN_INT_CONTENT_SOURCE_MRDVR,
                                                NAV_PLUGIN_INT_CONTENT_TYPE_GROUP,
                                                &content_ref,
                                                GSA_MAX_CONTENT_IDENTIFIER_LEN,
                                                (NAV_UBYTE*)pGsa_result->content_identifier))
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Couldnot craete contetn identifier"));
    }
    else
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Content ID formed Successfully and content identifier is %s", (NAV_UBYTE*)pGsa_result->content_identifier));
    }

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleGroupSortProperty
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_HandleGroupSortProperty(
                        NAV_IN  NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                        NAV_OUT GSA_RESULT_ELEM* pGsa_result,
                        NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleGroupSortProperty");
    NAV_LOG_ENTRY();


    pGsa_result->elem.group_info.sort_name.string_type =  GSA_STRING_TYPE_SYSTEM_STRING;
    pGsa_result->elem.group_info.sort_name.string.system_string = pProperty_data->sys_string;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULTGROUP sort system string:[%x]\n",
                pGsa_result->elem.group_info.sort_name.string.system_string));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleGroupTitleProperty
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_HandleGroupTitleProperty(
                        NAV_IN  NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                        NAV_OUT GSA_RESULT_ELEM* pGsa_result,
                        NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleGroupTitleProperty");
    NAV_LOG_ENTRY();

    pGsa_result->elem.group_info.result_name.string_type =  GSA_STRING_TYPE_SYSTEM_STRING;
    pGsa_result->elem.group_info.result_name.string.system_string = pProperty_data->sys_string;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULTGROUP result name system string:[%x]\n",
                pGsa_result->elem.group_info.result_name.string.system_string));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleDownloadEndTime
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleDownloadEndTime(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleDownloadEndTime");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                        (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                        pGsa_result->elem.dvr_info.extended_info,
                        GSA_PARAM_TYPE_PDL_DOWNLOAD_END_TIME,
                        &pProperty_data->sys_datetime);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR EX Downlaoded Endtime:[%lu]\n",
                pProperty_data->sys_datetime));

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleScheduledDuration
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleScheduledDuration(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleScheduledDuration");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                        (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                        pGsa_result->elem.dvr_info.extended_info,
                        GSA_PARAM_TYPE_SCHEDULED_DURATION,
                        &pProperty_data->sys_datetime);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR EX Scheduled duration:[%lu]\n",
                pProperty_data->sys_datetime));

    NAV_LOG_EXIT();
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleScheduledStartTime
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleScheduledStartTime(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleScheduledStartTime");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                        (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                        pGsa_result->elem.dvr_info.extended_info,
                        GSA_PARAM_TYPE_SCHEDULED_START_TIME,
                        &pProperty_data->sys_datetime);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR EX Scheduled start time:[%lu]\n",
                pProperty_data->sys_datetime));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleBookingSource
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleBookingSource(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleBookingSource");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                        (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                        pGsa_result->elem.dvr_info.extended_info,
                        GSA_PARAM_TYPE_DVR_BOOKING_SOURCE,
                        &pProperty_data->ulong_value);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR EX booking source:[%lu]\n",
                pProperty_data->ulong_value));

    NAV_LOG_EXIT();
}




/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleBaseType
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleBaseType(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleBaseType");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                        (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                        pGsa_result->elem.dvr_info.extended_info,
                        GSA_PARAM_TYPE_DVR_BOOKING_MODE,
                        &pProperty_data->ulong_value);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR EX booking mode:[%lu]\n",
                pProperty_data->ulong_value));

    NAV_LOG_EXIT();
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleReminderStatus
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleReminderStatus(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleReminderStatus");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                        (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                        pGsa_result->elem.dvr_info.extended_info,
                        GSA_PARAM_TYPE_DVR_REMINDER_STATUS,
                        &pProperty_data->ulong_value);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR EX reminder status:[%lu]\n",
                pProperty_data->ulong_value));

    NAV_LOG_EXIT();
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleDownlaodStatus
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleDownlaodStatus(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleDownlaodStatus");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                        (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                        pGsa_result->elem.dvr_info.extended_info,
                        GSA_PARAM_TYPE_PDL_DOWNLOAD_STATUS,
                        &pProperty_data->ulong_value);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR EX downlaod status:[%lu]\n",
                pProperty_data->ulong_value));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleServiceType
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleServiceType(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleServiceType");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                        (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                        pGsa_result->elem.dvr_info.extended_info,
                        GSA_PARAM_TYPE_SERVICE_TYPE,
                        &pProperty_data->ulong_value);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR EX service type:[%lu]\n",
                pProperty_data->ulong_value));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandlePDLCOntentTypeProperty
*
******************************************************************************/
/*!
*  \brief:  This function sets the information of content classification type of result in GSA DVR
*             result structure parambag.
*  \param[in]:   pProperty_data: The property data with proper field filled by NAVigator.
*                      pGsa_result:      The GSA result structure.
*                      pSrhSession:     The search session at plugin to which this result belongs.
*  \param[out]: pGsa_result:      GSA DVR result structure with content type set in parambag.
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandlePDLCOntentTypeProperty(
                    NAV_IN   NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT  GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN   NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandlePDLCOntentTypeProperty");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                                (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                                pGsa_result->elem.dvr_info.extended_info,
                                GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE,
                                &pProperty_data->ulong_value);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR EX result PDL content type[%d]\n",
                pProperty_data->ulong_value));

    NAV_LOG_EXIT();
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleIsViewed
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleIsViewed(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleIsViewed");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                        (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                        pGsa_result->elem.dvr_info.extended_info,
                        GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG,
                        &pProperty_data->bool_value);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR EX is viewed:[%d]\n",
                pProperty_data->bool_value));

    NAV_LOG_EXIT();
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleBookingType
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleBookingType(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleBookingType");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                        (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                        pGsa_result->elem.dvr_info.extended_info,
                        GSA_PARAM_TYPE_DVR_BOOKING_TYPE,
                        &pProperty_data->ulong_value);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR EX booking type:[%lu]\n",
                pProperty_data->ulong_value));

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleBookingKeep
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleBookingKeep(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleBookingKeep");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                        (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                        pGsa_result->elem.dvr_info.extended_info,
                        GSA_PARAM_TYPE_DVR_KEEP_FLAG,
                        &pProperty_data->bool_value);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR EX booking keep:[%d]\n",
                pProperty_data->bool_value));

    NAV_LOG_EXIT();
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleDiskEstimatedSize
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleDiskEstimatedSize(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleDiskEstimatedSize");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                        (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                        pGsa_result->elem.dvr_info.extended_info,
                        GSA_PARAM_TYPE_DISK_ESTIMATED_SIZE,
                        &pProperty_data->ulong_value);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR EX disk estimated size:[%lu]\n",
                pProperty_data->ulong_value));

    NAV_LOG_EXIT();
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleChannelName
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleChannelName(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleChannelName");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                        (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                        pGsa_result->elem.dvr_info.extended_info,
                        GSA_PARAM_TYPE_CHANNEL_NAME,
                        &pProperty_data->sys_string);

    SYSTEMSTRING_Destroy(pProperty_data->sys_string);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR EX channel name sys str handle:[%x]\n",
                pProperty_data->sys_string));

    NAV_LOG_EXIT();
}


#if defined(MRDVR_SRS_CLIENT)

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleRecSchedID
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleRecSchedID(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleRecSchedID");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                        (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                        pGsa_result->elem.dvr_info.extended_info,
                        GSA_PARAM_TYPE_REC_SCHED_ID,
                        &pProperty_data->sys_string);

    SYSTEMSTRING_Destroy(pProperty_data->sys_string);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR EX Record Schedule ID sys str handle:[%x]\n",
                pProperty_data->sys_string));

    NAV_LOG_EXIT();
}


#endif /* MRDVR_SRS_CLIENT */

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleChannelNumber
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleChannelNumber(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleChannelNumber");
    NAV_LOG_ENTRY();


    NAV_Plugin_Util_SetParamInGSAParamBag(
                        (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                        pGsa_result->elem.dvr_info.extended_info,
                        GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER,
                        &pProperty_data->ulong_value);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR EX channel number:[%lu]\n",
                pProperty_data->ulong_value));

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleContentFlags
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleContentFlags(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleContentFlags");
    NAV_LOG_ENTRY();

    pGsa_result->elem.dvr_info.content =  pProperty_data->ulong_value;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR content:[%lu]\n",
                 pGsa_result->elem.dvr_info.content));

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleProgramLocator
*
******************************************************************************/
/*!
*  \brief:  This function fills the locator field  of GSA DVR result structure with the program locator input
*             value.
*  \param[in]:   pProperty_data: The property data with proper field filled by NAVigator.
*                      pGsa_result:      The GSA result structure.
*                      pSrhSession:     The search session at plugin to which this result belongs.
*  \param[out]: pGsa_result:      GSA DVR result structure with filled locator.
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleProgramLocator(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleProgramLocator");
    NAV_LOG_ENTRY();

    pGsa_result->elem.dvr_info.locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
    pGsa_result->elem.dvr_info.locator.locator.locator_handle
                                                        = pProperty_data->sys_locator;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR result programlocator handle:[%x]\n",
                pGsa_result->elem.dvr_info.locator.locator.locator_handle));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleChannelLocator
*
******************************************************************************/
/*!
*  \brief:  This function fills the channel locator field  of GSA result structure with the input value.
*  \param[in]:   pProperty_data: The property data with proper field filled by NAVigator.
*                      pGsa_result:      The GSA result structure.
*                      pSrhSession:     The search session at plugin to which this result belongs.
*  \param[out]: pGsa_result:      GSA result structure with filled channel locator.
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleChannelLocator(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleChannelLocator");
    NAV_LOG_ENTRY();

    pGsa_result->elem.dvr_info.channel_locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
    pGsa_result->elem.dvr_info.channel_locator.locator.locator_handle
                                                        = pProperty_data->sys_locator;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR result channel ID locator handle:[%x]\n",
                pGsa_result->elem.dvr_info.channel_locator.locator.locator_handle));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleIsFailed
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleIsFailed(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleIsFailed");
    NAV_LOG_ENTRY();

    pGsa_result->elem.dvr_info.is_failed =  (bool)pProperty_data->bool_value;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR Is failed:[%d]\n",
                 pGsa_result->elem.dvr_info.is_failed));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleContentStatus
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleContentStatus(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleContentStatus");
    NAV_LOG_ENTRY();

    pGsa_result->elem.dvr_info.content_status =  (GSA_DVR_CONTENT_STATUS)pProperty_data->ulong_value;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR content status:[%lu]\n",
                 pGsa_result->elem.dvr_info.content_status ));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleRecStatus
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleRecStatus(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleRecStatus");
    NAV_LOG_ENTRY();

    pGsa_result->elem.dvr_info.record_status =  (GSA_DVR_RECORD_STATUS)pProperty_data->ulong_value;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR record status:[%lu]\n",
                 pGsa_result->elem.dvr_info.record_status));

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleRecordDuration
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleRecordDuration(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleRecordDuration");
    NAV_LOG_ENTRY();

    pGsa_result->elem.dvr_info.actual_duration =  pProperty_data->ulong_value;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR Record duration:[%lu]\n",
                 pGsa_result->elem.dvr_info.actual_duration));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleRating
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleRating(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleRating");
    NAV_LOG_ENTRY();

    pGsa_result->elem.dvr_info.parental_rating =  pProperty_data->ulong_value;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR parental rating:[%lu]\n",
                 pGsa_result->elem.dvr_info.parental_rating));

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleSubGenre
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleSubGenre(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleSubGenre");
    NAV_LOG_ENTRY();

    pGsa_result->elem.dvr_info.sub_genre =  pProperty_data->ulong_value;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR sub genre:[%lu]\n",
                 pGsa_result->elem.dvr_info.sub_genre));

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleGenre
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleGenre(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleGenre");
    NAV_LOG_ENTRY();

    pGsa_result->elem.dvr_info.genre =  pProperty_data->ulong_value;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR genre:[%lu]\n",
                 pGsa_result->elem.dvr_info.genre));

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleDuration
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleDuration(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleDuration");
    NAV_LOG_ENTRY();

    pGsa_result->elem.dvr_info.duration =  pProperty_data->ulong_value;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR duration:[%lu]\n",
                 pGsa_result->elem.dvr_info.duration));

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleSeriesID
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleSeriesID(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleSeriesID");
    NAV_LOG_ENTRY();

    pGsa_result->elem.dvr_info.series_id =  pProperty_data->ulong_value;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR series ID:[%lu]\n",
                 pGsa_result->elem.dvr_info.series_id));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleRecordStartDateTime
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleRecordStartDateTime(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleRecordStartDateTime");
    NAV_LOG_ENTRY();

    pGsa_result->elem.dvr_info.recorded_time =  pProperty_data->sys_datetime;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR record start date time:[%lu]\n",
                 pGsa_result->elem.dvr_info.recorded_time));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleContentID
*
******************************************************************************/
/*!
*  \brief:  This function fills the content ID field of GSA result structure with the input value.
*  \param[in]:   pProperty_data: The property data with proper field filled by NAVigator.
*                      pGsa_result:      The GSA result structure.
*                      pSrhSession:     The search session at plugin to which this result belongs.
*  \param[out]: pGsa_result:      GSA result structure with filled Content ID.
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleContentID(
                NAV_IN    NAVT_REQUESTED_DATA_TYPES*  pProperty_data,
                NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{/*CQ01477913*/
    CU_MRDVR_CONTENT_REF     content_ref;
    NAV_UBYTE  udn[NAV_MAX_UDN_LEN];
    NAV_UBYTE object_id[NAV_MAX_STR_LEN];

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleContentID");
    NAV_LOG_ENTRY();

    memset(&content_ref, 0x00, sizeof(CU_MRDVR_CONTENT_REF));
    memset(udn, 0x00, sizeof(NAV_MAX_UDN_LEN));
    memset(object_id, 0x00, sizeof(NAV_MAX_STR_LEN));

    content_ref.udn = udn;
    content_ref.group_content_id = object_id;
    content_ref.signup_id = NULL;

    NAV_Plugin_Util_ReadSystemStringIntoBuffer(
                                    pProperty_data->sys_string,
                                    NAV_MAX_STR_LEN,
                                    (NAV_UBYTE*)(content_ref.group_content_id));

    /*Go for destruction of system string generated by navigator*/
    SYSTEMSTRING_Destroy(pProperty_data->sys_string);

    /* Objectid is actually the series id.*/
    memcpy(content_ref.udn, pSrhSession->pgn_instance_handle->pgn_prop.server_udn, NAV_MAX_UDN_LEN);

    if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_CreateContentIdentifier(
                                                NAV_PLUGIN_INT_CONTENT_SOURCE_MRDVR,
                                                NAV_PLUGIN_INT_CONTENT_TYPE_NORMAL_MRDVR,
                                                &content_ref,
                                                GSA_MAX_CONTENT_IDENTIFIER_LEN,
                                                (NAV_UBYTE*)pGsa_result->content_identifier))
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Couldnot craete contetn identifier"));
    }
    else
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Content ID formed Successfully and content identifier is %s", (NAV_UBYTE*)pGsa_result->content_identifier));
    }


    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleSortProperty
*
******************************************************************************/
/*!
*  \brief:  This function fills the Sort name field  of GSA result structure with the input value.
*  \param[in]:   pProperty_data: The property data with proper field filled by Navigator.
*                      pGsa_result:      The GSA result structure.
*                      pSrhSession:     The search session at plugin to which this result belongs.
*  \param[out]: pGsa_result:      GSA result structure with filled sort name.
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleSortProperty(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleSortProperty");
    NAV_LOG_ENTRY();

    pGsa_result->elem.dvr_info.sort_name.string_type =  GSA_STRING_TYPE_SYSTEM_STRING;
    pGsa_result->elem.dvr_info.sort_name.string.system_string = pProperty_data->sys_string;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR sort system string:[%x]\n",
                 pGsa_result->elem.dvr_info.sort_name.string.system_string));

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleTitleProperty
*
******************************************************************************/
/*!
*  \brief:  This function fills the result name field  of GSA result structure with the input value.
*  \param[in]:   pProperty_data: The property data with proper field filled by Navigator.
*                      pGsa_result:      The GSA result structure.
*                      pSrhSession:     The search session at plugin to which this result belongs.
*  \param[out]: pGsa_result:      GSA result structure with filled result name.
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleTitleProperty(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleTitleProperty");
    NAV_LOG_ENTRY();

    pGsa_result->elem.dvr_info.result_name.string_type =  GSA_STRING_TYPE_SYSTEM_STRING;
    pGsa_result->elem.dvr_info.result_name.string.system_string = pProperty_data->sys_string;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR result name system string:[%x]\n",
                 pGsa_result->elem.dvr_info.result_name.string.system_string));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleDVRCriteriaPDLAttribFlags
*
******************************************************************************/
/*!
*  \brief:  This function sets the DVR flags field  of GSA result structure if the content type is OPPV.
*  \param[in]:   pProperty_data: The property data with proper field filled by Navigator.
*                      pGsa_result:      The GSA result structure.
*                      pSrhSession:     The search session at plugin to which this result belongs.
*  \param[out]: pGsa_result:      GSA result structure with OPPV flag set or not.
*  \return: None
*******************************************************************************/
static void NAV_Plugin_INT_HandleDVRCriteriaPDLAttribFlags(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleDVRCriteriaPDLAttribFlags");
    NAV_LOG_ENTRY();

    if((GSA_DVR_BOOKING_TYPE)pProperty_data->ulong_value == GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD)
    {
        pGsa_result->elem.dvr_info.dvr_flag |= GSA_RESULT_ATTRIB_PDL;
    }

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR result DVR Flags:[%x]\n",
                 pGsa_result->elem.dvr_info.dvr_flag));

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleDVRCriteriaHDFlags
*
******************************************************************************/
/*!
*  \brief:  This function sets the DVR flags field  of GSA result structure if the content type is HD.
*  \param[in]:   pProperty_data: The property data with proper field filled by Navigator.
*                      pGsa_result:      The GSA result structure.
*                      pSrhSession:     The search session at plugin to which this result belongs.
*  \param[out]: pGsa_result:      GSA result structure with HD flag set or not.
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleDVRCriteriaHDFlags(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleDVRCriteriaHDFlags");
    NAV_LOG_ENTRY();

    if(pProperty_data->bool_value == NAVT_TRUE)
    {
        pGsa_result->elem.dvr_info.dvr_flag |= GSA_RESULT_ATTRIB_HD;
    }

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR result DVR Flags:[%x]\n",
                 pGsa_result->elem.dvr_info.dvr_flag));

    NAV_LOG_EXIT();

}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleDVRCriteriaLinkedFlags
*
******************************************************************************/
/*!
*  \brief:  This function sets the DVR flags field  of GSA result structure if the content type is linked.
*  \param[in]:   pProperty_data: The property data with proper field filled by Navigator.
*                      pGsa_result:      The GSA result structure.
*                      pSrhSession:     The search session at plugin to which this result belongs.
*  \param[out]: pGsa_result:      GSA result structure with linked flag set or not.
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleDVRCriteriaLinkedFlags(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("Nav_Plugin_INT_HandleDVRCriteriaLinkedFlags");
    NAV_LOG_ENTRY();

    if(pProperty_data->bool_value == NAVT_TRUE)
    {
        pGsa_result->elem.dvr_info.dvr_flag |= GSA_RESULT_ATTRIB_SERIES;
    }

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR result DVR Flags:[%x]\n",
                 pGsa_result->elem.dvr_info.dvr_flag));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleDVRCriteriaIPPVFlags
*
******************************************************************************/
/*!
*  \brief:  This function sets the DVR flags field  of GSA result structure if the content type is IPPV.
*  \param[in]:   pProperty_data: The property data with proper field filled by Navigator.
*                      pGsa_result:      The GSA result structure.
*                      pSrhSession:     The search session at plugin to which this result belongs.
*  \param[out]: pGsa_result:      GSA result structure with IPPV flag set or not.
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleDVRCriteriaIPPVFlags(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleDVRCriteriaIPPVFlags");
    NAV_LOG_ENTRY();

    if(pProperty_data->bool_value == NAVT_TRUE)
    {
        pGsa_result->elem.dvr_info.dvr_flag |= GSA_RESULT_ATTRIB_IPPV;
    }

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR result DVR Flags:[%x]\n",
                 pGsa_result->elem.dvr_info.dvr_flag));

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleDVRCriteriaOPPVFlags
*
******************************************************************************/
/*!
*  \brief:  This function sets the DVR flags field  of GSA result structure if the content type is OPPV.
*  \param[in]:   pProperty_data: The property data with proper field filled by NAVigator.
*                      pGsa_result:      The GSA result structure.
*                      pSrhSession:     The search session at plugin to which this result belongs.
*  \param[out]: pGsa_result:      GSA result structure with OPPV flag set or not.
*  \return: None
*******************************************************************************/
static void NAV_Plugin_INT_HandleDVRCriteriaOPPVFlags(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleDVRCriteriaOPPVFlags");
    NAV_LOG_ENTRY();

    if(pProperty_data->bool_value == NAVT_TRUE)
    {
        pGsa_result->elem.dvr_info.dvr_flag |= GSA_RESULT_ATTRIB_OPPV;
    }

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR result DVR Flags:[%x]\n",
                 pGsa_result->elem.dvr_info.dvr_flag));

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleThumbnailURI
*
******************************************************************************/
/*!
*  \brief:  This function fills the thumbnail URL field  of GSA result structure with the input value.
*  \param[in]:   pProperty_data: The property data with proper field filled by Navigator.
*                      pGsa_result:      The GSA result structure.
*                      pSrhSession:     The search session at plugin to which this result belongs.
*  \param[out]: pGsa_result:      GSA result structure with filled thumbnail URL.
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleThumbnailURI(
                    NAV_IN   NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT  GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN   NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleThumbnailURI");
    NAV_LOG_ENTRY();

    pGsa_result->elem.dvr_info.thumbnail_url = pProperty_data->sys_string;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT DVR result Thumbnail URI system string:[%x]\n",
                pGsa_result->elem.dvr_info.thumbnail_url));

    NAV_LOG_EXIT();
}


/*Note! - No property to set disk quota in parambag*/
/*no pramtype exposed at GSA side to set channel name in patambag*/
/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FillMRDVRExtendedProperties
*
******************************************************************************/
/*!
*  \brief:  This function sets the all the extended information of result in GSA DVR result structure
*             parambag.
*  \param[in]:   pSearch_ssn:     The search session at plugin to which this result belongs.
*                      requested_indx: The index in Navigator respomse to which this result belongs.
*                      pGsa_result:      The GSA result structure.
*
*  \param[out]: pGsa_result:      GSA DVR result structure with all extended information set in parambag.
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_FillMRDVRExtendedProperties(
                                NAV_IN NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                NAV_IN    NAVT_ULONG  requested_indx,
                                NAV_OUT   GSA_RESULT_ELEM* pGsa_result)
{
    NAV_UBYTE prop_indx = 0;
    NAVT_REQUESTED_DATA_TYPES prop_data = {0};
    NAV_SRH_PGN_LIST_INFO* plist_info = NULL;
    NAVT_STATUS nav_status;
    NAV_ULONG num_of_properties = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_FillMRDVRExtendedProperties");
    NAV_LOG_ENTRY();

    plist_info = NAV_Plugin_INT_GetListInfoPtr(list_type, pSearch_ssn);

    if(plist_info)
    {
        num_of_properties = sizeof(f_GSA_DVR_EXTENDED_PROP_REQD) / sizeof(f_GSA_DVR_EXTENDED_PROP_REQD[0]);

        for(prop_indx = 0; prop_indx < num_of_properties; prop_indx++)
        {
            NAV_LOG_HIGH_REPORT((
                        NAV_TRACE_INFO_HIGH_REPORT,
                        "Going to read property[%d] at index[%d]\n",
                        f_GSA_DVR_EXTENDED_PROP_REQD[prop_indx].property,
                        prop_indx));

            nav_status = NAVTOOLS_API_GetParameter_AtIndex(
                                (NAVT_ULONG)plist_info->mem_handle,
                                requested_indx,
                                1,
                                f_GSA_DVR_EXTENDED_PROP_REQD[prop_indx].property,
                                f_GSA_DVR_EXTENDED_PROP_REQD[prop_indx].resp_data_type,
                                &prop_data);

            if(NAVT_STATUS_OK == nav_status)
            {
                NAV_LOG_HIGH_REPORT((
                            NAV_TRACE_INFO_HIGH_REPORT,
                            "Going to call processing fucntion for this property\n"));

                f_GSA_DVR_EXTENDED_PROP_REQD[prop_indx].processing_func(
                                                                &prop_data,
                                                                pGsa_result,
                                                                pSearch_ssn);
            }
            else
            {
                NAV_LOG_CRITICAL((
                            NAV_TRACE_INFO_CRITICAL,
                            "Failed to read property[%d] at index[%d]\n",
                            f_GSA_DVR_EXTENDED_PROP_REQD[prop_indx].property,
                            prop_indx));
            }
        }
    }
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FillMRDVRBaseProperties
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_FillMRDVRBaseProperties(
                                                NAV_IN NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                                NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                NAV_IN  NAVT_ULONG requested_indx,
                                                NAV_OUT GSA_RESULT_ELEM* pGsa_result)
{
    NAV_UBYTE prop_indx = 0;
    NAVT_REQUESTED_DATA_TYPES prop_data = {0};
    NAVT_STATUS nav_status;
    NAV_SRH_PGN_LIST_INFO* plist_info = NULL;
    NAV_ULONG num_of_properties = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_FillMRDVRBaseProperties");
    NAV_LOG_ENTRY();

    plist_info = NAV_Plugin_INT_GetListInfoPtr(list_type, pSearch_ssn);

    if(plist_info)
    {
        num_of_properties = sizeof(f_GSA_DVR_BASE_PROP_REQD) / sizeof(f_GSA_DVR_BASE_PROP_REQD[0]);

        for(prop_indx = 0; prop_indx < num_of_properties; prop_indx++)
        {
            NAV_LOG_HIGH_REPORT((
                        NAV_TRACE_INFO_HIGH_REPORT,
                        "Going to read property[%d] at index[%d]\n",
                        f_GSA_DVR_BASE_PROP_REQD[prop_indx].property,
                        prop_indx));

            nav_status = NAVTOOLS_API_GetParameter_AtIndex(
                                (NAVT_ULONG)plist_info->mem_handle,
                                requested_indx,
                                1,
                                f_GSA_DVR_BASE_PROP_REQD[prop_indx].property,
                                f_GSA_DVR_BASE_PROP_REQD[prop_indx].resp_data_type,
                                &prop_data);

            if(NAVT_STATUS_OK == nav_status)
            {
                NAV_LOG_HIGH_REPORT((
                            NAV_TRACE_INFO_HIGH_REPORT,
                            "Going to call processing fucntion for this property\n"));

                f_GSA_DVR_BASE_PROP_REQD[prop_indx].processing_func(
                                                            &prop_data,
                                                            pGsa_result,
                                                            pSearch_ssn);
            }
            else
            {
                NAV_LOG_CRITICAL((
                            NAV_TRACE_INFO_CRITICAL,
                            "Failed to read property[%d] at index[%d]\n",
                            f_GSA_DVR_BASE_PROP_REQD[prop_indx].property,
                            prop_indx));
            }
        }
    }
}




/*No Flag avialable at nav side to fill GSA_RESULT_ATTRIB_SD and GSA_RESULT_ATTRIB_3D,
GSA_RESULT_ATTRIB_PUSH, GSA_RESULT_ATTRIB_USER_RECORED, GSA_RESULT_ATTRIB_PDL,
GSA_RESULT_ATTRIB_CLEAR, GSA_RESULT_ATTRIB_SUBSCRIPTION, GSA_RESULT_ATTRIB_SINGLE_ASSET,
GSA_RESULT_ATTRIB_COLLAPSED_AS*/
/*GSA result elem price, epg_info_bits, content, star_rating not filled, year_of_release,
season_num, episode_num, date, , num_audio_streams*/
/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FillMRDVRObjectProperties
*
******************************************************************************/
/*!
*  \brief: This function fills the GSA DVR result structure with all required properties.
*
*  \param[in]: pSearch_ssn:    The search session at plugin to which this result belongs.
*              requested_indx: The index in Navigator respomse to which this result belongs.
*              pGsa_result:    The GSA result structure.
*  \param[out]: pGsa_result:   GSA result structure with all properties filled.
*
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_FillMRDVRObjectProperties(
                                                NAV_IN NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                                NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                NAV_IN  NAVT_ULONG requested_indx,
                                                NAV_OUT GSA_RESULT_ELEM* pGsa_result)
{
    GSA_API_STATUS api_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_FillMRDVRObjectProperties");
    NAV_LOG_ENTRY();

    NAV_Plugin_INT_FillMRDVRBaseProperties(
                                list_type,
                                pSearch_ssn,
                                requested_indx,
                                pGsa_result);

    api_status = GSA_PARAMMGR_API_ParameterBagCreateEx(
                                        &pGsa_result->elem.dvr_info.extended_info,
                                        GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD);
    if(api_status == GSA_API_STATUS_OK)
    {
        NAV_Plugin_INT_FillMRDVRExtendedProperties(list_type, pSearch_ssn, requested_indx, pGsa_result);
    }
    else
    {
        NAV_LOG_CRITICAL((
                NAV_TRACE_INFO_CRITICAL,
                "GSA_PARAMMGR_API_ParameterBagCreateEx has fialed\n"));
    }

    NAV_LOG_EXIT();
}

static void NAV_Plugin_INT_HandleGroupSchdStartTime(NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                                                                GSA_RESULT_ELEM* pGsa_result,
                                                                NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleGroupSchdStartTime");

    NAV_Plugin_Util_SetParamInGSAParamBag((NAV_UINT32)GSA_SEARCH_SOURCE_GROUP,
                                          pGsa_result->elem.group_info.extended_info,
                                          GSA_PARAM_TYPE_SCHEDULED_START_TIME,
                                          &pProperty_data->sys_datetime);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "RESULTGROUP Broadcaster Event Start Time:[%x]\n",
                        pProperty_data->sys_datetime));

}

/*Note! - No property to set disk quota in parambag*/
/*no pramtype exposed at GSA side to set channel name in patambag*/
/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FillGroupExtendedProperties
*
******************************************************************************/
/*!
*  \brief:  This function sets the all the extended information of result in GSA DVR result structure
*             parambag.
*  \param[in]:   pSearch_ssn:     The search session at plugin to which this result belongs.
*                      requested_indx: The index in Navigator respomse to which this result belongs.
*                      pGsa_result:      The GSA result structure.
*
*  \param[out]: pGsa_result:      GSA DVR result structure with all extended information set in parambag.
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_FillGroupExtendedProperties(
                                NAV_IN    NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                NAV_IN    NAVT_ULONG  requested_indx,
                                NAV_OUT   GSA_RESULT_ELEM* pGsa_result)
{
    NAV_UBYTE prop_indx = 0;
    NAVT_REQUESTED_DATA_TYPES prop_data = {0};
    NAV_ULONG num_of_properties = 0;
    NAVT_STATUS nav_status;
    NAV_SRH_PGN_LIST_INFO* plist_info = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_FillGroupExtendedProperties");
    NAV_LOG_ENTRY();

    plist_info = NAV_Plugin_INT_GetListInfoPtr(list_type, pSearch_ssn);
    if(plist_info)
    {
        num_of_properties = sizeof(f_GSA_GROUP_EXTENDED_PROP_REQD) / sizeof(f_GSA_GROUP_EXTENDED_PROP_REQD[0]);

        NAV_LOG_HIGH_REPORT((
                    NAV_TRACE_INFO_HIGH_REPORT,
                    "Num of preperties in extended parambag for group [%d]\n",
                    num_of_properties));

        for(prop_indx = 0; prop_indx < num_of_properties; prop_indx++)
        {
            NAV_LOG_HIGH_REPORT((
                        NAV_TRACE_INFO_HIGH_REPORT,
                        "Going to read property[%d] at index[%d]\n",
                        f_GSA_GROUP_EXTENDED_PROP_REQD[prop_indx].property,
                        prop_indx));

            nav_status = NAVTOOLS_API_GetParameter_AtIndex(
                                (NAVT_ULONG)plist_info->mem_handle,
                                requested_indx,
                                1,
                                f_GSA_GROUP_EXTENDED_PROP_REQD[prop_indx].property,
                                f_GSA_GROUP_EXTENDED_PROP_REQD[prop_indx].resp_data_type,
                                &prop_data);

            if(NAVT_STATUS_OK == nav_status)
            {
                NAV_LOG_HIGH_REPORT((
                            NAV_TRACE_INFO_HIGH_REPORT,
                            "Going to call processing fucntion for this property\n"));

                f_GSA_GROUP_EXTENDED_PROP_REQD[prop_indx].processing_func(
                                                                &prop_data,
                                                                pGsa_result,
                                                                pSearch_ssn);
            }
            else
            {
                NAV_LOG_CRITICAL((
                            NAV_TRACE_INFO_CRITICAL,
                            "Failed to read property[%d] at index[%d]\n",
                            f_GSA_GROUP_EXTENDED_PROP_REQD[prop_indx].property,
                            prop_indx));
            }
        }
    }
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FillGroupBaseProperties
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_FillGroupBaseProperties(
                                                NAV_IN NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                                NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                NAV_IN  NAVT_ULONG requested_indx,
                                                NAV_OUT GSA_RESULT_ELEM* pGsa_result)
{
    NAV_UBYTE prop_indx = 0;
    NAVT_REQUESTED_DATA_TYPES prop_data = {0};
    NAV_ULONG num_of_properties = 0;
    NAVT_STATUS nav_status;
    NAV_SRH_PGN_LIST_INFO* plist_info = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_FillGroupBaseProperties");
    NAV_LOG_ENTRY();

    plist_info = NAV_Plugin_INT_GetListInfoPtr(list_type, pSearch_ssn);
    if(plist_info)
    {
        num_of_properties = sizeof(f_GSA_GROUP_BASE_PROP_REQD) / sizeof(f_GSA_GROUP_BASE_PROP_REQD[0]);

        NAV_LOG_HIGH_REPORT((
                    NAV_TRACE_INFO_HIGH_REPORT,
                    "Num of preperties in extended parambag for DVR event [%d]\n",
                    num_of_properties));

        for(prop_indx = 0; prop_indx < num_of_properties; prop_indx++)
        {
            NAV_LOG_HIGH_REPORT((
                        NAV_TRACE_INFO_HIGH_REPORT,
                        "Going to read property[%d] at index[%d]\n",
                        f_GSA_GROUP_BASE_PROP_REQD[prop_indx].property,
                        prop_indx));

            nav_status = NAVTOOLS_API_GetParameter_AtIndex(
                                (NAVT_ULONG)plist_info->mem_handle,
                                requested_indx,
                                1,
                                f_GSA_GROUP_BASE_PROP_REQD[prop_indx].property,
                                f_GSA_GROUP_BASE_PROP_REQD[prop_indx].resp_data_type,
                                &prop_data);

            if(NAVT_STATUS_OK == nav_status)
            {
                NAV_LOG_HIGH_REPORT((
                            NAV_TRACE_INFO_HIGH_REPORT,
                            "Going to call processing fucntion for this property\n"));

                f_GSA_GROUP_BASE_PROP_REQD[prop_indx].processing_func(
                                                                &prop_data,
                                                                pGsa_result,
                                                                pSearch_ssn);
            }
            else
            {
                NAV_LOG_CRITICAL((
                            NAV_TRACE_INFO_CRITICAL,
                            "Failed to read property[%d] at index[%d]\n",
                            f_GSA_GROUP_BASE_PROP_REQD[prop_indx].property,
                            prop_indx));
            }
        }
    }
    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FillGroupObjectProperties
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_FillGroupObjectProperties(
                                                NAV_IN NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                                NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                NAV_IN  NAVT_ULONG requested_indx,
                                                NAV_OUT GSA_RESULT_ELEM* pGsa_result)
{
    GSA_API_STATUS api_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_FillGroupObjectProperties");
    NAV_LOG_ENTRY();

    NAV_Plugin_INT_FillGroupBaseProperties(
                                list_type,
                                pSearch_ssn,
                                requested_indx,
                                pGsa_result);

    api_status = GSA_PARAMMGR_API_ParameterBagCreateEx(
                                        &pGsa_result->elem.group_info.extended_info,
                                                       GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD);
    if(api_status == GSA_API_STATUS_OK)
    {
        NAV_Plugin_INT_FillGroupExtendedProperties(list_type, pSearch_ssn, requested_indx, pGsa_result);
    }
    else
    {
        NAV_LOG_CRITICAL((
                NAV_TRACE_INFO_CRITICAL,
                "GSA_PARAMMGR_API_ParameterBagCreateEx has failed\n"));
    }

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Check_GroupProperty
*
******************************************************************************/
/*!
*  \brief: This function parses the received XML response and identifies the
*          result element type based on the 'GroupType' UPNP property value.
*
*  \param[in]   : NAV_SRH_PGN_SSN_LIST_TYPE : Navigator Plugin result list type
*  \param[in]   : NAV_SRH_PGN_SEARCH_SESSION*: Pointer to Nav Plugin Search session
*  \param[in]   : NAVT_ULONG requested_index value
*
*  \return  GSA_RESULT_ELEMENT_TYPE: GSA Result Element value i.e. Group/DVR
*
******************************************************************************/
static GSA_RESULT_ELEMENT_TYPE NAV_Plugin_Check_GroupProperty(
                            NAV_IN NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                            NAV_IN  NAVT_ULONG requested_indx)
{/*ULive01505195*/
    NAVT_REQUESTED_DATA_TYPES property_data = {0};
    GSA_RESULT_ELEMENT_TYPE result_elem_type = GSA_RESULT_ELEM_TYPE_UNDEF;
    NAV_SRH_PGN_LIST_INFO* plist_info = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Check_GroupProperty");
    NAV_LOG_ENTRY();

    plist_info = NAV_Plugin_INT_GetListInfoPtr(list_type, pSearch_ssn);

    if(plist_info)
    {
#ifndef NAV_MRDVR_NON_GROUP_TYPE_LISTING
        NAVTOOLS_API_GetParameter_AtIndex(
                            (NAVT_ULONG)plist_info->mem_handle,
                            requested_indx,
                            1,
                            PARAM_TYPE_GROUP_TYPE,
                            DATATYPE_ULONG,
                            &property_data);

        if(property_data.ulong_value == 0)
        {
            result_elem_type = GSA_RESULT_ELEM_TYPE_DVR_EVENT;
        }
        else
        {
            result_elem_type = GSA_RESULT_ELEM_TYPE_GROUP_CONTENT;
        }
#else
        NAVTOOLS_API_GetParameter_AtIndex(
                            (NAVT_ULONG)plist_info->mem_handle,
                            requested_indx,
                            1,
                            PARAM_TYPE_IS_COLLAPSED,
                            DATATYPE_BOOL,
                            &property_data);

        if(property_data.bool_value == NAVT_FALSE)
        {
            result_elem_type = GSA_RESULT_ELEM_TYPE_DVR_EVENT;
        }
        else
        {
            result_elem_type = GSA_RESULT_ELEM_TYPE_GROUP_CONTENT;
        }

#endif

        NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "After reading PARAM_TYPE_GROUP_TYPE, result element to be set is[%d]\n",
                result_elem_type));
    }

    NAV_LOG_EXIT();

    return result_elem_type;
}

/***********MEDIASHARE SPECIFIC RESULT PROCESSING FUNCTIONS START********************/
/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_FillNavExtendedPropertiesFromObject
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_Util_FillNavExtendedPropertiesFromObject(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_OBJECT* pNav_obj,
                                            NAV_OUT GSA_RESULT_EXT_FIELD_PARAMETER_BAG* pext_Bag)
{
    GSA_API_STATUS api_status;
    SYSTEM_STATUS sys_status;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    GSA_PARAMETER_BAG_PARAMETER param;
    GSA_SYSTEM_LOCATOR locator_handle;
    GSA_LOCATOR locator_info;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Util_FillNavExtendedPropertiesFromObject");
    NAV_LOG_ENTRY();

    do
    {
        api_status = GSA_PARAMMGR_API_ParameterBagCreateEx(
                                            pext_Bag,
                                            GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD);
        if(GSA_API_STATUS_OK != api_status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "GSA_PARAMMGR_API_ParameterBagCreate for result item FAILURE"));
            break;
        }

        if(strlen((char*)pNav_obj->parent_id) != 0)
        {
            /*Set Parent ID*/
            param.type                       = GSA_RESULT_PARAM_TYPE_DLNA_PARENT_ID;
            param.validity                   = GSA_PARAMETER_VALID;
            param.sources                    = GSA_SEARCH_SOURCE_DLNA;
            param.data.string_data.string_type       = GSA_STRING_TYPE_SYSTEM_STRING;

            sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->parent_id,
                                            strlen((char*)pNav_obj->parent_id),
                                            SYSTEMSTRING_ENCODING_UTF8,
                                            SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                            (int)TRUE,
                                            &param.data.string_data.string.system_string);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "SYSTEMSTRING_Create for NAV object parent ID : FAILURE"));
                break;
            }

            api_status = GSA_PARAMMGR_API_ParameterBagSetParameter( *pext_Bag,
                                                                    &param,
                                                                      1 );
            SYSTEMSTRING_Destroy(param.data.string_data.string.system_string);
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "NAV object doesnot hold any parent ID"));
        }


        /*Set rating*/
        param.type                       = GSA_PARAM_TYPE_SEARCH_CRITERIA_ADULT;
        param.validity                   = GSA_PARAMETER_VALID;
        param.sources                    = GSA_SEARCH_SOURCE_DLNA;
        param.data.int_value             = (int)pNav_obj->rating;

        api_status = GSA_PARAMMGR_API_ParameterBagSetParameter( *pext_Bag,
                                                                &param,
                                                                  1 );



        /*Set ICON URL*/
        if(strlen((char*)pNav_obj->icon) != 0)
        {
            int_status = NAV_Plugin_Util_GenerateSystemLocatorforItem(
                                                        pNav_obj->icon,
                                                        &locator_handle);

            if(int_status != NAV_PGN_STATUS_OK)
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "SYSTEMSTRING_Create for NAV object ID : FAILURE"));
            }
            else
            {
                param.type                       = GSA_RESULT_PARAM_TYPE_ICON_URL;
                param.validity                   = GSA_PARAMETER_VALID;
                param.sources                    = GSA_SEARCH_SOURCE_DLNA;
                param.data.aggr_data.data_len    = sizeof(GSA_LOCATOR);
                param.data.aggr_data.pData       = &locator_info;

                ((GSA_LOCATOR*)(param.data.aggr_data.pData))->type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
                ((GSA_LOCATOR*)(param.data.aggr_data.pData))->locator.locator_handle = locator_handle;


                api_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                                      *pext_Bag,
                                                                      &param,
                                                                          1 );

                (void)SYSTEMLOCATOR_Delete(locator_handle);
            }
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "NAV object doesnot hold any ICON URL"));
        }
    }while(0);

    NAV_LOG_EXIT();
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_FillNavExtendedProperties
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_Util_FillNavExtendedProperties(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_ITEM* pNav_obj,
                                            NAV_OUT GSA_RESULT_EXT_FIELD_PARAMETER_BAG* pext_Bag)
{
    GSA_API_STATUS api_status;
    SYSTEM_STATUS sys_status;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    GSA_PARAMETER_BAG_PARAMETER param;
    GSA_SYSTEM_LOCATOR locator_handle;
    GSA_LOCATOR   locator_info;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Util_FillNavExtendedProperties");
    NAV_LOG_ENTRY();

    do
    {
        api_status = GSA_PARAMMGR_API_ParameterBagCreateEx(
                                            pext_Bag,
                                            GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD);
        if(GSA_API_STATUS_OK != api_status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "GSA_PARAMMGR_API_ParameterBagCreate for result item FAILURE"));
            break;
        }

        if(strlen((char*)pNav_obj->object.parent_id) != 0)
        {
            /*Set Parent ID*/
            param.type                       = GSA_RESULT_PARAM_TYPE_DLNA_PARENT_ID;
            param.validity                   = GSA_PARAMETER_VALID;
            param.sources                    = GSA_SEARCH_SOURCE_DLNA;
            param.data.string_data.string_type       = GSA_STRING_TYPE_SYSTEM_STRING;

            sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->object.parent_id,
                                            strlen((char*)pNav_obj->object.parent_id),
                                            SYSTEMSTRING_ENCODING_UTF8,
                                            SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                            (int)TRUE,
                                            &param.data.string_data.string.system_string);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "SYSTEMSTRING_Create for NAV object parent ID : FAILURE"));
                break;
            }

            api_status = GSA_PARAMMGR_API_ParameterBagSetParameter( *pext_Bag,
                                                                    &param,
                                                                      1 );

            SYSTEMSTRING_Destroy(param.data.string_data.string.system_string);
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "NAV object doesnot hold any parent ID"));
        }




        /*Set rating*/
        param.type                       = GSA_PARAM_TYPE_SEARCH_CRITERIA_ADULT;
        param.validity                   = GSA_PARAMETER_VALID;
        param.sources                    = GSA_SEARCH_SOURCE_DLNA;
        param.data.int_value             = (int)pNav_obj->object.rating;

        api_status = GSA_PARAMMGR_API_ParameterBagSetParameter( *pext_Bag,
                                                                &param,
                                                                  1 );


        if(strlen((char*)pNav_obj->albumArtURI) != 0)
        {
            /*Set Thumbnail*/
            int_status = NAV_Plugin_Util_GenerateSystemLocatorforItem(
                                                        pNav_obj->albumArtURI,
                                                        &locator_handle);
            if(int_status != NAV_PGN_STATUS_OK)
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "NAV_Plugin_Util_GenerateSystemLocatorforItem for NAV object thumbnail: FAILURE"));
            }
            else
            {
                param.type                       = GSA_RESULT_PARAM_TYPE_ALBUMART_URL;
                param.validity                   = GSA_PARAMETER_VALID;
                param.sources                    = GSA_SEARCH_SOURCE_DLNA;
                param.data.aggr_data.data_len    = sizeof(GSA_LOCATOR);
                param.data.aggr_data.pData       = &locator_info;

                ((GSA_LOCATOR*)(param.data.aggr_data.pData))->type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
                ((GSA_LOCATOR*)(param.data.aggr_data.pData))->locator.locator_handle = locator_handle;

                api_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                                   *pext_Bag,
                                                                   &param,
                                                                       1 );
                (void)SYSTEMLOCATOR_Delete(locator_handle);
            }
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "NAV object doesnot hold any THUMBNAIL URL"));
        }


        if(strlen((char*)pNav_obj->object.icon) != 0)
        {
            /*Set ICON URL*/
            int_status = NAV_Plugin_Util_GenerateSystemLocatorforItem(
                                                        pNav_obj->object.icon,
                                                        &locator_handle);

            if(int_status != NAV_PGN_STATUS_OK)
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "SYSTEMSTRING_Create for NAV object ID : FAILURE"));
            }
            else
            {
                param.type                       = GSA_RESULT_PARAM_TYPE_ICON_URL;
                param.validity                   = GSA_PARAMETER_VALID;
                param.sources                    = GSA_SEARCH_SOURCE_DLNA;
                param.data.aggr_data.data_len    = sizeof(GSA_LOCATOR);
                param.data.aggr_data.pData       = &locator_info;

                ((GSA_LOCATOR*)(param.data.aggr_data.pData))->type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
                ((GSA_LOCATOR*)(param.data.aggr_data.pData))->locator.locator_handle = locator_handle;

                api_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                                                                      *pext_Bag,
                                                                      &param,
                                                                          1 );
                (void)SYSTEMLOCATOR_Delete(locator_handle);
            }
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "NAV object doesnot hold any ICON URL"));
        }

    }while(0);

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_GenerateDLNAObjectLocatorforItem
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_Util_GenerateDLNAObjectLocatorforItem(
                                                NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                NAV_OUT GSA_LOCATOR* pLocator,
                                                NAV_IN  NAV_UPNP_CDS_ITEM* pNav_obj)
{
    SYSTEM_STATUS sys_status;
    GSA_DLNA_OBJECT_LOCATOR* pObj = NULL;
    NAV_SRH_PGN_INSTANCE* pgn_instance = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Util_GenerateDLNAObjectLocatorforItem");
    NAV_LOG_ENTRY();

    pgn_instance = pSearch_ssn->pgn_instance_handle;

    pLocator->type = GSA_LOCATOR_TYPE_DLNA_OBJECT;
    pLocator->locator.aggr_id.data_len = sizeof(GSA_DLNA_OBJECT_LOCATOR);

    pLocator->locator.aggr_id.pData = (GSA_DLNA_OBJECT_LOCATOR*)GSA_PLUGINMGR_API_GetMemory(
                                                                GSA_MEM_GSA_DLNA_OBJECT_LOCATOR,
                                                                1);

    if(pLocator->locator.aggr_id.pData != NULL)
    {
        pObj = (GSA_DLNA_OBJECT_LOCATOR*)pLocator->locator.aggr_id.pData;

        pObj->object_id.string_type  = GSA_STRING_TYPE_SYSTEM_STRING;
        sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->object.id,
                                        strlen((char*)pNav_obj->object.id),
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                        (int)TRUE,
                                        &pObj->object_id.string.system_string);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "SYSTEMSTRING_Create for NAV object ID : FAILURE"));
        }

        pObj->server_udn.string_type  = GSA_STRING_TYPE_SYSTEM_STRING;

        if(pgn_instance->pgn_prop.server_udn != NULL)
        {
            sys_status = SYSTEMSTRING_Create((uint8_t*)pgn_instance->pgn_prop.server_udn,
                                            strlen(pgn_instance->pgn_prop.server_udn),
                                            SYSTEMSTRING_ENCODING_UTF8,
                                            SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                            (int)TRUE,
                                            &pObj->server_udn.string.system_string);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "SYSTEMSTRING_Create for NAV result control URL : FAILURE"));
            }
        }
    }

    NAV_LOG_EXIT();
}





/****************************************************************************
*
*  Function Name : NAV_Plugin_Util_GenerateDLNAObjectLocator
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_Util_GenerateDLNAObjectLocatorforObject(
                                                NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                NAV_OUT GSA_LOCATOR* pLocator,
                                                NAV_IN  NAV_UPNP_CDS_OBJECT* pNav_obj)
{
    SYSTEM_STATUS sys_status;
    GSA_DLNA_OBJECT_LOCATOR* pObj = NULL;
    NAV_SRH_PGN_INSTANCE* pgn_instance = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavContainerTOGsaContainer");
    NAV_LOG_ENTRY();

    pgn_instance = pSearch_ssn->pgn_instance_handle;

    pLocator->type = GSA_LOCATOR_TYPE_DLNA_OBJECT;
    pLocator->locator.aggr_id.data_len = sizeof(GSA_DLNA_OBJECT_LOCATOR);

    pLocator->locator.aggr_id.pData = (GSA_DLNA_OBJECT_LOCATOR*)GSA_PLUGINMGR_API_GetMemory(
                                                                GSA_MEM_GSA_DLNA_OBJECT_LOCATOR,
                                                                1);

    if(pLocator->locator.aggr_id.pData != NULL)
    {
        pObj = (GSA_DLNA_OBJECT_LOCATOR*)pLocator->locator.aggr_id.pData;

        pObj->object_id.string_type  = GSA_STRING_TYPE_SYSTEM_STRING;
        sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->id,
                                        strlen((char*)pNav_obj->id),
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                        (int)TRUE,
                                        &pObj->object_id.string.system_string);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "SYSTEMSTRING_Create for NAV object ID : FAILURE"));
        }

        pObj->server_udn.string_type  = GSA_STRING_TYPE_SYSTEM_STRING;

        if(pgn_instance->pgn_prop.server_udn != NULL)
        {
            sys_status = SYSTEMSTRING_Create((uint8_t*)pgn_instance->pgn_prop.server_udn,
                                            strlen(pgn_instance->pgn_prop.server_udn),
                                            SYSTEMSTRING_ENCODING_UTF8,
                                            SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                            (int)TRUE,
                                            &pObj->server_udn.string.system_string);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "SYSTEMSTRING_Create for NAV result control URL : FAILURE"));
            }
        }
    }

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavContainerTOGsaContainer
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavContainerTOGsaContainer(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_CONTAINER* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_CONTAINER* pContainer)
{
    SYSTEM_STATUS sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavContainerTOGsaContainer");
    NAV_LOG_ENTRY();

    pContainer->result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->object.title,
                                    strlen((char*)pNav_obj->object.title),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pContainer->result_name.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result title : FAILURE"));
    }

    pContainer->sort_name.string_type  = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->object.title,
                                    strlen((char*)pNav_obj->object.title),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pContainer->sort_name.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result title : FAILURE"));
    }


    pContainer->child_count = (uint32_t)pNav_obj->child_count;
    pContainer->searchable = (uint32_t)pNav_obj->searchable;

    NAV_Plugin_Util_GenerateDLNAObjectLocatorforObject(
                                            pSearch_ssn,
                                            &pContainer->locator,
                                            &pNav_obj->object);

    NAV_Plugin_Util_FillNavExtendedPropertiesFromObject(
                                        pSearch_ssn,
                                        &pNav_obj->object,
                                        &pContainer->extended_info);

    NAV_LOG_EXIT();

}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavStorageFolderTOGsaStorageFolder
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavStorageFolderTOGsaStorageFolder(
                                                NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                NAV_IN  NAV_UPNP_CDS_STORAGE_FOLDER* pNav_obj,
                                                NAV_OUT GSA_RESULT_ELEMENT_DLNA_STORAGE_FOLDER* pContainer)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavStorageFolderTOGsaStorageFolder");
    NAV_LOG_ENTRY();

    NAV_Plugin_INT_ConvertFromNavContainerTOGsaContainer(
                                                    pSearch_ssn,
                                                    &pNav_obj->container,
                                                    &pContainer->container_prop);
    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavAlbumTOGsaAlbum
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavAlbumTOGsaAlbum(
                                                    NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                    NAV_IN  NAV_UPNP_CDS_ALBUM* pNav_obj,
                                                    NAV_OUT GSA_RESULT_ELEMENT_DLNA_ALBUM* pContainer)
{
    SYSTEM_STATUS sys_status;


    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavAlbumTOGsaAlbum");
    NAV_LOG_ENTRY();

    pContainer->synopsis.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->description,
                                    strlen((char*)pNav_obj->description),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pContainer->synopsis.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result description : FAILURE"));
    }

    pContainer->date = (uint32_t)NAV_Plugin_Util_ConvertFromStringToUTCDate(pNav_obj->date);

    NAV_Plugin_INT_ConvertFromNavContainerTOGsaContainer(
                                                pSearch_ssn,
                                                &pNav_obj->container,
                                                &pContainer->container_prop);

    NAV_Plugin_Util_FillTime(pContainer->container_prop.extended_info, pNav_obj->time);

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavMusicAlbumTOGsaMusicAlbum
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavMusicAlbumTOGsaMusicAlbum(
                                                    NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                    NAV_IN  NAV_UPNP_CDS_MUSIC_ALBUM* pNav_obj,
                                                    NAV_OUT GSA_RESULT_ELEMENT_DLNA_MUSIC_ALBUM* pContainer)
{
    SYSTEM_STATUS sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavMusicAlbumTOGsaMusicAlbum");
    NAV_LOG_ENTRY();

    pContainer->nb_artists = 1;
    pContainer->pArtists = (GSA_RESULT_STRING*)GSA_PLUGINMGR_API_GetMemory(
                                                            GSA_MEM_GSA_RESULT_STRING_TYPE,
                                                            pContainer->nb_artists);

    pContainer->pArtists[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->artist,
                                    strlen((char*)pNav_obj->artist),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pContainer->pArtists[0].string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result artist : FAILURE"));
    }

    NAV_Plugin_INT_ConvertFromNavAlbumTOGsaAlbum(
                                            pSearch_ssn,
                                            &pNav_obj->album,
                                            &pContainer->album_prop);
    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavPhotoAlbumTOGsaPhotoAlbum
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavPhotoAlbumTOGsaPhotoAlbum(
                                                NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                NAV_IN  NAV_UPNP_CDS_PHOTO_ALBUM* pNav_obj,
                                                NAV_OUT GSA_RESULT_ELEMENT_DLNA_PHOTO_ALBUM* pContainer)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavPhotoAlbumTOGsaPhotoAlbum");
    NAV_LOG_ENTRY();

    NAV_Plugin_INT_ConvertFromNavAlbumTOGsaAlbum(
                                            pSearch_ssn,
                                            &pNav_obj->album,
                                            &pContainer->album_prop);
    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavPlylistContainerTOGsaPlylistContainer
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavPlylistContainerTOGsaPlylistContainer(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_PLAYLIST_CONTAINER* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_PLAYLIST_CONTAINER* pContainer)
{
    SYSTEM_STATUS sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavPlylistContainerTOGsaPlylistContainer");
    NAV_LOG_ENTRY();

    pContainer->synopsis.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->description,
                                    strlen((char*)pNav_obj->description),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pContainer->synopsis.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result description : FAILURE"));
    }


    pContainer->nb_artists = 1;
    pContainer->pArtists = (GSA_RESULT_STRING*)GSA_PLUGINMGR_API_GetMemory(
                                                        GSA_MEM_GSA_RESULT_STRING_TYPE,
                                                        pContainer->nb_artists);

    pContainer->pArtists[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->artist,
                                    strlen((char*)pNav_obj->artist),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pContainer->pArtists[0].string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result artist : FAILURE"));
    }

    pContainer->date = (uint32_t)NAV_Plugin_Util_ConvertFromStringToUTCDate(pNav_obj->date);

    NAV_Plugin_INT_ConvertFromNavContainerTOGsaContainer(
                                                    pSearch_ssn,
                                                    &pNav_obj->container,
                                                    &pContainer->container_prop);

    NAV_Plugin_Util_FillTime(pContainer->container_prop.extended_info, pNav_obj->time);
    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavMusicAtristTOGsaMusicArtist
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavMusicAtristTOGsaMusicArtist(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_MUSIC_ARTIST* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_MUSIC_ARTIST* pMusicAtrist)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavMusicAtristTOGsaMusicArtist");
    NAV_LOG_ENTRY();

    pMusicAtrist->artist_discography_URI.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;

    (void)NAV_Plugin_Util_GenerateSystemLocatorforItem(
                                (uint8_t*)pNav_obj->artist_discography_uri,
                                 &pMusicAtrist->artist_discography_URI.locator.locator_handle);



    NAV_Plugin_INT_ConvertFromNavContainerTOGsaContainer(
                                                    pSearch_ssn,
                                                    &pNav_obj->person.container,
                                                    &pMusicAtrist->container_prop);
    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavPersonTOGsaPerson
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavPersonTOGsaPerson(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_PERSON* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_PERSON* pPerson)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavPersonTOGsaPerson");
    NAV_LOG_ENTRY();

    NAV_Plugin_INT_ConvertFromNavContainerTOGsaContainer(
                                                pSearch_ssn,
                                                &pNav_obj->container,
                                                &pPerson->container_prop);
    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavGenreTOGsaGenre
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavGenreTOGsaGenre(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_GENRE* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_GENRE* pGenre)
{
    SYSTEM_STATUS sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavGenreTOGsaGenre");
    NAV_LOG_ENTRY();

    pGenre->description.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->description,
                                    strlen((char*)pNav_obj->description),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pGenre->description.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result description : FAILURE"));
    }


    NAV_Plugin_INT_ConvertFromNavContainerTOGsaContainer(
                                                pSearch_ssn,
                                                &pNav_obj->container,
                                                &pGenre->container_prop);
    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavMusicGenreTOGsaMusicGenre
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavMusicGenreTOGsaMusicGenre(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_MUSIC_GENRE* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_MUSIC_GENRE* pGenre)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavMusicGenreTOGsaMusicGenre");
    NAV_LOG_ENTRY();

    NAV_Plugin_INT_ConvertFromNavGenreTOGsaGenre(
                                                pSearch_ssn,
                                                &pNav_obj->genre,
                                                &pGenre->genre_prop);
    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavMovieGenreTOGsaMovieGenre
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavMovieGenreTOGsaMovieGenre(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_MOVIE_GENRE* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_MOVIE_GENRE* pGenre)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavMovieGenreTOGsaMovieGenre");
    NAV_LOG_ENTRY();

    NAV_Plugin_INT_ConvertFromNavGenreTOGsaGenre(
                                                pSearch_ssn,
                                                &pNav_obj->genre,
                                                &pGenre->genre_prop);
    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavPersonTOGsaPerson
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavStorageSysTOGsaStorageSys(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_STORAGE_SYSTEM* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_STORAGE_SYSTEM* pStorage)
{
    SYSTEM_STATUS sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavPersonTOGsaPerson");
    NAV_LOG_ENTRY();

    pStorage->stroageMedium.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->storage_medium,
                                    strlen((char*)pNav_obj->storage_medium),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pStorage->stroageMedium.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result description : FAILURE"));
    }



    NAV_Plugin_INT_ConvertFromNavContainerTOGsaContainer(
                                                pSearch_ssn,
                                                &pNav_obj->container,
                                                &pStorage->container_prop);

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavStorageVolTOGsaStorageVol
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavStorageVolTOGsaStorageVol(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_STORAGE_VOLUME* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_STORAGE_VOLUME* pStorage)
{
    SYSTEM_STATUS sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavStorageVolTOGsaStorageVol");
    NAV_LOG_ENTRY();

    pStorage->stroageMedium.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->storage_medium,
                                    strlen((char*)pNav_obj->storage_medium),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pStorage->stroageMedium.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result description : FAILURE"));
    }



    NAV_Plugin_INT_ConvertFromNavContainerTOGsaContainer(
                                                pSearch_ssn,
                                                &pNav_obj->container,
                                                &pStorage->container_prop);
    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavTexttemtTOGsaTextItem
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavTexttemtTOGsaTextItem(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_TEXT_ITEM* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_TEXT_ITEM* pItem_result)
{
    SYSTEM_STATUS sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavTexttemtTOGsaTextItem");
    NAV_LOG_ENTRY();

    pItem_result->result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->item.object.title,
                                    strlen((char*)pNav_obj->item.object.title),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pItem_result->result_name.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result title : FAILURE"));
    }

    pItem_result->sort_name.string_type  = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->item.object.title,
                                    strlen((char*)pNav_obj->item.object.title),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pItem_result->sort_name.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result title : FAILURE"));
    }

    pItem_result->synopsis.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->description,
                                    strlen((char*)pNav_obj->description),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pItem_result->synopsis.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result description : FAILURE"));
    }

    pItem_result->nb_authors = 1;
    pItem_result->pAuthor = (GSA_RESULT_STRING*)GSA_PLUGINMGR_API_GetMemory(
                                                            GSA_MEM_GSA_RESULT_STRING_TYPE,
                                                            pItem_result->nb_authors);
    pItem_result->pAuthor[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->author,
                                    strlen((char*)pNav_obj->author),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pItem_result->pAuthor[0].string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result author : FAILURE"));
    }


    /*pItem_result->parental_rating_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->rating,
                                    strlen(pNav_obj->rating),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    TRUE,
                                    &pItem_result->parental_rating_string.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result rating : FAILURE"));
    }*/

    NAV_Plugin_Util_GenerateDLNAObjectLocatorforItem(
                                        pSearch_ssn,
                                        &pItem_result->locator,
                                        &pNav_obj->item);

    pItem_result->date = (uint32_t)NAV_Plugin_Util_ConvertFromStringToUTCDate(pNav_obj->date);

    NAV_Plugin_Util_FillNavExtendedProperties(
                                        pSearch_ssn,
                                        &pNav_obj->item,
                                        &pItem_result->extended_info);


    NAV_Plugin_Util_FillTime(pItem_result->extended_info, pNav_obj->time);
    NAV_LOG_EXIT();

}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavPlaylistItemtTOGsaPlaylistItem
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavPlaylistItemtTOGsaPlaylistItem(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_PLAYLIST_ITEM* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_PLAYLIST_ITEM* pItem_result)
{
    SYSTEM_STATUS sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavPlaylistItemtTOGsaPlaylistItem");
    NAV_LOG_ENTRY();

    pItem_result->result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->item.object.title,
                                    strlen((char*)pNav_obj->item.object.title),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pItem_result->result_name.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result title : FAILURE"));
    }

    pItem_result->sort_name.string_type  = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->item.object.title,
                                    strlen((char*)pNav_obj->item.object.title),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pItem_result->sort_name.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result title : FAILURE"));
    }

    pItem_result->synopsis.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->description,
                                    strlen((char*)pNav_obj->description),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pItem_result->synopsis.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result description : FAILURE"));
    }

    pItem_result->nb_genres = 1;
    pItem_result->pGenres = (GSA_RESULT_STRING*)GSA_PLUGINMGR_API_GetMemory(
                                                        GSA_MEM_GSA_RESULT_STRING_TYPE,
                                                        pItem_result->nb_genres);

    pItem_result->pGenres[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->genre,
                                    strlen((char*)pNav_obj->genre),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pItem_result->pGenres[0].string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result genre : FAILURE"));
    }

    pItem_result->nb_artists = 1;
    pItem_result->pArtists = (GSA_RESULT_STRING*)GSA_PLUGINMGR_API_GetMemory(
                                                        GSA_MEM_GSA_RESULT_STRING_TYPE,
                                                        pItem_result->nb_artists);
    pItem_result->pArtists[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->artist,
                                    strlen((char*)pNav_obj->artist),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pItem_result->pArtists[0].string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result artist : FAILURE"));
    }


    pItem_result->date = (uint32_t)NAV_Plugin_Util_ConvertFromStringToUTCDate(pNav_obj->date);

    NAV_Plugin_Util_GenerateDLNAObjectLocatorforItem(
                                        pSearch_ssn,
                                        &pItem_result->locator,
                                        &pNav_obj->item);

    NAV_Plugin_Util_FillNavExtendedProperties(
                                        pSearch_ssn,
                                        &pNav_obj->item,
                                        &pItem_result->extended_info);

    NAV_Plugin_Util_FillTime(pItem_result->extended_info, pNav_obj->time);

    NAV_LOG_EXIT();

}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavVideoTOGsaVideo
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavVideoTOGsaVideo(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_VIDEO_ITEM* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET* pVideo_result)
{
    SYSTEM_STATUS sys_status;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavVideoTOGsaVideo");
    NAV_LOG_ENTRY();

    pVideo_result->result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->item.object.title,
                                    strlen((char*)pNav_obj->item.object.title),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pVideo_result->result_name.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result title : FAILURE"));
    }

    pVideo_result->sort_name.string_type  = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->item.object.title,
                                    strlen((char*)pNav_obj->item.object.title),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pVideo_result->sort_name.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result title : FAILURE"));
    }

    /*ASK how to set seroes name*/
    /*pVideo_result->series_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    pVideo_result->series_name.string.system_string = NULL;*/

    pVideo_result->nb_directors = 1;
    pVideo_result->pDirectors = (GSA_RESULT_STRING*)GSA_PLUGINMGR_API_GetMemory(
                                                                GSA_MEM_GSA_RESULT_STRING_TYPE,
                                                                pVideo_result->nb_directors);
    pVideo_result->pDirectors[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->director,
                                    strlen((char*)pNav_obj->director),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pVideo_result->pDirectors[0].string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result director : FAILURE"));
    }

    pVideo_result->nb_actors = 1;
    pVideo_result->pActors = (GSA_RESULT_STRING*)GSA_PLUGINMGR_API_GetMemory(
                                                                GSA_MEM_GSA_RESULT_STRING_TYPE,
                                                                pVideo_result->nb_actors);
    pVideo_result->pActors[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->actor,
                                    strlen((char*)pNav_obj->actor),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pVideo_result->pActors[0].string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result actor : FAILURE"));
    }


    pVideo_result->nb_genres = 1;
    pVideo_result->pGenres = (GSA_RESULT_STRING*)GSA_PLUGINMGR_API_GetMemory(
                                                                GSA_MEM_GSA_RESULT_STRING_TYPE,
                                                                pVideo_result->nb_genres);
    pVideo_result->pGenres[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->genre,
                                    strlen((char*)pNav_obj->genre),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pVideo_result->pGenres[0].string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result genre : FAILURE"));
    }

    /*ASK how to set episode
    pVideo_result->episode = someval;*/
    pVideo_result->thumbnail.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;

    int_status = NAV_Plugin_Util_GenerateSystemLocatorforItem(
                                        (uint8_t*)pNav_obj->item.albumArtURI,
                                         &pVideo_result->thumbnail.locator.locator_handle);
    if(int_status != NAV_PGN_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMLOCATOR_Create for NAV result albumart URI : FAILURE"));
    }

    pVideo_result->synopsis.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->description,
                                    strlen((char*)pNav_obj->description),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pVideo_result->synopsis.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result description : FAILURE"));
    }

    pVideo_result->duration = (uint32_t)pNav_obj->duration;

    NAV_Plugin_Util_GenerateDLNAObjectLocatorforItem(
                                    pSearch_ssn,
                                    &pVideo_result->locator,
                                    &pNav_obj->item);

    /*ASK how to set below values; how to map ubyte rating to string rating*/
    /*pVideo_result->release_year = something;
    pVideo_result->user_rating = someval;
    pVideo_result->parental_rating_string = someval;
    pVideo_result->session_number = someval;
    pVideo_result->genre = someval;
    pVideo_result->sub_genre = someval;*/

    NAV_LOG_EXIT();

}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavVideoExTOGsaVideoEx
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavVideoExTOGsaVideoEx(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_VIDEO_ITEM* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET_EXT* pVideo_result)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavVideoExTOGsaVideoEx");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_FillNavExtendedProperties(
                                        pSearch_ssn,
                                        &pNav_obj->item,
                                        &pVideo_result->extended_info);

    NAV_Plugin_INT_ConvertFromNavVideoTOGsaVideo(
                                            pSearch_ssn,
                                            pNav_obj,
                                            &pVideo_result->video_asset_prop);

    NAV_LOG_EXIT();
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavVideoMusicCliptTOGsaVideoMusicClip
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavVideoMusicCliptTOGsaVideoMusicClip(
                                    NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                    NAV_IN NAV_UPNP_CDS_MUSIC_VIDEOCLIP* pNav_obj,
                                    NAV_OUT GSA_RESULT_ELEMENT_DLNA_MUSIC_VIDEO_CLIP* pVideo_result)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavVideoMusicCliptTOGsaVideoMusicClip");
    NAV_LOG_ENTRY();

    NAV_Plugin_INT_ConvertFromNavVideoExTOGsaVideoEx(
                                            pSearch_ssn,
                                            &pNav_obj->video_item,
                                            &pVideo_result->video_asset_prop);

    pVideo_result->video_asset_prop.video_asset_prop.date =
                           (uint32_t)NAV_Plugin_Util_ConvertFromStringToUTCDate(
                                                                    pNav_obj->date);

    NAV_Plugin_Util_FillTime(pVideo_result->video_asset_prop.extended_info, pNav_obj->time);

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavVideoBrdcastTOGsaVideoBrdcast
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavVideoBrdcastTOGsaVideoBrdcast(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_VIDEO_BROADCAST* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_VIDEO_BROADCAST* pVideo_result)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavVideoBrdcastTOGsaVideoBrdcast");
    NAV_LOG_ENTRY();

    pVideo_result->channel_Nr = (uint32_t)pNav_obj->channel_number;

    NAV_Plugin_INT_ConvertFromNavVideoExTOGsaVideoEx(
                                            pSearch_ssn,
                                            &pNav_obj->video_item,
                                            &pVideo_result->video_asset_prop);
    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavVideomovieTOGsaVideoMovie
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavVideomovieTOGsaVideoMovie(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_MOVIE* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_MOVIE* pVideo_result)
{
    SYSTEM_STATUS sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavVideomovieTOGsaVideoMovie");
    NAV_LOG_ENTRY();

    pVideo_result->channel_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->channel_name,
                                    strlen((char*)pNav_obj->channel_name),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pVideo_result->channel_name.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result channel name : FAILURE"));
    }


    NAV_Plugin_INT_ConvertFromNavVideoExTOGsaVideoEx(
                                            pSearch_ssn,
                                            &pNav_obj->video_item,
                                            &pVideo_result->video_asset_prop);
    NAV_LOG_EXIT();

}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavImageTOGSAImage
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavImageTOGSAImage(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_IMAGE_ITEM* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET* pImage_result)
{
    SYSTEM_STATUS sys_status;
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavImageTOGSAImage");
    NAV_LOG_ENTRY();

    pImage_result->result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->item.object.title,
                                    strlen((char*)pNav_obj->item.object.title),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pImage_result->result_name.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result title : FAILURE"));
    }

    pImage_result->sort_name.string_type  = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->item.object.title,
                                    strlen((char*)pNav_obj->item.object.title),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pImage_result->sort_name.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result title : FAILURE"));
    }

    pImage_result->date = (uint32_t)NAV_Plugin_Util_ConvertFromStringToUTCDate(pNav_obj->date);

    NAV_Plugin_Util_GenerateDLNAObjectLocatorforItem(
                                    pSearch_ssn,
                                    &pImage_result->locator,
                                    &pNav_obj->item);

    NAV_LOG_EXIT();

}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavImageExTOGSAImageEx
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavImageExTOGSAImageEx(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_IMAGE_ITEM* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET_EXT* pImage_result)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavImageExTOGSAImageEx");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_FillNavExtendedProperties(
                                        pSearch_ssn,
                                        &pNav_obj->item,
                                        &pImage_result->extended_info);

    NAV_Plugin_INT_ConvertFromNavImageTOGSAImage(
                                        pSearch_ssn,
                                        pNav_obj,
                                        &pImage_result->image_asset_prop);

    NAV_Plugin_Util_FillTime(pImage_result->extended_info, pNav_obj->time);


    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavPhotoTOGSAPhoto
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavPhotoTOGSAPhoto(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_PHOTO* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_PHOTO* pPhoto_result)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavPhotoTOGSAPhoto");
    NAV_LOG_ENTRY();

    NAV_Plugin_INT_ConvertFromNavImageExTOGSAImageEx(
                                            pSearch_ssn,
                                            &pNav_obj->image_item,
                                            &pPhoto_result->image_asset_prop);
    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavAudioTOGsaAudio
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavAudioTOGsaAudio(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_AUDIO_ITEM* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET* pAudio_result)
{
    SYSTEM_STATUS sys_status;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavAudioTOGsaAudio");
    NAV_LOG_ENTRY();
    pAudio_result->title.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->item.object.title,
                                    strlen((char*)pNav_obj->item.object.title),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pAudio_result->title.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result title : FAILURE"));
    }

    pAudio_result->sort_name.string_type  = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->item.object.title,
                                    strlen((char*)pNav_obj->item.object.title),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pAudio_result->sort_name.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result title : FAILURE"));
    }


    pAudio_result->composer.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->item.object.creator,
                                    strlen((char*)pNav_obj->item.object.creator),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pAudio_result->composer.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result creator : FAILURE"));
    }

    pAudio_result->nb_albums = 0;
    pAudio_result->pAlbums = NULL;


    pAudio_result->nb_genres = 1;
    pAudio_result->pGenres = (GSA_RESULT_STRING*)GSA_PLUGINMGR_API_GetMemory(GSA_MEM_GSA_RESULT_STRING_TYPE, pAudio_result->nb_genres);
    pAudio_result->pGenres[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->genre,
                                    strlen((char*)pNav_obj->genre),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pAudio_result->pGenres[0].string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result genre : FAILURE"));
    }


    pAudio_result->nb_artists = 1;
    pAudio_result->pArtists = (GSA_RESULT_STRING*)GSA_PLUGINMGR_API_GetMemory(GSA_MEM_GSA_RESULT_STRING_TYPE, pAudio_result->nb_artists);
    pAudio_result->pArtists[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->publisher,
                                    strlen((char*)pNav_obj->publisher),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pAudio_result->pArtists[0].string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result publisher : FAILURE"));
    }


    pAudio_result->nb_songs = 0;
    pAudio_result->pSongs = NULL;

    pAudio_result->album_art.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
    int_status = NAV_Plugin_Util_GenerateSystemLocatorforItem(
                                    (uint8_t*)pNav_obj->item.albumArtURI,
                                    (GSA_SYSTEM_LOCATOR*)(&pAudio_result->album_art.locator.locator_handle));

    if(int_status != NAV_PGN_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMLOCATOR_Create for NAV result albumart URI : FAILURE"));
    }


    pAudio_result->lyrics.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
    pAudio_result->lyrics.locator.locator_handle = SYSTEMLOCATOR_ILLEGAL_HANDLE;

    pAudio_result->duration = (uint32_t)pNav_obj->duration;

    NAV_Plugin_Util_GenerateDLNAObjectLocatorforItem(pSearch_ssn, &pAudio_result->locator, &pNav_obj->item);
    NAV_LOG_EXIT();

}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavAudioExTOGsaAudioEx
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavAudioExTOGsaAudioEx(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_AUDIO_ITEM* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET_EXT* pAudio_result)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavAudioExTOGsaAudioEx");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_FillNavExtendedProperties(
                                        pSearch_ssn,
                                        &pNav_obj->item,
                                        &pAudio_result->extended_info);

    NAV_Plugin_INT_ConvertFromNavAudioTOGsaAudio(
                                            pSearch_ssn,
                                            pNav_obj,
                                            &pAudio_result->audio_asset_prop);
    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavAudBookTOGSAAudBook
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavAudBookTOGSAAudBook(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_AUDIO_BOOK* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_AUDIO_BOOK* pAudio_result)
{

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavAudBookTOGSAAudBook");
    NAV_LOG_ENTRY();

    pAudio_result->audio_asset_prop.audio_asset_prop.date =
                                        (uint32_t)NAV_Plugin_Util_ConvertFromStringToUTCDate(pNav_obj->date);

    NAV_Plugin_INT_ConvertFromNavAudioExTOGsaAudioEx(
                                            pSearch_ssn,
                                            &pNav_obj->audio_item,
                                            &pAudio_result->audio_asset_prop);

    NAV_Plugin_Util_FillTime(pAudio_result->audio_asset_prop.extended_info, pNav_obj->time);

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavAudBrdcastTOGSAAudBrdcast
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavAudBrdcastTOGSAAudBrdcast(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_AUDIO_BROADCAST* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_AUDIO_BROADCAST* pAudio_result)
{
    SYSTEM_STATUS sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavAudBrdcastTOGSAAudBrdcast");
    NAV_LOG_ENTRY();

    /*pAudio_result->channel_Nr = pNav_obj->channel_num;*/

    pAudio_result->radio_band.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->radio_band,
                                    strlen((char*)pNav_obj->radio_band),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pAudio_result->radio_band.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result radioband : FAILURE"));
    }

    pAudio_result->radio_station_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    sys_status = SYSTEMSTRING_Create((uint8_t *)pNav_obj->radio_station_id,
                                    strlen((char*)pNav_obj->radio_station_id),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    SYSTEMLANG_TO_NUMBER('e', 'n', 'g'),
                                    (int)TRUE,
                                    &pAudio_result->radio_station_id.string.system_string);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "SYSTEMSTRING_Create for NAV result radio station ID : FAILURE"));
    }

    NAV_Plugin_INT_ConvertFromNavAudioExTOGsaAudioEx(pSearch_ssn, &pNav_obj->audio_item,
                                                     &pAudio_result->audio_asset_prop);
    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ConvertFromNavMusicTrackTOGSAMusicTrack
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_ConvertFromNavMusicTrackTOGSAMusicTrack(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                            NAV_IN  NAV_UPNP_CDS_MUSIC_TRACK* pNav_obj,
                                            NAV_OUT GSA_RESULT_ELEMENT_DLNA_MUSIC_TRACK* pAudio_result)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ConvertFromNavMusicTrackTOGSAMusicTrack");
    NAV_LOG_ENTRY();
    pAudio_result->audio_asset_prop.audio_asset_prop.date = (uint32_t)NAV_Plugin_Util_ConvertFromStringToUTCDate(pNav_obj->date);
    NAV_Plugin_INT_ConvertFromNavAudioExTOGsaAudioEx(pSearch_ssn,
                                                    &pNav_obj->audio_item,
                                                    &pAudio_result->audio_asset_prop);

    NAV_Plugin_Util_FillTime(pAudio_result->audio_asset_prop.extended_info, pNav_obj->time);

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_CheckSufficientResultsAvailable
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_Plugin_INT_Convert_FromNAVObject_ToGSAObject(
                                                NAV_IN NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                                NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                NAV_IN  NAV_OBJECT* pNav_obj,
                                                NAV_OUT GSA_RESULT_ELEM* pGsa_result)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_Convert_FromNAVObject_ToGSAObject");
    NAV_LOG_ENTRY();
    pGsa_result->type = GSA_RESULT_ELEM_TYPE_DLNA_ASSET;
    pGsa_result->relevancy_score = 0;
    pGsa_result->is_collapsed = (int)FALSE;
    /*pGsa_result->collapsed_info = nothing;*/

    NAV_LOG_LOW_REPORT((
                    NAV_TRACE_INFO_LOW_REPORT,
                    "Result Object type:[%d]",
                    pNav_obj->type));

    switch(pNav_obj->type)
    {
        case CDS_AUDIO_ITEM:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_EXT;
            NAV_Plugin_INT_ConvertFromNavAudioExTOGsaAudioEx(
                                                pSearch_ssn,
                                                (NAV_UPNP_CDS_AUDIO_ITEM*)&pNav_obj->generic_object,
                                                &pGsa_result->elem.dlna_info.dlna.audio_asset_ext);
            break;
        }

        case CDS_MUSIC_TRACK:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_TRACK;
            NAV_Plugin_INT_ConvertFromNavMusicTrackTOGSAMusicTrack(
                                                pSearch_ssn,
                                                (NAV_UPNP_CDS_MUSIC_TRACK*)&pNav_obj->generic_object,
                                                &pGsa_result->elem.dlna_info.dlna.aud_music_track);
            break;
        }

        case CDS_AUDIO_BROADCAST:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_BROADCAST;
            NAV_Plugin_INT_ConvertFromNavAudBrdcastTOGSAAudBrdcast(
                                                pSearch_ssn,
                                                (NAV_UPNP_CDS_AUDIO_BROADCAST*)&pNav_obj->generic_object,
                                                &pGsa_result->elem.dlna_info.dlna.aud_broadcast);
            break;
        }
        case CDS_AUDIO_BOOK:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_BOOK;
            NAV_Plugin_INT_ConvertFromNavAudBookTOGSAAudBook(
                                                pSearch_ssn,
                                                (NAV_UPNP_CDS_AUDIO_BOOK*)&pNav_obj->generic_object,
                                                &pGsa_result->elem.dlna_info.dlna.aud_book);
            break;
        }
        case CDS_VIDEO_ITEM:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_EXT;
            NAV_Plugin_INT_ConvertFromNavVideoExTOGsaVideoEx(
                                                pSearch_ssn,
                                                (NAV_UPNP_CDS_VIDEO_ITEM*)&pNav_obj->generic_object,
                                                &pGsa_result->elem.dlna_info.dlna.video_asset_ext);
            break;
        }
        case CDS_MOVIE:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_MOVIE;
            NAV_Plugin_INT_ConvertFromNavVideomovieTOGsaVideoMovie(
                                                 pSearch_ssn,
                                                 (NAV_UPNP_CDS_MOVIE*)&pNav_obj->generic_object,
                                                 &pGsa_result->elem.dlna_info.dlna.vid_movie);
            break;
        }

        case CDS_VIDEO_BROADCAST:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_BROADCAST;
            NAV_Plugin_INT_ConvertFromNavVideoBrdcastTOGsaVideoBrdcast(
                                             pSearch_ssn,
                                             (NAV_UPNP_CDS_VIDEO_BROADCAST*)&pNav_obj->generic_object,
                                             &pGsa_result->elem.dlna_info.dlna.vid_video_broadcast);
            break;
        }
        case CDS_MUSIC_VIDEOCLIP:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_VIDEO_CLIP;
            NAV_Plugin_INT_ConvertFromNavVideoMusicCliptTOGsaVideoMusicClip(
                                            pSearch_ssn,
                                            (NAV_UPNP_CDS_MUSIC_VIDEOCLIP*)&pNav_obj->generic_object,
                                            &pGsa_result->elem.dlna_info.dlna.vid_music_video_clip);
            break;
        }

        case CDS_IMAGE_ITEM:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_IMAGE_EXT;
            NAV_Plugin_INT_ConvertFromNavImageExTOGSAImageEx(
                                                 pSearch_ssn,
                                                 (NAV_UPNP_CDS_IMAGE_ITEM*)&pNav_obj->generic_object,
                                                 &pGsa_result->elem.dlna_info.dlna.image_asset_ext);
            break;
        }
        case CDS_PHOTO:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_PHOTO;
            NAV_Plugin_INT_ConvertFromNavPhotoTOGSAPhoto(
                                                 pSearch_ssn,
                                                 (NAV_UPNP_CDS_PHOTO*)&pNav_obj->generic_object,
                                                 &pGsa_result->elem.dlna_info.dlna.photo);
            break;
        }
        case CDS_PLAYLIST_ITEM:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_PLAYLIST_ITEM;
            NAV_Plugin_INT_ConvertFromNavPlaylistItemtTOGsaPlaylistItem(
                                             pSearch_ssn,
                                             (NAV_UPNP_CDS_PLAYLIST_ITEM*)&pNav_obj->generic_object,
                                             &pGsa_result->elem.dlna_info.dlna.itm_playlist_item);
            break;
        }

        case CDS_TEXT_ITEM:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_TEXT_ITEM;
            NAV_Plugin_INT_ConvertFromNavTexttemtTOGsaTextItem(
                                             pSearch_ssn,
                                             (NAV_UPNP_CDS_TEXT_ITEM*)&pNav_obj->generic_object,
                                             &pGsa_result->elem.dlna_info.dlna.itm_text_item);
            break;
        }

        case CDS_CONTAINER:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_CONTAINER;
            NAV_Plugin_INT_ConvertFromNavContainerTOGsaContainer(
                                             pSearch_ssn,
                                             (NAV_UPNP_CDS_CONTAINER*)&pNav_obj->generic_object,
                                             &pGsa_result->elem.dlna_info.dlna.container);
            break;
        }

        case CDS_PERSON:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_PERSON;
            NAV_Plugin_INT_ConvertFromNavPersonTOGsaPerson(
                                                 pSearch_ssn,
                                                 (NAV_UPNP_CDS_PERSON*)&pNav_obj->generic_object,
                                                 &pGsa_result->elem.dlna_info.dlna.person);
            break;
        }
        case CDS_MUSIC_ARTIST:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ARTIST;
            NAV_Plugin_INT_ConvertFromNavMusicAtristTOGsaMusicArtist(
                                         pSearch_ssn,
                                         (NAV_UPNP_CDS_MUSIC_ARTIST*)&pNav_obj->generic_object,
                                         &pGsa_result->elem.dlna_info.dlna.person_music_artist);
            break;
        }

        case CDS_PLAYLIST_CONTAINER:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_PLAYLIST_CONTAINER;
            NAV_Plugin_INT_ConvertFromNavPlylistContainerTOGsaPlylistContainer(
                                     pSearch_ssn,
                                     (NAV_UPNP_CDS_PLAYLIST_CONTAINER*)&pNav_obj->generic_object,
                                     &pGsa_result->elem.dlna_info.dlna.cont_playlist_container);
            break;
        }
        case CDS_ALBUM:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_ALBUM;
            NAV_Plugin_INT_ConvertFromNavAlbumTOGsaAlbum(
                                             pSearch_ssn,
                                             (NAV_UPNP_CDS_ALBUM*)&pNav_obj->generic_object,
                                             &pGsa_result->elem.dlna_info.dlna.cont_album);
            break;
        }

        case CDS_PHOTO_ALBUM:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_PHOTO_ALBUM;
            NAV_Plugin_INT_ConvertFromNavPhotoAlbumTOGsaPhotoAlbum(
                                             pSearch_ssn,
                                             (NAV_UPNP_CDS_PHOTO_ALBUM*)&pNav_obj->generic_object,
                                             &pGsa_result->elem.dlna_info.dlna.alb_photo_album);
            break;
        }

        case CDS_MUSIC_ALBUM:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ALBUM;
            NAV_Plugin_INT_ConvertFromNavMusicAlbumTOGsaMusicAlbum(
                                             pSearch_ssn,
                                             (NAV_UPNP_CDS_MUSIC_ALBUM*)&pNav_obj->generic_object,
                                             &pGsa_result->elem.dlna_info.dlna.alb_music_album);
            break;
        }
        case CDS_STORAGE_FOLDER:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_FOLDER;
            NAV_Plugin_INT_ConvertFromNavStorageFolderTOGsaStorageFolder(
                                         pSearch_ssn,
                                         (NAV_UPNP_CDS_STORAGE_FOLDER*)&pNav_obj->generic_object,
                                         &pGsa_result->elem.dlna_info.dlna.cont_storage_folder);
            break;
        }


        case CDS_GENRE:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_GENRE;
            NAV_Plugin_INT_ConvertFromNavGenreTOGsaGenre(
                                         pSearch_ssn,
                                         (NAV_UPNP_CDS_GENRE*)&pNav_obj->generic_object,
                                         &pGsa_result->elem.dlna_info.dlna.cont_genre);
            break;
        }

        case CDS_MUSIC_GENRE:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_GENRE;
            NAV_Plugin_INT_ConvertFromNavMusicGenreTOGsaMusicGenre(
                                         pSearch_ssn,
                                         (NAV_UPNP_CDS_MUSIC_GENRE*)&pNav_obj->generic_object,
                                         &pGsa_result->elem.dlna_info.dlna.cont_music_genre);
            break;
        }

        case CDS_MOVIE_GENRE:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_MOVIE_GENRE;
            NAV_Plugin_INT_ConvertFromNavMovieGenreTOGsaMovieGenre(
                                         pSearch_ssn,
                                         (NAV_UPNP_CDS_MOVIE_GENRE*)&pNav_obj->generic_object,
                                         &pGsa_result->elem.dlna_info.dlna.cont_movie_genre);
            break;
        }

        case CDS_STORAGE_SYSTEM:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_SYSTEM;
            NAV_Plugin_INT_ConvertFromNavStorageSysTOGsaStorageSys(
                                         pSearch_ssn,
                                         (NAV_UPNP_CDS_STORAGE_SYSTEM*)&pNav_obj->generic_object,
                                         &pGsa_result->elem.dlna_info.dlna.cont_storage_system);
            break;
        }

        case CDS_STORAGE_VOLUME:
        {
            pGsa_result->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_VOLUME;
            NAV_Plugin_INT_ConvertFromNavStorageVolTOGsaStorageVol(
                                         pSearch_ssn,
                                         (NAV_UPNP_CDS_STORAGE_VOLUME*)&pNav_obj->generic_object,
                                         &pGsa_result->elem.dlna_info.dlna.cont_storage_vol);
            break;
        }

        default:
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "Some unknown asset is returned in Results; Please check: objtype:[%d]",
                      pNav_obj->type));
            /*Check how to handle this*/
        }

    }

    NAV_LOG_EXIT();
}

/***********MEDIASHARE SPECIFIC RESULT PROCESSING FUNCTIONS END********************/

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ValidateSearchSource
*
******************************************************************************/
/*!
*  \brief:
*
*  \param[in]:
*
*  \param[out]
*
*  \return:
*
******************************************************************************/
BOOLEAN NAV_Plugin_INT_ValidateSearchSource(
                                    NAV_IN  GSA_SEARCH_SOURCE search_source)
{/*CQ01477913*/
    BOOLEAN is_validated = TRUE;
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ValidateSearchSource");

    if((search_source & GSA_SEARCH_SOURCE_DLNA)
            && ((search_source & GSA_SEARCH_SOURCE_DVR) || (search_source & NAV_PLUGIN_GROUP_SOURCE)))
    {
        /*Not supported currently parallel search on both MRDVR and mediashare*/
        NAV_LOG_CAUTION((
                    NAV_TRACE_INFO_CAUTION,
                    "BOTH MEDIASHARE AND MRDVR SEARCH IN A SINGLE SESSION NOT SUPPORTED: search source[%X]",
                    search_source));

        is_validated = FALSE;
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "GSA Search Source:0x%x - ValidateStatus:%d",search_source,is_validated));
    return is_validated;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ValidateServerSource
*
******************************************************************************/
/*!
*  \brief: This function validates the source set in the input server URI.
*          The source for the server URI should be matching with the server type.
*  \param[in]: search_source: The source set in the input server URI.
*              pPgn_instance: The plugin instance for which the vlaidation is to be done.
*  \param[out]: NONE.
*
*  \return: None
*
******************************************************************************/
static BOOLEAN NAV_Plugin_INT_ValidateServerSource(
                                    NAV_IN  GSA_SEARCH_SOURCE search_source,
                                    NAV_IN  NAV_SRH_PGN_INSTANCE* pPgn_instance)
{
    BOOLEAN validate_source_type = FALSE;

    if((pPgn_instance->server_type == NAV_PGN_INSTANCE_MGR_SERVERTYPE_MRDVR)
        && ((search_source & GSA_SEARCH_SOURCE_DVR) || (search_source & GSA_SEARCH_SOURCE_GROUP)))
    {
        validate_source_type = TRUE;
    }
    else if((pPgn_instance->server_type == NAV_PGN_INSTANCE_MGR_SERVERTYPE_MEDIASHARE)
        &&(search_source & GSA_SEARCH_SOURCE_DLNA))
    {
        validate_source_type = TRUE;
    }

    return validate_source_type;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FindMatchInGSAServerInfoList
*
******************************************************************************/
/*!
*  \brief: This function validates the source set in the input server URI.
*          The source for the server URI should be matching with the server type.
*
*  \param[in]: pPgn_instance:         The plugin instance for which the erver URI list
*                                     is provided.
*              pGsa_server_info_list: The input server URI list passed in the GSA parambag.
*
*  \param[out]: pMatched_indx:        The index in the server URI list which has matched
*                                     the plugin iunstance server UDN.
*
*  \return: Match found or not.
*
******************************************************************************/
static BOOLEAN NAV_Plugin_INT_FindMatchInGSAServerInfoList(
                                    NAV_IN  NAV_SRH_PGN_INSTANCE* pPgn_instance,
                                    NAV_IN  GSA_SERVER_INFO_LIST* pGsa_server_info_list,
                                    NAV_OUT NAV_UINT32*       pMatched_indx)
{
    NAV_UINT32 uri_indx = 0;
    GSA_SYSTEM_STRING sysstr_handle = NULL;
    NAV_UINT32 actual_len = 0;
    NAV_UBYTE temp_buf[NAV_MAX_UDN_LEN + 2] = {0};
    BOOLEAN match_found = FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_FindMatchInGSAServerInfoList");
    NAV_LOG_ENTRY();

    /*Loop through the list of search servers*/
    for(uri_indx = 0; uri_indx < (NAV_UINT32)pGsa_server_info_list->num_of_servers; uri_indx++)
    {

        NAV_LOG_HIGH_REPORT((
                    NAV_TRACE_INFO_HIGH_REPORT,
                    "pGsa_server_info_list->server_info_list[uri_indx].search_source = %d \n",
                    pGsa_server_info_list->server_info_list[uri_indx].search_source));

        if((sysstr_handle = pGsa_server_info_list->server_info_list[uri_indx].server_udnurl.string.system_string)
                                                                                            == NULL)
        {
            NAV_LOG_CAUTION((
                        NAV_TRACE_INFO_CAUTION,
                        "Server UDN system_string NULL at index[%d]in GSA parambag",
                        uri_indx));
        }
        else
        {
            if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_GetBytes(
                                            sysstr_handle,
                                            SYSTEMSTRING_ENCODING_UNCHANGED,
                                            NAV_MAX_URI_LEN,
                                            (uint32_t*)&actual_len,
                                            (uint8_t*)temp_buf))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "SYSTEMSTRING_GetBytes from search server URL : FAILURE"));
            }
            else
            {
                temp_buf[actual_len] = '\0';

                NAV_LOG_HIGH_REPORT((
                            NAV_TRACE_INFO_HIGH_REPORT,
                            "pgn udn [%s] input udn [%s]",
                            pPgn_instance->pgn_prop.server_udn,(char*)temp_buf));

                /*Temp buf now contains server UDN provided at index uri_indx*/
                if(strncmp(pPgn_instance->pgn_prop.server_udn, (char*)temp_buf, actual_len) == 0)
                {
                    NAV_LOG_HIGH_REPORT((
                                NAV_TRACE_INFO_HIGH_REPORT,
                                "matched sriaknt pgn udn [%s] input udn [%s]\n",
                                pPgn_instance->pgn_prop.server_udn,(char*)temp_buf));

                    /*Match is found */
                    match_found = TRUE;
                    *pMatched_indx = uri_indx;
                    break;
                }

            }
        }
    }
    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "match_found    =%d\n",
                match_found));

    NAV_LOG_EXIT();

    return match_found;
}




/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_IsPartialResultsReceived
*
******************************************************************************/
/*!
*  \brief: This function checks the recieved rresponse afgainst the GSA search
*          config settings to make the decision of partia results can be notified to GSA.
*
*  \param[in]: psearch_response: The Navigator search response.
*              pPgn_srh_ssn:     The Plugin search session to which the response belongs.
*  \param[out]: None
*  \return: Whether or not partial results are received.
*
******************************************************************************/
BOOLEAN NAV_Plugin_INT_IsPartialResultsReceived(
                            NAV_IN NAV_SEARCH_RESPONSE*        psearch_response,
                            NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pPgn_srh_ssn)
{
    BOOLEAN is_partial_results_rcvd = FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_IsPartialResultsReceived");
    NAV_LOG_ENTRY();

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "Search query results state[%d]",
                pPgn_srh_ssn->search_ssn_state.search_query_state.query_results_state));

    /*NOTE! Always call this function before caching the results*/
    switch(pPgn_srh_ssn->search_ssn_state.search_query_state.query_results_state)
    {
        case NAV_SRH_PGN_RESULTS_STATE_UNDEF:
        {
            if(psearch_response->number_returned
                == (NAV_ULONG)pPgn_srh_ssn->partial_threshold)
            {
                is_partial_results_rcvd = TRUE;
            }
            else
            {
                is_partial_results_rcvd = FALSE;
            }
            break;
        }

        default:
        {
            /*Critical error*/
            NAV_LOG_CRITICAL((
                        NAV_TRACE_INFO_CRITICAL,
                        "Results cannot be recieved while query results state is mot undef or stepping: "
                        "IMPOSSIBLE"));
            break;
        }
    }

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "Partial results received TRUE or FALSE[%d]",
                is_partial_results_rcvd));

    NAV_LOG_EXIT();

    return is_partial_results_rcvd;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_GetListInfoPtr
*
******************************************************************************/
/*!
*  \brief: This fucntion returns the pointer to the list information maintained in
*          search session for the type of list provided.
*  \param[in]: list_type:   Type of list for which the list information is required..
*              pSearch_ssn: The search session at Plugin side to whcih the list belongs.
*
*  \param[out]:
*  \return: Search session list information.
*
******************************************************************************/
static NAV_SRH_PGN_LIST_INFO* NAV_Plugin_INT_GetListInfoPtr(NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                            NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn)
{
    NAV_SRH_PGN_LIST_INFO* plist_info = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_GetListInfoPtr");
    NAV_LOG_ENTRY();

    if(list_type == NAV_SRH_PGN_SSN_LIST_TYPE_SEARCH_NAVLIST)
    {
        plist_info = &pSearch_ssn->nsp_search_navlist;
    }
    else if(list_type == NAV_SRH_PGN_SSN_LIST_TYPE_RETRIEVE_NAVLIST)
    {
        plist_info = &pSearch_ssn->nsp_retrieve_navlist;
    }
    else if(list_type == NAV_SRH_PGN_SSN_LIST_TYPE_CACHE_NAVLIST)
    {
        plist_info = &pSearch_ssn->nsp_cache_navlist;
    }
    else
    {
        NAV_LOG_CRITICAL((
                    NAV_TRACE_INFO_CRITICAL,
                    "List type [%d] not valid; Unexpected results may occur",
                    list_type));
    }

    NAV_LOG_EXIT();

    return plist_info;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_PutResultsFromList_ToDList
*
******************************************************************************/
/*!
*  \brief: This function puts the result in the DLIST from the Navigator search
*          response after doing necessary conversions.
*
*  \param[in]: list_type:   Search / retrieval to which the results belong.
*              pSearch_ssn: The search session at Plugin side for which the
*                           results are received.
*              list_indx:   The start index in the nvaigator search response from where
*                           the results are needed.
*              num_elems:   Number of required results to be put to DLIST.
*  \param[out]: Search session DLIST
*  \return: Success / Failure
*
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_INT_PutResultsFromList_ToDList(
                                                NAV_IN NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                                NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                NAV_IN NAV_UINT32 list_index,
                                                NAV_IN NAV_ULONG num_elems)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAVT_ULONG indx  = 0;
    NAV_OBJECT* pNavlist_ptr;
    SYSTEMUTIL_DLIST_ListNode_t dlist_node = NULL;
    GSA_RESULT_ELEM *pSearch_result_elem = NULL;
    BOOLEAN is_append = TRUE;
    SYSTEM_STATUS sys_status;
    NAV_UINT32 list_start_indx = 0;
    NAV_SRH_PGN_LIST_INFO* plist_info = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_PutResultsFromList_ToDList");
    NAV_LOG_ENTRY();

    do
    {
        plist_info = NAV_Plugin_INT_GetListInfoPtr(list_type, pSearch_ssn);

        if(!plist_info)
        {
            break;
        }

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "NAVLIST; [start index of results[%d], num of results[%d]]"
                        "DLIST; [start index of results[%d], num of results[%d]]"
                        "NEEDED:[start index [%d], num of results[%d]",
                        plist_info->start_indx,
                        plist_info->num_results_rcvd,
                        pSearch_ssn->nsp_dlist_result_info.start_indx,
                        pSearch_ssn->nsp_dlist_result_info.num_results_rcvd,
                        list_index,
                        num_elems));

        pNavlist_ptr = plist_info->mem_handle;
        list_start_indx = plist_info->start_indx;

        /* Need to check whether results have to be added in the end or beginning */
        if(pSearch_ssn->nsp_dlist_result_info.start_indx
            <= list_start_indx)
        {
            if(pSearch_ssn->nsp_dlist_result_info.num_results_rcvd == 0)
            {
                pSearch_ssn->nsp_dlist_result_info.start_indx
                                        = list_start_indx;
            }
            is_append = TRUE;
        }
        else
        {
            pSearch_ssn->nsp_dlist_result_info.start_indx
                                    = list_start_indx;

            is_append = FALSE;
        }

        for(indx = 0; indx < num_elems; indx++)
        {
            pSearch_result_elem = (GSA_RESULT_ELEM*)GSA_API_GetResultElement(
                                                    GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
            if(pSearch_result_elem == NULL)
            {
                NAV_LOG_CRITICAL((
                                NAV_TRACE_INFO_CRITICAL,
                                "MEM ALLOC FAILURE"));
                break;
            }
            memset(pSearch_result_elem, 0x0, sizeof(GSA_RESULT_ELEM));

            if(pSearch_ssn->pgn_instance_handle->server_type == NAV_PGN_INSTANCE_MGR_SERVERTYPE_MRDVR)
            {
                pSearch_result_elem->type = NAV_Plugin_Check_GroupProperty(list_type, pSearch_ssn,  indx);

                if(pSearch_result_elem->type == GSA_RESULT_ELEM_TYPE_GROUP_CONTENT)
                {
                    NAV_Plugin_INT_FillGroupObjectProperties(
                                                        list_type,
                                                        pSearch_ssn,
                                                        indx,
                                                        pSearch_result_elem);
                }
                else if(pSearch_result_elem->type == GSA_RESULT_ELEM_TYPE_DVR_EVENT)
                {

                    NAV_Plugin_INT_FillMRDVRObjectProperties(
                                                        list_type,
                                                        pSearch_ssn,
                                                        indx,
                                                        pSearch_result_elem);
                }
                else
                {
                    break;
                }
            }
            else
            {
                NAV_Plugin_INT_Convert_FromNAVObject_ToGSAObject(
                                                        list_type,
                                                        pSearch_ssn,
                                                        &pNavlist_ptr[indx],
                                                        pSearch_result_elem);
            }


            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                            "Output DLIST MEM Handle: [%x]\n",
                            pSearch_ssn->nsp_dlist_result_info.mem_handle));

            sys_status = SYSTEMUTIL_DLIST_NodeCreate(
                                            &dlist_node,
                                            NAV_Plugin_Mgr_GetPluginContext(),
                                            (void *)pSearch_result_elem);
            if(sys_status != SYSTEMUTIL_STATUS_OK)
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "SYSTEMUTIL_DLIST_NodeCreate: FAILURE: Cant proceed"));
                break;
            }

            NAV_LOG_LOW_REPORT((
                            NAV_TRACE_INFO_LOW_REPORT,
                            "Results to be appended[1], prepend[0]: value:[%d]]",
                            is_append));

            /* Need to check whether results have to be added in the end or beginning */
            if(TRUE == is_append)
            {
                sys_status = SYSTEMUTIL_DLIST_Append(
                                        pSearch_ssn->nsp_dlist_result_info.mem_handle,
                                        dlist_node);
                if(sys_status != SYSTEMUTIL_STATUS_OK)
                {
                    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                                "SYSTEMUTIL_DLIST_Append: FAILURE: Cant proceed: error code[%d]", sys_status));
                    break;
                }

            }
            else
            {
                sys_status = SYSTEMUTIL_DLIST_Prepend(
                                        pSearch_ssn->nsp_dlist_result_info.mem_handle,
                                        dlist_node);
                if(sys_status != SYSTEMUTIL_STATUS_OK)
                {
                    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                                "SYSTEMUTIL_DLIST_Prepend: FAILURE: Cant proceed"));
                    break;
                }
            }

            /*Keep on ioncrementing the number of results in DLIST*/
            pSearch_ssn->nsp_dlist_result_info.num_results_rcvd++;
         }

        if(indx == num_elems)
        {
            /*All items are successfully updated*/
            int_status = NAV_PGN_STATUS_OK;
        }

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "After putting the results from NAVLIST"
                        "DLIST; [start index of results[%d], num of results[%d]]"
                        "return status:[%d]",
                        pSearch_ssn->nsp_dlist_result_info.start_indx,
                        pSearch_ssn->nsp_dlist_result_info.num_results_rcvd,
                        int_status));



    }while(0);

    if(int_status != NAV_PGN_STATUS_OK)
    {
        NAV_Plugin_INT_ResetDListInfo(pSearch_ssn);
    }

    NAV_LOG_EXIT();

    return int_status;
}

/*************************LISTS RELATED FUNCITONS******************************/

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ResetDListInfo
*
******************************************************************************/
/*!
*  \brief: This function releases all memory allocated to DLIST and resets the
*          fields of DLIST information.
*
*  \param[in]: pSearch_ssn: The plugin search session whose DLIST is to be reset.
*  \param[out]: Search session DLIST info
*  \return: None
*
******************************************************************************/
void NAV_Plugin_INT_ResetDListInfo(
                                    NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn)
{
    NAV_ULONG node_indx = 0;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    GSA_RESULT_ELEM *search_result = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ResetDListInfo");
    NAV_LOG_ENTRY();

    pSearch_ssn->nsp_dlist_result_info.start_indx = 0;

    if(pSearch_ssn->nsp_dlist_result_info.mem_handle != NULL)
    {
        for(node_indx = 0;
            node_indx < pSearch_ssn->nsp_dlist_result_info.num_results_rcvd;
            node_indx++)
        {
            sys_status = SYSTEMUTIL_DLIST_RemoveFirst(
                                            pSearch_ssn->nsp_dlist_result_info.mem_handle,
                                            &lnode );
            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                NAV_LOG_CRITICAL((
                                NAV_TRACE_INFO_CRITICAL,
                                "SYSTEMUTIL_DLIST_RemoveFirst failed status = %d",
                                sys_status));
                break;
            }
            search_result = (GSA_RESULT_ELEM *)SYSTEMUTIL_DLIST_NodeGet(lnode);

            if(search_result != NULL)
            {
                GSA_API_DestroyResultElement(search_result, GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
                search_result = NULL;
            }
        }

        SYSTEMUTIL_DLIST_Destroy(pSearch_ssn->nsp_dlist_result_info.mem_handle);
        pSearch_ssn->nsp_dlist_result_info.mem_handle = NULL;
    }

    pSearch_ssn->nsp_dlist_result_info.num_results_rcvd = 0;
    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ResetNAVListMemInfo
*
******************************************************************************/
/*!
*  \brief: This function releases all memory allocated to the list maintaining
*          Navigator response information and resets the fields.
*
*  \param[in]: list_type: Whether search / retrieval.
*              pSearch_ssn: The plugin search session to which the list belongs.
*  \param[out]: Search session list information
*  \return: None
*
******************************************************************************/
void NAV_Plugin_INT_ResetNAVListMemInfo(
                                    NAV_IN NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                    NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn)
{
    NAV_SRH_PGN_LIST_INFO* plist_info = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ResetNAVListMemInfo");
    NAV_LOG_ENTRY();

    plist_info = NAV_Plugin_INT_GetListInfoPtr(list_type, pSearch_ssn);

    if(plist_info)
    {
        if(pSearch_ssn->pgn_instance_handle->server_type == NAV_PGN_INSTANCE_MGR_SERVERTYPE_MEDIASHARE)
        {
            plist_info->mem_handle = NULL;
        }
        else
        {
            plist_info->mem_handle = (void*)NAVT_INVALID_NUM;
        }
    }

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ResetNAVListInfo
*
******************************************************************************/
/*!
*  \brief: This function releases all memory allocated to the list maintaining
*          Navigator response information and resets the fields.
*
*  \param[in]: list_type: Whether search / retrieval.
*              pSearch_ssn: The plugin search session to which the list belongs.
*  \param[out]: Search session list information
*  \return: None
*
******************************************************************************/
void NAV_Plugin_INT_ResetNAVListInfo(
                                    NAV_IN NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                    NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn)
{
    NAV_SRH_PGN_LIST_INFO* plist_info = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ResetNAVListInfo");
    NAV_LOG_ENTRY();

    plist_info = NAV_Plugin_INT_GetListInfoPtr(list_type, pSearch_ssn);

    if(plist_info)
    {
        plist_info->start_indx = 0;
        plist_info->num_results_rcvd = 0;

        if(pSearch_ssn->pgn_instance_handle->server_type == NAV_PGN_INSTANCE_MGR_SERVERTYPE_MEDIASHARE)
        {
            if(plist_info->mem_handle)
            {
                NAV_Plugin_Free(plist_info->mem_handle);
            }
        }
        else
        {
            if((unsigned int)plist_info->mem_handle != NAVT_INVALID_NUM)
            {
                NAVTOOLS_API_DestroyRespHandle((NAVT_ULONG)plist_info->mem_handle);
            }
        }
    }

    NAV_Plugin_INT_ResetNAVListMemInfo(list_type, pSearch_ssn);

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_SetSearchSessionFiledsForQuery
*
******************************************************************************/
/*!
*  \brief: This function sets the search session fields for search / retrieval query.
*          These fields are set to be referred later for some decision making.
*
*  \param[in]: query_type: Whether search / retrieval.
*               pNav_srh_req: Navigator side search request to be sent.
*              pSearch_ssn: The plugin search session for which request is to be sent.
*  \param[out]: Search session fields relevant  to current query.
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_SetSearchSessionFiledsForQuery(
                                        NAV_IN NAV_SRH_PGN_QUERY_TYPE query_type,
                                    NAV_IN NAV_SEARCH_REQUEST* pNav_srh_req,
                                    NAV_IN NAV_SRH_PGN_SEARCH_SESSION  *psearch_session)
{
    if(query_type == NAV_SRH_PGN_QUERY_TYPE_SEARCH)
    {
        /*Maintain this index for repeated retrieve calls in case of retry*/
        psearch_session->current_search_index = (NAV_UINT32)pNav_srh_req->starting_index;
        psearch_session->nsp_search_navlist.mem_handle = pNav_srh_req->application_mem.allocated_memory;
    }
    else
    {

        psearch_session->current_retrieval_index = (NAV_UINT32)pNav_srh_req->starting_index;
        psearch_session->asked_num_results      = (NAV_ULONG)pNav_srh_req->requested_count;
        psearch_session->nsp_retrieve_navlist.mem_handle = pNav_srh_req->application_mem.allocated_memory;
    }

}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FormNAVSrhRequest
*
******************************************************************************/
/*!
*  \brief: This function forms the Navigator side search request by filling in
*          the params required for search.
*
*  \param[in]: pSearch_ssn:    The current search session for which request is to
*                              be sent.
*              req_start_indx: The start index of the required results.
*              req_num_elems:  Number of required result elements,
*  \param[out]:pNav_srh_req:   Navigator search request:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_FormNAVSrhRequest(
                                    NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                    NAV_IN  NAV_UINT32 req_start_indx,
                                    NAV_IN  NAV_UINT32 req_num_elems,
                                    NAV_OUT NAV_SEARCH_REQUEST*  pNav_srh_req)
{
    /*Loss of precision; request is received in uint32_t*/
    /*Form NAV search request*/
    pNav_srh_req->starting_index  = (NAV_USHORT)req_start_indx;
    pNav_srh_req->requested_count = (NAV_USHORT)req_num_elems;

    if(pSearch_ssn->pgn_instance_handle->server_type == NAV_PGN_INSTANCE_MGR_SERVERTYPE_MEDIASHARE)
    {
        pNav_srh_req->application_mem.allocated_memory = (void*)NAV_Plugin_Malloc(req_num_elems * sizeof(NAV_OBJECT));
        pNav_srh_req->application_mem.allocate_size = req_num_elems * sizeof(NAV_OBJECT);
    }
    else
    {
        pNav_srh_req->application_mem.allocated_memory = (void*)NAVT_INVALID_NUM;
        pNav_srh_req->application_mem.allocate_size = 0;
    }
}




/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FormAndSendNAVSearchRequest
******************************************************************************/
/*!
*  \brief: This function forms navigator search request and then calls navigator
*          side API to start search.
*
*  \param[in]: query_type: Whether search or retrieval.
*               psearch_session: The plugin search session for which request is to
*                               be sent.
*               req_start_indx: The start index of the required results.
*               req_num_elems:  Number of results required.
*  \param[out]: None
*  \return: Whether request sent is success / failure.
*
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_INT_FormAndSendNAVSearchRequest(
                                    NAV_SRH_PGN_QUERY_TYPE query_type,
                                    NAV_SRH_PGN_SEARCH_SESSION  *psearch_session,
                                    NAV_UINT32 req_start_indx,
                                    NAV_UINT32 req_num_elems)
{
    NAV_SEARCH_REQUEST nav_srh_req = {0};
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_USER_COOKIE query_user_cookie;
    NAV_SRH_PGN_SSN_LIST_TYPE list_type;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_FormAndSendNAVSearchRequest");
    NAV_LOG_ENTRY();

    do
    {
        query_user_cookie = (NAV_USER_COOKIE)psearch_session->pgn_srh_session_handle;

        NAV_Plugin_Mgr_SetSearchSessionState(psearch_session, NAV_SRH_SSN_STATE_ACTIVE);

        NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "Going to call NAVIGATOR_API_Search for query type[%d]\n",
                query_type));

        if(NAV_PGN_STATUS_OK != NAV_Plugin_INT_FormQueryUserContext( query_type,
                                                                    &query_user_cookie))
        {
            NAV_LOG_WARNING((
                    NAV_TRACE_INFO_WARNING,
                    "Forming the user context to send the request to NAV failed "));
            break;
        }

        /*Either search or retrieve query*/
        if(query_type == NAV_SRH_PGN_QUERY_TYPE_SEARCH)
        {
            list_type = NAV_SRH_PGN_SSN_LIST_TYPE_SEARCH_NAVLIST;
        }
        else
        {
            list_type = NAV_SRH_PGN_SSN_LIST_TYPE_RETRIEVE_NAVLIST;
        }

        /*Release all memory that might have been allocated to previous request*/
        /*Before sending the request make sure all memory is released for the previous request*/
        NAV_Plugin_INT_ResetNAVListInfo(list_type, psearch_session);

        /*Form the NAV search request*/
        NAV_Plugin_INT_FormNAVSrhRequest(
                                    psearch_session,
                                    req_start_indx,
                                    req_num_elems,
                                    &nav_srh_req);

        /*Set search session fields for this query*/
        NAV_Plugin_INT_SetSearchSessionFiledsForQuery(query_type, &nav_srh_req, psearch_session);


        NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "Going to call NAVIGATOR_API_Search for  start index[%d, num of results[%d]\n",
                nav_srh_req.starting_index,
                nav_srh_req.requested_count));

        if(NAV_STATUS_ASYNC  != NAVIGATOR_API_Search(
                                    NAV_Plugin_Mgr_GetNAVSessionHandle(),
                                    psearch_session->nsp_nav_search_parambag,
                                    &nav_srh_req,
                                    (NAV_USER_COOKIE)query_user_cookie))
        {
            NAV_Plugin_INT_ResetNAVListInfo(list_type, psearch_session);
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "NAVIGATOR_API_Search MSG posting has failed"));
        }
        else
        {
            int_status = NAV_PGN_STATUS_OK;
        }
    }while(0);

    NAV_LOG_EXIT();

    return int_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_SetNAVListParams
*
******************************************************************************/
/*!
*  \brief: This function sets the search session params pertaining to the response
*           received.
*
*  \param[in]: list_type: Whether search / retrieval.
*               pSearch_ssn: search session for which the response is received.
*               expected_start_indx: Start index of the results received.
*               num_results: Numbver of result elems received.
*               pResp: Navigator response structure that contains the memory information.
*  \param[out]: Search session search/ retrieval list params set.
*  \return: None
*
******************************************************************************/
void NAV_Plugin_INT_SetNAVListParams(
                                NAV_IN NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                NAV_IN NAV_UINT32 expected_start_indx,
                                NAV_IN NAV_ULONG num_results,
                                NAV_IN NAV_SEARCH_RESPONSE* pResp)
{
    NAV_SRH_PGN_LIST_INFO* plist_info = NULL;

    if(list_type == NAV_SRH_PGN_SSN_LIST_TYPE_SEARCH_NAVLIST)
    {
        plist_info = &pSearch_ssn->nsp_search_navlist;
    }
    else if(list_type == NAV_SRH_PGN_SSN_LIST_TYPE_RETRIEVE_NAVLIST)
    {
        plist_info = &pSearch_ssn->nsp_retrieve_navlist;
    }
    else
    {
        plist_info = &pSearch_ssn->nsp_cache_navlist;
    }

    plist_info->start_indx = expected_start_indx;

    plist_info->num_results_rcvd = num_results;

    if(pSearch_ssn->pgn_instance_handle->server_type == NAV_PGN_INSTANCE_MGR_SERVERTYPE_MRDVR)
    {
        plist_info->mem_handle = (void*)pResp->mrdvr_resp_handle;
    }

}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_GetQueryTypeFromUserContext
*
******************************************************************************/
/*!
*  \brief: This function checks the user context to decide on the query type
*         whetehr search / retrieval.
*
*  \param[in]: user_ctx: User context that is created when request is sent to navigator.
*  \param[out]: None
*  \return: Query type whether search / retrieval.
*
******************************************************************************/
NAV_SRH_PGN_QUERY_TYPE NAV_Plugin_INT_GetQueryTypeFromUserContext(
                                                    NAV_IN NAV_USER_COOKIE user_ctx)
{
    NAV_SRH_PGN_QUERY_TYPE query_type = NAV_SRH_PGN_QUERY_TYPE_UNDEF;

    /*check if typecasting is proper*/
    query_type = (NAV_SRH_PGN_QUERY_TYPE)(((NAV_ULONG)user_ctx & ~NAV_SRH_PGN_QUERY_TYPE_MASK)
                                                        >> NAV_SRH_PGN_QUERY_TYPE_SHIFT);

    return query_type;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FormQueryUserContext
*
******************************************************************************/
/*!
*  \brief: This fucntion forms the user context based on search / retrieval request
*          to be sent down to navigator.
*
*  \param[in]: query_type: Whether search / retrieval.
*  \param[out]: user_cookie: Formed user context
*  \return: success/ failure.
*
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_INT_FormQueryUserContext(
                                            NAV_IN     NAV_SRH_PGN_QUERY_TYPE query_type,
                                            NAV_IN_OUT NAV_USER_COOKIE* user_cookie)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_FormQueryUserContext");
    NAV_LOG_ENTRY();


    if((query_type == NAV_SRH_PGN_QUERY_TYPE_SEARCH)
        || (query_type == NAV_SRH_PGN_QUERY_TYPE_RETRIEVE))
    {
        *user_cookie = ((*user_cookie & NAV_SRH_PGN_QUERY_TYPE_MASK)
                        | ((NAV_ULONG)query_type << NAV_SRH_PGN_QUERY_TYPE_SHIFT));
    }
    else
    {
        int_status = NAV_PGN_STATUS_NOT_OK;
    }

    NAV_LOG_HIGH_REPORT((
            NAV_TRACE_INFO_HIGH_REPORT,
            "Query iser context craeted vallue0x[%x]\n",
            *user_cookie));

    NAV_LOG_EXIT();

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleSearchFailure
*
******************************************************************************/
/*!
*  \brief: This fucntion sets the search query state for the case when search
*           has failed due to some reason.
*
*  \param[in]: pPgn_srh_ssn: Plugin search session whose search request is failed.
*  \param[out]: None
*  \return: None
*
******************************************************************************/
void NAV_Plugin_INT_HandleSearchFailure(
                                NAV_IN NAV_SRH_PGN_SEARCH_SESSION*            pPgn_srh_ssn)
{
    /*We already have NOT OK status in results state; So query can be put to stopped state*/

    pPgn_srh_ssn->search_ssn_state.search_query_state.query_results_state
                                                    = NAV_SRH_PGN_RESULTS_STATE_NOT_OK;
    pPgn_srh_ssn->search_ssn_state.search_query_state.query_state.searchq_state
                                                    = NAV_PLUGIN_SEARCH_QUERY_STATE_NONE;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleRetrievalFailure
*
******************************************************************************/
/*!
*  \brief: This fucntion sets the retrieval query state for the case when retrieval
*           has failed due to some reason.
*
*  \param[in]: pPgn_srh_ssn: Plugin search session whose retrieval request is failed.
*  \param[out]: None
*  \return: None
*
******************************************************************************/
void NAV_Plugin_INT_HandleRetrievalFailure(
                                            NAV_IN NAV_SRH_PGN_SEARCH_SESSION*            pPgn_srh_ssn)
{
    pPgn_srh_ssn->search_ssn_state.retrieve_query_state.query_state.retrieveq_state
                                                        = NAV_PLUGIN_RETRIEVE_QUERY_STATE_NONE;
    pPgn_srh_ssn->search_ssn_state.retrieve_query_state.query_results_state
                                                        = NAV_SRH_PGN_RESULTS_STATE_NOT_OK;

    NAV_Plugin_INT_ResetDListInfo(pPgn_srh_ssn);
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_GetSearchQueryRequiredNumofResults
*
******************************************************************************/
/*!
*  \brief: This fucntion returns the number of results to be asked for the search
*          query depending on the search configuration set to plugin.
*
*  \param[in]: pSession: Plugin search session for which search query is to be sent.
*  \param[out]: None
*  \return: Number of results to be asked for search query.
*
******************************************************************************/
NAV_UINT32 NAV_Plugin_INT_GetSearchQueryRequiredNumofResults(
                                    NAV_IN NAV_SRH_PGN_SEARCH_SESSION*            pSession)
{
    NAV_UINT32 reqd_num_results = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_GetSearchQueryRequiredNumofResults");
    NAV_LOG_ENTRY();

    if(pSession->partial_threshold == 0)
    {
        reqd_num_results = NAV_MAX_SEARCH_QUERY_RESULTS;
    }
    else
    {
        reqd_num_results = pSession->partial_threshold;
    }

    NAV_LOG_HIGH_REPORT((
          NAV_TRACE_INFO_HIGH_REPORT,
          "number of results reqid for session0x[%p]:[%d]",
          pSession, reqd_num_results));

    NAV_LOG_EXIT();

    return reqd_num_results;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_CreateDLIST
*
******************************************************************************/
/*!
*  \brief: This fucntion r
*
*  \param[in]: pSession: Plugin search session for which search query is to be sent.
*  \param[out]: None
*  \return: Number of results to be asked for search query.
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_INT_CreateDLIST(
                                                    NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                    NAV_IN NAV_ULONG num_elems)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_CreateDLIST");
    NAV_LOG_ENTRY();

    do
    {
        if(pSearch_ssn->nsp_dlist_result_info.mem_handle == NULL)
        {
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Create(
                                (SYSTEMUTIL_DLIST_List_t*)(&(pSearch_ssn->nsp_dlist_result_info.mem_handle)),
                                NAV_Plugin_Mgr_GetPluginContext(),
                                (uint32_t)num_elems))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "SYSTEMUTIL_DLIST_Create: FAILURE: Cant proceed"));
                break;
            }

            /*DList successfully created; Update the DList info of search session*/
            pSearch_ssn->nsp_dlist_result_info.start_indx = 0;
            pSearch_ssn->nsp_dlist_result_info.num_results_rcvd = 0;
        }
        else
        {
              NAV_LOG_HIGH_REPORT((
                    NAV_TRACE_INFO_HIGH_REPORT,
                    "DLIST is already in place; This is possible only if the retry for retrieval is taking place"));
        }

        int_status = NAV_PGN_STATUS_OK;
    }while(0);

    NAV_LOG_EXIT();

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FreeNAVSortCriteria
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
void NAV_Plugin_INT_FreeNAVSortCriteria(
                            NAV_SEARCH_SORT_CRITERIA* pNav_sort_criteria)
{
    if(pNav_sort_criteria->sort_by != NULL)
    {
        NAV_Plugin_Free(pNav_sort_criteria->sort_by);
    }

    if(pNav_sort_criteria->sort_order != NULL)
    {
        NAV_Plugin_Free(pNav_sort_criteria->sort_order);
    }
    NAV_Plugin_Free(pNav_sort_criteria);
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FormNAVSortCriteria
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_INT_FormNAVSortCriteria(
                            NAV_UBYTE num_of_sort_criteria,
                            nav_pgn_int_sortcriteria_outtempstruct* pSort_Criteria_Struct,
                            NAV_SEARCH_SORT_CRITERIA* pNav_sort_criteria)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_UBYTE sort_indx  = 0;

    NAV_LOG_DECLARE_FUNCTION("Nav_Plugin_INT_FormNAVSortCriteria");
    NAV_LOG_ENTRY();
    do
    {
        pNav_sort_criteria->sort_by = (NAV_PARAM_SORT_TYPE*)NAV_Plugin_Malloc(
                                                            num_of_sort_criteria * sizeof(NAV_PARAM_SORT_TYPE));
        if(pNav_sort_criteria->sort_by == NULL)
        {
            break;
        }

        pNav_sort_criteria->sort_order = (NAV_PARAM_SORT_ORDER*)NAV_Plugin_Malloc(
                                                        num_of_sort_criteria * sizeof(NAV_PARAM_SORT_ORDER));
        if(pNav_sort_criteria->sort_order == NULL)
        {
            break;
        }


        /*Fill from local to nav buffer*/
        for(sort_indx = 0; sort_indx < num_of_sort_criteria; sort_indx++)
        {
            pNav_sort_criteria->sort_by[sort_indx] = pSort_Criteria_Struct[sort_indx].mapped_nav_sort_type;
            pNav_sort_criteria->sort_order[sort_indx] = pSort_Criteria_Struct[sort_indx].mapped_nav_sort_order;

            NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "sort criteria[%d] is sorthby = [%d], sort order = [%d]",
                sort_indx,
                pNav_sort_criteria->sort_by[sort_indx],
                pNav_sort_criteria->sort_order[sort_indx]));
        }

        int_status = NAV_PGN_STATUS_OK;

        pNav_sort_criteria->no_of_values = num_of_sort_criteria;

    }while(0);

    NAV_LOG_EXIT();

    return int_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_MAP_GSASortOrderToNAVSortOrder
*
******************************************************************************/
/*!l
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static NAV_PARAM_SORT_ORDER NAV_Plugin_INT_MAP_GSASortOrderToNAVSortOrder(
                                                            NAV_IN GSA_SORT_ORDER gsa_sort_order)
{
    NAV_PARAM_SORT_ORDER nav_sort_order;

    switch(gsa_sort_order)
    {
        case GSA_SORT_ORDER_ASCENDING:
            nav_sort_order = NAV_SORT_ASCENDING;
            break;
        case GSA_SORT_ORDER_DESCENDING:
            nav_sort_order = NAV_SORT_DESCENDING;
            break;
        default:
            nav_sort_order = NAV_SORT_ORDER_NONE;
            break;
    }

    return nav_sort_order;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ReadGSASrhConfigForSortCriteria
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_ReadGSASrhConfigForSortCriteria(
                                    NAV_IN GSA_SEARCH_CONFIGURATIONS* pGsa_srh_config,
                                    NAV_OUT NAV_UBYTE* pNum_of_sort_criteria,
                                    NAV_OUT nav_pgn_int_sortcriteria_outtempstruct* pOutStruct)
{
    NAV_UBYTE param_indx = 0;
    NAV_UINT32 gsa_param_indx = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ReadGSASrhConfigForSortCriteria");
    NAV_LOG_ENTRY();

    nav_pgn_int_mapping_tmpstruct  sort_field_mapping[] =
    {
        { (NAV_UINT32)GSA_RESULT_SORT_FIELD_RESULT_NAME,  (NAV_UINT32)NAV_SORT_TITLE },
        { (NAV_UINT32)GSA_RESULT_SORT_FIELD_START_TIME,   (NAV_UINT32)NAV_SORT_SCHEDULED_START_TIME},
        { (NAV_UINT32)GSA_RESULT_SORT_FIELD_DOWNLOAD_END_TIME,   (NAV_UINT32)NAV_SORT_DOWNLOAD_ENDTIME},
        { (NAV_UINT32)GSA_RESULT_SORT_FIELD_LOGICAL_CHANNEL_NUMBER,   (NAV_UINT32)NAV_SORT_CHANNEL_NUMBER}, /*ULive01505195*/
        { (NAV_UINT32)GSA_RESULT_SORT_FIELD_SERIES_FIRST,   (NAV_UINT32)NAV_SORT_SERIES_LINKED}, /*ULive01505195*/
        { (NAV_UINT32)GSA_RESULT_SORT_FIELD_EXPIRATION_TIME,   (NAV_UINT32)NAV_SORT_EXPIRATION_TIME}, /*ULive01505195*/
        { (NAV_UINT32)GSA_RESULT_SORT_FIELD_LAST_VALUE,   (NAV_UINT32)NAV_SORT_NONE}
    };

        /*Loss of precision; Not allowing more than 256 siort criterias in the */
        for(gsa_param_indx = 0; gsa_param_indx < (uint32_t)pGsa_srh_config->sort_criteria.num_sort_criterion; gsa_param_indx++)
        {
        for(param_indx = 0; sort_field_mapping[param_indx].gsa_param != (NAV_UINT32)GSA_RESULT_SORT_FIELD_LAST_VALUE; param_indx++)
        {
            if((NAV_UINT32)pGsa_srh_config->sort_criteria.criteria[gsa_param_indx].field_type
                                                            == sort_field_mapping[param_indx].gsa_param)
            {

                NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                            "Values from GSA:[%d][%d]\n",
                            pGsa_srh_config->sort_criteria.criteria[gsa_param_indx].field_type,
                            pGsa_srh_config->sort_criteria.criteria[gsa_param_indx].order_type));

                pOutStruct[*pNum_of_sort_criteria].mapped_nav_sort_type = (NAV_PARAM_SORT_TYPE)sort_field_mapping[param_indx].mapped_nav_param;

                /*Below was dopne only for test*/
                /*pOutStruct[*pNum_of_sort_criteria].mapped_nav_sort_order = NAV_SORT_ASCENDING;*/

                pOutStruct[*pNum_of_sort_criteria].mapped_nav_sort_order = NAV_Plugin_INT_MAP_GSASortOrderToNAVSortOrder
                                                        (pGsa_srh_config->sort_criteria.criteria[gsa_param_indx].order_type);
                (*pNum_of_sort_criteria)++;
            }
        }
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                "Set sort criteria to NAV; number of sort criteria[%d]",
                *pNum_of_sort_criteria));

    for(param_indx = 0; param_indx < *pNum_of_sort_criteria; param_indx++)
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                    "Sort criteria[%d] is sortby = [%d], sort order = [%d]",
                    param_indx,
                    pOutStruct[param_indx].mapped_nav_sort_type,
                    pOutStruct[param_indx].mapped_nav_sort_order));
    }

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_SetNAVSortCriteria
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_INT_SetNAVSortCriteria(
                                NAV_IN NAV_SRH_PGN_SEARCH_SESSION*            psession,
                                    PARAMBAG_PARAMETER_BAG      nav_parambag)

{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_SEARCH_SORT_CRITERIA* pNav_sort_criteria = NULL;
    NAV_UBYTE num_of_sort = 0;
    nav_pgn_int_sortcriteria_outtempstruct sort_criteria[NAV_MAX_SORT_CRITERIA] = {{NAV_SORT_NONE, NAV_SORT_ORDER_NONE}};
    PARAMBAG_AGGREGATE_DATA aggr_data = {0};

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_SetNAVSortCriteria");
    NAV_LOG_ENTRY();

    do
    {
        NAV_Plugin_INT_ReadGSASrhConfigForSortCriteria(
                                            psession->nsp_nav_gsa_srhconfig,
                                            &num_of_sort,
                                            sort_criteria);

        pNav_sort_criteria = (NAV_SEARCH_SORT_CRITERIA*)NAV_Plugin_Malloc(sizeof(NAV_SEARCH_SORT_CRITERIA));
        memset(pNav_sort_criteria , 0x00, sizeof(NAV_SEARCH_SORT_CRITERIA));

        psession->pNav_sort_crit = pNav_sort_criteria;


        if( NAV_PGN_STATUS_OK != NAV_Plugin_INT_FormNAVSortCriteria(
                                                            num_of_sort,
                                                            sort_criteria,
                                                            pNav_sort_criteria))
        {
            break;
        }

        /************Finally Set NAV SRH ASSET TYPES in NAV PARAMBAG START*******************/
        aggr_data.data     = pNav_sort_criteria;
        aggr_data.data_len = sizeof(NAV_SEARCH_SORT_CRITERIA);

        if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_SetParamInNAVParambag(
                                                    psession->nsp_nav_search_parambag,
                                                    (NAV_UINT32)NAV_PARAM_TYPE_SEARCH_SORT_CRITERIA,
                                                    (NAV_UINT32)PARAMBAG_PARAM_DATATYPE_AGGREGATE,
                                                    &aggr_data))
        {
            break;
        }


        int_status = NAV_PGN_STATUS_OK;
    }while(0);

    NAV_LOG_EXIT();

    return int_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FreeNAVSearchCriteria
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
void NAV_Plugin_INT_FreeNAVSearchCriteria(
                            NAV_SEARCH_SEARCH_CRITERIA* pNav_srh_criteria)

{
    NAV_UBYTE attrib_indx = 0;

    if( NULL != pNav_srh_criteria->group_count)
    {
        NAV_Plugin_Free(pNav_srh_criteria->group_count);
    }
    if( NULL != pNav_srh_criteria->group_start)
    {
        NAV_Plugin_Free(pNav_srh_criteria->group_start);
    }
    if( NULL != pNav_srh_criteria->group_end)
    {
        NAV_Plugin_Free(pNav_srh_criteria->group_end);
    }
    if( NULL != pNav_srh_criteria->search_by)
    {
        NAV_Plugin_Free(pNav_srh_criteria->search_by);
    }
    if( NULL != pNav_srh_criteria->operator)
    {
        NAV_Plugin_Free(pNav_srh_criteria->operator);
    }
    if( NULL != pNav_srh_criteria->logical_operator)
    {
        NAV_Plugin_Free(pNav_srh_criteria->logical_operator);
    }

    for(attrib_indx = 0; attrib_indx < pNav_srh_criteria->no_of_values; attrib_indx++)
    {
        if(pNav_srh_criteria->value[attrib_indx] != NULL)
        {
            NAV_Plugin_Free(pNav_srh_criteria->value[attrib_indx]);
        }
    }

    if( NULL != pNav_srh_criteria->value)
    {
        NAV_Plugin_Free(pNav_srh_criteria->value);
    }

    NAV_Plugin_Free(pNav_srh_criteria);
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FormNAVSearchCriteria
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_INT_FormNAVSearchCriteria(
                            NAV_UBYTE num_of_srh_criteria,
                            nav_pgn_int_srh_criteria_outtempstruct* pSrh_Criteria_Struct,
                            NAV_SEARCH_SEARCH_CRITERIA* pNav_srh_criteria)
{
    NAV_UBYTE attrib_indx = 0;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_FormNAVSearchCriteria");
    NAV_LOG_ENTRY();

    pNav_srh_criteria->no_of_values = num_of_srh_criteria;

    do
    {
        if( NULL == (pNav_srh_criteria->group_count =
                            (NAV_UBYTE*)NAV_Plugin_Malloc(
                                    num_of_srh_criteria * sizeof(NAV_UBYTE))))
        {
            break;
        }
        if( NULL == (pNav_srh_criteria->group_start =
                            (NAV_UBYTE*)NAV_Plugin_Malloc(
                                    num_of_srh_criteria * sizeof(NAV_UBYTE))))
        {
            break;
        }
        if( NULL == (pNav_srh_criteria->group_end =
                            (NAV_UBYTE*)NAV_Plugin_Malloc(
                                    num_of_srh_criteria * sizeof(NAV_UBYTE))))
        {
            break;
        }

        if( NULL == (pNav_srh_criteria->search_by =
                            (NAV_PARAM_SEARCH_CRITERIA*)NAV_Plugin_Malloc(
                                    num_of_srh_criteria * sizeof(NAV_PARAM_SEARCH_CRITERIA))))
        {
            break;
        }

        if(NULL == (pNav_srh_criteria->operator =
                        (NAV_OPERATOR*)NAV_Plugin_Malloc(
                                    num_of_srh_criteria * sizeof(NAV_OPERATOR))))
        {
            break;
        }

        if(NULL == (pNav_srh_criteria->logical_operator =
                        (NAV_LOGICAL_OPERATOR*)NAV_Plugin_Malloc(
                                num_of_srh_criteria * sizeof(NAV_LOGICAL_OPERATOR))))
        {
            break;
        }

        if(NULL == (pNav_srh_criteria->value =
                            (UBYTE**)NAV_Plugin_Malloc(
                                    num_of_srh_criteria * sizeof(UBYTE*))))
        {
            break;
        }

        for(attrib_indx = 0; attrib_indx < num_of_srh_criteria; attrib_indx++)
        {
            pNav_srh_criteria->value[attrib_indx] = (UBYTE*)NAV_Plugin_Malloc(
                                                                NAV_MAX_STR_LEN * sizeof(UBYTE));
            memset(pNav_srh_criteria->value[attrib_indx], 0x00, NAV_MAX_STR_LEN );
        }

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                    "num_of_srh_criteria to be set to Navigator[%d]",
                    num_of_srh_criteria));

        /*Fill from local to nav buffer*/
        for(attrib_indx = 0; attrib_indx < num_of_srh_criteria; attrib_indx++)
        {
            pNav_srh_criteria->group_count[attrib_indx] = pSrh_Criteria_Struct[attrib_indx].bracket_close;
            pNav_srh_criteria->group_start[attrib_indx] = pSrh_Criteria_Struct[attrib_indx].grp_start;
            pNav_srh_criteria->group_end[attrib_indx] = pSrh_Criteria_Struct[attrib_indx].grp_end;
            pNav_srh_criteria->search_by[attrib_indx] = pSrh_Criteria_Struct[attrib_indx].mapped_nav_param_type;
            pNav_srh_criteria->operator[attrib_indx] = pSrh_Criteria_Struct[attrib_indx].nav_op;
            pNav_srh_criteria->logical_operator[attrib_indx] =  pSrh_Criteria_Struct[attrib_indx].nav_log_op;

            if(pSrh_Criteria_Struct[attrib_indx].pValue != NULL)
            {
                strcpy((char*)pNav_srh_criteria->value[attrib_indx], (char*)pSrh_Criteria_Struct[attrib_indx].pValue);
                NAV_Plugin_Free(pSrh_Criteria_Struct[attrib_indx].pValue);
            }

            NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "search criteria[%d] is searchby = [%d], operator = [%d], logop = [%d], group_cnt[%d], grp_start[%d], grp_end[%d]",
                attrib_indx,
                pNav_srh_criteria->search_by[attrib_indx],
                pNav_srh_criteria->operator[attrib_indx],
                pNav_srh_criteria->logical_operator[attrib_indx],
                pNav_srh_criteria->group_count[attrib_indx],
                pNav_srh_criteria->group_start[attrib_indx],
                pNav_srh_criteria->group_end[attrib_indx]));

            if(pSrh_Criteria_Struct[attrib_indx].pValue != NULL)
            {
                NAV_LOG_HIGH_REPORT((
                    NAV_TRACE_INFO_HIGH_REPORT,
                    "search criteria value=[%s]",
                    pNav_srh_criteria->value[attrib_indx]));
            }
        }
        pNav_srh_criteria->logical_operator[num_of_srh_criteria - 1] = NAV_LOGICAL_OP_NONE;

        int_status = NAV_PGN_STATUS_OK;

    }while(0);

    NAV_LOG_EXIT();

    return int_status;
}

/****************************************************************************
*
*  Function Name : Nav_Plugin_INT_AddParamsToSearchCriteriaOutStruct
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void Nav_Plugin_INT_AddParamsToSearchCriteriaOutStruct(
                                    NAV_IN NAV_PARAM_SEARCH_CRITERIA nav_param_type,
                                    NAV_IN NAV_OPERATOR              nav_op,
                                    NAV_IN NAV_UBYTE*                nav_value,
                                    NAV_IN NAV_LOGICAL_OPERATOR      nav_log_op,
                                    NAV_OUT nav_pgn_int_srh_criteria_outtempstruct* pOutStruct,
                                    NAV_OUT NAV_UBYTE* pNum_of_srh_criteria)
{
    NAV_LOG_DECLARE_FUNCTION("Nav_Plugin_INT_AddParamsToSearchCriteriaOutStruct");
    NAV_LOG_ENTRY();
    if(*pNum_of_srh_criteria < NAV_MAX_SRH_CRITERIA)
    {
        pOutStruct->mapped_nav_param_type = nav_param_type;

        pOutStruct->nav_op = nav_op;

        pOutStruct->nav_log_op = nav_log_op;

        pOutStruct->pValue = (UBYTE*)NAV_Plugin_Malloc(
                                                    NAV_MAX_STR_LEN * sizeof(UBYTE));

        strcpy((char*)pOutStruct->pValue, (char*)nav_value);

        pOutStruct->bracket_close = 0;
        pOutStruct->grp_start = 0;
        pOutStruct->grp_end = 0;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Set search criteria [%d] to NAV; value[%s]",
                    nav_param_type,
                    nav_value));
    }
    else
    {
        NAV_LOG_CRITICAL((
                NAV_TRACE_INFO_CRITICAL,
                "NAV search criteria exceeding the MAX [%d]; System may crash",
                NAV_MAX_SRH_CRITERIA));
    }

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_SetContentGroupIDForSearchCriteria
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_SetContentGroupIDForSearchCriteria(
                                    NAV_IN  NAV_UBYTE*    groupID_str,
                                    NAV_OUT NAV_UBYTE* pNum_of_srh_criteria,
                                    NAV_OUT nav_pgn_int_srh_criteria_outtempstruct* pOutStruct)
{
    NAV_UBYTE *pSignupID = NULL;
    NAV_ULONG signup_id = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_SetContentGroupIDForSearchCriteria");
    NAV_LOG_ENTRY();

    pSignupID = (NAV_UBYTE *)NAV_Plugin_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);


    if(NULL != pSignupID)
    {
        memset(pSignupID, 0x0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if(NAV_PGN_STATUS_OK == NAV_Plugin_Util_GetContentIdentifier(groupID_str,
                                                       CU_GET_REF_TYPE_SIGNUP_ID,
                                                       MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                                       &signup_id))
        {
            sprintf((char *)pSignupID, "%u", signup_id);

            /*Set Signup ID*/
            Nav_Plugin_INT_AddParamsToSearchCriteriaOutStruct(
                                            NAV_SEARCH_SIGNUP_ID,
                                            NAV_OPERATOR_EQUAL_TO,
                                            pSignupID,
                                            NAV_LOGICAL_OP_AND,
                                            &pOutStruct[*pNum_of_srh_criteria],
                                            pNum_of_srh_criteria);
            (*pNum_of_srh_criteria)++;

            /*Set Is series Linked*/
            Nav_Plugin_INT_AddParamsToSearchCriteriaOutStruct(
                                            NAV_SEARCH_IS_SERIES_LINKED,
                                            NAV_OPERATOR_EQUAL_TO,
                                            (NAV_UBYTE*)"1",
                                            NAV_LOGICAL_OP_OR,
                                            &pOutStruct[*pNum_of_srh_criteria],
                                            pNum_of_srh_criteria);

                (*pNum_of_srh_criteria)++;
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "Reading the string out of group ID locator has failed"));
        }
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "Failed to allocate memory"));
    }

    if(*pNum_of_srh_criteria > 0)
    {
        pOutStruct[*pNum_of_srh_criteria-1].bracket_close = 1;
        pOutStruct[*pNum_of_srh_criteria-1].nav_log_op = NAV_LOGICAL_OP_AND;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                "Set search criteria to NAV; number of search criteria till now [%d]",
                *pNum_of_srh_criteria));

    if(pSignupID != NULL)
    {
        NAV_Plugin_Free(pSignupID);
    }

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_SetCriteriaFlagsForSearchCriteria
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_SetCriteriaFlagsForSearchCriteria(
                                    NAV_UINT32*    pGSACriteriaFlags,
                                    NAV_OUT NAV_UBYTE* pNum_of_srh_criteria,
                                    NAV_OUT nav_pgn_int_srh_criteria_outtempstruct* pOutStruct)
{
    NAV_UBYTE criteria_indx = 0;
    NAV_UINT32 gsa_criteria_flags = 0;
    NAV_UBYTE grp_start_indx = *pNum_of_srh_criteria;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_SetCriteriaFlagsForSearchCriteria");
    NAV_LOG_ENTRY();

    nav_pgn_int_mapping_tmpstruct criteria_flags[] =
    {
        {(NAV_UINT32)GSA_SEARCH_CRITERIA_FLAG_IPPV,    (NAV_UINT32)NAV_SEARCH_IPPV},
        {(NAV_UINT32)GSA_SEARCH_CRITERIA_FLAG_OPPV,    (NAV_UINT32)NAV_SEARCH_OPPV},
        {(NAV_UINT32)GSA_SEARCH_CRITERIA_FLAG_SUBSCRIPTION, (NAV_UINT32)NAV_SEARCH_SUBSCRIPTION},
        {(NAV_UINT32)GSA_SEARCH_CRITERIA_FLAG_CLEAR,        (NAV_UINT32)NAV_SEARCH_CLEAR},
        {(NAV_UINT32)GSA_SEARCH_CRITERIA_FLAG_HEP_PURCHASE, (NAV_UINT32)NAV_SEARCH_HEP_PURCHASED},
        {(NAV_UINT32)0x00,                                  (NAV_UINT32)NAV_SEARCH_NONE}
    };

    gsa_criteria_flags = *pGSACriteriaFlags;

    while(criteria_flags[criteria_indx].mapped_nav_param != (NAV_UINT32)NAV_SEARCH_NONE)
    {
        if(gsa_criteria_flags & criteria_flags[criteria_indx].gsa_param)
        {
            pOutStruct[*pNum_of_srh_criteria].mapped_nav_param_type
                                            = (NAV_PARAM_SEARCH_CRITERIA)criteria_flags[criteria_indx].mapped_nav_param;

            pOutStruct[*pNum_of_srh_criteria].nav_op = NAV_OPERATOR_EQUAL_TO;

            pOutStruct[*pNum_of_srh_criteria].nav_log_op = NAV_LOGICAL_OP_OR;

            pOutStruct[*pNum_of_srh_criteria].bracket_close = 1;
            pOutStruct[*pNum_of_srh_criteria].grp_start = 0;
            pOutStruct[*pNum_of_srh_criteria].grp_end = 0;

            pOutStruct[*pNum_of_srh_criteria].pValue = (UBYTE*)NAV_Plugin_Malloc(
                                                                    NAV_MAX_STR_LEN * sizeof(UBYTE));

            sprintf(pOutStruct[*pNum_of_srh_criteria].pValue, "1");

            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Set search criteria [CRITERIA FLAG] to NAV; index[%d] value[%s]",
                        criteria_indx,
                        pOutStruct[*pNum_of_srh_criteria].pValue));

            (*pNum_of_srh_criteria)++;
        }

        criteria_indx++;
    }

    if(*pNum_of_srh_criteria > grp_start_indx)
    {
        pOutStruct[grp_start_indx].grp_start = 1;
        pOutStruct[*pNum_of_srh_criteria - 1].grp_end = 1;
    }

    if(*pNum_of_srh_criteria > 0)
    {
        pOutStruct[*pNum_of_srh_criteria-1].nav_log_op = NAV_LOGICAL_OP_AND;
        pOutStruct[*pNum_of_srh_criteria-1].bracket_close = 1;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                "Set search criteria [PDL CONTENT TYPE] to NAV; number of search criteria[%d]",
                *pNum_of_srh_criteria));

    NAV_LOG_EXIT();
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_GetandSetPDLContentTypeForSearchCriteria
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_GetandSetPDLContentTypeForSearchCriteria(
                                    GSA_CONTENT_CLASSIFICATION_TYPE_LIST*    pPdl_content_tye_list,
                                    NAV_OUT NAV_UBYTE* pNum_of_srh_criteria,
                                    NAV_OUT nav_pgn_int_srh_criteria_outtempstruct* pOutStruct)
{
    uint8_t pdl_content_type_indx = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_GetandSetPDLContentTypeForSearchCriteria");
    NAV_LOG_ENTRY();

    while(pdl_content_type_indx < pPdl_content_tye_list->nb_values)
    {
        /*Set booking type*/
        pOutStruct[*pNum_of_srh_criteria].mapped_nav_param_type = NAV_SEARCH_PDL_CONTENT_TYPE;

        pOutStruct[*pNum_of_srh_criteria].nav_op = NAV_OPERATOR_EQUAL_TO;

        pOutStruct[*pNum_of_srh_criteria].nav_log_op = NAV_LOGICAL_OP_OR;

        pOutStruct[*pNum_of_srh_criteria].bracket_close = 0;
        pOutStruct[*pNum_of_srh_criteria].grp_start = 0;
        pOutStruct[*pNum_of_srh_criteria].grp_end = 0;


        pOutStruct[*pNum_of_srh_criteria].pValue = (UBYTE*)NAV_Plugin_Malloc(
                                                                NAV_MAX_STR_LEN * sizeof(UBYTE));

        sprintf(pOutStruct[*pNum_of_srh_criteria].pValue, "%d",
            pPdl_content_tye_list->content_classfication_list[pdl_content_type_indx]);

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Set search criteria [PDL CONTENT TYPE] to NAV; index[%d] value[%d]",
                    pdl_content_type_indx,
                    pPdl_content_tye_list->content_classfication_list[pdl_content_type_indx]));

        (*pNum_of_srh_criteria)++;
        pdl_content_type_indx++;
    }

    if(*pNum_of_srh_criteria > 0)
    {
        pOutStruct[*pNum_of_srh_criteria-1].bracket_close = 1;
        pOutStruct[*pNum_of_srh_criteria-1].nav_log_op = NAV_LOGICAL_OP_AND;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                "Set search criteria [PDL CONTENT TYPE] to NAV; number of search criteria[%d]",
                *pNum_of_srh_criteria));

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_GetandSetContentIdentifierForSearchCriteria
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_GetandSetContentIdentifierForSearchCriteria(
                                    NAV_IN  GSA_CONTENT_IDENTIFIER_LIST *content_identifier_list,
                                    NAV_OUT NAV_UBYTE* pNum_of_srh_criteria,
                                    NAV_OUT nav_pgn_int_srh_criteria_outtempstruct* pOutStruct)
{
    GSA_PLAIN_STRING        *plain_string = NULL;
    CU_CONTENT_TYPE         type = CU_CONTENT_TYPE_INVALID;
    CU_CONTENT_SOURCE       source = CU_CONTENT_SOURCE_INVALID;
    CU_DVB_EVENT_REF        eventRef = {0};
    uint32_t                l_index = 0;
    NAV_ULONG               xtv_prog_id = 0;
    NAV_LOGICAL_OPERATOR    temp_logical_oper = NAV_LOGICAL_OP_NONE;
    NAV_UBYTE grp_start_indx = *pNum_of_srh_criteria;

    plain_string = content_identifier_list->content_identifier;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_GetandSetContentIdentifierForSearchCriteria");
    NAV_LOG_ENTRY();

    if (NULL != plain_string)
    {
        for (l_index = 0; l_index < content_identifier_list->nb_identifiers; l_index++)
        {
            /* Convert from event locator to PCDB locator format */
            if (NULL != plain_string->pString)
            {
                CU_GetContentType(plain_string->pString, &type);
                CU_GetContentSource(plain_string->pString, &source);

                if (1U == content_identifier_list->nb_identifiers)
                {
                    temp_logical_oper = NAV_LOGICAL_OP_AND;
                }
                else if (l_index == (content_identifier_list->nb_identifiers - 1))
                {
                    temp_logical_oper = NAV_LOGICAL_OP_NONE;
                }
                else
                {
                    temp_logical_oper = NAV_LOGICAL_OP_OR;
                }

                if (CU_CONTENT_SOURCE_LOCAL == source)
                {
                    /* Only CU_CONTENT_TYPE_LINEAR is supported.
                     * Yet to support CU_CONTENT_TYPE_PVR/CU_CONTENT_TYPE_GROUP
                     * based on requirement
                     */
                    if (CU_CONTENT_TYPE_LINEAR == type)
                    {
                        pOutStruct[*pNum_of_srh_criteria].mapped_nav_param_type = NAV_SEARCH_PROGRAM_ID;
                        pOutStruct[*pNum_of_srh_criteria].nav_op = NAV_OPERATOR_EQUAL_TO;
                        pOutStruct[*pNum_of_srh_criteria].nav_log_op = temp_logical_oper;
                        pOutStruct[*pNum_of_srh_criteria].bracket_close = 0;
                        pOutStruct[*pNum_of_srh_criteria].grp_start = 0;
                        pOutStruct[*pNum_of_srh_criteria].grp_end = 0;
                        pOutStruct[*pNum_of_srh_criteria].pValue = (UBYTE*)NAV_Plugin_Malloc(
                                                                                NAV_MAX_STR_LEN * sizeof(UBYTE));

                        CU_GetContentReference((unsigned char *)plain_string->pString,
                                               CU_GET_REF_TYPE_EVENT_REF,
                                               (void*)&eventRef,
                                               plain_string->string_len);
                        sprintf(pOutStruct[*pNum_of_srh_criteria].pValue, "%u,%u,%u,%u",
                            eventRef.original_network_id,
                            eventRef.transport_stream_id,
                            eventRef.service_id,
                            eventRef.event_id);

                        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                    "EventRef[%s]", pOutStruct[*pNum_of_srh_criteria].pValue));
                        (*pNum_of_srh_criteria)++;
                    }
                }
                else if (CU_CONTENT_SOURCE_MRDVR == source)
                {
                    /* Only CU_CONTENT_TYPE_PVR is supported.
                     * Yet to support CU_CONTENT_TYPE_LINEAR/CU_CONTENT_TYPE_GROUP
                     * based on requirement
                     */
                    if (CU_CONTENT_TYPE_PVR == type)
                    {
                        pOutStruct[*pNum_of_srh_criteria].mapped_nav_param_type = NAV_SEARCH_RECORD_TASK_ID;
                        pOutStruct[*pNum_of_srh_criteria].nav_op = NAV_OPERATOR_EQUAL_TO;
                        pOutStruct[*pNum_of_srh_criteria].nav_log_op = temp_logical_oper;
                        pOutStruct[*pNum_of_srh_criteria].bracket_close = 0;
                        pOutStruct[*pNum_of_srh_criteria].grp_start = 0;
                        pOutStruct[*pNum_of_srh_criteria].grp_end = 0;
                        pOutStruct[*pNum_of_srh_criteria].pValue = (UBYTE*)NAV_Plugin_Malloc(
                                                                                NAV_MAX_STR_LEN * sizeof(UBYTE));

                        CU_GetContentReference((unsigned char *)plain_string->pString,
                                               CU_GET_REF_TYPE_PROGRAM_ID,
                                               (void*)&xtv_prog_id,
                                               plain_string->string_len);
                        snprintf(pOutStruct[*pNum_of_srh_criteria].pValue,
                                NAV_MAX_STR_LEN,
                                RECORD_TASK_ID_FORMAT_SPECIFIER,
                                xtv_prog_id);

                        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                    "Record Task Id[%s]", pOutStruct[*pNum_of_srh_criteria].pValue));
                        (*pNum_of_srh_criteria)++;
                    }
                }
                else
                {
                    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                    "Source[%d] not supported", source));
                }
            }
        }
    }

    if(*pNum_of_srh_criteria > grp_start_indx)
    {
        pOutStruct[grp_start_indx].grp_start = 1;
        pOutStruct[*pNum_of_srh_criteria - 1].grp_end = 1;
    }

    if(*pNum_of_srh_criteria > 0)
    {
        pOutStruct[*pNum_of_srh_criteria-1].bracket_close = 1;
        pOutStruct[*pNum_of_srh_criteria-1].nav_log_op = NAV_LOGICAL_OP_AND;
    }
    NAV_LOG_EXIT();
}

static void NAV_Plugin_INT_GetandSetServiceIdListForSearchCriteria(
                                    NAV_IN  GSA_SERVICE_ID_LOCATOR_LIST *service_id_loc_list,
                                    NAV_OUT NAV_UBYTE *pNum_of_srh_criteria,
                                    NAV_OUT nav_pgn_int_srh_criteria_outtempstruct *pOutStruct)
{
    SYSTEM_STATUS           sys_status = SYSTEMLOCATOR_STATUS_FAILED;
    NAV_LOGICAL_OPERATOR    temp_logical_oper = NAV_LOGICAL_OP_NONE;
    NAV_UINT32              original_network_id = 0;
    NAV_UINT32              transport_stream_id = 0;
    NAV_UINT32              service_id = 0;
    NAV_UINT32              l_index = 0;
    NAV_UBYTE               str_dvb_triplet[NAV_MAX_STRING_DVB_TRIPLET] = {0};
    NAV_UBYTE               grp_start_indx = *pNum_of_srh_criteria;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_GetandSetServiceIdListForSearchCriteria");
    NAV_LOG_ENTRY();

    if (NULL != service_id_loc_list)
    {
        for (l_index = 0; l_index < service_id_loc_list->num_service_ids; l_index++)
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "num_service_ids[%d] type[%d] locator_handle[%X]",
                        service_id_loc_list->num_service_ids,
                        service_id_loc_list->service_id_list[l_index].type,
                        service_id_loc_list->service_id_list[l_index].locator.locator_handle));

            if (1U == service_id_loc_list->num_service_ids)
            {
                temp_logical_oper = NAV_LOGICAL_OP_AND;
            }
            else if (l_index == (service_id_loc_list->num_service_ids - 1))
            {
                temp_logical_oper = NAV_LOGICAL_OP_NONE;
            }
            else
            {
                temp_logical_oper = NAV_LOGICAL_OP_OR;
            }

            if (GSA_LOCATOR_TYPE_SYSTEM_LOCATOR == service_id_loc_list->service_id_list[l_index].type)
            {
                sys_status  = SYSTEMLOCATOR_GetStringProperty(service_id_loc_list->service_id_list[l_index].locator.locator_handle,
                        SYSTEMLOCATOR_PROPID_S_GENERIC_ID, NAV_MAX_STRING_DVB_TRIPLET, str_dvb_triplet);

                sscanf((char *)str_dvb_triplet,
                       "%04X.%04X.%04X",
                       &original_network_id,
                       &transport_stream_id,
                       &service_id);

                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                            "str_dvb_triplet[%s] serv_triplet[%d %d %d]",
                            str_dvb_triplet, original_network_id, transport_stream_id, service_id));

                if (sys_status == SYSTEMLOCATOR_STATUS_OK)
                {
                    pOutStruct[*pNum_of_srh_criteria].mapped_nav_param_type = NAV_SEARCH_PROGRAM_ID;
                    pOutStruct[*pNum_of_srh_criteria].nav_op = NAV_OPERATOR_EQUAL_TO;
                    pOutStruct[*pNum_of_srh_criteria].nav_log_op = temp_logical_oper;
                    pOutStruct[*pNum_of_srh_criteria].bracket_close = 0;
                    pOutStruct[*pNum_of_srh_criteria].grp_start = 0;
                    pOutStruct[*pNum_of_srh_criteria].grp_end = 0;
                    pOutStruct[*pNum_of_srh_criteria].pValue = (UBYTE*)NAV_Plugin_Malloc(
                                                                            NAV_MAX_STR_LEN * sizeof(UBYTE));
                    sprintf(pOutStruct[*pNum_of_srh_criteria].pValue,
                            "%u,%u,%u,*",
                            original_network_id,
                            transport_stream_id,
                            service_id);

                    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                "ServiceRef[%s]", pOutStruct[*pNum_of_srh_criteria].pValue));
                    (*pNum_of_srh_criteria)++;
                }
            }
        }
    }

    if(*pNum_of_srh_criteria > grp_start_indx)
    {
        pOutStruct[grp_start_indx].grp_start = 1;
        pOutStruct[*pNum_of_srh_criteria - 1].grp_end = 1;
    }

    if(*pNum_of_srh_criteria > 0)
    {
        pOutStruct[*pNum_of_srh_criteria-1].bracket_close = 1;
        pOutStruct[*pNum_of_srh_criteria-1].nav_log_op = NAV_LOGICAL_OP_AND;
    }
    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_GetandSetBookingInfoForSearchCriteria
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_GetandSetBookingInfoForSearchCriteria(
                                    GSA_DVR_BOOKING_INFO_LIST*    pContent_status_list,
                                    NAV_OUT NAV_UBYTE* pNum_of_srh_criteria,
                                    NAV_OUT nav_pgn_int_srh_criteria_outtempstruct* pOutStruct)
{
    uint8_t content_indx = 0;
    NAV_UINT32 content_status = 0;
    NAV_PARAM_SEARCH_CRITERIA mapped_param_type = NAV_SEARCH_NONE;
    GSA_DVR_BOOKING_INFO* pBooking_info = NULL;

    NAV_UBYTE grp_start_indx = *pNum_of_srh_criteria;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_GetandSetBookingInfoForSearchCriteria");
    NAV_LOG_ENTRY();

    pBooking_info = pContent_status_list->booking_info_list;

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "nb_values[%d]", pContent_status_list->nb_values));
    while(content_indx < pContent_status_list->nb_values)
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "content_indx[%d] search_target[%x]",
                                content_indx, pBooking_info->search_target));
        if (GSA_SEARCH_TARGET_HOME_NETWORK !=
            (pBooking_info->search_target & GSA_SEARCH_TARGET_HOME_NETWORK))
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Ignoring DVR booking"
                " info as search_target[%u] not matched for booking_type[%u]"
                " content_status [%u]", pBooking_info->search_target,
                pBooking_info->booking_type, pBooking_info->content_status));

            content_indx++;
            pBooking_info++;
            continue;
        }

        switch(pBooking_info->booking_type)
        {
            case GSA_DVR_BOOKING_TYPE_REMINDER:
                content_status = (NAV_UINT32)pBooking_info->status.reminder_status;
                mapped_param_type = NAV_SEARCH_REMINDER_STATUS;
                break;

            case GSA_DVR_BOOKING_TYPE_RECORDING:
            case GSA_DVR_BOOKING_TYPE_PRIME:
                content_status = (NAV_UINT32)pBooking_info->status.record_status;
                mapped_param_type = NAV_SEARCH_RECSTATUS;
                break;

            case GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD:
                content_status = (NAV_UINT32)pBooking_info->status.download_status;
                mapped_param_type = NAV_SEARCH_DOWNLOAD_STATUS;
                break;

            case GSA_DVR_BOOKING_TYPE_SOFTWARE_DOWNLOAD:
            default:
                break;
        }

        if(pBooking_info->booking_type != GSA_DVR_BOOKING_TYPE_UNDEF)
        {
            /*Set booking type*/
            pOutStruct[*pNum_of_srh_criteria].mapped_nav_param_type = NAV_SEARCH_BOOKINGTYPE;

            pOutStruct[*pNum_of_srh_criteria].nav_op = NAV_OPERATOR_EQUAL_TO;

            pOutStruct[*pNum_of_srh_criteria].nav_log_op = NAV_LOGICAL_OP_AND;

            pOutStruct[*pNum_of_srh_criteria].bracket_close = 0;
            pOutStruct[*pNum_of_srh_criteria].grp_start = 0;
            pOutStruct[*pNum_of_srh_criteria].grp_end = 0;

            pOutStruct[*pNum_of_srh_criteria].pValue = (UBYTE*)NAV_Plugin_Malloc(
                                                                    NAV_MAX_STR_LEN * sizeof(UBYTE));

            sprintf(pOutStruct[*pNum_of_srh_criteria].pValue, "%d",
                pBooking_info->booking_type);

            (*pNum_of_srh_criteria)++;
        }

        /*Set booking mode*/
        if(pBooking_info->booking_mode != GSA_DVR_BOOKING_MODE_UNDEF)
        {
            pOutStruct[*pNum_of_srh_criteria].mapped_nav_param_type = NAV_SEARCH_BASE_TYPE;

            pOutStruct[*pNum_of_srh_criteria].nav_op = NAV_OPERATOR_EQUAL_TO;

            pOutStruct[*pNum_of_srh_criteria].nav_log_op = NAV_LOGICAL_OP_AND;

            pOutStruct[*pNum_of_srh_criteria].bracket_close = 0;
            pOutStruct[*pNum_of_srh_criteria].grp_start = 0;
            pOutStruct[*pNum_of_srh_criteria].grp_end = 0;

            pOutStruct[*pNum_of_srh_criteria].pValue = (UBYTE*)NAV_Plugin_Malloc(
                                                                    NAV_MAX_STR_LEN * sizeof(UBYTE));

            sprintf(pOutStruct[*pNum_of_srh_criteria].pValue, "%d",
                pBooking_info->booking_mode);

            (*pNum_of_srh_criteria)++;
        }

        /*Set booking source*/
        if(pBooking_info->booking_source != GSA_DVR_BOOKING_SOURCE_UNDEF)
        {
            pOutStruct[*pNum_of_srh_criteria].mapped_nav_param_type = NAV_SEARCH_BOOKING_SOURCE;

            pOutStruct[*pNum_of_srh_criteria].nav_op = NAV_OPERATOR_EQUAL_TO;

            pOutStruct[*pNum_of_srh_criteria].nav_log_op = NAV_LOGICAL_OP_AND;

            pOutStruct[*pNum_of_srh_criteria].bracket_close = 0;
            pOutStruct[*pNum_of_srh_criteria].grp_start = 0;
            pOutStruct[*pNum_of_srh_criteria].grp_end = 0;

            pOutStruct[*pNum_of_srh_criteria].pValue = (UBYTE*)NAV_Plugin_Malloc(
                                                                    NAV_MAX_STR_LEN * sizeof(UBYTE));

            sprintf(pOutStruct[*pNum_of_srh_criteria].pValue, "%d",
                pBooking_info->booking_source);

            (*pNum_of_srh_criteria)++;
        }

        /*Set status*/
        if(content_status != 0)
        {
            pOutStruct[*pNum_of_srh_criteria].mapped_nav_param_type = mapped_param_type;

            pOutStruct[*pNum_of_srh_criteria].nav_op = NAV_OPERATOR_EQUAL_TO;

            pOutStruct[*pNum_of_srh_criteria].nav_log_op = NAV_LOGICAL_OP_AND;

            pOutStruct[*pNum_of_srh_criteria].bracket_close = 0;
            pOutStruct[*pNum_of_srh_criteria].grp_start = 0;
            pOutStruct[*pNum_of_srh_criteria].grp_end = 0;

            pOutStruct[*pNum_of_srh_criteria].pValue = (UBYTE*)NAV_Plugin_Malloc(
                                                                    NAV_MAX_STR_LEN * sizeof(UBYTE));


            sprintf(pOutStruct[*pNum_of_srh_criteria].pValue, "%d",
                content_status);

            (*pNum_of_srh_criteria)++;
        }

        if(pBooking_info->content_status != GSA_DVR_CONTENT_STATUS_UNDEF)
        {
            pOutStruct[*pNum_of_srh_criteria].mapped_nav_param_type = NAV_SEARCH_CONTENT_STATUS;

            pOutStruct[*pNum_of_srh_criteria].nav_op = NAV_OPERATOR_EQUAL_TO;

            pOutStruct[*pNum_of_srh_criteria].nav_log_op = NAV_LOGICAL_OP_AND;

            pOutStruct[*pNum_of_srh_criteria].bracket_close = 0;
            pOutStruct[*pNum_of_srh_criteria].grp_start = 0;
            pOutStruct[*pNum_of_srh_criteria].grp_end = 0;

            pOutStruct[*pNum_of_srh_criteria].pValue = (UBYTE*)NAV_Plugin_Malloc(
                                                                    NAV_MAX_STR_LEN * sizeof(UBYTE));


            sprintf(pOutStruct[*pNum_of_srh_criteria].pValue, "%d",
                pBooking_info->content_status);

            (*pNum_of_srh_criteria)++;
        }

        if(*pNum_of_srh_criteria > 0)
        {
            /*Filling group counts now*/
            pOutStruct[*pNum_of_srh_criteria-1].bracket_close = 1;
            pOutStruct[*pNum_of_srh_criteria-1].nav_log_op = NAV_LOGICAL_OP_OR;
        }

        content_indx++;
        pBooking_info++;
    }

    if(*pNum_of_srh_criteria > grp_start_indx)
    {
        pOutStruct[grp_start_indx].grp_start = 1;
        pOutStruct[*pNum_of_srh_criteria - 1].grp_end = 1;
    }

    if(*pNum_of_srh_criteria > 0)
    {
        pOutStruct[*pNum_of_srh_criteria-1].bracket_close = 1;
        pOutStruct[*pNum_of_srh_criteria-1].nav_log_op = NAV_LOGICAL_OP_AND;
    }

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ReadGSASearchSourceForSearchCriteria
*
******************************************************************************/
/*!
*  \brief:  This function sets the UPNP GroupType property information in SearchCriteria
*
*  \param[in]:  GSA_PARAMETER_BAG - GSA Parameter Bag Handle
*  \param[in]:  NAV_UBYTE* - Pointer to number of search criteria
*  \param[out]:  nav_pgn_int_srh_criteria_outtempstruct* - Pointer to out SearchCriteria string
*
*  \return: None
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_INT_ReadGSASearchSourceForSearchCriteria(GSA_PARAMETER_BAG gsa_param_bag,
                                                                NAV_UBYTE* pnum_of_search_criteria,
                                                                nav_pgn_int_srh_criteria_outtempstruct* pout_structure)
{/*ULive01505195*/
    GSA_GROUP_TYPE_FLAG group_type = GSA_GROUP_TYPE_UNDEF;
    NAV_ULONG instance_type = 0;
    NAV_PGN_LIST_INDEX instance_index = NAV_PGN_LIST_MIN;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ReadGSASearchSourceForSearchCriteria");

    instance_type = NAV_Plugin_GetContentInstanceType(gsa_param_bag);
    group_type = NAV_Plugin_GetGroupByType(gsa_param_bag);

    instance_index = NAV_Plugin_GetMappedContentInstanceIndex(instance_type);
    if((instance_index > NAV_PGN_LIST_MIN) && (instance_index < NAV_PGN_LIST_MAX))
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "GSA Content Instance Type[Type: 0x%x - Index:%d]",
                            instance_type, instance_index));
        if(NULL != NAV_PGN_FP_ContentInstanceTypeHdlr[instance_index])
        {
            int_status = NAV_PGN_FP_ContentInstanceTypeHdlr[instance_index](pnum_of_search_criteria,
                                                                           pout_structure,
                                                                           group_type);
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                   "Navigator Plugin does not support ContentInstanceType [0x%x] handling",instance_type));
        }
    }
    else
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                  "ContentInstanceType mask [0x%x] configured in GSA Parambag is not supported", instance_type));
    }

    if(*pnum_of_search_criteria > 0)
    {
        pout_structure[*pnum_of_search_criteria-1].bracket_close = 1;
        pout_structure[*pnum_of_search_criteria-1].nav_log_op = NAV_LOGICAL_OP_AND;
    }

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ReadGSAParamBagForSearchCriteria
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_INT_ReadGSAParamBagForSearchCriteria(
                                    NAV_IN GSA_PARAMETER_BAG gsa_param_bag,
                                    NAV_OUT NAV_UBYTE* pNum_of_srh_criteria,
                                    NAV_OUT nav_pgn_int_srh_criteria_outtempstruct* pOutStruct)
{
    uint32_t ival = 0;
    uint8_t *strval = NULL;
    NAV_UBYTE param_indx = 0;
    NAV_UINT32 param_value_size = 0;
    void* param_value_ptr = NULL;
    NAV_UBYTE num_of_srh_criteria = 0;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_OK;

    GSA_DVR_BOOKING_INFO_LIST booking_info_list = {0};
    GSA_CONTENT_CLASSIFICATION_TYPE_LIST content_classification_list = {0};
    GSA_CONTENT_IDENTIFIER_LIST content_identifier_list = {0};
    GSA_SERVICE_ID_LOCATOR_LIST service_id_loc_list = {0};

    nav_pgn_int_srh_criteria_tempstruct params_to_be_read[] =
    {
        /*This is gong to  come as a aprt of expand search results*/
        {(NAV_UINT32)GSA_PARAM_TYPE_CONTENT_GROUP_ID,        (NAV_UINT32)NAV_SEARCH_SIGNUP_ID,    VAL_STR_PLAIN, NAV_OPERATOR_NONE},
        {(NAV_UINT32)GSA_PARAM_TYPE_PARENTAL_RATING_MAX,     (NAV_UINT32)NAV_SEARCH_RATING,       VAL_INT,   NAV_OPERATOR_LESS_THEN_EQUAL_TO},
        {(NAV_UINT32)GSA_PARAM_TYPE_PARENTAL_RATING_MIN,     (NAV_UINT32)NAV_SEARCH_RATING,       VAL_INT,   NAV_OPERATOR_GREATER_THEN_EQUAL_TO},
        {(NAV_UINT32)GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER,  (NAV_UINT32)NAV_SEARCH_CHANNEL_NR,   VAL_INT,   NAV_OPERATOR_EQUAL_TO},
        {(NAV_UINT32)GSA_PARAM_TYPE_GENRE,                   (NAV_UINT32)NAV_SEARCH_GENRE,        VAL_INT,   NAV_OPERATOR_EQUAL_TO},
        {(NAV_UINT32)GSA_PARAM_TYPE_SUB_GENRE,               (NAV_UINT32)NAV_SEARCH_EXTENDED_GENRE, VAL_INT, NAV_OPERATOR_EQUAL_TO},\
        {(NAV_UINT32)GSA_PARAM_TYPE_START_TIME,              (NAV_UINT32)NAV_SEARCH_SCHD_START_TIME, VAL_INT, NAV_OPERATOR_GREATER_THEN_EQUAL_TO},\
        {(NAV_UINT32)GSA_PARAM_TYPE_END_TIME,                (NAV_UINT32)NAV_SEARCH_SCHD_START_TIME, VAL_INT, NAV_OPERATOR_LESS_THEN},\

        /*This is a bit mask field which is not set directly So call a fucntion; Put it as aggregate*/
        {(NAV_UINT32)GSA_PARAM_TYPE_CRITERIA_FLAG,           (NAV_UINT32)NAV_SEARCH_NONE,           VAL_AGGR, NAV_OPERATOR_NONE},

        {(NAV_UINT32)GSA_PARAM_TYPE_DVR_KEEP_FLAG,           (NAV_UINT32)NAV_SEARCH_KEEP,           VAL_INT, NAV_OPERATOR_EQUAL_TO},

        {(NAV_UINT32)GSA_PARAM_TYPE_EXPIRY_DATE,             (NAV_UINT32)NAV_SEARCH_FINAL_EXPIRY_DATE, VAL_INT, NAV_OPERATOR_EQUAL_TO},

         /*This is Aggr data which cannot be set directly to NAV; This value is set through a function
        call NAV_Plugin_INT_GetandSetPDLContentTypeForSearchCriteria*/
        {(NAV_UINT32)GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST, (NAV_UINT32)NAV_SEARCH_NONE, VAL_AGGR, NAV_OPERATOR_NONE},

         /*This is Aggr data which cannot be set directly to NAV; This value is set through a function
        call NAV_Plugin_INT_GetandSetBookingInfoForSearchCriteria*/
        {(NAV_UINT32)GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST,   (NAV_UINT32)NAV_SEARCH_NONE,          VAL_AGGR, NAV_OPERATOR_NONE},

        {(NAV_UINT32)GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG,     (NAV_UINT32)NAV_SEARCH_ISVIEWED,       VAL_INT, NAV_OPERATOR_EQUAL_TO},

        {(NAV_UINT32)GSA_PARAM_TYPE_SERVICE_ID_LIST,   (NAV_UINT32)NAV_SEARCH_NONE,          VAL_AGGR, NAV_OPERATOR_NONE},

        /*This is Aggr data which cannot be set directly to NAV; This value is set through a function
        call NAV_Plugin_INT_GetandSetContentIdentifierForSearchCriteria*/
        {(NAV_UINT32)GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST, (NAV_UINT32)NAV_SEARCH_NONE,   VAL_AGGR, NAV_OPERATOR_NONE}
    };

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ReadGSAParamBagForSearchCriteria");
    NAV_LOG_ENTRY();

    do
    {
        num_of_srh_criteria = sizeof(params_to_be_read) / sizeof(nav_pgn_int_srh_criteria_tempstruct);

        VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(num_of_srh_criteria + *pNum_of_srh_criteria);

        for(param_indx = 0; param_indx < num_of_srh_criteria; param_indx++)
        {
            if(params_to_be_read[param_indx].param_format == VAL_INT)
            {
                param_value_size = sizeof(uint32_t);
                param_value_ptr = &ival;
            }
            else if((params_to_be_read[param_indx].param_format == VAL_STR_SYS)
                || (params_to_be_read[param_indx].param_format == VAL_STR_PLAIN))
            {
                strval = NAV_Plugin_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                if(strval == NULL)
                {
                    break;
                }

                memset(strval, 0x0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                param_value_size = MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;
                param_value_ptr = strval;
            }
            else
            {
                if(params_to_be_read[param_indx].gsa_param_type == (NAV_UINT32)GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST)
                {
                    param_value_size = sizeof(GSA_DVR_BOOKING_INFO_LIST);
                    param_value_ptr  = &booking_info_list;
                }
                else if(params_to_be_read[param_indx].gsa_param_type == (NAV_UINT32)GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST)
                {
                    param_value_size = sizeof(GSA_CONTENT_CLASSIFICATION_TYPE_LIST);
                    param_value_ptr  = &content_classification_list;
                }
                else if(params_to_be_read[param_indx].gsa_param_type == (NAV_UINT32)GSA_PARAM_TYPE_CRITERIA_FLAG)
                {
                    param_value_size = sizeof(int);
                    param_value_ptr = &ival;
                }
                else if(params_to_be_read[param_indx].gsa_param_type == (NAV_UINT32)GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST)
                {
                    param_value_size = sizeof(GSA_CONTENT_IDENTIFIER_LIST);
                    param_value_ptr  = &content_identifier_list;
                }
                else if (params_to_be_read[param_indx].gsa_param_type == (NAV_UINT32)GSA_PARAM_TYPE_SERVICE_ID_LIST)
                {
                    param_value_size = sizeof(GSA_SERVICE_ID_LOCATOR_LIST);
                    param_value_ptr = &service_id_loc_list;
                }
            }

            if(NAV_PGN_STATUS_OK == NAV_Plugin_Util_GetParamValueFromGSAParamBag(
                                                            gsa_param_bag,
                                                            (GSA_PARAM_TYPE)params_to_be_read[param_indx].gsa_param_type,
                                                            param_value_size,
                                                            param_value_ptr))
            {
                if(params_to_be_read[param_indx].param_format == VAL_INT)
                {
                    pOutStruct[*pNum_of_srh_criteria].mapped_nav_param_type =
                                                                (NAV_PARAM_SEARCH_CRITERIA)params_to_be_read[param_indx].mapped_nav_param_type;

                    pOutStruct[*pNum_of_srh_criteria].nav_op = params_to_be_read[param_indx].nav_op;

                    pOutStruct[*pNum_of_srh_criteria].nav_log_op = NAV_LOGICAL_OP_AND;

                    pOutStruct[*pNum_of_srh_criteria].pValue = (UBYTE*)NAV_Plugin_Malloc(
                                                                            NAV_MAX_STR_LEN * sizeof(UBYTE));

                    if(params_to_be_read[param_indx].param_format == VAL_INT)
                    {
                        if ((params_to_be_read[param_indx].gsa_param_type == GSA_PARAM_TYPE_START_TIME) ||
                            (params_to_be_read[param_indx].gsa_param_type == GSA_PARAM_TYPE_END_TIME))
                        {
                            NAV_Plugin_Util_ConvertUTCtoISO8601(ival,pOutStruct[*pNum_of_srh_criteria].pValue);
                        }
                        else
                        {
                            sprintf(pOutStruct[*pNum_of_srh_criteria].pValue, "%d", ival);
                        }
                    }

                    pOutStruct[*pNum_of_srh_criteria].bracket_close = 1;

                    (*pNum_of_srh_criteria)++;

                    /*TODO: Struing values Not handled as if now*/
                }
                else if((params_to_be_read[param_indx].param_format == VAL_AGGR)
                    || (params_to_be_read[param_indx].param_format == VAL_STR_PLAIN)
                    || (params_to_be_read[param_indx].param_format == VAL_STR_SYS))
                {
                    if(params_to_be_read[param_indx].gsa_param_type == (NAV_UINT32)GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST)
                    {
                        NAV_Plugin_INT_GetandSetBookingInfoForSearchCriteria(
                                                                     &booking_info_list,
                                                                     pNum_of_srh_criteria,
                                                                     pOutStruct);
                    }
                    else if(params_to_be_read[param_indx].gsa_param_type == (NAV_UINT32)GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST)
                    {
                        NAV_Plugin_INT_GetandSetPDLContentTypeForSearchCriteria(
                                                                 &content_classification_list,
                                                                 pNum_of_srh_criteria,
                                                                 pOutStruct);
                    }
                    else if(params_to_be_read[param_indx].gsa_param_type == (NAV_UINT32)GSA_PARAM_TYPE_CRITERIA_FLAG)
                    {
                        NAV_Plugin_INT_SetCriteriaFlagsForSearchCriteria(
                                                                     (NAV_UINT32*)&ival,
                                                                     pNum_of_srh_criteria,
                                                                     pOutStruct);
                    }
                    else if(params_to_be_read[param_indx].gsa_param_type == (NAV_UINT32)GSA_PARAM_TYPE_CONTENT_GROUP_ID)
                    {
                        NAV_Plugin_INT_SetContentGroupIDForSearchCriteria(
                                                                     (NAV_UBYTE*)strval,
                                                                     pNum_of_srh_criteria,
                                                                     pOutStruct);
                    }
                    else if(params_to_be_read[param_indx].gsa_param_type == (NAV_UINT32)GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST)
                    {
                        NAV_Plugin_INT_GetandSetContentIdentifierForSearchCriteria(
                                                                     &content_identifier_list,
                                                                     pNum_of_srh_criteria,
                                                                     pOutStruct);
                    }
                    else if(params_to_be_read[param_indx].gsa_param_type == (NAV_UINT32)GSA_PARAM_TYPE_SERVICE_ID_LIST)
                    {
                        NAV_Plugin_INT_GetandSetServiceIdListForSearchCriteria(
                                                                         &service_id_loc_list,
                                                                         pNum_of_srh_criteria,
                                                                         pOutStruct);
                    }
                }
                else
                {
                    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                "Not handled values of type[%d]",
                                params_to_be_read[param_indx].param_format));
                }
            }

            if(strval != NULL)
            {
                NAV_Plugin_Free(strval);
                strval = NULL;
            }
        }
    } while (0);
    NAV_LOG_EXIT();
    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ReadGSASearchStringFieldsForSearchCriteria
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_INT_ReadGSASearchStringFieldsForSearchCriteria(
                                    NAV_IN GSA_SEARCH_STRING_INFO*  pGsa_Srh_string_Info,
                                    NAV_OUT NAV_UBYTE* pNum_of_srh_criteria,
                                    NAV_OUT nav_pgn_int_srh_criteria_outtempstruct* pOutStruct)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_UBYTE param_indx = 0;
    NAV_UBYTE num_of_srh_params = 0;
    nav_pgn_int_srh_criteria_tempstruct params_to_be_read[] =
    {
        {(NAV_UINT32)GSA_SEARCH_STRING_FIELD_RESULT_NAME, (NAV_UINT32)NAV_SEARCH_TITLE, VAL_STR_SYS,  NAV_OPERATOR_CONTAINS}
    };

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ReadGSASearchStringFieldsForSearchCriteria");
    NAV_LOG_ENTRY();

    do
    {
        num_of_srh_params = sizeof(params_to_be_read) / sizeof(nav_pgn_int_srh_criteria_tempstruct);

        VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(*pNum_of_srh_criteria + num_of_srh_params);

        for(param_indx = 0; (param_indx < num_of_srh_params);
            param_indx++)
        {
            if(pGsa_Srh_string_Info->string_fields & params_to_be_read[param_indx].gsa_param_type)
            {
                pOutStruct[*pNum_of_srh_criteria].bracket_close = 1;
                pOutStruct[*pNum_of_srh_criteria].grp_start = 0;
                pOutStruct[*pNum_of_srh_criteria].grp_end = 0;
                pOutStruct[*pNum_of_srh_criteria].mapped_nav_param_type =
                                                            (NAV_PARAM_SEARCH_CRITERIA)params_to_be_read[param_indx].mapped_nav_param_type;

                pOutStruct[*pNum_of_srh_criteria].nav_op = params_to_be_read[param_indx].nav_op;

                pOutStruct[*pNum_of_srh_criteria].nav_log_op = NAV_LOGICAL_OP_AND;

                pOutStruct[*pNum_of_srh_criteria].pValue = (UBYTE*)NAV_Plugin_Malloc(
                                                                        NAV_MAX_STR_LEN * sizeof(UBYTE));

                memset(pOutStruct[*pNum_of_srh_criteria].pValue, 0x0, NAV_MAX_STR_LEN);


                int_status = NAV_Plugin_Util_ReadSystemStringIntoBuffer(
                                                pGsa_Srh_string_Info->search_string.string.system_string,
                                                (NAV_MAX_STR_LEN - 1), /* -1 for Null byte */
                                                pOutStruct[*pNum_of_srh_criteria].pValue);

                (*pNum_of_srh_criteria)++;
            }
        }

        if(*pNum_of_srh_criteria > 0)
        {
            pOutStruct[*pNum_of_srh_criteria-1].bracket_close = 1;
            pOutStruct[*pNum_of_srh_criteria-1].nav_log_op = NAV_LOGICAL_OP_AND;
        }
    } while(0);

    return int_status;

}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_SetNAVSearchCriteria
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_INT_SetNAVSearchCriteria(
                                    NAV_IN    GSA_SEARCH_SOURCE search_source,
                                    NAV_IN  NAV_SRH_PGN_SEARCH_SESSION*  psession,
                                    NAV_IN  PARAMBAG_PARAMETER_BAG      nav_parambag)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_UBYTE num_of_srh_criteria = 0;
    static nav_pgn_int_srh_criteria_outtempstruct srh_criteria[NAV_MAX_SRH_CRITERIA] = {{NAV_SEARCH_NONE}};
    NAV_SEARCH_SEARCH_CRITERIA* pNav_srh_criteria = NULL;
    PARAMBAG_AGGREGATE_DATA aggr_data = {0};

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_SetNAVSearchCriteria");
    NAV_LOG_ENTRY();

    do
    {
        memset(srh_criteria, 0x00, NAV_MAX_SRH_CRITERIA * sizeof(nav_pgn_int_srh_criteria_outtempstruct));

        /* Get search criteria out of GSA search string fields if passed */
        if ((NULL != psession->nsp_nav_gsa_srhconfig) &&
            (GSA_STRING_TYPE_SYSTEM_STRING == psession->nsp_nav_gsa_srhconfig->search_string_info.search_string.string_type) &&
            (SYSTEMSTRING_NULL_HANDLE != psession->nsp_nav_gsa_srhconfig->search_string_info.search_string.string.system_string))
        {
            /* Take out GSA search configurations from Search session */
            if (NAV_PGN_STATUS_OK != NAV_Plugin_INT_ReadGSASearchStringFieldsForSearchCriteria(
                                                &(psession->nsp_nav_gsa_srhconfig->search_string_info),
                                                &num_of_srh_criteria,
                                                srh_criteria))
            {

                NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Reading search string fields for search criteria has failed: num of srh criteria till now[%d]",
                        num_of_srh_criteria));
                break;
            }
        }

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                "Read search string fields for search criteria  num of srh criteria till now[%d] for search source[%d]",
                num_of_srh_criteria,
                search_source));

        if (NAV_PGN_STATUS_OK != NAV_Plugin_INT_ReadGSASearchSourceForSearchCriteria(
                                                    psession->input_params,
                                                    &num_of_srh_criteria,
                                                    srh_criteria))
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                    "ReadGSASearchSourceForSearchCriteria has failed: num of srh criteria till now[%d]",
                    num_of_srh_criteria));
            break;
        }

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                    "Set search criteria to NAV; number of search criteria[%d]",
                    num_of_srh_criteria));

        /*Get search criteria out of GSA parambag*/
        if (NAV_PGN_STATUS_OK != NAV_Plugin_INT_ReadGSAParamBagForSearchCriteria(
                                                    psession->input_params,
                                                    &num_of_srh_criteria,
                                                    srh_criteria))
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                    "ReadGSAParamBagForSearchCriteria has failed: num of srh criteria till now[%d]",
                    num_of_srh_criteria));
            break;

        }

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                    "Set search criteria to NAV; number of search criteria[%d]",
                    num_of_srh_criteria));

        /**********************************HACK FOR MRDVR FOR NOT SEARCHING THE XPUSH EVENTS**************/
        if(psession->pgn_instance_handle->server_type == NAV_PGN_INSTANCE_MGR_SERVERTYPE_MRDVR)
        {
            VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(num_of_srh_criteria + 1);

            if(num_of_srh_criteria > 0)
            {
                srh_criteria[num_of_srh_criteria].nav_log_op = NAV_LOGICAL_OP_AND;
            }
            srh_criteria[num_of_srh_criteria].mapped_nav_param_type = NAV_SEARCH_BOOKING_SOURCE;
            srh_criteria[num_of_srh_criteria].nav_op = NAV_OPERATOR_NOT_EQUAL_TO;
            srh_criteria[num_of_srh_criteria].nav_log_op = NAV_LOGICAL_OP_NONE;
            srh_criteria[num_of_srh_criteria].bracket_close = 1;
            srh_criteria[num_of_srh_criteria].grp_start = 0;
            srh_criteria[num_of_srh_criteria].grp_end = 0;

            srh_criteria[num_of_srh_criteria].pValue = (UBYTE*)NAV_Plugin_Malloc(
                                                                    NAV_MAX_STR_LEN * sizeof(UBYTE));

            sprintf(srh_criteria[num_of_srh_criteria].pValue, "%d",
                        GSA_DVR_BOOKING_SOURCE_PUSH_SIGNUP);

            num_of_srh_criteria++;

        }
        /**********************************HACK END*******************************************************/

        if(num_of_srh_criteria == 0)
        {
            /*Search for all content*/
            srh_criteria[num_of_srh_criteria].mapped_nav_param_type = NAV_SEARCH_ALL;
            srh_criteria[num_of_srh_criteria].nav_op = NAV_OPERATOR_NONE;
            srh_criteria[num_of_srh_criteria].nav_log_op = NAV_LOGICAL_OP_NONE;
            srh_criteria[num_of_srh_criteria].bracket_close = 1;
            srh_criteria[num_of_srh_criteria].grp_start = 0;
            srh_criteria[num_of_srh_criteria].grp_end = 0;
            srh_criteria[num_of_srh_criteria].pValue = NULL;
            num_of_srh_criteria++;
        }

        pNav_srh_criteria = (NAV_SEARCH_SEARCH_CRITERIA*)NAV_Plugin_Malloc(sizeof(NAV_SEARCH_SEARCH_CRITERIA));
        memset(pNav_srh_criteria , 0x00, sizeof(NAV_SEARCH_SEARCH_CRITERIA));

        psession->pNav_srh_crit = pNav_srh_criteria;

        /*Combine above two and Form Search criteria in Navigator format*/
        if(NAV_PGN_STATUS_OK != NAV_Plugin_INT_FormNAVSearchCriteria(
                                                        num_of_srh_criteria,
                                                        srh_criteria,
                                                        pNav_srh_criteria))
        {
            break;
        }

        /************Finally Set NAV SRH ASSET TYPES in NAV PARAMBAG START*******************/
        aggr_data.data     = pNav_srh_criteria;
        aggr_data.data_len = sizeof(NAV_SEARCH_SEARCH_CRITERIA);

        if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_SetParamInNAVParambag(
                                                    nav_parambag,
                                                    (NAV_UINT32)NAV_PARAM_TYPE_SEARCH_SEARCH_CRITERIA,
                                                    (NAV_UINT32)PARAMBAG_PARAM_DATATYPE_AGGREGATE,
                                                    &aggr_data))
        {
            break;
        }

        int_status = NAV_PGN_STATUS_OK;

    }while(0);

    NAV_LOG_EXIT();

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FreeNAVSearchFilters
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
void NAV_Plugin_INT_FreeNAVSearchFilters(
                NAV_SEARCH_REQD_FILTERS * pNav_srh_filters)
{
    if( NULL != pNav_srh_filters->filter_type)
    {
        NAV_Plugin_Free(pNav_srh_filters->filter_type);
    }

    NAV_Plugin_Free(pNav_srh_filters);
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_SetSearchFiltersForMediashare
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static NAV_PGN_INT_STATUS  NAV_Plugin_INT_SetSearchFiltersForMediashare(
                                        NAV_OUT NAV_UBYTE* pNum_of_srh_filters,
                                        NAV_OUT NAV_PARAM_FILTER_TYPE* pOutStruct)
{
    NAV_UBYTE filt_indx = 0;
    NAV_ULONG num_of_params = 0;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_UINT32 params_to_be_read[] =
    {
        (NAV_UINT32)NAV_FILTER_ALL
    };
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_SetSearchFiltersForMediashare");
    NAV_LOG_ENTRY();

    num_of_params = (sizeof(params_to_be_read) / sizeof(params_to_be_read[0]));

    if(num_of_params < NAV_MAX_SRH_FILTERS)
    {
        for(filt_indx = 0; filt_indx < num_of_params; filt_indx++)
        {
            pOutStruct[*pNum_of_srh_filters] = (NAV_PARAM_FILTER_TYPE)params_to_be_read[filt_indx];

            (*pNum_of_srh_filters)++;
        }

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                    "Numebr of search fiotlers from this call [%d]",
                    *pNum_of_srh_filters));
        int_status = NAV_PGN_STATUS_OK;
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                    "Number of navigator filters increased; supported [%d], required [%d]",
                    NAV_MAX_SRH_FILTERS,
                    num_of_params));
    }
    NAV_LOG_EXIT();

    return int_status;

}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_SetSearchFiltersForMediashare
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static NAV_PGN_INT_STATUS  Nav_Plugin_INT_SetSearchFiltersForMRDVR(
                                            NAV_OUT NAV_UBYTE* pNum_of_srh_filters,
                                            NAV_OUT NAV_PARAM_FILTER_TYPE* pOutStruct)
{
    NAV_UBYTE filt_indx = 0;
    USHORT num_of_params = (sizeof(g_nav_pgn_mrdvr_filters)/sizeof(g_nav_pgn_mrdvr_filters[0]));
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("Nav_Plugin_INT_SetSearchFiltersForMRDVR");
    NAV_LOG_ENTRY();

    if(num_of_params < NAV_MAX_SRH_FILTERS)
    {
        for(filt_indx = 0; filt_indx < num_of_params; filt_indx++)
        {
            pOutStruct[*pNum_of_srh_filters] = (NAV_PARAM_FILTER_TYPE)g_nav_pgn_mrdvr_filters[filt_indx];

            (*pNum_of_srh_filters)++;
        }

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                    "Numebr of search fiotlers from this call [%d]",
                    *pNum_of_srh_filters));

        int_status = NAV_PGN_STATUS_OK;
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                    "Number of navigator filters increased; supported [%d], required [%d]",
                    NAV_MAX_SRH_FILTERS,
                    num_of_params));
    }

    NAV_LOG_EXIT();

    return int_status;
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_AllocateMemoryforNavFilters
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_INT_AllocateMemoryforNavFilters(
                                        NAV_UBYTE num_of_srh_filters,
                                        NAV_SEARCH_REQD_FILTERS** ppNav_reqd_filters)
{
    NAV_SEARCH_REQD_FILTERS* pNav_reqd_filters = NULL;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_AllocateMemoryforNavFilters");
    NAV_LOG_ENTRY();

    do
    {
        pNav_reqd_filters = (NAV_SEARCH_REQD_FILTERS*)NAV_Plugin_Malloc(sizeof(NAV_SEARCH_REQD_FILTERS));
        if(!pNav_reqd_filters)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Memory alloc failed for search filters; SYSTEM may crash;"));
            break;
        }

        memset(pNav_reqd_filters, 0x00, sizeof(NAV_SEARCH_REQD_FILTERS));

        if(NULL == (pNav_reqd_filters->filter_type =
                                (NAV_PARAM_FILTER_TYPE*)NAV_Plugin_Malloc(
                                            num_of_srh_filters * sizeof(NAV_PARAM_FILTER_TYPE))))
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Memory alloc failed for search filters; SYSTEM may crash;"));
            break;
        }

        *ppNav_reqd_filters = pNav_reqd_filters;

        int_status = NAV_PGN_STATUS_OK;

    }while(0);

    NAV_LOG_EXIT();

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FillSearchFiltersInMemory
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_INT_FillSearchFiltersInMemory(
                    NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* psession,
                    NAV_UBYTE* pNum_of_srh_filters)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    if(psession->pgn_instance_handle->server_type == NAV_PGN_INSTANCE_MGR_SERVERTYPE_MRDVR)
    {
        int_status = Nav_Plugin_INT_SetSearchFiltersForMRDVR(
                                                pNum_of_srh_filters,
                                                psession->pNav_srh_filters->filter_type);
    }
    else
    {
        int_status = NAV_Plugin_INT_SetSearchFiltersForMediashare(
                                                pNum_of_srh_filters,
                                                psession->pNav_srh_filters->filter_type);
    }

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_SetSearchFiltersInNavParamBag
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_INT_SetSearchFiltersInNavParamBag(
                                NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* psession,
                                PARAMBAG_PARAMETER_BAG      nav_parambag)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    PARAMBAG_AGGREGATE_DATA aggr_data = {0};

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_SetSearchFiltersInNavParamBag");
    NAV_LOG_ENTRY();

    aggr_data.data     = psession->pNav_srh_filters;
    aggr_data.data_len = sizeof(NAV_SEARCH_REQD_FILTERS);

    if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_SetParamInNAVParambag(
                                                nav_parambag,
                                                (NAV_UINT32)NAV_PARAM_TYPE_SEARCH_FILTERS,
                                                (NAV_UINT32)PARAMBAG_PARAM_DATATYPE_AGGREGATE,
                                                &aggr_data))
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                    "Setiing the nav filters in Navigator param bag failed"));
    }
    else
    {
        int_status = NAV_PGN_STATUS_OK;
    }

    NAV_LOG_EXIT();

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_SetNAVSearchFilters
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_INT_SetNAVSearchFilters(
                                    NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* psession,
                                    PARAMBAG_PARAMETER_BAG      nav_parambag)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_UBYTE num_of_srh_filters = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_SetNAVSearchFilters");
    NAV_LOG_ENTRY();

    int_status = NAV_Plugin_INT_AllocateMemoryforNavFilters(
                                NAV_MAX_SRH_FILTERS, &psession->pNav_srh_filters);

    if(NAV_PGN_STATUS_OK == int_status)
    {
        if(NAV_PGN_STATUS_OK == (int_status = NAV_Plugin_INT_FillSearchFiltersInMemory(
                                                        psession, &num_of_srh_filters)))
        {
            psession->pNav_srh_filters->no_of_values = num_of_srh_filters;

            int_status = NAV_Plugin_INT_SetSearchFiltersInNavParamBag(psession, nav_parambag);
        }
    }

    NAV_LOG_EXIT();

    return int_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_CheckIfSearchALLAssetTypes
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static BOOLEAN NAV_Plugin_INT_CheckIfSearchALLAssetTypes(
                                    NAV_IN uint32_t    gsa_srh_asset_types)
{
    BOOLEAN search_all_assets = FALSE;

    if((gsa_srh_asset_types == GSA_SEARCH_DLNA_ITEM_ALL)
        || (gsa_srh_asset_types == GSA_SEARCH_DLNA_ITEM_INVALID))
    {
        search_all_assets = TRUE;
    }

    return search_all_assets;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ReadGSASrhAssetTypes
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_ReadGSASrhAssetTypes(
                                    NAV_IN NAV_UINT32  gsa_srh_asset_types,
                                    NAV_OUT NAV_UBYTE* pNum_of_srh_criteria,
                                    NAV_OUT NAV_OBJECT_TYPE* pOutStruct)
{
    NAV_UBYTE param_indx = 0;

    nav_pgn_int_mapping_tmpstruct  params_to_be_read[] =
    {
        { (NAV_UINT32)GSA_SEARCH_DLNA_ITEM_IMAGE_ITEM,                  (NAV_UINT32)CDS_IMAGE_ITEM },
        { (NAV_UINT32)GSA_SEARCH_DLNA_ITEM_AUDIO_ITEM,                  (NAV_UINT32)CDS_AUDIO_ITEM },
        { (NAV_UINT32)GSA_SEARCH_DLNA_ITEM_VIDEO_ITEM,                  (NAV_UINT32)CDS_VIDEO_ITEM },
        { (NAV_UINT32)GSA_SEARCH_DLNA_ITEM_IMAGE_PHOTO_ITEM,            (NAV_UINT32)CDS_PHOTO },
        { (NAV_UINT32)GSA_SEARCH_DLNA_ITEM_AUDIO_MUSIC_TRACK_ITEM,      (NAV_UINT32)CDS_MUSIC_TRACK },
        { (NAV_UINT32)GSA_SEARCH_DLNA_ITEM_AUDIO_MUSIC_BROADCAST_ITEM , (NAV_UINT32)CDS_AUDIO_BROADCAST },
        { (NAV_UINT32)GSA_SEARCH_DLNA_ITEM_AUDIO_BOOK_ITEM,             (NAV_UINT32)CDS_AUDIO_BOOK },
        { (NAV_UINT32)GSA_SEARCH_DLNA_ITEM_VIDEO_BROADCAST_ITEM,        (NAV_UINT32)CDS_VIDEO_BROADCAST },
        { (NAV_UINT32)GSA_SEARCH_DLNA_ITEM_VIDEO_MUSICCLIP_ITEM,        (NAV_UINT32)CDS_MUSIC_VIDEOCLIP },
        { (NAV_UINT32)GSA_SEARCH_DLNA_ITEM_INVALID,                     (NAV_UINT32)CDS_DUMMY}
    };

    if( TRUE == NAV_Plugin_INT_CheckIfSearchALLAssetTypes(gsa_srh_asset_types))
    {
        pOutStruct[*pNum_of_srh_criteria]  = PRIVATE_ALL_ITEM_TYPE;
        (*pNum_of_srh_criteria)++;
    }
    else
    {
        for(param_indx = 0; params_to_be_read[param_indx].gsa_param != (NAV_UINT32)GSA_SEARCH_DLNA_ITEM_INVALID; param_indx++)
        {
            if(gsa_srh_asset_types & params_to_be_read[param_indx].gsa_param)
            {
                pOutStruct[*pNum_of_srh_criteria]  = (NAV_OBJECT_TYPE)params_to_be_read[param_indx].mapped_nav_param;
                (*pNum_of_srh_criteria)++;
            }
        }
    }

}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FreeNAVSearchAssetTypes
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
void NAV_Plugin_INT_FreeNAVSearchAssetTypes(
                        NAV_SEARCH_REQD_ASSET_TYPE* pNav_srh_assettypes)
{
    if( NULL != pNav_srh_assettypes->reqd_asset_type)
    {
        NAV_Plugin_Free(pNav_srh_assettypes->reqd_asset_type);
    }

    if( NULL != pNav_srh_assettypes->logical_operator)
    {
        NAV_Plugin_Free(pNav_srh_assettypes->logical_operator);
    }

    NAV_Plugin_Free(pNav_srh_assettypes);
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_FormNAVSearchAssetTypes
*
******************************************************************************/
/*!
*  \brief:
*  \param[in]:
*
*
*  \param[out]:
*  \return: None
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_INT_FormNAVSearchAssetTypes(
                            NAV_UBYTE num_of_srh_assettypes,
                            NAV_OBJECT_TYPE* pSrh_assettypes,
                            NAV_SEARCH_REQD_ASSET_TYPE* pNav_srh_assettypes)
{
    NAV_UBYTE srh_asset_type_indx = 0;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_FormNAVSearchAssetTypes");
    NAV_LOG_ENTRY();

    do
    {
        if(NULL == (pNav_srh_assettypes->reqd_asset_type = (NAV_OBJECT_TYPE*)NAV_Plugin_Malloc(
                num_of_srh_assettypes * sizeof(NAV_OBJECT_TYPE))))
        {
            break;
        }

        if(NULL == (pNav_srh_assettypes->logical_operator = (NAV_LOGICAL_OPERATOR*)NAV_Plugin_Malloc(
                                                num_of_srh_assettypes* sizeof(NAV_LOGICAL_OPERATOR))))
        {
            break;
        }

        pNav_srh_assettypes->no_of_values = num_of_srh_assettypes;

        for(srh_asset_type_indx = 0; srh_asset_type_indx < num_of_srh_assettypes; srh_asset_type_indx++)
        {
            pNav_srh_assettypes->reqd_asset_type[srh_asset_type_indx] =
                                                                    pSrh_assettypes[srh_asset_type_indx];

            pNav_srh_assettypes->logical_operator[srh_asset_type_indx] = NAV_LOGICAL_OP_OR;
        }

        pNav_srh_assettypes->logical_operator[num_of_srh_assettypes - 1] = NAV_LOGICAL_OP_NONE;

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                    "Set search assettypes to NAV; number of search asset types[%d]",
                    num_of_srh_assettypes));

        for(srh_asset_type_indx = 0; srh_asset_type_indx < num_of_srh_assettypes; srh_asset_type_indx++)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "search asset[%d] asset type=[%d], logop = [%d]",
                        srh_asset_type_indx,
                        pNav_srh_assettypes->reqd_asset_type[srh_asset_type_indx],
                        pNav_srh_assettypes->logical_operator[srh_asset_type_indx]));
        }

        int_status = NAV_PGN_STATUS_OK;
    }while(0);
    NAV_LOG_EXIT();

    return int_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_SetNAVSearchAssetTypes
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_INT_SetNAVSearchAssetTypes(
                                NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* psession,
                                    PARAMBAG_PARAMETER_BAG      nav_parambag)

{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    PARAMBAG_AGGREGATE_DATA aggr_data = {0};
    uint32_t asset_types = 0;
    NAV_SEARCH_REQD_ASSET_TYPE* pNav_srh_assets = NULL;
    NAV_OBJECT_TYPE set_asset_types[NAV_MAX_SRH_ASSETTYPES] = {CDS_DUMMY};
    NAV_UBYTE num_of_assets_set = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_SetNAVSearchAssetTypes");
    NAV_LOG_ENTRY();

    do
    {
        if(psession->pgn_instance_handle->server_type == NAV_PGN_INSTANCE_MGR_SERVERTYPE_MRDVR)
        {
            /*Search asset types not to be set in case server is MRDVR */
            int_status = NAV_PGN_STATUS_OK;
            break;
        }

        (void)NAV_Plugin_Util_GetParamValueFromGSAParamBag(
                                        psession->input_params,
                                        GSA_PARAM_TYPE_DLNA_ASSET_FLAG,
                                        sizeof(uint32_t),
                                        &asset_types);

        NAV_Plugin_INT_ReadGSASrhAssetTypes(
                                (NAV_UINT32)asset_types,
                                 &num_of_assets_set,
                                 set_asset_types);

        pNav_srh_assets = (NAV_SEARCH_REQD_ASSET_TYPE*)NAV_Plugin_Malloc(sizeof(NAV_SEARCH_REQD_ASSET_TYPE));
        memset(pNav_srh_assets , 0x00, sizeof(NAV_SEARCH_REQD_ASSET_TYPE));

        psession->pNav_srh_assettypes = pNav_srh_assets;

        NAV_Plugin_INT_FormNAVSearchAssetTypes(num_of_assets_set, set_asset_types, pNav_srh_assets) ;

        /************Finally Set NAV SRH ASSET TYPES in NAV PARAMBAG START*******************/
        aggr_data.data     = pNav_srh_assets;
        aggr_data.data_len = sizeof(NAV_SEARCH_REQD_ASSET_TYPE);

        if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_SetParamInNAVParambag(
                                            nav_parambag,
                                            (NAV_UINT32)NAV_PARAM_TYPE_SEARCH_REQD_ASSET_TYPE,
                                            (NAV_UINT32)PARAMBAG_PARAM_DATATYPE_AGGREGATE,
                                            &aggr_data))
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "Not able to set server URI info in NAV PARAMBAG; cant proceed :("));
            break;
        }

        int_status = NAV_PGN_STATUS_OK;

    }while(0);

    NAV_LOG_EXIT();


    return int_status;
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_SetNAVSearchConfig
*
******************************************************************************/
/*!
*  \brief: Gsa search configurations adn GSA parambag must be set before making a call
*           to this function.
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_INT_SetNAVSearchConfig(
                                NAV_IN  NAV_SRH_PGN_SEARCH_SESSION* psession,
                                PARAMBAG_PARAMETER_BAG nav_param_bag)
{/*CQ01461654*/
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    SYSTEMSTRING_Handle sysstr_handle = NULL;
    PARAMBAG_AGGREGATE_DATA aggr_data = {0};
    NAV_SEARCH_CONFIGURATION nav_srh_config = {{0}};
    GSA_PARAMETER_BAG gsa_param_bag;
    GSA_SERVER_INFO_LIST serv_uri_list = {0};
    NAV_UINT32              match_indx = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_SetNAVSearchConfig");
    NAV_LOG_ENTRY();

    do
    {
        gsa_param_bag =  psession->input_params;

        if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_GetParamValueFromGSAParamBag(
                                        gsa_param_bag,
                                        GSA_PARAM_TYPE_SERVER_URI_LIST,
                                        sizeof(GSA_SERVER_INFO_LIST),
                                        &serv_uri_list))
        {/*CQ01461654*/
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "Get param type GSA_PARAM_TYPE_SERVER_URI_LIST from GSA parambag FAILURE: parambag address[%x]",
                      gsa_param_bag));

            /*Hardcoded PVR container ID for MRDVR phase 2*/
            strcpy((char *)nav_srh_config.object_id, (char*)psession->pgn_instance_handle->pvr_container_id);

            NAV_LOG_HIGH_REPORT((
                        NAV_TRACE_INFO_HIGH_REPORT,
                        "Search Server Object ID Value:[%s]",
                        nav_srh_config.object_id));
        }
        else
        {
            match_indx = psession->indx_in_searchserver_info_list;

            /************Set NAV SRH CONFIG OBJECT ID  START*******************/
            NAV_LOG_HIGH_REPORT((
                        NAV_TRACE_INFO_HIGH_REPORT,
                        "Match Index in server URI list is [%d], num_servers[%d]\n",
                        match_indx, serv_uri_list.num_of_servers));

            sysstr_handle = serv_uri_list.server_info_list[match_indx].object_id.string.system_string;
            if(NAV_PGN_STATUS_OK !=  NAV_Plugin_Util_ReadSystemStringIntoBuffer(
                                                                        sysstr_handle,
                                                                        sizeof(nav_srh_config.object_id),
                                                                        nav_srh_config.object_id))
            {

                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "SYSTEMSTRING_GetBytes from search server object ID : FAILURE"));
            }
            else
            {
                NAV_LOG_HIGH_REPORT((
                            NAV_TRACE_INFO_HIGH_REPORT,
                            "Search Server Object ID[%d] Value:[%s]",
                            match_indx,
                            nav_srh_config.object_id));
            }
        }

        /************Set NAV SRH CONFIG other fields START*******************/

        nav_srh_config.max_results_req = psession->nsp_nav_gsa_srhconfig->max_results_req;
        nav_srh_config.time_out_limit =  (NAV_ULONG)psession->nsp_nav_gsa_srhconfig->time_out_limit;

        /*ASK: map the gsa search language to NAV search language*/
        nav_srh_config.search_lang = NAV_LANGUAGE_ENGLISH;

        /************Finally Set NAV SRH CONFIG in NAV PARAMBAG START*******************/
        aggr_data.data     = &nav_srh_config;
        aggr_data.data_len = sizeof(NAV_SEARCH_CONFIGURATION);

        if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_SetParamInNAVParambag(
                                            nav_param_bag,
                                            (NAV_UINT32)NAV_PARAM_TYPE_SEARCH_CONFIGURATION,
                                            (NAV_UINT32)PARAMBAG_PARAM_DATATYPE_AGGREGATE,
                                            &aggr_data))
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "Not able to set server URI info in NAV PARAMBAG; cant proceed :("));
            break;
        }

        int_status = NAV_PGN_STATUS_OK;

    }while(0);

    NAV_LOG_EXIT();

    return int_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_GetandSetPartialDeviceInfoInNAVParambag
*
******************************************************************************/
/*!
*  \brief: This function validates the sort criteria against the plugin instance
*           server sort capabilities.
*  \param[in] : pPgn_instance: Pointer to plugin instance on which validation call is made.
*               criteria_bag : GSA parambag handle.
*  \param[out]: None
*  \return:     validation_success: Whether validated or not.
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_INT_GetandSetPartialDeviceInfoInNAVParambag(
                                            NAV_SRH_PGN_INSTANCE* pPgn_instance,
                                            PARAMBAG_PARAMETER_BAG nav_param_bag)
{
    NAV_PARTIAL_DEVICE_INFO* pPartial_dev_info = {0};
    NAV_PGN_INT_STATUS       int_status = NAV_PGN_STATUS_NOT_OK;
    PARAMBAG_AGGREGATE_DATA aggr_data = {0};
    NAV_OPERATION_HANDLE session_handle = NAV_OP_INVALID_HANDLE;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_GetandSetPartialDeviceInfoInNAVParambag");
    NAV_LOG_ENTRY();

    do
    {
        pPartial_dev_info = (NAV_PARTIAL_DEVICE_INFO*) NAV_Plugin_Malloc(
                                                                sizeof(NAV_PARTIAL_DEVICE_INFO));
        if(pPartial_dev_info == NULL)
        {
            NAV_LOG_CRITICAL((
                    NAV_TRACE_INFO_CRITICAL,
                    "!!!!! Memory allocation failed - [device_info_req->application_mem]"));
            break;
        }

        memset( pPartial_dev_info, 0x00, sizeof(NAV_PARTIAL_DEVICE_INFO));

        /* Set Device Type in parambag*/
		/*ULive01461654*/
        session_handle = NAV_Plugin_GetDiscSessionIDByServerType(pPgn_instance->server_type);
        int_status = NAV_Plugin_Mgr_GetPartialDeviceInfo(
                                            session_handle,
                                            pPgn_instance->device_id,
                                            pPartial_dev_info);

        if(int_status == NAV_PGN_STATUS_OK)
        {
            aggr_data.data     = pPartial_dev_info;
            aggr_data.data_len = sizeof(NAV_PARTIAL_DEVICE_INFO);

            int_status = NAV_Plugin_Util_SetParamInNAVParambag(
                                                nav_param_bag,
                                                (NAV_UINT32)NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO,
                                                (NAV_UINT32)PARAMBAG_PARAM_DATATYPE_AGGREGATE,
                                                &aggr_data);

            NAV_LOG_CAUTION((
                      NAV_TRACE_INFO_CAUTION,
                      "Setting PDN info to nav parambag friendly name:[%s] , UPNP clent handle[%lu], CDS handle[%lu], status:%d",
                      pPartial_dev_info->friendly_name,
                      pPartial_dev_info->upnp_wrap_client_handle,
                      pPartial_dev_info->cds_service_handle,
                      int_status));
        }
    }while(0);

    if(pPartial_dev_info != NULL)
    {
        NAV_Plugin_Free(pPartial_dev_info);
    }

    NAV_LOG_EXIT();

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_SetSearchParamsInNAVParamBag
*
******************************************************************************/
/*!
*  \brief: This function validates the sort criteria against the plugin instance
*           server sort capabilities.
*  \param[in] : pPgn_instance: Pointer to plugin instance on which validation call is made.
*               criteria_bag : GSA parambag handle.
*  \param[out]: None
*  \return:     validation_success: Whether validated or not.
*
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_INT_SetSearchParamsInNAVParamBag(
                                                    NAV_IN    GSA_SEARCH_SOURCE search_source,
                                                    NAV_SRH_PGN_SEARCH_SESSION  *psearch_session,
                                                    PARAMBAG_PARAMETER_BAG      nav_parambag )
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    int device = (int)DLNA_DMP;
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_SetSearchParamsInNAVParamBag");
    NAV_LOG_ENTRY();

    do
    {
        /*Get and Set Partial device info to Navigator parambag*/
        if(NAV_PGN_STATUS_OK != NAV_Plugin_INT_GetandSetPartialDeviceInfoInNAVParambag(
                                                        psearch_session->pgn_instance_handle,
                                                        nav_parambag))
        {
             NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "Setting PDN to Navigator failure"));
            break;
        }

        /*Set type of device to Navigator parambag*/
        if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_SetParamInNAVParambag(
                                                    nav_parambag,
                                                    (NAV_UINT32)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE,
                                                    (NAV_UINT32)PARAMBAG_PARAM_DATATYPE_INT,
                                                    &device ))
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "Not able to set param type in NAV PARAMBAG; cant proceed :("));
        }

        /* Set Search config in parambag*/
        if(NAV_PGN_STATUS_OK != NAV_Plugin_INT_SetNAVSearchConfig(
                                                        psearch_session,
                                                        nav_parambag))
        {
             NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "NAV_Plugin_INT_SetNAVSearchConfig FAILURE"));
            break;
        }

        /* Set Search asset types in parambag*/
        if(NAV_PGN_STATUS_OK != NAV_Plugin_INT_SetNAVSearchAssetTypes(
                                                            psearch_session,
                                                            nav_parambag))
        {
             NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "NAV_Plugin_INT_SetNAVSearchAssetTypes FAILURE"));
            break;
        }

        /* Set Search Filters in parambag*/
        if(NAV_PGN_STATUS_OK != NAV_Plugin_INT_SetNAVSearchFilters(
                                                            psearch_session,
                                                            nav_parambag))
        {
             NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "NAV_Plugin_INT_SetNAVSearchFilters FAILURE"));
            break;
        }

        /* Set Search Criteria in parambag*/
        if(NAV_PGN_STATUS_OK != NAV_Plugin_INT_SetNAVSearchCriteria(
                                                        search_source,
                                                        psearch_session,
                                                        nav_parambag))
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                    "NAV_Plugin_INT_SetNAVSearchCriteria FAILURE"));
            break;
        }

        /* Set Sort Criteria in parambag*/
        if(NAV_PGN_STATUS_OK != NAV_Plugin_INT_SetNAVSortCriteria(
                                                        psearch_session,
                                                        nav_parambag))
        {
             NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "NAV_Plugin_INT_SetNAVSortCriteria FAILURE"));
            break;
        }

        int_status = NAV_PGN_STATUS_OK;
    }while(0);
    NAV_LOG_EXIT();

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_InitSearchSsnFieldsFromGSAParambag
*
******************************************************************************/
/*!
*  \brief: This function validates the sort criteria against the plugin instance
*           server sort capabilities.
*  \param[in] : pPgn_instance: Pointer to plugin instance on which validation call is made.
*               criteria_bag : GSA parambag handle.
*  \param[out]: None
*  \return:     validation_success: Whether validated or not.
*
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_INT_InitSearchSsnFieldsFromGSAParambag(
                                        NAV_IN    GSA_PARAMETER_BAG criteria_bag,
                                                        NAV_SRH_PGN_SEARCH_SESSION  *psearch_session )
{/*CQ1461654*/
    GSA_SERVER_INFO_LIST   serv_uri_list = {0};
    NAV_UINT32 match_indx;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_InitSearchSsnFieldsFromGSAParambag");
    NAV_LOG_ENTRY();

    do
    {
        /*index of search server list to which this search session belongs*/
        if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_GetParamValueFromGSAParamBag(
                                        criteria_bag,
                                        GSA_PARAM_TYPE_SERVER_URI_LIST,
                                        sizeof(GSA_SERVER_INFO_LIST),
                                        &serv_uri_list))
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "Get param type GSA_PARAM_TYPE_SERVER_URI_LIST from GSA parambag FAILURE"));
        }
        else
        {
            if(FALSE == NAV_Plugin_INT_FindMatchInGSAServerInfoList(
                                                               psearch_session->pgn_instance_handle,
                                                               &serv_uri_list,
                                                               &match_indx))
            {

                NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                              "Could not find match in server info provided in GSA"));
                break;
            }
            psearch_session->indx_in_searchserver_info_list = match_indx;

        }
        /*partial threshold and timeout limit*/
        if(NULL == (psearch_session->nsp_nav_gsa_srhconfig =
                    (GSA_SEARCH_CONFIGURATIONS*)NAV_Plugin_Malloc(sizeof(GSA_SEARCH_CONFIGURATIONS))))
        {
             NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "NAV_Plugin_Malloc for NAV search config Failure"));
            break;
        }

        if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_GetParamValueFromGSAParamBag(
                                                    criteria_bag,
                                                    GSA_PARAM_TYPE_SEARCH_CONFIGURATION,
                                                    sizeof(GSA_SEARCH_CONFIGURATIONS),
                                                    (psearch_session->nsp_nav_gsa_srhconfig)))
        {
             NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "NAV_Plugin_GetGSASearchConfig from Parambag: FAILURE:"));
            break;
        }

        psearch_session->partial_threshold =
            (NAV_UINT32)psearch_session->nsp_nav_gsa_srhconfig->partial_threshold;

        /*Loss of fidelity; OSSemPend accept value in ushort*/
        psearch_session->time_out_limit =
            (NAV_USHORT)psearch_session->nsp_nav_gsa_srhconfig->time_out_limit;

        psearch_session->max_results_reqd =
                (NAV_ULONG)psearch_session->nsp_nav_gsa_srhconfig->max_results_req;

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "search session: 0x%x   partial_threshold: [%d], psearch_session->time_out_limit:[%d]",
                        psearch_session,
                        psearch_session->partial_threshold,
                        psearch_session->time_out_limit));

        int_status = NAV_PGN_STATUS_OK;
    }while(0);
    NAV_LOG_EXIT();

    return int_status;
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ValidateSortCriteria
*
******************************************************************************/
/*!
*  \brief: This function validates the sort criteria against the plugin instance
*           server sort capabilities.
*  \param[in] : pPgn_instance: Pointer to plugin instance on which validation call is made.
*               criteria_bag : GSA parambag handle.
*  \param[out]: None
*  \return:     validation_success: Whether validated or not.
*
******************************************************************************/
BOOLEAN NAV_Plugin_INT_ValidateSortCriteria(
                                        NAV_IN  NAV_SRH_PGN_INSTANCE* pPgn_instance,
                                        NAV_IN  GSA_PARAMETER_BAG criteria_bag)
{
    BOOLEAN validation_success = FALSE;
    GSA_SEARCH_CONFIGURATIONS search_config;
    NAV_UINT32 supported_sort_fields = {0};
    NAV_UINT32 gsa_sort_fields = {0};
    NAV_UINT32 sort_crit_indx = 0;

    GSA_SORT_FIELD gsa_params_to_validate[] =
    {
        GSA_RESULT_SORT_FIELD_RESULT_NAME,
        GSA_RESULT_SORT_FIELD_START_TIME,
        GSA_RESULT_SORT_FIELD_DOWNLOAD_END_TIME,
        GSA_RESULT_SORT_FIELD_LOGICAL_CHANNEL_NUMBER, /*ULive01505195*/
        GSA_RESULT_SORT_FIELD_SERIES_FIRST,           /*ULive01505195*/
        GSA_RESULT_SORT_FIELD_EXPIRATION_TIME,        /*ULive01505195*/
        GSA_RESULT_SORT_FIELD_RESULT_SOURCE,
        GSA_RESULT_SORT_FIELD_LAST_VALUE
    };

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ValidateSortCriteria");
    NAV_LOG_ENTRY();

    do
    {
        for(sort_crit_indx = 0; gsa_params_to_validate[sort_crit_indx] != GSA_RESULT_SORT_FIELD_LAST_VALUE; sort_crit_indx++)
        {
            NAV_Plugin_Util_SetBit(&supported_sort_fields, (NAV_UINT32)gsa_params_to_validate[sort_crit_indx]);
        }

        memset(&search_config, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));

        if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_GetParamValueFromGSAParamBag(
                                        criteria_bag,
                                        GSA_PARAM_TYPE_SEARCH_CONFIGURATION,
                                        sizeof(GSA_SEARCH_CONFIGURATIONS),
                                        &search_config))
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "Not able to retrieve search configurations from GSA parambag:  FAILURE"));
            break;
        }

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        " Printing GSA Sort criteria-fields:[%d]",
                        search_config.sort_criteria.criteria[0].field_type));

        for(sort_crit_indx = 0; sort_crit_indx < (NAV_UINT32)search_config.sort_criteria.num_sort_criterion; sort_crit_indx++)
        {
            NAV_Plugin_Util_SetBit(&gsa_sort_fields, (NAV_UINT32)search_config.sort_criteria.criteria[sort_crit_indx].field_type);
        }

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        " Printing GSA Sort criteria-fields:[0x%x], supported[0x%x]",
                        gsa_sort_fields,
                        supported_sort_fields));

        /*Invalidate even if one of the sort field is not suipported*/
        if(gsa_sort_fields & ~supported_sort_fields)
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "NAV_Plugin_INT_ValidateSortCriteria FAILURE"));
            break;
        }
        validation_success = TRUE;

    }while(0);

    NAV_LOG_EXIT();
    return validation_success;
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ValidateSearchCriteriaForMediashare
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static BOOLEAN NAV_Plugin_INT_ValidateSearchCriteriaForMediashare(
                                    NAV_IN  NAV_SRH_PGN_INSTANCE* pPgn_instance,
                                    NAV_IN  GSA_PARAMETER_BAG criteria_bag)
{
    BOOLEAN validation_success = FALSE;
    GSA_SEARCH_CONFIGURATIONS search_config;
    NAV_UBYTE param_indx = 0;

    uint32_t gsa_params_to_validate[] =
    {
        GSA_SEARCH_STRING_FIELD_RESULT_NAME,
        NAV_PGN_DUMMY_LAST_VALUE
    };

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ValidateSearchCriteriaForMediashare");
    NAV_LOG_ENTRY();

    do
    {

        memset(&search_config, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));

        if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_GetParamValueFromGSAParamBag(
                                        criteria_bag,
                                        GSA_PARAM_TYPE_SEARCH_CONFIGURATION,
                                        sizeof(GSA_SEARCH_CONFIGURATIONS),
                                        &search_config))
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "Not able to retrieve search configurations from GSA parambag:  FAILURE"));
            break;
        }

        if(search_config.search_string_info.search_string.string.system_string
            == SYSTEMSTRING_NULL_HANDLE)
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "Seaerch string info passed is NULL; validation failure"));
            break;
        }

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        " Printing GSA search config here:string-fields:[%d]",
                        search_config.search_string_info.string_fields));

        for(param_indx = 0; gsa_params_to_validate[param_indx] != NAV_PGN_DUMMY_LAST_VALUE; param_indx++)
        {
            if((search_config.search_string_info.string_fields & gsa_params_to_validate[param_indx]) == 0)
            {
                /*Validation failure of search criteria*/
                NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                              "NAV_Plugin_INT_ValidateSearchCriteria FAILURE"
                              "Expected [%d] to be set in search string fields",
                              gsa_params_to_validate[param_indx]));
                break;
            }
        }

        if(gsa_params_to_validate[param_indx] == NAV_PGN_DUMMY_LAST_VALUE)
        {
            /*Validation has gone thru*/
            validation_success = TRUE;
        }
    }while(0);

    NAV_LOG_EXIT();
    return validation_success;
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ValidateSearchCriteria
*
******************************************************************************/
/*!
*  \brief: This function validates the search criteria against the plugin instance.
*           server search capabilities.
*  \param[in] : pPgn_instance: Pointer to plugin instance on which validation call is made.
*               criteria_bag : GSA parambag handle.
*  \param[out]: None
*  \return:     validation_success: Whether validated or not.
*
******************************************************************************/
BOOLEAN NAV_Plugin_INT_ValidateSearchCriteria(
                                        NAV_IN  NAV_SRH_PGN_INSTANCE* pPgn_instance,
                                        NAV_IN  GSA_PARAMETER_BAG criteria_bag)
{
    BOOLEAN validation_success = FALSE;


    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ValidateSearchCriteria");
    NAV_LOG_ENTRY();

    if(pPgn_instance->server_type == NAV_PGN_INSTANCE_MGR_SERVERTYPE_MEDIASHARE)
    {
        validation_success = NAV_Plugin_INT_ValidateSearchCriteriaForMediashare(
                                                                    pPgn_instance,
                                                                    criteria_bag);
    }
    else
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        " No validation for search criteria is required for MRDVR device"));

        validation_success = TRUE;
    }

    NAV_LOG_EXIT();
    return validation_success;
}



/****************************************************************************
*
*  Function Name : GSA_NAV_Plugin_ValidateSearchAssetTypes
*
******************************************************************************/
/*!
*  \brief: This function validates the asset types to be searched for. For mediashare
*           asset types are provided.For MRDVR none of the search asset types are set.
*
*  \param[in] : pPgn_instance: Pointer to plugin instance on which validation call is made.
*               criteria_bag : GSA parambag handle.
*  \param[out]: None
*  \return:     validation_success: Whether validated or not.
*
******************************************************************************/
BOOLEAN NAV_Plugin_INT_ValidateSearchAssetTypes(
                                        NAV_IN  NAV_SRH_PGN_INSTANCE* pPgn_instance,
                                        NAV_IN  GSA_PARAMETER_BAG criteria_bag)
{
    uint32_t asset_types = GSA_SEARCH_DLNA_ITEM_ALL;
    BOOLEAN validation_success = FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ValidateSearchAssetTypes");
    NAV_LOG_ENTRY();

    if(NAV_PGN_STATUS_OK == NAV_Plugin_Util_GetParamValueFromGSAParamBag(
                                    criteria_bag,
                                    GSA_PARAM_TYPE_DLNA_ASSET_FLAG,
                                    sizeof(uint32_t),
                                    &asset_types) && (asset_types == GSA_SEARCH_DLNA_ITEM_INVALID))
    {
        NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                  "Search Asset types is set to INVALID: VALIDATION FAILURE"));
        validation_success = FALSE;
    }
    else
    {
        NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                  "Validating even if no search assets are set"
                  "; Setting search assets is not mandatory"));
        /*Validate even if no addet type is set*/
        validation_success = TRUE;
    }
    NAV_LOG_EXIT();

    return validation_success;
}


/****************************************************************************
*
*  Function Name : GSA_NAV_Plugin_ValidateServerUDN
*
******************************************************************************/
/*!
*  \brief: This function validates the server UDN passed in the GSA param bag. The
*           plugin instance on which validation call is made should have server UDN
*           in the list of search server UDN in the GSA parambag.
*
*  \param[in] : pPgn_instance: Pointer to plugin instance on which validation call is made.
*               criteria_bag : GSA parambag handle.
*  \param[out]: None
*  \return:     validation_success: Whether validated or not.
*
******************************************************************************/
BOOLEAN NAV_Plugin_INT_ValidateServerURIList(
                                    NAV_IN  NAV_SRH_PGN_INSTANCE* pPgn_instance,
                                    NAV_IN  GSA_PARAMETER_BAG     criteria_bag)
{
    GSA_SERVER_INFO_LIST   serv_uri_list = {0};
    BOOLEAN validation_success = FALSE;
    NAV_UINT32 match_indx;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ValidateServerURIList");
    NAV_LOG_ENTRY();

    do
    {
        if(NAV_PGN_STATUS_OK !=  NAV_Plugin_Util_GetParamValueFromGSAParamBag(
                                        criteria_bag,
                                        GSA_PARAM_TYPE_SERVER_URI_LIST,
                                        sizeof(GSA_SERVER_INFO_LIST),
                                        &serv_uri_list))
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "Get param type GSA_PARAM_TYPE_SERVER_URI_LIST from GSA parambag FAILURE"));
            break;
        }

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Server url list  num_of_urls provided [%d]",
                        serv_uri_list.num_of_servers));

        /* Validation Failure 1: Number of DLNA servers to be seatrch for is greater than what is the
        maximum supported*/
        if((serv_uri_list.num_of_servers > NAV_SRH_PGN_MAX_INSTANCES)
            || (serv_uri_list.num_of_servers == 0))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Number of DLNA servers:[%d] is more than what is supported:[%d] or is 0",
                        serv_uri_list.num_of_servers,
                        NAV_SRH_PGN_MAX_INSTANCES));
            break;
        }

        /*Validation Failure 2. Reinforce plugin instance check here. the plugin instance ID passed
        should have its server URI in the list of URIs*/
        if(FALSE == NAV_Plugin_INT_FindMatchInGSAServerInfoList(
                                                        pPgn_instance,
                                                        &serv_uri_list,
                                                        &match_indx))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Validation has failed; "
                        "No match found for this plugin instance in the server URI list provided\n"));
            break;
        }

        if(NAV_Plugin_INT_ValidateServerSource(
                                serv_uri_list.server_info_list[match_indx].search_source,
                                pPgn_instance)
                                != TRUE)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Search source in Server URI list not properly set; search source[%d], plugin server type:[%d]",
                        serv_uri_list.server_info_list[match_indx].search_source,
                        pPgn_instance->server_type));
            break;
        }

        if(pPgn_instance->server_type == NAV_PGN_INSTANCE_MGR_SERVERTYPE_MRDVR)
        {
            /*Perform valiodation for object ID as well; Object ID should not be set to NULL for MRDVR*/
            if(serv_uri_list.server_info_list[match_indx].object_id.string.system_string == NULL)
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "Object ID is set to NULL for MRDVR search"));
                break;
            }
        }

        validation_success = TRUE;

    }while(0);

    NAV_LOG_EXIT();

    return validation_success;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_IsValidMemoryHandle
*
******************************************************************************/
/*!
*  \brief:  This fucntion performs validation check for the memroy handle present in the list.
*
*  \param[in]:   pSearch_ssn: Search session to which the handle belongs
*                pMem_handle: Handle to be checked
*
*  \param[out]: None
*  \return: TRUE if handle is valid
*           FALSE if handle is not valid
*
******************************************************************************/
static NAV_BOOL NAV_Plugin_INT_IsValidMemoryHandle(
                        NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                        NAV_IN void* pMem_handle)
{
    if(pSearch_ssn->pgn_instance_handle->server_type == NAV_PGN_INSTANCE_MGR_SERVERTYPE_MEDIASHARE)
    {
        if(pMem_handle)
        {
            return NAV_TRUE;
        }
    }
    else
    {
        if(pMem_handle != (void*)NAVT_INVALID_NUM)
        {
            return NAV_TRUE;
        }
    }
    return NAV_FALSE;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_CheckIfResultsAvailableInCache
*
******************************************************************************/
/*!
*  \brief:  This function checks if the current retrieval request can be satisfied
*           from the cache.
*  \param[in]:   pSearch_ssn: The search session at Plugin side for which
*                               retrieval call is made.
*                retrieval_index: The start index of the retrieval.
*                num_elems: The number of requested results.
*  \param[out]: None.
*  \return: TRUE: if request can be satisfied.
*           FALSE: if request cannot be satisfied.
*
******************************************************************************/
static NAV_BOOL NAV_Plugin_INT_CheckIfResultsAvailableInCache(
                                                NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                NAV_IN NAV_UINT32 retrieval_index,
                                                NAV_IN NAV_ULONG num_elems)
{
    NAV_BOOL is_available = NAV_FALSE;


    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_CheckIfResultsAvailableInCache");
    NAV_LOG_ENTRY();

    if((pSearch_ssn->nsp_cache_navlist.num_results_rcvd >= num_elems)
        && (NAV_Plugin_INT_IsValidMemoryHandle(pSearch_ssn, pSearch_ssn->nsp_cache_navlist.mem_handle)))
    {
        /*Check for the indexes*/
        if(pSearch_ssn->nsp_cache_navlist.start_indx == retrieval_index)
        {
            if(pSearch_ssn->nsp_cache_navlist.num_results_rcvd >= num_elems)
            {
                is_available = NAV_TRUE;
            }
        }
        else if(pSearch_ssn->nsp_cache_navlist.start_indx < retrieval_index)
        {
            if(pSearch_ssn->nsp_cache_navlist.num_results_rcvd + pSearch_ssn->nsp_cache_navlist.start_indx - 1
                >= retrieval_index + num_elems - 1)
            {
                is_available = NAV_TRUE;
            }
        }
    }
    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                    "Results available in cvacle [%d], start indx [%d], num results[%d]",
                    is_available,
                    pSearch_ssn->nsp_cache_navlist.start_indx,
                    pSearch_ssn->nsp_cache_navlist.num_results_rcvd));
    NAV_LOG_EXIT();

    return is_available;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_Handle_RetrieveResultsCall
*
******************************************************************************/
/*!
*  \brief:  This function takes care of all setup that needs to be done for sending the retrieval
*             request down to navigator like setting up of DLIST, setting the retrieve query state etc
*              and then sends the search request.
*
*  \param[in]:   pSearch_ssn: The search session at Plugin side for whihc retrieval call is to be sent.
*                      retrieval_index: The start index of the retrieval.
*                      num_elems: The number of requested results.
*  \param[out]: None.
*  \return: Succeess/ Failure.
*
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_INT_Handle_RetrieveResultsCall(
                                                NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                NAV_IN NAV_UINT32 retrieval_index,
                                                NAV_IN NAV_ULONG num_elems)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_Handle_RetrieveResultsCall");
    NAV_LOG_ENTRY();

    do
    {
        /*Every retrieval call; create DList; dlist freeup is responsibility of GSA*/
        if(NAV_PGN_STATUS_OK != NAV_Plugin_INT_CreateDLIST(pSearch_ssn, num_elems))
        {

            NAV_LOG_WARNING((
                NAV_TRACE_INFO_WARNING,
                "DLIST Creation has failed for num of elements:[%d] ", num_elems));
            break;
        }

        if(NAV_Plugin_INT_CheckIfResultsAvailableInCache(pSearch_ssn, retrieval_index, num_elems))
        {
            if(NAV_PGN_STATUS_OK  != NAV_Plugin_INT_PutResultsFromList_ToDList(
                                            NAV_SRH_PGN_SSN_LIST_TYPE_CACHE_NAVLIST,
                                            pSearch_ssn,
                                            retrieval_index,
                                            num_elems))
            {
                NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                          "NAV_Plugin_INT_PutResultsFromList_ToDList FAILURE"));
                break;
            }
            NAV_Plugin_INT_ResetNAVListInfo(NAV_SRH_PGN_SSN_LIST_TYPE_CACHE_NAVLIST, pSearch_ssn);

            /*Mark the retrieveal query state as Done*/
            pSearch_ssn->search_ssn_state.retrieve_query_state.query_state.retrieveq_state
                                                                = NAV_PLUGIN_RETRIEVE_QUERY_STATE_NONE;
            pSearch_ssn->search_ssn_state.retrieve_query_state.query_results_state
                                                                    = NAV_SRH_PGN_RESULTS_STATE_OK;
        }
        else
        {
            NAV_Plugin_INT_ResetNAVListInfo(NAV_SRH_PGN_SSN_LIST_TYPE_CACHE_NAVLIST, pSearch_ssn);

            /*Make a search request to NAV*/
            if(NAV_PGN_STATUS_OK != NAV_Plugin_INT_FormAndSendNAVSearchRequest(
                                                    NAV_SRH_PGN_QUERY_TYPE_RETRIEVE,
                                                    pSearch_ssn,
                                                    retrieval_index,
                                                    (NAV_UINT32)num_elems))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "NAVIGATOR_API_Search: FAILURE: Cant proceed"));
                break;
            }

            /*Just set the query state; results status will be set on CB*/
            pSearch_ssn->search_ssn_state.retrieve_query_state.query_state.retrieveq_state
                                                        = NAV_PLUGIN_RETRIEVE_QUERY_STATE_IN_PROGRESS;
        }
        int_status = NAV_PGN_STATUS_OK;
    }while(0);

    if(int_status != NAV_PGN_STATUS_OK)
    {
        /*reset the retrieve query state*/
        pSearch_ssn->search_ssn_state.retrieve_query_state.query_results_state
                                                        = NAV_SRH_PGN_RESULTS_STATE_UNDEF;

        pSearch_ssn->search_ssn_state.retrieve_query_state.query_state.retrieveq_state
                                                    = NAV_PLUGIN_RETRIEVE_QUERY_STATE_UNDEF;

        NAV_Plugin_INT_ResetDListInfo(pSearch_ssn);
    }

    NAV_LOG_EXIT();

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_FetchUDNFromContentIDPBag
*
******************************************************************************/
/*!
*  \brief:      This function fetches the UDN String param from ContentID ParameterBag
*
*  \param[in]:  GSA_PARAMETER_BAG : GSA ContentID parameter bag instance
*  \param[out]: NAV_UBYTE * : Pointer to UDN String
*
*  \return: NAV_PGN_INT_STATUS:
*           - NAV_PGN_STATUS_OK : Operation Completed successfully
*           - NAV_PGN_STATUS_NOT_SET: Failed to fetch Content ID value
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_FetchUDNFromContentIDPBag(GSA_PARAMETER_BAG criteria_bag, NAV_UBYTE * p_dst_udn)
{/*CQ01477913*/
    NAV_UBYTE content_id[GSA_MAX_CONTENT_IDENTIFIER_LEN];
    NAV_PGN_INT_STATUS pgn_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_FetchUDNFromContentIDPBag");

    /*Fetch Content ID from GSA Parameter Bag*/
    pgn_status = NAV_Plugin_Util_GetParamValueFromGSAParamBag(criteria_bag,
                                                 GSA_PARAM_TYPE_CONTENT_GROUP_ID,
                                                 GSA_MAX_CONTENT_IDENTIFIER_LEN,
                                                 (void *)content_id);
    if(NAV_PGN_STATUS_OK == pgn_status)
    { /*Fetch UDN String from Content Identifier string*/
        pgn_status = NAV_Plugin_Util_GetUDNFromContentIDStr(content_id, p_dst_udn);
    }
    else
    {
        pgn_status = NAV_PGN_STATUS_NOT_SET;
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to fetch Content ID from GSA PBag [error:%d]", pgn_status));
    }

    return pgn_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_FetchUDNFromPluginInfo
*
******************************************************************************/
/*!
*  \brief:      This function fetches UDN String param from Navigator Plugin Instance.
*
*  \param[in]:  NAV_SRH_PGN_INSTANCE *: Pointer to Navigator Plugin instance
*  \param[out]: NAV_UBYTE * : Pointer to UDN String
*
*  \return:     NAV_PGN_INT_STATUS:
*               - NAV_PGN_STATUS_OK : Operation Completed successfully
*               - NAV_PGN_STATUS_NOT_OK: Failed to fetch Content ID value
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_FetchUDNFromPluginInfo(NAV_SRH_PGN_INSTANCE * pgn_instance, NAV_UBYTE * p_dst_udn)
{/*CQ01477913*/
    NAV_PGN_INT_STATUS pgn_status = NAV_PGN_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_FetchUDNFromPluginInfo");

    if(NULL != pgn_instance->pgn_prop.server_udn)
    {
        strcpy((char *)p_dst_udn, (char *)pgn_instance->pgn_prop.server_udn);
        pgn_status = NAV_PGN_STATUS_OK;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                            "UDN String [%s] is configured in Plugin Instance", p_dst_udn));

    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Server UDN is not configured in PluginInstance"));
    }

    return pgn_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_ValidateContentIdentifierUDN
*
******************************************************************************/
/*!
*  \brief:      This function compares and validates the UDN string from Plugin instance &
*               GSA Content ID Parameter bag.
*
*  \param[in]:  NAV_SRH_PGN_INSTANCE *: Pointer to Plugin instance
*  \param[in]:  GSA_PARAMETER_BAG: GSA Content ID parameter bag
*
*  \return: BOOLEAN STATUS:
*               - TRUE: Validation is successful
*               - FALSE: Validation is failed
*
******************************************************************************/
BOOLEAN NAV_Plugin_INT_ValidateContentIdentifierUDN(NAV_SRH_PGN_INSTANCE * pgn_instance, GSA_PARAMETER_BAG criteria_bag)
{/*CQ01477913*/
    NAV_UBYTE pgn_udn[NAV_MAX_UDN_LEN];
    NAV_UBYTE content_id_udn[NAV_MAX_UDN_LEN];
    NAV_PGN_INT_STATUS pgn_status = NAV_PGN_STATUS_OK;
    BOOLEAN is_validate = FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_ValidateContentIdentifierUDN");

    memset(pgn_udn, '\0', NAV_MAX_UDN_LEN);
    memset(content_id_udn, '\0', NAV_MAX_UDN_LEN);

    pgn_status = NAV_Plugin_Mgr_FetchUDNFromContentIDPBag(criteria_bag, content_id_udn);
    if(pgn_status == NAV_PGN_STATUS_NOT_SET)
    {/*This is required for MRDVR Phase 1.5*/
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Should validate even of content id is not set in GSA parambag"));
        is_validate = TRUE;
    }
    else
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                           "UDN String from content identifier: [%s]\n",content_id_udn));

        pgn_status |= NAV_Plugin_Mgr_FetchUDNFromPluginInfo(pgn_instance, pgn_udn);
        if(NAV_PGN_STATUS_OK == pgn_status)
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                "UDN String from PluginInfo: [%s]", pgn_udn));
            if(NAV_Plugin_Util_CompareUDNString(content_id_udn, pgn_udn))
            {
                is_validate = TRUE;
            }
        }
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UDN String Validation Status:%d", is_validate));

    return is_validate;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleExpirationTime
*
******************************************************************************/
/*!
*  \brief:  This function sets the expiration time value received from result to GSA
*
*  \param[in]: NAVT_REQUESTED_DATA_TYPES *: Pointer to Property Data
*  \param[in]: NAV_SRH_PGN_SEARCH_SESSION *: Pointer to Search Session
*  \param[out]: GSA_RESULT_ELEM *: Pointer to GSA result element structure
*
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleExpirationTime(NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                                                GSA_RESULT_ELEM* pGsa_result,
                                                NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{/*ULive01505195*/
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleExpirationTime");

    if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_SetParamInGSAParamBag(
                                          (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                                          pGsa_result->elem.dvr_info.extended_info,
                                          GSA_PARAM_TYPE_EXPIRATION_TIME,
                                          &pProperty_data->ulong_value))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to set DVRExpirationTime in GSA PBag"));
    }

    NAV_LOG_LOW_REPORT(( NAV_TRACE_INFO_LOW_REPORT, "Result Expiration Time:[%lu]\n",
    pProperty_data->ulong_value));
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleGroupExpirationTime
*
******************************************************************************/
/*!
*  \brief:  This function sets the channel number received from result XML to GSA
*
*  \param[in]: NAVT_REQUESTED_DATA_TYPES *: Pointer to Property Data
*  \param[in]: NAV_SRH_PGN_SEARCH_SESSION *: Pointer to Search Session
*  \param[out]: GSA_RESULT_ELEM *: Pointer to GSA result element structure
*
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleGroupExpirationTime(NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                                                GSA_RESULT_ELEM* pGsa_result,
                                                NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{/*ULive01505195*/
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleGroupExpirationTime");

    if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_SetParamInGSAParamBag(
                                          (NAV_UINT32)GSA_SEARCH_SOURCE_GROUP,
                                          pGsa_result->elem.group_info.extended_info,
                                          GSA_PARAM_TYPE_EXPIRATION_TIME,
                                          &pProperty_data->ulong_value))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to set GroupExpirationTime in GSA PBag"));
    }

    NAV_LOG_LOW_REPORT(( NAV_TRACE_INFO_LOW_REPORT, "Result GroupExpirationTime:[%lu]\n",
    pProperty_data->ulong_value));
}
/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleGroupChannelNumber
*
******************************************************************************/
/*!
*  \brief:  This function sets the channel number received from result XML to GSA
*
*  \param[in]: NAVT_REQUESTED_DATA_TYPES *: Pointer to Property Data
*  \param[in]: NAV_SRH_PGN_SEARCH_SESSION *: Pointer to Search Session
*  \param[out]: GSA_RESULT_ELEM *: Pointer to GSA result element structure
*
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleGroupChannelNumber(NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                                                GSA_RESULT_ELEM* pGsa_result,
                                                NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{/*ULive01505195*/
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleGroupChannelNumber");

    if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_SetParamInGSAParamBag(
                                          (NAV_UINT32)GSA_SEARCH_SOURCE_GROUP,
                                          pGsa_result->elem.group_info.extended_info,
                                          GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER,
                                          &pProperty_data->ulong_value))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to set GroupChannelNumber in GSA PBag"));
    }

    NAV_LOG_LOW_REPORT(( NAV_TRACE_INFO_LOW_REPORT, "Result Channel Num:[%lu]",
    pProperty_data->ulong_value));
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleGroupSeriesFirst
*
******************************************************************************/
/*!
*  \brief:  This function verifies whether received an Group Series content from
*           response and updates the corresponding information to GSA in result elem.
*
*  \param[in]: NAVT_REQUESTED_DATA_TYPES *: Pointer to Property Data
*  \param[in]: NAV_SRH_PGN_SEARCH_SESSION *: Pointer to Search Session
*  \param[out]: GSA_RESULT_ELEM *: Pointer to GSA result element structure
*
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleGroupSeriesFirst(NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                                             GSA_RESULT_ELEM* pGsa_result,
                                             NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{/*ULive01505195*/
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleGroupSeriesFirst");

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Result IsSeriesLinked Flag:[%d]",
                       pProperty_data->bool_value));
    if(NAV_TRUE == pProperty_data->bool_value)
    {
        pGsa_result->elem.group_info.attrib_flags |= GSA_RESULT_ATTRIB_SERIES;
        pGsa_result->elem.group_info.attrib_flags |= GSA_RESULT_ATTRIB_GROUP_ASSET;
    }
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleDownloadedSize
*
******************************************************************************/
/*!
*  \brief: This function sets the Downloaded asset size value to GSA Parambag
*
*  \param[in]: NAVT_REQUESTED_DATA_TYPES *: Pointer to Property Data
*  \param[in]: NAV_SRH_PGN_SEARCH_SESSION *: Pointer to Search Session
*  \param[out]: GSA_RESULT_ELEM *: Pointer to GSA result element structure
*
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleDownloadedSize(NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                                                GSA_RESULT_ELEM* pGsa_result,
                                                NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{/*ULive01505195*/
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleDownloadedSize");

    if(NAV_PGN_STATUS_OK != NAV_Plugin_Util_SetParamInGSAParamBag(
                                          (NAV_UINT32)GSA_SEARCH_SOURCE_DVR,
                                          pGsa_result->elem.dvr_info.extended_info,
                                          GSA_PARAM_TYPE_DOWNLOAD_PERCENTAGE,
                                          &pProperty_data->ulong_value))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to set DownloadedSize in GSA PBag"));
    }

    NAV_LOG_HIGH_REPORT(( NAV_TRACE_INFO_HIGH_REPORT, "RESULT DVR EX Downloaded Size:[%lu]",
                pProperty_data->ulong_value));
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_GetContentInstanceType
*
******************************************************************************/
/*!
*  \brief: This function retrieves the Content Instance Type parameter value from
*          GSA parameter bag given from the caller.
*
*  \param[in]: GSA_PARAMETER_BAG : Handle to GSA Parambag
*
*  \return: NAV_ULONG - Content Instance Type mask value
*
******************************************************************************/
static NAV_ULONG NAV_Plugin_GetContentInstanceType(GSA_PARAMETER_BAG gsa_param_bag)
{/*ULive01505195*/
    NAV_ULONG content_instance_type = 0;
    (void) NAV_Plugin_Util_GetParamValueFromGSAParamBag(gsa_param_bag,(GSA_PARAM_TYPE)GSA_PARAM_TYPE_CONTENT_INSTANCE_FLAG,
                                                        sizeof(NAV_ULONG),(& content_instance_type));
    return content_instance_type;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_GetGroupByType
*
******************************************************************************/
/*!
*  \brief: This function retrieves the GroupType parameter value from GSA Parambag
*          given from the caller.
*
*  \param[in]: GSA_PARAMETER_BAG : Handle to GSA Parambag
*
*  \return: GSA_GROUP_TYPE_FLAG - GroupType value configured by GSA in the given
*                                 PBag handle
******************************************************************************/
static GSA_GROUP_TYPE_FLAG NAV_Plugin_GetGroupByType(GSA_PARAMETER_BAG gsa_param_bag)
{/*ULive01505195*/
    GSA_GROUP_TYPE_FLAG group_by_type = GSA_GROUP_TYPE_UNDEF;
    (void) NAV_Plugin_Util_GetParamValueFromGSAParamBag(gsa_param_bag,(GSA_PARAM_TYPE)GSA_PARAM_TYPE_GROUP_TYPE_FLAG,
                                                        sizeof(NAV_ULONG),(& group_by_type));
    return group_by_type;
}

/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief:  This function configures the GroupType UPNP Property filter in search
*           query output structure.
*
*  \param[in]: NAV_UBYTE * : Pointer to Number of Search Criteria string
*  \param[in]: GSA_GROUP_TYPE_FLAG : GroupType param given from application
*  \param[out]:nav_pgn_int_srh_criteria_outtempstruct *: Pointer to output structure
*
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_SetGroupTypeProperty(NAV_UBYTE* pnum_of_search_criteria,
                                            nav_pgn_int_srh_criteria_outtempstruct* pout_structure,
                                            GSA_GROUP_TYPE_FLAG group_by_type)
{/*ULive01505195*/
    NAV_UBYTE group_by_type_str[NAV_MAX_STR_LEN];

    /*Set 'GroupType' Property flag */
    memset(group_by_type_str, '\0', NAV_STRLEN(group_by_type_str));
    sprintf((char *)group_by_type_str, "%d", group_by_type);

    Nav_Plugin_INT_AddParamsToSearchCriteriaOutStruct(NAV_SEARCH_GROUP_TYPE,
                                                      NAV_OPERATOR_EQUAL_TO,
                                                      (NAV_UBYTE*)group_by_type_str,
                                                      NAV_LOGICAL_OP_AND,
                                                      &pout_structure[*pnum_of_search_criteria],
                                                      pnum_of_search_criteria);
    pout_structure[*pnum_of_search_criteria].bracket_close = 1;
    pout_structure[*pnum_of_search_criteria].grp_start = 0;
    pout_structure[*pnum_of_search_criteria].grp_end = 0;
    (*pnum_of_search_criteria)++;
}

/****************************************************************************
*
*  Function Name :NAV_Plugin_SetValidSignUpFlag
*
******************************************************************************/
/*!
*  \brief: This function configures valid sign-up filter using UPNP Properties
*          in the search query request structure.
*
*  \param[in]: NAV_UBYTE * : Pointer to Number of Search Criteria string
*  \param[out]:nav_pgn_int_srh_criteria_outtempstruct *: Pointer to output structure
*
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_SetValidSignUpFlag(NAV_UBYTE* pnum_of_search_criteria,
                                          nav_pgn_int_srh_criteria_outtempstruct* pout_structure)
{/*ULive01505195*/
    /*Set indication for 'Valid Signups'*/
    Nav_Plugin_INT_AddParamsToSearchCriteriaOutStruct(NAV_SEARCH_IS_SERIES_LINKED,
                                                      NAV_OPERATOR_EQUAL_TO,
                                                      (NAV_UBYTE*)"1",
                                                      NAV_LOGICAL_OP_AND,
                                                      &pout_structure[*pnum_of_search_criteria],
                                                      pnum_of_search_criteria);
    pout_structure[*pnum_of_search_criteria].bracket_close = 1;
    pout_structure[*pnum_of_search_criteria].grp_start = 0;
    pout_structure[*pnum_of_search_criteria].grp_end = 0;
    (*pnum_of_search_criteria)++;
}

/****************************************************************************
*
*  Function Name :NAV_Plugin_SetValidSeriesFlag
*
******************************************************************************/
/*!
*  \brief: This function configures valid series filter using UPNP Properties
*          in the search query request structure.
*
*  \param[in]: NAV_UBYTE * : Pointer to Number of Search Criteria string
*  \param[out]:nav_pgn_int_srh_criteria_outtempstruct *: Pointer to output structure
*
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_SetValidSeriesFlag(NAV_UBYTE* pnum_of_search_criteria,
                                          nav_pgn_int_srh_criteria_outtempstruct* pout_structure)
{/*ULive01505195*/
    /*Set indication for 'Valid Series Contents'*/
    Nav_Plugin_INT_AddParamsToSearchCriteriaOutStruct(NAV_SEARCH_SERIES_ID,
                                                      NAV_OPERATOR_NOT_EQUAL_TO,
                                                      (NAV_UBYTE*)"0",
                                                      NAV_LOGICAL_OP_AND,
                                                      &pout_structure[*pnum_of_search_criteria],
                                                      pnum_of_search_criteria);
    pout_structure[*pnum_of_search_criteria].bracket_close = 1;
    pout_structure[*pnum_of_search_criteria].grp_start = 0;
    pout_structure[*pnum_of_search_criteria].grp_end = 0;
    (*pnum_of_search_criteria)++;
}

/****************************************************************************
*
*  Function Name :NAV_Plugin_SetNonValidSeriesFlag
*
******************************************************************************/
/*!
*  \brief: This function configures non-valid series filter using UPNP Properties
*          in the search query request structure.
*
*  \param[in]: NAV_UBYTE * : Pointer to Number of Search Criteria string
*  \param[out]:nav_pgn_int_srh_criteria_outtempstruct *: Pointer to output structure
*
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_SetNonValidSeriesFlag(NAV_UBYTE* pnum_of_search_criteria,
                                          nav_pgn_int_srh_criteria_outtempstruct* pout_structure)
{/*ULive01505195*/
    /*Set indication for 'Non Valid Series Contents'*/
    Nav_Plugin_INT_AddParamsToSearchCriteriaOutStruct(NAV_SEARCH_SERIES_ID,
                                                      NAV_OPERATOR_EQUAL_TO,
                                                      (NAV_UBYTE*)"0",
                                                      NAV_LOGICAL_OP_AND,
                                                      &pout_structure[*pnum_of_search_criteria],
                                                      pnum_of_search_criteria);
    pout_structure[*pnum_of_search_criteria].bracket_close = 1;
    pout_structure[*pnum_of_search_criteria].grp_start = 0;
    pout_structure[*pnum_of_search_criteria].grp_end = 0;
    (*pnum_of_search_criteria)++;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_SetNonValidSignUpFlag
*
******************************************************************************/
/*!
*  \brief: This function configures the non-valid sign-up filter using UPNP Properties
*          in the search query request structure.
*
*  \param[in]: NAV_UBYTE * : Pointer to Number of Search Criteria string
*  \param[out]:nav_pgn_int_srh_criteria_outtempstruct *: Pointer to output structure
*
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_SetNonValidSignUpFlag(NAV_UBYTE* pnum_of_search_criteria,
                                          nav_pgn_int_srh_criteria_outtempstruct* pout_structure)
{/*ULive01505195*/
    /*Set indication for 'Non Valid Signup contents'*/
    Nav_Plugin_INT_AddParamsToSearchCriteriaOutStruct(NAV_SEARCH_IS_SERIES_LINKED,
                                                      NAV_OPERATOR_NOT_EQUAL_TO,
                                                      (NAV_UBYTE*)"1",
                                                      NAV_LOGICAL_OP_AND,
                                                      &pout_structure[*pnum_of_search_criteria],
                                                      pnum_of_search_criteria);
    pout_structure[*pnum_of_search_criteria].bracket_close = 1;
    pout_structure[*pnum_of_search_criteria].grp_start = 0;
    pout_structure[*pnum_of_search_criteria].grp_end = 0;
    (*pnum_of_search_criteria)++;
}

/****************************************************************************
*
*  Function Name :NAV_Plugin_GetMappedContentInstanceIndex
*
******************************************************************************/
/*!
*  \brief: This function returns the index value corresponding to content instance
*          type.
*
*  \param[in]: NAV_ULONG : Content Instance Type parameter value
*
*  \return: NAV_PGN_LIST_INDEX
*                           - Plugin List Index - supported instance type is present
*                           - NAV_PGN_LIST_MAX - supported instance type is not present
******************************************************************************/
static NAV_PGN_LIST_INDEX NAV_Plugin_GetMappedContentInstanceIndex(NAV_ULONG instance_type)
{/*ULive01505195*/
    NAV_PGN_LIST_INDEX instance_index = NAV_PGN_LIST_MIN;
    switch(instance_type)
    {
        case NAV_PLUGIN_CONTENT_INSTANCE_TYPE_MASK_GROUP:
        {
            instance_index = NAV_PGN_LIST_INDEX_1;
        }break;

        case NAV_PLUGIN_CONTENT_INSTANCE_TYPE_MASK_NON_GROUP:
        {
            instance_index = NAV_PGN_LIST_INDEX_2;
        }break;

        case NAV_PLUGIN_CONTENT_INSTANCE_TYPE_MASK_GROUP_AND_NONGROUP:
        {
            instance_index = NAV_PGN_LIST_INDEX_3;
        }break;

        default:
        {
            instance_index = NAV_PGN_LIST_MAX;
        }
    }
    return instance_index;
}

/****************************************************************************
*
*  Function Name :NAV_Plugin_IsGroupTypeValid
*
******************************************************************************/
/*!
*  \brief: This function verifies whether given GroupType value is valid and
*          accordingly updates to the caller.
*
*  \param[in]:  GSA_GROUP_TYPE_FLAG: GroupType param value
*
*  \return: NAV_BOOL
*                 - NAV_TRUE : Given GroupType parameter is within valid range
*                 - NAV_FALSE: Given GroupType parameter is not in defined range
******************************************************************************/
static NAV_BOOL NAV_Plugin_IsGroupTypeValid(GSA_GROUP_TYPE_FLAG group_type)
{/*ULive01505195*/
    NAV_BOOL ret_val = NAV_FALSE;
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_IsGroupTypeValid");

    if((group_type > GSA_GROUP_TYPE_UNDEF) && (group_type < GSA_GROUP_TYPE_LAST_VALUE))
    {
        ret_val = NAV_TRUE;
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"GroupType is %d [boolean:%d]", group_type, ret_val));

    return ret_val;
}

/****************************************************************************
*
*  Function Name :NAV_Plugin_ContentInstanceGroupTypeHdlr
*
******************************************************************************/
/*!
*  \brief:  This function configures the required UPNP Property filters in search
*           query request structure, when group flag is set from application.
*
*  \param[in]: NAV_UBYTE * : Pointer to Number of Search Criteria string
*  \param[in]: GSA_GROUP_TYPE_FLAG : GroupType param given from application
*  \param[out]:nav_pgn_int_srh_criteria_outtempstruct *: Pointer to output structure
*
*  \return: None
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_ContentInstanceGroupTypeHdlr(NAV_UBYTE * pnum_of_search_criteria,
                                                    nav_pgn_int_srh_criteria_outtempstruct * pout_structure,
                                                    GSA_GROUP_TYPE_FLAG group_type)
{/*ULive01505195*/
    NAV_UBYTE group_start_index = 0;
    NAV_PGN_INT_STATUS  int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_ContentInstanceGroupTypeHdlr");
    do
    {
        if(NAV_TRUE == NAV_Plugin_IsGroupTypeValid(group_type))
        {
#ifndef NAV_MRDVR_NON_GROUP_TYPE_LISTING
            VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(*pnum_of_search_criteria + 1);

            /*Configure vx_X_GroupType property in the out structure*/
            NAV_Plugin_SetGroupTypeProperty(pnum_of_search_criteria, pout_structure, group_type);

            if(GSA_GROUP_TYPE_SERIES == group_type)
            {
                VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(*pnum_of_search_criteria + 1);
                /* (upnp:seriesID != 0)*/
                NAV_Plugin_SetValidSeriesFlag(pnum_of_search_criteria, pout_structure);
            }
            else if(GSA_GROUP_TYPE_SIGNUP == group_type)
            {
                VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(*pnum_of_search_criteria + 1);
                /* (vx:X_isSeriesLinked = 1)*/
                NAV_Plugin_SetValidSignUpFlag(pnum_of_search_criteria, pout_structure);
            }
            else if(GSA_GROUP_TYPE_PRIME_TIME == group_type)
            {
                /* Set Group type. Group type has set common above (NAV_Plugin_SetGroupTypeProperty) */
            }
            else
            { /* ((upnp:seriesID != 0) OR (vx:X_isSeriesLinked = 1))*/
                group_start_index = (*pnum_of_search_criteria);

                VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(*pnum_of_search_criteria + 1);

                NAV_Plugin_SetValidSeriesFlag(pnum_of_search_criteria, pout_structure);
                pout_structure[(*pnum_of_search_criteria)-1].nav_log_op = NAV_LOGICAL_OP_OR;

                VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(*pnum_of_search_criteria + 1);

                NAV_Plugin_SetValidSignUpFlag(pnum_of_search_criteria, pout_structure);

                pout_structure[(*pnum_of_search_criteria)-1].bracket_close = 1;
                pout_structure[(*pnum_of_search_criteria)-1].nav_log_op = NAV_LOGICAL_OP_AND;

                pout_structure[group_start_index].grp_start = 1;
                pout_structure[((*pnum_of_search_criteria) - 1)].grp_end = 1;
            }
#else
            if(GSA_GROUP_TYPE_PRIME_TIME == group_type)
            {
                VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(*pnum_of_search_criteria + 1);

                /* Configure vx_X_GroupType property in the out structure */
                /* applying group type to collapse the result for GSA_GROUP_TYPE_PRIME_TIME */
                NAV_Plugin_SetGroupTypeProperty(pnum_of_search_criteria, pout_structure, group_type);
            }
            else
            {
                VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(*pnum_of_search_criteria + 1);

                /*(vx:X_isCollapsed = "1") and (vx:X_SignupID != "0") */
                Nav_Plugin_INT_AddParamsToSearchCriteriaOutStruct(
                                                             NAV_SEARCH_ISCOLLAPSED,
                                                             NAV_OPERATOR_EQUAL_TO,
                                                             "1",
                                                             NAV_LOGICAL_OP_AND,
                                                             &pout_structure[*pnum_of_search_criteria],
                                                             pnum_of_search_criteria);


                (*pnum_of_search_criteria)++;
                VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(*pnum_of_search_criteria + 1);

                /*Set Signup ID*/
                Nav_Plugin_INT_AddParamsToSearchCriteriaOutStruct(
                                                              NAV_SEARCH_SIGNUP_ID,
                                                              NAV_OPERATOR_NOT_EQUAL_TO,
                                                              "0",
                                                              NAV_LOGICAL_OP_AND,
                                                              &pout_structure[*pnum_of_search_criteria],
                                                              pnum_of_search_criteria);


                (*pnum_of_search_criteria)++;

                VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(*pnum_of_search_criteria + 1);

                NAV_Plugin_SetValidSignUpFlag(pnum_of_search_criteria, pout_structure);
            }

            int_status = NAV_PGN_STATUS_OK;
#endif
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "Configured UnSupported GroupType %d in GSA Param Bag", group_type));
        }

        /*CAUTION: Due to the old behaviour, retuen status is set to OK*/
        int_status = NAV_PGN_STATUS_OK;
    }while(0);

    return int_status;
}

/****************************************************************************
*
*  Function Name :NAV_Plugin_ContentInstanceNonGroupTypeHdlr
*
******************************************************************************/
/*!
*  \brief:  This function configures the required UPNP Property filters in search
*           query request structure, when non-group flag is set from application.
*
*  \param[in]: NAV_UBYTE * : Pointer to Number of Search Criteria string
*  \param[in]: GSA_GROUP_TYPE_FLAG : GroupType param given from application
*  \param[out]:nav_pgn_int_srh_criteria_outtempstruct *: Pointer to output structure
*
*  \return: None
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_ContentInstanceNonGroupTypeHdlr(NAV_UBYTE * pnum_of_search_criteria,
                                                       nav_pgn_int_srh_criteria_outtempstruct * pout_structure,
                                                       GSA_GROUP_TYPE_FLAG group_type)
{/*ULive01505195*/
    NAV_UBYTE group_start_index = 0;
    NAV_PGN_INT_STATUS  int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_ContentInstanceNonGroupTypeHdlr");
    do
    {
        if(NAV_TRUE == NAV_Plugin_IsGroupTypeValid(group_type))
        {
            if(GSA_GROUP_TYPE_SERIES == group_type)
            {
                VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(*pnum_of_search_criteria + 1);
                /* (upnp:seriesID = 0)*/
                NAV_Plugin_SetNonValidSeriesFlag(pnum_of_search_criteria, pout_structure);
            }
            else if((GSA_GROUP_TYPE_SIGNUP == group_type) || (GSA_GROUP_TYPE_PRIME_TIME == group_type))
            {
                VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(*pnum_of_search_criteria + 1);
                /* (vx:X_isSeriesLinked != 1)*/
                NAV_Plugin_SetNonValidSignUpFlag(pnum_of_search_criteria, pout_structure);
            }
            else
            {
                VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(*pnum_of_search_criteria + 1);

                /* ((upnp:seriesID = 0) AND (vx:X_isSeriesLinked != 1))*/
                group_start_index = (*pnum_of_search_criteria);

                NAV_Plugin_SetNonValidSeriesFlag(pnum_of_search_criteria, pout_structure);
                pout_structure[(*pnum_of_search_criteria)-1].nav_log_op = NAV_LOGICAL_OP_AND;

                VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(*pnum_of_search_criteria + 1);
                NAV_Plugin_SetNonValidSignUpFlag(pnum_of_search_criteria, pout_structure);

                pout_structure[(*pnum_of_search_criteria)-1].bracket_close = 1;
                pout_structure[(*pnum_of_search_criteria)-1].nav_log_op = NAV_LOGICAL_OP_AND;

                pout_structure[group_start_index].grp_start = 1;
                pout_structure[((*pnum_of_search_criteria) - 1)].grp_end = 1;
            }
            int_status = NAV_PGN_STATUS_OK;
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                   "Configured UnSupported GroupType %d in GSA Param Bag for NGroup mask", group_type));
        }
        /*CAUTION: Due to the old behaviour, retuen status is set to OK*/
        int_status = NAV_PGN_STATUS_OK;

    } while(0);

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_ContentInstanceGroupAndNonGroupTypeHdlr
*
******************************************************************************/
/*!
*  \brief:  This function configures the required UPNP Property filters in search
*           query request structure, when both group and non-group flag is set from
*           application.
*
*  \param[in]: NAV_UBYTE * : Pointer to Number of Search Criteria string
*  \param[in]: GSA_GROUP_TYPE_FLAG : GroupType param given from application
*  \param[out]:nav_pgn_int_srh_criteria_outtempstruct *: Pointer to output structure
*
*  \return: None
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_ContentInstanceGroupAndNonGroupTypeHdlr(NAV_UBYTE * pnum_of_search_criteria,
                                                    nav_pgn_int_srh_criteria_outtempstruct * pout_structure,
                                                    GSA_GROUP_TYPE_FLAG group_type)
{/*ULive01505195*/
    NAV_PGN_INT_STATUS  int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_ContentInstanceGroupAndNonGroupTypeHdlr");

    do
    {
        if(NAV_TRUE == NAV_Plugin_IsGroupTypeValid(group_type))
        {
            VALIDATE_MAX_SRCH_CRITERIA_REACHED_AND_BREAK(*pnum_of_search_criteria + 1);
            /* MRDVR 1.5 doesnot have a requirement of showing grouped as well as non grouped items in single screen
            In case query is still amde, put griouptype in search query and server will fail it*/

            /*Configure vx_X_GroupType property in the out structure*/
            NAV_Plugin_SetGroupTypeProperty(pnum_of_search_criteria, pout_structure, group_type);

            int_status = NAV_PGN_STATUS_OK;
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "Valid GroupType is not configured in GSA Parambag [%d]", group_type));
        }

        /*CAUTION: Due to the old behaviour, retuen status is set to OK*/
        int_status = NAV_PGN_STATUS_OK;
    }while(0);

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleGroupChannelName
*
******************************************************************************/
/*!
*  \brief: This function updates the Channel Name information of GroupContent
*          into GSA's extended structure parameter.
*
*  \param[in]: NAVT_REQUESTED_DATA_TYPES *: Pointer to Property Data
*  \param[in]: NAV_SRH_PGN_SEARCH_SESSION *: Pointer to Search Session
*  \param[out]:GSA_RESULT_ELEM *: Pointer to GSA result element structure
*
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleGroupChannelName(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{/*ULive01505195*/
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleGroupChannelName");
    NAV_LOG_ENTRY();

    NAV_Plugin_Util_SetParamInGSAParamBag(
                        (NAV_UINT32)GSA_SEARCH_SOURCE_GROUP,
                        pGsa_result->elem.group_info.extended_info,
                        GSA_PARAM_TYPE_CHANNEL_NAME,
                        &pProperty_data->sys_string);

    SYSTEMSTRING_Destroy(pProperty_data->sys_string);

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT Group EX channel name sys str handle:[%x]\n",
                pProperty_data->sys_string));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleGroupViewedStatus
*
******************************************************************************/
/*!
*  \brief: This function updates the viewed status information of GroupContent
*          into GSA through extended parameter.
*
*  \param[in]: NAVT_REQUESTED_DATA_TYPES *: Pointer to Property Data
*  \param[in]: NAV_SRH_PGN_SEARCH_SESSION *: Pointer to Search Session
*  \param[out]:GSA_RESULT_ELEM *: Pointer to GSA result element structure
*
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleGroupViewedStatus(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES* pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{/*ULive01736966*/
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleGroupViewedStatus");

    NAV_Plugin_Util_SetParamInGSAParamBag((NAV_UINT32)GSA_SEARCH_SOURCE_GROUP,
                                           pGsa_result->elem.group_info.extended_info,
                                           GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG,
                                           &pProperty_data->bool_value);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                       "Viewed Status of GroupContent:[%d]",pProperty_data->bool_value));
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleGroupType
*
******************************************************************************/
/*!
*  \brief: This function updates GroupType information for the received GroupContents
*          from response XML to GSA Result Element response structure.
*
*  \param[in]: NAVT_REQUESTED_DATA_TYPES *: Pointer to Property Data
*  \param[in]: NAV_SRH_PGN_SEARCH_SESSION *: Pointer to Search Session
*  \param[out]:GSA_RESULT_ELEM *: Pointer to GSA result element structure
*
*  \return: None
******************************************************************************/
static void NAV_Plugin_INT_HandleGroupType(
                NAV_IN    NAVT_REQUESTED_DATA_TYPES*  pProperty_data,
                NAV_OUT   GSA_RESULT_ELEM* pGsa_result,
                NAV_IN    NAV_SRH_PGN_SEARCH_SESSION* pSrhSession)
{/*ULive01736966*/
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleGroupType");

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Received GroupType Param value[%ld - 0x%x]",
                       pProperty_data->ulong_value, pProperty_data->ulong_value));

    pGsa_result->elem.group_info.group_type = pProperty_data->ulong_value;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_HandleGroupChannelLocator
*
******************************************************************************/
/*!
*  \brief:  This function fills the channel locator field  of GSA result structure with the input value.
*  \param[in]:   pProperty_data: The property data with proper field filled by NAVigator.
*                      pGsa_result:      The GSA result structure.
*                      pSrhSession:     The search session at plugin to which this result belongs.
*  \param[out]: pGsa_result:      GSA result structure with filled channel locator.
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_INT_HandleGroupChannelLocator(
                    NAV_IN    NAVT_REQUESTED_DATA_TYPES     *pProperty_data,
                    NAV_OUT   GSA_RESULT_ELEM               *pGsa_result,
                    NAV_IN    NAV_SRH_PGN_SEARCH_SESSION    *pSrhSession)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_HandleGroupChannelLocator");
    NAV_LOG_ENTRY();

    pGsa_result->elem.group_info.channel_locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
    pGsa_result->elem.group_info.channel_locator.locator.locator_handle = pProperty_data->sys_locator;

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "RESULT GROUP channel ID locator handle:[%x]",
                pProperty_data->sys_locator));

    NAV_LOG_EXIT();
}

