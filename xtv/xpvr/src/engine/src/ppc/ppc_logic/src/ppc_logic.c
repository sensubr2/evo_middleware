#include "pvr_common.h"
#include "pvr_utils.h"
#include "xinfo.h"
#include "ctlg.h"
#include "xi64api.h"
#include "meta_def.h"
#include "meta_srv.h"
#include "impexp.h"
#include "import_tracker.h"
#include "ppc.h"
#include "ppc_types.h"
#include "ppc_source_key.h"
#include "ppc_event_key.h"
#include "ppc_service.h"
#include "ppc_logic_interface.h"
#include "ppc_logic_types.h"
#include "ppc_pbag.h"
#include "pvr.h"
#include "pvr_meta_utils.h"
#ifdef XTVSER_FEATURE_PMON_ON
#include "pmon_perf.h"
#endif

/*****************************************************************************\
  Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PPC_LOGIC", PVR)

/*#define 	ENABLE_BITRATE_MONITORING_UNTIL_DOWNLOAD_COMPLETE*/
#define 	ERROR_OFFSET_DURATION	(2000)


/****************************/
/* Content Decision Support */
/****************************/

/*
 *  Data to input into the "algorithm" that the PPC service
 *  uses to decide if there is "enough content".
 *  Legend:
 *  ------------------------------------------------------
 *  "DPP" - desired play point.
 *  "Tr"  - required content on disk past the DPP.
 *  "Tf"  - required future content on disk past the DPP.
 *  "FDP" - final download point.
 *  "TRP" - target resident point
 *  "TFP" - target future point
 *  "CDP" - current download point.
 *  "CDR" - current download rate.
 */

typedef struct _PPC_LOGIC_DECISION_INPUTS {
	/* Pbag inputs */
	XDURATION		DesiredPlayPoint_MSec;			/* "DPP" */
	XDURATION		MinPlayDuration_MSec;			/* Tr */
	XDURATION		MinPlayFutureDuration_MSec;		/* Tf */

	/* File size: from XCATALOG */
	XI64			Final_download_size_Bytes;		/* "FDP" */

	/* Metadata-supplied values */
	XI64			TargetResident_Bytes;			/* "TRP: Time2Bytes(DPP+Tr)" */
	XI64			TargetFuture_Bytes;			/* "TFP: Time2Bytes(DPP+Tf)" */

	/* Current disk content */
	XI64			DownloadPoint_Bytes;			/* "CDP" */

	/* Expected download rate */
	XI64			DownloadRate_BPMS;				/* "CDR" */

	/* Play rate */
	XI64			PlayRate_BPMS;

	IMPEXP_CONT_STATE	ContentImportState;

} PPC_LOGIC_DECISION_INPUTS;

#define MIN(__value, __limit) ((__value) <= (__limit) ? (__value) : (__limit))

#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif

PRVFUNC XSTATUS PpcLogicEvaluateIsOkToPlay(
					PPC_SOURCE_KEY					source_key,
					PBAG_HANDLE						pbag_handle,
					PPC_LOGIC_DECISION_INPUTS		input,
					PPC_STATE						*pState);

PRVFUNC XSTATUS PpcLogicCheckFutureBuffer(
					PPC_LOGIC_DECISION_INPUTS		*pInput,
					PPC_STATE						*pState);

PRVFUNC XBOOL	PpcLogicDoesPlaybackHitDownloadTooSoon(
					PPC_LOGIC_DECISION_INPUTS		*pInput);

PRVFUNC void	PpcLogicCalcExpectedDownloadSize(
					_in_  PPC_LOGIC_DECISION_INPUTS	*pInput,
					_out_ XI64					*pExpected_size_Bytes);

PRVFUNC XSTATUS PpcLogicGetInputs(
					XCATHANDLE						cat_handle,
					XPROGHANDLE						prog_handle,
					PBAG_HANDLE						pbag_handle,
					PPC_SOURCE_KEY					source_key,
					PPC_LOGIC_PRIVATE_DATA			*pPrivate_data,
					PPC_LOGIC_DECISION_INPUTS		*pInput);

PRVFUNC void	PpcLogicGetDownloadRate(
					IMPEXP_CONT_STATE				content_import_state,
					XDURATION						minDownloadDuration_ms,
					IMPORT_PROGRESS_DATA			*pImport_progress,
					XI64							*pDownloadRate_BPMS,
					PPC_LOGIC_PRIVATE_DATA	*pPrivate_data);

PRVFUNC void	PpcLogicEstimateDownloadRate(
					IMPORT_PROGRESS_DATA			*pImport_progress,
					XI64							*pDownloadRate_BPMS,
					XDURATION minDownloadDuration_ms,
					PPC_LOGIC_PRIVATE_DATA	*pPrivate_data);

PRVFUNC XSTATUS PpcLogicDetermineFileSizeBytes(
					XCATHANDLE						cat_handle,
					XPROGHANDLE						prog_handle,
					IMPEXP_CONT_STATE				content_import_state,
					XI64							*pImport_progress_file_byte_count,
					XI64							*pSizeBytes);

PRVFUNC XSTATUS PpcLogicGetFileSizeKbFromDisk(
					XCATHANDLE						cat_handle,
					XPROGHANDLE						prog_handle,
					XULONG							*sizeKBytes);

PRVFUNC XSTATUS	PpcLogicGetFinalContentSizeBytes(
					XCATHANDLE						cat_handle,
					XPROGHANDLE						prog_handle,
					XI64							*pFinal_download_size_Bytes);

PRVFUNC XSTATUS PpcLogicSetResidentTargetPoint(
					META_SESSION					      meta_session,
					PPC_LOGIC_PRIVATE_DATA			*pPrivate_data,
					PPC_LOGIC_DECISION_INPUTS		*pInput);

PRVFUNC XSTATUS PpcLogicSetFutureTargetPoint(
					META_SESSION					      meta_session,
					PPC_LOGIC_PRIVATE_DATA			*pPrivate_data,
					PPC_LOGIC_DECISION_INPUTS		*pInput);

PRVFUNC XSTATUS PpcLogicOpenMetaSession(
					XCATHANDLE						cat_handle,
					XPROGHANDLE						prog_handle,
					META_SESSION					*pMeta_session);

PRVFUNC XSTATUS PpcLogicGetMetadataImportState(
					XCATHANDLE						cat_handle,
					XPROGHANDLE						prog_handle,
					IMPEXP_MD_STATE					*pMetadata_import_state);

PRVFUNC XSTATUS PpcLogicGetContentImportState(
					XCATHANDLE						cat_handle,
					XPROGHANDLE						prog_handle,
					IMPEXP_CONT_STATE				*pContent_import_state);

PRVFUNC XBOOL	PpcLogicProgramIsFitForPPC(
					XCATHANDLE						cat_handle,
					XPROGHANDLE						prog_handle);

PRVFUNC XBOOL	PpcLogicIsMetadataDownloadComplete(
					XCATHANDLE						cat_handle,
					XPROGHANDLE						prog_handle);

PRVFUNC XBOOL PpcLogicIsFinalContentSizeAvailable(
					XCATHANDLE cat_handle,
					XPROGHANDLE prog_handle);

PRVFUNC XSTATUS PpcLogicSendPlaybackPossibleMonitorEvent(
					PPC_SERVICE_ID							service_id,
					PPC_SOURCE_KEY							source_key,
					XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE	state);

PRVFUNC XSTATUS PpcLogicResetPrivateData(
					PPC_LOGIC_PRIVATE_DATA	*pPrivate_data);

#ifdef API_USED


PRVFUNC void PpcLogicGetIndexToStoreBitrates(
							_in_ PPC_LOGIC_PRIVATE_DATA	*pPrivate_data,
							_in_ XULONG maxentries,_out_ XUSHORT *indexes);
#endif
PRVFUNC XSTATUS PpcLogicEvaluateTimeForPBNotification (
									PPC_LOGIC_DECISION_INPUTS	input,
									PPC_LOGIC_PRIVATE_DATA		*pPrivate_data,
									XULONG						PbTimeInMs,
									XDURATION						*TimeForPBInMs);
PRVFUNC XSTATUS PpcLogicEvaluateTimeFor_PreTR_PBNotification (
									PPC_LOGIC_DECISION_INPUTS	input,
									PPC_LOGIC_PRIVATE_DATA		*pPrivate_data,
									XDURATION				    *TimeForPBInMs);



/*----------------------------------------------------------------------------*/

static PPC_SERVICE_ID import_monitor_service_id	= PPC_SERVICE_ID_ILLEGAL;

/* Calculation-support Values */
static PPC_LOGIC_PRIVATE_DATA initial_private_data;

/*----------------------------------------------------------------------------*/
/* This function name is a hard-coded API in the PPC Framework.   */
PUBFUNC XSTATUS PpcLogic_Initialize()
/*!<
  \Description:
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PpcLogic_Initialize")
	XSTATUS stat = X_OK;
	/*
	 * Initial user data for Import Monitors indicates
	 * that no message has been sent to clients and that
	 * metadata values haven't been retrieved.
	 *
	 * NOTE: This data is used during PPC Queries as well.
	 */
  PpcLogicResetPrivateData (&initial_private_data);


	/*
	 * Register the download monitor service to receive EPG requests,
	 * and import listener updates.
	 */
	stat = PpcSVC_RegisterService(
					PPC_SOURCE_REQUEST | PPC_SOURCE_IMPORT_LISTENER,
					PPC_SOURCE_EVENT_REQUEST_START_TRANSFER_MONITOR,/* Start event */
					PPC_SOURCE_EVENT_REQUEST_STOP_TRANSFER_MONITOR,	/* Stop event */
					initial_private_data,
					&import_monitor_service_id);
	return stat;
}

