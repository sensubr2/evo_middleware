/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
#ifdef _APP_FUNC_C_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h" 
#include "xpush_types.h" /* Needed for xpush client name in the xpush priority upgrade */
#include "plugin_external_disks.h"
#include "xstring.h"
#include "impexp.h" /* added for reading impexp content status for a PDL item */
#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
#include "xca.h"		 /* included for compatibility key related functionality - DVRLite project  */ 
#endif
#ifdef	XTVSER_FEATURE_METADATA
#include "pcdbif_rmd.h"
#endif

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
#include "xsignup.h"
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

#define MAX_VERSION_UPDATE_FUNCS 34
#define MAX_VERSION_UPDATE_TRANSCODE_FUNCS 1
typedef XSTATUS (*VersionUpdateFuncPtr) (XCATHANDLE cat_handle, XPROGHANDLE prog_handle);
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle)\
    {    XUSHORT db_id=0;\
        db_id = (prog_handle)>>12;\
        if(db_id)\
            return XFALSE;\
    }

/* This file included from appfunc.c
XDEBUG_DEFINE_FILE(__FILE__, CTLG)	*/

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
#include "xstring.h"


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XBOOL APPFUNC_filterNoForeground (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterNoOtherForeground (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterHiddenNoOtherFG (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecordedNoOtherFG (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterViewedNoOtherFG (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_FilterOnDemandBoxOffice(_in_ XCATHANDLE cat_handle,
											  _in_ XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_FilterOnDemand(_in_ XCATHANDLE cat_handle,
									 _in_ XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterToDo	(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_FilterBookedCurrRecording(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_FilterPlannerRecord (XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterPushScreen (XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterManualRecord(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterIPPV(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterToDoSems(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterSeriesLink(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecordedAllSeries(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterViewedSeries(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecordedNonViewedSeries(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterPush(XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterViewedPush (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterNonViewedPush (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecordAndMarkDeleted (XCATHANDLE cat_handle,
												XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_FilterRecordedAllNonSeriesLink(XCATHANDLE cat_handle,
								XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_FilterRemBook (XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterAllByQuota (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterDownloadedRegularEvents (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecordedDownloaded (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterNotHiddenTemp (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle);
PRVFUNC XBOOL APPFUNC_filterRecordInExternalHardDisk(XCATHANDLE cat_handle,
                                                 XPROGHANDLE prog_handle);


PRVFUNC XBOOL APPFUNC_filterRecordedAndDownloadedViewed (XCATHANDLE cat_handle,     
										XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecordedDownloadedDownloadingandNonFailed (XCATHANDLE cat_handle,
                                  							 XPROGHANDLE prog_handle);
PRVFUNC XBOOL APPFUNC_filterRecordedDownloadedDownloadingNonFailedandViewed(XCATHANDLE cat_handle,
                                  							 XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterRecordedDownloadedNonFailed(XCATHANDLE cat_handle,
                                  							 XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterCaInCompatibleEvents (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle);
#ifdef XTVSER_FEATURE_XTAG
PRVFUNC XBOOL APPFUNC_filterTagid(XCATHANDLE cat_handle,XPROGHANDLE prog_handle);
PRVFUNC XBOOL APPFUNC_filterAutotagEvents(XCATHANDLE cat_handle,XPROGHANDLE prog_handle);							 
#endif

PRVFUNC XBOOL APPFUNC_filterTransJopaDBNotHiddenTemp(XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle);

PRVFUNC XBOOL APPFUNC_filterTranscodeEntries(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle);
PRVFUNC	XBOOL APPFUNC_filterTranscodeNonDeletedEntries(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle);
PRVFUNC XBOOL APPFUNC_filterRecordingAndRecordStarting(XCATHANDLE cat_handle,XPROGHANDLE prog_handle);							 

PRVFUNC XBOOL APPFUNC_filterRecordingOrRecordStartingToBeStarted(XCATHANDLE cat_handle,XPROGHANDLE prog_handle);							 
			
PRVFUNC XLONG APPFUNC_sortVisibilityWindow (XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);


PRVFUNC XLONG APPFUNC_sortBoxOfficeAZ (XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortSignupHandle (XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortKoreanAlphabetically(XCATHANDLE cat_handle,
												XPROGHANDLE prog_handle1,
										 		XPROGHANDLE prog_handle2);


#if 0
PRVFUNC XLONG  KoreanCharSort(XUCHAR name1hi, XUCHAR name1lo, XUCHAR name2hi, XUCHAR name2lo );


PRVFUNC XLONG  ASCIIKoreanUNIcodeCharSort(XUCHAR *name1, XUCHAR *name2);
#endif


PRVFUNC XLONG APPFUNC_sortViewedAZ  ( XCATHANDLE cat_handle,
								XPROGHANDLE progHandle1,
								XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortUnViewedAZ  ( XCATHANDLE cat_handle,
								XPROGHANDLE progHandle1,
								XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortExpirationTime(XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortDownloadedFirst(XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortTimeDownloadedByEndTime(XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);
PRVFUNC XLONG APPFUNC_sortTimeDownloadedByDescendingEndTime(XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);
PRVFUNC XLONG APPFUNC_sortEventDurationAscending( XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);
PRVFUNC XLONG APPFUNC_sortEventDurationDescending( XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);

PRVFUNC XLONG APPFUNC_sortChannelNameAlphabetically( XCATHANDLE cat_handle,
									  XPROGHANDLE progHandle1,
									  XPROGHANDLE progHandle2);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionPriorityUpdate(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);


PRVFUNC XSTATUS APPFUNC_UpdateNewVersionNewStatuses(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionEpgFlagUpdates(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionOECMURLUpdates(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionXpushNotifyUpdates(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionOPPVOPCODEUpdates(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionEventBodyStartUpdates(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionOffsetStartTimeUpdates(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionThumbnail(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

#ifdef XTVSER_FEATURE_BDL
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionBDL(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);
#endif 

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionCompDevices_MRDVR_BroadCastStartTime(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateServerPlayBack(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateClientLastViewedPosition(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateHEPViewed(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionRecordPlayDescriptor(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdatePDLDurationFlag(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);


#ifdef XTVSER_FEATURE_XTAG
PRVFUNC XSTATUS APPFUNC_UpdateXtag(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);
#endif
PRVFUNC XSTATUS APPFUNC_UpdateEventRenamed(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);


PRVFUNC XSTATUS APPFUNC_UpdateEHDDProperties(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);
#ifdef	XTVSER_FEATURE_METADATA
PRVFUNC	XSTATUS APPFUNC_UpdateMetadaInformation(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);
#endif
PRVFUNC XSTATUS APPFUNC_UpdatePlaybackRecomended(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_Update_content_group_id(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateDRMLicenseInfo(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateFileNameLength(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateProfileId(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateEstFileds(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);


PRVFUNC XSTATUS APPFUNC_UpdateContentEncryptionType(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_Update_content_instance_id(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_Update_PT_expiry_time(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_Update_PT_guard_time(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateParentGroupProperties(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateEstOffer(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PRVFUNC XSTATUS APPFUNC_UpdateContentSkipOffsets(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

#ifdef XTVSER_CONFIG_PROJECT_DBS_VIEWED_STATUS
PRVFUNC XSTATUS APPFUNC_UpdateViewedStatus(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

static void getContentIdFromIPVodProgId(XCATHANDLE   cat_handle,
                                        XPROGHANDLE  prog_handle,
                                        XDATA        *content_group_id);
#endif /* XTVSER_CONFIG_PROJECT_DBS_VIEWED_STATUS */

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
PRVFUNC XBOOL APPFUNC_filterCSERRecord (XCATHANDLE cat_handle,   XPROGHANDLE prog_handle);
#endif

PRVFUNC XSTATUS APPFUNC_UpdateArchiveContent(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);
PRVFUNC XSTATUS APPFUNC_UpdateAdSmartContent(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

/* Mapping of Project Filter-types to Filter functions */
APPFUNC_FILTER project_appfunc_filters[] =
{
	{E_XFILTER_NO_FOREGROUND,(filterFUNC)APPFUNC_filterNoForeground},
	{E_XFILTER_NO_OTHER_FOREGROUND,(filterFUNC)APPFUNC_filterNoOtherForeground},
	{E_XFILTER_HIDDEN_NO_OTHER_FG,(filterFUNC)APPFUNC_filterHiddenNoOtherFG},
	{E_XFILTER_RECORDED_NO_OTHER_FG,(filterFUNC)APPFUNC_filterRecordedNoOtherFG},
	{E_XFILTER_VIEWED_NO_OTHER_FG,(filterFUNC)APPFUNC_filterViewedNoOtherFG},
	{E_XFILTER_ON_DEMAND_BOX_OFFICE,(filterFUNC)APPFUNC_FilterOnDemandBoxOffice},
	{E_XFILTER_ON_DEMAND,(filterFUNC)APPFUNC_FilterOnDemand},
	{E_XFILTER_TODO,(filterFUNC)APPFUNC_filterToDo},
	{E_XFILTER_TODO_SEMS,(filterFUNC)APPFUNC_filterToDoSems},
	{E_XFILTER_SERIES_LINK,(filterFUNC)APPFUNC_filterSeriesLink},
	{E_XFILTER_RECORDED_ALL_SERIES,(filterFUNC)APPFUNC_filterRecordedAllSeries},
	{E_XFILTER_VIEWED_SERIES,(filterFUNC)APPFUNC_filterViewedSeries},
	{E_XFILTER_RECORDED_NON_VIEWED_SERIES,(filterFUNC)APPFUNC_filterRecordedNonViewedSeries},
	{E_XFILTER_BOOKED_CURR_RECORDING,(filterFUNC)APPFUNC_FilterBookedCurrRecording},
	{E_XFILTER_MANUAL_RECORD,(filterFUNC)APPFUNC_filterManualRecord},
	{E_XFILTER_IPPV,(filterFUNC)APPFUNC_filterIPPV},
	{E_XFILTER_PLANNER_RECORD,(filterFUNC)APPFUNC_FilterPlannerRecord},
	{E_XFILTER_PUSH_SCREEN,(filterFUNC)APPFUNC_filterPushScreen},
	{E_XFILTER_ALL_PUSH_EVENT,(filterFUNC)APPFUNC_filterPush},
	{E_XFILTER_VIEWED_PUSH,(filterFUNC)APPFUNC_filterViewedPush},	
	{E_XFILTER_NON_VIEWED_PUSH,(filterFUNC)APPFUNC_filterNonViewedPush},
	{E_XFILTER_RECORD_AND_MARKED_DELETED,(filterFUNC)APPFUNC_filterRecordAndMarkDeleted},
	{E_XFILTER_RECORDED_ALL_NON_SERIES,(filterFUNC)APPFUNC_FilterRecordedAllNonSeriesLink},	
   	{E_XFILTER_REMBOOK,(filterFUNC)APPFUNC_FilterRemBook},
   	{E_XFILTER_ALL_BY_QUOTA,(filterFUNC)APPFUNC_filterAllByQuota},
   	{E_XFILTER_CA_IN_COMPATIBLE_EVENTS, (filterFUNC)APPFUNC_filterCaInCompatibleEvents},
    {E_XFILTER_DOWNLOADED_REGULAR_EVENTS, (filterFUNC)APPFUNC_filterDownloadedRegularEvents},    
	{E_XFILTER_RECORDED_DOWNLOADED, (filterFUNC)APPFUNC_filterRecordedDownloaded},
	{E_XFILTER_RECORDED_AND_DOWNLOADED_VIEWED,(filterFUNC)APPFUNC_filterRecordedAndDownloadedViewed},
    {E_XFILTER_DOWNLOADED_REGULAR_EVENTS, (filterFUNC)APPFUNC_filterDownloadedRegularEvents},
    {E_XFILTER_RECORDED_DOWNLOADED_DOWNLOADING_AND_NONFAILED,(filterFUNC)APPFUNC_filterRecordedDownloadedDownloadingandNonFailed},
	{E_XFILTER_RECORDED_DOWNLOADED_DOWNLOADING_NONFAILED_AND_VIEWED,(filterFUNC)APPFUNC_filterRecordedDownloadedDownloadingNonFailedandViewed},
	{E_XFILTER_RECORDED_DOWNLOADED_NONFAILED,(filterFUNC)APPFUNC_filterRecordedDownloadedNonFailed},
	{E_XFILTER_NOT_HIDDEN_DELETED_TEMP,(filterFUNC)APPFUNC_filterNotHiddenTemp },
#ifdef XTVSER_FEATURE_XTAG
	{E_XFILTER_DISPLAY_EVENTS_IN_TAG,(filterFUNC)APPFUNC_filterTagid},
	{E_XFILTER_AUTOTAG_EVENTS,(filterFUNC)APPFUNC_filterAutotagEvents},
#endif
    {E_XFILTER_IN_EXTERNAL_HDD,(filterFUNC)APPFUNC_filterRecordInExternalHardDisk},
    {E_XFILTER_RECORDING_AND_RECORD_STARTING,(filterFUNC)APPFUNC_filterRecordingAndRecordStarting},
    {E_XFILTER_TRANSJOPADB_NOT_HIDDEN_TEMP,(filterFUNC)APPFUNC_filterTransJopaDBNotHiddenTemp },
	{E_XFILTER_TRANSCODE, (filterFUNC)APPFUNC_filterTranscodeEntries},
	{E_XFILTER_TRANSCODE_NOT_DELETED,(filterFUNC)APPFUNC_filterTranscodeNonDeletedEntries},
 	{E_XFILTER_RECORDING_OR_RECORD_STARTING_OR_TOBE_STARTED,(filterFUNC)APPFUNC_filterRecordingOrRecordStartingToBeStarted},
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE 	
 	{E_XFILTER_CSER_RECORD,(filterFUNC)APPFUNC_filterCSERRecord},
#endif	
	{E_XFILTER_PROJ_APPFUNC_LAST, (filterFUNC)XNULL}/* dummy, to sign last item */
};

/* Mapping of Project Sort-types to Sort functions */
APPFUNC_SORT project_appfunc_sorts[] =
{	
	{E_XSORT_VISIBILITY_WINDOW,(sortFUNC)APPFUNC_sortVisibilityWindow},
	{E_XSORT_BOX_OFFICE_AZ,(sortFUNC)APPFUNC_sortBoxOfficeAZ},
	{E_XSORT_SIGNUP_HANDLE,(sortFUNC)APPFUNC_sortSignupHandle},
	{E_XSORT_VIEWED_AZ,(sortFUNC)APPFUNC_sortViewedAZ},
	{E_XSORT_UNVIEWED_AZ,(sortFUNC)APPFUNC_sortUnViewedAZ},
	{E_XSORT_EXPIRATION_TIME, (sortFUNC)APPFUNC_sortExpirationTime},
	{E_XSORT_DOWNLOADED_FIRST, (sortFUNC)APPFUNC_sortDownloadedFirst},		
	{E_XSORT_TIME_DOWNLOADED_BY_END_TIME, (sortFUNC)APPFUNC_sortTimeDownloadedByEndTime},		
    {E_XSORT_DOWNLOADED_BY_END_TIME_DESCENDING, (sortFUNC)APPFUNC_sortTimeDownloadedByDescendingEndTime},   
    {E_XSORT_DURATION_ASCENDING,(sortFUNC)APPFUNC_sortEventDurationAscending},
    {E_XSORT_DURATION_DESCENDING,(sortFUNC)APPFUNC_sortEventDurationDescending},
    {E_XSORT_ALPHABETICALLY_CHANNELNAME,(sortFUNC)APPFUNC_sortChannelNameAlphabetically},
	{E_XSORT_NONE, (sortFUNC)XNULL} /* dummy, to sign last item */
};


int KoreanFontSortListPivot[] = 
	{
		  0x0100,  /*0x3130*/ 
		  0xAC00,  /*0x3131*/ 
		  0xAE4C,  /*0x3132*/ 
		  0xB098,  /*0x3133*/ 
		  0xB098,  /*0x3134*/ 
		  0xB2E4,  /*0x3135*/ 
		  0xB2E4,  /*0x3136*/ 
		  0xB2E4,  /*0x3137*/ 
		  0xB530,  /*0x3138*/ 
		  0xB77C,  /*0x3139*/ 
		  0xB9C8,  /*0x313A*/ 
		  0xB9C8,  /*0x313B*/ 
		  0xB9C8,  /*0x313C*/ 
		  0xB9C8,  /*0x313D*/ 
		  0xB9C8,  /*0x313E*/ 
		  0xB9C8,  /*0x313F*/ 
		  0xB9C8,  /*0x3140*/ 
		  0xB9C8,  /*0x3141*/ 
		  0xBC14,  /*0x3142*/ 
		  0xBE60,  /*0x3143*/ 
		  0xC0AC,  /*0x3144*/ 
		  0xC0AC,  /*0x3145*/ 
		  0xC2F8,  /*0x3146*/ 
		  0xC544,  /*0x3147*/ 
		  0xC790,  /*0x3148*/ 
		  0xC9DC,  /*0x3149*/ 
		  0xCC28,  /*0x314A*/ 
		  0xCE74,  /*0x314B*/ 
		  0xD0C0,  /*0x314C*/ 
		  0xD30C,  /*0x314D*/ 
		  0xD558,  /*0x314E*/ 
		  0xFFFF   /*0x314F*/ 
	};

int KoreanFontJamo = 0x31;
int KoreanFontSortListPivotFirst = 0x30;
int KoreanFontSortListPivotLast  = 0x4f;


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_ComputeBitrate (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle,
                                        XULONG *max_bitrate,
                                        XULONG *ave_bitrate)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_ComputeBitrate)

    XSTATUS stat = X_OK; /*function status*/
    XUCHAR streamDefinitionType = XSTREAM_DEFINITION_TYPE_UNDEF;
	/* NOTE: MEANWHILE ignore encoding because it is known only after start of recording:
	Property:	E_XCATALOG_PROP_STREAM_ENCODING_TYPE
	Default:	XSTREAM_ENCODING_TYPE_UNDEF
    Was used in case of XSTREAM_DEFINITION_TYPE_VIDEO_HD:
                if (streamEncodingType == XSTREAM_ENCODING_TYPE_VIDEO_H264) (-AVC MPEG4)
				*max_bitrate = *ave_bitrate = (XULONG) (11 * BYTE_PER_MEGA); // 11 Mbits/Sec
                else (- MPEG2):
                *max_bitrate = *ave_bitrate = (XULONG) (20 * BYTE_PER_MEGA); // 20 Mbits/Sec
	*/

    *max_bitrate = *ave_bitrate = 0;

    if (stat == X_OK)
        stat = XCATALOG_GetPropU8 (cat_handle, prog_handle,
            E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, &streamDefinitionType);

	XDEBUG_HIGH_REPORT_2(0u,"E_XCATALOG_PROP_STREAM_DEFINITION_TYPE=%d Prog_handle:%d",streamDefinitionType,prog_handle);

    if (stat == X_OK) {
        switch (streamDefinitionType) {
            case XSTREAM_DEFINITION_TYPE_VIDEO_HD:
			case XSTREAM_DEFINITION_TYPE_VIDEO_3D:

                *max_bitrate = *ave_bitrate = (XULONG) (HD_VIDEO_BIT_RATE * BYTE_PER_MEGA); 

                break;

            case XSTREAM_DEFINITION_TYPE_VIDEO_SD:
				
                *max_bitrate = *ave_bitrate = (XULONG) (SD_VIDEO_BIT_RATE * BYTE_PER_MEGA); 
             
                break;

            default:
                /* undefined */
                stat = XSETUP_GetDefaultAverageBitrate(ave_bitrate);
                if (stat == X_OK)
                    stat = XSETUP_GetDefaultMaxBitrate(max_bitrate);
                break;
        }
    }

    return stat;
}

/*===========================================================================*/

PUBFUNC XSTATUS APPFUNC_GetLastCopyIndex(XCATHANDLE cat_handle,
										  XUCHAR * LastIndex)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetLastCopyIndex)

	XPROGHANDLE checked_prog_handle; /*program handle*/
	XULONG num = 0; /*searching on catalog*/
	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
	XSTATUS handle_stat = X_ERROR; /*program handle status*/
	filterFUNC filter;
	sortFUNC sort;


	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	if (stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}


	if (stat == X_OK)
		stat = APPFUNC_GetFilterByType(E_XFILTER_COPY, &filter);
	if (stat == X_OK)
		stat = APPFUNC_GetSortByType(E_XSORT_COPY_INDEX, &sort);
	/*do filter*/
	if (stat == X_OK)
		stat = CATALOG_FilterSort(cat_handle, filter, sort);

	if (stat == X_OK)
		stat = XCATALOG_GetNumItems(cat_handle, &num);

	if (num > 0)
	{
		if (stat == X_OK)
			handle_stat = XCATALOG_GetItem (cat_handle,
			&checked_prog_handle, num - 1);
		if ((handle_stat != X_OK) && (stat == X_OK))
			stat = handle_stat;

		if (stat == X_OK)
			stat = XCATALOG_GetPropNumber (cat_handle,
			checked_prog_handle, E_XCATALOG_PROP_COPY_INDEX, (XULONG *) LastIndex);

		/*free program handle*/
		if (handle_stat == X_OK)
			handle_stat = XCATALOG_FreeProgramHandle (
			cat_handle, checked_prog_handle);
		if ((handle_stat != X_OK) && (stat == X_OK))
			stat = handle_stat;
	}
	else
	{
		*LastIndex = XCATALOG_COPY_INDEX_DEFAULT;
	}


	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	XDEBUG_LOW_REPORT_1(0u,"LastIndex = %u  \n", *LastIndex);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS	APPFUNC_UpdateProjectVersion(_in_ XUCHAR currentVersion,
											 _in_ XUCHAR prevVersion)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_UpdateProjectVersion)

	XSTATUS stat=XSTATUS_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;/* program handle */
	XULONG i = 0, j = 0,num = 0; /* searching on catalog */
	XUSHORT NumofFunc = 0;
	VersionUpdateFuncPtr FuncArry[MAX_VERSION_UPDATE_FUNCS];
	#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 
	XUSHORT TranscodeNumofFunc = 0;
	VersionUpdateFuncPtr TranscodeFuncArry[MAX_VERSION_UPDATE_TRANSCODE_FUNCS];
	#endif




    if ( (prevVersion < XTV_CATALOG_VERSION_MOR_PRIORITY_UPDATE) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_PRIORITY_UPDATE) ){
		FuncArry[NumofFunc] = APPFUNC_UpdateNewVersionPriorityUpdate;
		NumofFunc++;
	}

	if ( (prevVersion < XTV_CATALOG_VERSION_MOR_EXTERNAL_DISK) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_EXTERNAL_DISK) ){
		FuncArry[NumofFunc] = CTLG_PLUGIN_EXTERNAL_DISKS_UpdateToNewVersion;
		NumofFunc++;
	}

	if ( (prevVersion < XTV_CATALOG_VERSION_MOR_NEW_STATUSES) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_NEW_STATUSES) ){
		FuncArry[NumofFunc] = APPFUNC_UpdateNewVersionNewStatuses;
		NumofFunc++;

	}
if ( (prevVersion < XTV_CATALOG_VERSION_MOR_EPG_FLAG_UPDATE) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_EPG_FLAG_UPDATE) ){
		FuncArry[NumofFunc] = APPFUNC_UpdateNewVersionEpgFlagUpdates;
		NumofFunc++;
	}

	if ( (prevVersion < XTV_CATALOG_VERSION_MOR_OECM_URL_UPDATE) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_OECM_URL_UPDATE) ){
		FuncArry[NumofFunc] = APPFUNC_UpdateNewVersionOECMURLUpdates;
		NumofFunc++;
	}

	if ( (prevVersion < XTV_CATALOG_VERSION_MOR_XPUSH_NOTIFY_UPDATE) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_XPUSH_NOTIFY_UPDATE) ){
		FuncArry[NumofFunc] = APPFUNC_UpdateNewVersionXpushNotifyUpdates;
		NumofFunc++;
	}

	if ( (prevVersion < XTV_CATALOG_VERSION_MOR_OPPV_OPCODE_UPDATE) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_OPPV_OPCODE_UPDATE) ){
		FuncArry[NumofFunc] = APPFUNC_UpdateNewVersionOPPVOPCODEUpdates;
		NumofFunc++;
	}

	if ( (prevVersion < XTV_CATALOG_VERSION_MOR_EVENT_BODY_ST_TIME) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_EVENT_BODY_ST_TIME) ){
		FuncArry[NumofFunc] = APPFUNC_UpdateNewVersionEventBodyStartUpdates;
		NumofFunc++;
	}	

	if ( (prevVersion < XTV_CATALOG_VERSION_MOR_OFFSET_START_TIME) &&
		 (currentVersion >= XTV_CATALOG_VERSION_MOR_OFFSET_START_TIME) ){
		FuncArry[NumofFunc] = APPFUNC_UpdateNewVersionOffsetStartTimeUpdates;
		NumofFunc++;
	}

	if ( (prevVersion < XTV_CATALOG_VERSION_THUMBNAIL_EXISTS_UPDATE) &&
			 (currentVersion >= XTV_CATALOG_VERSION_THUMBNAIL_EXISTS_UPDATE) ){
			FuncArry[NumofFunc] = APPFUNC_UpdateNewVersionThumbnail;
			NumofFunc++;
	}
	#ifdef XTVSER_FEATURE_BDL
	if ( (prevVersion < XTV_CATALOG_BDL_PROPERTIES_UPDATE) &&
			 (currentVersion >= XTV_CATALOG_BDL_PROPERTIES_UPDATE) ){
			FuncArry[NumofFunc] = APPFUNC_UpdateNewVersionBDL;
			NumofFunc++;
	}
	#endif

    if ( (prevVersion < XTV_CATALOG_VERSION_COMPDEVICE_MRDVR_BROADCASTSTARTTIME) &&
			 (currentVersion >= XTV_CATALOG_VERSION_COMPDEVICE_MRDVR_BROADCASTSTARTTIME) ){
			FuncArry[NumofFunc] = APPFUNC_UpdateNewVersionCompDevices_MRDVR_BroadCastStartTime;
			NumofFunc++;
	}
	if ( (prevVersion < XTV_CATALOG_VERSION_MRDVR_SERVERPLAYBACK) &&
			 (currentVersion >= XTV_CATALOG_VERSION_MRDVR_SERVERPLAYBACK) ){
			FuncArry[NumofFunc] = APPFUNC_UpdateServerPlayBack;
			NumofFunc++;
	}
	
	if ( (prevVersion < XTV_CATALOG_VERSION_MRDVR_CLIENTPLAYPOSITION) &&
			 (currentVersion >= XTV_CATALOG_VERSION_MRDVR_CLIENTPLAYPOSITION) ){
			FuncArry[NumofFunc] = APPFUNC_UpdateClientLastViewedPosition;
			NumofFunc++;
	}
	if ( (prevVersion < XTV_CATALOG_VERSION_MRDVR_HEPVIEWED) &&
			 (currentVersion >= XTV_CATALOG_VERSION_MRDVR_HEPVIEWED) ){
			FuncArry[NumofFunc] = APPFUNC_UpdateHEPViewed;
			NumofFunc++;
	}
    
    if ( (prevVersion < XTV_CATALOG_VERSION_RECORD_PLAY_DESCRIPTOR) &&
                 (currentVersion >= XTV_CATALOG_VERSION_RECORD_PLAY_DESCRIPTOR) ){
			FuncArry[NumofFunc] = APPFUNC_UpdateNewVersionRecordPlayDescriptor;
			NumofFunc++;
    }

	if ( (prevVersion < XTV_CATALOG_VERSION_PDL_DURATION_FLAG) &&
                 (currentVersion >= XTV_CATALOG_VERSION_PDL_DURATION_FLAG) ){
            FuncArry[NumofFunc] = APPFUNC_UpdatePDLDurationFlag;
			NumofFunc++;
    }

#ifdef XTVSER_FEATURE_XTAG
	if((prevVersion < XTV_CATALOG_VERSION_XTAG)&&
		(currentVersion >= XTV_CATALOG_VERSION_XTAG)){
			FuncArry[NumofFunc] = APPFUNC_UpdateXtag;
			NumofFunc++;
	}
#endif
	if ( (prevVersion < XTV_CATALOG_VERSION_EVENT_RENAMED) &&
			 (currentVersion >= XTV_CATALOG_VERSION_EVENT_RENAMED) ){
			FuncArry[NumofFunc] = APPFUNC_UpdateEventRenamed;
			NumofFunc++;
	}
if((prevVersion < XTV_CATALOG_VERSION_EHDD) && (currentVersion>=XTV_CATALOG_VERSION_EHDD)){
			FuncArry[NumofFunc] = APPFUNC_UpdateEHDDProperties;
			NumofFunc++;
	}

#ifdef	XTVSER_FEATURE_METADATA
if((prevVersion < XTV_CATALOG_VERSION_EVENT_METADATA ) && (currentVersion>=XTV_CATALOG_VERSION_EVENT_METADATA )){
			FuncArry[NumofFunc] = APPFUNC_UpdateMetadaInformation;
			NumofFunc++;
	}
#endif
	if((prevVersion < XTV_CATALOG_VERSION_PLAYBACK_RECOMMENDED) && (currentVersion>=XTV_CATALOG_VERSION_PLAYBACK_RECOMMENDED )){
			FuncArry[NumofFunc] = APPFUNC_UpdatePlaybackRecomended;
			NumofFunc++;
	}

#ifdef XTVSER_CONFIG_PROJECT_DBS_VIEWED_STATUS
    if((prevVersion < XTV_CATALOG_VERSION_PDL_CONTENT_GROUP_ID) && (currentVersion >= XTV_CATALOG_VERSION_PDL_CONTENT_GROUP_ID)){
        FuncArry[NumofFunc] = APPFUNC_UpdateViewedStatus;
        NumofFunc++;
    }
#endif /* XTVSER_CONFIG_PROJECT_DBS_VIEWED_STATUS */
	
        if ((prevVersion < XTV_CATALOG_VERSION_PDL_CONTENT_GROUP_ID) && (currentVersion >= XTV_CATALOG_VERSION_PDL_CONTENT_GROUP_ID)){
			FuncArry[NumofFunc] = APPFUNC_Update_content_group_id;
			NumofFunc++;
        }

	if ((prevVersion < XTV_CATALOG_VERSION_DRM_LICENSE) && (currentVersion >= XTV_CATALOG_VERSION_DRM_LICENSE)){
		FuncArry[NumofFunc] = APPFUNC_UpdateDRMLicenseInfo;
		NumofFunc++;
	}

	if ((prevVersion < XTV_CATALOG_VERSION_FILE_NAME_LENGTH_UPDATE) && (currentVersion >= XTV_CATALOG_VERSION_FILE_NAME_LENGTH_UPDATE)){

		#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
		TranscodeFuncArry[TranscodeNumofFunc] = APPFUNC_UpdateFileNameLength;
		TranscodeNumofFunc++;
		#endif
		
	}
	if ((prevVersion < XTV_CATALOG_VERSION_EST_SUPPORT) && (currentVersion >= XTV_CATALOG_VERSION_EST_SUPPORT)){
		FuncArry[NumofFunc] = APPFUNC_UpdateEstFileds;
		NumofFunc++;
	}

    	if ((prevVersion < XTV_CATALOG_VERSION_CONTENT_ENCRYPTION_TYPE) && (currentVersion >= XTV_CATALOG_VERSION_CONTENT_ENCRYPTION_TYPE)){

		FuncArry[NumofFunc] = APPFUNC_UpdateContentEncryptionType;
		NumofFunc++;
    	    }

	if ((prevVersion < XTV_CATALOG_VERSION_CONTENT_INSTANCE_ID) && (currentVersion >= XTV_CATALOG_VERSION_CONTENT_INSTANCE_ID)){
		FuncArry[NumofFunc] = APPFUNC_Update_content_instance_id;
		NumofFunc++;
    }	

	if ((prevVersion < XTV_CATALOG_VERSION_UPDATE_PT_EXPIRY_TIME) && (currentVersion >= XTV_CATALOG_VERSION_UPDATE_PT_EXPIRY_TIME)){
		FuncArry[NumofFunc] = APPFUNC_Update_PT_expiry_time;
		NumofFunc++;
	}	

	if ((prevVersion < XTV_CATALOG_VERSION_UPDATE_PT_GUARD_TIME) && (currentVersion >= XTV_CATALOG_VERSION_UPDATE_PT_GUARD_TIME)){
		FuncArry[NumofFunc] = APPFUNC_Update_PT_guard_time;
		NumofFunc++;
	}	

	if ((prevVersion < XTV_CATALOG_VERSION_PROFILE_EXTENSION) && (currentVersion >= XTV_CATALOG_VERSION_PROFILE_EXTENSION)){
		#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
		FuncArry[NumofFunc] = APPFUNC_UpdateProfileId;
		NumofFunc++;        
		#endif
		
	}

    if ((prevVersion < XTV_CATALOG_VERSION_PARENT_GROUP_PROPERTY_SUPPORT) && (currentVersion >= XTV_CATALOG_VERSION_PARENT_GROUP_PROPERTY_SUPPORT)){
        FuncArry[NumofFunc] = APPFUNC_UpdateParentGroupProperties;
        NumofFunc++;
    }

    if ((prevVersion < XTV_CATALOG_VERSION_EST_OFFER) && (currentVersion >= XTV_CATALOG_VERSION_EST_OFFER)){
        FuncArry[NumofFunc] = APPFUNC_UpdateEstOffer;
        NumofFunc++;
    }

    if ((prevVersion < XTV_CATALOG_VERSION_CONTENT_SKIP_OFFSETS) && (currentVersion >= XTV_CATALOG_VERSION_CONTENT_SKIP_OFFSETS)){
        FuncArry[NumofFunc] = APPFUNC_UpdateContentSkipOffsets;
		NumofFunc++;
	}

    if ((prevVersion < XTV_CATALOG_VERSION_ARCHIVE_CONTENT) && (currentVersion >= XTV_CATALOG_VERSION_ARCHIVE_CONTENT)){
        FuncArry[NumofFunc] = APPFUNC_UpdateArchiveContent;
        NumofFunc++;
    }

    if ((prevVersion < XTV_CATALOG_VERSION_ADSMART) && (currentVersion >= XTV_CATALOG_VERSION_ADSMART)){
        FuncArry[NumofFunc] = APPFUNC_UpdateAdSmartContent;
        NumofFunc++;
    }
/*!!!!!!!!!!!!!!UPDATE MAX_VERSION_UPDATE_FUNCS BEFORE ADDING NEW FUNCTION!!!!!!!!!!!!!!!*/
	
	if (stat == X_OK) {
		stat = CATALOG_GetInternalHandle(&cat_handle);
	}
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	if (stat == X_OK)
		stat = XCATALOG_GetNumItems(cat_handle, &num);

	for (i = 0 ; (stat == X_OK) && (i < num) ; i++) {

		stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);

		for(j = 0; (stat == X_OK) && (j < NumofFunc); j++)
		{
			stat = FuncArry[j](cat_handle, prog_handle);
		}

	}	
	
	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 
 	num=0;
	cat_handle=XCATHANDLE_ILLEGAL;
	prog_handle = XPROGHANDLE_ILLEGAL;
	cat_lock_stat = X_ERROR;
	
	if (stat == X_OK) {
		stat = CATALOG_GetTranscodeHandle(&cat_handle);
	}
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	if (stat == X_OK)
		stat = XCATALOG_GetNumItems(cat_handle, &num);

	for (i = 0 ; (stat == X_OK) && (i < num) ; i++) {

		stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);

		for(j = 0; (stat == X_OK) && (j < TranscodeNumofFunc); j++)
		{
			stat = TranscodeFuncArry[j](cat_handle, prog_handle);
		}
		
	}	

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;
	
#endif

	return (stat);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

PRVFUNC XSTATUS APPFUNC_GetFilterByTypeProject(XFILTER_FUNC_TYPE filter_type,
											   filterFUNC* filter)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetFilterByTypeProject)

    XSTATUS stat = X_OK;
    int indx = 0;

    *filter = XNULL;

	while(project_appfunc_filters[indx].filter_type != E_XFILTER_PROJ_APPFUNC_LAST){

		if(project_appfunc_filters[indx].filter_type == filter_type){
			*filter = project_appfunc_filters[indx].filter_func;
			break;
		}
		indx++;
	}

	/* if didn't find filter function- error */
	if((filter_type != E_XFILTER_PROJ_APPFUNC_LAST) && (*filter == XNULL )){  
		stat = E_APPFUNC_INVALID_PARAMS;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_GetTypeByFilterProject(filterFUNC filter,
												XFILTER_FUNC_TYPE* filter_type)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetTypeByFilterProject)

    XSTATUS stat = X_OK;
    int indx = 0;

    *filter_type = E_XFILTER_PROJ_APPFUNC_LAST;

	while(project_appfunc_filters[indx].filter_func != XNULL){

		if(project_appfunc_filters[indx].filter_func == filter){
			*filter_type = project_appfunc_filters[indx].filter_type;
			break;
		}
		indx++;
	}

	/* if didn't find filter type- error */
	if((filter != XNULL) && (*filter_type == E_XFILTER_PROJ_APPFUNC_LAST )){  
			stat = E_APPFUNC_INVALID_PARAMS;
	}

	return stat;
}

PRVFUNC XSTATUS APPFUNC_GetSortByTypeProject(XSORT_FUNC_TYPE sort_type,
											 sortFUNC *sort)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetSortByTypeProject)

    XSTATUS stat = X_OK;
	int indx = 0;

    *sort = XNULL;

	while(project_appfunc_sorts[indx].sort_type != E_XSORT_NONE){

		if(project_appfunc_sorts[indx].sort_type == sort_type){
			*sort = project_appfunc_sorts[indx].sort_func;
			break;
		}
		indx++;
	}

	/* if didn't find sort function- error */
	if((sort_type != E_XSORT_NONE) && (*sort == XNULL )){  
		stat = E_APPFUNC_INVALID_PARAMS;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_GetTypeBySortProject(sortFUNC sort,
											   XSORT_FUNC_TYPE* sort_type)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_GetTypeBySortProject)

    XSTATUS stat = X_OK;
	int indx = 0;

    *sort_type = E_XSORT_NONE;

	while(project_appfunc_sorts[indx].sort_func != XNULL){

		if(project_appfunc_sorts[indx].sort_func == sort){
			*sort_type = project_appfunc_sorts[indx].sort_type;
			break;
		}
		indx++;
	}

	/* if didn't find sort type- error */
	if((sort != XNULL) && (*sort_type == E_XSORT_NONE )){  
			stat = E_APPFUNC_INVALID_PARAMS;
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortTimeInternal ( XCATHANDLE cat_handle,
										XPROGHANDLE progHandle1,
										XPROGHANDLE progHandle2,
										XCATALOG_PROP time_prop)
/*!<
  \Description: Default sort used by the EPG when displaying programs
				to the user according to their time.
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_sortTimeInternal)

    XTIME	time1 = XTIME_NULL;				/*start time*/
    XTIME	time2 = XTIME_NULL;				/*start time*/
    XPROGRAM_ID	progId1 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
    XPROGRAM_ID	progId2 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
    XSTATUS stat1, stat2 ;
    XUSHORT lg_id1, lg_id2 ;
    XCATALOG_PROP time_prop1,time_prop2; /* time property to sort with, for each program */
    XBOOL isIPprog1,isIPprog2; /* IP program */
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/


   cat_lock_stat = XCATALOG_Lock (cat_handle);

/*commenting to support routing in  transcoding*/
#if 0


    stat1 = XINFO_Read_Prop_Num (cat_handle,
		progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XINFO_Read_Prop_Num (cat_handle,
		progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);


#endif
	stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *)& progId1);
	stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *)& progId2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (progId1 == progId2) /*same program*/
    {
	 if (cat_lock_stat == X_OK)
	      cat_lock_stat = XCATALOG_Unlock (cat_handle);
        return 0;
    }



	stat1 = XCATALOG_GetPropBool(cat_handle,progHandle1,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,& isIPprog1);

	/*commenting to support routing in	transcoding*/
#if 0

    /* For IP items, need to compare by booking_time property */
    /* find sort prop_time for prog1*/
    stat1 = XINFO_Read_Prop_Bool(cat_handle,
	    progHandle1, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIPprog1);

#endif
	if(isIPprog1 == XTRUE){
	    time_prop1 = E_XCATALOG_PROP_BOOKING_TIME;
	}
	else{
	    time_prop1 = time_prop;
	}
	/*commenting to support routing in	transcoding*/

		
		stat2 = XCATALOG_GetPropBool(cat_handle,progHandle2,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,& isIPprog2);
#if 0

	/* find sort prop_time for prog2 */
    stat2 = XINFO_Read_Prop_Bool(cat_handle,
		progHandle2, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIPprog2);

#endif
    if(isIPprog2 == XTRUE){
		time_prop2 = E_XCATALOG_PROP_BOOKING_TIME;
    }
    else{
    	time_prop2 = time_prop;
    }

	/*commenting to support routing in	transcoding*/
#if 0

    /*compare according to scheduled time*/
    stat1 = XINFO_Read_Prop_Num(cat_handle,
		progHandle1, time_prop1, &(time1.time));
    stat2 = XINFO_Read_Prop_Num(cat_handle,
		progHandle2, time_prop2, &(time2.time));

#endif	
	stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1, time_prop1, (XULONG *)& (time1.time));
	stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2, time_prop2, (XULONG *)&  (time2.time));


    XDEBUG_ASSERT ((!stat1) && (!stat2));

    /* Now ,I'm sure both times acquired normally : */
    /* return the right order if no equality */
    if (TDATE_Compare (time1, time2) != 0)
    {
	 if (cat_lock_stat == X_OK)
	      cat_lock_stat = XCATALOG_Unlock (cat_handle);
        return TDATE_Compare (time1, time2);
    }

#if 0
    /*Start time is equal -> compare logical_chnnel_id*/
    stat1 = XINFO_Read_Prop_Num(cat_handle,
		progHandle1, E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *)(&lg_id1));
    stat2 = XINFO_Read_Prop_Num(cat_handle,
		progHandle2, E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *)(&lg_id2));


	#endif
    stat1 = XCATALOG_GetPropShort(cat_handle, progHandle1, E_XCATALOG_PROP_LOGICAL_CHANNEL, &lg_id1);
    stat2 = XCATALOG_GetPropShort(cat_handle, progHandle2, E_XCATALOG_PROP_LOGICAL_CHANNEL, &lg_id2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
	 cat_lock_stat = XCATALOG_Unlock (cat_handle);

    /* can't be that start time and logical id are equal */
    if (lg_id2 < lg_id1) {
        return 1;
    }
    else if (lg_id2 > lg_id1) {
        return -1;
    }
    /* If we got here this means it's the same event with different entries,
	so we sort by program id, unless we get a different requirement. */
    if (progId1 < progId2) {
        return -1;
    }
    else if (progId1 > progId2) {
        return 1;
    }
    return 0;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortTime ( XCATHANDLE cat_handle,
								XPROGHANDLE progHandle1,
								XPROGHANDLE progHandle2)
/*!<
  \Description: Default sort used by the EPG when displaying programs
				to the user according to their time.
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_sortTime)

	return APPFUNC_sortTimeInternal(cat_handle, progHandle1, progHandle2, E_XCATALOG_PROP_START_TIME);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortSignupHandle ( XCATHANDLE cat_handle,
								XPROGHANDLE progHandle1,
								XPROGHANDLE progHandle2)
/*!<
  \Description: Signup handle sort used by the EPG when displaying SL programs
				to the user.
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_sortSignupHandle)

	XULONG signup_id1 = 0;				/*signup handle id*/
    XULONG signup_id2 = 0;				/*signup handle id*/
	XPROGRAM_ID	progId1 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
    XPROGRAM_ID	progId2 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
    XSTATUS stat1, stat2 ;

    stat1 = XCATALOG_GetPropNumber (cat_handle,
		progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber (cat_handle,
		progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (progId1 == progId2) /*same program*/
        return 0;

	stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1,
		E_XCATALOG_PROP_SIGNUP_HANDLE_ID, (XULONG *) &signup_id1);
	stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2,
		E_XCATALOG_PROP_SIGNUP_HANDLE_ID, (XULONG *) &signup_id2);

	XDEBUG_ASSERT ((!stat1) && (!stat2));

	if (signup_id1 < signup_id2) {
		return -1;
	}
	else if (signup_id1 > signup_id2) {
		return 1;
	}

	if (progId1 < progId2) {
        return -1;
    }
    else if (progId1 > progId2) {
        return 1;
    }
    return 0;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortViewedAZ  ( XCATHANDLE cat_handle,
								      XPROGHANDLE progHandle1,
								      XPROGHANDLE progHandle2)
/*!<
  \Description: Sort used by the EPG when to list the programs viewed first and not viewed next.

		Sort order:
			viewed before non viewed
			A to Z program name

  \Parameters:
      \- cat_handle : The catalog handle to use
      \- progHandle1 : program 1 handle to sort
      \- progHandle2 : program 2 handle to sort
  \Returns:
\*---------------------------------------------------------------------------*/
{

    	XDEBUG_DEFINE_FUNC(APPFUNC_sortViewedAZ)

        XBOOL is_viewed1 = XFALSE, is_viewed2 = XFALSE;
    	XSTATUS stat1, stat2 ;
    	XLONG result = 0;


	stat1 = XCATALOG_GetPropBool(cat_handle, progHandle1, E_XCATALOG_PROP_VIEWED, &is_viewed1);
	stat2 = XCATALOG_GetPropBool(cat_handle, progHandle2, E_XCATALOG_PROP_VIEWED, &is_viewed2);

	/* Include the '&& <N>' to identify the string from debug printouts */
    /* TBD - need an enum for this purpose */
    XDEBUG_ASSERT ((!stat2) && (!stat1) && 3);  

	if ((is_viewed1 == XFALSE) && (is_viewed2 == XTRUE)) {
		return 1;
	}
	
    if ((is_viewed1 == XTRUE) && (is_viewed2 == XFALSE)) {
		return -1;
	}

    /* if both are viewed\non-viewed - sort alphabetically */ 
    result = APPFUNC_sortAlphabetically(cat_handle, progHandle1, progHandle2);
    
    return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortUnViewedAZ  ( XCATHANDLE cat_handle,
								        XPROGHANDLE progHandle1,
								        XPROGHANDLE progHandle2)
/*!<
  \Description: Sort used by the EPG when to list the programs not viewed first and viewed next.

		Sort order:
			non viewed before viewed
			A to Z program name

  \Parameters:
      \- cat_handle : The catalog handle to use
      \- progHandle1 : program 1 handle to sort
      \- progHandle2 : program 2 handle to sort
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_sortUnViewedAZ)

	XBOOL is_viewed1 = XFALSE, is_viewed2 = XFALSE;
    XSTATUS stat1, stat2 ;
	XLONG result = 0;


	stat1 = XCATALOG_GetPropBool(cat_handle, progHandle1, E_XCATALOG_PROP_VIEWED, &is_viewed1);
	stat2 = XCATALOG_GetPropBool(cat_handle, progHandle2, E_XCATALOG_PROP_VIEWED, &is_viewed2);

    /* Include the '&& <N>' to identify the string from debug printouts */
    /* TBD - need an enum for this purpose */
	XDEBUG_ASSERT ((!stat2) && (!stat1) && 3);  

	if ((is_viewed1 == XFALSE) && (is_viewed2 == XTRUE)) {
		return -1;
	}
	if ((is_viewed1 == XTRUE) && (is_viewed2 == XFALSE)) {
		return 1;
	}

     /* if both are viewed\non-viewed - sort alphabetically */ 
	result = APPFUNC_sortAlphabetically(cat_handle, progHandle1, progHandle2);
    
    return result;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void APPFUNC_RemoveDVBSpecialCharacters(_in_out_  XUCHAR *str)
{
    XDEBUG_DEFINE_FUNC(APPFUNC_RemoveDVBSpecialCharacters)

    int i=0, j=0;

    if((str[0] == 0x10) && (str[1]==0x00) && (str[2]==0x01))
         i += 3;    /* Strip off any DVB Prefix 0x10,0x00 and 0x01 for DVB_8859_EXT_PRE Latin 6 */
    
    while (str[i] != 0x00)
    {
        str[j++] = str[i++];
    }
    str[j] = '\0';
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortAlphabetically( XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle1,
										 XPROGHANDLE prog_handle2)
/*!<
  \Description: Sort the list alphabetically first and in the case of equal
				names - according to the status
  \Parameters:
      \- cat_handle :
      \- prog_handle1 :
      \- prog_handle2 :
  \Returns: -1, 0, or 1 if the first program is less then, equal, or greater
			then second
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_sortAlphabetically)

    XSTATUS	stat1, stat2;
    XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL, progId2 = XPROGRAM_ID_ILLEGAL;
    XUCHAR	name1[MW_MAX_EVENT_NAME + 1], name2[MW_MAX_EVENT_NAME + 1];	/* programs names */
	int subStringStartIndex1 = 0;
	int subStringStartIndex2 = 0;
	int subStringLen1 = 0;
	int subStringLen2 = 0;
    XBOOL	is_state_active1 = XFALSE, is_state_active2 = XFALSE; /* to indicate if we are in the specified state */
    int	compare = 0 /* the compare results */;
    int	i = 0;
    X_EXT_FLAGS ext_flags1, ext_flags2;

    stat1 = XCATALOG_GetPropNumber(cat_handle,
		prog_handle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber(cat_handle,
		prog_handle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    if (progId1 == progId2) /*same program*/
        return 0;


    /* check if any program is manual recording */

    stat1 = XCATALOG_GetPropU8(cat_handle,
		prog_handle1, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, & ext_flags1);
    stat2 = XCATALOG_GetPropU8(cat_handle,
		prog_handle2, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, & ext_flags2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    if (EXT_FLAGS_IS_MANUAL_REC(ext_flags1)) {
        if (EXT_FLAGS_IS_MANUAL_REC(ext_flags2))	/* both are manual recording */
            return APPFUNC_sortTime(cat_handle, prog_handle1, prog_handle2);	/* compare time */
        else
            return 1;	/* only first is manual recording */
    }
    else if (EXT_FLAGS_IS_MANUAL_REC(ext_flags2))	/* only second is manual recording */
        return -1;


    /* check if name is initialized */
   stat1 =  XCATALOG_IsPropInitialized(cat_handle, prog_handle1, E_XCATALOG_PROP_EVENT_NAME,
		&is_state_active1);
    /*stat1 = XINFO_Is_Initialized(cat_handle, prog_handle1, E_XCATALOG_PROP_EVENT_NAME,
		&is_state_active1);
    stat2 = XINFO_Is_Initialized(cat_handle, prog_handle2, E_XCATALOG_PROP_EVENT_NAME,
		&is_state_active2);*/
    stat2 =  XCATALOG_IsPropInitialized(cat_handle, prog_handle2, E_XCATALOG_PROP_EVENT_NAME,
		&is_state_active2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    if (! is_state_active1) {
        if (! is_state_active2)	/* both are not initialized */
            return APPFUNC_sortTime(cat_handle, prog_handle1, prog_handle2);/* compare time */
        else
            return -1; /* only the first was not initialized */
    }
    else if (! is_state_active2)	/* only the second was not initialized */
        return 1;


    /* check name alphabeticall order */
    stat1 = XCATALOG_GetPropString (cat_handle,
		prog_handle1, E_XCATALOG_PROP_EVENT_NAME, name1);
    stat2 = XCATALOG_GetPropString (cat_handle,
		prog_handle2, E_XCATALOG_PROP_EVENT_NAME, name2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;
	if ((name1[0] != X_DVB_UNICODE_CONTROL_CHAR) &&
			(name2[0] != X_DVB_UNICODE_CONTROL_CHAR))
	{
		
		if ((name1[0] == X_DVB_8859_EXT_CONTROL_CHAR) )
        {
           APPFUNC_RemoveDVBSpecialCharacters(name1);
		}
		if((name2[0] == X_DVB_8859_EXT_CONTROL_CHAR))
        {
           APPFUNC_RemoveDVBSpecialCharacters(name2);
		}
		/* get the event name sub-string that we need to sort by */
		APPFUNC_GetDvbSortSubStringBoundaries(name1, sizeof(name1),
			&subStringStartIndex1, &subStringLen1);

		APPFUNC_GetDvbSortSubStringBoundaries(name2, sizeof(name2),
			&subStringStartIndex2, &subStringLen2);
		if ((subStringLen1 < 1) && (subStringLen2 >= 1)) /* check if the sub-string is empty */
			return -1;

		if ((subStringLen2 < 1) && (subStringLen1 >= 1)) /* check if the sub-string is empty */
			return 1;

		for (i = subStringStartIndex1 ; i< subStringStartIndex1 + subStringLen1 ; i++)
			if (islower(name1[i]))
				name1[i] = (XUCHAR)toupper(name1[i]); /* convert to uppercase */

		for (i = subStringStartIndex2 ; i< subStringStartIndex2 + subStringLen2 ; i++)
			if (islower(name2[i]))
				name2[i] = (XUCHAR)toupper(name2[i]); /* convert to uppercase */

    	/* put '\0' at the end of the sub-strings (for strcmp to work right) */
		name1[subStringStartIndex1 + subStringLen1] = '\0';
		name2[subStringStartIndex2 + subStringLen2] = '\0';
	
	} /* end if X_DVB_UNICODE_CONTROL_CHAR */

	if ((name1[0] != X_DVB_UNICODE_CONTROL_CHAR) && 					 
		(name2[0] != X_DVB_UNICODE_CONTROL_CHAR))
	{
    	compare = strcmp((char *) &(name1[subStringStartIndex1]), (char *) &(name2[subStringStartIndex2]));
	}
	else
	{
		compare = APPFUNC_sortKoreanAlphabetically(cat_handle, prog_handle1, prog_handle2);
	}

    if (compare < 0)
        return -1;
    if (compare > 0)
        return 1;

    /* compare == 0 - same name - sort by viewed, recorded, booked :*/
    /* check if any program was viewed */
    is_state_active1 = APPFUNC_filterViewed(cat_handle, prog_handle1);
    is_state_active2 = APPFUNC_filterViewed(cat_handle, prog_handle2);
    if (is_state_active1) {
        if (is_state_active2)	/* both are viewed */
            return APPFUNC_sortTime(cat_handle, prog_handle1, prog_handle2);/* compare time */
        else	/* only the first was viewed */
            return -1;
    }
    else if (is_state_active2) /* only the second was viewed */
        return 1;

    /* check if any program was recorded */
    is_state_active1 = APPFUNC_filterRecorded(cat_handle, prog_handle1);
    is_state_active2 = APPFUNC_filterRecorded(cat_handle, prog_handle2);
    if (is_state_active1) {
        if (is_state_active2)	/* both are recorded */
            return APPFUNC_sortTime(cat_handle, prog_handle1, prog_handle2);/* compare time */
        else	/* only the first was recorded */
            return -1;
    }
    else if (is_state_active2)	/* only the second was recorded */
        return 1;

    /* check if any program was booked */
    is_state_active1 = APPFUNC_filterBooked (cat_handle, prog_handle1);
    is_state_active2 = APPFUNC_filterBooked(cat_handle, prog_handle2);
    if (is_state_active1) {
        if (is_state_active2)	/* both are booked */
            return APPFUNC_sortTime(cat_handle, prog_handle1, prog_handle2);/* compare time */
        else	/* only the first was booked */
            return -1;
    }
    else if (is_state_active2)	/* only the second was booked */
        return 1;

    return 0;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortExpirationTime(XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle1,
								  XPROGHANDLE prog_handle2)
{
							
/*!<
  \Description: Sort based on the expiration time of the event, with the earliest to expire appearing first 
  				and the events that don't expire coming at last. 
                If expiry time is equal then sort based on the event name.
  \Parameters:
      \- cat_handle    : The catalog handle to use
      \- progHandle1 : program 1 handle to sort
      \- progHandle2 : program 2 handle to sort
  \Returns: -1, 0, or 1 if the first program is less then, equal, or greater than the second.

  \*---------------------------------------------------------------------------*/


    XDEBUG_DEFINE_FUNC(APPFUNC_sortExpirationTime)

	XULONG exp_time_1 = 0;				            /*expiry time - prog1*/
    XULONG exp_time_2 = 0;				            /*expiry time - prog2*/ 
	XPROGRAM_ID	progId1 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
    XPROGRAM_ID	progId2 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
    XSTATUS stat1, stat2 ;
      
    stat1 = XCATALOG_GetPropNumber (cat_handle,
		prog_handle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber (cat_handle,
		prog_handle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (progId1 == progId2) /*same program*/
        return 0;

	stat1 = XCATALOG_GetPropNumber(cat_handle, prog_handle1,
		E_XCATALOG_PROP_EXPIRATION_TIME, (XULONG *) &exp_time_1);
	stat2 = XCATALOG_GetPropNumber(cat_handle, prog_handle2,
		E_XCATALOG_PROP_EXPIRATION_TIME, (XULONG *) &exp_time_2);

	XDEBUG_ASSERT ((!stat1) && (!stat2));


	/* event1 has no expiry time, but event2 has expiry time -> event1 should appear later than event2 */
	if((exp_time_1 == XCATALOG_EXP_DATE_DEFAULT) && (exp_time_2 != XCATALOG_EXP_DATE_DEFAULT))
	{
        return 1;				
	}

    /* event2 has no expiry time, but event1 has expiry time */
	if((exp_time_2 == XCATALOG_EXP_DATE_DEFAULT) && (exp_time_1 != XCATALOG_EXP_DATE_DEFAULT))
	{
		return -1;				
	}

	if (exp_time_1< exp_time_2) 
	{
			return -1; 
	}
	else if (exp_time_1> exp_time_2)
	{
			return 1;
	}
	else
	{
		/* both  have equal expiry time (includes the case of: no expiry time (expiry time == zero)), 
		   sort based on event name, then by viewed, recorded, booked and then by event_start_time and by program_id */
		return APPFUNC_sortAlphabetically(cat_handle, prog_handle1,prog_handle2);
	}

}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortDownloadedFirst(XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2)
/*!<
  \Description: Sort so that failed PDL assets are at the end of the list and downloaded items are before the  
			 failed assets. Other entries are sorted by start time (broadcast) or booking time(PDL). 
			 Latest items appear first in the list. When times are equal logical channel IDs are considered. 
			 Higher LCN appears first. Implemented for the DBS PDL CR 317.
  \Parameters:
      \- cat_handle    : The catalog handle to use
      \- progHandle1 : program 1 handle to sort
      \- progHandle2 : program 2 handle to sort
  \Returns: -1, 0, or 1 if the first program is less than, equal, or greater than the second. 
  \*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_sortDownloadedFirst)
	XPROGRAM_ID	progId1 = XPROGRAM_ID_ILLEGAL;		/*program_1's id*/
    XPROGRAM_ID	progId2 = XPROGRAM_ID_ILLEGAL;		/*program_2's id*/
    XSTATUS stat1, stat2 ;
	XBOOL is_pdl_failed1 = XFALSE; 
	XBOOL is_pdl_failed2 = XFALSE; 
	XBOOL is_fully_downloaded1 = XFALSE; 
	XBOOL is_fully_downloaded2 = XFALSE; 
	XULONG download_stat1 = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	XULONG download_stat2 = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;      
	XUCHAR impexp_cont_stat1 = E_IMPEXP_CONT_STATE_LAST;
	XUCHAR impexp_cont_stat2 = E_IMPEXP_CONT_STATE_LAST;  
	
    stat1 = XCATALOG_GetPropNumber (cat_handle,
		progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber (cat_handle,
		progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (progId1 == progId2) /*same program*/
        return 0;

	stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, (XULONG *) &download_stat1);

	stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, (XULONG *) &download_stat2);

	XDEBUG_ASSERT ((!stat1) && (!stat2));

	/* find out whether asset 1 is downloaded or failed PDL */
	if(E_XDOWNLOAD_BOOKING_STATUS_ENDED == download_stat1)
	{
		stat1 = XCATALOG_GetPropU8(cat_handle, progHandle1, E_XCATALOG_PROP_IMPEXP_STATE_CONT, &impexp_cont_stat1);
		if(E_IMPEXP_CONT_STATE_IMPORT_COMPLETE == impexp_cont_stat1)
		{
			is_fully_downloaded1 = XTRUE;
		}
		else 
		{
			is_pdl_failed1 = XTRUE; 
		}
	}

	/* find out whether asset 2 is downloaded or failed PDL */
	if(E_XDOWNLOAD_BOOKING_STATUS_ENDED == download_stat2)
	{
		stat2 = XCATALOG_GetPropU8(cat_handle, progHandle2, E_XCATALOG_PROP_IMPEXP_STATE_CONT, &impexp_cont_stat2);
		if(E_IMPEXP_CONT_STATE_IMPORT_COMPLETE == impexp_cont_stat2)
		{
			is_fully_downloaded2 = XTRUE;
		}
		else 
		{
			is_pdl_failed2 = XTRUE; 
		}
	}
	XDEBUG_ASSERT ((!stat1) && (!stat2));

	/* both failed PDL compare by booking time - latest failed item should come first in the list*/	
	if ((XTRUE == is_pdl_failed1)&&(XTRUE == is_pdl_failed2))
	{
		return APPFUNC_sortTimeReverse(cat_handle, progHandle1, progHandle2);
	}

	/* 1 is failed, 2 is not downloaded - it means 1 > 2*/	
	if ((XTRUE == is_pdl_failed1)&&(XFALSE == is_pdl_failed2))
	{
		return 1;
	}

	/* 1 is not failed, 2 is failed means 1 < 2*/	
	if ((XFALSE == is_pdl_failed1)&&(XTRUE == is_pdl_failed2))
	{
		return -1;
	}

	/* both are fully downloaded - latest downloaded item should come first in the list */
	if ((XTRUE == is_fully_downloaded1)&&(XTRUE == is_fully_downloaded2))
	{
		return APPFUNC_sortTimeReverse(cat_handle, progHandle1, progHandle2);
	}

	/* 1 is downloaded, 2 is not a downloaded event which  means 1 > 2 
		Here, 2 could be either downloading PDL or broadcast item.
	 	The case of 1 is downloaded and 2 is failed is already taken care of previously.
	 */	
	
	if ((XTRUE == is_fully_downloaded1)&&(XFALSE == is_fully_downloaded2))
	{
		return 1;
	}

	/* 2 is downloaded, 1 is not a failed or downloaded event which means 1 < 2 
		(1 could be downloading or broadcast)*/	
	if ((XFALSE == is_fully_downloaded1)&&(XTRUE == is_fully_downloaded2))
	{
		return -1;
	}

	/* both are not in the downloaded or failed PDL group, therefore
	  * sort like E_XSORT_TIME_REVERSE for latest items first. This is the DBS PDL requirement*/	
	return APPFUNC_sortTimeReverse(cat_handle, progHandle1, progHandle2);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortTimeDownloadedByEndTime(XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2)
/*!<
  \Description: Like E_XSORT_TIME but uses end time for comparison of successfully downloaded 
			PDL items. Implemented for DBS PDL CR 316. 
  \Parameters:
      \- cat_handle    : The catalog handle to use
      \- progHandle1 : program 1 handle to sort
      \- progHandle2 : program 2 handle to sort
  \Returns: -1, 0, or 1 if the first program is less than, equal, or greater than the second. 
  \*---------------------------------------------------------------------------*/								  
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortTimeDownloadedByEndTime)
	
	XTIME	time1 = XTIME_NULL; 			/*start time*/
	XTIME	time2 = XTIME_NULL; 			/*start time*/
	XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
	XPROGRAM_ID progId2 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
	XSTATUS stat1, stat2 ;
	XUSHORT lg_id1, lg_id2 ;
	XCATALOG_PROP time_prop1 = XCATALOG_PROP_ILLEGAL; /* time property to sort with, for each program */
	XCATALOG_PROP time_prop2 = XCATALOG_PROP_ILLEGAL; /* time property to sort with, for each program */
	XBOOL isIPprog1,isIPprog2; /* IP program */
	XUCHAR content_stat1 = E_IMPEXP_CONT_STATE_LAST;
	XUCHAR content_stat2 = E_IMPEXP_CONT_STATE_LAST;
	
	stat1 = XCATALOG_GetPropNumber (cat_handle,
		progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
	stat2 = XCATALOG_GetPropNumber (cat_handle,
		progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);
	
	XDEBUG_ASSERT ((!stat1) && (!stat2));
		if (progId1 == progId2) /*same program*/
			return 0;
	
	/* For fully downloaded IP items, need to compare by end_time property, and for other PDL 
		assets use booking time property, and use start time for the rest */

	/* find sort prop_time for prog1 */
	stat1 = XCATALOG_GetPropBool(cat_handle,
		progHandle1, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIPprog1);
	
	if(isIPprog1 == XTRUE){
		stat1 = XCATALOG_GetPropU8(cat_handle, progHandle1, E_XCATALOG_PROP_IMPEXP_STATE_CONT, &content_stat1);
		if (E_IMPEXP_CONT_STATE_IMPORT_COMPLETE == content_stat1)
		{						
			time_prop1 = E_XCATALOG_PROP_END_TIME;				
		}
		else
		{
			time_prop1 = E_XCATALOG_PROP_BOOKING_TIME;				
		}	
	}
	else{
		time_prop1 = E_XCATALOG_PROP_START_TIME;
	}
	
	/* find sort prop_time for prog2 */		
	stat2 = XCATALOG_GetPropBool(cat_handle,
		progHandle2, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIPprog2);
	
	if(isIPprog2 == XTRUE){
		stat2 = XCATALOG_GetPropU8(cat_handle, progHandle2, E_XCATALOG_PROP_IMPEXP_STATE_CONT, &content_stat2);
		if (E_IMPEXP_CONT_STATE_IMPORT_COMPLETE == content_stat2)
		{						
			time_prop2 = E_XCATALOG_PROP_END_TIME;				
		}
		else
		{
			time_prop2 = E_XCATALOG_PROP_BOOKING_TIME;				
		}	
	}
	else{
		time_prop2 = E_XCATALOG_PROP_START_TIME;
	}

	XDEBUG_ASSERT ((!stat1) && (!stat2));	

	/*read the value of selected time properties*/
	stat1 = XCATALOG_GetPropNumber(cat_handle,
		progHandle1, time_prop1, &(time1.time));
	stat2 = XCATALOG_GetPropNumber(cat_handle,
		progHandle2, time_prop2, &(time2.time));
	
	XDEBUG_ASSERT ((!stat1) && (!stat2));

	/* return the right order if no equality. Latest item should come first in the list*/
	if (TDATE_Compare (time1, time2) != 0)
		return TDATE_Compare (time1, time2);
	
	/* times are equal -> compare logical_chnnel_id*/
	stat1 = XCATALOG_GetPropShort(cat_handle,
		progHandle1, E_XCATALOG_PROP_LOGICAL_CHANNEL, &lg_id1);
	stat2 = XCATALOG_GetPropShort(cat_handle,
		progHandle2, E_XCATALOG_PROP_LOGICAL_CHANNEL, &lg_id2);
	
	XDEBUG_ASSERT ((!stat1) && (!stat2));
	
	/* can't be that start time and logical id are equal 
	  * Events with higher logical channel should come first in the list*/
	if (lg_id2 < lg_id1) {
		return 1;
	}
	else if (lg_id2 > lg_id1) {
		return -1;
	}
	/* If we got here this means it's the same event with different entries,
	so we sort by program id, unless we get a different requirement. */
	if (progId1 < progId2) {
		return -1;
	}
	else if (progId1 > progId2) {
		return 1;
	}
	return 0;
}
PRVFUNC XLONG APPFUNC_sortTimeDownloadedByDescendingEndTime(XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2)
/*!<
  \Description: Like E_XSORT_TIME but uses end time for comparison of successfully downloaded 
			PDL items. Implemented for DBS PDL CR 316. 
  \Parameters:
      \- cat_handle    : The catalog handle to use
      \- progHandle1 : program 1 handle to sort
      \- progHandle2 : program 2 handle to sort
  \Returns: -1, 0, or 1 if the first program is less than, equal, or greater than the second. 
  \*---------------------------------------------------------------------------*/								  
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortTimeDownloadedByEndTime)
	
	XTIME	time1 = XTIME_NULL; 			/*start time*/
	XTIME	time2 = XTIME_NULL; 			/*start time*/
	XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
	XPROGRAM_ID progId2 = XPROGRAM_ID_ILLEGAL;		/*programs id's*/
	XSTATUS stat1, stat2 ;
	XUSHORT lg_id1, lg_id2 ;
	XCATALOG_PROP time_prop1 = XCATALOG_PROP_ILLEGAL; /* time property to sort with, for each program */
	XCATALOG_PROP time_prop2 = XCATALOG_PROP_ILLEGAL; /* time property to sort with, for each program */
	XBOOL isIPprog1,isIPprog2; /* IP program */
	XUCHAR content_stat1 = E_IMPEXP_CONT_STATE_LAST;
	XUCHAR content_stat2 = E_IMPEXP_CONT_STATE_LAST;
	
	stat1 = XCATALOG_GetPropNumber (cat_handle,
		progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
	stat2 = XCATALOG_GetPropNumber (cat_handle,
		progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);
	
	XDEBUG_ASSERT ((!stat1) && (!stat2));
		if (progId1 == progId2) /*same program*/
			return 0;
	
	/* For fully downloaded IP items, need to compare by end_time property, and for other PDL 
		assets use booking time property, and use start time for the rest */

	/* find sort prop_time for prog1 */
	stat1 = XCATALOG_GetPropBool(cat_handle,
		progHandle1, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIPprog1);
	
	if(isIPprog1 == XTRUE){
		stat1 = XCATALOG_GetPropU8(cat_handle, progHandle1, E_XCATALOG_PROP_IMPEXP_STATE_CONT, &content_stat1);
		if (E_IMPEXP_CONT_STATE_IMPORT_COMPLETE == content_stat1)
		{						
			time_prop1 = E_XCATALOG_PROP_END_TIME;				
		}
		else
		{
			time_prop1 = E_XCATALOG_PROP_BOOKING_TIME;				
		}	
	}
	else{
		time_prop1 = E_XCATALOG_PROP_START_TIME;
	}
	
	/* find sort prop_time for prog2 */		
	stat2 = XCATALOG_GetPropBool(cat_handle,
		progHandle2, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIPprog2);
	
	if(isIPprog2 == XTRUE){
		stat2 = XCATALOG_GetPropU8(cat_handle, progHandle2, E_XCATALOG_PROP_IMPEXP_STATE_CONT, &content_stat2);
		if (E_IMPEXP_CONT_STATE_IMPORT_COMPLETE == content_stat2)
		{						
			time_prop2 = E_XCATALOG_PROP_END_TIME;				
		}
		else
		{
			time_prop2 = E_XCATALOG_PROP_BOOKING_TIME;				
		}	
	}
	else{
		time_prop2 = E_XCATALOG_PROP_START_TIME;
	}

	XDEBUG_ASSERT ((!stat1) && (!stat2));	

	/*read the value of selected time properties*/
	stat1 = XCATALOG_GetPropNumber(cat_handle,
		progHandle1, time_prop1, &(time1.time));
	stat2 = XCATALOG_GetPropNumber(cat_handle,
		progHandle2, time_prop2, &(time2.time));
	
	XDEBUG_ASSERT ((!stat1) && (!stat2));

	/* return the right order if no equality. Latest item should come first in the list*/
	if (TDATE_Compare (time1, time2) != 0)
		return ( (-1) * TDATE_Compare (time1, time2));/*CQ1278856 puts the latest item on top of the list*/
	
	/* times are equal -> compare logical_chnnel_id*/
	stat1 = XCATALOG_GetPropShort(cat_handle,
		progHandle1, E_XCATALOG_PROP_LOGICAL_CHANNEL, &lg_id1);
	stat2 = XCATALOG_GetPropShort(cat_handle,
		progHandle2, E_XCATALOG_PROP_LOGICAL_CHANNEL, &lg_id2);
	
	XDEBUG_ASSERT ((!stat1) && (!stat2));
	
	/* can't be that start time and logical id are equal 
	  * Events with higher logical channel should come first in the list*/
	if (lg_id2 < lg_id1) {
		return 1;
	}
	else if (lg_id2 > lg_id1) {
		return -1;
	}
	/* If we got here this means it's the same event with different entries,
	so we sort by program id, unless we get a different requirement. */
	if (progId1 < progId2) {
		return -1;
	}
	else if (progId1 > progId2) {
		return 1;
	}
	return 0;
}

PRVFUNC XLONG APPFUNC_sortEventDurationAscending( XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortEventDurationAscending)
	
	 XTIME	 time1 = XTIME_NULL;			 /*start time*/
	 XTIME	 time2 = XTIME_NULL;			 /*start time*/
	 XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL; 	 /*programs id's*/
	 XPROGRAM_ID progId2 = XPROGRAM_ID_ILLEGAL; 	 /*programs id's*/
	 XSTATUS stat1, stat2 ;
	 XUSHORT lg_id1, lg_id2 ;
	 XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/

	 XULONG end_offset1 =0;
 	 XULONG end_offset2 =0;

	 XULONG start_offset1 =0;
 	 XULONG start_offset2 =0;

	 XULONG duration1 =0;
 	 XULONG duration2 =0;
	
	
	cat_lock_stat = XCATALOG_Lock (cat_handle);
	
	#if 0
    stat1 = XINFO_Read_Prop_Num (cat_handle,
		 progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
	stat2 = XINFO_Read_Prop_Num (cat_handle,
		 progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);
   #endif
	stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *)& progId1);
	stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *)& progId2);




	
	 XDEBUG_ASSERT ((!stat1) && (!stat2));
	
	 if (progId1 == progId2) /*same program*/
	 {
	  if (cat_lock_stat == X_OK)
		   cat_lock_stat = XCATALOG_Unlock (cat_handle);
		 return 0;
	 }


	 /*compare according to duration */	 
	 stat1 = XCATALOG_GetRealDuration(cat_handle,progHandle1,(XDURATION *) &(time1.time));
 	 stat2 = XCATALOG_GetRealDuration(cat_handle,progHandle2,(XDURATION *) &(time2.time));
	 XDEBUG_ASSERT ((!stat1) && (!stat2));	

     if(CATALOG_IsReviewBuffer(cat_handle,progHandle1))
     {

	 #if 0
     	stat1 = XINFO_Read_Prop_Num(cat_handle,
		progHandle1, E_XCATALOG_PROP_SCHEDULED_END_OFFSET, &end_offset1);
#endif
		
		stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1, E_XCATALOG_PROP_SCHEDULED_END_OFFSET, &end_offset1);
		if(stat1 == X_OK)
		{
  
    		
		stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, &start_offset1);
		 if(end_offset1!=XDURATION_MAX)
		 {
           duration1 = (end_offset1 - start_offset1);
		 }
		 else
		 { /* its current RB event */
		   duration1 = (time1.time - start_offset1); 
		 }
		}
     }
	 else /* Non - RB event*/
	 { 
	   duration1 =time1.time ;

	 }

     if(CATALOG_IsReviewBuffer(cat_handle,progHandle2))
     {

	
		stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2, E_XCATALOG_PROP_SCHEDULED_END_OFFSET, &end_offset2);
		if(stat2 == X_OK)
		{
   
		 stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, &start_offset2);

		 if(end_offset2!=XDURATION_MAX)
		 {
           duration2 = (end_offset2 - start_offset2);
		 }
		 else
		 {
		   duration2 = (time2.time - start_offset2); /* if End offfset is not set then itis a current RB event */
		 }
		}
     }
	 else /* Non - RB event*/
	 { 
	   duration2 = time2.time ;

	 }


     /* Compare the durations for the 2 events*/
	 if(duration1 > duration2)
	 {
	   return 1 ;
	 }
	 else
	 {
	   if(duration1 < duration2)	   
	   	{
	   	  return(-1);
	   	}
	   else
	   	{
    	 	 /* if both the durations are equal then move to next sort criteria */
	   	}
	 }
 


	/* Check for Start Time E_XCATALOG_PROP_START_TIME */
	stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1, E_XCATALOG_PROP_START_TIME, (XULONG *)&(time1.time));
	stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2, E_XCATALOG_PROP_START_TIME, (XULONG *)& (time2.time));
		
		#if 0
	stat1 = XINFO_Read_Prop_Num(cat_handle,
		progHandle1, E_XCATALOG_PROP_START_TIME, &(time1.time));
	stat2 = XINFO_Read_Prop_Num(cat_handle,
		progHandle2, E_XCATALOG_PROP_START_TIME, &(time2.time));
	


	#endif
	XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (TDATE_Compare (time1, time2) != 0)/* Compare Start Time*/
	{
	 if (cat_lock_stat == X_OK)
		   cat_lock_stat = XCATALOG_Unlock (cat_handle);
		 return TDATE_Compare (time1, time2);
	}
	
	 /* If Start Time is also equal next Check Logical Chanenl number*/
	 /*Start time is equal -> compare logical_chnnel_id*/
	
	stat1 = XCATALOG_GetPropShort(cat_handle, progHandle1, E_XCATALOG_PROP_LOGICAL_CHANNEL, &lg_id1);
	stat2 = XCATALOG_GetPropShort(cat_handle, progHandle2, E_XCATALOG_PROP_LOGICAL_CHANNEL, &lg_id2);

	
	 XDEBUG_ASSERT ((!stat1) && (!stat2));
	
	 /*unlock catalog*/
	 if (cat_lock_stat == X_OK)
	  cat_lock_stat = XCATALOG_Unlock (cat_handle);
	
	 /* can't be that start time and logical id are equal */
	 if (lg_id2 < lg_id1) {
		 return 1;
	 }
	 else if (lg_id2 > lg_id1) {
		 return -1;
	 }
	 /* If we got here this means it's the same event with different entries,
	 so we sort by program id, unless we get a different requirement. */
	 if (progId1 < progId2) {
		 return -1;
	 }
	 else if (progId1 > progId2) {
		 return 1;
	 }
	 return 0;


}

PRVFUNC XLONG APPFUNC_sortEventDurationDescending( XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2)
{
  return( (-1)*(APPFUNC_sortEventDurationAscending(cat_handle,progHandle1,progHandle2)));
}

PRVFUNC XLONG APPFUNC_sortChannelNameAlphabetically( XCATHANDLE cat_handle,
									  XPROGHANDLE progHandle1,
									  XPROGHANDLE progHandle2)
{
   
    XDEBUG_DEFINE_FUNC(APPFUNC_sortAlphabetically)

    XSTATUS	stat1, stat2;
    XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL, progId2 = XPROGRAM_ID_ILLEGAL;
    XUCHAR	name1[MW_MAX_EVENT_NAME + 1], name2[MW_MAX_EVENT_NAME + 1];	/* channel  names */
	/* in catalog XINFO_CHANNEL_NAME is allocated  MW_MAX_EVENT_NAME bytes */
	int subStringStartIndex1 = 0;
	int subStringStartIndex2 = 0;
	int subStringLen1 = 0;
	int subStringLen2 = 0;
    XBOOL	is_state_active1 = XFALSE, is_state_active2 = XFALSE; /* to indicate if we are in the specified state */
    int	compare = 0 /* the compare results */;
    int	i = 0;
#if 0
    X_EXT_FLAGS ext_flags1, ext_flags2;
#endif

    stat1 = XCATALOG_GetPropNumber(cat_handle,
		progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber(cat_handle,
		progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    if (progId1 == progId2) /*same program*/
        return 0;

#if 0
    /* check if any program is manual recording */

    stat1 = XCATALOG_GetPropNumber(cat_handle,
		progHandle1, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags1);
    stat2 = XCATALOG_GetPropNumber(cat_handle,
		progHandle2, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    if (EXT_FLAGS_IS_MANUAL_REC(ext_flags1)) {
        if (EXT_FLAGS_IS_MANUAL_REC(ext_flags2))	/* both are manual recording */
            return APPFUNC_sortTime(cat_handle, progHandle1, progHandle2);	/* compare time */
        else
            return 1;	/* only first is manual recording */
    }
    else if (EXT_FLAGS_IS_MANUAL_REC(ext_flags2))	/* only second is manual recording */
        return -1;

#endif
    /* check if name is initialized */

  /*  stat1 = XINFO_Is_Initialized(cat_handle, progHandle1, E_XCATALOG_PROP_CHANNEL_NAME,
		&is_state_active1);
    stat2 = XINFO_Is_Initialized(cat_handle, progHandle2, E_XCATALOG_PROP_CHANNEL_NAME,
		&is_state_active2);*/
    stat1 =  XCATALOG_IsPropInitialized(cat_handle, progHandle1, E_XCATALOG_PROP_CHANNEL_NAME,
              &is_state_active1);

    stat2 = XCATALOG_IsPropInitialized(cat_handle, progHandle2, E_XCATALOG_PROP_CHANNEL_NAME,
		&is_state_active2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    if (! is_state_active1) {
        if (! is_state_active2)	/* both are not initialized */
            return APPFUNC_sortTime(cat_handle, progHandle1, progHandle2);/* compare time */
        else
            return -1; /* only the first was not initialized */
    }
    else if (! is_state_active2)	/* only the second was not initialized */
        return 1;


    /* check name alphabeticall order */
    stat1 = XCATALOG_GetPropString (cat_handle,
		progHandle1, E_XCATALOG_PROP_CHANNEL_NAME, name1);
    stat2 = XCATALOG_GetPropString (cat_handle,
		progHandle2, E_XCATALOG_PROP_CHANNEL_NAME, name2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;
	if ((name1[0] != X_DVB_UNICODE_CONTROL_CHAR) &&
			(name2[0] != X_DVB_UNICODE_CONTROL_CHAR))
	{
		/* get the event name sub-string that we need to sort by */
		APPFUNC_GetDvbSortSubStringBoundaries(name1, sizeof(name1),
			&subStringStartIndex1, &subStringLen1);

		APPFUNC_GetDvbSortSubStringBoundaries(name2, sizeof(name2),
			&subStringStartIndex2, &subStringLen2);
		if ((subStringLen1 < 1) && (subStringLen2 >= 1)) /* check if the sub-string is empty */
			return -1;

		if ((subStringLen2 < 1) && (subStringLen1 >= 1)) /* check if the sub-string is empty */
			return 1;

		for (i = subStringStartIndex1 ; i< subStringStartIndex1 + subStringLen1 ; i++)
			if (islower(name1[i]))
				name1[i] = (XUCHAR)toupper(name1[i]); /* convert to uppercase */

		for (i = subStringStartIndex2 ; i< subStringStartIndex2 + subStringLen2 ; i++)
			if (islower(name2[i]))
				name2[i] = (XUCHAR)toupper(name2[i]); /* convert to uppercase */

    	/* put '\0' at the end of the sub-strings (for strcmp to work right) */
		name1[subStringStartIndex1 + subStringLen1] = '\0';
		name2[subStringStartIndex2 + subStringLen2] = '\0';
	
	} /* end if X_DVB_UNICODE_CONTROL_CHAR */

	if ((name1[0] != X_DVB_UNICODE_CONTROL_CHAR) && 					 
		(name2[0] != X_DVB_UNICODE_CONTROL_CHAR))
	{
    	compare = strcmp((char *) &(name1[subStringStartIndex1]), (char *) &(name2[subStringStartIndex2]));
	}
	else
	{
		compare = APPFUNC_sortKoreanAlphabetically(cat_handle, progHandle1, progHandle2);
	}

    if (compare < 0)
        return -1;
    if (compare > 0)
        return 1;

    /* compare == 0 - same name - sort by viewed, recorded, booked :*/
    /* check if any program was viewed */
    is_state_active1 = APPFUNC_filterViewed(cat_handle, progHandle1);
    is_state_active2 = APPFUNC_filterViewed(cat_handle, progHandle2);
    if (is_state_active1) {
        if (is_state_active2)	/* both are viewed */
            return APPFUNC_sortTime(cat_handle, progHandle1, progHandle2);/* compare time */
        else	/* only the first was viewed */
            return -1;
    }
    else if (is_state_active2) /* only the second was viewed */
        return 1;

    /* check if any program was recorded */
    is_state_active1 = APPFUNC_filterRecorded(cat_handle, progHandle1);
    is_state_active2 = APPFUNC_filterRecorded(cat_handle, progHandle2);
    if (is_state_active1) {
        if (is_state_active2)	/* both are recorded */
            return APPFUNC_sortTime(cat_handle, progHandle1, progHandle2);/* compare time */
        else	/* only the first was recorded */
            return -1;
    }
    else if (is_state_active2)	/* only the second was recorded */
        return 1;

    /* check if any program was booked */
    is_state_active1 = APPFUNC_filterBooked (cat_handle, progHandle1);
    is_state_active2 = APPFUNC_filterBooked(cat_handle, progHandle2);
    if (is_state_active1) {
        if (is_state_active2)	/* both are booked */
            return APPFUNC_sortTime(cat_handle, progHandle1, progHandle2);/* compare time */
        else	/* only the first was booked */
            return -1;
    }
    else if (is_state_active2)	/* only the second was booked */
        return 1;

    return 0;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterPushScreen (XCATHANDLE cat_handle,    /* NEW DB */
                                      XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in recorded programs (items that
				are on the disk) programs.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{		
	XDEBUG_DEFINE_FUNC(APPFUNC_filterPushScreen)

	XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
	XULONG planner_flags = 0;
    XBOOL	is_hidden = XFALSE , is_marked_deleted;	/*is program hidden*/
    XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIpvod = XFALSE;
	XBOOL is_marked_del = XFALSE;
#ifdef XTVSER_FEATURE_HDD_EXTENDER
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/* filter out IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if(isIpvod == XTRUE)
		return XFALSE;

	if(stat == X_OK){
		is_marked_del =  APPFUNC_filterMarkedForDeletionEvent(cat_handle,prog_handle);					 
		if(is_marked_del == XFALSE)
			return XFALSE;
	}
	
	stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
		E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,&is_marked_deleted);/*is program marked as deleted*/
	if(is_marked_deleted == XTRUE)
		return XFALSE;

    /*we don't check hidden programs*/
    stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
    if ((stat == X_OK) && (is_hidden == XTRUE)) {
        return XFALSE;
    }

    /*we don't check deleted programs*/
    if (stat == X_OK)
        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
    if ((stat == X_OK) && (is_deleted == XTRUE)) {
        return XFALSE;
    }

	/* we don't check history-only events */
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			return XFALSE;
		}
	}

	/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		    E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);
	if ((stat == X_OK) && ((planner_flags & F_XPLANNER_FLAGS_ON_DEMAND_PLANNER)==0))
		return XFALSE;

	/* check event status */
    XCATALOG_GetPropNumber (cat_handle, prog_handle,
		E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

    return (((event_status == E_XEVENT_STAT_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
              (event_status == E_XEVENT_STAT_RECORDING) ||
              (event_status==E_XEVENT_STAT_FAILED_RECORDING))  ? XTRUE:XFALSE);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterPush(XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in Recorded Push events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterPush)

	XSTATUS	stat = X_OK;
	XBOOL	is_hidden = XFALSE;				/*is program hidden*/
	XBOOL	is_deleted = XFALSE;				/*is program going to be deleted or not*/
	XBOOL	is_Temp = XFALSE;				/*is program temp */
	XBOOL	is_Disappear = XFALSE;				/*did program disappear */
	F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;
	XHISTORY_STATE	history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL is_marked_deleted;
	XBOOL isIpvod = XFALSE;
	XULONG planner_flags = 0;
	XBOOL is_marked_del = XFALSE;
#ifdef XTVSER_FEATURE_HDD_EXTENDER
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/* filter out IPVOD assets */ 
	if (stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		if((stat == X_OK) && (isIpvod == XTRUE))
		{	
					return XFALSE;
		}
	}

	 /*we don't check hidden programs*/
	 if (stat == X_OK)
	stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
	if ((stat == X_OK) && (is_hidden == XTRUE)) {
       	return XFALSE;
	 }

	 /*we don't check deleted programs*/
	 if (stat == X_OK)
        	stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
	if ((stat == X_OK) && (is_deleted == XTRUE)) {
        	return XFALSE;
    	}

	if(stat == X_OK){
		is_marked_del =  APPFUNC_filterMarkedForDeletionEvent(cat_handle,prog_handle);					 
		if(is_marked_del == XFALSE)
			return XFALSE;
	}
	
	/*is program marked as deleted*/
	stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
		E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,&is_marked_deleted);

	if (is_marked_deleted == XTRUE)
		{	
			return XFALSE;
		}

	stat = CATALOG_IsDisappearedItem (cat_handle, prog_handle, &is_Disappear); /*is program disappeared*/
	if (is_Disappear == XTRUE)
        return XFALSE;

	/* we don't check history-only events */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG*)&history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			return XFALSE;
		}
	}

	/* check that F_XPLANNER_FLAGS_PLANNER flag is on for ON_DEMAND_PLANNER*/
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);

	if ((stat != X_OK) || ((planner_flags & F_XPLANNER_FLAGS_ON_DEMAND_PLANNER)==0))
	{
		return XFALSE;
	}

	if (stat == X_OK)
       	stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_Temp);

	if ((stat == X_OK) && (is_Temp == XTRUE))
		return XFALSE;

   	if (stat == X_OK)
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *)&booking_type);

	if (stat != X_OK)
		return XFALSE;

	/*We want to show only events that are Push Event*/
	return (booking_type & F_XBOOKING_TYPE_PUSH) ? XTRUE : XFALSE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterViewedPush (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in Recorded viewed Push events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(APPFUNC_filterViewedPush)

	XBOOL	is_viewed = XFALSE;
	XSTATUS	stat = X_OK;
	XCHAR	event_ext_status = 0;
	XBOOL is_push = XFALSE; 
#ifdef XTVSER_FEATURE_HDD_EXTENDER
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/*checking for push event */
	is_push = APPFUNC_filterPush(cat_handle, prog_handle);

	/*checking if event is viewed or not */
	
    	stat = XCATALOG_GetPropI8 (cat_handle,
		prog_handle, E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, & event_ext_status);

	if (stat != X_OK)
    	{    		
	 	return XFALSE;
    	}

	if((EXT_STAT_IS_VIEWED(event_ext_status) == XTRUE) ||
	    (EXT_STAT_IS_CA_VIEWED(event_ext_status) == XTRUE))
	{
		is_viewed = XTRUE;
	}
	else
	{
		is_viewed = XFALSE; 
	}

	return (is_push && is_viewed);
	
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterNonViewedPush (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in push events that are not viewed .
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterNonViewedPush)

	XSTATUS	stat = X_OK;
	XBOOL is_viewed = XFALSE;    
	XBOOL is_push = XFALSE;
	XCHAR	event_ext_status = 0;
#ifdef XTVSER_FEATURE_HDD_EXTENDER
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
	 APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/* checking if the event is a push event */
	is_push = APPFUNC_filterPush(cat_handle, prog_handle);

	/*checking for non viewed*/
	stat = XCATALOG_GetPropI8 (cat_handle,
		prog_handle, E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, & event_ext_status);
	if (stat != X_OK)
    	{
    		 return XFALSE;
    	}
	if((EXT_STAT_IS_VIEWED(event_ext_status) == XTRUE) ||
	    (EXT_STAT_IS_CA_VIEWED(event_ext_status) == XTRUE))
	{
		is_viewed = XTRUE;
	}
	else 
	{
		is_viewed = XFALSE; 
	}

    return (is_push && (!is_viewed));
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecorded (XCATHANDLE cat_handle,    /* NEW DB */
                                      XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in recorded programs (items that
				are on the disk) programs.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterRecorded)

    XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
	XULONG planer_flags = 0;
    XBOOL	is_hidden = XFALSE , is_marked_deleted;	/*is program hidden*/
    XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIpvod = XFALSE;
	XBOOL is_marked_del = XFALSE;
#if 0
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/* filter out IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if(isIpvod == XTRUE)
		return XFALSE;

	stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
		E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,&is_marked_deleted);/*is program marked as deleted*/
	if(is_marked_deleted == XTRUE)
		return XFALSE;

    /*we don't check hidden programs*/
    stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
    if ((stat == X_OK) && (is_hidden == XTRUE)) {
        return XFALSE;
    }

    /*we don't check deleted programs*/
    if (stat == X_OK)
        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
    if ((stat == X_OK) && (is_deleted == XTRUE)) {
        return XFALSE;
    }
	if(stat == X_OK){
		is_marked_del =  APPFUNC_filterMarkedForDeletionEvent(cat_handle,prog_handle);					 
		if(is_marked_del == XFALSE)
			return XFALSE;
	}
	/* we don't check history-only events */
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			return XFALSE;
		}
	}

	/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		    E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);
	if ((stat == X_OK) && ((planer_flags & F_XPLANNER_FLAGS_PLANNER)==0))
		return XFALSE;

	/* check event status */
    XCATALOG_GetPropNumber (cat_handle, prog_handle,
		E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

    return (((event_status == E_XEVENT_STAT_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
              (event_status == E_XEVENT_STAT_RECORDING) ||
              (event_status==E_XEVENT_STAT_FAILED_RECORDING))  ? XTRUE:XFALSE);
}

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
/* FILTER to FILTER CSERRecorded/Recording events (PRIME TIME FILTER )*/
PRVFUNC XBOOL APPFUNC_filterCSERRecord (XCATHANDLE cat_handle,    /* NEW DB */
                                      XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in CSERRecorded/Recording programs (items that
				are on the disk) programs.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_filterCSERRecord)

    XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
    XULONG planer_flags = 0;
    XBOOL	is_hidden = XFALSE , is_marked_deleted;	/*is program hidden*/
    XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
    XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
    XBOOL isIpvod = XFALSE;
    XBOOL is_marked_del = XFALSE;
    F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;
   
#if 0
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

    XDEBUG_LOW_REPORT_0(0u, " Enter to  check CSER record events \n");


 	if (stat == X_OK)
	    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *)&booking_type);

       if (stat == X_OK)
       {
	   	if ((booking_type & F_XBOOKING_TYPE_CSER)==0) 
	   	{
	   	    XDEBUG_LOW_REPORT_0(0u," Not  F_XBOOKING_TYPE_CSER event \n");
		    return XFALSE;	
	   	}	
		else 
		{
		    XDEBUG_LOW_REPORT_0(0u," F_XBOOKING_TYPE_CSER event \n");
		}
       }

      if (stat == X_OK)
      {
          /* filter out IPVOD assets */
          stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
          if( (stat == X_OK) && (isIpvod == XTRUE))
          {
           	       XDEBUG_LOW_REPORT_0(0u, "E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET is IPVOD/TRUE \n");
           		return XFALSE;
          }	
      	}
	  
      if (stat == X_OK)	  
      {
           stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
       		E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,&is_marked_deleted);/*is program marked as deleted*/
           if((stat == X_OK) && (is_marked_deleted == XTRUE))
           {
       	   XDEBUG_LOW_REPORT_1(0u," E_XCATALOG_PROP_CONFLICT_MARKED_DELETED is_marked_deleted = %d \n",is_marked_deleted);
                 return XFALSE;
           }
      	}

      if (stat == X_OK)	  
      {
            /*we don't check hidden programs*/
            stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
            if ((stat == X_OK) && (is_hidden == XTRUE))
	     {
        	   XDEBUG_LOW_REPORT_0(0u, " prog Is Hidden \n");	
                 return XFALSE;
            }
      }
      /*we don't check deleted programs*/
      if (stat == X_OK)
      {
          stat = CATALOG_IsDeletedItem (cat_handle,
  			prog_handle, &is_deleted);
          if ((stat == X_OK) && (is_deleted == XTRUE)) 
         {
  	        XDEBUG_LOW_REPORT_0(0u,"Prog is deleted \n");	
               return XFALSE;
          }
      }		
      if(stat == X_OK)
      {
		is_marked_del =  APPFUNC_filterMarkedForDeletionEvent(cat_handle,prog_handle);					 
		if((stat == X_OK) && (is_marked_del == XFALSE))
		{
		       XDEBUG_LOW_REPORT_0(0u," Prog marked for Deletion\n");
			return XFALSE;
		}	
      }
      /* we don't check history-only events */
      if (stat == X_OK)
      {
           stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
       		E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);
       
           if ((stat == X_OK) &&
       		(history_state == E_XHISTORY_STATE_SAVED ||
       		history_state == E_XHISTORY_STATE_SAVING))
           {
       	  XDEBUG_LOW_REPORT_1(0u,"E_XCATALOG_PROP_HISTORY_STATE history_state =%d \n",history_state);
       	  return XFALSE;
           }
      }

  	/* check that F_XPLANNER_FLAGS_ON_DEMAND_PLANNER flag is on */
      if (stat == X_OK)
      {
               stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
      		    E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);
        	  if ((stat == X_OK) && ((planer_flags & F_XPLANNER_FLAGS_CSER)==0))
        	  {
        	       XDEBUG_LOW_REPORT_0(0u," F_XPLANNER_FLAGS_CSER failed \n");
        		return XFALSE;
        	  }
       }	
  	   
       if (stat == X_OK)
       {
             	/* check event status */
           stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
       		E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
       
          XDEBUG_LOW_REPORT_1(0u," E_XCATALOG_PROP_EVENT_STATUS event_status = %d \n",event_status);
          if ( stat ==  X_OK)
          {
               return (((event_status == E_XEVENT_STAT_RECORDED)    ||
                          (event_status == E_XEVENT_STAT_PARTIAL_RECORDED)    ||
                          (event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
                          (event_status == E_XEVENT_STAT_RECORDING) ||
                          (event_status==E_XEVENT_STAT_FAILED_RECORDING))  ? XTRUE:XFALSE);
           }		   
       }
       XDEBUG_LOW_REPORT_1(0u," APPFUNC_filterCSERRecord stat = %d \n",stat);	
       return stat;
}
#endif
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterNoForeground (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters out foreground and hidden programs.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_filterNoForeground)

	XSTATUS stat = X_OK;
    XBOOL isToBeFilteredOut = XFALSE;
    XCLIENT_ID catalog_client_ID = XCLIENT_ILLEGAL_ID;
    XCLIENT_ID temp_client_ID = XCLIENT_ILLEGAL_ID;
	XULONG planer_flags = 0;
	XBOOL isIpvod = XFALSE;
	XBOOL is_marked_del = XFALSE;
#ifdef XTVSER_FEATURE_HDD_EXTENDER
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/* filter out IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if(isIpvod == XTRUE)
		return XFALSE;
	
	if(stat == X_OK){
		is_marked_del =  APPFUNC_filterMarkedForDeletionEvent(cat_handle,prog_handle);					 
		if(is_marked_del == XFALSE)
			return XFALSE;
	}
	
    CATALOG_IsHiddenItem (cat_handle, prog_handle, &isToBeFilteredOut); /*is program hidden*/
    if (isToBeFilteredOut == XTRUE)
        return XFALSE;
	CATALOG_IsDisappearedItem (cat_handle, prog_handle, &isToBeFilteredOut); /*is program disappeared*/
    if (isToBeFilteredOut == XTRUE)
        return XFALSE;
	CATALOG_IsDeletedItem(cat_handle, prog_handle, &isToBeFilteredOut);
    if (isToBeFilteredOut == XTRUE)
        return XFALSE;
	CATALOG_IsLiveItem(cat_handle, prog_handle, &isToBeFilteredOut);
    if (isToBeFilteredOut == XTRUE)
        return XFALSE;
	XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_FOREGROUND, &isToBeFilteredOut);
    if (isToBeFilteredOut == XTRUE)
        return XFALSE;

	/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);
	if ((stat == X_OK) && ((planer_flags & F_XPLANNER_FLAGS_PLANNER)==0))
		return XFALSE;
	
	

	/* TODO : DANT If the event is BG Temp, Only One client can see it */
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP_CLIENT_ID, &temp_client_ID);
	if (stat!=X_OK)  {
    	return XTRUE;
	}

	if (temp_client_ID == XCLIENT_ILLEGAL_ID) {
		return XTRUE;
	}

	/* get client of the catalog */
    stat = XCATALOG_GetClient(cat_handle, &catalog_client_ID);
	if( stat != X_OK )
	{
		XDEBUG_ASSERT_ZERO( "Error get client ID" );
		return XTRUE;
	}

	if (temp_client_ID != catalog_client_ID) {
		return XFALSE;
	}

	return XTRUE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterNoOtherForeground (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters out foreground or RB recordings belonging to other clients.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_filterNoOtherForeground)

    XPVR_DEST_ID destID = XPVR_DEST_ID_ILLEGAL;
	XSTATUS stat = X_OK;
    XCLIENT_ID catalog_client_ID = XCLIENT_ILLEGAL_ID;
    XCLIENT_ID temp_client_ID = XCLIENT_ILLEGAL_ID;
    XCLIENT_ID destination_clients[XPVR_MAX_DESTINATIONS];
	XLOCATOR dest_locator;
	int num_clients = 0;
	int i = 0;
	XUCHAR rb_id = RB_ID_ILLEGAL;
	XPVR_RB_HANDLE xpvr_rb_handle = XPVR_RB_HANDLE_ILLEGAL;
	RB_HANDLE rb_handle = RB_HANDLE_ILLEGAL;
	XULONG planer_flags = 0;
	XBOOL isIpvod = XFALSE;
#ifdef XTVSER_FEATURE_HDD_EXTENDER
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/* filter out IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if(isIpvod == XTRUE)
		return XFALSE;

	/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);
	if ((stat == X_OK) && ((planer_flags & F_XPLANNER_FLAGS_PLANNER)==0))
		return XFALSE;
	
 	/* first check if program is FG or RB or temp */
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_FG_DEST_ID, &destID);
	if (stat!=X_OK)  {
    	return XTRUE;
	}

	if(destID == XPVR_DEST_ID_ANY)
		return XTRUE;

	stat = XCATALOG_GetPropU8(cat_handle, prog_handle, E_XCATALOG_PROP_RB_ID, &rb_id);
	if (stat!=X_OK)  {
    	return XTRUE;
	}

	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP_CLIENT_ID, &temp_client_ID);
	if (stat!=X_OK)  {
    	return XTRUE;
	}

	if ((destID == XPVR_DEST_ID_ILLEGAL) && (rb_id == RB_ID_ILLEGAL) && (temp_client_ID == XCLIENT_ILLEGAL_ID)) {
    	return XTRUE;
	}

	/* get client of the catalog */
    stat = XCATALOG_GetClient(cat_handle, &catalog_client_ID);
	if( stat != X_OK )
	{
		XDEBUG_ASSERT_ZERO( "Error get client ID" );
		return XTRUE;
	}

	/* check if this is a temp program of another client */
	if ((temp_client_ID != XCLIENT_ILLEGAL_ID) && (temp_client_ID != catalog_client_ID)) {
		return XFALSE;
	}

	/* if this is a FG recording get the destination locator */
	if (destID != XPVR_DEST_ID_ILLEGAL) {
		/* get clients of the FG destination */
    	stat = XCATALOG_ConvertDestIdToDestLocator(destID, &dest_locator);
		if (stat!=X_OK)  {
    		return XTRUE;
		}
	} else if (rb_id != RB_ID_ILLEGAL) {
	/* if this is a RB recording get the RB destination */
		stat = RB_GetPvrRbHandleByRbId(rb_id, &xpvr_rb_handle);

		if (stat == X_OK) {
			stat = RB_GetHandleByPvrRbHandle(xpvr_rb_handle, &rb_handle);
		}

		if (stat == X_OK) {
			stat = RB_GetDestination (rb_handle, &dest_locator);
		}

		if (stat!=X_OK)  {
    		return XTRUE;
		}

	} else { /* BG */
		/* show the BG */
		return XTRUE;
	}

    stat = XPVR_GetDestinationClients(&dest_locator, &num_clients, destination_clients);
	if (stat!=X_OK)  {
    	return XTRUE;
	}
	/* check whether the program is a FG recording belonging to the catalog client */
	for (i = 0; i< num_clients; i++) {
		if (destination_clients[i] == catalog_client_ID) {
			return XTRUE;
		}
	}

	return XFALSE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterHiddenNoOtherFG (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters out hidden programs and FG foreground of
 				other clients.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_filterHiddenNoOtherFG)

	XBOOL is_in_filter = XFALSE;
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	is_in_filter = APPFUNC_filterHide (cat_handle, prog_handle);
	if (is_in_filter == XTRUE) {

		
		is_in_filter = APPFUNC_filterNoOtherForeground (cat_handle, prog_handle);
	}
	return is_in_filter;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordedNoOtherFG (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters out non-recorded programs and FG foreground of
 				other clients.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordedNoOtherFG)

	XBOOL is_in_filter = XFALSE;
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	is_in_filter = APPFUNC_filterRecorded (cat_handle, prog_handle);
	if (is_in_filter == XTRUE) {

		is_in_filter = APPFUNC_filterNoOtherForeground (cat_handle, prog_handle);
	}
	return is_in_filter;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterViewedNoOtherFG (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters out non-viewed programs and FG foreground of
 				other clients.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_filterViewedNoOtherFG)

	XBOOL is_in_filter = XFALSE;
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	is_in_filter = APPFUNC_filterViewed (cat_handle, prog_handle);
	if (is_in_filter == XTRUE) {


		is_in_filter = APPFUNC_filterNoOtherForeground (cat_handle, prog_handle);
	}
	return is_in_filter;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterOnDemandBoxOffice(_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle)
{
/*!<
  \Description: Filters in events that have ALL of the following conditions:
      1. the F_XPLANNER_FLAGS_ON_DEMAND_PLANNER flag is on in E_XCATALOG_PROP_PLANNER_FLAGS property
	  2. event genre == movie (6)
	  3. event sub-genre == filter data (set by XCATALOG_SetFilterData function)
	  4. either IPPV or OPPV flags are on in E_XCATALOG_PROP_CA_FLAGS

  \Parameters:
      \- msg :
  \Returns:
\*----------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(APPFUNC_FilterOnDemandBoxOffice)

	XSTATUS	stat = X_OK;
    XULONG planer_flags = 0;
	XUCHAR prog_genre_subgenre = 0;
	XUCHAR ca_flags = 0;
	XULONG filterData = 0;
	XBOOL isIpvod = XFALSE;
	XBOOL is_marked_del = XFALSE;
#ifdef XTVSER_FEATURE_HDD_EXTENDER
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/* filter out IPVOD assets */

	if(stat == X_OK){
		is_marked_del =  APPFUNC_filterMarkedForDeletionEvent(cat_handle,prog_handle);					 
		if(is_marked_del == XFALSE)
			return XFALSE;
	}
	
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if(isIpvod == XTRUE)
		return XFALSE;

	/* check that F_XPLANNER_FLAGS_ON_DEMAND_PLANNER flag is on */
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_PLANNER_FLAGS, (XULONG*) &planer_flags);

	if ((stat != X_OK) || ((planer_flags & F_XPLANNER_FLAGS_ON_DEMAND_PLANNER)==0))
		return XFALSE;

	/* check that IPPV or OPPV flags are on in E_XCATALOG_PROP_CA_FLAGS */
    stat = XCATALOG_GetPropU8(cat_handle, prog_handle,
		E_XCATALOG_PROP_CA_FLAGS, &ca_flags);

#ifndef XTVSER_CONFIG_PROJECT_MOR
	if ((stat != X_OK) || ((ca_flags & (IPPV_FLAG | OPPV_FLAG)) == 0))
		return XFALSE;
#endif

	/* get the genre and the sub-genre of the event */
	/* note: the 3 MSB bits of E_XCATALOG_PROP_GENRE are the genre and the 5 LSB of it are the sub-genre */
    stat = XCATALOG_GetPropU8(cat_handle, prog_handle,
		E_XCATALOG_PROP_GENRE, &prog_genre_subgenre);

	/* check that genre == movies (genre is the 3 MSB bits of prog_genre_subgenre) */
#define EPG_GENRE_MOVIES 6 /* in the EPG files the movies genre is defined as 6 */

	if ((stat != X_OK) || ((prog_genre_subgenre>>5) != EPG_GENRE_MOVIES))
		return XFALSE;

	/* check that sub-genere == filterData (sub-genre is the 5 LSB bits of prog_genre_subgenre)*/
	stat = XCATALOG_GetFilterData(cat_handle, &filterData);

	if ((stat != X_OK) || ( filterData != 0 && (prog_genre_subgenre & 0x1f) != filterData))
		return XFALSE;

	return XTRUE;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterOnDemand(_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle)
{
/*!<
  \Description: Filters in events that have ALL of the following conditions:
      1. the F_XPLANNER_FLAGS_ON_DEMAND_PLANNER flag is on in E_XCATALOG_PROP_PLANNER_FLAGS property
	  2. event genre == filter data (set by XCATALOG_SetFilterData function)

  \Parameters:
      \- msg :
  \Returns:
\*----------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(APPFUNC_FilterOnDemand)

	XSTATUS	stat = X_OK;
    XULONG planer_flags = 0;
	XULONG filterData = 0;
	XUCHAR prog_genre_subgenre = 0;
	XBOOL is_to_del = XFALSE;
	XBOOL isIpvod = XFALSE;
#ifdef XTVSER_FEATURE_HDD_EXTENDER
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/* filter out IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
	if(isIpvod == XTRUE)
		return XFALSE;

	if (stat == X_OK) {
		stat = XCATALOG_GetPropBool(cat_handle,
			prog_handle, E_XCATALOG_PROP_IS_DELETED, &is_to_del);
	}

	if(is_to_del == XTRUE){

		return XFALSE;
	}
	/* check that F_XPLANNER_FLAGS_ON_DEMAND_PLANNER flag is on */
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_PLANNER_FLAGS, (XULONG*) &planer_flags);

	if ((stat != X_OK) || ((planer_flags & F_XPLANNER_FLAGS_ON_DEMAND_PLANNER)==0))
		return XFALSE;

	/* check that E_XCATALOG_PROP_GENRE == filterData */
    stat = XCATALOG_GetPropU8(cat_handle, prog_handle,
		E_XCATALOG_PROP_GENRE, &prog_genre_subgenre);

	if (stat != X_OK)
		return XFALSE;

	/* the 3 MSB bits of E_XCATALOG_PROP_GENRE are the genre and the 5 LSB of it are the sub-genre
	get the genre (the 3 MSB bits) */
    prog_genre_subgenre = prog_genre_subgenre>>5;
	
	stat = XCATALOG_GetFilterData(cat_handle, &filterData);

	if ((stat != X_OK) || ( filterData != 0 && prog_genre_subgenre != filterData))
		return XFALSE;

	return XTRUE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterToDoSems (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in booked for record programs (items that are not
				on the disk) or currently recording Items. Includes Disappeared items.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_filterToDoSems)

    XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
    XBOOL	is_hidden = XFALSE;				/*is program hidden*/
    XBOOL	is_deleted = XFALSE;				/*is program going to be deleted or not*/
	XBOOL	is_Temp = XFALSE;				/*is program temp */
	XBOOL	is_SWdownload = XFALSE;
	XBOOL	is_TunerHolder = XFALSE;
	F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;
	XHISTORY_STATE	history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL	isSaveReq = XFALSE;
	XBOOL	is_section_save_from_RB = XFALSE;
	XBOOL isIpvod = XFALSE;
#ifdef XTVSER_FEATURE_HDD_EXTENDER
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/* filter out IPVOD assets */
    if (stat == X_OK){
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
    }
    if ((stat == X_OK)&& (isIpvod == XTRUE)){
		return XFALSE;
    }

    if (stat == X_OK)
	stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
		E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD, &is_SWdownload);

    /*we don't check hidden programs*/
    if (stat == X_OK)
    stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
    if ((stat == X_OK) && (is_hidden == XTRUE) && (!is_SWdownload)) {
        return XFALSE;
    }

    /*we don't check deleted programs*/
    if (stat == X_OK)
        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
    if ((stat == X_OK) && (is_deleted == XTRUE)) {
        return XFALSE;
    }

    /* Note: This filter includes disappeared programs*/

	/* we don't check history-only events */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG*)&history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			return XFALSE;
		}
	}

	if ((stat == X_OK) && (is_TunerHolder == XTRUE)) {
        return XFALSE;
    }
    if (stat == X_OK)
        stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_Temp);

	if ((stat == X_OK) && (is_Temp == XTRUE))
	   return XFALSE;


   	if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *)&booking_type);


    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

	if (stat == X_OK)
	{
		stat = CATALOG_IsSaveRequestFromRBInternal(cat_handle, prog_handle,&isSaveReq);
		if ((stat == X_OK) && (isSaveReq == XFALSE))
		{
			stat = CATALOG_IsSavedOrSaveingItemFromRB (cat_handle, prog_handle,&isSaveReq);
			if ((stat == X_OK) && (isSaveReq == XTRUE))
				is_section_save_from_RB = XTRUE;
		}
		if ((stat == X_OK) && (is_section_save_from_RB))
			return XFALSE;
	}

	if (stat == X_OK)
	{
		XDEBUG_LOW_REPORT_2(0u,"prog_handle = %d,Booking type = %d",prog_handle,booking_type);
	}

	if (stat != X_OK)
		return XFALSE;

	/*DIT-065 We want to show only events that are not pushed*/
	if (booking_type & F_XBOOKING_TYPE_PUSH)
		return XFALSE;
	/*We want to show SWdownload future events*/
	if ((is_SWdownload == XTRUE) && (EVENT_IsPast(cat_handle, prog_handle)))
		return XFALSE;

  return ((event_status == E_XEVENT_STAT_RECORDING) ||
		(event_status == E_XEVENT_STAT_PARTIAL_RECORDING) || (event_status == E_XEVENT_STAT_RECORD) || (is_SWdownload)) ? XTRUE : XFALSE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterSeriesLink (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in booked Series Link events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_filterSeriesLink)

    XSTATUS	stat = X_OK;
    XBOOL	is_hidden = XFALSE;				/*is program hidden*/
    XBOOL	is_deleted = XFALSE;				/*is program going to be deleted or not*/
	XBOOL	is_Temp = XFALSE;				/*is program temp */
	XBOOL	is_Disappear = XFALSE;				/*did program disappear */
	F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;
	XHISTORY_STATE	history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL   is_Failed = XFALSE;
	XBOOL is_marked_del = XFALSE;
#if 0
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	if(stat == X_OK){
		is_marked_del =  APPFUNC_filterMarkedForDeletionEvent(cat_handle,prog_handle);					 
		if(is_marked_del == XFALSE)
			return XFALSE;
	}
	
    /*we don't check hidden programs*/
    if (stat == X_OK)
    stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
    if ((stat == X_OK) && (is_hidden == XTRUE)) {
        return XFALSE;
    }

    /*we don't check deleted programs*/
    if (stat == X_OK)
        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
    if ((stat == X_OK) && (is_deleted == XTRUE)) {
        return XFALSE;
    }

   stat = CATALOG_IsDisappearedItem (cat_handle, prog_handle, &is_Disappear); /*is program disappeared*/
 #ifndef XTVSER_CONFIG_DISPLAY_DISAPPEARED
    if ((stat == X_OK) && (is_Disappear == XTRUE)) {
        return XFALSE;
    }
#else
	/* in this case, we'll display disappeared series events that are failed */
    is_Failed = EVENT_IsFailed(cat_handle, prog_handle);
    if ((stat == X_OK) && (is_Disappear == XTRUE) && (is_Failed == XFALSE)){
	 	return XFALSE;
	 }
#endif /* ! XTVSER_CONFIG_DISPLAY_DISAPPEARED */

	/* we don't check history-only events */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG*)&history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			return XFALSE;
		}
	}

    if (stat == X_OK)
        stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_Temp);

	if ((stat == X_OK) && (is_Temp == XTRUE))
	   return XFALSE;


   	if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *)&booking_type);


	if (stat == X_OK)
	{
		XDEBUG_LOW_REPORT_2(0u,"prog_handle = %d,Booking type = %d",prog_handle,booking_type);
	}

	if (stat != X_OK)
		return XFALSE;

	/*We want to show only events that are Series link*/
  return (booking_type & F_XBOOKING_TYPE_SERIES) ? XTRUE : XFALSE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordedAllSeries (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in booked recorded and recording Series Link events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordedAllSeries)

    XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
    XBOOL	is_series = XFALSE;	
	XBOOL	is_recorded = XFALSE;

#if 0
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

    if (stat == X_OK)
		is_series = APPFUNC_filterSeriesLink (cat_handle, prog_handle);
    
	if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

	if (stat == X_OK) {
		if ((event_status == E_XEVENT_STAT_RECORDED)    ||
				(event_status == E_XEVENT_STAT_PARTIAL_RECORDED)    ||
				(event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
				(event_status == E_XEVENT_STAT_RECORDING) ||
				(event_status == E_XEVENT_STAT_FAILED_RECORDING))
					is_recorded = XTRUE;
	}


	if (stat == X_OK)
	{
		XDEBUG_LOW_REPORT_3(0u,"prog_handle = %d,is_recorded = %d,is_series = %d",prog_handle,is_recorded,is_series);
	}

	if (stat != X_OK)
		return XFALSE;

  return (is_series && is_recorded);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterViewedSeries (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in booked viewed Series Link events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_filterViewedSeries)
    XBOOL is_viewed = XFALSE;
    XBOOL is_series = XFALSE;
     APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

    is_viewed = APPFUNC_filterViewed(cat_handle, prog_handle);
	is_series = APPFUNC_filterSeriesLink(cat_handle, prog_handle);

    return (is_series && is_viewed);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordedNonViewedSeries (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in booked Series Link events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordedNonViewedSeries)

    XBOOL is_viewed = APPFUNC_filterViewed(cat_handle, prog_handle);
	XBOOL is_recorded_series = APPFUNC_filterRecordedAllSeries(cat_handle, prog_handle);
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

    return (is_recorded_series && (!is_viewed));
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterToDo (XCATHANDLE cat_handle,      /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in booked for record programs (items that are not
				on the disk) or currently recording Items. Does not include Disappeared items.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterToDo)
	XBOOL	is_Disappear = XFALSE;				/*is program disappeared */
	XSTATUS	stat = X_OK;
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	if (APPFUNC_filterToDoSems(cat_handle, prog_handle) == XFALSE)
		return XFALSE;

    stat = CATALOG_IsDisappearedItem (cat_handle, prog_handle, &is_Disappear);
    if ((stat == X_OK) && (is_Disappear == XTRUE)) {
        return XFALSE;
    }
	return XTRUE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterPlannerRecord ( XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters out reminders.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{ 
	XDEBUG_DEFINE_FUNC(APPFUNC_FilterPlannerRecord)

	XBOOL   result = XFALSE;
	XSTATUS	stat = X_OK;
  	XULONG planner_flags=0;
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);

	if ((stat == X_OK) && ((planner_flags & F_XPLANNER_FLAGS_PLANNER)==0))
		return XFALSE;

	result=APPFUNC_FilterRecord (cat_handle,prog_handle);

	return result;
}

/*---------------------------------------------------------------------------*/

PRVFUNC XBOOL APPFUNC_FilterBookedCurrRecording (XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in programs booked and curr recording
				filters out cancelled events
  \Author: Daniella Lebel 16.08.05
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_FilterBookedCurrRecording)

    XBOOL   result = XFALSE;
	XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
    XBOOL	is_hidden = XFALSE;	/*is program hidden*/
    XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	XBOOL	is_sfrb_on = XFALSE;
	XBOOL	is_rb = XFALSE;
	XBOOL	is_cancelled=XFALSE;
	E_INTERNAL_REC rec_stat = E_INTERNAL_REC_NONE;	/*record stat*/
	XBOOL isIpvod = XFALSE;
	XULONG planner_flags=0;	

#ifdef XTVSER_CONFIG_PROJECT_DBS
	F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;
#endif /* XTVSER_CONFIG_PROJECT_DBS */
#ifdef XTVSER_FEATURE_HDD_EXTENDER
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/*filter out programs that there planner flags value isn't  to be in planner*/
    if(stat == X_OK){
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);
    }
	if ((stat == X_OK) && ((planner_flags & F_XPLANNER_FLAGS_PLANNER)==0))
		return XFALSE;

	/* filter out IPVOD assets */
    if (stat == X_OK){
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
    }
    if ((stat == X_OK)&& (isIpvod == XTRUE)){
		return XFALSE;
    }

	// filter out canceled events
    if (stat == X_OK)
        stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
					E_XCATALOG_PROP_CANCELLED, &is_cancelled);

	if ((stat == X_OK) && (is_cancelled == XTRUE)) {
		return XFALSE;
	}

#ifdef XTVSER_CONFIG_PROJECT_DBS
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *) &booking_type);
	}

	/* Pushed events should be filtered out*/
	if ((stat == X_OK) && (booking_type & F_XBOOKING_TYPE_PUSH)) {
		return XFALSE;
	}
#endif /* XTVSER_CONFIG_PROJECT_DBS */

	
	// check if booked program
	result = APPFUNC_filterBooked(cat_handle, prog_handle);

	// if not booked 
	if (result == 0){
		
		// check if current recording program.. 

		/*we don't check hidden programs*/
		stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
		if ((stat == X_OK) && (is_hidden == XTRUE)) {
			return XFALSE;
		}

		/*we don't check deleted programs*/
		if (stat == X_OK)
			stat = CATALOG_IsDeletedItem (cat_handle,
				prog_handle, &is_deleted);
		if ((stat == X_OK) && (is_deleted == XTRUE)) {
			return XFALSE;
		}

		if (stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
						E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

			if (stat == X_OK)
			{
				result =(event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
						(event_status == E_XEVENT_STAT_RECORDING)  ||
						(event_status == E_XEVENT_STAT_REMINDED);
		
				// check the case of partialy recorded program which should resume recording
				// actualy this is booking , and should be checked in APPFUNC_filterBooked
				if (result == XFALSE  && 
					event_status == E_XEVENT_STAT_PARTIAL_RECORDED) {

					stat = XCATALOG_GetPropNumber (cat_handle,
							prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_stat);

					/*natarajan, cq 646871*/
					if (stat == X_OK)
						result = ((rec_stat == E_INTERNAL_REC_TO_RECORD) || (rec_stat == E_INTERNAL_REC_START_REQ));
				}
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
				else
				{
					XBOOL	is_rec_stop = XFALSE;
					
					stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_STOP_MANUAL_RECORDING_PT,&is_rec_stop);
					
					if ((stat == X_OK) && ((planner_flags & F_XPLANNER_FLAGS_CSER)!=0) && (is_rec_stop == XTRUE))
					{
						result = XFALSE;
					}
				}
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */
			}
		}

		// if we are not recording this event or this event is not reminded return 
		if (stat == X_OK && result == XFALSE) return XFALSE;

		if (stat == X_OK)
		{
				
			is_rb =	CATALOG_IsReviewBuffer (cat_handle, prog_handle);

		    stat = XCATALOG_GetPropBool (cat_handle,prog_handle,
						E_XCATALOG_PROP_SAVE_FROM_RB, &is_sfrb_on);

			// if recording of rb, and it is not sfrb, return
			if ((stat == X_OK) && (is_sfrb_on == XFALSE) && (is_rb == XTRUE)) 
			{
				return XFALSE;
			}
		}

	}
	XDEBUG_LOW_REPORT_2(0u,"prog_handle = %d, result = %d",prog_handle, result);

	return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterManualRecord (XCATHANDLE cat_handle,    /* NEW DB */
                                     XPROGHANDLE prog_handle)
/*!<
  \Description: Filter only manual record events
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_filterManualRecord)

    X_EXT_FLAGS ext_flags;
	XBOOL		is_hidden = XFALSE;				/*is program hidden*/
    XBOOL		is_deleted = XFALSE;				/*is program going to be deleted or not*/
	XBOOL		is_Temp = XFALSE;				/*is program temp */
	XBOOL		is_Disappear = XFALSE;				/*did program disappear */
	XHISTORY_STATE	history_state = E_XHISTORY_STATE_UNDEF;
    XSTATUS		stat = X_OK;
#if 0
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/*we don't check hidden programs*/
    if (stat == X_OK)
    stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
    if ((stat == X_OK) && (is_hidden == XTRUE)) {
        return XFALSE;
    }

    /*we don't check deleted programs*/
    if (stat == X_OK)
        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
    if ((stat == X_OK) && (is_deleted == XTRUE)) {
        return XFALSE;
    }

    CATALOG_IsDisappearedItem (cat_handle, prog_handle, &is_Disappear); /*is program disappeared*/
    if (is_Disappear == XTRUE)
        return XFALSE;

	/* we don't check history-only events */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *)&history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			return XFALSE;
		}
	}

    if (stat == X_OK)
        stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_Temp);

	if ((stat == X_OK) && (is_Temp == XTRUE))
	   return XFALSE;

    if (stat == X_OK)
        stat = XCATALOG_GetPropU8 (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, &ext_flags);

    if (stat == X_OK) {
		if (EXT_FLAGS_IS_MANUAL_REC(ext_flags) == XFALSE) {
            return XFALSE;
        }
    }

    return XTRUE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterIPPV(XCATHANDLE cat_handle,     /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: Filter only IPPV events
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(APPFUNC_filterIPPV)

	XBOOL	is_hidden = XFALSE;				/*is program hidden*/
    XBOOL	is_deleted = XFALSE;				/*is program going to be deleted or not*/
	XBOOL	is_Temp = XFALSE;				/*is program temp */
	XBOOL	is_Disappear = XFALSE;				/*did program disappear */
	XBOOL	is_ippv = 0;
	XHISTORY_STATE	history_state = E_XHISTORY_STATE_UNDEF;
    XSTATUS	stat = X_OK;
	XBOOL 	is_marked_del = XFALSE;
#ifdef XTVSER_FEATURE_HDD_EXTENDER
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	if(stat == X_OK){
		is_marked_del =  APPFUNC_filterMarkedForDeletionEvent(cat_handle,prog_handle);					 
		if(is_marked_del == XFALSE)
			return XFALSE;
	}
	
	/*we don't check hidden programs*/
    if (stat == X_OK)
    stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
    if ((stat == X_OK) && (is_hidden == XTRUE)) {
        return XFALSE;
    }

    /*we don't check deleted programs*/
    if (stat == X_OK)
        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
    if ((stat == X_OK) && (is_deleted == XTRUE)) {
        return XFALSE;
    }

    CATALOG_IsDisappearedItem (cat_handle, prog_handle, &is_Disappear); /*is program disappeared*/
    if (is_Disappear == XTRUE)
        return XFALSE;

	/* we don't check history-only events */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG*)&history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			return XFALSE;
		}
	}

    if (stat == X_OK)
        stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_Temp);

	if ((stat == X_OK) && (is_Temp == XTRUE))
	   return XFALSE;


	/* check that IPPV flag is on in E_XCATALOG_PROP_CA_FLAGS */
    stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
		E_XCATALOG_PROP_IPPV, &is_ippv);

	if ((stat != X_OK) || (is_ippv == XFALSE))
		return XFALSE;

	return XTRUE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterRemBook (XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle)
/*!<
  \Description: filter function filters in programs booked remotely
  \Author: 
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{


    XDEBUG_DEFINE_FUNC(APPFUNC_FilterRemBook)

    XSTATUS	stat = X_OK;
    XBOOL   result = XFALSE;
	XULONG  booking_type = F_XBOOKING_TYPE_UNDEF ;
	XBOOL	is_cancelled=XFALSE;
	XBOOL	is_hidden = XFALSE;				    /*is program hidden*/
    XBOOL	is_deleted = XFALSE;				/*is program going to be deleted or not*/
    XBOOL	is_Disappear = XFALSE;				/*is program disappeared */
	XBOOL	is_Temp = XFALSE;		
	XBOOL   is_Failed = XFALSE;
	XBOOL 	is_marked_del = XFALSE;
#if 0
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	// filter out canceled events
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_CANCELLED, &is_cancelled );

	if ((stat == X_OK) && (is_cancelled == XTRUE)) {
		return XFALSE;
	}

	if(stat == X_OK){
		is_marked_del =  APPFUNC_filterMarkedForDeletionEvent(cat_handle,prog_handle);					 
		if(is_marked_del == XFALSE)
			return XFALSE;
	}

    /*we don't check hidden programs*/
    stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
    if ((stat == X_OK) && (is_hidden == XTRUE)) {
        return XFALSE;
    }

    /*we don't check deleted programs*/
    if (stat == X_OK)
        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
    if ((stat == X_OK) && (is_deleted == XTRUE)) {
        return XFALSE;
    }

    /*we don't check disappeared programs*/
    if (stat == X_OK)
        stat = CATALOG_IsDisappearedItem (cat_handle,
			prog_handle, &is_Disappear);
    
#ifndef XTVSER_CONFIG_DISPLAY_DISAPPEARED
    if ((stat == X_OK) && (is_Disappear == XTRUE)) {
        return XFALSE;
    }
#else
	/* in this case, we'll display disappeared series events that are failed */
    is_Failed = EVENT_IsFailed(cat_handle, prog_handle);
    if ((stat == X_OK) && (is_Disappear == XTRUE) && (is_Failed == XFALSE)) {
		return XFALSE;
	}
#endif


    if (stat == X_OK)
        stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_Temp);

	if ((stat == X_OK) && (is_Temp == XTRUE))
	   return XFALSE;

	/* get booking type */
	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,	E_XCATALOG_PROP_BOOKING_TYPE, &booking_type);

	if( stat == X_OK)
	{
		if((booking_type & F_XBOOKING_TYPE_REMBOOK) == F_XBOOKING_TYPE_REMBOOK) {
			result = XTRUE;
		}
	}

	return result;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterAllByQuota (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in only events that have content on the disk and
	belong to a specific quota
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_filterAllByQuota)

    XBOOL is_hidden = XFALSE;					    /*is program hidden*/
    XBOOL is_disappeared = XTRUE;
    XBOOL is_deleted = XFALSE;                      /*is program going to be deleted or not*/
    XBOOL is_to_del = XFALSE;					    /*is program to be deleted (recording,playing)*/
    XBOOL is_conf = XTRUE;					        /*is conflict exist-return value*/
    XSTATUS stat = X_OK;						    /*function status*/
	XQUOTA_ID filter_by_quota_id = XQUOTA_ID_ILLEGAL;
	XQUOTA_ID quota_id = XQUOTA_ID_ILLEGAL;
	XBOOL	  isQuotaExist = XTRUE;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL is_sfrb = XFALSE;
