/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Xtv
*  Task/Module Name    : Service Monitor
*  File Name           : pmt_recd.c
*  Author              : Chris Power
*  Originated          : 22/8/01
*
*  Description         : This file contains the PMT record functionality.
*                      : It will take a live PMT, remove unneeded descriptors
*                      : and save the partial PMT to disk. The audio and
*                      : subtitle languages to record are stored to and
*                      : retrieved from NVRAM.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.34  $$Author:   rameshbabup  $$Date:   Jul 11 2007 19:38:22  $
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdifront.h"
#include "hdidemux.h"
#include "hdisectn.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apiinit.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"
#include "apirtc.h"

/* Intermodule includes*/
#include "tv_core.h"
#include "coretask.h"
#include "xt_t048.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "core_cfg.h"
#include "rtc.h"
#include "dvb.h"
#include "api_cmm.h"
#include "cmi_cmm.h"
#include "hx_vcr.h"
#include "enqutils.h"
#include "coredbg.h"
#include "svmdvbsi.h"
#include "svmevent.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "svmevent.h"
#include "servctrl.h"
#include "svmnvram.h"
#include "compctrl.h"
#include "pmt_rcpb.h"
#include "fav_hndl.h"
#include "svmaudio.h"
#include "drv_adapt.h"

#ifdef ENABLE_DIAG_BDL_PROBE
#include "diag_bdl_probe.h"
#endif /*ENABLE_DIAG_BDL_PROBE*/

/*******************************************************************************
    MACROS
*******************************************************************************/
#define CAL_MCRC(rem, dat) rem = (rem << 4) ^ mask_CRC[((rem >> 28) ^ (dat >> 4)) & 0x0f], \
                           rem = (rem << 4) ^ mask_CRC[((rem >> 28) ^ (dat)) & 0x0f]


/*******************************************************************************
    INTERNAL LABELS
*******************************************************************************/
#define MAX_PMT_SIZE                (1024)
#define MAX_AUDIO_OR_SUB_LANGUAGES  		(20)
#define MIN_ES_COMPONENT_FOR_REC  		(2)
#define EVOLUTION_MAX_AUDIO_SUB_LANGUAGES  	(5)
#define BITS_DESCRIPTOR_TAG         (8)
#define BITS_DESCRIPTOR_LENGTH      (8)
#define ISO639_LANG_DATA_LEN        (3)
#define MAX_PREFERRED_STREAM_SIZE     		(10)

/* PIP feature is not considered during allocation of slots for LIVE as of now and
   slot allocation for PIP feature will be taken as backlog activity along with PIP enhancement */
#ifdef ENABLE_SUBT_SUPPORT
#define LIVE_MAX_COMPONENT_COUNT    (5)/* 1 VIDEO, 1 AUDIO, 1 SUBTITLE 1 TELETEXT(on VBI), 1 DSMCC*/
#else
#define LIVE_MAX_COMPONENT_COUNT    (3)/* 1 VIDEO, 1 AUDIO, 1 DSMCC*/
#endif /* ENABLE_SUBT_SUPPORT */

#ifndef CORE_CONFIG_MIN_AUDIO_REC_SELECTION
#define CORE_CONFIG_MIN_AUDIO_REC_SELECTION     (2)
#endif /*CORE_CONFIG_MIN_AUDIO_REC_SELECTION*/

#ifndef CORE_CONFIG_MIN_SUBTITLE_REC_SELECTION
#define CORE_CONFIG_MIN_SUBTITLE_REC_SELECTION  (2)
#endif /*CORE_CONFIG_MIN_SUBTITLE_REC_SELECTION*/

#ifndef CORE_CONFIG_AUDIO_SUBTITLE_REC_PREFERRENCE
#define CORE_CONFIG_AUDIO_SUBTITLE_REC_PREFERRENCE (NO_LANGUAGE_PREFERENCE)
#endif /*CORE_CONFIG_AUDIO_SUBTITLE_REC_PREFERRENCE*/

/*******************************************************************************
    LOCAL TYPE DEFINES
*******************************************************************************/
typedef struct _PMT_SHORTLISTED_STREAM
{
    USHORT audios[MAX_AUDIO_OR_SUB_LANGUAGES];
    USHORT subtitles[MAX_AUDIO_OR_SUB_LANGUAGES];
    UBYTE  no_of_audios;
    UBYTE  no_of_subtitles;
}PMT_SHORTLISTED_STREAM;

typedef struct _PMT_LANGUAGE_SELECTION
{
    USHORT preferred;
    USHORT favourites[MAX_AUDIO_OR_SUB_LANGUAGES];
    USHORT non_favourites[MAX_AUDIO_OR_SUB_LANGUAGES];
    UBYTE  no_of_favourites;
    UBYTE  no_of_non_favourites;
}PMT_LANGUAGE_SELECTION;

typedef struct _PMT_AUDIOS
{
    PMT_LANGUAGE_SELECTION  ac3_plus;
    PMT_LANGUAGE_SELECTION  ac3;
    PMT_LANGUAGE_SELECTION  mpg4;
    PMT_LANGUAGE_SELECTION  mpg4_aac;
    PMT_LANGUAGE_SELECTION  mpg2_aac;
    PMT_LANGUAGE_SELECTION  mpg2;
    PMT_LANGUAGE_SELECTION  mpg1;
}PMT_AUDIOS;

/*Hardcoded the maximum number of components as verifier is not yet ready for android */
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
USHORT f_max_comp_per_rec=20;
#else
USHORT f_max_comp_per_rec;
#endif
/*******************************************************************************
    EXTERNAL VARIABLES
*******************************************************************************/

/* global search arrays */
extern XDATA g_fav_audio_langs;
extern XDATA g_fav_subtitle_langs;


/*******************************************************************************
    INTERNAL FUNCTIONS PROTOTYPES
*******************************************************************************/
static UBYTE NumOfPids(ESDESC *es_desc);

static BOOLEAN IsFavouriteLanguage(UBYTE *p_lang_code, XDATA* p_fav_array);
static void GetLanguageCodeInEsLoop(UBYTE *p_full_pmt, USHORT full_pmt_bits_processed, USHORT end_of_es_loop, UBYTE *language_code);
static BOOLEAN IsAudioStreamShortListed(USHORT *audios, UBYTE no_of_audios, USHORT audio_es_pid);
static BOOLEAN IsSubtitleStreamShortListed(USHORT *subtitles, UBYTE no_of_subtitles, USHORT subtitle_es_pid);
static void ShortListAudioAndSubTitleToRecord(XCONNECTION xconnection, UBYTE *p_full_pmt, USHORT full_pmt_size, USHORT pmt_bits_processed, PMT_SHORTLISTED_STREAM *to_be_rec, UBYTE  service_type);
static void SelectionOfAudioAndSubTitleToRecord(UBYTE *no_of_audios, UBYTE *no_of_subtitles, USHORT max_comp_per_single_rec);
static void AddEsToLanguageSelection (PMT_LANGUAGE_SELECTION *pmt_language_selection, UBYTE *pref_lang, XDATA *favourite_langs, USHORT es_pid, UBYTE *es_lang);
static void ShortlistSelectedLanguages (PMT_LANGUAGE_SELECTION *pmt_language_selection, USHORT *streams, UBYTE *no_of_streams);
static void ShortlistAudioLanguages (PMT_AUDIOS *pmt_audios, USHORT *audio_streams, UBYTE *no_of_streams);
void UpdateProgramInfo(XCONNECTION xconnection, CURRENT_STREAM_INFO *xtv_stream);

/*CQ1504154 - Reservation of ES PID for BDL during recording and allowing of more than 32 ES PIDS for recording*/
#ifdef ENABLE_BDL_SUPPORT
static BOOLEAN CheckPmtForRecordableBDLContentAvail(XCONNECTION xconnection,
										   	 		UBYTE *p_full_pmt,
										   			ES_LOOP_HEADER es_loop_header,
										   			USHORT full_pmt_bits_processed,
										   			UBYTE *p_hdi_es_type);

/* This define has to be removed once it is added in HDI include */
#define ESD_PRIVATE_DATA                        (0x16)
#endif

/*******************************************************************************
 *
 *  Function Name : UpdateProgramInfo
 *  Description   : Update the record program information to xtv
 *                :
 *
 *  Parameters    : XCONNECTION connection, CURRENT_STREAM_INFO *xtv_stream
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void UpdateProgramInfo(XCONNECTION xconnection, CURRENT_STREAM_INFO *xtv_stream)
{
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
    XSTATUS xstatus = X_OK;
    XCONN_EXT_INFO  xconn_ext_info;

    xconn_ext_info.INFO.program.prog_info_type    = PROGRAM_INFO_MULTIPLE_STREAM;
    xconn_ext_info.INFO.program.prog_info.multi_stream.stream_info_array = xtv_stream->stream_info_array;
    xconn_ext_info.INFO.program.prog_info.multi_stream.num_of_stream_info = xtv_stream->num_of_stream_info;

    xstatus = X48_SetXconnExtendedInfo(
                                xconnection,
                                PROGRAM_EXT_INFO,
                                &xconn_ext_info);

    if (xstatus != X_OK)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateProgramInfo", \
                        "XMW_SetXconnExtendedInfo failed with %u, xconn %u", xstatus, xconnection));
    }
#else
    xconnection = xconnection;
    xtv_stream = xtv_stream;
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */
}