/*----------------------------------------------------------------------------*/
/* This function name is hard-coded in the PPC Framework.   */
PUBFUNC XSTATUS PpcLogic_Terminate()
/*!<
  \Description:
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PpcLogic_Terminate")
	XSTATUS stat = X_OK;
	stat =  PpcSVC_UnregisterAllServices();
	return stat;
}

/*********************************************************/
/*						  Source Key Generation			 */
/*********************************************************/

/*
 * In this project (PDL), all event source key information is found
 * in the messages. It is conceivable in the future that
 * some of the source key information would have to come from
 * a lookup here in this logic function. Example: Some play messages
 * contain an xcon, but no prog Id, so prog Id would need to
 * be retrieved from the play module.
 */
PUBFUNC XSTATUS PpcLogic_GetEventSourceKey(
					PPC_SERVICE_ID	service_id,
					PPC_EVENT_KEY	event_key,
					PPC_SOURCE_KEY	*pSource_key)
{
	XDEBUG_DEFINE_FUNC("PpcLogic_GetEventSourceKey")
	XSTATUS stat = X_OK;
	XPROGRAM_ID			prog_id			= XPROGRAM_ID_ILLEGAL;
	PPC_MONITOR_HANDLE	monitor_handle	= PPC_MONITOR_HANDLE_ILLEGAL;

	UNUSED_ARG(service_id)

	switch(event_key.source_event) {
		/* Import Listener Events */
		case PPC_SOURCE_EVENT_IMPORT_LISTENER_TRANSFER_STARTED:
			prog_id = PpcEventKey_GetProgId(event_key);
			break;
		case PPC_SOURCE_EVENT_IMPORT_LISTENER_TRANSFER_STOPPED:
			prog_id = PpcEventKey_GetProgId(event_key);
			break;
		case PPC_SOURCE_EVENT_IMPORT_LISTENER_TRANSFER_PROGRESS:
			prog_id = PpcEventKey_GetProgId(event_key);
			break;

		/* PPC Request Source events */
		case PPC_SOURCE_EVENT_REQUEST_START_TRANSFER_MONITOR:
			monitor_handle = PpcEventKey_GetPpcMonitorHandle(event_key);
			prog_id		   = PpcEventKey_GetProgId(event_key);
			break;

		case PPC_SOURCE_EVENT_REQUEST_STOP_TRANSFER_MONITOR:
			monitor_handle = PpcEventKey_GetPpcMonitorHandle(event_key);
			break;

		default:
			stat = PPC_ERR_NOT_IMPLEMENTED;
			break;
	}

	PpcSourceKey_KeyInit(pSource_key);
	if (stat == X_OK) {
		PpcSourceKey_SetProgId(pSource_key, prog_id);
		PpcSourceKey_SetMonitorHandle(pSource_key, monitor_handle);
	}

	return stat;
}

/*********************************************************/
/*						  Evaluation					 */
/*********************************************************/

/* This function name is hard-coded in the PPC Framework.   */
PUBFUNC XSTATUS PpcLogic_Evaluate(
					PPC_SERVICE_ID	service_id,
					PPC_SOURCE_KEY	source_key,
					PBAG_HANDLE		pbag_handle,
					XBOOL			*pRemove)
{
	XDEBUG_DEFINE_FUNC("PpcLogic_Evaluate")
	XSTATUS						stat		= X_OK;
	XSTATUS						handle_stat = X_ERROR;
	XCATHANDLE					cat_handle;
	XPROGHANDLE					prog_handle;
	XDURATION					PbTimeInMs;
	XDURATION					readyforpbinMs;
	PPC_LOGIC_DECISION_INPUTS	input;
	PPC_LOGIC_PRIVATE_DATA		private_data;
	PPC_SOURCE_EVENT			event;
	PPC_STATE					state;
	XULONG						Duration;
	XDURATION				    pbTime;
    XDURATION		            pMinDownloadDuration;
    XDURATION                   TimeSinceStart;
    IMPORT_PROGRESS_DATA	    import_progress;
    XI64	                    RemainingData;
    XDURATION                   pre_TR_pbTime;
    UNUSED_ARG(PbTimeInMs)
    UNUSED_ARG(readyforpbinMs)
    UNUSED_ARG(Duration)
	if (service_id == import_monitor_service_id) {
		PpcSVC_GetPrivateData(service_id, source_key, &private_data);

	#ifndef ENABLE_BITRATE_MONITORING_UNTIL_DOWNLOAD_COMPLETE
	if ( private_data.message_sent == XFALSE )
       #endif
       	{
		      XPVR_STAT_GO( PVR_GetCatalogHandle (&cat_handle) );

			XPVR_STAT_GO( handle_stat = XCATALOG_FindById (cat_handle, &prog_handle,
								PpcSourceKey_GetProgId(source_key)) );

			/*
			 * Metadata comes before content. If it's not there, there is "not enough".
			 * Also, final content size is only available once content download initializes
			 * for the first time.  Before then, it's "NOT ENOUGH CONTENT".
			 */
			if (PpcLogicIsMetadataDownloadComplete(cat_handle, prog_handle) &&
				PpcLogicIsFinalContentSizeAvailable(cat_handle, prog_handle)) {

				/* If any inputs are not available, finish. */
				XPVR_STAT_GO( PpcLogicGetInputs(
									cat_handle,
									prog_handle,
									pbag_handle,
									source_key,
									&private_data,
									&input) );

				PpcLogicEvaluateIsOkToPlay(
						source_key, pbag_handle, input, &state);

				if((state==PPC_STATE_NOT_ENOUGH_CONTENT)||(state==PPC_STATE_PRE_T0) || (state==PPC_STATE_PRE_TR))
				{
					XDEBUG_LOW_REPORT_0(0u,
						"Since content is not enough calling PpcLogicEvaluateTimeForPBNotification");

					XDEBUG_LOW_REPORT_0(0u," Since content is not enough calling PpcLogicEvaluateTimeForPBNotification\n" );

					if(stat==X_OK)
					{
						stat = PpcLogicEvaluateTimeForPBNotification(
														input,
														&private_data,
														(XDURATION)input.MinPlayFutureDuration_MSec,
														&pbTime );
                     }
                    /*
                     * current_time is time since the start of download
                     *
                     * if ((current_ime+remaining_time) < T0 )
                     *      remaining_time = T0 - current_time
                     * otherwise
                     *      remaining_time no change
                     */
                    (void) ImportTracker_GetProgress(PpcSourceKey_GetProgId(source_key), &import_progress);
                    if((state==PPC_STATE_PRE_T0)||(state == PPC_STATE_PRE_TR))
                    {
                        XDEBUG_LOW_REPORT_1 (0u,"T0 is not reached yet.state  = %d",state);
                        TimeSinceStart = (import_progress.Curr_time_stamp -import_progress.First_time_stamp);

                        XPVR_STAT_GO( PPC_PlaybackPossible_Pbag_GetAll(pbag_handle,
						    XNULL,
						    XNULL,
						    XNULL,
						    XNULL,
						    XNULL,
						    &pMinDownloadDuration) );
                        PpcLogicEvaluateTimeFor_PreTR_PBNotification(input,
                                                                       &private_data,
                                                                       &pre_TR_pbTime);

                        XDEBUG_LOW_REPORT_4 (0u,
                                "TimeSinceStart:%d pbTime:%d T0:%d Pre_TR_pbTime:%d",
                                TimeSinceStart,
                                pbTime,
                                pMinDownloadDuration,
                                pre_TR_pbTime);


                        if((TimeSinceStart+pbTime)< pMinDownloadDuration)
                        {
                            if((pMinDownloadDuration - TimeSinceStart) <= pre_TR_pbTime)
                            {
                                private_data.TimeOfPBNotification = pre_TR_pbTime;
                            XDEBUG_LOW_REPORT_1 (0u, "TimeforPB:%d", private_data.TimeOfPBNotification );
                        }
                        else
                        {
                                private_data.TimeOfPBNotification = pMinDownloadDuration - TimeSinceStart;
                            XDEBUG_LOW_REPORT_1 (0u, "TimeforPB:%d", private_data.TimeOfPBNotification );
                        }
                    }
                        else
                        {   if(pbTime <= pre_TR_pbTime)
                    {

                         private_data.TimeOfPBNotification = (XDURATION)pre_TR_pbTime;
                                XDEBUG_LOW_REPORT_1 (0u, " pre_TR_pbTime = TimeforPB:%d", private_data.TimeOfPBNotification );
                            }
                            else
                            {
						private_data.TimeOfPBNotification = (XDURATION)pbTime;
                                XDEBUG_LOW_REPORT_1 (0u, " pbTime = TimeforPB:%d", private_data.TimeOfPBNotification );
                            }

                        }
                    }
                    else
                    {
                        XDEBUG_LOW_REPORT_1 (0u, "T0 crossed. pbTime:%d", pbTime );

                        private_data.TimeOfPBNotification = (XDURATION)pbTime;
					}

					state = PPC_STATE_NOT_ENOUGH_CONTENT;

					if(private_data.TimeOfPBNotification!=XDURATION_MAX)
					{
						XDEBUG_LOW_REPORT_1 ( 0u, "TimeForPBNotification : %d", private_data.TimeOfPBNotification / 1000 );
					}
					else
					{
						XDEBUG_LOW_REPORT_1 ( 0u, "TimeForPBNotification : 0x%x", private_data.TimeOfPBNotification );
					}

				}
				else
				{
					XDEBUG_LOW_REPORT_0 ( 0u, "MYDEBUG=> Enough content received. Playback can be started" );
					private_data.TimeOfPBNotification = XDURATION_MAX;
				}

			}
			else
			{
				state = PPC_STATE_NOT_ENOUGH_CONTENT;
			}
      XDEBUG_HIGH_REPORT_2(0u,"Current state for prog_id =%d is %d",PpcSourceKey_GetProgId(source_key),state);
	  #ifdef ENABLE_BITRATE_MONITORING_UNTIL_DOWNLOAD_COMPLETE
			if ( private_data.message_sent == XFALSE )
	  #endif
	  		{
			/* Send any required message to clients. */
			if (state == PPC_STATE_ENOUGH_CONTENT) {
				/*
				 * Note: Send "ENOUGH_CONTENT" even if the triggering
				 * event is "DOWNLOAD_STOPPED" (because
				 * there is, nevertheless, enough content.)
				 */
				PpcLogicSendPlaybackPossibleMonitorEvent(
					service_id,
					source_key,
					XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ENOUGH_CONTENT_TO_PLAY);

				XDEBUG_HIGH_REPORT_0(0u,"ENOUGH_CONTENT_TO_PLAY Notification posted" );
				/* Indicate that "message has been sent." */
				private_data.message_sent = XTRUE;

			} else {
				PpcSVC_GetLastEvent(service_id, source_key, &event);
				if (event == PPC_SOURCE_EVENT_IMPORT_LISTENER_TRANSFER_STOPPED) {
					PpcLogicSendPlaybackPossibleMonitorEvent(
						service_id,
						source_key,
						XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_DOWNLOAD_STOPPED);

					XDEBUG_HIGH_REPORT_0(0u,"ENOUGH_CONTENT_TO_PLAY Notification posted" );

					/* Indicate that "message has been sent." */
					private_data.message_sent = XTRUE;
				}
			}
	  	}
			/*
			 * Set update since private data may have been updated in
			 * PpcLogicGetInputs or when the message is sent, above.
			 */
			PpcSVC_SetPrivateData(service_id, source_key, private_data);

		}
	} else {
		XDEBUG_LOW_REPORT_1(0u,"Unknown service id: %lu\n", service_id);
		XDEBUG_ASSERT(0);
	}

XPVR_EXIT_POINT;

	if (handle_stat == X_OK)
		XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
	/*
	 * In PDL "import monitor service", explicit removal is required by EPG call.
	 * Therefore, set automatic removal flag to XFALSE so that PpcSVC will continue
	 * to monitor, even though it will never send another message to the EPG.
	 */
	*pRemove = XFALSE;

	return stat;
}