#ifdef XTVSER_FEATURE_HDD_EXTENDER
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/* first check whether events is in the same quota */
	/*Get the Quota that we want to filter in*/
	if(stat == X_OK)
	{
        stat = XCATALOG_GetFilterData(cat_handle, (XULONG *) &filter_by_quota_id);
	}
	
    /*check if the quota that we got is a valid quota*/
	if (stat == X_OK)
	{
		stat = XQUOTA_IsPresent(filter_by_quota_id, &isQuotaExist);
	}

	if ((stat == X_OK) && (!isQuotaExist))
	{
		return XFALSE;
	}

	/*get the event quota*/
	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_DISK_QUOTA_ID, &quota_id);
	}

	/*compare the event quota and the filter quota*/
	if ((stat == X_OK) && (filter_by_quota_id != quota_id))
	{
		return XFALSE;
	}

    /*deleted programs are not conflicting*/
    /*we don't need to now since we immediately delete*/
    if (stat == X_OK)
        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
    if ((stat == X_OK) && (is_deleted == XTRUE) && (is_conf == XTRUE))
	{
        is_conf = XFALSE;
    }
    /*in future phase we need to include live pause program*/
    /*if program is hidden ignore it*/
    if (stat == X_OK)
        stat = CATALOG_IsHiddenItem (cat_handle, prog_handle,
			&is_hidden);
    if ((stat == X_OK) && (is_hidden == XTRUE))
	{
        is_conf = XFALSE;
    }
    /*disappeared programs are not conflicting (even if we allow future
		estimates when calculating disk conflict. */
    if (stat == X_OK)
        stat = CATALOG_IsDisappearedItem (cat_handle,
		prog_handle, &is_disappeared);

    if ((stat == X_OK) && (is_disappeared == XTRUE))
	{
        is_conf = XFALSE;
    }
    
    /*if program is going to be deleted filter it out*/
    if (stat == X_OK)
	{
        stat = CATALOG_IsToBeDeletedItem (cat_handle,
			prog_handle, &is_to_del);
        if ((stat == X_OK) && (is_to_del == XTRUE) && (is_conf == XTRUE))
		{
            is_conf = XFALSE;
        }
    }

	/* we don't check history-only events */
	if (stat == X_OK && is_conf == XTRUE)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, 
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *)&history_state);

		if ((stat == X_OK) && 
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING)) 
		{
			is_conf = XFALSE;
		}
	}

     /*only recorded/recording events are conflicting*/
    if ((stat == X_OK) && (is_conf == XTRUE))
	{	
        if (CATALOG_IsReviewBuffer(cat_handle, prog_handle) == XTRUE)
		{
			stat = CATALOG_IsSavedOrSaveingItemFromRB(cat_handle, prog_handle, &is_sfrb);

			if(!is_sfrb)
			{
	            is_conf = XFALSE;
			}
        }
    }

    /*if event is failed, it isn't conflicting suppose to be deleted by now*/
    if ((stat == X_OK) && (is_conf == XTRUE))
	{
        if (EVENT_IsFailed(cat_handle, prog_handle) == XTRUE)
		{
            is_conf = XFALSE;
        }
    }

	return is_conf;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterDownloadedRegularEvents (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in PDL events that are ready to play and not marked by the EPG 
  			as a help video / trailer / marketing video.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterDownloadedRegularEvents)
    XSTATUS stat = X_OK;						    /*function status*/		
	XBOOL is_trailer = XFALSE;
	XBOOL is_marketing_video = XFALSE;
	XBOOL is_help_video = XFALSE;
	XBOOL in_filter = XFALSE;