/*******************************************************************************
 *
 *  Function Name : SelectStreamsForRecording
 *  Description   : This function will compare a PMT associated with this
 *                : COREconnection with the favourite values recorded in NVRam,
 *                : if matches are found the favourite languages will be
 *                : selected for recording, and the demultiplexer informed to
 *                : record only these PID's. Where the function comes across an
 *                : unknown descriptor in the PMT it will record this PID too.
 *
 *  Parameters    : XCONNECTION connection       IN
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SelectStreamsForRecording(XCONNECTION xconnection)
{
    ESDESC desc_to_record[MAX_NUMBER_OF_ES_PIDS] = {{0}};
    XTVSTREAM_INFO  multi_stream[MAX_NUMBER_OF_ES_PIDS];
    CURRENT_STREAM_INFO xtv_stream = {&multi_stream[0], 0};
    PMT_RECORD_STREAM_INFO   rec_stream = {&desc_to_record[0], &xtv_stream};
    ESDESC *es_desc = &desc_to_record[0];
    PRODUCER_CLASS *prod_class;
    MEMORY_TAG partial_pmt_tag = NULL;
    BOOLEAN release_pmt_tag = TRUE;
    USHORT bytes_processed_partial_pmt = 0;
    USHORT bytes_processed_full_pmt = 0;
    USHORT outer_loop_length;
    USHORT actual_full_pmt_size;
    UBYTE *p_partial_pmt;
    UBYTE *p_full_pmt = NULL;
    UBYTE new_pmt_version = INVALID_PMT_VERSION;
    UBYTE saved_pmt_version = INVALID_PMT_VERSION;
    STATUS status;
    CORE_CONNECTION *pcc;
    DB_ACCESS_CONTROL access;
    UBYTE service_type = SRVC_TYPE_DIGITAL_TV;
    SERVICE_REF  service_ref = {0};
    USHORT service_id;
    USHORT i = 0;
    UBYTE file_locator_tag;
    UBYTE rec_es_array_idx = 0;
    UBYTE rec_es_array_size = 0;
    USHORT number_of_pids = 0;
    USHORT number_of_pids_without_pcr = 0;
#if defined(ENABLE_MEDIA_GATEWAY) && defined(ENABLE_PVR_WITH_DRM)
    USHORT pcr_pid = 0;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForRecording","XCONN_DBG - at[%u] SelectStreamsForRecording", OSTimeGet() ));
    status = XCGetCoreConnection(xconnection, &pcc);

    XCGetCurrentServiceRef(xconnection,&service_ref);
    GetServiceType(&service_ref, &service_type);

    if (status == OK)
    {
        /* we can assume that the PMT is its max size, if it is bigger wee can deal with this case later */
        /* request memory to copy the PMT to */

        /* Extract current service_id from CORE_CONNECTION */
        service_id = XCGetServiceId(pcc);

        /* Lock PMT and get pointer */
        status = RESGetProducerClass(pcc->pprod->prod_device.dev_type, pcc->pprod->prod_device.dev_sub_type, &prod_class);
        if(OK == status)
        {
            status = (*(prod_class->lock_pmt))(xconnection, &p_full_pmt, &access, service_id);
        }

        if ((p_full_pmt != NULL) && (status == OK))
        {
            new_pmt_version = ExtractPmtVersion(p_full_pmt);

            GetRecPMTVersionByXconnection(xconnection,&saved_pmt_version);

            if(new_pmt_version != saved_pmt_version)
            {
                /* we have locked the PMT from section memory to a
                local buffer, now we can create the a buffer for
                the partial pmt */
                if(CMIMemoryRequest(&partial_pmt_tag, 0, MAX_PMT_SIZE) == OK)
                {
                    if(CMIMemoryLock(partial_pmt_tag, (void **)&p_partial_pmt) == OK)
                    {
                        /* Copy the PMT header and program information loop */
                        CopyPmtDataBeforeDescriptors(p_partial_pmt, p_full_pmt,
                        &bytes_processed_full_pmt, &outer_loop_length);

                        /* the bytes processed are the same at this point */
                        bytes_processed_partial_pmt = bytes_processed_full_pmt;

                        /* get the actual size of the PMT section */
                        actual_full_pmt_size = ExtractPmtSectionSize(p_full_pmt);

#if defined(ENABLE_MEDIA_GATEWAY) && defined(ENABLE_PVR_WITH_DRM)
                        /* Only if media gateway is enabled with DRM recording we have to record PCR pid
                         * because remux will be shared.
                         */
                        pcr_pid = ExtractRecordingPcrPid(p_full_pmt);
#endif

                        /* now we can process the inner pmt loop */
                        /* we have a buffer for the partial pmt */
                        ProcessPmtForRecordedDescriptors(
                                xconnection,
                                p_partial_pmt,
                                p_full_pmt,
                                actual_full_pmt_size,
                                &rec_stream,
                                &bytes_processed_partial_pmt,
                                service_type);
                        /* Generate the correct section length in the
                        partial pmt by passing the total section length */
                        bytes_processed_partial_pmt += LEN_CRC;
                        CorrectNewSectionLength(p_partial_pmt, (USHORT)(bytes_processed_partial_pmt));

                        /* Generate a new CRC for the partial PMT */
                        if(AddCrcToBuffer(p_partial_pmt) == TRUE)
                        {
                            if(XCGetConsumerLocatorTag(xconnection, &file_locator_tag) == OK)
                            {
                                (void)SetRecPMTVersionByXconnection(xconnection,new_pmt_version);
                                /* incase of BDL we don't need to store partial PMT */
#ifdef ENABLE_BDL_SUPPORT
                                if(XLOCATOR_TYPE_FILE_BDL == file_locator_tag)
                                {
                                    /* CQ1491334 */
                                    /* Metadata copy flag will be set to TRUE as Partial PMT not required for BDL */
                                    status = UpdateRecMetadataCopyFlag(pcc->xconnection, TRUE);
#ifdef ENABLE_DIAG_BDL_PROBE
                                    DIAG_LOG_BDL_PROBE_PMT_PID_SELECTION(xconnection);
#endif /*ENABLE_DIAG_BDL_PROBE*/

                                    es_desc = &desc_to_record[0];
                                    number_of_pids_without_pcr = NumOfPids(es_desc);
                                    /* CR 1273069 - IP PVR - Demux Sharing support */
                                    status = SetConsumerPids (pcc->pdemux->demux_device.dev_no, xconnection, NumOfPids(es_desc), &desc_to_record[0]);
                                    BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForRecording", "BDL Case SetConsumerPids returns %d, num pids %d", status, NumOfPids(es_desc)));
                                }
                                else
#endif /* ENABLE_BDL_SUPPORT */
                                {
                                    /* CQ1491334 */
                                    /* Metadata was not stored in disk when xconnection was created, PMT arrived, waiting
                                       for CA authorisation and then signal was lost. MS will create session with MDI and
                                       store PMT in Disk only when Recording is started. So Metadata transfer operation
                                       for Recording event will happen after CA authorisation. */
                                    status = UpdateRecMetadataCopyFlag(pcc->xconnection, FALSE);
                                    status = SetRecPmtTagByXconnection( pcc->xconnection, (void*)partial_pmt_tag );
                                    release_pmt_tag = FALSE;
                                    number_of_pids_without_pcr = NumOfPids(es_desc);
                                    number_of_pids = number_of_pids_without_pcr;
#if defined(ENABLE_MEDIA_GATEWAY) && defined(ENABLE_PVR_WITH_DRM)
                                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForRecording", "number_of_pids without pcr:%d pcr_pid:0x%x", number_of_pids_without_pcr,pcr_pid));
                                    if(pcr_pid <= MAX_VALID_PCR)
                                    {
                                        /* PCR Pid to be streamed to IPC, so add it to remux pid list */
                                        desc_to_record[number_of_pids_without_pcr].es_pid = pcr_pid;
                                        desc_to_record[number_of_pids_without_pcr].type = ESD_PCR;
                                        /* Increment 1 as PCR is added into the list */
                                        number_of_pids++;
                                    }
#endif
                                    status = SetConsumerPids  ( pcc->pdemux->demux_device.dev_no, pcc->xconnection,number_of_pids, &desc_to_record[0]);
                                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForRecording", "SetConsumerPids returns %d, num pids %d", status, number_of_pids));
                                    UpdateProgramInfo(pcc->xconnection, &xtv_stream);


                                }
                            }
                        }
                        CMIMemoryUnlock(partial_pmt_tag);
                    }

                    if(TRUE == release_pmt_tag)
                    {
                        CMIMemoryRelease(&partial_pmt_tag);
                    }
                }

                XCGetLock();

                /* Update list of PIDs in file consumer structure */
                ((XC_FILE_CONSUMER *)pcc->pcons)->video_recorded = (UBYTE)FALSE;
                for (i=0; ( ( i < number_of_pids_without_pcr) && ( i < MAX_NUMBER_OF_ES_PIDS ) ); i++)
                {
                    /*We need to send PCR data to client STB in case of live streaming.To handle cases where live streaming and DRM recording happens on same service,
                                        we  need to record PCR pid. We are not setting the PCR pid to CASM for authorisation*/
                    if (i < (MAX_ELEMENTARY_PID_LIST_TO_CASM - 1))
                    {
                        ((XC_FILE_CONSUMER *)pcc->pcons)->elementary_pid_list[i] = desc_to_record[i].es_pid;
                    }
                    if (   (desc_to_record[i].type == ESD_VIDEO)
                        || (desc_to_record[i].type == ESD_VIDEO_MPEG4)
                        )
                    {
                        /* check if this event has video */
                        if ((((XC_FILE_CONSUMER *)pcc->pcons)->video_recorded != (UBYTE)TRUE) &&
                                (i >= (MAX_ELEMENTARY_PID_LIST_TO_CASM - 1)))
                        {
                            ((XC_FILE_CONSUMER *)pcc->pcons)->elementary_pid_list[MAX_ELEMENTARY_PID_LIST_TO_CASM - 2] = desc_to_record[i].es_pid;
                        }
                        ((XC_FILE_CONSUMER *)pcc->pcons)->video_recorded = (UBYTE)TRUE;
                    }
                }

                /* While terminating the list - check if index has gone beyond boundary */
                if (i > (MAX_ELEMENTARY_PID_LIST_TO_CASM - 1))
                {
                    i = MAX_ELEMENTARY_PID_LIST_TO_CASM - 1;
                }

                /* CQ 1104554 - Changes for Non TS streaming as 0 can be a valid elementary pid for Non TS format  so Changing from 0 to NOT_PRESENT as Termination*/
                ((XC_FILE_CONSUMER *)pcc->pcons)->elementary_pid_list[i] = NOT_PRESENT;    /* terminate list */

                rec_es_array_size = (i/(sizeof(ULONG) * BITS_IN_BYTE));

                /* Initialise all pids as not authorised */
                while((rec_es_array_idx < rec_es_array_size) && (rec_es_array_idx < MAX_ELEMENTARY_PID_LIST_ARRAY_SIZE))
                {
                    /* Setting of 1 in all bits of current index of array to make as not authorised */
                    ((XC_FILE_CONSUMER *)pcc->pcons)->es_ca_not_authorised[rec_es_array_idx++] = (ULONG)(-1);
                 }

                if(rec_es_array_idx < MAX_ELEMENTARY_PID_LIST_ARRAY_SIZE)
                {
                    ((XC_FILE_CONSUMER *)pcc->pcons)->es_ca_not_authorised[rec_es_array_idx] = (1 << (i % (sizeof(ULONG) * BITS_IN_BYTE))) - 1;
                }

                XCFreeLock();
            }
        }

        /* Free PMT */
        (*(prod_class->unlock_pmt))(xconnection, &access);

    } /* End if status XCGetCoreConnection */
    else /* xconnection invalid */
    {
        status = NOT_OK;
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessPmtForRecordedDescriptors
 *  Description   : This function will construct the partial PMT looking
 *                  at required ES pids
 *
 *  Parameters    : UBYTE *p_partial_pmt                IN
 *                : UBYTE *p_full_pmt                   IN
 *                : USHORT full_pmt_size                IN
 *                : PMT_RECORD_STREAM_INFO *rec_stream  OUT
 *                : USHORT *bytes_processed_partial_pmt IN/OUT
 *                : UBYTE  service_type                 IN
 *  Changes       : p_full_pmt, es_desc, bytes_processed_partial_pmt
 *
 *  Returns       :
 *
 ******************************************************************************/
void ProcessPmtForRecordedDescriptors(XCONNECTION xconnection,
                                             UBYTE *p_partial_pmt,
                                             UBYTE *p_full_pmt,
                                             USHORT full_pmt_size,
                                             PMT_RECORD_STREAM_INFO *rec_stream,
                                             USHORT *bytes_processed_partial_pmt,
                                             UBYTE  service_type)
{
    ES_LOOP_HEADER es_loop_header;
    USHORT full_pmt_bits_processed;
    USHORT full_pmt_byte_offset_to_es_header;
    USHORT partial_pmt_byte_offset_to_es_header;
    UBYTE hdi_es_type = 0;
    DESCRIPTOR_HEAD desc;
    USHORT es_descriptors_index;
    PMT_SHORTLISTED_STREAM audio_n_subtitle_to_rec;
#ifdef ENABLE_BDL_SUPPORT
    UBYTE file_locator_tag;
#endif /* ENABLE_BDL_SUPPORT */
    ESDESC *es_desc;
    XTVSTREAM_INFO *xtv_stream_info;
    XSTREAM_ENCODING_TYPE  encoding_type;
    XCONNTYPE  xconn_type;

    es_desc = rec_stream->es_desc;


    (void)memset(&audio_n_subtitle_to_rec, 0x00, sizeof(PMT_SHORTLISTED_STREAM));
    XCGetXconnType(xconnection, &xconn_type);
    /* the bits processed in the full pmt is the
    same as in the partial pmt at this point */
    full_pmt_bits_processed = (USHORT)(bytes_processed_partial_pmt[0] * BITS_IN_BYTE);

    /* Get Shortlisted audio and Subtitle ES pids */
    ShortListAudioAndSubTitleToRecord(xconnection,
                                      p_full_pmt,
                                        full_pmt_size,
                                        full_pmt_bits_processed,
                                      &audio_n_subtitle_to_rec,
                                      service_type);

    /* must use actual size here, not guessed size */
    while(full_pmt_bits_processed < ((full_pmt_size - LEN_CRC) * BITS_IN_BYTE))
    {
        full_pmt_byte_offset_to_es_header       = full_pmt_bits_processed >> BITS_TO_BYTES;
        partial_pmt_byte_offset_to_es_header    = bytes_processed_partial_pmt[0];

        xtv_stream_info = &rec_stream->xtv_stream->stream_info_array[rec_stream->xtv_stream->num_of_stream_info];

        xtv_stream_info->encoding_type = XSTREAM_ENCODING_TYPE_LAST;

        /* get the descriptor header */
        ExtractEsLoopHeader(p_full_pmt, &es_loop_header, &full_pmt_bits_processed);

        switch(es_loop_header.stream_type)
        {
            case MPEG_1_AUDIO:
                hdi_es_type = ESD_AUDIO;
                xtv_stream_info->encoding_type = XSTREAM_ENCODING_TYPE_AUDIO_ISO_11172_3;
                break;

            case MPEG_2_AUDIO:
                hdi_es_type = ESD_AUDIO;
                xtv_stream_info->encoding_type = XSTREAM_ENCODING_TYPE_AUDIO_ISO_13818_3;
                break;

            case MPEG_4_AUDIO:
                hdi_es_type = ESD_AUDIO_MPEG4;
                xtv_stream_info->encoding_type = XSTREAM_ENCODING_TYPE_AUDIO_AAC;
                break;

            case MPEG_4_AAC_AUDIO:
                hdi_es_type = ESD_AUDIO_MPEG4_HE_AAC;
                xtv_stream_info->encoding_type = XSTREAM_ENCODING_TYPE_AUDIO_AAC;
                break;

            case MPEG_2_AAC_AUDIO:
                 hdi_es_type =ESD_AUDIO_MPEG2_AAC;
                xtv_stream_info->encoding_type = XSTREAM_ENCODING_TYPE_AUDIO_AAC;
                break;

            case MPEG_1_VIDEO:
            case MPEG_2_VIDEO:
                hdi_es_type = ESD_VIDEO;
                break;

            case HEVC_VIDEO:
                hdi_es_type = ESD_VIDEO_HEVC;
                break;

            case MPEG_4_VIDEO:
                hdi_es_type = ESD_VIDEO_MPEG4;
                break;

            case MPEG_4_PART2_VIDEO:
                hdi_es_type = ESD_VIDEO_MPEG4_P2;
                break;

            case DSMCC_DATA:
                if((SRVC_TYPE_RECORDABLE_INTERACTIVE == service_type)||(XCONNTYPE_LIVE_TO_VERTICAL_DEVICE == xconn_type))
                {
                    hdi_es_type = ESD_DSMCC_OBJ_CAROUSEL;
                }
                else
                {
                    /* initialise with invalid value, not to record DSMCC component for other service types */
                    hdi_es_type = 0x00;
                }
                break;

            case STREAM_ATSC_AC3:
                /* CQ:773480 */
                /* For ATSC AC3, desc.tag == DT_AC3_ATSC_AUDIO_STREAM is not required */
                /* If the stream type and the audio type match, thats enough */
                hdi_es_type = ESD_AUDIO_AC3;
                xtv_stream_info->encoding_type = XSTREAM_ENCODING_TYPE_AUDIO_AC3;
                break;

            case STREAM_SCTE_SUB:
                hdi_es_type = ESD_SUBTITLE;
                break;

            case STREAM_PRIVATE_DATA:
                /* else need to confirm private data stream type refers to a teletext stream */
                hdi_es_type = 0x00; /* initialised with invalid value */
                es_descriptors_index = full_pmt_bits_processed;
                while((es_descriptors_index < es_loop_header.end_of_es_loop) &&
                      (hdi_es_type == 0x00))
                {
                    ExtractDescriptorHeader(p_full_pmt, &es_descriptors_index, &desc);

                    if ((DESCRIPTOR_TAGS)desc.tag == DT_TELETEXT)
                    {
                        hdi_es_type = ESD_TELETEXT;
                        xtv_stream_info->encoding_type = XSTREAM_ENCODING_TYPE_SUBTITLE_ETSI_300_706;
                    }
                    else if ((DESCRIPTOR_TAGS)desc.tag == DT_SUBTITLES)
                    {
                        hdi_es_type = ESD_SUBTITLE;
                        xtv_stream_info->encoding_type = XSTREAM_ENCODING_TYPE_SUBTITLE_ETSI_300_743;
                    }
                    else if ((DESCRIPTOR_TAGS)desc.tag == DT_AC3_DVB_AUDIO_STREAM)
                    {
                        hdi_es_type = ESD_AUDIO_AC3;
                        xtv_stream_info->encoding_type = XSTREAM_ENCODING_TYPE_AUDIO_AC3;
                    }
                    else if ((DESCRIPTOR_TAGS)desc.tag == DT_AC3_PLUS_DVB_AUDIO_STREAM)
                    {
                        hdi_es_type = ESD_AUDIO_DOLBY_PLUS;
                        xtv_stream_info->encoding_type = XSTREAM_ENCODING_TYPE_AUDIO_AC3;
                    }

                    es_descriptors_index = desc.end_of_descriptor;
                }
                break;

#ifdef ENABLE_BDL_SUPPORT
            case BDL_STREAM_PRIVATE_DATA:
            case PRIVATE_SECTIONS:
            {
            	(void)CheckPmtForRecordableBDLContentAvail(xconnection, p_full_pmt, es_loop_header, full_pmt_bits_processed, &hdi_es_type);
            }
            break;
#endif /* ENABLE_BDL_SUPPORT */
            default:
                hdi_es_type = 0x00; /* invalid value */
                break;
        }

        switch(hdi_es_type)
        {
            case ESD_AUDIO:
            case ESD_AUDIO_AC3:
            case ESD_AUDIO_DOLBY_PLUS:
            case ESD_AUDIO_MPEG4:
            case ESD_AUDIO_MPEG4_HE_AAC:
            case ESD_AUDIO_MPEG4_HE_AAC_V2:
            case ESD_AUDIO_MPEG2_AAC:
                if (TRUE == IsAudioStreamShortListed(audio_n_subtitle_to_rec.audios, audio_n_subtitle_to_rec.no_of_audios, es_loop_header.elementary_pid))
                {
                    /* to add this to the partial PMT */
                    memcpy((void*)&p_partial_pmt[partial_pmt_byte_offset_to_es_header],
                    (const void*)&p_full_pmt[full_pmt_byte_offset_to_es_header],
                    (es_loop_header.size_of_es_loop >> BITS_TO_BYTES));

                    xtv_stream_info->lang[0] = 0;
                    xtv_stream_info->lang[1] = 0;
                    xtv_stream_info->lang[2] = 0;
                    xtv_stream_info->lang[3] = 0;
                    GetLanguageCodeInEsLoop(p_full_pmt, full_pmt_bits_processed, es_loop_header.end_of_es_loop, &xtv_stream_info->lang[0]);

                    rec_stream->xtv_stream->num_of_stream_info++;


                    /* add this loop to the partial PMT size */
                    bytes_processed_partial_pmt[0] += es_loop_header.size_of_es_loop >> BITS_TO_BYTES;

                    /* Update es list */
                    es_desc->es_pid = es_loop_header.elementary_pid;
                    es_desc->type = hdi_es_type;
                    es_desc++;
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessPmtForRecordedDescriptors", "Adding Audio pid %d type %d", es_loop_header.elementary_pid, hdi_es_type));
                }
                else
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessPmtForRecordedDescriptors", "Ignore Audio pid %d type %d", es_loop_header.elementary_pid, hdi_es_type));
                }
                break;

            case ESD_SUBTITLE:
                if (TRUE == IsSubtitleStreamShortListed(audio_n_subtitle_to_rec.subtitles, audio_n_subtitle_to_rec.no_of_subtitles, es_loop_header.elementary_pid))
                {
                    /* to add this to the partial PMT */
                    memcpy((void*)&p_partial_pmt[partial_pmt_byte_offset_to_es_header],
                    (const void*)&p_full_pmt[full_pmt_byte_offset_to_es_header],
                    (es_loop_header.size_of_es_loop >> BITS_TO_BYTES));

                    /* add this loop to the partial PMT size */
                    bytes_processed_partial_pmt[0] += es_loop_header.size_of_es_loop >> BITS_TO_BYTES;

                    if(STREAM_SCTE_SUB == es_loop_header.stream_type)
                    {
                        xtv_stream_info->lang[0] = 0;
                        xtv_stream_info->lang[1] = 0;
                        xtv_stream_info->lang[2] = 0;
                        xtv_stream_info->lang[3] = 0;
                        GetLanguageCodeInEsLoop(p_full_pmt, full_pmt_bits_processed, es_loop_header.end_of_es_loop, &xtv_stream_info->lang[0]);

                        rec_stream->xtv_stream->num_of_stream_info++;
                    }
                    else if(STREAM_PRIVATE_DATA == es_loop_header.stream_type)
                    {
                        encoding_type = xtv_stream_info->encoding_type;

                        es_descriptors_index = full_pmt_bits_processed;

                        while(es_descriptors_index < es_loop_header.end_of_es_loop)
                        {
                            ExtractDescriptorHeader(p_full_pmt, &es_descriptors_index, &desc);

                            if ((DESCRIPTOR_TAGS)desc.tag == DT_SUBTITLES)
                            {
                                while(es_descriptors_index < desc.end_of_descriptor)
                                {
                                    xtv_stream_info = &rec_stream->xtv_stream->stream_info_array[rec_stream->xtv_stream->num_of_stream_info];

                                    memcpy(xtv_stream_info->lang, &(p_full_pmt[(es_descriptors_index >> BITS_TO_BYTES)]), ISO639_LANG_CODE_LEN);

                                    xtv_stream_info->lang[0]= (UBYTE)tolower(xtv_stream_info->lang[0]);
                                    xtv_stream_info->lang[1]= (UBYTE)tolower(xtv_stream_info->lang[1]);
                                    xtv_stream_info->lang[2]= (UBYTE)tolower(xtv_stream_info->lang[2]);
                                    xtv_stream_info->lang[3]= 0;

                                    xtv_stream_info->encoding_type = encoding_type;

                                    /* For language code, subtitle type, composition page id & ancillary page id */
                                    es_descriptors_index += (BITS_IN_THREE_BYTES + BITS_IN_BYTE + BITS_IN_SHORT + BITS_IN_SHORT);

                                    rec_stream->xtv_stream->num_of_stream_info++;
                                }

                                break;
                            }
                            else
                            {
                                es_descriptors_index = desc.end_of_descriptor;
                            }
                        }
                    }

                    /* Update es list */
                    es_desc->es_pid = es_loop_header.elementary_pid;
                    es_desc->type = hdi_es_type;
                    es_desc++;
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessPmtForRecordedDescriptors", "Adding Subtitle pid %d type %d", es_loop_header.elementary_pid, hdi_es_type));
                }
                else
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessPmtForRecordedDescriptors", "Ignore Subtitle pid %d type %d", es_loop_header.elementary_pid, hdi_es_type));
                }
                break;

            /* Teletext and video are always recorded */
            case ESD_VIDEO:
            case ESD_VIDEO_HD:
            case ESD_VIDEO_MPEG4:
            case ESD_VIDEO_MPEG4_P2:
            case ESD_VIDEO_MPEG4_HD:
            case ESD_TELETEXT:
            case ESD_DSMCC_OBJ_CAROUSEL:
	    case ESD_VIDEO_HEVC:
                /* this is a standard loop so we need
                to add all this to the partial PMT */
                memcpy((void*)&p_partial_pmt[partial_pmt_byte_offset_to_es_header],
                (const void*)&p_full_pmt[full_pmt_byte_offset_to_es_header],
                (es_loop_header.size_of_es_loop >> BITS_TO_BYTES));

                /* add this loop to the partial PMT size */
                bytes_processed_partial_pmt[0] += es_loop_header.size_of_es_loop >> BITS_TO_BYTES;

                /* Update es list */
                es_desc->es_pid = es_loop_header.elementary_pid;
                es_desc->type = hdi_es_type;
                es_desc++;
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessPmtForRecordedDescriptors", "Adding pid %d type %d", es_loop_header.elementary_pid, hdi_es_type));
                break;

#ifdef ENABLE_BDL_SUPPORT
            case ESD_PRIVATE_DATA:
            {
                if (XCGetConsumerLocatorTag(xconnection, &file_locator_tag) == OK)
                {
                    if(file_locator_tag == XLOCATOR_TYPE_FILE_BDL)
                    {
                        memcpy((void*)&p_partial_pmt[partial_pmt_byte_offset_to_es_header],
                        (const void*)&p_full_pmt[full_pmt_byte_offset_to_es_header],
                        (es_loop_header.size_of_es_loop >> BITS_TO_BYTES));

                        /* add this loop to the partial PMT size */
                        bytes_processed_partial_pmt[0] += es_loop_header.size_of_es_loop >> BITS_TO_BYTES;

                        /* Update es list */
                        es_desc->es_pid = es_loop_header.elementary_pid;
                        es_desc->type = hdi_es_type;
                        es_desc++;

                        BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessPmtForRecordedDescriptors", "Adding private data pid %d type %d", es_loop_header.elementary_pid, hdi_es_type));
                    }
                }
            }
            break;
#endif /* ENABLE_BDL_SUPPORT */

            /* We don't record other streams different than video, subtitles,
            audio and teletext */
            default:
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessPmtForRecordedDescriptors", "Ignore pid %d", es_loop_header.elementary_pid));
                break;
        }
        full_pmt_bits_processed = es_loop_header.end_of_es_loop;
    }
    /* Inidication of the end of the pid list */
    es_desc->es_pid = 0xFFFF;
    es_desc->type = 0x00;
}