/*----------------------------------------------------------------------------*/

/* This function name is hard-coded in the PPC Framework.   */
PUBFUNC XSTATUS PpcLogic_StateQuery(
					PPC_STATE_QUERY state_query,
					PPC_SOURCE_KEY source_key,
					PBAG_HANDLE pbag_handle,
					PPC_STATE *pState)
{
	XDEBUG_DEFINE_FUNC("PpcLogic_StateQuery")
	XSTATUS						stat		= X_OK;
	XSTATUS						handle_stat	= X_ERROR;

	XCATHANDLE					cat_handle	= XCATHANDLE_ILLEGAL;
	XPROGHANDLE					prog_handle = XPROGHANDLE_ILLEGAL;

	PPC_LOGIC_DECISION_INPUTS	input;

	switch (state_query) {
		/* "Is Playback Possible?" */
		case PPC_STATE_QUERY_ENOUGH_CONTENT_TO_PLAY:
			XPVR_STAT_GO( PVR_GetCatalogHandle (&cat_handle) );

			handle_stat = XCATALOG_FindById (cat_handle, &prog_handle,
								PpcSourceKey_GetProgId(source_key));

			/*
			 * Return appropriate error codes if program
			 * not found or improper for PPC.
			 */
			if (handle_stat != X_OK)
				XPVR_STAT_GO( PPC_ERR_NO_SUCH_PROG );

			if ( !PpcLogicProgramIsFitForPPC(cat_handle, prog_handle) )
				XPVR_STAT_GO( PPC_ERR_PROGRAM_NOT_SUPPORTED );

			if (PpcLogicIsMetadataDownloadComplete(cat_handle, prog_handle) &&
				PpcLogicIsFinalContentSizeAvailable(cat_handle, prog_handle))
			{
        stat = PpcLogicResetPrivateData (&initial_private_data);
				stat = PpcLogicGetInputs(
							cat_handle,
							prog_handle,
							pbag_handle,
							source_key,
							&initial_private_data,
							&input);

				if (stat == X_OK) {
					PpcLogicEvaluateIsOkToPlay(source_key, pbag_handle, input, pState);
                    if((*pState == PPC_STATE_PRE_T0)||(*pState == PPC_STATE_PRE_TR))
                                     *pState = PPC_STATE_NOT_ENOUGH_CONTENT;
				}
			} else {
				/* If metadata not finished, then content isn't ready */
				*pState = PPC_STATE_NOT_ENOUGH_CONTENT;
				stat = X_OK;
			}
			break;

		default:
			stat = X_ERROR;
			XDEBUG_ASSERT_ZERO("unknown state query");
	}

XPVR_EXIT_POINT;
	if (handle_stat == X_OK)
		XCATALOG_FreeProgramHandle(cat_handle, prog_handle);

	return stat;
}

/*----------------------------------------------------------------------------*/