#if 0
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/* filter out events that are not PDL events and not ready to play yet. */	

	in_filter = APPFUNC_filterDownloaded(cat_handle, prog_handle);

	/* return XFALSE if not a PDL event or a PDL event that is not yet ready to be played back */
	if(in_filter == XFALSE)
	{
		return XFALSE;	
	}
	
	/* filter out events that are marked as trailers  */
	stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_TRAILER, &is_trailer);

	if((stat == X_OK)&&(is_trailer == XTRUE))
	{
		return XFALSE;
	}	
	
	/* filter out marketing vidoes */
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_MARKETING_VIDEO, &is_marketing_video);
	}
	if((stat == X_OK)&&(is_marketing_video == XTRUE))
	{
		return XFALSE;
	}
		
	/* filter out help videos */

	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_HELP_VIDEO, &is_help_video);
	}
	if((stat == X_OK)&&(is_help_video == XTRUE))
	{
		return XFALSE;
	}

	/* if control reaches here, it is a regular PDL event, not a trailer / marketing / help video */

	if(stat == X_OK)
	{
		return XTRUE;
	}

	/* if some error happened, return XFALSE*/	
	return XFALSE;	
}


#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
/*---------------------------------------------------------------------------*/

PRVFUNC XBOOL APPFUNC_filterCaInCompatibleEvents (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle)
{
/*!<
  \Description: Added for the DVR Lite project. 
  			Filter function used to  return a catalog containing events that are not playable
  			with the present STB / usb key combination.
			This makes a call to xca (xpsched), to check the compatibility of each event.
   \Parameters:
   	      \- cat_handle :
      		\- prog_handle :
 	 \Returns:
  		\- XTRUE  : Event is not playable ( it is INcompatible event)
  		\- XFALSE :  Event is playable (Is compatible event, and hence not present in the filter) 		
\*---------------------------------------------------------------------------*/

	
	XDEBUG_DEFINE_FUNC(APPFUNC_filterCaInCompatibleEvents)

	XUCHAR  key_buf[E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH]; /* buffer into which the CA compatibility key is read from xinfo db */
	XUSHORT key_len = E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH; 
	XDATA key_buf_data;
	XSTATUS stat = X_OK;
	XUCHAR out_desc[E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH];
    XULONG out_desc_len = E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH;
	XBOOL is_incompatible = XFALSE;
	XBOOL is_deleted = XFALSE; 
	XBOOL is_temp = XFALSE;
	XBOOL is_ipvod  =XFALSE;
	XBOOL is_hidden  =XFALSE;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XEVENT_STATUS	event_status;

#ifdef XTVSER_FEATURE_HDD_EXTENDER
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/*  deleted items, temporary items are not considered for the playability check, 
	  *  as they can not come in the in compatible events list.
	  */

	/* filter out deleted items */
    stat = CATALOG_IsDeletedItem (cat_handle, prog_handle, &is_deleted);
    if ((stat == X_OK) && (is_deleted == XTRUE)) {
    	return XFALSE;
    }
    
     /* filter out temporary items */
    if (stat == X_OK){
        stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_temp);
        if ((stat == X_OK) && (is_temp == XTRUE)) {
            return XFALSE;
        }
    }

	/* check whether it is normal recording event or a IP asset*/
	if(stat == X_OK) {
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&is_ipvod);
	}

	if ((stat == X_OK) && (is_ipvod == XFALSE))
	{	
		/* this is a normal recording event (not IP). So,    
		  * if it is a booked for record or  hidden item or a history only item, then we do not 
		  * include it in the list of in-compatible events.
		  */

		/*filter out hidden progs*/
		stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
    	if ((stat == X_OK) && (is_hidden == XTRUE)) {
        	return XFALSE;
	   	}
		
		/* we don't check history-only events */
		if (stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
				E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);
		
			if ((stat == X_OK) &&
				(history_state == E_XHISTORY_STATE_SAVED ||
				history_state == E_XHISTORY_STATE_SAVING))
			{
				return XFALSE;
			}
		}
	
		/* check event status */
		if (stat == X_OK) {
    		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
		}
    	if ((stat == X_OK)&&(event_status == E_XEVENT_STAT_RECORD))
    	{
    		/* not being included in the incompatible events list as it is yet to be recorded*/
			return XFALSE; 
       	}
		
	}
	
	/* from here we check the playability code by calling the xca function */

	if(stat == X_OK) {
		/* read the compatibility key from the xinfo DB */	
		key_buf_data.length = key_len;
		key_buf_data.data = key_buf;
		stat = XCATALOG_GetPropData(cat_handle,prog_handle, E_XCATALOG_PROP_CA_COMPATIBILTY_KEY, &key_buf_data);
	}

	if ((stat != X_OK)||(key_buf_data.data == XNULL)||(key_buf_data.length == 0))
	{
		/* the compatibility key was not properly read from the xinfo DB, 
		therefore assume that the event is not compatible */
		is_incompatible = XTRUE ;
		XDEBUG_WARNING_1(0u," error while reading the compatibility key from xinfo DB. Assuming event is not compatible. stat = %d", stat);	
	}

	if ((stat == X_OK) && (is_incompatible == XFALSE))
	{
		stat = XCA_CheckPlayabilityCode( key_buf, out_desc,( XUSHORT *) &out_desc_len);
	
		/* the second byte of the out_desc is the result of the validation (see n3t060.h) */
		if ((stat == X_OK) && (out_desc[2] == E_XCA_IS_COMPATIBLE)) 
		{	
			is_incompatible = XFALSE;
			/* is_INcompatible = XFALSE, meaning event is compatible and not included in the filter.*/
		}

		else
		{
			/* if we come here, it means that: 
				 1. Event is not compatible as per the verifier API
			 			OR
			 	2. The call to the verifire API failed
				So we assume that the event is incompatible. 
			*/
			is_incompatible = XTRUE; 
		}
	}

	XDEBUG_HIGH_REPORT_6(0u, "out_desc_len = %d tag(out_desc[0]) = %d len (out_desc[1])= %d" 
		"validation result(out_desc[2])= %d stat = %d ca_api_stat = %d is_incompatible = %d", out_desc_len, out_desc[0], out_desc[1], out_desc[2], stat, is_incompatible);
	
	return is_incompatible;
}