/*******************************************************************************
 *
 *  Function Name : IsAudioStreamShortListed
 *  Description   : This function will check whether given Audio ES is
 *                  shortlisted or not.
 *
 *  Parameters    : USHORT *audios              IN
 *                : UBYTE no_of_audios          IN
 *                : USHORT audio_es_pid         IN
 *  Changes       :
 *
 *  Returns       : BOOLEAN TRUE if shortlisted, FALSE otherwise
 *
 ******************************************************************************/
static BOOLEAN IsAudioStreamShortListed(USHORT *audios, UBYTE no_of_audios, USHORT audio_es_pid)
{
    UBYTE indx = 0;
    BOOLEAN short_listed = FALSE;

    for (indx = 0; indx < no_of_audios; indx++)
    {
        if (audios[indx] == audio_es_pid)
        {
            short_listed = TRUE;
            break;
        }
    }

    return (short_listed);
}

/*******************************************************************************
 *
 *  Function Name : IsSubtitleStreamShortListed
 *  Description   : This function will check whether given Subtitle ES is
 *                  shortlisted or not.
 *
 *  Parameters    : USHORT *subtitles               IN
 *                : UBYTE no_of_subtitles           IN
 *                : USHORT subtitle_es_pid          IN
 *  Changes       :
 *
 *  Returns       : BOOLEAN TRUE if shortlisted, FALSE otherwise
 *
 ******************************************************************************/