/* This function name is hard-coded in the PPC Framework.   */
PUBFUNC XBOOL PpcLogic_ValidateStartEvent(
					_in_ PPC_SERVICE_ID				ppc_service_id,
					_in_ PPC_SOURCE_EVENT			ppc_source_event,
					_in_ PPC_SOURCE_KEY				source_key,
					_in_ PBAG_HANDLE				pbag_handle)
{
	XDEBUG_DEFINE_FUNC("PpcLogic_ValidateStartEvent")
	XSTATUS stat = X_OK;
	XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE mode =
			E_XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE_UNDEF;

	XPOSITION_OFFSET origin;		/* There is no invalid value. */
	XLONG			 position;		/* There is no invalid value. */
	XDURATION		 Tr;			/* There is no invalid value. */
	XDURATION		 Tf;			/* There is no invalid value. */
	XDURATION		 T0;			/* There is no invalid value. */

	UNUSED_ARG(ppc_service_id)
	UNUSED_ARG(ppc_source_event)
	UNUSED_ARG(source_key)

	/* For PPC, the EPG request is valid if the PBAG is valid... */

	/*
	 * Verify that all fields are set. The following function call
	 * returns "XSTATUS_NOT_INITIALIZED" if any field is not set.
	 */
	stat = PPC_PlaybackPossible_Pbag_GetAllSetItems(
		pbag_handle,
		&mode,		XNULL,
		&origin,	XNULL,
		&position,	XNULL,
		&Tr,		XNULL,
		&Tf,		XNULL,
		&T0,		XNULL);

	if (stat != X_OK) {
		XDEBUG_ASSERT_ZERO("Client didn't set all parameters in the PPC PBAG");
	} else {
		if (mode != E_XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE_USE_GIVEN_PARAMS) {
			XDEBUG_ERROR_1(0u,
				"Client using unsupported PPC Mode: %d", mode);
			XDEBUG_ERROR_1(0u,
				"Only E_XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE_USE_GIVEN_PARAMS (%d) supported",
				E_XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE_USE_GIVEN_PARAMS);

			stat = XSTATUS_NOT_SUPPORTED;
		}

		if (origin != XPOSITION_OFFSET_START) {
			XDEBUG_ERROR_1(0u,
				"Client using unsupported XPOSITION_OFFSET: %d", origin);
			XDEBUG_ERROR_1(0u,
				"Only XPOSITION_OFFSET_START (%d) supported",
				XPOSITION_OFFSET_START);

			stat = XSTATUS_NOT_SUPPORTED;
		}
	}
	XDEBUG_ASSERT (stat == X_OK);
	return (stat == X_OK);
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PpcLogic_GetTimeForReadyForPB (
					_in_ PPC_SOURCE_KEY		source_key,
					_in_ PPC_SERVICE_ID		service_id,
					_out_ XDURATION			*readyforpbinMs )
{
	XDEBUG_DEFINE_FUNC("PpcLogic_GetTimeForReadyForPB")
	XCATHANDLE					cat_handle;
	XPROGHANDLE					prog_handle;
	XSTATUS						handle_stat = X_ERROR;
	XSTATUS						stat=X_OK;
	XDURATION					PbTimeInMs = XDURATION_NULL;
	PPC_LOGIC_PRIVATE_DATA		private_data;

    UNUSED_ARG(PbTimeInMs)
	XPVR_STAT_GO( PVR_GetCatalogHandle (&cat_handle) );

	XDEBUG_LOW_REPORT_2(0u, "source_key %d, service_id %d", source_key, service_id );

	handle_stat = XCATALOG_FindById (cat_handle, &prog_handle,
						PpcSourceKey_GetProgId(source_key));

	/*
	 * Return appropriate error codes if program
	 * not found or improper for PPC.
	 */
	if(handle_stat != X_OK )
	{
		XPVR_STAT_GO( PPC_ERR_NO_SUCH_PROG );
	}

	if ( !PpcLogicProgramIsFitForPPC(cat_handle, prog_handle) )
		XPVR_STAT_GO( PPC_ERR_PROGRAM_NOT_SUPPORTED );

	if (PpcLogicIsMetadataDownloadComplete(cat_handle, prog_handle) &&
		PpcLogicIsFinalContentSizeAvailable(cat_handle, prog_handle))
	{
		stat = PpcSVC_GetPrivateData(service_id, source_key, &private_data);
		*readyforpbinMs=private_data.TimeOfPBNotification;
	}
	else
	{
		stat = XSTATUS_NOT_AVAILABLE;
	}



	XDEBUG_LOW_REPORT_4(0u,
		"source_key %d, service_id %d readyforpbinMs:%u stat %d",
		source_key,
		service_id,
		*readyforpbinMs,
		stat);

XPVR_EXIT_POINT;

	if (handle_stat == X_OK)
		XCATALOG_FreeProgramHandle(cat_handle, prog_handle);


	return stat;

}


/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PpcLogicEvaluateIsOkToPlay(
					PPC_SOURCE_KEY				source_key,
					PBAG_HANDLE					pbag_handle,
					PPC_LOGIC_DECISION_INPUTS	input,
					PPC_STATE					*pState)
{
	XDEBUG_DEFINE_FUNC("PpcLogicEvaluateIsOkToPlay")
	XSTATUS	stat = X_OK;
    IMPORT_PROGRESS_DATA    import_progress;
    XDURATION               pMinDownloadDuration;
    stat = PPC_PlaybackPossible_Pbag_GetAll(pbag_handle,
                            XNULL,                           /* Mode: Not used in the "logic". */
                            XNULL,                           /* Origin: only XOFFSET_START supported. */
                            XNULL,                           /* Position_in_ms */
                            XNULL,
                            XNULL,
                            &pMinDownloadDuration);


	if (stat == X_OK) {
        (void) ImportTracker_GetProgress(PpcSourceKey_GetProgId(source_key), &import_progress);

    XDEBUG_LOW_REPORT_4(0u," T0(%u) (Curr time - First Time Stamp) (%u)-(%u) = %u \n", pMinDownloadDuration, import_progress.Curr_time_stamp, import_progress.First_time_stamp,(import_progress.Curr_time_stamp - import_progress.First_time_stamp)/1000);
		/*
		 * If the content already on disk (download point) is at least the
		 * content required on disk (resident target point) AND the future
		 * content (future target point), then there is ENOUGH_CONTENT,
		 * even without a download in progress.
		 */
		if (XI64GE(&(input.DownloadPoint_Bytes), &(input.TargetResident_Bytes)))
		{
		    XDEBUG_LOW_REPORT_2(0u," Bytes Downloaded till now %s greater than Target Resident Bytes %s\n", XI64ToChar(&input.DownloadPoint_Bytes),XI64ToChar(&input.TargetResident_Bytes));

            if ((XI64GE(&(input.DownloadPoint_Bytes), &(input.TargetFuture_Bytes)))||(input.ContentImportState != E_IMPEXP_CONT_STATE_IMPORTING))
            {
				*pState = PPC_STATE_ENOUGH_CONTENT;
                XDEBUG_LOW_REPORT_2(0u," Bytes Downloaded till now %s greater than Target Future Bytes %s\n", XI64ToChar(&input.DownloadPoint_Bytes),XI64ToChar(&input.TargetFuture_Bytes));

			} else if( ((import_progress.Curr_time_stamp - import_progress.First_time_stamp) > pMinDownloadDuration))
			{
				/*
				 * Current buffer is sufficient, but need to check "future"
				 * target against the download.
				 */
				 XDEBUG_LOW_REPORT_0(0u,"Post T0 Future Buffer calculation");
				stat = PpcLogicCheckFutureBuffer(&input, pState);
			}
            else
            {
                   // Not required stat = PpcLogicCheckFutureBuffer(&input, pState);
                    XDEBUG_LOW_REPORT_0(0u,"Pre T0");
                    *pState = PPC_STATE_PRE_T0;

                }
		}
        else
        {
		           XDEBUG_LOW_REPORT_2(0u," Bytes Downloaded till now %s less than Target Resident Bytes %s\n", XI64ToChar(&input.DownloadPoint_Bytes),XI64ToChar(&input.TargetResident_Bytes));
		           if( ((import_progress.Curr_time_stamp - import_progress.First_time_stamp) > pMinDownloadDuration))
                    {
                         XDEBUG_LOW_REPORT_0(0u,"Setting Pre TR state");
			            *pState = PPC_STATE_PRE_TR;
		}
                   else
                    {
                        XDEBUG_LOW_REPORT_0(0u,"Setting Pre T0 state");
                    *pState = PPC_STATE_PRE_T0;
		}
		}
        XDEBUG_LOW_REPORT_1(0u,"State = %d",*pState);
	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PpcLogicCheckFutureBuffer(
					PPC_LOGIC_DECISION_INPUTS *pInput,
					PPC_STATE				  *pState)
{
	XDEBUG_DEFINE_FUNC("PpcLogicCheckFutureBuffer")
	/*
	 * Analyze the desired play position, the content on disk and content
	 * to be downloaded to determine if there is "ENOUGH CONTENT"
	 */
	if (PpcLogicDoesPlaybackHitDownloadTooSoon(pInput))
		*pState = PPC_STATE_NOT_ENOUGH_CONTENT;
	else
		*pState = PPC_STATE_ENOUGH_CONTENT;

	return X_OK;
}



/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL PpcLogicDoesPlaybackHitDownloadTooSoon(
			PPC_LOGIC_DECISION_INPUTS *pInput)
{
	XDEBUG_DEFINE_FUNC("PpcLogicDoesPlaybackHitDownloadTooSoon")
	XBOOL	result;
	XI64	ExpectedDownloadPoint_Bytes;

#ifndef XTVSER_CONFIG_PPC_DISABLE_BITRATE_BASED_ESTIMATION
	/*
	 * This calculation ignores variations in video compression in order for
	 * the algorithm to work efficiently. It also assumes that the bit rate
	 * will change with probability zero for the next Tf seconds.
	 */

	/*
	 * Calculate the content size predicted in Tf seconds.
	 */
	PpcLogicCalcExpectedDownloadSize(pInput, &ExpectedDownloadPoint_Bytes);

	/*
	 * Decide whether the predicted download size is large enough to support
	 * uninterrupted viewing for Tf seconds at the current download bit rate.
	 * Note: It is possible that, due to variations in video compression, the
	 * playback will catch up to the download in less than Tf seconds. However
	 * to verify this would require analysis of the content over the next
	 * Tf seconds of playback content and download content.
	 */
    if (XI64GE(&(ExpectedDownloadPoint_Bytes), &(pInput->TargetFuture_Bytes)))
#else
    /*Issue : When downloadRate < contentRate, consecutive playback doesn't play for Tf
              seconds consistently.
      Solution :  As per the ASTRO's requirement, during downloadRate < contentRate, we
                  wait till Tf bytes to download in the buffering page.
    */
    if (XI64GE(&(pInput->DownloadPoint_Bytes), &(pInput->TargetFuture_Bytes)))
#endif /*XTVSER_CONFIG_PPC_DISABLE_BITRATE_BASED_ESTIMATION */
		result = XFALSE;
	else
		result = XTRUE;

	return result;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void PpcLogicCalcExpectedDownloadSize(
				_in_  PPC_LOGIC_DECISION_INPUTS	*pInput,
				_out_ XI64					*pExpected_size_Bytes)
{

	XDEBUG_DEFINE_FUNC("PpcLogicCalcExpectedDownloadSize")
	XI64 Future_download_Bytes_XI64;
	XI64 MinPlayFutureDuration_MSec_XI64;
  XCHAR	expected_size_bytes[50];


	/*
	 * Expected size equals: "Current size" + "amount that will be downloaded in Tf
	 * seconds.", limited by the "final download size".
	 */


	/* Implement the following using 64-bit math
	 *	"Expected_size_Bytes" =
	 *		"DownloadPoint_Bytes" +
	 *		"MinPlayFutureDuration_MSec * DownloadRate_BPMS"
	 */

	/*
	 * Calculate how many bytes of content would be download in Tf time.
	 * Multiply "MinPlayFutureDuration_MSec * DownloadRate_BPMS"
	 */
	XI64SetLong(&MinPlayFutureDuration_MSec_XI64,
				0,
				(pInput->MinPlayFutureDuration_MSec - ERROR_OFFSET_DURATION));

	XI64Mul(&Future_download_Bytes_XI64,
		&MinPlayFutureDuration_MSec_XI64,
		&(pInput->DownloadRate_BPMS));

	/*
	 * Add the current bytes on disk.
	 * Add "DownloadPoint_Bytes" to the above result.
	 */

	XI64Add(pExpected_size_Bytes,
			&(pInput->DownloadPoint_Bytes),
			&Future_download_Bytes_XI64);

	/* Trim the expected value to the final download size, if too large. */

	if ( XI64GR(pExpected_size_Bytes,
				&(pInput->Final_download_size_Bytes)) ) {

		XI64Set(pExpected_size_Bytes,
			  &(pInput->Final_download_size_Bytes));
	}

  sprintf((char *)expected_size_bytes, "%s", XI64ToChar(pExpected_size_Bytes));
  XDEBUG_HIGH_REPORT_1(0u,"Expected download size in bytes =%s", expected_size_bytes);
	return;
}
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpcLogicGetInputs(
					XCATHANDLE				cat_handle,
					XPROGHANDLE				prog_handle,
					PBAG_HANDLE				pbag_handle,
					PPC_SOURCE_KEY			source_key,
					PPC_LOGIC_PRIVATE_DATA	*pPrivate_data,
					PPC_LOGIC_DECISION_INPUTS *pInput)
/*!<
  \Description: Gather inputs for PPC "decisions".

  \Parameters:
  \Returns: X_OK upon normal completion
			other error - in case of error, or if some data not available.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PpcLogicGetInputs")
	XSTATUS					stat						= X_OK;
	XSTATUS					meta_session_stat			= X_OK;


	IMPORT_PROGRESS_DATA	import_progress;

	XDURATION				minDownloadDuration_ms;

	META_SESSION			meta_session				= META_SESSION_INVALID;

	XI64					playback_duration;


	/* Retrieve PBAG inputs */
	XPVR_STAT_GO( PPC_PlaybackPossible_Pbag_GetAll(pbag_handle,
						XNULL,							 /* Mode: Not used in the "logic". */
						XNULL,							 /* Origin: only XOFFSET_START supported. */
						&pInput->DesiredPlayPoint_MSec, /* Position_in_ms */
						&pInput->MinPlayDuration_MSec,
						&pInput->MinPlayFutureDuration_MSec,
						&minDownloadDuration_ms) );

	/* Retrieve content transfer data. */
	/*
	 * (Ignore stat, since "import_progress" is zero'd in case of "no download".)
	 * Note: "no download" can occur either because IMPORT_CONT stat indicates so
	 * or because CTM stopped issuing progress reports (due to transfer stop,
	 * transfer complete, or error.
	 */
	(void) ImportTracker_GetProgress(PpcSourceKey_GetProgId(source_key), &import_progress);

	/* Get Import State from Catalog */
	PpcLogicGetContentImportState(
			cat_handle,
			prog_handle,
			&pInput->ContentImportState);

	/*
	 * Use Import State to select Import Tracker, Catalog, or Disk File data
	 * to determine the file size.
	 */
	PpcLogicDetermineFileSizeBytes(
			cat_handle,
			prog_handle,
			pInput->ContentImportState,
			&import_progress.File_byte_count,
			&pInput->DownloadPoint_Bytes);

    XDEBUG_LOW_REPORT_1(0u," Bytes Downloaded till now    : %s\n", XI64ToChar(&pInput->DownloadPoint_Bytes));

	/* Get final content size from Catalog */
	PpcLogicGetFinalContentSizeBytes(
			cat_handle,
			prog_handle,
			&pInput->Final_download_size_Bytes);

	XDEBUG_LOW_REPORT_1(0u," Fully Downloaded size property from catalog : %s\n", XI64ToChar(&pInput->Final_download_size_Bytes));


	if (pPrivate_data->meta_data_received == XFALSE) {
		pPrivate_data->FinalDownload_MSec = 0;
		XPVR_STAT_GO( meta_session_stat = PpcLogicOpenMetaSession(
												cat_handle,
												prog_handle,
												&meta_session) );

		XPVR_STAT_GO( PVR_META_Bytes2Time(
							meta_session,
							&(pInput->Final_download_size_Bytes),
							&pPrivate_data->FinalDownload_MSec) );


    /* located here in order it will be printed just once */
    XDEBUG_HIGH_REPORT_4(0u,"offset= %ld, Tr= %ld, Tf= %ld, T0= %ld",
      pInput->DesiredPlayPoint_MSec,
      pInput->MinPlayDuration_MSec,
      pInput->MinPlayFutureDuration_MSec,
      minDownloadDuration_ms);
	}

	XPVR_STAT_GO( PpcLogicSetResidentTargetPoint(
						meta_session,
						pPrivate_data,
						pInput) );

	XPVR_STAT_GO( PpcLogicSetFutureTargetPoint(
						meta_session,
						pPrivate_data,
						pInput) );

	/* Only mark metadata as received if all of the above succeed. */
	pPrivate_data->meta_data_received = XTRUE;

	PpcLogicGetDownloadRate(
		pInput->ContentImportState,
		minDownloadDuration_ms,
		&import_progress,
		&pInput->DownloadRate_BPMS,
		pPrivate_data);


	XI64SetLong(&playback_duration,(XLONG) 0,(XULONG) pPrivate_data->FinalDownload_MSec);

	XDEBUG_LOW_REPORT_1(0u," Final download size: %s \n", XI64ToChar(&(pInput->Final_download_size_Bytes)));
	XDEBUG_LOW_REPORT_1(0u," Playback duration :%s\n", XI64ToChar(&playback_duration));

	if((XI64Equal0(&pInput ->Final_download_size_Bytes)\
		||XI64Equal0(&playback_duration))==XFALSE)
	{
		XI64Div (&pInput->PlayRate_BPMS, &pInput ->Final_download_size_Bytes, &playback_duration );
	}
	else
	{
		XI64SetLong(&pInput->PlayRate_BPMS, 0, 0);
	}

	XDEBUG_LOW_REPORT_1(0u," PlayRate : %s\n", XI64ToChar(&(pInput->PlayRate_BPMS)));

	XDEBUG_LOW_REPORT_1(0u," Download Rate: %s\n", XI64ToChar(&(pInput->DownloadRate_BPMS)));






XPVR_EXIT_POINT;

	if ( (meta_session_stat == X_OK) && (meta_session != META_SESSION_INVALID) )
		PVR_META_CloseMetaSession(meta_session);

	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC void PpcLogicGetDownloadRate(
					IMPEXP_CONT_STATE content_import_state,
					XDURATION minDownloadDuration_ms,
					IMPORT_PROGRESS_DATA *pImport_progress,
					XI64	*pDownloadRate_BPMS,
					PPC_LOGIC_PRIVATE_DATA	*pPrivate_data)
{
	XDEBUG_DEFINE_FUNC("PpcLogicGetDownloadRate")
  XCHAR download_rate_bpms[50];
	/*
	 * If not downloading for at least T0 ("MinDownloadDuration") seconds,
	 * then ignore the downloading content. This serves the dual purpose of allowing
	 * the application to define a "stabilization period" for the bit rate when
	 * download starts and to define an amount of time that download must be in
	 * progress before considering the download in the logic.
	 */

    if((content_import_state == E_IMPEXP_CONT_STATE_IMPORTING))
    {
        if((pImport_progress->Curr_time_stamp - pImport_progress->First_time_stamp) < minDownloadDuration_ms)
	{
		XDEBUG_LOW_REPORT_4(0u," Still T0(%u) not reached yet since download started (%u-%u) = %u bitrate can't be calculated\n", minDownloadDuration_ms, pImport_progress->Curr_time_stamp, pImport_progress->First_time_stamp,(pImport_progress->Curr_time_stamp - pImport_progress->First_time_stamp)/1000);
	        pPrivate_data->is_Pre_T0 = XTRUE;
        }
        else
        {
            if(pPrivate_data->is_Pre_T0 == XTRUE)
            {
                pPrivate_data->is_Pre_T0 = XFALSE;
                memset(pPrivate_data->LastDownloadRate_BPMS,-1,PPC_BITRATE_AVARAGE_ENTRIES_MAX*sizeof(XI64));
                XI64SetLong(&(pPrivate_data->SumOfLastDownloadRate_BPMS), 0, 0);
                pPrivate_data->IndexCounter=0;

            }

        }

		PpcLogicEstimateDownloadRate(
			pImport_progress,
			pDownloadRate_BPMS,
			minDownloadDuration_ms,
			pPrivate_data);
	}
    else
    {
        XI64SetLong(pDownloadRate_BPMS, 0, 0);
    }
  sprintf((char *)download_rate_bpms, "%s", XI64ToChar(pDownloadRate_BPMS));
  XDEBUG_HIGH_REPORT_1(0u,"Download rate in BPMS =%s",download_rate_bpms);
}

/*----------------------------------------------------------------------------*/

PRVFUNC void PpcLogicEstimateDownloadRate(
					IMPORT_PROGRESS_DATA *pImport_progress,
					XI64 *pDownloadRate_BPMS,
					XDURATION minDownloadDuration_ms,
					PPC_LOGIC_PRIVATE_DATA	*pPrivate_data)
{
	XDEBUG_DEFINE_FUNC("PpcLogicEstimateDownloadRate")

	XI64 SizeDiff_Bytes_XI64;
	XI64 TimeDiff_Msec_XI64;
	XI64 NewRate,SumOfAllEntries,Denominator4average;

	/* If there is no progress information, set the rate to 0. */
	if (( pImport_progress->Curr_time_stamp == pImport_progress->Prev_time_stamp )\
		|| (( pImport_progress->Curr_time_stamp != 0 ) && (pImport_progress->Prev_time_stamp == 0 )))
	{
		XI64SetLong(pDownloadRate_BPMS, 0, 0);
	}
	else
	{
		/* Calcuate bytes in the last progress period. */
		XI64Sub(
			&SizeDiff_Bytes_XI64,
			&pImport_progress->Curr_byte_count,
			&pImport_progress->Prev_byte_count);

		/* Calculate how many milliseconds in the last progress period. */
		XI64SetLong(&TimeDiff_Msec_XI64, 0,
			(pImport_progress->Curr_time_stamp - pImport_progress->Prev_time_stamp));

			XI64SetLong(&SumOfAllEntries, 0, 0);

			/* Calculate bytes-per-millisecond. */
			XI64Div(&NewRate, &SizeDiff_Bytes_XI64, &TimeDiff_Msec_XI64);

			XI64Add(&SumOfAllEntries, &NewRate, &(pPrivate_data->SumOfLastDownloadRate_BPMS));


			XI64Set(&(pPrivate_data->SumOfLastDownloadRate_BPMS),&SumOfAllEntries);

			++pPrivate_data->IndexCounter;

			XI64SetLong ( &Denominator4average, 0, pPrivate_data->IndexCounter );


			/*calculate estimated bitrate based on average (over the period of T0)*/
			XI64Div(pDownloadRate_BPMS, &(pPrivate_data->SumOfLastDownloadRate_BPMS), &Denominator4average);
			{
			XLONG  NewRateHigh, DnldRateHigh;
			XULONG NewRateLow, DnldRateLow;

			XI64GetLong(\
				&NewRate,\
				&NewRateHigh,\
				&NewRateLow );

			XI64GetLong( \
				pDownloadRate_BPMS,\
				&DnldRateHigh,\
				&DnldRateLow);


			XDEBUG_HIGH_REPORT_4(0u,"New Rate: %7ld:%7ld Average: %7ld:%7ld",
				NewRateHigh,
				NewRateLow,
				DnldRateHigh,
				DnldRateLow );

			}

		}

	XDEBUG_HIGH_REPORT_1(0u,"bitrate estimate:%s\n", XI64ToChar(pDownloadRate_BPMS));
	return;
}

#ifdef API_USED
/*----------------------------------------------------------------------------*/
/*!<
\Description: Get free index to store the newly recieved bit rate.
This function also subtracting the previously stored value while removing it.
\Parameters:
_in_ *pPrivate_data:data type of PPC Logic private data which can be stored by PPC Services for each monitor
_in_ maxentries:max entries to calculate the average bit rate over the T0 period.
_out_ *index:Free place from LastDownloadRate_BPMS[] to store the new bit rate.
\Returns: XSTATUS_OK on successful completion
other XSTATUS value if error occured
*/
PRVFUNC void PpcLogicGetIndexToStoreBitrates(
							_in_ PPC_LOGIC_PRIVATE_DATA	*pPrivate_data,
							_in_ XULONG maxentries,_out_ XUSHORT *indexes)
{
	XDEBUG_DEFINE_FUNC("PpcLogicGetIndexToStoreBitrates")

	XI64 SumOfRemainingEntries;

	*indexes=pPrivate_data->IndexCounter%maxentries;

	XDEBUG_HIGH_REPORT_2(0u,"index counter:%ld and free index:%d\n",pPrivate_data->IndexCounter,*indexes);

	/*check if complete array filled then only make the free space*/
	if(XI64Negative(&(pPrivate_data->LastDownloadRate_BPMS[*indexes]))==XFALSE)
	{
		/*subtract previouly stored bitrate from sum of all,as this entry will replace with new bitrate*/
		XI64Sub(&SumOfRemainingEntries,&(pPrivate_data->SumOfLastDownloadRate_BPMS),&(pPrivate_data->LastDownloadRate_BPMS[*indexes]));

		/*numerator:cache new sum into private data */
		XI64Set(&(pPrivate_data->SumOfLastDownloadRate_BPMS), &SumOfRemainingEntries);
	}

	XDEBUG_LOW_REPORT_1(0u," previously stored bitrate:%s\n", XI64ToChar(&(pPrivate_data->LastDownloadRate_BPMS[*indexes])));

	XI64SetLong(&(pPrivate_data->LastDownloadRate_BPMS[*indexes]), 0, 0);

	/*increment the counter for index calucation,will reset on new monitor registration*/
	++pPrivate_data->IndexCounter;
	return;
}
#endif

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpcLogicDetermineFileSizeBytes(
					XCATHANDLE			cat_handle,
					XPROGHANDLE			prog_handle,
					IMPEXP_CONT_STATE	content_import_state,
					XI64				*pImport_progress_file_byte_count,
					XI64				*pSizeBytes)
{
	XDEBUG_DEFINE_FUNC("PpcLogicDetermineFileSizeBytes")

	XSTATUS stat = X_OK;
  XULONG  fileSizeKb = 0;
  XI64    fileSizeKB_XI64;
  XI64    NumOfBytesInKB_XI64;
  XCHAR    file_size_bytes[50];

  XI64SetLong(&NumOfBytesInKB_XI64, 0, 1024);
	/*
	 * The IMPEXP state dictates from where a reliable file size value
	 * may be obtained.
	 */
	switch (content_import_state) {
		case E_IMPEXP_CONT_STATE_INIT:
			/* No content yet. */
			XI64SetLong(pSizeBytes, 0, 0);

		case E_IMPEXP_CONT_STATE_IMPORTING:
			/*
			 * In this state, catalog value E_XCATALOG_PROP_PROGRAM_SIZE_KB
			 * is out of date. The options are IMPORT TRACKER or DISK.
			 * IMPORT TRACKER is tried first.
			 *
			 * Note: In case CTM has closed it's session with the
			 * import tracker, but XCATALOG_PROP_IMPEXP_CONT_STATE
			 * is still E_IMPEXP_CONT_STATE_IMPORTING, the import
			 * tracker will return a file byte count if it ever
			 * received one from CTM.
			 */

			/*
			 * If the tracker gave a non-zero value, use it.
			 * This is only possible if the import tracker is
			 * connected to CTM and already received at least one
			 * progress report. Otherwise, tracker gives null report.
			 * In an edge case where CTM is shutting down, but catalog
			 * property is "CONT_STATE_IMPORTING", this may result in
			 * going to the disk to get the file size.
			 */

			if ( (! XI64Equal0(pImport_progress_file_byte_count)) ) {

          XI64Set(pSizeBytes, pImport_progress_file_byte_count);


			/* If the tracker has size zero, go to the disk. */
			} else {
				PpcLogicGetFileSizeKbFromDisk(
					cat_handle,
					prog_handle,
					&fileSizeKb);
        XI64SetLong(&fileSizeKB_XI64, 0, fileSizeKb);
        XI64Mul(pSizeBytes, &fileSizeKB_XI64, &NumOfBytesInKB_XI64);

			}

			break;
		case E_IMPEXP_CONT_STATE_STOPPING:
			/*
			 * In this state, CTM is being closed, and catalog is being
			 * updated. Only the actual file size on disk is reliably
			 * available.
			 */
			PpcLogicGetFileSizeKbFromDisk(
				cat_handle,
				prog_handle,
				&fileSizeKb);
        XI64SetLong(&fileSizeKB_XI64, 0, fileSizeKb);
        XI64Mul(pSizeBytes, &fileSizeKB_XI64, &NumOfBytesInKB_XI64);

			break;
		case E_IMPEXP_CONT_STATE_STOPPED:
		case E_IMPEXP_CONT_STATE_IMPORT_DONE:
		case E_IMPEXP_CONT_STATE_IMPORT_COMPLETE:
			/*
			 * In these states, catalog value E_XCATALOG_PROP_PROGRAM_SIZE_KB
			 * should have the up-to-date value. If it doesn't, or if it is zero,
			 * go to the disk as a double-check. CTM isn't checked, since
			 * in these states there should be no CTM.
			 */
			XPVR_STAT_GO( XCATALOG_GetPropNumber (cat_handle, prog_handle,
								E_XCATALOG_PROP_PROGRAM_SIZE_KB,
								(XULONG *) &fileSizeKb) );

			/*
			 * If the catalog has size zero, go to the disk.
			 * this covers the case where download stopped but
			 * catalog not yet updated.
			 */
			if (fileSizeKb == 0) {
				XPVR_STAT_GO( PpcLogicGetFileSizeKbFromDisk(
									cat_handle,
									prog_handle,
									&fileSizeKb) );
			}
      XI64SetLong(&fileSizeKB_XI64, 0, fileSizeKb);
      XI64Mul(pSizeBytes, &fileSizeKB_XI64, &NumOfBytesInKB_XI64);
			break;

		default:
			break;
	}
  sprintf((char *)file_size_bytes, "%s", XI64ToChar(pSizeBytes));
  XDEBUG_HIGH_REPORT_1(0u,"File size in bytes =%s", file_size_bytes);

XPVR_EXIT_POINT;
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpcLogicGetFileSizeKbFromDisk(
					XCATHANDLE cat_handle,
					XPROGHANDLE prog_handle,
					XULONG *pSizeKBytes)
{
	XDEBUG_DEFINE_FUNC("PpcLogicGetFileSizeKbFromDisk")
	XSTATUS	stat = X_OK;

	#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	XUCHAR	file_name[XFILE_FULL_PATH_NAME_MAX_LEN];
	#else
	XUCHAR	file_name[XFILE_NAME_MAX_LEN];
	#endif

	#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	stat = CATALOG_GetProgramFileName (cat_handle, prog_handle, file_name);
	#else
	stat = XPVR_GetFileNameProperty(cat_handle, prog_handle, file_name);
	#endif

	if (stat == X_OK) {
	stat = PANEL_GetFileSize (file_name, pSizeKBytes);


	/* Safety: If file name not set in catalog... */
	} else if (stat == XCATALOG_ERR_FILE_DOESNT_EXIST) {
		XDEBUG_ASSERT_ZERO("File name not set in Catalog");
		pSizeKBytes = 0;
		stat = X_OK;
	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PpcLogicGetFinalContentSizeBytes(
					XCATHANDLE cat_handle,
					XPROGHANDLE prog_handle,
					XI64 *pFinal_download_size_Bytes)
{
	XDEBUG_DEFINE_FUNC("PpcLogicGetFinalContentSizeBytes")
	XSTATUS stat = X_OK;
  XCHAR final_size_bytes[50];

  XI64SetLong(pFinal_download_size_Bytes, 0, 0);
	/* Retrieve the final content size expected. */
	stat = XCATALOG_GetPropXI64(cat_handle, prog_handle,
				E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES,
				pFinal_download_size_Bytes);
	sprintf((char *)final_size_bytes, "%s", XI64ToChar(pFinal_download_size_Bytes));
  XDEBUG_HIGH_REPORT_1(0u,"Final Content Size in bytes =%s", final_size_bytes);
	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PpcLogicSetResidentTargetPoint(
					META_SESSION					meta_session,
					PPC_LOGIC_PRIVATE_DATA	*pPrivate_data,
					PPC_LOGIC_DECISION_INPUTS *pInput)
{
	XDEBUG_DEFINE_FUNC("PpcLogicSetResidentTargetPoint")
	XSTATUS stat = X_OK;
	XULONG	resident_target_ms;
  XCHAR tr_bytes[50];

	if (pInput->MinPlayDuration_MSec != XDURATION_MAX) {
		if (pPrivate_data->meta_data_received == XFALSE) {
			/* Calculate the resident target time. */
			resident_target_ms = pInput->DesiredPlayPoint_MSec +
								 pInput->MinPlayDuration_MSec;

			/* Trim the target time to the final EOF */
			resident_target_ms = MIN(resident_target_ms, (XULONG)(pPrivate_data->FinalDownload_MSec));

      /* Update the target time with the trimed time */
      pPrivate_data->MinPlayDuration_MSec = resident_target_ms;

			/* Convert the target time to a target point. */
			/* Save the result in the private data. */
			XPVR_STAT_GO( PVR_META_Time2Bytes(
									meta_session,
									resident_target_ms,
									&pPrivate_data->TargetResident_Bytes) );
			XDEBUG_HIGH_REPORT_1(0u,"TR : %ldMSec", resident_target_ms );


		}

		/* Set the input "Resident Target Point" from the private data target point. */
		pInput->TargetResident_Bytes = pPrivate_data->TargetResident_Bytes;
    pInput->MinPlayDuration_MSec = pPrivate_data->MinPlayDuration_MSec;

	} else {
		/* Set the resident target time and target point to the final EOF */
		pInput->TargetResident_Bytes = pInput->Final_download_size_Bytes;

		pInput->MinPlayDuration_MSec =
				pPrivate_data->FinalDownload_MSec - pInput->DesiredPlayPoint_MSec;
	}
  sprintf((char *)tr_bytes, "%s", XI64ToChar(&(pInput->TargetResident_Bytes)));
  XDEBUG_HIGH_REPORT_2(0u,"Resident target point in bytes= %s, in millisec= %ld",tr_bytes, pInput->MinPlayDuration_MSec);

XPVR_EXIT_POINT;
	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PpcLogicSetFutureTargetPoint(
					META_SESSION	meta_session,
					PPC_LOGIC_PRIVATE_DATA	*pPrivate_data,
					PPC_LOGIC_DECISION_INPUTS *pInput)
{
	XDEBUG_DEFINE_FUNC("PpcLogicSetFutureTargetPoint")
	XSTATUS stat = X_OK;
	XULONG future_target_ms;
  XCHAR    tf_bytes[50];

	if (pInput->MinPlayFutureDuration_MSec != XDURATION_MAX) {
		if (pPrivate_data->meta_data_received == XFALSE) {
			/* Calculate the future target time. */
			future_target_ms   = pInput->DesiredPlayPoint_MSec +
								 pInput->MinPlayFutureDuration_MSec;

			/* Trim the target time to the final EOF */
			future_target_ms   = MIN(future_target_ms, (XULONG)(pPrivate_data->FinalDownload_MSec));

      /* Update the future time with the trimed time */
      pPrivate_data->MinPlayFutureDuration_MSec = future_target_ms;

			/* Convert the target time to a target point. */
			/* Save the result in the private data. */
			XPVR_STAT_GO( PVR_META_Time2Bytes(
									meta_session,
									future_target_ms,
									&pPrivate_data->TargetFuture_Bytes) );
			XDEBUG_HIGH_REPORT_1(0u,"TF : %ldMSec",future_target_ms);

		}

		/* Set the input "Future Target Point" from the private data target point. */
		pInput->TargetFuture_Bytes = pPrivate_data->TargetFuture_Bytes;
    pInput->MinPlayFutureDuration_MSec = pPrivate_data->MinPlayFutureDuration_MSec;

	} else {
		/* Set the future target time and target point to the final EOF */
		pInput->MinPlayFutureDuration_MSec =
			pPrivate_data->FinalDownload_MSec - pInput->DesiredPlayPoint_MSec;

		pInput->TargetFuture_Bytes = pInput->Final_download_size_Bytes;
	}
  sprintf((char *)tf_bytes, "%s", XI64ToChar(&(pInput->TargetFuture_Bytes)));
  XDEBUG_HIGH_REPORT_2(0u,"Future target point in bytes= %s, in millisec= %ld",tf_bytes, pInput->MinPlayFutureDuration_MSec);

XPVR_EXIT_POINT;
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpcLogicOpenMetaSession(
						XCATHANDLE cat_handle,
						XPROGHANDLE prog_handle,
						META_SESSION *pMeta_session)
{
	XDEBUG_DEFINE_FUNC("PpcLogicOpenMetaSession")
	XSTATUS		stat		= X_OK;

#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	XUCHAR	file_name[XFILE_FULL_PATH_NAME_MAX_LEN];
#else
	XUCHAR	file_name[XFILE_NAME_MAX_LEN];
#endif

#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	(void) XCATALOG_GetPropString(cat_handle, prog_handle,
					E_XCATALOG_PROP_FILE_NAME, file_name);

#else
		XPVR_GetFileNameProperty(cat_handle, prog_handle, file_name);
#endif


	/*
	 * Attempt to open the session. If it fails,
	 * it likely means the MDI is not yet available.
	 */
	stat = PVR_META_OpenMetaSession(file_name, pMeta_session);
	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PpcLogicGetMetadataImportState(
					XCATHANDLE cat_handle,
					XPROGHANDLE prog_handle,
					IMPEXP_MD_STATE *pMetadata_import_state)
{
	XDEBUG_DEFINE_FUNC("PpcLogicGetMetadataImportState")

	XSTATUS stat = X_OK;
  XUCHAR temp_meta_import_state = E_IMPEXP_MD_STATE_LAST;

	stat = XCATALOG_GetPropU8(
				cat_handle,
				prog_handle,
				E_XCATALOG_PROP_IMPEXP_STATE_MD,
				 &temp_meta_import_state);

  *pMetadata_import_state = (IMPEXP_MD_STATE)temp_meta_import_state;
  XDEBUG_HIGH_REPORT_1(0u,"meta_import_state =%d",*pMetadata_import_state);
	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PpcLogicGetContentImportState(
					XCATHANDLE cat_handle,
					XPROGHANDLE prog_handle,
					IMPEXP_CONT_STATE *pContent_import_state)
{
	XDEBUG_DEFINE_FUNC("PpcLogicGetContentImportState")
	XSTATUS stat = X_OK;
  XUCHAR temp_cont_impex_state = E_IMPEXP_CONT_STATE_LAST;

	stat = XCATALOG_GetPropU8(
				cat_handle,
				prog_handle,
				E_XCATALOG_PROP_IMPEXP_STATE_CONT,
				 &temp_cont_impex_state);

  *pContent_import_state = (IMPEXP_CONT_STATE)temp_cont_impex_state;
  XDEBUG_HIGH_REPORT_1(0u,"content_import_state =%d",*pContent_import_state);
	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XBOOL PpcLogicProgramIsFitForPPC(
					XCATHANDLE cat_handle,
					XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC("PpcLogicProgramIsFitForPPC")
	XSTATUS stat = X_OK;
	XBOOL	strategy_cimp = XFALSE;

	stat = XCATALOG_GetPropBool(
				cat_handle,
				prog_handle,
				E_XCATALOG_PROP_STRATEGY_CIMP, &strategy_cimp);

	if (stat != X_OK) {
		XDEBUG_ASSERT_ZERO("problem getting E_XCATALOG_PROP_STRATEGY_CIMP");
	}

	return strategy_cimp;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XBOOL PpcLogicIsMetadataDownloadComplete(
					XCATHANDLE cat_handle,
					XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC("PpcLogicIsMetadataDownloadComplete")
	IMPEXP_MD_STATE	metadata_import_state;

	PpcLogicGetMetadataImportState(
			cat_handle,
			prog_handle,
			&metadata_import_state);

	return (metadata_import_state == E_IMPEXP_MD_STATE_DONE) ? XTRUE : XFALSE;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XBOOL PpcLogicIsFinalContentSizeAvailable(
					XCATHANDLE cat_handle,
					XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC("PpcLogicIsFinalContentSizeAvailable")
	XI64 final_size_Bytes;

  XI64SetLong(&final_size_Bytes, 0, 0);
	PpcLogicGetFinalContentSizeBytes(
					cat_handle,
					prog_handle,
					&final_size_Bytes);

	return (XI64Equal0(&final_size_Bytes)) ? XFALSE : XTRUE;
}


/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PpcLogicSendPlaybackPossibleMonitorEvent(
						PPC_SERVICE_ID							service_id,
						PPC_SOURCE_KEY							source_key,
						XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE	state)
{
	XDEBUG_DEFINE_FUNC("PpcLogicSendPlaybackPossibleMonitorEvent")
	XSTATUS stat;
	NOTIFY_RESULT result;
	XLOCATOR dest;

	/*
	 * These fields are macros defined in XT37 for PPC.
	 */
	result.XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_HANDLE_FIELD =
				PpcSourceKey_GetMonitorHandle(source_key);

	result.XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_FIELD			 =
				state;

	PpcSVC_GetDestination(service_id, source_key, &dest);

	/* Send the message, passing the result value as an unsigned long, as required. */
  XDEBUG_HIGH_REPORT_2(0u,"Sending notification: monitor handle =%d, state =%d",
                    PpcSourceKey_GetMonitorHandle(source_key), state);


	/*PMON set monitor call. Activated only if PMON is enabled */
	#ifdef XTVSER_FEATURE_PMON_ON
    PMON_PERF_PPC_MONITOR_NOTIFY(PpcSourceKey_GetProgId(source_key));
	#endif

	stat = XPVR_XCLIENT_NotifyEventByDestination(
					E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT,
					0,
					result.unsigned_val, XCLIENT_ILLEGAL_ID, &dest);

	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PpcLogicResetPrivateData(
					PPC_LOGIC_PRIVATE_DATA	*pPrivate_data)
{
	XDEBUG_DEFINE_FUNC("PpcLogicResetPrivateData")
	XSTATUS stat = X_OK;


	/*
	 * Reset all private data fields.
	 */
	pPrivate_data->message_sent = XFALSE;
	pPrivate_data->meta_data_received= XFALSE;
  XI64SetLong(&(pPrivate_data->TargetResident_Bytes), 0, 0);
  XI64SetLong(&(pPrivate_data->TargetFuture_Bytes), 0, 0);
	pPrivate_data->FinalDownload_MSec = 0;
  pPrivate_data->MinPlayDuration_MSec = 0;
  pPrivate_data->MinPlayFutureDuration_MSec = 0;
    memset(pPrivate_data->LastDownloadRate_BPMS,-1,PPC_BITRATE_AVARAGE_ENTRIES_MAX*sizeof(XI64));
  XI64SetLong(&(pPrivate_data->SumOfLastDownloadRate_BPMS), 0, 0);
    pPrivate_data->IndexCounter=0;
    pPrivate_data->is_Pre_T0 = XFALSE;
	return stat;
}


PRVFUNC XSTATUS PpcLogicEvaluateTimeForPBNotification (
									PPC_LOGIC_DECISION_INPUTS	input,
									PPC_LOGIC_PRIVATE_DATA		*pPrivate_data,
									XULONG						PbTimeInMs,
									XDURATION				    *TimeForPBInMs)
{
	XDEBUG_DEFINE_FUNC("PpcLogicEvaluateTimeForPBNotification")

	XI64	ErrOffset;
	XI64	RemainingData;
	XI64	TimeRemaining;
	XI64	TimeRemainingForNotify;
	XLONG	Temp;



	/* Step 1 : Calculate the time to download error offset data */
	/* (ErrOffset)Error offset data = (playback bitrate * error offset */
	XI64SetLong ( &ErrOffset, (XLONG)0, (XULONG)ERROR_OFFSET_DURATION );

	XDEBUG_LOW_REPORT_1(0u," ErrorOffset:%s\n", XI64ToChar(&ErrOffset));

	XI64Mul (&ErrOffset, &input.PlayRate_BPMS, &ErrOffset );

	XDEBUG_LOW_REPORT_1(0u," PlayRate:%s\n", XI64ToChar(&input.PlayRate_BPMS));


	XDEBUG_LOW_REPORT_1(0u," ErrOffsetSize %s\n", XI64ToChar(&ErrOffset) );

	/* Step 2 : Caculate amount of remaining data to be downloaded */
	/* RemainData = Total size (or) future data - data downloaded already*/
	XI64Sub(&RemainingData, &(input.TargetFuture_Bytes), &(input.DownloadPoint_Bytes) );

	XDEBUG_LOW_REPORT_1(0u," TargetFutureBytes - DownloadPtBytes = %s\n", XI64ToChar(&RemainingData) );

	/* Step 3 : Add remaining data with error offset */
	/* RemainData = RemainData + ErrOffset */
	XI64Add (&RemainingData, &RemainingData, &ErrOffset );

	XDEBUG_LOW_REPORT_1(0u," Remaining data after adding error offset = %s\n", XI64ToChar(&RemainingData));

	/* Step 3 : Calculate time to download remaining data */
	/* TimeRemaining = Remaining data / download bitrate */

	XDEBUG_LOW_REPORT_2(0u," TimeRemaining%s DownloadRate:%s\n", XI64ToChar(&RemainingData),XI64ToChar(&input.DownloadRate_BPMS));

	if((XI64Equal0(&RemainingData)||XI64Equal0(&(input.DownloadRate_BPMS)))==XFALSE)
	{
		XI64Div(&TimeRemaining, &RemainingData, &(input.DownloadRate_BPMS));

		/* Step 4 : Calculate Time to give play notification */
		/* Time for play notification = playback time - Time remaining */

		XDEBUG_LOW_REPORT_1(0u," Time to download remaining data : %s\n", XI64ToChar(&TimeRemaining));

		XDEBUG_LOW_REPORT_1(0u," Total playback time			   : %u\n", PbTimeInMs);

		XI64SetLong(&TimeRemainingForNotify,(XLONG) 0,(XULONG) PbTimeInMs);

		XI64Sub(&TimeRemainingForNotify,&TimeRemaining,&TimeRemainingForNotify);

		/* Step 5 : Return the value */
		XI64GetLong(&TimeRemainingForNotify,&Temp,(XULONG *)TimeForPBInMs);

		XDEBUG_LOW_REPORT_1(0u," TimeForPBInMs : %d\n", *TimeForPBInMs );
	}
	else
	{
		*TimeForPBInMs = XDURATION_MAX;
		XDEBUG_LOW_REPORT_0(0u," Setting TimeForPBInMs to INVALID because bitrate is not ready yet\n" );
	}

	return XSTATUS_OK;

}

PRVFUNC XSTATUS PpcLogicEvaluateTimeFor_PreTR_PBNotification (
									PPC_LOGIC_DECISION_INPUTS	input,
									PPC_LOGIC_PRIVATE_DATA		*pPrivate_data,
									XDURATION				    *TimeForPBInMs)
{
    XDEBUG_DEFINE_FUNC("PpcLogicEvaluateTimeFor_PreTR_PBNotification")

    XI64	ErrOffset;
	XI64	RemainingData;
	XI64	TimeRemaining;
	XI64	TimeRemainingForNotify;
	XLONG	Temp;

    /* Step 1 : Calculate the time to download error offset data */
	/* (ErrOffset)Error offset data = (playback bitrate * error offset */
	XI64SetLong ( &ErrOffset, (XLONG)0, (XULONG)ERROR_OFFSET_DURATION );

	XDEBUG_LOW_REPORT_1(0u," ErrorOffset:%s\n", XI64ToChar(&ErrOffset));

	XI64Mul (&ErrOffset, &input.PlayRate_BPMS, &ErrOffset );

	XDEBUG_LOW_REPORT_1(0u," PlayRate:%s\n", XI64ToChar(&input.PlayRate_BPMS));


	XDEBUG_LOW_REPORT_1(0u," ErrOffsetSize %s\n", XI64ToChar(&ErrOffset) );

	/* Step 2 : Caculate amount of remaining data to be downloaded till Target Resident Bytes */
	/* RemainData = Total size (or) future data - data downloaded already*/
	XI64Sub(&RemainingData, &(input.TargetResident_Bytes), &(input.DownloadPoint_Bytes) );

	XDEBUG_LOW_REPORT_1(0u," TargetResidentBytes - DownloadPtBytes = %s\n", XI64ToChar(&RemainingData) );

	/* Step 3 : Add remaining data with error offset */
	/* RemainData = RemainData + ErrOffset */
	XI64Add (&RemainingData, &RemainingData, &ErrOffset );

    XDEBUG_LOW_REPORT_1(0u," Remaining data after adding error offset = %s\n", XI64ToChar(&RemainingData));

    if((XI64Equal0(&RemainingData)||XI64Equal0(&(input.DownloadRate_BPMS)))==XFALSE)
	{
	    /* Step 4:Time For PB notification  = Remaining Data/Download Rate*/

		XI64Div(&TimeRemaining, &RemainingData, &(input.DownloadRate_BPMS));

		XDEBUG_LOW_REPORT_1(0u," Time to download remaining data : %s\n", XI64ToChar(&TimeRemaining));

		/* Step 5 : Return the value */
		XI64GetLong(&TimeRemaining,&Temp,(XULONG *)TimeForPBInMs);

		XDEBUG_LOW_REPORT_1(0u," TimeForPBInMs : %d\n", *TimeForPBInMs );
	}
	else
	{
		*TimeForPBInMs = XDURATION_MAX;
		XDEBUG_LOW_REPORT_0(0u," Setting TimeForPBInMs to INVALID because bitrate is not ready yet\n" );
	}

    return XSTATUS_OK;
}