#else 
/* this is the implementation for all projects other than DVR Lite */
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterCaInCompatibleEvents (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle)
{
	/* no events are in-compatible */
	return XFALSE;
}

#endif /*XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY */

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordedDownloaded (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in Recorded programs and PDL events that are completely downloaded as 
  				well as failed PDL events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordedDownloaded)

    XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
	XULONG planer_flags = 0;
    XBOOL	is_hidden = XFALSE , is_marked_deleted;	/*is program hidden*/
    XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIpvod = XFALSE;
	XULONG	download_stat = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	XBOOL is_failed = XFALSE ;
	XBOOL	is_in_filter = XTRUE;
	XBOOL   marked_deleted;
    XBOOL 	is_marked_del = XFALSE;
#if 0
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
		
	 APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);	
	/* check for  IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);

	if(isIpvod == XTRUE && stat == X_OK)
	{
		/* here we want to filter in only completely downloaded and failed PDL assets */

		/* filter out deleted items */
	    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, &marked_deleted);
		is_in_filter = (marked_deleted == XTRUE) ? XFALSE : XTRUE;

		if (is_in_filter == XTRUE && stat == X_OK)
		{	/* filter out events that are not 'Download' events */
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &download_stat);
			is_in_filter = (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL) ? XFALSE : XTRUE;
		}

		if ( (is_in_filter == XTRUE) && (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ENDED) && (stat == X_OK ))
		{
			/* completely downloaded events should come in the filter - failed event are returned in the filter from here only*/
			return XTRUE;
		}

		if(is_in_filter == XTRUE && stat == X_OK)				
		{
			/* check for failed PDL item */
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FAILED, &is_failed);
		}
			
		if (is_failed == XTRUE && stat == X_OK )
		{
			/* failed items are in the filter */
			return XTRUE;
		}

		/* not fully downloaded  and not failed, so excluded */
		return XFALSE;	
		
	}

	/* if not IP Vod item, check for recorded item 'as usual'   */
	if(isIpvod == XFALSE && stat == X_OK)	
	{
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
			E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,&is_marked_deleted);/*is program marked as deleted*/
		if(is_marked_deleted == XTRUE)
			return XFALSE;

	    /*we don't check hidden programs*/
    	stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
	    if ((stat == X_OK) && (is_hidden == XTRUE)) {
    	    return XFALSE;
	    }

    	/*we don't check deleted programs*/
	    if (stat == X_OK)
    	    stat = CATALOG_IsDeletedItem (cat_handle,
				prog_handle, &is_deleted);
	    if ((stat == X_OK) && (is_deleted == XTRUE)) {
    	    return XFALSE;
    	}	

		/* we don't check history-only events */
		if (stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
				E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

			if ((stat == X_OK) &&
				(history_state == E_XHISTORY_STATE_SAVED ||
				history_state == E_XHISTORY_STATE_SAVING))
			{
				return XFALSE;
			}
		}

		/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
    	if (stat == X_OK)
        	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		    	E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);
		if ((stat == X_OK) && ((planer_flags & F_XPLANNER_FLAGS_PLANNER)==0))
			return XFALSE;

        if(stat == X_OK){
            is_marked_del =  APPFUNC_filterMarkedForDeletionEvent(cat_handle,prog_handle);
            if(is_marked_del == XFALSE)
                return XFALSE;
        }

		/* check event status */
    	XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

	    return (((event_status == E_XEVENT_STAT_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
              (event_status == E_XEVENT_STAT_RECORDING) ||
              (event_status==E_XEVENT_STAT_FAILED_RECORDING))  ? XTRUE:XFALSE);
	}
	/*for some reason, stat != X_OK, so return false */
	return XFALSE;
}