static BOOLEAN IsSubtitleStreamShortListed(USHORT *subtitles, UBYTE no_of_subtitles, USHORT subtitle_es_pid)
{
    UBYTE indx = 0;
    BOOLEAN short_listed = FALSE;

    for (indx = 0; indx < no_of_subtitles; indx++)
    {
        if (subtitles[indx] == subtitle_es_pid)
        {
            short_listed = TRUE;
            break;
        }
    }

    return (short_listed);
}
/*******************************************************************************
 *
 *  Function Name : ShortListAudioAndSubTitleToRecord
 *  Description   : This function will Loop through Elementary stream loop
 *                : to shortlist Audio and Subtitle strems for recording.
 *
 *  Parameters    : UBYTE  *p_full_pmt                  IN
 *                : USHORT  full_pmt_size               IN
 *                : USHORT  bytes_processed_pmt         IN
 *                : PMT_SHORTLISTED_STREAM  *to_be_rec  OUT
 *  Changes       : *to_be_rec
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void ShortListAudioAndSubTitleToRecord(XCONNECTION xconnection, UBYTE *p_full_pmt, USHORT full_pmt_size, USHORT pmt_bits_processed, PMT_SHORTLISTED_STREAM *to_be_rec, UBYTE  service_type)
{
    ES_LOOP_HEADER          es_loop_header;
    USHORT                  es_descriptors_index;
    USHORT                  full_pmt_bits_processed;
    DESCRIPTOR_HEAD         desc;
    ISO639                  language_code = {{0,0,0}};
    ISO639                  pref_audio_lang = {{0,0,0}};
    ISO639                  pref_subtitle_lang = {{0,0,0}};
    PMT_LANGUAGE_SELECTION  pmt_subtitles = {0};
    PMT_AUDIOS              pmt_audios = {{0}};
    UBYTE                   hdi_es_type = 0;
    ULONG                   language = 0x00;
    BOOLEAN                     b_rec_dsmcc_avail = FALSE;
    COMPONENT_REC_PREFERENCES   audio_subtitle_preference = CORE_CONFIG_AUDIO_SUBTITLE_REC_PREFERRENCE;
    UBYTE                       possible_max_no_of_SR;
    USHORT                      max_comp_per_single_rec;
    BOOLEAN                     b_rec_bdl_content_avail = FALSE;
    XCONNTYPE                   xconn_type;

    possible_max_no_of_SR = GetMaxSRConfigParam();
    max_comp_per_single_rec = (f_max_comp_per_rec/possible_max_no_of_SR);
    XCGetXconnType(xconnection,&xconn_type);

    do
    {
        if(max_comp_per_single_rec < MIN_ES_COMPONENT_FOR_REC)
        {
            break;
        }

        /*CQ1711321 - Max audio count to be recorded should not exceed the below FD per service */
#ifdef CORE_CONFIG_MAX_NO_OF_COMPONENTS_PER_RECORDING
        if(max_comp_per_single_rec > CORE_CONFIG_MAX_NO_OF_COMPONENTS_PER_RECORDING)
        {
            max_comp_per_single_rec = CORE_CONFIG_MAX_NO_OF_COMPONENTS_PER_RECORDING;
        }
#endif /* CORE_CONFIG_MAX_NO_OF_COMPONENTS_PER_RECORDING */

        max_comp_per_single_rec -= 1;/* allot one verifier slot for Video */

        /* Check override language, if it is null then get preferred1 language */
        GetAudioOverrideLanguage(&pref_audio_lang);
        if (pref_audio_lang .lang[0] == 0)
        {
            /* Get preferred Audio language */
            GetAudioPref (PREF1_LANG, &pref_audio_lang);
        }

        /* Get preferred Subtitle language */
        GetSubtitlesPref (PREF1_LANG, &pref_subtitle_lang);

        /* check that the search arrays are initialised */
        if((g_fav_audio_langs.length == 0) ||
           (g_fav_audio_langs.data == NULL) ||
           (g_fav_subtitle_langs.length == 0) ||
           (g_fav_subtitle_langs.data == NULL))
        {
            InitialiseFavouritesSearchArrays();
        }

        full_pmt_bits_processed = pmt_bits_processed;

        while(full_pmt_bits_processed < ((full_pmt_size - LEN_CRC) * BITS_IN_BYTE))
        {
            /* get the descriptor header */
            ExtractEsLoopHeader(p_full_pmt, &es_loop_header, &full_pmt_bits_processed);

            /* If ISO 639 Language descriptor NOT defined, ES will be added to NON Favourite list */
                (void)memset((void*)language_code.lang, 0, ISO639_LANG_DATA_LEN);

            switch(es_loop_header.stream_type)
            {
                    case DSMCC_DATA:
                        if((SRVC_TYPE_RECORDABLE_INTERACTIVE == service_type)||(xconn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE))
                        {
                            b_rec_dsmcc_avail = TRUE;
                        }
                        break;

                case MPEG_1_AUDIO:
                    GetLanguageCodeInEsLoop (p_full_pmt, full_pmt_bits_processed, es_loop_header.end_of_es_loop, language_code.lang);
                    /* Add to MPG1 Audio selection */
                    AddEsToLanguageSelection (&pmt_audios.mpg1, pref_audio_lang.lang, &g_fav_audio_langs, es_loop_header.elementary_pid, language_code.lang);
                    break;

                case MPEG_2_AUDIO:
                    GetLanguageCodeInEsLoop (p_full_pmt, full_pmt_bits_processed, es_loop_header.end_of_es_loop, language_code.lang);
                    /* Add to MPG2 Audio selection */
                    AddEsToLanguageSelection (&pmt_audios.mpg2, pref_audio_lang.lang, &g_fav_audio_langs, es_loop_header.elementary_pid, language_code.lang);
                    break;

                case MPEG_4_AUDIO:
                    GetLanguageCodeInEsLoop (p_full_pmt, full_pmt_bits_processed, es_loop_header.end_of_es_loop, language_code.lang);
                    /* Add to MPG4 Audio selection */
                    AddEsToLanguageSelection (&pmt_audios.mpg4, pref_audio_lang.lang, &g_fav_audio_langs, es_loop_header.elementary_pid, language_code.lang);
                    break;

                case MPEG_4_AAC_AUDIO:
                    GetLanguageCodeInEsLoop (p_full_pmt, full_pmt_bits_processed, es_loop_header.end_of_es_loop, language_code.lang);
                    /* Add to MPG4 Audio selection */
                    AddEsToLanguageSelection (&pmt_audios.mpg4_aac, pref_audio_lang.lang, &g_fav_audio_langs, es_loop_header.elementary_pid, language_code.lang);
                    break;

                case MPEG_2_AAC_AUDIO:
                    GetLanguageCodeInEsLoop (p_full_pmt, full_pmt_bits_processed, es_loop_header.end_of_es_loop, language_code.lang);
                    /* Add to MPG4 Audio selection */
                    AddEsToLanguageSelection (&pmt_audios.mpg2_aac, pref_audio_lang.lang, &g_fav_audio_langs, es_loop_header.elementary_pid, language_code.lang);
                    break;

                case STREAM_ATSC_AC3:
                     /* CQ:773480 */
                    /*No need to check for DT_AC3_ATSC_AUDIO_STREAM. The stream type is enough*/
                    hdi_es_type = ESD_AUDIO_AC3;
                    /* Get Language code for this ES */
                    GetLanguageCodeInEsLoop (p_full_pmt, full_pmt_bits_processed, es_loop_header.end_of_es_loop, language_code.lang);
                    AddEsToLanguageSelection (&pmt_audios.ac3, pref_audio_lang.lang, &g_fav_audio_langs, es_loop_header.elementary_pid, language_code.lang);
                    break;

                case STREAM_SCTE_SUB:
                {
                    /* SCTE subtitles differ from DVB subtitles only in broadcasting
                     * mechanism. So, the signalling to HDI can remain the same. */
                    hdi_es_type = ESD_SUBTITLE;
                    language = 0x00;
                        (void)memset((void*)language_code.lang, 0x00, ISO639_LANG_CODE_LEN );

                    while (full_pmt_bits_processed < es_loop_header.end_of_es_loop)
                    {
                        ExtractDescriptorHeader(p_full_pmt, &full_pmt_bits_processed, &desc);

                        /* Currently we process only Language descriptor, so once you
                         * find that we can as well break.  */
                        if ( desc.tag == (UBYTE)DT_ISO_639_LANGUAGE )
                        {
                            language = RetrieveThreeBytesFromSection(p_full_pmt, &full_pmt_bits_processed);
                            BinaryToIso639(language, &language_code );
                            Iso639ToLower(&language_code);
                            break;
                        }

                        /* Just to keep the math correct! */
                        full_pmt_bits_processed = desc.end_of_descriptor;
                    }

                    /* Just to keep the math correct! */
                    full_pmt_bits_processed = es_loop_header.end_of_es_loop;

                    AddEsToLanguageSelection ( &pmt_subtitles, pref_subtitle_lang.lang,
                                               &g_fav_subtitle_langs,
                                               es_loop_header.elementary_pid,
                                               language_code.lang);

                }
                    break;

                case STREAM_PRIVATE_DATA:
                    hdi_es_type = 0x00; /* initialised with invalid value */
                    es_descriptors_index = full_pmt_bits_processed;
                    while((es_descriptors_index < es_loop_header.end_of_es_loop) &&
                          (hdi_es_type == 0x00))
                    {
                        ExtractDescriptorHeader(p_full_pmt, &es_descriptors_index, &desc);
                        if ((DESCRIPTOR_TAGS)desc.tag == DT_TELETEXT)
                        {
                            hdi_es_type = ESD_TELETEXT;
                        }
                        else if ((DESCRIPTOR_TAGS)desc.tag == DT_SUBTITLES)
                        {
                            hdi_es_type = ESD_SUBTITLE;

                            /* Extract first Subtitle language code, its defined in Subtitle Descriptor itself */
                            memcpy(language_code.lang, &(p_full_pmt[(es_descriptors_index >> BITS_TO_BYTES)]), ISO639_LANG_CODE_LEN);
                            /* CQ 1120227*/
                            Iso639ToLower(&language_code);
                        }
                        else if ((DESCRIPTOR_TAGS)desc.tag == DT_AC3_DVB_AUDIO_STREAM)
                        {
                            hdi_es_type = ESD_AUDIO_AC3;
                        }
                        else if ((DESCRIPTOR_TAGS)desc.tag == DT_AC3_PLUS_DVB_AUDIO_STREAM)
                        {
                            hdi_es_type = ESD_AUDIO_DOLBY_PLUS;
                        }
                        es_descriptors_index = desc.end_of_descriptor;
                    }

                    /* Add to subtitle selection */
                    if (hdi_es_type == ESD_SUBTITLE)
                    {
                        AddEsToLanguageSelection (&pmt_subtitles, pref_subtitle_lang.lang, &g_fav_subtitle_langs, es_loop_header.elementary_pid, language_code.lang);
                    }

                    /* Add to AC3 Audio selection */
                    if (hdi_es_type == ESD_AUDIO_AC3)
                    {
                        /* Get Language code for this ES */
                        GetLanguageCodeInEsLoop (p_full_pmt, full_pmt_bits_processed, es_loop_header.end_of_es_loop, language_code.lang);
                        AddEsToLanguageSelection (&pmt_audios.ac3, pref_audio_lang.lang, &g_fav_audio_langs, es_loop_header.elementary_pid, language_code.lang);
                    }

                    /* Add to AC3+ Audio selection */
                    if (hdi_es_type == ESD_AUDIO_DOLBY_PLUS)
                    {
                        /* Get Language code for this ES */
                        GetLanguageCodeInEsLoop (p_full_pmt, full_pmt_bits_processed, es_loop_header.end_of_es_loop, language_code.lang);
                        AddEsToLanguageSelection (&pmt_audios.ac3_plus, pref_audio_lang.lang, &g_fav_audio_langs, es_loop_header.elementary_pid, language_code.lang);
                    }

                    break;

    /*CQ1504154 - Reservation of ES PID for BDL during recording and allowing of more than 32 ES PIDS for recording*/
#ifdef ENABLE_BDL_SUPPORT
                    case BDL_STREAM_PRIVATE_DATA:
                    case PRIVATE_SECTIONS:
                    {
                        if(TRUE == CheckPmtForRecordableBDLContentAvail(xconnection, p_full_pmt, es_loop_header, full_pmt_bits_processed, &hdi_es_type))
                        {
                            b_rec_bdl_content_avail = TRUE;
                        }
                    }
                    break;
#endif /* ENABLE_BDL_SUPPORT */

                default:
                    break;
            }
            full_pmt_bits_processed = es_loop_header.end_of_es_loop;
        }

        /*************** SHORT LIST AUDIOS ***************/
        ShortlistAudioLanguages (&pmt_audios, to_be_rec->audios, &(to_be_rec->no_of_audios));

        if(TRUE == b_rec_dsmcc_avail)
        {
            max_comp_per_single_rec -= 1;/*reserve one slot for DSMCC component*/

            if(max_comp_per_single_rec == 0)
            {
                to_be_rec->no_of_audios    = 0;
                break;
            }
        }

        if(TRUE == b_rec_bdl_content_avail)
        {
            max_comp_per_single_rec -= 1;/*reserve one slot for recordable BDL content*/

            if(max_comp_per_single_rec == 0)
            {
                to_be_rec->no_of_audios    = 0;
                break;
            }
        }

        /*************** SHORT LIST SUBTITLES ***************/
        /* Add Preferred Subtitle language if any */
        if (pmt_subtitles.preferred != 0)
        {
            to_be_rec->subtitles[0] = pmt_subtitles.preferred;
            to_be_rec->no_of_subtitles = 1;
        }

        /*CQ1493527-Enhancement of 10+ audio and 10+ subtitle support in Core */
        if(max_comp_per_single_rec == 1)
        {
            if(audio_subtitle_preference == SUBTITLE_LANGUAGE_PREFERRED_OVER_AUDIO)
            {
                to_be_rec->no_of_audios = 0;
            }
            else if((audio_subtitle_preference == AUDIO_LANGUAGE_PREFERRED_OVER_SUBTITLE) && (to_be_rec->no_of_audios > 0))
            {
                to_be_rec->no_of_audios = 1;
                to_be_rec->no_of_subtitles = 0;
            }
        }

        if( (audio_subtitle_preference == NO_LANGUAGE_PREFERENCE) ||
            (((max_comp_per_single_rec > 1) ||
            ((max_comp_per_single_rec == 1) && ((to_be_rec->no_of_audios == 0) && (to_be_rec->no_of_subtitles == 0)))) && (audio_subtitle_preference != NO_LANGUAGE_PREFERENCE)))
        {
            /* Shortlist Subtitle languages to be recorded among Favourite and Non favourites */
            ShortlistSelectedLanguages (&pmt_subtitles, to_be_rec->subtitles, &(to_be_rec->no_of_subtitles));
        }

        if((max_comp_per_single_rec > 0) && ((to_be_rec->no_of_audios != 0) || (to_be_rec->no_of_subtitles != 0)))
        {
            SelectionOfAudioAndSubTitleToRecord(&(to_be_rec->no_of_audios), &(to_be_rec->no_of_subtitles), max_comp_per_single_rec);
        }
    }while(FALSE);
}