/*----------------------------------------------------------------------------------- */
PRVFUNC XBOOL APPFUNC_filterNotHiddenTemp (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle)


{

    XDEBUG_DEFINE_FUNC(APPFUNC_filterNotHiddenTemp)

    
    XSTATUS stat = X_OK;
    
    XBOOL   is_hidden = XFALSE; /*is program hidden*/
    XBOOL   is_deleted = XFALSE; /*is program going to be deleted or not*/
    XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
    XBOOL   is_temp = XFALSE;               /*is program temp */
    XBOOL is_to_del = XFALSE;                   /*is program to be deleted (recording,playing)*/
    XBOOL info_available = XTRUE;   
    F_XBOOKING_TYPE bookingType = F_XBOOKING_TYPE_UNDEF;
    XBOOL is_marked_del = XFALSE;
    /*
    3.  Downloaded PDL events
    4.  Queued PDL events
    8.     Failed PDL
    5.  Downloaded xPush events
    1.  Completed recordings. 
    2.  Booked recordings
    6.  Failed recordings
    7.  Partial recordings
    
    */


    /* Dont want hidden items*/
#if 0
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif
    
     APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

        if (stat == X_OK)
            {
                    stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
                    if ((stat == X_OK) && (is_hidden == XTRUE)) 
                            {
                                return XFALSE;
                            }
            }
    
        
        if (stat == X_OK) 
            {
                stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_temp);
                if ((stat == X_OK) && (is_temp == XTRUE) ) 
                        {
                            return XFALSE;
                        }
            }
                    /* we don't check history-only events */
        if(stat == X_OK)
            {
                is_marked_del =  APPFUNC_filterMarkedForDeletionEvent(cat_handle,prog_handle);                   
                    if(is_marked_del == XFALSE)
                        return XFALSE;
            }

        /* Added to hide the partially updated improper data */
        if (stat == X_OK)
            {
                stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_BOOKING_TYPE,(XULONG *)&bookingType);
                
                if ((stat == X_OK) && ((bookingType & F_XBOOKING_TYPE_SERIES) != 0))
                    {
                        stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, &info_available);
                
                        if ((stat == X_OK) && (info_available == XFALSE)) 
                            {
                                return XFALSE;
                            }
                    }
            }
        
        if (stat == X_OK )
            {
                    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

                    if ((stat == X_OK) &&
                                            (history_state == E_XHISTORY_STATE_SAVED ||
                                            history_state == E_XHISTORY_STATE_SAVING))
                            {
                                return XFALSE;
                            }
            }

        if(stat == X_OK)
            return XTRUE;
        else
            return XFALSE;
    
}
/*------------------------------------------------------------------------------------------------------------ */