/*CQ1493527-Enhancement of 10+ audio and 10+ subtitle support in Core */
/*******************************************************************************
 *
 *  Function Name : SelectionOfAudioAndSubTitleToRecord
 *  Description   : This function will do the selection of audios and subtitles
 *                : based on the Audio/aubtitle preference and availability of the ECM slots
 *
 *  Parameters    : UBYTE *no_of_audios  							IN/OUT
 *                : UBYTE *no_of_subtitles                          IN/OUT
 *                : USHORT max_comp_per_single_rec                  IN
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void SelectionOfAudioAndSubTitleToRecord(UBYTE *no_of_audios, UBYTE *no_of_subtitles, USHORT max_comp_per_single_rec)
{
    UBYTE   min_audio = CORE_CONFIG_MIN_AUDIO_REC_SELECTION;
    UBYTE   min_subtitle = CORE_CONFIG_MIN_SUBTITLE_REC_SELECTION;
    UBYTE   free_ecm_slot = max_comp_per_single_rec;
    UBYTE   no_of_audio_copy = *no_of_audios;
    UBYTE   no_of_subtitle_copy = *no_of_subtitles;
    COMPONENT_REC_PREFERENCES audio_subtitle_preference = CORE_CONFIG_AUDIO_SUBTITLE_REC_PREFERRENCE;

    if((audio_subtitle_preference == NO_LANGUAGE_PREFERENCE) ||
       (((no_of_audio_copy + no_of_subtitle_copy) > max_comp_per_single_rec) && (audio_subtitle_preference != NO_LANGUAGE_PREFERENCE)))
    {
        switch(audio_subtitle_preference)
        {
            case AUDIO_LANGUAGE_PREFERRED_OVER_SUBTITLE:
            {
                /* if addition of min_audio & min_subtitle is less than max_comp_per_single_rec,
                  then selection will be done in the order like 1. Min subtitle
                  2. available audios in PMT 3. Rest of available subtitles based on the remaining slot */
                if((min_audio + min_subtitle) <= max_comp_per_single_rec)
                {
                    if(min_subtitle > no_of_subtitle_copy)
                    {
                        min_subtitle = no_of_subtitle_copy;
                    }

                    free_ecm_slot   -= min_subtitle;
                    *no_of_subtitles = min_subtitle;
                    *no_of_audios    = 0;

                    if((free_ecm_slot > 0) && (free_ecm_slot > no_of_audio_copy))
                    {
                        free_ecm_slot -= no_of_audio_copy;
                        *no_of_audios  = no_of_audio_copy;
                    }
                    else if(free_ecm_slot <= no_of_audio_copy)
                    {
                        *no_of_audios = free_ecm_slot;
                        free_ecm_slot -= free_ecm_slot;
                    }

                    if((free_ecm_slot > 0) && (free_ecm_slot < (no_of_subtitle_copy - *no_of_subtitles)))
                    {
                        *no_of_subtitles += free_ecm_slot;
                        free_ecm_slot -= free_ecm_slot;
                    }
                }
                /* if addition of min_audio & min_subtitle is greater than max_comp_per_single_rec and
                   min_audio is less than max_comp_per_single_rec, then selection will be done in the below order like
                   1. Min audio, 2. Min subtitle, 2. rest of available audios in PMT if slot is free
                   4. Rest of available subtitles based on the remaining slot */
                else if(((min_audio + min_subtitle) > max_comp_per_single_rec) && (min_audio < max_comp_per_single_rec))
                {
                    if(min_audio > no_of_audio_copy)
                    {
                        min_audio = no_of_audio_copy;
                    }

                    free_ecm_slot -= min_audio;
                    *no_of_audios  = min_audio;
                    *no_of_subtitles = 0;

                    if(min_subtitle > no_of_subtitle_copy)
                    {
                        min_subtitle = no_of_subtitle_copy;
                    }

                    if((free_ecm_slot > 0) && (free_ecm_slot > min_subtitle))
                    {
                        free_ecm_slot -= min_subtitle;
                        *no_of_subtitles  = min_subtitle;
                    }
                    else if(free_ecm_slot <= min_subtitle)
                    {
                        *no_of_subtitles = free_ecm_slot;
                        free_ecm_slot -= free_ecm_slot;
                    }

                    if((free_ecm_slot > 0) && (free_ecm_slot > (no_of_audio_copy - *no_of_audios)))
                    {
                        free_ecm_slot -= (no_of_audio_copy - *no_of_audios);
                        *no_of_audios += (no_of_audio_copy - *no_of_audios);
                    }
                    else if(free_ecm_slot > 0)
                    {
                        *no_of_audios += free_ecm_slot;
                        free_ecm_slot -= free_ecm_slot;
                    }

                    if((free_ecm_slot > 0) && (free_ecm_slot < (no_of_subtitle_copy - *no_of_subtitles)))
                    {
                        *no_of_subtitles += free_ecm_slot;
                        free_ecm_slot -= free_ecm_slot;
                    }
                }
                /* if min_audio is greater than max_comp_per_single_rec and available audio in PMT is less than max_comp_per_single_rec
                   then selection will be done in the below order like
                   1. All available audios in PMT based on the slot
                   4. if slot is free then subtitle will be filled on the slot */
                else if(no_of_audio_copy < max_comp_per_single_rec)
                {
                    free_ecm_slot -= no_of_audio_copy;
                    *no_of_audios  = no_of_audio_copy;

                    if(no_of_subtitle_copy > (max_comp_per_single_rec - *no_of_audios))
                    {
                        free_ecm_slot   -= (max_comp_per_single_rec - *no_of_audios);
                        *no_of_subtitles = (max_comp_per_single_rec - *no_of_audios);
                    }
                }
                /* if none of the if condition is matches, then all the slot will be used for filling the audios */
                else
                {
                    free_ecm_slot -= max_comp_per_single_rec;
                    *no_of_audios  = max_comp_per_single_rec;
                    *no_of_subtitles = 0;
                }
            }
                break;

            case SUBTITLE_LANGUAGE_PREFERRED_OVER_AUDIO:
            {
                /* if addition of min_audio & min_subtitle is less than max_comp_per_single_rec,
                  then selection will be done in the order like 1. Min audio
                  2. available subtitles in PMT 3. Rest of available audios based on the remaining slot */
                if((min_audio + min_subtitle) <= max_comp_per_single_rec)
                {
                    if(min_audio > no_of_audio_copy)
                    {
                        min_audio = no_of_audio_copy;
                    }

                    free_ecm_slot -= min_audio;
                    *no_of_audios  = min_audio;
                    *no_of_subtitles = 0;

                    if((free_ecm_slot > 0) && (free_ecm_slot > no_of_subtitle_copy))
                    {
                        free_ecm_slot -= no_of_subtitle_copy;
                        *no_of_subtitles  = no_of_subtitle_copy;
                    }
                    else if(free_ecm_slot <= no_of_subtitle_copy)
                    {
                        *no_of_subtitles = free_ecm_slot;
                        free_ecm_slot -= free_ecm_slot;
                    }

                    if((free_ecm_slot > 0) && (free_ecm_slot < (no_of_audio_copy - *no_of_audios)))
                    {
                        *no_of_audios += free_ecm_slot;
                        free_ecm_slot -= free_ecm_slot;
                    }
                }
                /* if addition of min_audio & min_subtitle is greater than max_comp_per_single_rec and
                   min_subtitle is less than max_comp_per_single_rec, then selection will be done in the below order like
                   1. Min subtitle, 2. Min audio, 2. rest of available subtitles in PMT if slot is free
                   4. Rest of available audios based on the remaining slot */
                else if(((min_audio + min_subtitle) > max_comp_per_single_rec) && (min_subtitle < max_comp_per_single_rec))
                {
                    if(min_subtitle > no_of_subtitle_copy)
                    {
                        min_subtitle = no_of_subtitle_copy;
                    }

                    free_ecm_slot -= min_subtitle;
                    *no_of_subtitles = min_subtitle;
                    *no_of_audios = 0;

                    if(min_audio > no_of_audio_copy)
                    {
                        min_audio = no_of_audio_copy;
                    }

                    if((free_ecm_slot > 0) && (free_ecm_slot > min_audio))
                    {
                        free_ecm_slot -= min_audio;
                        *no_of_audios = min_audio;
                    }
                    else if(free_ecm_slot <= min_audio)
                    {
                        *no_of_audios = free_ecm_slot;
                        free_ecm_slot -= free_ecm_slot;
                    }

                    if((free_ecm_slot > 0) && (free_ecm_slot > (no_of_subtitle_copy - *no_of_subtitles)))
                    {
                        free_ecm_slot -= (no_of_subtitle_copy - *no_of_subtitles);
                        *no_of_subtitles += (no_of_subtitle_copy - *no_of_subtitles);
                    }
                    else if(free_ecm_slot > 0)
                    {
                        *no_of_subtitles += free_ecm_slot;
                        free_ecm_slot -= free_ecm_slot;
                    }

                    if((free_ecm_slot > 0) && (free_ecm_slot < (no_of_audio_copy - *no_of_audios)))
                    {
                        *no_of_audios += free_ecm_slot;
                        free_ecm_slot -= free_ecm_slot;
                    }
                }
                /* if min_subtitle is greater than max_comp_per_single_rec and available subtitle in PMT is less than max_comp_per_single_rec
                   then selection will be done in the below order like
                   1. All available subtitles in PMT based on the slot
                   4. if slot is free then audio will be filled on the slot */
                else if(no_of_subtitle_copy < max_comp_per_single_rec)
                {
                    free_ecm_slot -= no_of_subtitle_copy;
                    *no_of_subtitles  = no_of_subtitle_copy;

                    if(no_of_audio_copy > (max_comp_per_single_rec - *no_of_subtitles))
                    {
                        free_ecm_slot -= (max_comp_per_single_rec - *no_of_subtitles);
                        *no_of_audios  = (max_comp_per_single_rec - *no_of_subtitles);
                    }
                }
                /* if none of the if condition is matches, then all the slot will be used for filling the subtitles */
                else
                {
                    free_ecm_slot    -= max_comp_per_single_rec;
                    *no_of_subtitles  = max_comp_per_single_rec;
                    *no_of_audios  = 0;
                }
            }
                break;

            case NO_LANGUAGE_PREFERENCE:
            {
                /* This is for maintaining the previous product behaviour */
                *no_of_audios    = ((*no_of_audios > EVOLUTION_MAX_AUDIO_SUB_LANGUAGES)? EVOLUTION_MAX_AUDIO_SUB_LANGUAGES: (*no_of_audios));
                *no_of_subtitles = ((*no_of_subtitles > EVOLUTION_MAX_AUDIO_SUB_LANGUAGES)? EVOLUTION_MAX_AUDIO_SUB_LANGUAGES: (*no_of_subtitles));
            }
                break;

            default:
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectionOfAudioAndSubTitleToRecord"," Project has to set either Audio priority or subtitle priority in configuration"));
                break;
        }
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectionOfAudioAndSubTitleToRecord","ECM components used for this Recording is %d Audio count is %d subtitle count is %d",(max_comp_per_single_rec-free_ecm_slot), *no_of_audios, *no_of_subtitles));
}