PRVFUNC XBOOL APPFUNC_filterRecordedDownloadedNonFailed(XCATHANDLE cat_handle,     
/*!<
  \Description: Filter function filters in Recorded programs and PDL events that are completely downloaded .Does not 
  				include failed PDL events.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/										XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordedDownloadedNonFailed)

    XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
	XULONG planer_flags = 0;
    XBOOL	is_hidden = XFALSE , is_marked_deleted;	/*is program hidden*/
    XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIpvod = XFALSE;
	XULONG	download_stat = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	XBOOL is_failed = XFALSE ;
	XBOOL	is_in_filter = XTRUE;
	XBOOL   marked_deleted;
		
#if 0
    XBOOL isAvailable = XTRUE;
    stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
    if(!isAvailable)
       return XFALSE;
#endif
   APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);		
	/* check for  IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);

	if(isIpvod == XTRUE && stat == X_OK)
	{
		/* here we want to filter in only completely downloaded and non-failed PDL assets */

		/* filter out deleted items */
	    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, &marked_deleted);
		is_in_filter = (marked_deleted == XTRUE) ? XFALSE : XTRUE;

		if (is_in_filter == XTRUE && stat == X_OK)
		{	/* filter out events that are not 'Download' events */
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &download_stat);
			is_in_filter = (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL) ? XFALSE : XTRUE;
		}

		if ( (is_in_filter == XTRUE) && (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ENDED) && (stat == X_OK ))
		{
			/* completely downloaded events should come in the filter  */
 
			/* check for failed PDL item */
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FAILED, &is_failed);
		 	if (stat == X_OK)
		 	{
		 		return((is_failed == XTRUE)?XFALSE:XTRUE);

			}
		
		}
		/* not fully downloaded .so excluded*/
		return XFALSE;	
		
	}


	/* if not IP Vod item, check for recorded item 'as usual'   */
	if(isIpvod == XFALSE && stat == X_OK)	
	{
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
			E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,&is_marked_deleted);/*is program marked as deleted*/
		if(is_marked_deleted == XTRUE)
			return XFALSE;

	    /*we don't check hidden programs*/
    	stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
	    if ((stat == X_OK) && (is_hidden == XTRUE)) {
    	    return XFALSE;
	    }

    	/*we don't check deleted programs*/
	    if (stat == X_OK)
    	    stat = CATALOG_IsDeletedItem (cat_handle,
				prog_handle, &is_deleted);
	    if ((stat == X_OK) && (is_deleted == XTRUE)) {
    	    return XFALSE;
    	}	

		/* we don't check history-only events */
		if (stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
				E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

			if ((stat == X_OK) &&
				(history_state == E_XHISTORY_STATE_SAVED ||
				history_state == E_XHISTORY_STATE_SAVING))
			{
				return XFALSE;
			}
		}

		/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
    	if (stat == X_OK)
        	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		    	E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);
		if ((stat == X_OK) && ((planer_flags & F_XPLANNER_FLAGS_PLANNER)==0))
			return XFALSE;

		/* check event status */
    	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

		if ((stat == X_OK)&& ((event_status == E_XEVENT_STAT_RECORDED) ||
              				(event_status == E_XEVENT_STAT_PARTIAL_RECORDED))){
              return XTRUE;

		}

	}
	return XFALSE;


}




/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordedAndDownloadedViewed (XCATHANDLE cat_handle,     
										XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in recorded and downloaded events that are marked as viewed.
			This is like the E_XFILTER_VIEWED filter but viewed PDL assets are included. Downloading events 
			that are viewed are not included. Implemented for the DBS PDL CR 316.				
  \Parameters:
	  \- cat_handle :
	  \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat;
	XBOOL is_in_filter = XFALSE;
    XCHAR	event_ext_status = 0;
	APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);
	is_in_filter = APPFUNC_filterRecordedDownloaded(cat_handle, prog_handle);	

	/* if recorded or downloaded then check if it is viewed */
	if (XTRUE == is_in_filter)
	{
		stat = XCATALOG_GetPropI8 (cat_handle, prog_handle, 
			E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, & event_ext_status);

		if (stat != X_OK)
        	return XFALSE;

		if((EXT_STAT_IS_VIEWED(event_ext_status) == XTRUE) ||
			(EXT_STAT_IS_CA_VIEWED(event_ext_status) == XTRUE)){
			is_in_filter = XTRUE;
		}
		else {
			is_in_filter = XFALSE;
		}
		
	}
    return is_in_filter;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordedDownloadedDownloadingNonFailedandViewed (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle)

{

	XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordedDownloadedDownloadingNonFailedandViewed)

    XSTATUS	stat = X_OK;
    XBOOL   isViewed = XFALSE;	

     APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);
    if( APPFUNC_filterRecordedDownloadedDownloadingandNonFailed(cat_handle,prog_handle) == XTRUE)
    {
    	 stat = XCATALOG_GetPropBool( cat_handle,prog_handle, 
		 						E_XCATALOG_PROP_VIEWED,&isViewed);
	  if( isViewed==XFALSE ||stat!=X_OK)
	  {
		return XFALSE;
	  }
	  
    }
	return(isViewed); 
}
/*.....................................................................................................................................*/


PRVFUNC XBOOL APPFUNC_filterRecordInExternalHardDisk(XCATHANDLE cat_handle,
                                                 XPROGHANDLE prog_handle)
/*!<
  \Description: Filter function filters in Records present only in External hard disk
  \Parameters
  \- cat_handle :
  \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordInExternalHardDisk)

    XSTATUS stat = X_OK;
    XBOOL in_external_hard_disk = XFALSE;
    XBOOL content_available = XFALSE;
    XCATALOG_CONTENT_MOVE_STATE content_move_state = E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

    stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&content_available);
    if((stat == X_OK) && (content_available) )
        {
                stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_MOVE_STATE,(XULONG *)&content_move_state);
                if((stat == X_OK) && (content_move_state == E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE)){
                    in_external_hard_disk = XTRUE;
                 }       
       }
    return in_external_hard_disk;


}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordedDownloadedDownloadingandNonFailed (XCATHANDLE cat_handle,
                                  XPROGHANDLE prog_handle)
                                   
/*!<
  \Description: Filter function filters in Recorded programs and PDL events that are playable
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordedDownloadedDownloadingandNonFailed)

    XEVENT_STATUS	event_status;
    XSTATUS	stat = X_OK;
	XULONG planer_flags = 0;
    XBOOL	is_hidden = XFALSE , is_marked_deleted;	/*is program hidden*/
    XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIpvod = XFALSE;
	XULONG	download_stat = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	XBOOL is_failed = XFALSE ;
	XBOOL	is_in_filter = XTRUE;
	XBOOL   marked_deleted;
	XULONG	cont_stat = E_XCONTENT_STATUS_ILLEGAL;

#if 0
    XBOOL isAvailable = XTRUE;
    stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
    if(!isAvailable)
       return XFALSE;
#endif
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/* check for  IPVOD assets */
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);

	if(isIpvod == XTRUE && stat == X_OK)
	{
		/* here we want to filter in only completely downloaded and failed PDL assets */

		/* filter out deleted items */
	    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, &marked_deleted);
		is_in_filter = (marked_deleted == XTRUE) ? XFALSE : XTRUE;

		if (is_in_filter == XTRUE && stat == X_OK)
		{	/* filter out events that are not 'Download' events */
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &download_stat);
			is_in_filter = (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL) ? XFALSE : XTRUE;
		}

		if(is_in_filter == XTRUE && stat == X_OK)
		{
			/* check for failed PDL item */
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FAILED, &is_failed);
			if (is_failed == XTRUE || stat != X_OK )
			{
				/* failed items are NOT in the filter */
				return XFALSE;
			}
			if ( (is_in_filter == XTRUE) && (download_stat != E_XDOWNLOAD_BOOKING_STATUS_ENDED) )
			{	/* filter in only events that have some content */
					stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, &cont_stat);
					if(stat==X_OK)
					{
						is_in_filter = ( (cont_stat == E_XCONTENT_STATUS_ALL)		||
									 (cont_stat == E_XCONTENT_STATUS_PARTIAL)	||
									 (cont_stat == E_XCONTENT_STATUS_CORRUPTED)) ? XTRUE : XFALSE;
					}
					else
					{
					  return  XFALSE;
					}
			}
			return( is_in_filter);
			
		}

		/* not fully downloaded  and not failed, so excluded */
		return XFALSE;

	}

	/* if not IP Vod item, check for recorded item 'as usual'   */
	if(isIpvod == XFALSE && stat == X_OK)
	{
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
			E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,&is_marked_deleted);/*is program marked as deleted*/
		if(is_marked_deleted == XTRUE)
			return XFALSE;

	    /*we don't check hidden programs*/
    	stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
	    if ((stat == X_OK) && (is_hidden == XTRUE)) {
    	    return XFALSE;
	    }

    	/*we don't check deleted programs*/
	    if (stat == X_OK)
    	    stat = CATALOG_IsDeletedItem (cat_handle,
				prog_handle, &is_deleted);
	    if ((stat == X_OK) && (is_deleted == XTRUE)) {
    	    return XFALSE;
    	}

		/* we don't check history-only events */
		if (stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
				E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

			if ((stat == X_OK) &&
				(history_state == E_XHISTORY_STATE_SAVED ||
				history_state == E_XHISTORY_STATE_SAVING))
			{
				return XFALSE;
			}
		}

		/* check that F_XPLANNER_FLAGS_PLANNER flag is on */
    	if (stat == X_OK)
        	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		    	E_XCATALOG_PROP_PLANNER_FLAGS, &planer_flags);
		if ((stat == X_OK) && ((planer_flags & F_XPLANNER_FLAGS_PLANNER)==0))
			return XFALSE;

		/* check event status */
    	XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

	    return (((event_status == E_XEVENT_STAT_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDED)    ||
              (event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
              (event_status == E_XEVENT_STAT_RECORDING) ||
              (event_status==E_XEVENT_STAT_FAILED_RECORDING))  ? XTRUE:XFALSE);
	}
	/*for some reason, stat != X_OK, so return false */
	return XFALSE;
}

#ifdef XTVSER_FEATURE_XTAG

PRVFUNC XBOOL APPFUNC_filterTagid(XCATHANDLE cat_handle,XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterTagid)
	XSTATUS stat = X_OK;
	XUSHORT tag_handle;
	XULONG tag_handle_ul;
	XI64 bitval;
	XBOOL is_hidden = XFALSE;
	XBOOL is_deleted = XFALSE;
	XBOOL	is_disappeared = XFALSE;
	XBOOL is_to_del = XFALSE;
	XBOOL is_sfrb = XFALSE;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XI64 temp;
	XLONG	bitval_high,temp_high;
	XULONG  bitval_low,temp_low;
	 APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);
	if(stat == X_OK)
	{
        stat = XCATALOG_GetFilterData(cat_handle, &tag_handle_ul);
	}
	
    if(stat == X_OK && ((tag_handle = (XUSHORT) tag_handle_ul) == XTAG_TAG_HANDLE_ILLEGAL)){
		return XFALSE;
	}
	
	if(stat == X_OK){
		stat = XCATALOG_GetPropXI64(cat_handle,prog_handle,E_XCATALOG_PROP_TAG_INFO,&bitval);
	}
	if(stat == X_OK){
		XI64GetLong(&bitval,&bitval_high,&bitval_low);
		if((bitval_high==0) && (bitval_low==0))
			return XFALSE;
	}
	
	if(stat == X_OK){
		XI64SetLong(&temp, 0, 1);
		XI64ShiftL(&temp,&temp,tag_handle);
		XI64GetLong(&temp,&temp_high,&temp_low);
		bitval_high &= temp_high;
		bitval_low  &= temp_low;
		if((bitval_high==0) && (bitval_low==0))
			return XFALSE;
	}
	if (stat == X_OK)
        stat = CATALOG_IsHiddenItem (cat_handle, prog_handle,
			&is_hidden);
    if ((stat == X_OK) && (is_hidden == XTRUE))
	{
         return XFALSE;
    }
	if (stat == X_OK)
        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
    if ((stat == X_OK) && (is_deleted == XTRUE))
	{
        return XFALSE;
    }
	
	if (stat == X_OK)
		   stat = CATALOG_IsDisappearedItem (cat_handle,
		   prog_handle, &is_disappeared);
	
	if ((stat == X_OK) && (is_disappeared == XTRUE))
	   {
		   return XFALSE;
	   }
	   
	   /*if program is going to be deleted filter it out*/

	if (stat == X_OK)
	   {
		   stat = CATALOG_IsToBeDeletedItem (cat_handle,
			   prog_handle, &is_to_del);
		   if ((stat == X_OK) && (is_to_del == XTRUE))
		   {
			   return XFALSE;
		   }
	   }
	
	   /* we don't check history-only events */
	if (stat == X_OK)
	   {
		   stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, 
			   E_XCATALOG_PROP_HISTORY_STATE, (XULONG *)&history_state);
	
		   if ((stat == X_OK) && 
			   (history_state == E_XHISTORY_STATE_SAVED ||
			   history_state == E_XHISTORY_STATE_SAVING)) 
		   {
			    return XFALSE;
		   }
	   }
	
		/*only recorded/recording events are conflicting*/
	   if (stat == X_OK)
	   {   
		   if (CATALOG_IsReviewBuffer(cat_handle, prog_handle) == XTRUE)
		   {
			   stat = CATALOG_IsSavedOrSaveingItemFromRB(cat_handle, prog_handle, &is_sfrb);
	
			   if(!is_sfrb)
			   {
				   return XFALSE;
			   }
		   }
	   }
	   return XTRUE;
}

PRVFUNC XBOOL APPFUNC_filterAutotagEvents(XCATHANDLE cat_handle,XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterAutotagEvents)
	XSTATUS stat = X_OK;
	XBOOL is_hidden = XFALSE;
	XBOOL is_deleted = XFALSE;
	XBOOL	is_disappeared = XFALSE;
	XBOOL is_to_del = XFALSE;
	XBOOL is_sfrb = XFALSE;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	F_AUTOTAG_STAGE autotag_stage = AUTOTAG_CHECK_NOT_INITIATED;
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	if(stat == X_OK)
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_AUTO_TAG_STATUS,(XULONG *)&autotag_stage);
	if((stat == X_OK)&&((autotag_stage== AUTOTAG_CHECK_NOT_INITIATED)||(autotag_stage== AUTOTAG_CHECK_COMPLETED)))
		return XFALSE;
	
	if (stat == X_OK)
        stat = CATALOG_IsHiddenItem (cat_handle, prog_handle,
			&is_hidden);
    if ((stat == X_OK) && (is_hidden == XTRUE))
	{
         return XFALSE;
    }
	
	if (stat == X_OK)
        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
    if ((stat == X_OK) && (is_deleted == XTRUE))
	{
        return XFALSE;
    }

	if (stat == X_OK)
		   stat = CATALOG_IsDisappearedItem (cat_handle,
		   prog_handle, &is_disappeared);
	
	if ((stat == X_OK) && (is_disappeared == XTRUE))
	   {
		   return XFALSE;
	   }
	   
	   /*if program is going to be deleted filter it out*/

	if (stat == X_OK)
	   {
		   stat = CATALOG_IsToBeDeletedItem (cat_handle,
			   prog_handle, &is_to_del);
		   if ((stat == X_OK) && (is_to_del == XTRUE))
		   {
			   return XFALSE;
		   }
	   }
	
	   /* we don't check history-only events */
	if (stat == X_OK)
	   {
		   stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, 
			   E_XCATALOG_PROP_HISTORY_STATE, (XULONG *)&history_state);
	
		   if ((stat == X_OK) && 
			   (history_state == E_XHISTORY_STATE_SAVED ||
			   history_state == E_XHISTORY_STATE_SAVING)) 
		   {
			    return XFALSE;
		   }
	   }
	
		/*only recorded/recording events are conflicting*/
	   if (stat == X_OK)
	   {   
		   if (CATALOG_IsReviewBuffer(cat_handle, prog_handle) == XTRUE)
		   {
			   stat = CATALOG_IsSavedOrSaveingItemFromRB(cat_handle, prog_handle, &is_sfrb);
	
			   if(!is_sfrb)
			   {
				   return XFALSE;
			   }
		   }
	   }
	   return XTRUE;
}
#endif

/*---------------------------------------------------------------------------*/

PRVFUNC XBOOL APPFUNC_filterRecordingAndRecordStarting (XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
/*!<
  \Description: filter function Filter in all Events currently recording and scheduler triggered to start but not yet recording.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordingAndRecordStarting)

    XBOOL   result = XFALSE;
    XSTATUS	stat = X_OK;
    XBOOL	is_hidden = XFALSE;	/*is program hidden*/
    XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	XBOOL	is_sfrb_on = XFALSE;
	XBOOL	is_rb = XFALSE;
	XBOOL	is_cancelled=XFALSE;
	E_INTERNAL_REC rec_stat = E_INTERNAL_REC_NONE;	/*record stat*/
	XBOOL isIpvod = XFALSE;
	XULONG planner_flags=0;	

#ifdef XTVSER_CONFIG_PROJECT_DBS
	F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;
#endif /* XTVSER_CONFIG_PROJECT_DBS */
#ifdef XTVSER_FEATURE_HDD_EXTENDER
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif

	APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/*filter out programs that there planner flags value isn't  to be in planner*/
    if(stat == X_OK){
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);
    }
	if ((stat == X_OK) && ((planner_flags & F_XPLANNER_FLAGS_PLANNER)==0))
		return XFALSE;

	/* filter out IPVOD assets */
    if (stat == X_OK){
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
    }
    if ((stat == X_OK)&& (isIpvod == XTRUE)){
		return XFALSE;
    }

	// filter out canceled events
    if (stat == X_OK)
        stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
					E_XCATALOG_PROP_CANCELLED, &is_cancelled);

	if ((stat == X_OK) && (is_cancelled == XTRUE)) {
		return XFALSE;
	}

#ifdef XTVSER_CONFIG_PROJECT_DBS
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *) &booking_type);
	}
	
	/* Pushed events should be filtered out*/
	if ((stat == X_OK) && (booking_type & F_XBOOKING_TYPE_PUSH)) {
		return XFALSE;
	}
#endif /* XTVSER_CONFIG_PROJECT_DBS */


	/*we don't check hidden programs*/
	stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
	if ((stat == X_OK) && (is_hidden == XTRUE)) {
		return XFALSE;
	}

	/*we don't check deleted programs*/
	if (stat == X_OK)
		stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
	if ((stat == X_OK) && (is_deleted == XTRUE)) {
		return XFALSE;
	}

	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_stat);

		if (stat == X_OK)
			result = ((rec_stat == E_INTERNAL_REC_START_REQ) || (rec_stat == E_INTERNAL_REC_RECORDING));
	}

	if (stat == X_OK && result == XFALSE) return XFALSE;

	if (stat == X_OK)
	{
			
		is_rb =	CATALOG_IsReviewBuffer (cat_handle, prog_handle);

	    stat = XCATALOG_GetPropBool (cat_handle,prog_handle,
					E_XCATALOG_PROP_SAVE_FROM_RB, &is_sfrb_on);

		// if recording of rb, and it is not sfrb, return
		if ((stat == X_OK) && (is_sfrb_on == XFALSE) && (is_rb == XTRUE)) 
		{
			return XFALSE;
		}
	}

	XDEBUG_LOW_REPORT_2(0u,"prog_handle = %d, result = %d",prog_handle, result);

	return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordingOrRecordStartingToBeStarted (XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
/*!<
  \Description: filter function Filter in all Events currently recording and scheduler triggered to start but not yet recording.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordingOrRecordStartingToBeStarted)

    XBOOL   IsInRecordingState = XFALSE;
    XSTATUS	stat = X_OK;
    XBOOL	is_hidden = XFALSE;	/*is program hidden*/
    XBOOL	is_deleted = XFALSE; /*is program going to be deleted or not*/
	XBOOL	is_sfrb_on = XFALSE;
	XBOOL	is_rb = XFALSE;
	XBOOL	is_cancelled=XFALSE;
	E_INTERNAL_REC rec_stat = E_INTERNAL_REC_NONE;	/*record stat*/
	XBOOL isIpvod = XFALSE;
	XULONG planner_flags=0;	
	XTIME TriggerTime = XTIME_NULL;
	XTIME current_time = XTIME_NULL;
	XPROGRAM_ID	prog_id= XPROGRAM_ID_ILLEGAL;
#ifdef XTVSER_CONFIG_PROJECT_DBS
	F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;
#endif /* XTVSER_CONFIG_PROJECT_DBS */
#ifdef XTVSER_FEATURE_HDD_EXTENDER
     XBOOL isAvailable = XTRUE;
     stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
     if(!isAvailable)
       return XFALSE;
#endif

	APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

	/*filter out programs that there planner flags value isn't  to be in planner*/
    if(stat == X_OK){
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);
    }
	if ((stat == X_OK) && ((planner_flags & F_XPLANNER_FLAGS_PLANNER)==0))
		return XFALSE;

	/* filter out IPVOD assets */
    if (stat == X_OK){
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
    }
    if ((stat == X_OK)&& (isIpvod == XTRUE)){
		return XFALSE;
    }

	// filter out canceled events
    if (stat == X_OK)
        stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
					E_XCATALOG_PROP_CANCELLED, &is_cancelled);

	if ((stat == X_OK) && (is_cancelled == XTRUE)) {
		return XFALSE;
	}

#ifdef XTVSER_CONFIG_PROJECT_DBS
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *) &booking_type);
	}
	
	/* Pushed events should be filtered out*/
	if ((stat == X_OK) && (booking_type & F_XBOOKING_TYPE_PUSH)) {
		return XFALSE;
	}
#endif /* XTVSER_CONFIG_PROJECT_DBS */


	/*we don't check hidden programs*/
	stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
	if ((stat == X_OK) && (is_hidden == XTRUE)) {
		return XFALSE;
	}

	/*we don't check deleted programs*/
	if (stat == X_OK)
		stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
	if ((stat == X_OK) && (is_deleted == XTRUE)) {
		return XFALSE;
	}

	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_stat);
	}

	if (stat == X_OK)
	{
		if((rec_stat == E_INTERNAL_REC_START_REQ) || (rec_stat == E_INTERNAL_REC_RECORDING))
		{
			IsInRecordingState = XTRUE;		
		}
		else if(rec_stat == E_INTERNAL_REC_TO_RECORD)
		{
			if(EVENT_IsCurrent(cat_handle, prog_handle))
			{
				IsInRecordingState = XTRUE;	
			}
		}
	}		

	if (stat == X_OK && IsInRecordingState == XFALSE) 
		return XFALSE;

	if (stat == X_OK)
	{
			
		is_rb =	CATALOG_IsReviewBuffer (cat_handle, prog_handle);

	    stat = XCATALOG_GetPropBool (cat_handle,prog_handle,
					E_XCATALOG_PROP_SAVE_FROM_RB, &is_sfrb_on);

		// if recording of rb, and it is not sfrb, return
		if ((stat == X_OK) && (is_sfrb_on == XFALSE) && (is_rb == XTRUE)) 
		{
			return XFALSE;
		}
	}

	XDEBUG_LOW_REPORT_2(0u,"prog_handle = %d, IsInRecordingState = %d",prog_handle, IsInRecordingState);

	return IsInRecordingState;
}


PRVFUNC XLONG APPFUNC_sortVisibilityWindow (XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2)
/*!<
  \Description: sort order:
      sort by E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME (latest is first earliest is last), then by
	  E_XCATALOG_PROP_RECORD_TIME (latest is first earliest is last), then by prog_id (smaller id first)

  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(APPFUNC_sortVisibilityWindow)

	XSTATUS stat = X_OK;
	XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL;
	XPROGRAM_ID progId2 = XPROGRAM_ID_ILLEGAL;
	XTIME recordTime1 = XTIME_NULL;
	XTIME recordTime2 = XTIME_NULL;
	XTIME plannerVisibilityTime1 = XTIME_NULL;
	XTIME plannerVisibilityTime2 = XTIME_NULL;
	int plannerVisibilityTimeCompResult = 0;
	int recordTimeCompResult = 0; 

	/* compare by E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME value */
	stat = XCATALOG_GetPropNumber(cat_handle, progHandle1,
		E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(plannerVisibilityTime1.time));
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK) return 0;

	stat = XCATALOG_GetPropNumber(cat_handle, progHandle2,
		E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(plannerVisibilityTime2.time));
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK) return 0;

	plannerVisibilityTimeCompResult = TDATE_Compare(plannerVisibilityTime1, plannerVisibilityTime2);

	if (plannerVisibilityTimeCompResult != 0)
		return ((-1) * plannerVisibilityTimeCompResult);

	/* compare by E_XCATALOG_PROP_RECORD_TIME value */
	stat = XCATALOG_GetPropNumber(cat_handle, progHandle1,
		E_XCATALOG_PROP_RECORD_TIME, &(recordTime1.time));
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK) return 0;

	stat = XCATALOG_GetPropNumber(cat_handle, progHandle2,
		E_XCATALOG_PROP_RECORD_TIME, &(recordTime2.time));
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK) return 0;

	recordTimeCompResult = TDATE_Compare(recordTime1, recordTime2);

	if (recordTimeCompResult != 0)
		return ((-1) * recordTimeCompResult);

	/* compare by prog_id */
	stat = XCATALOG_GetPropNumber(cat_handle, progHandle1,
		E_XCATALOG_PROP_PROGRAM_ID, &progId1);
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK) return 0;

	stat = XCATALOG_GetPropNumber(cat_handle, progHandle2,
		E_XCATALOG_PROP_PROGRAM_ID, &progId2);
	XDEBUG_ASSERT(stat == X_OK);
	if (stat != X_OK) return 0;

	if (progId1 != progId2)
        return ((progId1 < progId2) ? 1 : -1);

	return 0;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortBoxOfficeAZ ( XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2)
/*!<
  \Description:
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_sortBoxOfficeAZ)

   	XSTATUS stat1 = X_OK;
   	XSTATUS stat2 = X_OK;
	XBOOL isInitialized1 = XFALSE;
	XBOOL isInitialized2 = XFALSE;
	XUCHAR eventName1[MW_MAX_EVENT_NAME + 1];
	XUCHAR eventName2[MW_MAX_EVENT_NAME + 1];
	int subStringStartIndex1 = 0;
	int subStringStartIndex2 = 0;
	int subStringLen1 = 0;
	int subStringLen2 = 0;
	int intValueOfChar1 = 0;
	int intValueOfChar2 = 0;
	int strcmpResult = 0;
	XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL;
	XPROGRAM_ID progId2 = XPROGRAM_ID_ILLEGAL;
	XTIME plannerVisibilityTime1 = XTIME_NULL;
	XTIME plannerVisibilityTime2 = XTIME_NULL;
	int plannerVisibilityTimeCompResult = 0;
	int i = 0;

    /* check the event names are initialized */

    

    
    stat1 = XCATALOG_IsPropInitialized(cat_handle, progHandle1,
		E_XCATALOG_PROP_EVENT_NAME, &isInitialized1);
	if ((stat1 != X_OK) || (isInitialized1 == XFALSE))
		return 1;

    stat2 = XCATALOG_IsPropInitialized(cat_handle, progHandle2,
		E_XCATALOG_PROP_EVENT_NAME, &isInitialized2);
	if ((stat2 != X_OK) || (isInitialized2 == XFALSE))
		return -1;

    /* get the event names */
	stat1 = XCATALOG_GetPropString (cat_handle, progHandle1,
		E_XCATALOG_PROP_EVENT_NAME, eventName1);
	if (stat1 != X_OK)
		return 1;
    stat2 = XCATALOG_GetPropString (cat_handle, progHandle2,
		E_XCATALOG_PROP_EVENT_NAME, eventName2);
	if (stat2 != X_OK)
		return -1;

	/* get the event name sub-string that we need to sort by */
	APPFUNC_GetDvbSortSubStringBoundaries(eventName1, sizeof(eventName1),
		&subStringStartIndex1, &subStringLen1);

	APPFUNC_GetDvbSortSubStringBoundaries(eventName2, sizeof(eventName2),
		&subStringStartIndex2, &subStringLen2);

	if ((subStringLen1 < 1) && (subStringLen2 >= 1)) /* check if the sub-string is empty */
		return -1;

	if ((subStringLen2 < 1) && (subStringLen1 >= 1)) /* check if the sub-string is empty */
		return 1;

	/* convert the first char in each sub-string to upper case */
	if (islower(eventName1[subStringStartIndex1]))
		eventName1[subStringStartIndex1] = 
			(XUCHAR)toupper(eventName1[subStringStartIndex1]); /* convert to uppercase */

	if (islower(eventName2[subStringStartIndex2]))
		eventName2[subStringStartIndex2] = 
			(XUCHAR)toupper(eventName2[subStringStartIndex2]); /* convert to uppercase */

	/* compare the first char of sub-string 1 to the first char of sub-string 2 by this sorting role:
	first A-Z (not case sensetive) then-
	all character smaller then A, and last-
	all characters bigger then Z */
	intValueOfChar1 = eventName1[subStringStartIndex1];
	intValueOfChar2 = eventName2[subStringStartIndex2];

	/* if one of the chars is in the values 'A'...'Z', change (remap) the int value of this char to the range (-26)...(-1)
	this way the letter A-Z will be "smaller" then the other character as requested by the sort role above */
	if ((intValueOfChar1 >= (int)'A') && (intValueOfChar1 <= (int)'Z'))
		intValueOfChar1 -= ((int)'Z' + 1);

	if ((intValueOfChar2 >= (int)'A') && (intValueOfChar2 <= (int)'Z'))
		intValueOfChar2 -= ((int)'Z' + 1);

	if (intValueOfChar1 < intValueOfChar2)
		return -1;
	else if (intValueOfChar1 > intValueOfChar2)
		return 1;

	/* the first 2 chars of the sub-string are equal, call strcmp to compare the rest of the sub-strings */

	/* convert all the rest of the letters in the sub-strings to upper case */
	for (i = subStringStartIndex1 + 1 ; i< subStringStartIndex1 + subStringLen1 ; i++)
		if (islower(eventName1[i]))
			eventName1[i] = (XUCHAR)toupper(eventName1[i]); /* convert to uppercase */

	for (i = subStringStartIndex2 + 1 ; i< subStringStartIndex2 + subStringLen2 ; i++)
		if (islower(eventName2[i]))
			eventName2[i] = (XUCHAR)toupper(eventName2[i]); /* convert to uppercase */

    /* put '\0' at the end of the sub-strings (for strcmp to work right) */
	eventName1[subStringStartIndex1 + subStringLen1] = '\0';
	eventName2[subStringStartIndex2 + subStringLen2] = '\0';

    strcmpResult = strcmp((char*) &(eventName1[subStringStartIndex1]),
		(char*) &(eventName2[subStringStartIndex2]));
    if (strcmpResult < 0)
        return -1;
    if (strcmpResult > 0)
        return 1;

	/* the sub-strings are identical, compare by E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME value */
	stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1,
		E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(plannerVisibilityTime1.time));
	stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2,
		E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(plannerVisibilityTime2.time));	
	XDEBUG_ASSERT(stat1 == X_OK && stat2 == X_OK);
	if ((stat1 != X_OK) || (stat2 != X_OK)) return 0;

	plannerVisibilityTimeCompResult = TDATE_Compare(plannerVisibilityTime1, plannerVisibilityTime2);

	if (plannerVisibilityTimeCompResult != 0)
		return ((-1)*plannerVisibilityTimeCompResult);

	/* compare by prog_id */
	stat1 = XCATALOG_GetPropNumber(cat_handle, progHandle1,
		E_XCATALOG_PROP_PROGRAM_ID, &progId1);
	stat2 = XCATALOG_GetPropNumber(cat_handle, progHandle2,
		E_XCATALOG_PROP_PROGRAM_ID, &progId2);
	XDEBUG_ASSERT((stat1 == X_OK) && (stat2 == X_OK));
	if ((stat1 != X_OK) || (stat2 != X_OK)) return 0;

	if (progId1 != progId2)
        return ((progId1 < progId2) ? -1 : 1);

	return 0;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_filterRecordAndMarkDeleted( XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle)
{
/*!<
  \Description: All items that are within the record category (past, present, future) and events 
  marked for deletion
  \Parameters:
      \- msg :
  \Returns:
\*----------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(APPFUNC_filterRecordAndMarkDeleted)

	XBOOL is_hidden = XFALSE;				/*is program hidden*/
	XBOOL is_conf = XTRUE;					/*is conflict exist-return value*/
	XSTATUS stat = X_OK;					/*function status*/
	XBOOL is_strategy_record = XFALSE;		/*is record strategy*/
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isReviewBuffer = XFALSE;
	XBOOL isIpvod = XFALSE;
	XULONG   downloadStat=E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;

    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);
#ifdef XTVSER_FEATURE_HDD_EXTENDER
      XBOOL isAvailable = XTRUE;
      stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
      if(!isAvailable)
        return XFALSE;
#endif



		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, 
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *)&history_state);

		if ((stat == X_OK) && 
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING)) 
		{
			return XFALSE;
		}

              /* filter out events that are not 'Download' events */
		if (stat == X_OK){
		    stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIpvod);
		    if(isIpvod == XTRUE && stat == X_OK) {
			    stat = XCATALOG_GetPropNumber( cat_handle,
			                                   prog_handle,
			                                   E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
			                                   &downloadStat);
			    if ((stat == X_OK) && (downloadStat != E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL)) {
			         return XTRUE;
			    }
		    }
		}


	/*if program is hidden ignore it*/

    if (stat == X_OK)
    	{
			stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
			if ((stat == X_OK) && (is_hidden == XTRUE)) {
		/*RajavelS - 13APR2009 - RB events need to be included in the filter for AMS */
				stat = CATALOG_IsReviewBufferItem(cat_handle, prog_handle, &isReviewBuffer);
				if((stat == X_OK) && (isReviewBuffer == XFALSE))
				{
			    	is_conf = XFALSE;
				}
			}
    	}


    if ((stat == X_OK) && (is_conf == XTRUE))
    {
        stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD, &is_strategy_record);
    
        if ((stat == X_OK) && (is_strategy_record == XFALSE))
        {
            is_conf = XFALSE;
        }
    }

	if ((stat == X_OK) && (is_conf == XTRUE)) {
	    if (EVENT_InNoRecordState(cat_handle, prog_handle)) {
	        is_conf = XFALSE;
	    }
	}
   
      if(stat != X_OK) {
	  	is_conf = XFALSE;
      	}

	return is_conf;

}



/*----------------------------------------------------------------------------------*/
PRVFUNC XBOOL APPFUNC_FilterRecordedAllNonSeriesLink(XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle)
/*!<
  \Description:filter function filters in Non-Series Link events in Recorded Programs.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/									 
{

    XDEBUG_DEFINE_FUNC(APPFUNC_FilterRecordedAllNonSeriesLink)

    XEVENT_STATUS	event_status;
    XSTATUS			stat = X_OK;
    XBOOL			is_series = XFALSE;	
    XBOOL			is_recorded = XFALSE;
    XBOOL			is_estatus = XFALSE;	
    XULONG  		booking_type = F_XBOOKING_TYPE_UNDEF ;  
    XBOOL   		is_not_push = XFALSE;
    XBOOL 			is_cancelled=XFALSE;	
    XBOOL 			is_Disappear = XFALSE;			/*is program disappeared */
    XBOOL 			is_Temp = XFALSE;		
    XBOOL 			is_Failed = XFALSE;		
    
    APPFUNC_EXCLUDE_TRANSCODE_ENTRIES(prog_handle);

    
#ifdef XTVSER_FEATURE_HDD_EXTENDER
      XBOOL isAvailable = XTRUE;
      stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
      if(!isAvailable)
        return XFALSE;
#endif
	 
	if (stat == X_OK)
		is_recorded = APPFUNC_FilterRecord (cat_handle, prog_handle);


	/* checking for series link  */
	/*  filter out canceled events */
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_CANCELLED, &is_cancelled );

	if ((stat == X_OK) && (is_cancelled == XTRUE)) {
		return  XFALSE;
	}

    /*we don't check disappeared programs*/
    if (stat == X_OK)
        stat = CATALOG_IsDisappearedItem (cat_handle,
			prog_handle, &is_Disappear);

#ifndef XTVSER_CONFIG_DISPLAY_DISAPPEARED
    if ((stat == X_OK) && (is_Disappear == XTRUE)) {
        return  XFALSE;
    }
#else
	/* in this case, we'll display disappeared series events that are failed */
    is_Failed = EVENT_IsFailed(cat_handle, prog_handle);
    if ((stat == X_OK) && (is_Disappear == XTRUE) && (is_Failed == XFALSE)) 
	{
		 return  XFALSE;
	}
#endif /*  ! XTVSER_CONFIG_DISPLAY_DISAPPEARED */

    	if (stat == X_OK)
			
        stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_Temp);
	if ( (stat == X_OK) && (is_Temp == XTRUE))
	   return  XFALSE;

	/*get booking type */
	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,	E_XCATALOG_PROP_BOOKING_TYPE, &booking_type);
	
    if(stat == X_OK)
	{
		if((booking_type & (F_XBOOKING_TYPE_RECURRING | F_XBOOKING_TYPE_SERIES)) == (F_XBOOKING_TYPE_RECURRING | F_XBOOKING_TYPE_SERIES)) 
		{
			 is_series  = XTRUE;
		}
        
        /*push events should not be in this filter*/
        if((booking_type & F_XBOOKING_TYPE_PUSH) != F_XBOOKING_TYPE_PUSH) 
        {
			is_not_push = XTRUE;
               
		}
	}

	if (stat == X_OK)
	{
	        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
				E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
	}	

	if (stat == X_OK) 
	{
		if ((event_status == E_XEVENT_STAT_RECORDED)    ||
			(event_status == E_XEVENT_STAT_PARTIAL_RECORDED)    ||
			(event_status == E_XEVENT_STAT_PARTIAL_RECORDING)   ||
			(event_status == E_XEVENT_STAT_RECORDING) ||
			(event_status == E_XEVENT_STAT_FAILED_RECORDING))
		{
			is_estatus = XTRUE;
		}
	}
	
	if (stat != X_OK)
		return XFALSE;

  	return ( (is_recorded && is_estatus && !(is_series) && is_not_push ) ? XTRUE : XFALSE );
}
/*This filter will get the non hidden and non deleted entries from 
both transcode and jopa databases*/
PRVFUNC XBOOL APPFUNC_filterTransJopaDBNotHiddenTemp(XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle)
{

   XSTATUS stat = X_OK;
   XBOOL is_deleted = XFALSE;
   XBOOL inFilter = XFALSE;
   if( (prog_handle)>>12)
   {
        inFilter = XTRUE;
   }

   else 
        inFilter= APPFUNC_filterNotHiddenTemp(cat_handle,prog_handle);

    return inFilter;
}


PRVFUNC XBOOL APPFUNC_filterTranscodeNonDeletedEntries(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterTranscodeNonDeletedEntries)

	XUSHORT db_id=0;
	XSTATUS stat = X_OK;
	F_XBOOKING_TYPE booking_type = F_XBOOKING_TYPE_UNDEF;
    XBOOL is_in_filter = XFALSE;
    XBOOL is_deleted= XFALSE;
	
	db_id = (prog_handle)>>12;
	if(db_id)
	{

        /*Check if the entry is deleted */

  
     	stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
					E_XCATALOG_PROP_IS_DELETED, &is_deleted);
		

        if ((stat == X_OK) && (is_deleted == XFALSE))
        {
        
     	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
					E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *)&booking_type);
		
		if ((stat == X_OK) && (booking_type & F_XBOOKING_TYPE_TRANSCODE))
		{
				    is_in_filter= XTRUE;
		}
		else
		{
				is_in_filter= XFALSE;
		}

	 }
	 else
	 {
                is_in_filter= XFALSE;
        }



	 }
	 
   	return is_in_filter;
}

PRVFUNC XBOOL APPFUNC_filterTranscodeEntries(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_filterTranscodeEntries)

	XUSHORT db_id=0;
	XSTATUS stat = X_OK;
	F_XBOOKING_TYPE booking_type = F_XBOOKING_TYPE_UNDEF;
    XBOOL is_in_filter = XFALSE;
	
	db_id = (prog_handle)>>12;
	
	if(db_id)
	{
        
     	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
					E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *)&booking_type);
		
		if ((stat == X_OK) && (booking_type & F_XBOOKING_TYPE_TRANSCODE))
		{
				    is_in_filter= XTRUE;
		}
		else
		{
				is_in_filter= XFALSE;
		}

	 }
	 
   	return is_in_filter;
}



/*---------------------------------------------------------------------------*/
PRVFUNC XLONG APPFUNC_sortKoreanAlphabetically(XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle1,
										 XPROGHANDLE prog_handle2)
/*!<
  \Description: Sort the list alphabetically first and in the case of equal
				names - according to the status
  \Parameters:
      \- cat_handle :
      \- prog_handle1 :
      \- prog_handle2 :
  \Returns: -1, 0, or 1 if the first program is less then, equal, or greater
			then second
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(APPFUNC_sortKoreanAlphabetically)

    XSTATUS	stat1, stat2;
    XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL, progId2 = XPROGRAM_ID_ILLEGAL;
    XUCHAR	name1[MW_MAX_EVENT_NAME + 1], name2[MW_MAX_EVENT_NAME + 1];	/* programs names */
    XBOOL	is_state_active1 = XFALSE, is_state_active2 = XFALSE; /* to indicate if we are in the specified state */
    int	compare = 0 /* the compare results */;
    int	start1 = 0, start2 = 0;

    stat1 = XCATALOG_GetPropNumber(cat_handle,
		prog_handle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);
    stat2 = XCATALOG_GetPropNumber(cat_handle,
		prog_handle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    if (progId1 == progId2) /*same program*/
        return 0;

    /* check if name is initialized */

    stat1 = XCATALOG_IsPropInitialized(cat_handle, prog_handle1, E_XCATALOG_PROP_EVENT_NAME,
		&is_state_active1);
    stat2 = XCATALOG_IsPropInitialized(cat_handle, prog_handle2, E_XCATALOG_PROP_EVENT_NAME,
		&is_state_active2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    if (! is_state_active1) {
        if (! is_state_active2)	/* both are not initialized */
            return 0;
        else
            return -1; /* only the first was not initialized */
    }
    else if (! is_state_active2)	/* only the second was not initialized */
        return 1;


    /* check name alphabeticall order */

    stat1 = XCATALOG_GetPropString (cat_handle,
		prog_handle1, E_XCATALOG_PROP_EVENT_NAME, name1);
    stat2 = XCATALOG_GetPropString (cat_handle,
		prog_handle2, E_XCATALOG_PROP_EVENT_NAME, name2);
    if ( ! ((stat1 == X_OK) && (stat2 == X_OK)) )
        return 0;

    /* look for the sort start/end chars in each name and convert to uppercase -
		sort is not case-sensitive */
									 /* Add Unicode support, In case of unicode string no Delimiter */
	if ((name1[0] != X_DVB_UNICODE_CONTROL_CHAR) &&		   /* Both ASCII */
		(name2[0] != X_DVB_UNICODE_CONTROL_CHAR)) 
	{
      compare = strcmp((char *) & name1[start1], (char *) & name2[start2]);
	}
	else if ((name1[0] == X_DVB_UNICODE_CONTROL_CHAR) &&	   /* Both UNICODE */
		     (name2[0] == X_DVB_UNICODE_CONTROL_CHAR)) 
	{

				return 0;
                //compare =  ASCIIKoreanUNIcodeCharSort(name1, name2);
	}
	                       /*Only one is UNICODE*/
	else
	{
		if (name1[0] == X_DVB_UNICODE_CONTROL_CHAR)		  /* then name2 is ascii (lower)*/
		{
		   		compare = -1;
		}
		else
		{												  /* then name1 is ascii (lower)*/
		   		compare = 1;
		}   

		/*XDEBUG_ERR1_3("UNICODE - ASCII compare: = name1 %x name2 0x%x return %d",name1[0], name2[0], compare  );*/

	}

    if (compare < 0)
        return -1;
    if (compare > 0)
        return 1;

	return 0;
}

#if 0 
/*static function is not called from any where*/
/*Only place that is called in APPFUNC_sortKoreanAlphabetically, but under comment*/
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG  ASCIIKoreanUNIcodeCharSort(XUCHAR *name1, XUCHAR *name2)
/*!<
\Description: Korean UNICODE sort
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC(ASCIIKoreanUNIcodeCharSort)
   int    str_is_ascii;
   XLONG  compare;
   int found;
   int i;
   int str1len;
   compare = 0;
   found = 0;

   i=0;


/*   for (i = 0;  i < XSTRING_StrLenInBytes(name1); i ++)*/
   str1len = XSTRING_StrLenInBytes(name1);
   while (!found)
   {
											  /* Unicode struct is:                                  */
											  /*       0x11, w1h, w1l, w2h, w2l, .... ,wnh , wnl, 0x0, 0x0  */
											  /* byte  0	 1	  2	   3	4		   2n+1	 2n+2 2n+3 2n+4 */

       if (name1[i] != name2[i])		  /* find the first charecter which is different */
	   {

		  found = 1;

          if ((i&1) == 0)	 /* Second byte of the couple -> set the address to the first byte*/
      	  i -= 1;

   		  if (name1[i] == 0 ) 					/* 1 - name1[i] is ascii */
   		     str_is_ascii = 1;
          else
   		     str_is_ascii = 0;

   		  if (name2[i] == 0 ) 					/* 2 - name1[i] is ascii */
   		     str_is_ascii |= 2;


   		  switch (str_is_ascii)
   		  {
   		       case 3:				    /* Both ASCII */
   			         {
   		                int str_is_symbol;

                  		if ((!isalpha(name1[i+1]))&&(!isdigit(name1[i+1])))  					/* 1 - name1[i] is Symbol */
   			   			   str_is_symbol=1;
   					    else
   			   			   str_is_symbol=0;

                		if ((!isalpha(name2[i+1]))&&(!isdigit(name2[i+1]))) 					/* 2 - name2[i] is Symbol */
   			   			   str_is_symbol|=2;

   					    switch (str_is_symbol)
   						{
   							 case 0:			  /* Both not symbols */
   								  if (isalpha (name1[i+1]) && isalpha (name2[i+1]))	  /* Both characters */
   								  {
   									 char ch1, ch2;

   									 if (islower( name1[i+1]))  
   									    ch1 = toupper (name1[i+1]);
   								     else 
   									    ch1 = name1[i+1];

   							         if (islower( name2[i+1]))  
   									    ch2 = toupper (name2[i+1]);
   								     else 
   									    ch2 = name2[i+1];

   									 if (ch1 == ch2)
   										compare = name1[i+1] - name2[i+1];
   									 else
   									    compare = ch1 - ch2;
   							
   						          }
   								  else
   									 compare = name1[i+1] - name2[i+1];
   							
   						          break;

   					         case 1:			  /* name1[i] is symbol -> name2 is higher */
   						          compare = 1;
   								  break;

   						     case 2:			  /* name2[i] is symbol -> name1 is higher */
   								  compare = -1;
   						          break;

   						     case 3:			  /* Both Symbols */
   			   			          compare = name1[i+1] - name2[i+1];
   						          break;
   			
   			            } /* switch (str_is_symbol)*/	
   		             }  /* case 3: */	 
   		             break;

   					 case 1:					/* name1 ascii, name2 Korean */
   						    if (isalpha(name1[i+1])||(isdigit(name1[i+1])))
   								compare = -1;
   							else
   								compare = 1;			 /* Ascii symbol is lower */
                		/*	XDEBUG_ERR1_4("ASC-UNI compare: (%d) name1 %x name2 0x%x return %d",i,name1[i+1],  name2[i+1], compare  );*/
   							break;
   					case 2:				    /* name1 Korean, name2 ascii */
   							if (isalpha(name2[i+1])||isdigit(name2[i+1]))
   								compare = 1;
   							else
   								compare = -1;			 /* Ascii symbol is lower */
                			/*XDEBUG_ERR1_4("UNI-ASC compare: (%d) name1 %x name2 0x%x return %d",i,name1[i+1],  name2[i+1], compare  );*/
   							break;

   					case 0:					/* Both Korean */
   							compare = KoreanCharSort(name1[i], name1[i+1], name2[i], name2[i+1] );
   							break;

   		  } /* switch (str_is_ascii)*/	
		  break;
	   }
	   i++;
	   if (i>= str1len) found = 1;
   }	/* for */
   if (i == XSTRING_StrLenInBytes(name1))   /* compare until the end of name1 */
   {
   	   if ( XSTRING_StrLenInBytes(name2) == XSTRING_StrLenInBytes(name1))
   			compare = 0;			 /* Same len -> strings are equals */
   	   else
   			compare = -1;			 /* name2 is longer */
   }
   return compare;
}
#endif /*#if 0 */

#if 0 
/* static function not called from any where */
/* The one caller function 'ASCIIKoreanUNIcodeCharSort' is also put under if 0'*/
/*---------------------------------------------------------------------------*/
PRVFUNC XLONG  KoreanCharSort(XUCHAR name1hi, XUCHAR name1lo, XUCHAR name2hi, XUCHAR name2lo )
/*!<
\Description: Korean charachter sort
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(KoreanCharSort)
    int unichr1, unichr2;
	int compare = 0;

	if ((name1hi !=KoreanFontJamo) && ( name2hi!=KoreanFontJamo))
	{
		unichr1 = (name1hi<<8)+name1lo;
		unichr2 = (name2hi<<8)+name2lo;
		compare = unichr1 - unichr2;
	}
	else
	{
	    if (name1hi == KoreanFontJamo) 
	    {
	    	if ( name2hi == KoreanFontJamo)
		       compare = name1lo - name2lo;
		    else
		    {	   /* char 1 is jamo char 2 is not */

				if (name1lo < KoreanFontSortListPivotFirst) /* Illigal */
					compare = -1;
				else
				{
				   if (name1lo > KoreanFontSortListPivotLast)	/* Illigal */
					  compare = 1;
				   else
				   {
						unichr1 = KoreanFontSortListPivot[name1lo - KoreanFontSortListPivotFirst];
						unichr2 = (name2hi<<8)+name2lo;

						if ( unichr1 == unichr2)
							compare = -1;
						else
							compare = unichr1 - unichr2;
				   }
				}			 
			}
		}
		else
		{	       /* char 2 is Jamo char 1 is not */
			if (name2lo < KoreanFontSortListPivotFirst) /* Illigal */
				compare = 1;
			else
			{
			   if (name2lo > KoreanFontSortListPivotLast)	/* Illigal */
				  compare = -1;
			   else
			   {
					unichr1 = (name1hi<<8)+name1lo;
					unichr2 = KoreanFontSortListPivot[name2lo - KoreanFontSortListPivotFirst];

					if ( unichr1 == unichr2)
						compare = 1;
					else
						compare = unichr1 - unichr2;
			   }
			}			 
		 
		}

	}
	return compare;
}
#endif /*#if 0*/


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionPriorityUpdate(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
/*!<
\Description: Update Catalog entries to mor 1.4.7.1 
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/

{
	 XDEBUG_DEFINE_FUNC(CATALOG_UpdateNewVersionMOR1471)

	XSTATUS stat = X_OK;
	XCLIENT_ID client_id = XCLIENT_ILLEGAL_ID;
    XCLIENT_ID xpush_client_id = XCLIENT_ILLEGAL_ID;
	XCLIENT_ID psc_client_id = XCLIENT_ILLEGAL_ID;


	if (stat == X_OK){
		stat=XCLIENT_FindByName ((XUCHAR *)XPUSH_XCLIENT_NAME, &xpush_client_id);
		if (stat !=X_OK){
			XDEBUG_LOW_REPORT_1(0u,"xpush client name wasn't found stat=0x%x\n",stat);
			stat=X_OK;
		}
	}
	if (stat == X_OK){
		stat=XCLIENT_FindByName ((XUCHAR *)PSC_XCLIENT_NAME, &psc_client_id);
		if (stat !=X_OK){
			XDEBUG_LOW_REPORT_1(0u,"psc client name wasn't found stat=0x%x\n",stat);
			stat=X_OK;
	}
	}

    stat = XINFO_Write_Prop_Num(cat_handle, prog_handle, E_XCATALOG_PROP_GP_CORRECTION,0);

	if (stat != X_OK) {

		XDEBUG_ERROR_2( 0u, 
			"PSC NEW VERSION MOR 1471 PROGRAMS: update failed: prog_handle=%d, stat=0x%x\n",
			prog_handle, stat);

	}

	stat = X_OK;
	/* set the priority for explicit booking */  
	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID,&client_id );

	if ((stat==X_OK) &&(client_id!=xpush_client_id)&&(client_id!=psc_client_id)){
		stat = XCATALOG_SetPropNumber (cat_handle, prog_handle,E_XCATALOG_PROP_PRIORITY,E_XPRIORITY_MID );
		   XDEBUG_LOW_REPORT_2(0u,"changed priority for prog_handle=%d, stat=0x%x\n",
			prog_handle, stat);

	}

	if (stat != X_OK) {

		XDEBUG_ERROR_2( 0u, 
			"PSC NEW VERSION MOR 1471 PROGRAMS: update failed: prog_handle=%d, stat=0x%x\n",
			prog_handle, stat);

	}

	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,
	"finished: stat=%d\n", stat);
		
	return CATALOG_DEBUG_RETURN (stat);

}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionNewStatuses(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
/*!<
\Description: Update non-PDL Catalog entries to mor 1.0.9.5
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

      XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionNewStatuses)
	  	
     XSTATUS stat = X_OK;
      XBOOL             is_pull_vod;

	    stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_PULL_VOD, &is_pull_vod);
	    /* New statuses should be updated only for non-PDL events */
	    if ( (stat == X_OK) && (is_pull_vod == XFALSE) )
	    {
	          stat = CATALOG_updateBookingStatusProps(cat_handle, prog_handle);
	    }

	       XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
      return (stat);

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionEpgFlagUpdates(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
/*!<
\Description: Update non-PDL Catalog entries to mor 1.0.9.5
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

      XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionEpgFlagUpdates)
      XSTATUS stat = X_OK;
      XBOOL             is_updated;

     stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_IS_EPG_PROPS_UPDATED, &is_updated);

     if (is_updated != XTRUE) {
        	stat = XCATALOG_SetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_IS_EPG_PROPS_UPDATED, XTRUE);
     }					

     XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
      return (stat);

}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionOECMURLUpdates(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
/*!<
\Description: Update non-PDL Catalog entries to mor 1.0.9.5
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

      XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionOECMURLUpdates)

      XSTATUS stat = X_OK; 
      XBOOL             is_pdl;
 
      stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_IS_DOWNLOAD_EVENT, &is_pdl);

      if (is_pdl == XTRUE) {
        	stat = XCATALOG_SetPropString(cat_handle, prog_handle,E_XCATALOG_PROP_CONTENT_OECM_URL, (XUCHAR*)"");
      }	

      XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
      return (stat);

}


PRVFUNC XSTATUS APPFUNC_UpdateNewVersionXpushNotifyUpdates(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
/*!<
\Description: Update non-PDL Catalog entries to mor 1.0.9.5
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{
	 XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionXpushNotifyUpdates)

	 XSTATUS stat = X_OK;

	stat = XCATALOG_SetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_XPUSH_STATUS_NOTIFY_SIGNUP, XFALSE);
	
	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
	   "finished: stat=%d\n", stat);
	return (stat);
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionOPPVOPCODEUpdates(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
/*!<
\Description: Update default values for the existing records.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionOPPVOPCODEUpdates)
    XSTATUS stat = X_OK;
	XUCHAR* 		   opcode_invalid = (XUCHAR*)"\0\0\0\0\0";
	XDATA	 			oppv_code;

	oppv_code.data = opcode_invalid;
	oppv_code.length = XCATALOG_OPPV_CODE_DATA_MAX_LEN;

    stat = XCATALOG_SetPropData(cat_handle, prog_handle,E_XCATALOG_PROP_OPPV_OPCODE, (XCDATA*)&oppv_code);

     XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
      return (stat);

}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionEventBodyStartUpdates(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
/*!<
\Description: Update default values for the existing records.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionEventBodyStartUpdates)
	  XSTATUS stat = X_OK;
			
	  stat=XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALIOG_PROP_ACTUAL_BODY_START_TIME, (XULONG)0);

	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionOffsetStartTimeUpdates(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
/*!<
\Description: Update default values for the existing records.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionOffsetStartTimeUpdates)
	  XSTATUS stat = X_OK;
	  XLONG 		    offset_invalid = 0x7FFFFFFF;
	
	 stat=XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME, offset_invalid);

	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);

}
PRVFUNC XSTATUS APPFUNC_UpdateNewVersionThumbnail(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)

/*!<
\Description: Update default values for the existing records.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{ 
	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionThumbnail)
	  XSTATUS stat = X_OK;
			
	stat=XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_THUMBNAIL_EXISTS, XFALSE);

	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);

}

#ifdef XTVSER_FEATURE_BDL

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionBDL(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
	/*!<
	\Description: Update default values for the existing records.
	\Parameters:
	\Returns:
	\*---------------------------------------------------------------------------*/
	{ 
		  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionBDL)
		  XSTATUS			stat = X_ERROR;
				
		 stat = CATALOG_updateBDLProperties(cat_handle,prog_handle);
	
		 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
			"finished: stat=%d\n", stat);
		  return (stat);
	
	}


}
 #endif

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionCompDevices_MRDVR_BroadCastStartTime(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)