/*******************************************************************************
 *
 *  Function Name : AddEsToLanguageSelection
 *  Description   : This function will Add ES to language selection list
 *                : by considering the preferred, Favourite languages
 *
 *  Parameters    : PMT_LANGUAGE_SELECTION *pmt_language_selection  IN/OUT
 *                : ISO639 pref_lang                                IN
 *                : XDATA *favourite_langs                          IN
 *                : USHORT es_pid                                   IN
 *                : ISO639 es_lang                                  IN
 *  Changes       : *pmt_language_selection
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void AddEsToLanguageSelection (PMT_LANGUAGE_SELECTION *pmt_language_selection, UBYTE *pref_lang, XDATA *favourite_langs, USHORT es_pid, UBYTE *es_lang)
{
     ULONG preflang = 0;
     ULONG eslang = 0;
    /* ES Language defined */
    if ((es_lang[0] != 0) && (es_lang[1] != 0) && (es_lang[2] != 0))
    {
        preflang = ( (pref_lang[0] * (ULONG)SHORT_OFFSET ) + ( pref_lang[1] * (ULONG)BYTE_OFFSET ) +
                    ( pref_lang[2] ) );
        eslang = ( (es_lang[0] * (ULONG)SHORT_OFFSET ) + ( es_lang[1] * (ULONG)BYTE_OFFSET ) +
                    ( es_lang[2] ) );

        /* If more than one preferred found, add it to Favourite list */
        if ((pmt_language_selection->preferred == 0) && ((OK == memcmp(pref_lang, es_lang, ISO639_LANG_DATA_LEN))
                                                       ||(isAlternateLanguageMatched(preflang,eslang)== TRUE)))
        {
            /* Preferred language */
            pmt_language_selection->preferred = es_pid;
        }
        else if (TRUE == IsFavouriteLanguage(es_lang, favourite_langs))
        {
            /* Favourite language, add to Fav list */
            if (pmt_language_selection->no_of_favourites < MAX_AUDIO_OR_SUB_LANGUAGES)
            {
                pmt_language_selection->favourites[pmt_language_selection->no_of_favourites++] = es_pid;
            }
        }
        else
        {
            /* Non Favourite launguage, add to Non Favourite list */
            if (pmt_language_selection->no_of_non_favourites < MAX_AUDIO_OR_SUB_LANGUAGES)
            {
                pmt_language_selection->non_favourites[pmt_language_selection->no_of_non_favourites++] = es_pid;
            }
        }
    }
    /* ES Language NOT defined */
    else
    {
        /* Non Favourite launguage, add to Non Favourite list */
        if (pmt_language_selection->no_of_non_favourites < MAX_AUDIO_OR_SUB_LANGUAGES)
        {
            pmt_language_selection->non_favourites[pmt_language_selection->no_of_non_favourites++] = es_pid;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : ShortlistSelectedLanguages
 *  Description   : This function will shortlist ES from selected languages
 *                : among Favourite and Non Favourites upto
 *                : free slots available
 *
 *  Parameters    : PMT_LANGUAGE_SELECTION *pmt_language_selection  IN
 *                : USHORT streams[]                                IN/OUT
 *                : UBYTE *no_of_streams                            IN/OUT
 *  Changes       : streams[], *no_of_streams
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void ShortlistSelectedLanguages (PMT_LANGUAGE_SELECTION *pmt_language_selection, USHORT *streams, UBYTE *no_of_streams)
{
    UBYTE count = 0;
    UBYTE indx = 0;

    /* Consider already shortlisted stream count */
    count = *no_of_streams;

    /* Add Favourite languages, till the slots available */
    for (indx = 0; (indx < pmt_language_selection->no_of_favourites && count < MAX_AUDIO_OR_SUB_LANGUAGES); indx++, count++)
    {
        streams[count] = pmt_language_selection->favourites[indx];
    }

    /* Add Non Favourite languages, till the slots available */
    for (indx = 0; (indx < pmt_language_selection->no_of_non_favourites && count < MAX_AUDIO_OR_SUB_LANGUAGES); indx++, count++)
    {
        streams[count] = pmt_language_selection->non_favourites[indx];
    }

    *no_of_streams = count;
}

/*******************************************************************************
 *
 *  Function Name : ShortlistAudioLanguages
 *  Description   : This function will shortlist ES from selected audio languages
 *                : among Favourite and Non Favourites upto
 *                : free slots available all AC3, MPG2, MPG1
 *
 *  Parameters    : PMT_AUDIOS *pmt_audios          IN
 *                : USHORT audio_streams[]          IN/OUT
 *                : UBYTE *no_of_streams            IN/OUT
 *  Changes       : streams[], *no_of_streams
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void ShortlistAudioLanguages (PMT_AUDIOS *pmt_audios, USHORT *audio_streams, UBYTE *no_of_streams)
{
    DOLBYDIGITAL_STATUS     dd_status = DD_NEVER;
    BOOLEAN dolby_enabled = FALSE;
    USHORT preferred_streams[MAX_PREFERRED_STREAM_SIZE] = {0};
    /* The initial size of this array was five.
     * But to remove klocwork warning, we have increased to 10. */
    UBYTE preferred_count = 0;
    UBYTE indx =0;

    /* No stream short listed initially */
    *no_of_streams = 0;

    /* Get Dolby digital status */
    dd_status = GetDolbyDigitalEnableStatus();

    if ((dd_status == DD_PREFERRED) || (dd_status == DD_ONLY)||(dd_status == DD_AND_MPEG))
    {
        dolby_enabled = TRUE;
    }

    /* If Dolby enabled consider AC3 streams */
    if (TRUE == dolby_enabled)
    {
        /* Shortlist Audio languages to be recorded among ** AC3+ ** Favourite and Non favourites */
        ShortlistSelectedLanguages (&pmt_audios->ac3_plus, audio_streams, no_of_streams);

        /* Shortlist Audio languages to be recorded among ** AC3 ** Favourite and Non favourites */
        ShortlistSelectedLanguages (&pmt_audios->ac3, audio_streams, no_of_streams);
    }

    /* Shortlist Audio languages to be recorded among ** MPG4 AAC ** Favourite and Non favourites */
    ShortlistSelectedLanguages (&pmt_audios->mpg4_aac, audio_streams, no_of_streams);

    /* Shortlist Audio languages to be recorded among ** MPG2 AAC ** Favourite and Non favourites */
    ShortlistSelectedLanguages (&pmt_audios->mpg2_aac, audio_streams, no_of_streams);

    /* Shortlist Audio languages to be recorded among ** MPG4 ** Favourite and Non favourites */
    ShortlistSelectedLanguages (&pmt_audios->mpg4, audio_streams, no_of_streams);

    /* Shortlist Audio languages to be recorded among ** MPG2 ** Favourite and Non favourites */
    ShortlistSelectedLanguages (&pmt_audios->mpg2, audio_streams, no_of_streams);

    /* Shortlist Audio languages to be recorded among ** MPG1 ** Favourite and Non favourites */
    ShortlistSelectedLanguages (&pmt_audios->mpg1, audio_streams, no_of_streams);

    if (dd_status == DD_NOT_PREFERRED)
    {
        /*CQ 1124927: Not able to record DD+ radio service*/
        ShortlistSelectedLanguages (&pmt_audios->ac3_plus, audio_streams, no_of_streams);
        ShortlistSelectedLanguages (&pmt_audios->ac3, audio_streams, no_of_streams);
    }

    /* If Dolby enabled, Preferred AC3+ stream to be considered first */
    if ((TRUE == dolby_enabled) && (pmt_audios->ac3_plus.preferred != 0))
    {
        preferred_streams[preferred_count++] = pmt_audios->ac3_plus.preferred;
    }

    /* If Dolby enabled, Preferred AC3 stream to be considered first */
    if ((TRUE == dolby_enabled) && (pmt_audios->ac3.preferred != 0))
    {
        preferred_streams[preferred_count++] = pmt_audios->ac3.preferred;
    }

    /* MPG 4 AAC Preferred, add to preferred stream */
    if (pmt_audios->mpg4_aac.preferred != 0)
    {
        preferred_streams[preferred_count++] = pmt_audios->mpg4_aac.preferred;
    }

    /* MPG 2 AAC Preferred, add to preferred stream */
    if (pmt_audios->mpg2_aac.preferred != 0)
    {
        preferred_streams[preferred_count++] = pmt_audios->mpg2_aac.preferred;
    }

    /* MPG 4 Preferred, add to preferred stream */
    if (pmt_audios->mpg4.preferred != 0)
    {
        preferred_streams[preferred_count++] = pmt_audios->mpg4.preferred;
    }

    /* MPG 2 Preferred, add to preferred stream */
    if (pmt_audios->mpg2.preferred != 0)
    {
        preferred_streams[preferred_count++] = pmt_audios->mpg2.preferred;
    }

    /* MPG 1 Preferred, add to preferred stream */
    if (pmt_audios->mpg1.preferred != 0)
    {
        preferred_streams[preferred_count++] = pmt_audios->mpg1.preferred;
    }

    /* If Dolby disabled, Preferred AC3+ stream to be considered last, to add if free slots available */
    if ((FALSE == dolby_enabled) && (pmt_audios->ac3_plus.preferred != 0))
    {
        preferred_streams[preferred_count++] = pmt_audios->ac3_plus.preferred;
    }

    /* If Dolby disabled, Preferred AC3 stream to be considered last, to add if free slots available */
    if ((FALSE == dolby_enabled) && (pmt_audios->ac3.preferred != 0))
    {
        preferred_streams[preferred_count++] = pmt_audios->ac3.preferred;
    }

    /* "Preferred to be given priority" over Favourite so make room to store if slots are full */
    /* CQ1285236 */
    if ( (*no_of_streams == MAX_AUDIO_OR_SUB_LANGUAGES) && (preferred_count > 0) )
    {
        *no_of_streams = MAX_AUDIO_OR_SUB_LANGUAGES - 1;
    }

    if((*no_of_streams + preferred_count) > MAX_AUDIO_OR_SUB_LANGUAGES)
    {
        preferred_count = MAX_AUDIO_OR_SUB_LANGUAGES - *no_of_streams;
    }

    /* Allocate the slot from 0th index of array instead of putting it atlast*/
    for(indx = *no_of_streams; indx > 0; indx--)
    {
        audio_streams[indx + preferred_count - 1] = audio_streams[indx - 1];
    }

    /* Fill the preference audios at first */
    for(indx = 0; (indx < preferred_count && indx < MAX_PREFERRED_STREAM_SIZE); indx++)
    {
        audio_streams[indx] = preferred_streams[indx];
        *no_of_streams = *no_of_streams + 1;
    }
}

/*******************************************************************************
 *
 *  Function Name : IsFavouriteLanguage
 *  Description   : This function will run throught a string
 *                : ISO639_LANG_DATA_LEN bytes at a time (3) and search for
 *                : a ISO639 language code
 *
 *  Parameters    : UBYTE *p_lang_code         IN
 *                : XCDATA* p_fav_array        IN
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN IsFavouriteLanguage(UBYTE *p_lang_code, XDATA* p_fav_array)
{
    USHORT i;
    BOOLEAN favourite = FALSE;

    if((p_fav_array->length > 0) &&
       (p_fav_array->data != NULL) &&
       ((p_fav_array->length % ISO639_LANG_DATA_LEN) == 0))
    {
        /* serach the string stepping ISO639_LANG_DATA_LEN bytes at a time */
        for(i = 0; i < p_fav_array->length; i += ISO639_LANG_DATA_LEN)
        {
            if(memcmp(&(p_fav_array->data[i]), p_lang_code, ISO639_LANG_DATA_LEN) == OK)
            {
                favourite = TRUE;
                break;
            }
        }
    }

    return (favourite);
}