/*!<
\Description: Update default values for the existing records.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{ 
	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionCompDevices_MRDVR_BroadCastStartTime)
	  XSTATUS stat = X_OK;
	  
	 stat = CATALOG_updateCompDeviceProps(cat_handle,prog_handle);
			
	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateServerPlayBack(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
/*!<
\Description: Update default values for the existing records.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateServerPlayBack)
	  XSTATUS			stat = X_ERROR;
	  
		stat=XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_LOCAL_PLAYBACK, XFALSE);
		XERR_GO(stat == X_OK);
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,  E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT,0,XTRUE);
		XERR_GO(stat == X_OK);	
		stat=XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_RECORDING_SHAREABLE, XTRUE);
		XERR_GO(stat == X_OK);	

	  XDEBUG_EXIT_POINT;
		 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);

}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS APPFUNC_UpdateClientLastViewedPosition(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
/*!<
\Description: Update default values for the existing records.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{

	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateClientLastViewedPosition)
	  XSTATUS			stat = X_ERROR;
	  
	  stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,  E_XCATALOG_PROP_CLIENT_PLAY_POSITION,0,XTRUE);
	  
	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);

}
PRVFUNC XSTATUS APPFUNC_UpdateHEPViewed(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateHEPViewed)
	  XSTATUS			stat = X_ERROR;
	  
	  stat = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_HEP_PURCHASED, XFALSE);

	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);
}
/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS APPFUNC_UpdateNewVersionRecordPlayDescriptor(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)

{ 
	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateNewVersionRecordPlayDescriptor)
	  XSTATUS			stat = X_ERROR;

      stat=CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_REPLAY_DESC, (XUCHAR)0, XFALSE);
			 					 
	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);

}

PRVFUNC XSTATUS APPFUNC_UpdatePDLDurationFlag(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
	/*!<
	\Description: Update default values for the existing records. for the property E_XCATALOG_PROP_PDL_DURATION_CONVERTED
	\Parameters:
	\Returns:
	\*---------------------------------------------------------------------------*/
	{

		  XDEBUG_DEFINE_FUNC(APPFUNC_UpdatePDLDurationFlag)
		  XSTATUS			stat = X_ERROR;

		  stat = XCATALOG_SetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_PDL_DURATION_CONVERTED, XFALSE);

		 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,"finished: stat=%d\n", stat);
	     return (stat);
}

#ifdef XTVSER_FEATURE_XTAG

PRVFUNC XSTATUS APPFUNC_UpdateXtag(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
		  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateXtag)

		  XSTATUS			stat = X_ERROR;
		  XI64 				bitval;
		
		  XI64SetLong(&bitval,0,0);

 		 stat = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_AUTO_TAG_STATUS,(XULONG) AUTOTAG_CHECK_NOT_INITIATED);
		 if(stat == X_OK)
 		 stat = XCATALOG_SetPropXI64(cat_handle,prog_handle,E_XCATALOG_PROP_TAG_INFO,&bitval);

		 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
			"finished: stat=%d\n", stat);
		  return (stat);
}
#endif

PRVFUNC XSTATUS APPFUNC_UpdateEventRenamed(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateEventRenamed)
	  XSTATUS			stat = X_ERROR;

	 stat = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_BLOCK_EVENT_RENAME, XFALSE);

	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);
}

PRVFUNC XSTATUS APPFUNC_UpdateEHDDProperties(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateEHDDProperties)
	  XSTATUS			stat = X_ERROR;
	  XCATALOG_CONTENT_MOVE_STATE content_move_state = E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;
#ifdef XTVSER_FEATURE_HDD_EXTENDER	
      XULONG			i;
	  XDEVMAN_LOGICAL_DEVICE_HANDLE	devices_handle[XDEVMAN_MAX_DEVICES];
	  XUSHORT	devices_num;
	  XDATA dev_val;
      XUCHAR disk_id[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
	  XULONG capable_check;
	  
	  stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, devices_handle,&devices_num);
	  for(i = 0; i< devices_num;i++)
	  {
	    dev_val.data = (XUCHAR *)&capable_check;
		dev_val.length = sizeof(XULONG);	
		stat = XDEVMAN_GetLogicalDeviceProp(devices_handle[i],XDEVMAN_LOGICAL_DEVICE_PROP_CAPABILITIES_FLAG,&dev_val);
		XDEBUG_LOW_REPORT_1(0u,"Capability flag = %d",capable_check);
		if((stat == X_OK) && (((capable_check) & XDEVMAN_LD_CAPABILITY_PVR) != 0))
		{
		    dev_val.data = disk_id;
			dev_val.length = XDEVMAN_MAX_UNIQUE_DISK_ID_LEN;
			stat = XDEVMAN_GetLogicalDeviceProp(devices_handle[i],XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID,&dev_val);
			break;
		}
	  
	  }
#endif
#ifdef XTVSER_FEATURE_HDD_EXTENDER	
		stat = XCATALOG_SetPropString(cat_handle, prog_handle,E_XCATALOG_PROP_UNIQUE_DISK_ID, disk_id);
                XDEBUG_LOW_REPORT_1(0u,"Disk_Label Id %s",disk_id);
                XERR_GO(stat == X_OK);
                stat = CATALOG_SetPropNumberInternal(cat_handle , prog_handle ,E_XCATALOG_PROP_CONTENT_MOVE_STATE,content_move_state,XFALSE);
                XERR_GO(stat == X_OK);
                stat = CATALOG_SetPropBooleanInternal(cat_handle ,prog_handle ,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,XTRUE,XFALSE);
#else
	        stat = XCATALOG_SetPropString(cat_handle, prog_handle,E_XCATALOG_PROP_UNIQUE_DISK_ID, (XUCHAR*)"");
                XERR_GO(stat == X_OK);
                stat = CATALOG_SetPropNumberInternal(cat_handle , prog_handle ,E_XCATALOG_PROP_CONTENT_MOVE_STATE,content_move_state,XFALSE);
                XERR_GO(stat == X_OK);
                stat = CATALOG_SetPropBooleanInternal(cat_handle ,prog_handle ,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,XTRUE,XFALSE);
#endif
			XERR_GO(stat == X_OK);

	  XDEBUG_EXIT_POINT;

	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);
}

#ifdef	XTVSER_FEATURE_METADATA
PRVFUNC XSTATUS APPFUNC_UpdateMetadaInformation(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_UpdateMetadaInformation)
	 
	  XSTATUS			stat = X_ERROR;
	  XULONG			i;
	  XULONG			num;
	  PCDB_RMD_MEDIA_DATA media_Data;
	  PCDB_RMD_AUDIO_LANGUAGE_LIST audio_list;
	  PCDB_RMD_SUBTITLE_LANGUAGE_LIST subtitle_list;
	  PCDB_RMD_EVENT_CRITIC_LIST critic_list;
	  PCDB_RMD_AWARD_LIST award_list;
	  PCDB_RMD_KEYWORD_TAG keword_tag;
	  PCDB_RMD_CREDIT credit_list;
	  XDATA meta_data;
	  
			
			meta_data.data = (XUCHAR*)&media_Data;
			memset(meta_data.data,'\0',sizeof(PCDB_RMD_MEDIA_DATA));
			meta_data.length = sizeof(PCDB_RMD_MEDIA_DATA);
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_MEDIA_POSTER,(XCDATA *)&meta_data,XFALSE);
			XERR_GO(stat == X_OK);
		
			meta_data.data = (XUCHAR*)&audio_list;
			memset(meta_data.data,'\0',sizeof(PCDB_RMD_AUDIO_LANGUAGE_LIST));
			meta_data.length = sizeof(PCDB_RMD_AUDIO_LANGUAGE_LIST);
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_AUDIO_LANGUAGE,(XCDATA *)&meta_data,XFALSE);
			XERR_GO(stat == X_OK);
		
			meta_data.data = (XUCHAR*)&subtitle_list;
			memset(meta_data.data,'\0',sizeof(PCDB_RMD_SUBTITLE_LANGUAGE_LIST));
			meta_data.length = sizeof(PCDB_RMD_SUBTITLE_LANGUAGE_LIST);
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_SUBTITLE_LANGUAGE,(XCDATA *)&meta_data,XFALSE);
			XERR_GO(stat == X_OK);
			
			stat = CATALOG_SetPropStringInternal(cat_handle, prog_handle, E_XCATALOG_PROP_COUNTRY_OF_RELEASE, (XUCHAR *)"", XFALSE);
			XERR_GO(stat == X_OK);
		
			stat = CATALOG_SetPropStringInternal(cat_handle, prog_handle, E_XCATALOG_PROP_MARKET_MESSAGE, (XUCHAR *)"", XFALSE);
			XERR_GO(stat == X_OK);
			
			meta_data.data = (XUCHAR*)&critic_list;
			memset(meta_data.data,'\0',sizeof(PCDB_RMD_EVENT_CRITIC_LIST));
			meta_data.length = sizeof(PCDB_RMD_EVENT_CRITIC_LIST);
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CRITIC_REVIEW,(XCDATA *)&meta_data,XFALSE);
			XERR_GO(stat == X_OK);
		
			meta_data.data = (XUCHAR*)&award_list;
			memset(meta_data.data,'\0',sizeof(PCDB_RMD_AWARD_LIST));
			meta_data.length = sizeof(PCDB_RMD_AWARD_LIST);
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_AWARD_INFO,(XCDATA *)&meta_data,XFALSE);
			XERR_GO(stat == X_OK);
		
			meta_data.data = (XUCHAR*)&keword_tag;
			memset(meta_data.data,'\0',sizeof(PCDB_RMD_KEYWORD_TAG));
			meta_data.length = sizeof(PCDB_RMD_KEYWORD_TAG);
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_KEYWORD_TAG,(XCDATA *)&meta_data,XFALSE);
			XERR_GO(stat == X_OK);
		
			meta_data.data = (XUCHAR*)&credit_list;
			memset(meta_data.data,'\0',sizeof(PCDB_RMD_CREDIT));
			meta_data.length = sizeof(PCDB_RMD_CREDIT);
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CREDIT_INFO,(XCDATA *)&meta_data,XFALSE);
			XERR_GO(stat == X_OK);
		
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_STAR_RATING,0,XFALSE);
			XERR_GO(stat == X_OK);
			
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_EPISODE_NUMBER,0,XFALSE);
			XERR_GO(stat == X_OK);
		
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_SEASON_NUMBER,0,XFALSE);
			XERR_GO(stat == X_OK);
		
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_AUDIO_FORMAT,E_PCDB_RMD_AUDIO_TYPE_UNDEF,XFALSE);
			XERR_GO(stat == X_OK);
		
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_ASPECT_RATIO,E_PCDB_RMD_ASPECT_RATIO_TYPE_UNDEF,XFALSE);
			XERR_GO(stat == X_OK);
		
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_YEAR_OF_RELEASE,0,XFALSE);
			XERR_GO(stat == X_OK);
		
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_CA_TYPE ,0,XFALSE);
			XERR_GO(stat == X_OK);
			
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_IS_RMD_PROPS_UPDATED ,0,XFALSE);
			XERR_GO(stat == X_OK);
	  

	  XDEBUG_EXIT_POINT;
	  /* unlock catalog */
	

	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);

}
#endif

PRVFUNC XSTATUS APPFUNC_UpdatePlaybackRecomended(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
	  XDEBUG_DEFINE_FUNC(APPFUNC_UpdateEventRenamed)
	  XSTATUS			stat = X_ERROR;
	  XBOOL is_pdl = XFALSE;
	  XULONG	download_stat = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	 stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_DOWNLOAD_EVENT ,&is_pdl);
	 
	 if((stat == X_OK) && (is_pdl == XTRUE)){
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &download_stat);
		if((stat == X_OK) && (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ENDED)){
			stat = CATALOG_SetPropBooleanInternal(cat_handle ,prog_handle ,E_XCATALOG_PROP_PLAYBACK_RECOMMENDED,XTRUE,XTRUE);
		}
		else 
			stat = CATALOG_SetPropBooleanInternal(cat_handle ,prog_handle ,E_XCATALOG_PROP_PLAYBACK_RECOMMENDED,XFALSE,XTRUE);
	 }
	 else{
		stat = CATALOG_SetPropBooleanInternal(cat_handle ,prog_handle ,E_XCATALOG_PROP_PLAYBACK_RECOMMENDED,XFALSE,XTRUE);
	 }
	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	  return (stat);
}

#ifdef XTVSER_CONFIG_PROJECT_DBS_VIEWED_STATUS
static void getContentIdFromIPVodProgId(XCATHANDLE   cat_handle,
                                        XPROGHANDLE  prog_handle,
                                        XDATA        *content_group_id)
{
    XSTATUS stat = X_ERROR;
    XULONG  ip_programme_id = 0;
    XBOOL   is_pdl = XFALSE;

    XDEBUG_DEFINE_FUNC(getContentIdFromIPVodProgId)

    /* Creating the content id for the PDL existing records */
    stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
                E_XCATALOG_PROP_IS_DOWNLOAD_EVENT, &is_pdl);
    if ((X_OK == stat) && (is_pdl == XTRUE))
    {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
            E_XCATALOG_PROP_IPVOD_PROGRAMME_ID, &ip_programme_id);
        if (stat == X_OK)
        {
            /* content identifier is assumed to be decimal as macro
             * CONTENT_IDENTIFIER_IN_DECIMAL defined for DBS
             */
            content_group_id->length = snprintf((char *)content_group_id->data,
                                                 XCATALOG_CONTENT_ID_MAX_LEN,
                                                 "programid://%u",
                                                 (int)ip_programme_id);

            /* Limiting the length to actual copied data if buffer is not enough */
            if (content_group_id->length >= XCATALOG_CONTENT_ID_MAX_LEN)
            {
                content_group_id->length = (XCATALOG_CONTENT_ID_MAX_LEN - 1);
            }
        }
    }
    XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "finished: stat=%d\n", stat);
}
#endif

PRVFUNC XSTATUS APPFUNC_Update_content_group_id(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(APPFUNC_Update_content_group_id)

    XSTATUS stat = X_ERROR;
    XUCHAR  content_group_str[XCATALOG_CONTENT_ID_MAX_LEN] = "";
    XDATA   content_group_id;

    content_group_id.data = (XUCHAR *)content_group_str;
    content_group_id.length = 0;

    /* Reset E_XCATALOG_PROP_GROUP_ID data */
    stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_GROUP_ID,(XCDATA *)&content_group_id,XFALSE);
    XERR_GO(stat == X_OK);

    /* On Roll-forwarding from field image
     * (xtvVersion < XTV_CATALOG_VERSION_PDL_CONTENT_GROUP_ID), the content id
     * field (E_XCATALOG_PROP_CONTENT_ID) was not set. Because the content id field introduced
     * newly on the CMDC server. So we are forming the content id from IP vod program id
     * ("program://<prog_id>") and update the E_XCATALOG_PROP_CONTENT_ID data if the macro
     * XTVSER_CONFIG_PROJECT_DBS_VIEWED_STATUS enabled, else
     * reset the E_XCATALOG_PROP_CONTENT_ID data */
#ifdef XTVSER_CONFIG_PROJECT_DBS_VIEWED_STATUS
    getContentIdFromIPVodProgId(cat_handle, prog_handle, &content_group_id);
#endif

    stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_ID,(XCDATA *)&content_group_id,XFALSE);
    XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;

    XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
        "finished: stat=%d\n", stat);

    return (stat);
}

PRVFUNC XSTATUS APPFUNC_UpdateDRMLicenseInfo(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_UpdateDRMLicenseInfo)

	XSTATUS			stat = X_ERROR;
	
	stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_LICENSE_BLOB_LENGTH,0,XFALSE);
	XERR_GO(stat == X_OK);
	
	stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_SUB_LICENSE_BLOB_LENGTH ,0,XTRUE);
	XERR_GO(stat == X_OK);


	 XDEBUG_EXIT_POINT;

	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
		
	return (stat);

}


PRVFUNC XSTATUS APPFUNC_UpdateFileNameLength(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_UpdateFileNameLength)

	XSTATUS			stat = XSTATUS_OK;
	XUCHAR file_name_str[XFILE_NAME_MAX_LEN];  
	
       stat = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name_str);
	XERR_GO(stat == X_OK);
	
       file_name_str[XFILE_NAME_MAX_LEN-1]='\0';
	   
	stat = XCATALOG_SetPropString(cat_handle, prog_handle,E_XCATALOG_PROP_FILE_NAME, file_name_str);
	XERR_GO(stat == X_OK);

	 XDEBUG_EXIT_POINT;

	 XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
		
	return (stat);

}

PRVFUNC XSTATUS APPFUNC_UpdateEstFileds(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_UpdateEstFileds)
	XSTATUS			stat = XSTATUS_OK;

    stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PURCHASED_OFFER_TYPE ,0,XTRUE);
    XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;

    XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,"finished: stat=%d\n", stat);

    return (stat);

}

PRVFUNC XSTATUS APPFUNC_UpdateEstOffer(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_UpdateEstOffer)
	XSTATUS			stat = XSTATUS_OK;

    stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_EST_OFFER, XFALSE, XTRUE);
    XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;

    XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,"finished: stat=%d\n", stat);

    return (stat);
}


PRVFUNC XSTATUS APPFUNC_UpdateContentEncryptionType(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(APPFUNC_UpdateContentEncryptionType)
	XSTATUS			stat = XSTATUS_OK;

    stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE,XCONTENT_ENCRYPTION_TYPE_CA,XTRUE);
    XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;

    XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,"finished: stat=%d\n", stat);

    return (stat);

}

PRVFUNC XSTATUS APPFUNC_Update_PT_expiry_time(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_Update_PT_expiry_time)

	XSTATUS			stat = X_OK;
	
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	XULONG  current_booking_type;

	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, &current_booking_type);
	XERR_OK_AB(stat);

	if(current_booking_type == F_XBOOKING_TYPE_CSER)
	{
		stat = CATALOG_SetPTExpirationTime(cat_handle, prog_handle);
		XERR_OK_AB(stat);
	}
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

	XDEBUG_EXIT_POINT;
	return (stat);
}

PRVFUNC XSTATUS APPFUNC_Update_PT_guard_time(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_Update_PT_guard_time)

	XSTATUS			stat = X_OK;
	
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	XULONG  current_booking_type;
	XEVENT_STATUS ev_status;

	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, &current_booking_type);
	XERR_OK_AB(stat);

	//printf("APPFUNC_Update_PT_guard_time=> ProgHndl[%d], BookingType[0x%x]\n", prog_handle, current_booking_type);

	if(current_booking_type == F_XBOOKING_TYPE_CSER)
	{
	    stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&ev_status);
		XERR_OK_AB(stat);
		
		if(ev_status == E_XEVENT_STAT_RECORD)
		{
			E_INTERNAL_REC rec_stat = E_INTERNAL_REC_NONE;	/*record stat*/

			stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *)&rec_stat);
			XERR_OK_AB(stat);

			if(rec_stat == E_INTERNAL_REC_TO_RECORD)
			{
				stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_IS_ENABLE_GT_USE, XTRUE);
				//printf("APPFUNC_Update_PT_guard_time=> ProgHndl[%d], setting GT on\n", prog_handle);
			}
		}
	}
#if 0	
	{
		XSIGNUP_LIST_HANDLE xsignup_catalog_hndl;
		XSIGNUP_HANDLE signup_hndl;
		XSIGNUP_HANDLE new_signup_hndl;
		XULONG signup_prop_type = 0;
		
        stat = XSIGNUP_Open(&xsignup_catalog_hndl, "roll_forward");
		//printf("APPFUNC_Update_PT_guard_time=> opening signup stat %d\n", stat);
		XERR_OK_AB(stat);

		stat = XSIGNUP_FindFirst(xsignup_catalog_hndl, &signup_hndl);
		//printf("APPFUNC_Update_PT_guard_time=> xsignup_hndl_first 0x%x stat %d\n", signup_hndl, stat);

		while(stat == XSTATUS_OK)
		{
            stat = XSIGNUP_GetPropNumber(xsignup_catalog_hndl, signup_hndl, E_XSIGNUP_PROP_TYPE, &signup_prop_type);

			if(signup_prop_type & F_XBOOKING_TYPE_CSER)
			{
				stat = XSIGNUP_SetPropBool(xsignup_catalog_hndl, signup_hndl,E_XSIGNUP_PROP_IS_GUARD_TIME_ON, XTRUE);
				//printf("APPFUNC_Update_PT_guard_time=> SignUpHndl[%d], setting GT on\n", signup_hndl);
				XERR_OK_AB(stat);
			}
			stat = XSIGNUP_FindNext (xsignup_catalog_hndl, signup_hndl,&new_signup_hndl);
			//printf("APPFUNC_Update_PT_guard_time=> xsignup_hndl_next 0x%x\n", new_signup_hndl);
			signup_hndl = new_signup_hndl;
		}

		stat = XSIGNUP_Close(xsignup_catalog_hndl);
		//printf("APPFUNC_Update_PT_guard_time=> closing signup stat %d\n", stat);
		XERR_OK_AB(stat);
	}
#endif
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

	XDEBUG_EXIT_POINT;
	return (stat);
}

PRVFUNC XSTATUS APPFUNC_Update_content_instance_id(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{

	XDEBUG_DEFINE_FUNC(APPFUNC_Update_content_instance_id)

	XSTATUS			stat = X_ERROR;
	XUCHAR 	content_group_str[] = "";
	XDATA content_group_id;
	content_group_id.data = (XUCHAR *)content_group_str;
	content_group_id.length = 0;	
	stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_INSTANCE_ID,(XCDATA *)&content_group_id,XFALSE);
	XERR_GO(stat == X_OK);
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_INSTANCE_ID_LENGTH,0,XFALSE);
        XERR_GO(stat == X_OK);
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"finished: stat=%d\n", stat);
	return (stat);
}


/* @Description:
Issue: Already purchased VOD content after roll forward cannot be viewed. This is because STB is taking
       catalog E_XCATALOG_PROP_GROUP_ID in place of E_XCATALOG_PROP_VIEWED_STATUS. The issue is only for
       the DBS box types dspab1, dspab2, dszpb3 & dszuc4. So the compilation flag  
       XTVSER_CONFIG_PROJECT_DBS_VIEWED_STATUS is defined for these box types.

Resolution:After roll forward, need to replace the catalog property data present in the location 
       of E_XCATALOG_PROP_GROUP_ID with E_XCATALOG_PROP_VIEWED_STATUS.The fix is done for that. */
#ifdef XTVSER_CONFIG_PROJECT_DBS_VIEWED_STATUS
PRVFUNC XSTATUS APPFUNC_UpdateViewedStatus(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{

    XDEBUG_DEFINE_FUNC(APPFUNC_UpdateViewedStatus)

    XSTATUS stat = X_ERROR;
    XUCHAR  content_group_str[XCATALOG_MAX_VIEWD_STATUS_LEN];
    XDATA   content_group_id;

    content_group_id.data = (XUCHAR *)content_group_str;
    content_group_id.length = XCATALOG_MAX_VIEWD_STATUS_LEN;      
    memset(content_group_str, 0, XCATALOG_MAX_VIEWD_STATUS_LEN);

    stat = XINFO_Read_Prop_Data(cat_handle, prog_handle, E_XCATALOG_PROP_GROUP_ID, (XCDATA *)&content_group_id);
    XERR_GO(stat == X_OK);

    stat = XINFO_Write_Prop_Data(cat_handle, prog_handle, E_XCATALOG_PROP_VIEWED_STATUS, (XDATA *) &content_group_id);
    XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;
    XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
                  "finished: stat=%d\n", stat);

    return (stat);
}
#endif /* XTVSER_CONFIG_PROJECT_DBS_VIEWED_STATUS */

/* @Description:
Issue: For trancoding audio language support, we have extended the profile id and program id blob from 
       3 to 30bytes and newly added audio language 0 to 90bytes. Extended memories is initialized by 
       0 in roll forward case while code expects FF for invalid profile id.
       To support Transcoding duplication validation and new transcoding addition in old recorded 
       contents defualt value FF is set. XTRANSCODE_PROGRAM_ID_LIST default value is 0 which is expected

Resolution:Checked for profile id 0(which is also invalid), which is replaced to FF */
PRVFUNC XSTATUS APPFUNC_UpdateProfileId(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(APPFUNC_UpdateProfileId)

    XTRANSCODE_PROFILE_ID_LIST src_profile_id = {{0,}};
    XSTATUS stat = X_ERROR;
    XDATA   src_data_id;
    XUSHORT i;

    src_data_id.data = (XUCHAR*)&src_profile_id;
    src_data_id.length = sizeof(src_profile_id);

    stat = XINFO_Read_Prop_Data(cat_handle, prog_handle, E_XCATALOG_PROP_TRANSCODE_BOOKING_PROFILES, (XDATA *)&src_data_id);
    XERR_GO(stat == X_OK);

    for(i = 0; i < XCATALOG_MAX_TRANS_PROFILE_IDS; ++i)
    {
        if(0 == src_profile_id.TransProfileId[i])
        {
            src_profile_id.TransProfileId[i] = XPROFILE_ID_ILLEGAL;
        }
    }

    stat = XINFO_Write_Prop_Data(cat_handle, prog_handle, E_XCATALOG_PROP_TRANSCODE_BOOKING_PROFILES, (XDATA *)&src_data_id);
    XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;
    return (stat);
}

PRVFUNC XSTATUS APPFUNC_UpdateParentGroupProperties(XCATHANDLE cat_handle, XPROGHANDLE prog_handle){
    XDEBUG_DEFINE_FUNC(APPFUNC_UpdateParentGroupProperties)

    XSTATUS  stat = X_ERROR;
    XUCHAR   content_parent_group_str[] = "";
    XDATA    content_parent_group_id;

    content_parent_group_id.data = (XUCHAR *)content_parent_group_str;
    content_parent_group_id.length = 0;
    stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PARENT_GROUP_ID,(XCDATA *)&content_parent_group_id,XFALSE);
    XERR_GO(stat == X_OK);
    stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PARENT_GROUP_ID_LENGTH,0,XFALSE);
    XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;
    XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,"finished: stat=%d\n", stat);
    return (stat);
}

PRVFUNC XSTATUS APPFUNC_UpdateContentSkipOffsets(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(APPFUNC_UpdateContentSkipOffsets)

    XSTATUS  stat = X_ERROR;
    XUCHAR   content_skip_offsets[XCATALOG_MAX_CONTENT_SKIP_OFFSETS_LEN] = {0xff};
    XDATA    content_skip_offsets_info;

    content_skip_offsets_info.data = (XUCHAR *)content_skip_offsets;
    content_skip_offsets_info.length = XCATALOG_MAX_CONTENT_SKIP_OFFSETS_LEN;

    stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_SKIP_OFFSETS,(XCDATA *)&content_skip_offsets,XFALSE);
    XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;

    XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,"finished: stat=%d\n", stat);

    return (stat);
}

PRVFUNC XSTATUS APPFUNC_UpdateArchiveContent(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(APPFUNC_UpdateArchiveContent)
    XSTATUS         stat = XSTATUS_OK;

    stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_ARCHIVE_CONTENT, (XULONG)E_XARCHIVE_STATE_UNDEF, XTRUE);
    XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;
    XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,"finished: stat=%d\n", stat);
    return (stat);
}

PRVFUNC XSTATUS APPFUNC_UpdateAdSmartContent(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(APPFUNC_UpdateAdSmartContent)
    XSTATUS         stat = XSTATUS_OK;
	XI64 pts_val;
    XI64SetLong(&pts_val,0,0);

    stat = CATALOG_SetPropXI64Internal(cat_handle,prog_handle,E_XCATALOG_PROP_AD_INPTS,&pts_val,XFALSE);

    XERR_GO(stat == X_OK);

   stat = CATALOG_SetPropXI64Internal(cat_handle, prog_handle, E_XCATALOG_PROP_AD_OUTPTS, &pts_val, XFALSE);
    XERR_GO(stat == X_OK);

    stat = CATALOG_SetPropXI64Internal(cat_handle, prog_handle, E_XCATALOG_PROP_AD_DURATION, &pts_val, XFALSE);
    XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;
    XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,"finished: stat=%d\n", stat);
    return (stat);
}
#endif /* _APP_FUNC_C_ */