/*******************************************************************************
 *
 *  Function Name : GetLanguageCodeInEsLoop
 *  Description   : This function will run throught a ES loop descriptors
 *                : to get the ISO639 Language code specified
 *
 *  Parameters    : UBYTE  *p_full_pmt                  IN
 *                : USHORT full_pmt_bits_processed      IN
 *                : USHORT end_of_es_loop               IN
 *                : UBYTE *language_code                OUT
 *  Changes       :
 *  Returns       :
 *
 *
 ******************************************************************************/
static void GetLanguageCodeInEsLoop(UBYTE *p_full_pmt, USHORT full_pmt_bits_processed, USHORT end_of_es_loop, UBYTE *language_code)
{
    DESCRIPTOR_HEAD desc;
    USHORT          es_descriptors_index;

    es_descriptors_index = full_pmt_bits_processed;

    while(es_descriptors_index < end_of_es_loop)
    {
        ExtractDescriptorHeader(p_full_pmt, &es_descriptors_index, &desc);

        if ((DESCRIPTOR_TAGS)desc.tag == DT_ISO_639_LANGUAGE)
        {
            memcpy(language_code, &(p_full_pmt[(es_descriptors_index >> BITS_TO_BYTES)]), ISO639_LANG_CODE_LEN);
            /*CQ 1120227*/
            language_code[0]= (UBYTE)tolower(language_code[0]);
            language_code[1]= (UBYTE)tolower(language_code[1]);
            language_code[2]= (UBYTE)tolower(language_code[2]);
            break;
        }
        else
        {
            es_descriptors_index = desc.end_of_descriptor;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : AddCrcToBuffer
 *  Description   : This function will generate a new CRC for the buffer
 *                : p_buffer, then append it to the end of the buffer.
 *
 *  Parameters    : UBYTE *p_buffer
 *  Changes       : p_buffer
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN AddCrcToBuffer(UBYTE *p_buffer)
{
    ULONG CRC;
    ULONG mpeg_crc;
    SHORT offset;
    SHORT crc_data_length;
    UBYTE *addr;

    static const ULONG mask_CRC[] = {0x00000000L,
                                     0x04c11db7L,
                                     0x09823b6eL,
                                     0x0d4326d9L,
                                     0x130476dcL,
                                     0x17c56b6bL,
                                     0x1a864db2L,
                                     0x1e475005L,
                                     0x2608edb8L,
                                     0x22c9f00fL,
                                     0x2f8ad6d6L,
                                     0x2b4bcb61L,
                                     0x350c9b64L,
                                     0x31cd86d3L,
                                     0x3c8ea00aL,
                                     0x384fbdbdL};

    addr = p_buffer;
    offset = 0;
    CRC = 0xffffffffL;
    crc_data_length = (((addr[offset + 1] << 8) | addr[offset + 2]) & 0xfff) - 1;

    /* calculate the CRC for the new partial PMT */
    do
    {
        CAL_MCRC(CRC, addr[offset]);
    }
    while(++offset < crc_data_length);

    /* write the CRC to the buffer */
    addr[crc_data_length] = (UBYTE)((CRC >> 24) & 0xFF);
    addr[crc_data_length + 1] = (UBYTE)((CRC >> 16) & 0xFF);
    addr[crc_data_length + 2] = (UBYTE)((CRC >> 8) & 0xFF);
    addr[crc_data_length + 3] = (UBYTE)(CRC & 0xFF);

    /* test the CRC */
    /* extract the PMT CRC from buffer */
    mpeg_crc = ((ULONG)addr[crc_data_length] << 24) | ((ULONG)addr[crc_data_length + 1] << 16) |
                ((ULONG)addr[crc_data_length + 2] << 8) | ((ULONG)addr[crc_data_length + 3]);

    /* compare with calculated */
    if((CRC & 0xffffffffL) != (mpeg_crc & 0xffffffffL))
    {
        return(FALSE);  /* failed */
    }
    else
    {
        return(TRUE);   /* passed */
    }
}


/*******************************************************************************
 *
 *  Function Name : NumOfPids
 *  Description   : This function will count the number of ES PID's found and
 *                : recorded for this partail PMT.
 *                    We are using PID=0xFFFF and Type=0x00 to set the end of the
 *                    PID list because type 0x00 is reserved and PID 0xFFFF is
 *                    not used by valid elementary streams.
 *
 *  Parameters    : ESDESC *es_desc         IN
 *  Changes       :
 *  Returns       : UBYTE
 *
 ******************************************************************************/
static UBYTE NumOfPids(ESDESC *es_desc)
{
    UBYTE i = 0;

    /* count the number of pids in the array */
    while((es_desc->es_pid != 0xFFFF) &&
          (es_desc->type != 0x00))
    {
        es_desc++;
        i++;
    }
    return(i);
}

/*CQ1493527-Enhancement of 10+ audio and 10+ subtitle support in Core */
/*******************************************************************************
 *
 *  Function Name : ActionSetMaxEcmComponents
 *  Description   : This function is used to get the max no of ECM component can be descramled simulataneously
 *
 *  Parameters    : payload
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSetMaxEcmComponents(void *payload)
{
    STATUS status = NOT_OK;
    int max_ecm_comp_supported = 0;

    do
    {
        if(NULL == payload)
        {
            break;
        }

        max_ecm_comp_supported = *((int*)payload);

        if(max_ecm_comp_supported <= LIVE_MAX_COMPONENT_COUNT)
        {
            break;
        }

        f_max_comp_per_rec = (max_ecm_comp_supported - LIVE_MAX_COMPONENT_COUNT);

        status = OK;

    }while(0);

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSetMaxEcmComponents","status: [%u] Max ECM Component supported by verifier is[%u] at ActionSetMaxEcmComponents", status, max_ecm_comp_supported ));

    return status;
}

/*CQ1504154 - Reservation of ES PID for BDL during recording and allowing of more than 32 ES PIDS for recording*/
#ifdef ENABLE_BDL_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CheckPmtForRecordableBDLContentAvail
 *  Description   : This function is used to check the PMT for discover the recordable BDL is available or not.
 *
 *  Parameters    : XCONNECTION xconnection             IN
 *                  UBYTE *p_full_pmt                   IN/OUT
 *                  ES_LOOP_HEADER es_loop_header       IN
 *                  USHORT full_pmt_bits_processed      IN
 *                  USHORT es_descriptors_index         IN
 *                  UBYTE *p_hdi_es_type                OUT
 *  Changes       :
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
static BOOLEAN CheckPmtForRecordableBDLContentAvail(XCONNECTION xconnection,
                                                    UBYTE *p_full_pmt,
                                                    ES_LOOP_HEADER es_loop_header,
                                                    USHORT full_pmt_bits_processed,
                                                    UBYTE *p_hdi_es_type)
{
    DESCRIPTOR_HEAD desc;
    USHORT es_descriptors_index;
    UBYTE file_locator_tag;
    USHORT data_broad_caster_id;
    UBYTE section_type;
    UBYTE section_data_length;
    BOOLEAN b_rec_bdl_content_avail = FALSE;

    switch(es_loop_header.stream_type)
    {
        case BDL_STREAM_PRIVATE_DATA:
        {
            *p_hdi_es_type = 0x00; /* initialised with invalid value */

            if(XCGetConsumerLocatorTag(xconnection, &file_locator_tag) == OK)
            {
                if(file_locator_tag == XLOCATOR_TYPE_FILE_BDL)
                {
                    BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessPmtForRecordedDescriptors", "BDL Private Data Found"));
                    *p_hdi_es_type = ESD_PRIVATE_DATA;
                    b_rec_bdl_content_avail = TRUE;
                }
            }
        }
            break;

        case PRIVATE_SECTIONS:
        {
            *p_hdi_es_type = 0x00; /* initialised with invalid value */

            if(XCGetConsumerLocatorTag(xconnection, &file_locator_tag) == OK)
            {
                BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessPmtForRecordedDescriptors", "Private Sections Found file_locator_tag %d", file_locator_tag));

                if(file_locator_tag == XLOCATOR_TYPE_FILE_BDL)
                {
                    es_descriptors_index = full_pmt_bits_processed;
                    while((es_descriptors_index < es_loop_header.end_of_es_loop) &&
                          (*p_hdi_es_type == 0x00))
                    {
                        ExtractDescriptorHeader(p_full_pmt, &es_descriptors_index, &desc);

                        BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessPmtForRecordedDescriptors", "desc tag %d",
                                    desc.tag));

                        if(desc.tag == (UBYTE)DT_DATA_BROADCAST_ID)
                        {
                            data_broad_caster_id = RetrieveShortFromSection(p_full_pmt, &es_descriptors_index);

                            BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessPmtForRecordedDescriptors", "data_broad_caster_id %d",
                                        data_broad_caster_id));

                            if(data_broad_caster_id == NDS_DATA_BROADCASTER_ID)
                            {
                                while(es_descriptors_index < (desc.end_of_descriptor-2)) /* -2 because databroadcaster is extracted */
                                {
                                    section_type = RetrieveByteFromSection(p_full_pmt, &es_descriptors_index);
                                    section_data_length = RetrieveByteFromSection(p_full_pmt, &es_descriptors_index);

                                    BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ExtractStreamComponentInfo", "section_type %d section_data_length %d",
                                                section_type,
                                                section_data_length));

                                    if(section_type == DATA_BROADCASTER_ID_SECTION_TYPE_CNP) /* CNP found */
                                    {
                                        *p_hdi_es_type = ESD_PRIVATE_DATA;
                                        b_rec_bdl_content_avail = TRUE;
                                        BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessPmtForRecordedDescriptors", "CNP Found"));

                                        break;
                                    }
                                    /* As currently we are not going to parse the section data just increment the bits processed */
                                    es_descriptors_index = es_descriptors_index + (section_data_length * BITS_IN_BYTE);
                                }
                            }
                        }
                        es_descriptors_index = desc.end_of_descriptor;
                    }
                }
            }
        }
            break;

        default:
            break;
    }

    return b_rec_bdl_content_avail;
}
#endif /* ENABLE_BDL_SUPPORT */

