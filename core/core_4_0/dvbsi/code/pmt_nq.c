/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : DVBSI: PMT API and processing functions
*  File Name           : PMT_NQ.c
*  Author              : Chris Power
*  Originated          : 27/6/01
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.36  $$Author:   rameshbabup  $$Date:   Jul 11 2007 19:35:30  $
*
******************************************************************************/
/*
Note :- as ISO13818-1 states that section number & last section number are 0
this implies only one section per program (service_id)
*/
/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdidemux.h"

/* XTV includes */
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apiplay.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"
#include "apihdtv.h"
#include "apigui.h"
#include "apixdbg.h"

#ifdef CLOSED_CAPTIONS_USED
#include "apicc.h"
#endif /* CLOSED_CAPTIONS_USED */

#ifdef HBBTV_AIT_SUPPORT
#include "api_ait.h"
#endif /* HBBTV_AIT_SUPPORT */

/* External includes */
#include "xt_t048.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Intermodule includes */
#include "enqutils.h"
#include "database.h"
#include "dvb.h"
#include "comp_info.h"
#include "sienq.h"
#include "si_nq.h"
#include "xconn.h"
#include "core_cfg.h"
#include "coredbg.h"
#include "svmdvbsi.h"
#ifdef HBBTV_AIT_SUPPORT
#include "ait_nq.h"
#endif /* HBBTV_AIT_SUPPORT */

#define SET_AUDIO_COMPONENT_INFO( ptr, index, lang, audio_routing, audio_type, audio_pid, component_tag ) \
        {                                                    \
            ptr[index].language = lang;                      \
            ptr[index].routing  = audio_routing;             \
            ptr[index].type     = audio_type;                \
            ptr[index].pid      = audio_pid;                 \
            ptr[index].component_tag = component_tag;             \
        }

/*******************************************************************************
    LOCAL STRUCTURES
*******************************************************************************/

typedef struct
{
  USHORT    language_number;
  ISO639    *language;
  UBYTE     stream;
  UBYTE     scte27_stream;
  UBYTE     tag;
  USHORT    *language_count;
  SUB_TYPE sub_type;
  SUBTITLE_STANDARD standard;
}LANG_INF;

#ifdef CLOSED_CAPTIONS_USED
#define MAX_CC_608_SERVICES (4)
static const UBYTE CC_608_LANG_CODE[MAX_CC_608_SERVICES][3] = {
                                                                {'C', 'C', '1'},
                                                                {'C', 'C', '2'},
                                                                {'C', 'C', '3'},
                                                                {'C', 'C', '4'},
                                                             };
#endif /* CLOSED_CAPTIONS_USED */

/*******************************************************************************
    PRIVATE FUNCTION PROTOTYPES
*******************************************************************************/
static SUB_TYPE ConvertStreamSubTypeToAppSubType(UBYTE stream_sub_type);
static STATUS ProcessPmtEsPid(UBYTE *section, UBYTE stream_type, USHORT *es_pid, UBYTE *component_tag);

/* ULive01749192:[XH2_FR_020] CLONE of 1731393: [FR_037] Loss or wrong audio when
   switching audio options on ITV in SPDIF output */
static STATUS ProcessPmtComponentInfo(UBYTE *section, SELECTED_COMPONENT_INFO *comp_info);
static BOOLEAN IsAudioStreamType(UBYTE stream_type);

static STATUS ProcessPmtComponentType(UBYTE *section, UBYTE component_tag, COMPONENT_TYPE *component_type);
static STATUS PmtLanguages(UBYTE *section, LANG_INF *inf, UBYTE extra_tag, UBYTE type);
static STATUS SearchPmtLanguages(SERVICE_REF *service_ref, LANG_INF *inf, UBYTE type, XCONNECTION xconnection);
static STATUS SearchPmtSubtitleLanguages(SERVICE_REF *service_ref, LANG_INF *inf, UBYTE type, XCONNECTION xconnection);
static USHORT ProcessEsHeader(UBYTE *section, USHORT *bits_processed, USHORT*es_info_length);
static void ExtractAssociationTagDescriptor(UBYTE *p_section, USHORT *p_bits_processed, USHORT *p_tag_use,
                                            USHORT *p_assocn_tag, ULONG  *p_transac_id, ULONG *p_timeout);
static STATUS SearchDsmPid(UBYTE *p_section, USHORT *p_bits_processed, USHORT end_of_section,
                           USHORT target_assoc_tag, USHORT *p_es_pid);
#ifdef ENABLE_SARFT_SUPPORT
static STATUS SearchDsiPid( UBYTE *p_section, USHORT *p_bits_processed, USHORT end_of_section,
                            UBYTE target_comp_tag, USHORT *p_es_pid);
#endif
static STATUS SearchDsmStartUpParams( UBYTE *p_section, USHORT *p_bits_processed, USHORT end_of_section,
                                      USHORT es_pid, ULONG *p_trans_id, ULONG *p_dsi_timeout);
static STATUS SearchPmtNdsPrivateTriggerPid(UBYTE *section, USHORT *es_pid);
static BOOLEAN IsNdsPrivateSpecifier(UBYTE *section, USHORT *bits_processed);

static BOOLEAN SearchForDescriptor(UBYTE *section,
                                   USHORT start_pos,
                                   USHORT finish_pos,
                                   UBYTE tag_to_find);

static STATUS SearchPmtForAudioDescriptor( SERVICE_REF *service_ref,
                                           AUDIO_DESC_EX *descriptor,
                                           XCONNECTION xconnection,
                                           USHORT lang_num,
                                           USHORT *num_audios);

static BOOLEAN CheckAndGetStreamInfo( UBYTE *section,
                                      USHORT *bits_processed,
                                      USHORT *pid,
                                      UBYTE *component_tag,
                                      AUDIO_COMPONENT_TYPE *ret_stream_type,
                                      ULONG *lang,
                                      UBYTE *num_audio_in_this_stream);

static void CalculateStartAndEndIndex( UBYTE *num_audio_in_this_stream,
                                       UBYTE *total_audio_in_pmt,
                                       UBYTE *indx, BOOLEAN *first_reqd_index_found,
                                       UBYTE start_index, USHORT total_requested_audio,
                                       USHORT *num_audios);


#if defined(ENABLE_XADS_SUPPORT) || defined(ENABLE_DAI_SDK_SESSION)
void ExtractCueDescriptorHeader(UBYTE *section,
                             USHORT *bits_processed,
                             CUE_DESCRIPTOR_HEAD *cue_desc);
STATUS ExtractPrivateStreamComponentInfo(
                                USHORT           service_id,
                                XCONNECTION      xconnection,
                                UBYTE            *stream_type,
                                ULONG            *sub_stream_type,
                                DESCRIPTOR_TAGS  *stream_content,
                                USHORT           *es_pid);
#endif /*ENABLE_XADS_SUPPORT || ENABLE_DAI_SDK_SESSION */

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
static STATUS SearchPmtNdsPrivateDataPid(UBYTE *section, USHORT *es_pid);
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : APINumAudioLangs
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APINumAudioLangs(const SERVICE_REF *service_ref, USHORT *language_count, XCONNECTION xconnection)
{
    STATUS status;
    LANG_INF inf;

    if ( ( service_ref != NULL ) &&
         ( language_count != NULL ) )
    {
        inf.language_count = language_count;
        inf.language_count[0] = 0;

        API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APINumAudioLangs", "Called by task :%03lu", CORE_GET_TASK_ID));

        status = SearchPmtLanguages((SERVICE_REF *)service_ref, &inf, COUNT, xconnection);

        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APINumAudioLangs", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
  return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIAudioLang
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIAudioLang(const SERVICE_REF *service_ref, USHORT language_number, ISO639 *language, XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    LANG_INF inf;
    USHORT language_count = 0;

    inf.language = language;
    inf.language_count = &language_count;
    inf.language_number = language_number;
    inf.language->lang[0] = 0;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIAudioLang", "Called by task :%03lu", CORE_GET_TASK_ID));

    if((service_ref != NULL) && (language != NULL))
    {
        status = SearchPmtLanguages((SERVICE_REF *)service_ref, &inf, EXTRACT, xconnection);
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIAudioLang", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return(status);
}

STATUS APIGetAudioLangDesc(const SERVICE_REF *service_ref, USHORT lang_num, AUDIO_DESC *desc, XCONNECTION xconnection)
{
    STATUS status;
    LANG_INF inf;
    USHORT language_count = 0;

    inf.language = &desc->lang;
    inf.language_count = &language_count;
    inf.language_number = lang_num;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAudioLangDesc", "Called by task :%03lu", CORE_GET_TASK_ID));

    status = SearchPmtLanguages((SERVICE_REF *)service_ref, &inf, EXTRACT, xconnection);

    if(status == OK)
    {
        switch(inf.stream)
        {
            case MPEG_1_AUDIO:
                desc->type = MPEG_ONE_AUDIO;
                break;
            case MPEG_2_AUDIO:
                desc->type = MPEG_TWO_AUDIO;
                break;
            case MPEG_4_AUDIO:
                desc->type = MPEG_FOUR_AUDIO;
                break;
            case MPEG_2_AAC_AUDIO:
                desc->type = MPEG_TWO_AAC_AUDIO;
                break;
            case MPEG_4_AAC_AUDIO:
                desc->type = MPEG_FOUR_AAC_AUDIO;
                break;
            case STREAM_PRIVATE_DATA:
                switch (inf.tag)
                {
                    case DT_AC3_PLUS_DVB_AUDIO_STREAM:
                       desc->type = AC3_PLUS_AUDIO;
                       break;
                    case DT_AC3_DVB_AUDIO_STREAM:
                       desc->type = AC3_AUDIO;
                       break;
                    default:
                       desc->type = NO_AUDIO;
                       break;
                }
                break;
            case STREAM_ATSC_AC3_PLUS:
                desc->type = AC3_PLUS_AUDIO;
                break;
            case STREAM_ATSC_AC3:
                desc->type = AC3_AUDIO;
                break;
            default:
                desc->type = NO_AUDIO;
                break;
        }
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAudioLangDesc ", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : APINumSubtitleLangs
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APINumSubtitleLangs( const SERVICE_REF * service_ref,
                            USHORT * language_count,
                            XCONNECTION xconnection
                          )
{
    STATUS status = ILLEGAL_PARAMETER;
    LANG_INF inf  = {0};

    if((service_ref    == NULL) || (language_count == NULL))
    {
        return (status);
    }

    inf.language_count      = language_count;
    inf.language_count[0]   = 0;
    inf.stream              = STREAM_PRIVATE_DATA;
    inf.scte27_stream       = STREAM_SCTE_SUB;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"APINumSubtitleLangs","Called by task :%03lu",CORE_GET_TASK_ID));
    status = SearchPmtSubtitleLanguages( (SERVICE_REF *)service_ref,
                                        &inf, COUNT, xconnection);

#ifdef CLOSED_CAPTIONS_USED
    /*
         * Returned CC-608 CC1-CC4 Language Information
         * As CC-608 is not signalled in PMT. We will
         * always return CC1-CC4 available in current
         * service
         */
    inf.language_count[0] += MAX_CC_608_SERVICES;
#endif /* CLOSED_CAPTIONS_USED */

    API_DVBSI_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"APINumSubtitleLangs","Called by task :%03lu Status = 0x%X",CORE_GET_TASK_ID,status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APISubtitleLang
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APISubtitleLang(const SERVICE_REF *service_ref, USHORT language_number, ISO639 *language, XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    USHORT language_count = 0;
    LANG_INF inf          = {0};

    inf.language = language;
    inf.language_count = &language_count;
    inf.language_number = language_number;
    inf.language->lang[0] = 0;
    inf.stream = STREAM_PRIVATE_DATA;
    inf.scte27_stream     = STREAM_SCTE_SUB;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISubtitleLang", "Called by task :%03lu", CORE_GET_TASK_ID));

    if((service_ref != NULL) && (language != NULL))
    {
        status = SearchPmtSubtitleLanguages((SERVICE_REF *)service_ref, &inf, EXTRACT, xconnection);
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISubtitleLang", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIGetSubtitleInfo
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIGetSubtitleInfo( const SERVICE_REF *service_ref,
                             USHORT language_number,
                             ISO639 * language,
                             SUBTITLE_INFO * subtitle_info,
                             XCONNECTION xconnection
                           )
{
    STATUS status = ILLEGAL_PARAMETER;
    USHORT language_count = 0;
    LANG_INF inf = {0};

#ifdef CLOSED_CAPTIONS_USED
    UBYTE  idx          = 0;
#endif /* CLOSED_CAPTIONS_USED */

    if( (NULL == service_ref) ||
        (NULL == language)    ||
        (NULL == subtitle_info)
        )
      {
        return (status);
      }

    inf.language = language;
    inf.language_count  = &language_count;
    inf.language_number = language_number;
    inf.language->lang[0] = 0;
    inf.stream = STREAM_PRIVATE_DATA;
    inf.scte27_stream = STREAM_SCTE_SUB;

    API_DVBSI_DBG(( CORE_SEVERITY_ENTRY,         \
                    INS_FILE_LINE,               \
                    "APIGetSubtitleLangType",    \
                    "Called by task :%03lu",     \
                    CORE_GET_TASK_ID             \
                    ));

    inf.standard = STANDARD_NONE;
    inf.sub_type = SUBTITLE_TYPE_NONE;
    status       = SearchPmtSubtitleLanguages( (SERVICE_REF *)service_ref,
                                                &inf, EXTRACT, xconnection);

#ifdef CLOSED_CAPTIONS_USED
    /* Closed Caption - 608 CC1 - CC4 */
    if ( ERR_NOT_AVAILABLE == status )
    {
        for ( idx = 0; idx < MAX_CC_608_SERVICES; idx++ )
        {
            if ( language_count == inf.language_number )
            {
                inf.language->lang[0] = CC_608_LANG_CODE[idx][0];
                inf.language->lang[1] = CC_608_LANG_CODE[idx][1];
                inf.language->lang[2] = CC_608_LANG_CODE[idx][2];
                inf.standard = STANDARD_CC608;
                inf.sub_type = SUBTITLE_TYPE_NONE;
                status = OK;
                break;
            }
            language_count += 1;
        }
    }
#endif /* CLOSED_CAPTIONS_USED */

    /* Copy Language Standard and Subtitle type */
    if (status == OK)
    {
        subtitle_info->standard = inf.standard;
        subtitle_info->sub_type = inf.sub_type;
    }
    API_DVBSI_DBG(( CORE_SEVERITY_EXIT,                      \
                    INS_FILE_LINE,                           \
                    "APIGetSubtitleLangType",                \
                    "Called by task :%03lu Status = 0x%X",   \
                    CORE_GET_TASK_ID, status                 \
                 ));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ExtractPcrPid
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractPcrPid(USHORT service_id, USHORT *pcr_pid, XCONNECTION xconnection)
{
  DB_ACCESS_CONTROL access;
  UBYTE *section;
  PMT_HEADER pmthead;
  STATUS status;
  USHORT bits_processed = 0;
  XC_PMT_TABLE_ACCESS pmt_access;

  pcr_pid[0] = PID_NOT_PRESENT;

  status = XCGetPmtContext(xconnection,&pmt_access);

  if (status == OK)
  {
      status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);

      if(status == OK)
      {
        status = ExtractPmtHeader(section, &bits_processed, &pmthead);

        if(status == OK)
        {
          pcr_pid[0] = pmthead.pcr_pid;
        }
      }

      (*(pmt_access.Unlock))(xconnection, &access);
  }

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : ExtractEsPid
 *  Description   : This function extracts the es PID from the PMT of
 *                : the current service.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractEsPid(USHORT service_id, UBYTE stream_type, USHORT *es_pid, UBYTE *component_tag, XCONNECTION xconnection)
{
  DB_ACCESS_CONTROL access;
  UBYTE * section;
  STATUS status;
  XC_PMT_TABLE_ACCESS pmt_access;


  es_pid[0] = PID_NOT_PRESENT;

  status = XCGetPmtContext(xconnection,&pmt_access);

  if (status == OK)
  {
      status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);

      if(status == OK)
      {
        status = ProcessPmtEsPid(section, stream_type, es_pid, component_tag);
      }

      /* Free PMT access */
      (*(pmt_access.Unlock))(xconnection, &access);
  }

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : GetSubtitlePidList
 *  Description   : This function extracts subtitle PIDs (DVB and Teletext)
 *                  from the PMT
 *
 *  Parameters    : IN :    service_id : currently tuned service.
 *                         INOUT : num_pmt_elem : number of subtitles required to be
 *                          extracted from PMT.
 *                          Returns the number of subtitles actually extracted.
 *                  OUT:    num_pmt_elem_available : Total number of subtitles available
 *                          in PMT
 *                  INOUT:    no_of_cc_pmt_element : number of closed caption service details
 *                           required to be extracted from PMT
 *                          Returns the number of closed caption service details actually extracted.
 *                  OUT:    subtitle_data : Array of subtitle details extracted
 *                          from PMT.
 *                  OUT:    cc_data : Array of closed caption details extracted
 *                          from PMT.
 *
 ******************************************************************************/
STATUS GetSubtitlePidList(USHORT service_id,
                          XCONNECTION xconnection,
                          UBYTE *num_pmt_elem,
                          UBYTE *num_pmt_elem_available,
                          UBYTE *no_of_cc_pmt_element,
                          PMT_COMPONENT_DATA *subtitle_data,
                          PMT_CLOSED_CAPTION_DATA *cc_data)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status;
    XC_PMT_TABLE_ACCESS pmt_access;

    status = XCGetPmtContext(xconnection,&pmt_access);

    if (status == OK)
    {
        /* Lock PMT and get pointer */
        status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);

        if(status == OK)
        {
            status = ExtractComponentInfo(section, PMT_COMPONENT_SUBTITLE, num_pmt_elem, num_pmt_elem_available, no_of_cc_pmt_element,  subtitle_data, cc_data);
        }

        /* Free pmt */
        (*(pmt_access.Unlock))(xconnection, &access);
    }
    return(status);
}

/*******************************************************************************
*
*  Function Name : ExtractLogoPid
*  Description   :
*
*  Parameters    :
*  Changes       :
*  Returns       :
*
******************************************************************************/
STATUS ExtractLogoPid(USHORT service_id, USHORT *es_pid, XCONNECTION xconnection)
{
    PMT_HEADER pmthead;
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    USHORT temp_es_pid;
    STATUS status;
    USHORT bits_processed = 0;
    USHORT es_info_length;
    DESCRIPTOR_HEAD desc;
    XC_PMT_TABLE_ACCESS pmt_access;

    *es_pid = PID_NOT_PRESENT;

    status = XCGetPmtContext(xconnection,&pmt_access);

    if (status == OK)
    {
        /* Lock PMT and get PMT pointer */
        status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);

        if(status == OK)
        {
            status = ERR_NO_DESCRIPTOR;

            /* skip outer descriptor loop */
            (void)ExtractPmtHeader(section, &bits_processed, &pmthead);

            bits_processed = pmthead.end_of_program_info;

            while ((bits_processed < pmthead.end_of_section) && (*es_pid == PID_NOT_PRESENT))
            {
                if (RetrieveByteFromSection(section, &bits_processed) == STREAM_PRIVATE_DATA)
                {
                    temp_es_pid = ProcessEsHeader(section, &bits_processed, &es_info_length);
                    while ((bits_processed < es_info_length))
                    {
                        ExtractDescriptorHeader(section, &bits_processed, &desc);
                        if ( (desc.tag == DT_LOGO_INSERTION) &&
                            /* Next byte is the content version - must be 0x01 for Logo */
                             (RetrieveByteFromSection(section, &bits_processed) == 0x01) )
                        {
                            *es_pid = temp_es_pid;
                            status = OK;
                        }
                        bits_processed = desc.end_of_descriptor;
                    }
                }
                else
                {
                    bits_processed += (BITS_RESERVED_3 + BITS_PID + BITS_RESERVED_4);
                    es_info_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
                    bits_processed += (USHORT)(es_info_length * BITS_IN_BYTE);
                }
            }
        }
    }

    /* Free PMT */
    (*(pmt_access.Unlock))(xconnection, &access);

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ExtractTeletextPid
 *  Description   : This function extracts the teletext es PID from the
 *                : PMT of the current service.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractTeletextPid(USHORT service_id, USHORT *es_pid, XCONNECTION xconnection)
{
  DB_ACCESS_CONTROL access;
  UBYTE * section;
  STATUS status;
  XC_PMT_TABLE_ACCESS pmt_access;
  UBYTE component_tag;

  es_pid[0] = PID_NOT_PRESENT;

  status = XCGetPmtContext(xconnection,&pmt_access);

  if (status == OK)
  {
      /* Lock PMT and get PMT pointer */
      status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);

      if(status == OK)
      {
        status = ProcessPmtEsPid(section, STREAM_PRIVATE_DATA, es_pid, &component_tag);
      }

      /* Free PMT */
      (*(pmt_access.Unlock))(xconnection, &access);
  }

  return(status);
}

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ExtractNdsPrivateTriggerPid
 *  Description   : This function extracts the NDS Private Triggers es
 *                : PID from the PMT of the current service.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractNdsPrivateDataPid(USHORT service_id, USHORT *es_pid, XCONNECTION xconnection, AUX_PDT_PARSE_INFO *ParseInfo)
{
    DB_ACCESS_CONTROL access = {0};
    UBYTE * section = NULL;
    STATUS status = ERROR;
    XC_PMT_TABLE_ACCESS pmt_access = {0};

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "ExtractNdsPrivateDataPid\n"));

    es_pid[0] = PID_NOT_PRESENT;

    status = XCGetPmtContext(xconnection,&pmt_access);

    if(status == OK)
    {
      /* Lock PMT and get PMT pointer */
      status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);

      if((status == OK) && (ParseInfo != NULL) && (section != NULL))
      {
        switch(ParseInfo->AuxDataParseTag)
        {
            case AUX_PARSE_BY_INDEX:/* Parsing by PMT, ES index  TBD */
                break;

            case AUX_PARSE_BY_LANG: /* Parsing by PMT, ES Language TBD */
                break;

            default:/* default way of getting the Data PID, that is get the first Data PID found */
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"pmt_nq",
                    "Default Data PID retrieval \n"));
                status = SearchPmtNdsPrivateDataPid(section, es_pid);
                break;
        }
      }

      /* Unlock PMT */
      (*(pmt_access.Unlock))(xconnection, &access);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : SearchPmtNdsPrivateTriggerPid
 *  Description   : Get the Auxillary Private data pid from the PMT.
 *
 *  Parameters    : UBYTE *section : section pointer, PID value to retrived
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS SearchPmtNdsPrivateDataPid(UBYTE *section, USHORT *es_pid)
{
    USHORT temp_es_pid = 0;
    STATUS status = PID_NOT_PRESENT;
    ULONG bits_processed = 0;
    ULONG es_info_length = 0;
    PMT_HEADER pmthead = {0};
    UBYTE stream_type = 0xFF, PrivateAuxDataStreamVal = 0xFF;

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
            "SearchPmtNdsPrivateDataPid\n"));

    /* Extract PMT header */
    (void) ExtractPmtHeader(section, (USHORT*)&bits_processed, &pmthead);

    /* Move the poinetr to the start of ES loop */
    bits_processed = pmthead.end_of_program_info;

    /* Get the project specific Auxillary Private Data Elemetary stream type */
    PrivateAuxDataStreamVal = CLIENT_GetAuxPrivateDataStreamType();

    while(bits_processed < pmthead.end_of_section)
    {
        stream_type = RetrieveByteFromSection(section, (USHORT*)&bits_processed); /* Get the current ES type */

        /* Get the PID value and store it in temporary variable */
        temp_es_pid = ProcessEsHeader(section, (USHORT*)&bits_processed, (USHORT*)&es_info_length);

        /* Currently not required to parse the ES descriptor, so move the pointer to next ES loop begining */
        bits_processed = es_info_length;

        if(stream_type == PrivateAuxDataStreamVal)
        {
            /* If matches with Auxillary Private Data stream type */
            es_pid[0] = temp_es_pid; /* Get the PID value and break the loop */

            CORE_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "pmt_nq ",
                        "SearchPmtNdsPrivateDataPid Private: ",
                        "Data PID value - %d, stream type - %d", es_pid[0], stream_type));
            status = OK;
            break;
        }
    }

    if(status != OK)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"pmt_nq",
            "Not an DMX service, Data PID is not available\n"));
    }

    return(status);
}
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */


/*******************************************************************************
 *
 *  Function Name : ExtractNdsPrivateTriggerPid
 *  Description   : This function extracts the NDS Private Triggers es
 *                : PID from the PMT of the current service.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractNdsPrivateTriggerPid(USHORT service_id, USHORT *es_pid, XCONNECTION xconnection)
{
  DB_ACCESS_CONTROL access;
  UBYTE * section;
  STATUS status;
  XC_PMT_TABLE_ACCESS pmt_access;

  es_pid[0] = PID_NOT_PRESENT;

  status = XCGetPmtContext(xconnection,&pmt_access);

  if (status == OK)
  {
      /* Lock PMT and get PMT pointer */
      status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);

      if(status == OK)
      {
        status = SearchPmtNdsPrivateTriggerPid(section, es_pid);
      }

      /* Free PMT */
      (*(pmt_access.Unlock))(xconnection, &access);
  }

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : ExtractSelectedComponentInfo
 *
 *  Description   : Processes the PMT to extract the component info
 *
 *  Parameters    : [in] service_id
 *                  [in] xconnection
 *                  [in/out] comp_info
 *
 *  Changes       : none
 *
 *  Returns       : status
 *
 ******************************************************************************/
STATUS ExtractSelectedComponentInfo( USHORT service_id, XCONNECTION xconnection,
                                     SELECTED_COMPONENT_INFO *comp_info)
{
    DB_ACCESS_CONTROL access;
    UBYTE * section;
    STATUS status;
    XC_PMT_TABLE_ACCESS pmt_access;

    status = XCGetPmtContext(xconnection,&pmt_access);

    if (status == OK)
    {
        /* Lock PMT and get PMT pointer */
        status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);
        if(status == OK)
        {
            status = ProcessPmtComponentInfo(section, comp_info);
        }

        /* Free PMT */
        (*(pmt_access.Unlock))(xconnection, &access);
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ExtractComponentType
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractComponentType(USHORT service_id, UBYTE component_tag,
                            COMPONENT_TYPE *component_type, XCONNECTION xconnection)
{
  DB_ACCESS_CONTROL access;
  UBYTE * section;
  STATUS status;
  XC_PMT_TABLE_ACCESS pmt_access;

  status = XCGetPmtContext(xconnection,&pmt_access);

  if (status == OK)
  {
      /* Lock PMT and get PMT pointer */
      status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);

      if (status == OK)
      {
        status = ProcessPmtComponentType(section, component_tag, component_type);
      }

        /* Free PMT */
      (*(pmt_access.Unlock))(xconnection, &access);
  }
  return(status);
}

/*******************************************************************************
 *
 *  Function Name : IsAudioStreamType
 *  Description   : This function tells whether the passed stream type
 *                  is audio or not
 *
 *  Parameters    : [in] stream_type
 *
 *  Changes       : none
 *
 *  Returns       : BOOLEAN - TRUE/FALSE
 *
 ******************************************************************************/
static BOOLEAN IsAudioStreamType(UBYTE stream_type)
{
    BOOLEAN is_audio_stream = FALSE;

    switch(stream_type)
    {
        case MPEG_1_AUDIO:
        case MPEG_2_AUDIO:
        case STREAM_PRIVATE_DATA:
        case MPEG_4_AUDIO:
        case MPEG_4_AAC_AUDIO:
        case MPEG_2_AAC_AUDIO:
        case STREAM_ATSC_AC3:
        case STREAM_ATSC_AC3_PLUS:
             is_audio_stream = TRUE;
             break;

        default:
             is_audio_stream = FALSE;
             break;
    }

    return (is_audio_stream);
}

/*******************************************************************************
 *
 *  Function Name : ProcessPmtComponentInfo
 *  Description   : This function processes the PMT and extracts the component info
 *
 *  Parameters    : [in] section - PMT section
 *                  [in/out] module_informations - component info
 *
 *  Changes       : none
 *
 *  Returns       : status - OK/PID_NOT_PRESENT
 *
 ******************************************************************************/
static STATUS ProcessPmtComponentInfo(UBYTE *section,
                                      SELECTED_COMPONENT_INFO *comp_info)
{
  USHORT temp_es_pid = 0;
  STATUS status = PID_NOT_PRESENT;
  USHORT bits_processed = 0;
  USHORT es_info_length;
  DESCRIPTOR_HEAD desc;
  ULONG lang;
  PMT_HEADER pmthead;
  UBYTE stream_type = 0;

  (void) ExtractPmtHeader(section, &bits_processed, &pmthead);
  bits_processed = pmthead.end_of_program_info;

  while((bits_processed < pmthead.end_of_section) && (status != OK))
  {
    /* Extract stream_type */
    stream_type = RetrieveByteFromSection(section, &bits_processed);
    /* Extract es_pid */
    temp_es_pid = ProcessEsHeader(section, &bits_processed, &es_info_length);

    if(CT_AUDIO == comp_info->type)
    {
        comp_info->info.audio_info.no_of_audio_in_es = 0;
        /* Map stream_type to audio_type */
        comp_info->info.audio_info.audio_type  = 
                       (AUDIO_COMPONENT_TYPE)MapStreamValueToAudioType(stream_type);
    }

    while((bits_processed < es_info_length))
    {
      ExtractDescriptorHeader(section, &bits_processed, &desc);

      switch(desc.tag)
      {
        case DT_ISO_639_LANGUAGE:
             /* increament no_of_audio_in_es only for audio */
             if((CT_AUDIO == comp_info->type) &&
                (TRUE == IsAudioStreamType(stream_type)))
             {
                 comp_info->info.audio_info.no_of_audio_in_es++;
             }

        case DT_TELETEXT:
        case DT_SUBTITLES:
             lang = RetrieveThreeBytesFromSection(section, &bits_processed);
             BinaryToIso639(lang, &comp_info->language);
             /*CQ 1120227*/
             Iso639ToLower(&comp_info->language);

             /* We need to modify for SCTE subtitle and closed captioning */
             if (DT_TELETEXT == (DESCRIPTOR_TAGS)desc.tag)
             {
                 comp_info->info.sub_info.standard = STANDARD_TXT_SUBTITLE;
             }
             else if (DT_SUBTITLES == (DESCRIPTOR_TAGS)desc.tag)
             {
                 comp_info->info.sub_info.standard = STANDARD_DVB_SUBTITLE;
             }
             break;

        case DT_STREAM_IDENTIFIER:
        case DT_SCTV_MOSAIC_IDENTIFIER:
             if(RetrieveByteFromSection(section, &bits_processed) == comp_info->component_tag)
             {
               status = OK;
             }
             else
             {
               /* this is not the right component so break from inner loop */
               bits_processed = es_info_length;
               continue;
             }
             break;

        case DT_AC3_PLUS_DVB_AUDIO_STREAM:
             /* update audio type only for audio component */
             if(CT_AUDIO == comp_info->type)
             {
                comp_info->info.audio_info.audio_type = AC3_PLUS_AUDIO;
             }
             break;

        case DT_AC3_DVB_AUDIO_STREAM:
             /* update audio type only for audio component */
             if(CT_AUDIO == comp_info->type)
             {
                comp_info->info.audio_info.audio_type = AC3_AUDIO;
             }
             break;

        default:
             break;
      }
      bits_processed = desc.end_of_descriptor;
    }
  }

  if(status == OK)
  {
    /* No language desc found case must be handled too! */
    if((CT_AUDIO == comp_info->type) && 
       (0 == comp_info->info.audio_info.no_of_audio_in_es))
    {
        comp_info->info.audio_info.no_of_audio_in_es = AUDIO_IN_ES_LOOP_EQUALS_1;
    }
    /* found matching component tag */
    comp_info->es_pid = temp_es_pid;
  }

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessPmtComponentType
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ProcessPmtComponentType(UBYTE *section, UBYTE component_tag,
                                      COMPONENT_TYPE *component_type)
{
    STATUS status = PID_NOT_PRESENT;
    USHORT bits_processed = 0;
    USHORT es_info_length;
    DESCRIPTOR_HEAD desc;
    PMT_HEADER pmthead;
    UBYTE stream_type = 0;
    UBYTE descriptor_tag = 0xFF;

    (void) ExtractPmtHeader(section, &bits_processed, &pmthead);
    bits_processed = pmthead.end_of_program_info;

    while ((bits_processed < pmthead.end_of_section) && (status != OK))
    {
        stream_type = RetrieveByteFromSection(section, &bits_processed);
        (void)ProcessEsHeader(section, &bits_processed, &es_info_length);

        descriptor_tag = 0xFF; /* use of this descriptor tag is forbidden */
        while ((bits_processed < es_info_length))
        {
            ExtractDescriptorHeader(section, &bits_processed, &desc);
            switch(desc.tag)
            {
                case DT_SUBTITLES: /* deliberate drop through */
                case DT_TELETEXT:  /* deliberate drop through */
                case DT_PRIVATE_TRIGGER:
                case DT_AC3_DVB_AUDIO_STREAM:
                case DT_AC3_PLUS_DVB_AUDIO_STREAM:
                case DT_AC3_ATSC_AUDIO_STREAM:
                case DT_AAC_DVB_AUDIO_STREAM:
                    /*
                     * the private trigger descriptor will always
                     * be accompanied by a PRIVATE_DATA_SPECIFIER_DESCRIPTOR
                     * indicating NDS (0x6001) as the specifier. Tests for this
                     * are not deemed necessary at this stage.
                     */
                    descriptor_tag = desc.tag;
                    break;
                case DT_STREAM_IDENTIFIER:
                case DT_SCTV_MOSAIC_IDENTIFIER:
                    if (RetrieveByteFromSection(section, &bits_processed) ==
                        component_tag)
                    {
                        status = OK;
                    }
                    else
                    {
                        /* this is not the right component so break from inner loop */
                        bits_processed = es_info_length;
                        continue;
                    }
                    break;
                default:
                    break;
            }

            bits_processed = desc.end_of_descriptor;
        }
    }

    if (status == OK)
    {
        switch(stream_type)
        {
            case MPEG_1_VIDEO:
            case MPEG_2_VIDEO:
            case MPEG_4_VIDEO:
            case MPEG_4_PART2_VIDEO:
            case HEVC_VIDEO:
                *component_type = CT_VIDEO;
                break;
            case MPEG_1_AUDIO:
            case MPEG_2_AUDIO:
            case MPEG_4_AUDIO:
            case MPEG_2_AAC_AUDIO:
            case MPEG_4_AAC_AUDIO:
                *component_type = CT_AUDIO;
                break;
            case STREAM_PRIVATE_DATA:
                switch(descriptor_tag)
                {
                    case DT_SUBTITLES:
                        *component_type = CT_SUBTITLES;
                        break;
                    case DT_TELETEXT:
                        *component_type = CT_TELETEXT;
                        break;
                    case DT_PRIVATE_TRIGGER:
                        *component_type = CT_PRIVATE_TRIGGER;
                        break;
                    case DT_AC3_DVB_AUDIO_STREAM:
                    case DT_AC3_PLUS_DVB_AUDIO_STREAM:
                        *component_type = CT_AUDIO;
                        break;
                    default:
                        status = NOT_OK;
                        break;
                }
                break;
            case ASYNC_DATA_232:
                *component_type = CT_DATA;
                break;
            case DSMCC_DATA:
                *component_type = CT_DSMCC;
                break;
            case STREAM_ATSC_AC3:
                if ((DESCRIPTOR_TAGS)descriptor_tag == DT_AC3_ATSC_AUDIO_STREAM)
                {
                    *component_type = CT_AUDIO;
                }
                else
                {
                    status = NOT_OK;
                }
                break;
            default:
                status = NOT_OK;
                break;
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessPmtEsPid
 *  Description   : Returns the PID of a given component type.
 *                  If more than 1 instance of a given type is present, and
 *                  those components have 'stream identifier' descriptors
 *                  present, then the component with the lowest component tag
 *                  shall be returned.
 *                  If stream identifiers are not present, then return the first
 *                  component. If only 1 of 2 components has a stream identifier
 *                  descriptor, this one shall be selected.
 *
 *
 *  Parameters    : section         - pointer to section to search
 *                : stream_type     - desired stream type
 *                : es_pid          - Location to place pid
 *                : component_tag   - component tag corresponding to the pid
 *
 *  Changes       : es_pid          - pid found which matches stream type
 *
 *  Returns       : OK              - pid found
 *                  PID_NOT_PRESENT - pid not found
 *
 ******************************************************************************/
static STATUS ProcessPmtEsPid(UBYTE *section,
                              UBYTE stream_type,
                              USHORT *es_pid,
                              UBYTE *comp_tag)
{
  USHORT temp_es_pid = PID_NOT_PRESENT;
  STATUS status = PID_NOT_PRESENT;
  USHORT bits_processed = 0;
  USHORT es_info_length;
  DESCRIPTOR_HEAD desc;
  PMT_HEADER pmthead;
  UBYTE component_tag = 0;
  BOOLEAN comp_tag_found = FALSE;
  BOOLEAN teletext_found = FALSE;
  LOWEST_COMP low_comp = {PID_NOT_PRESENT, 0xFF};

  (void) ExtractPmtHeader(section, &bits_processed, &pmthead);
  bits_processed = pmthead.end_of_program_info;

  while(bits_processed < pmthead.end_of_section)
  {
    comp_tag_found = FALSE;
    teletext_found = FALSE;
    if(RetrieveByteFromSection(section, &bits_processed) == stream_type)
    {
      temp_es_pid = ProcessEsHeader(section, &bits_processed, &es_info_length);

      while (bits_processed < es_info_length)
      {
          /* Search for interesting descriptors for this component */
          ExtractDescriptorHeader(section, &bits_processed, &desc);
          switch (desc.tag)
          {
              case DT_STREAM_IDENTIFIER:
                  component_tag = RetrieveByteFromSection(section, &bits_processed);
                  comp_tag_found = TRUE;
              break;

              case DT_TELETEXT:
                  teletext_found = TRUE;
              break;

              default:
                  /* Do nothing for other descriptors */
              break;
          }

          bits_processed = desc.end_of_descriptor;
      }

      if ((stream_type == STREAM_PRIVATE_DATA && teletext_found)||(stream_type != STREAM_PRIVATE_DATA))
      {
          if (low_comp.pid == PID_NOT_PRESENT)
          {
              /* enables us to return a default if no comp tags are present */
              low_comp.pid = temp_es_pid;
          }

          if (comp_tag_found && (component_tag <= low_comp.comp_tag))
          {
              low_comp.comp_tag = component_tag;
              low_comp.pid = temp_es_pid;  /* New comp tag is lower, record PID */
          }
      }
    }
    else
    {
      bits_processed += (BITS_RESERVED_3 + BITS_PID + BITS_RESERVED_4);
      es_info_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
      bits_processed += (USHORT)(es_info_length * BITS_IN_BYTE);
    }
  }

  if (low_comp.pid != PID_NOT_PRESENT)
  {
      /* Use pid containing lowest comp tag */
      *es_pid = low_comp.pid;
      *comp_tag = low_comp.comp_tag;
      status  = OK;
  }

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : SearchPmtNdsPrivateTriggerPid
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS SearchPmtNdsPrivateTriggerPid(UBYTE *section, USHORT *es_pid)
{
  USHORT temp_es_pid = 0;
  STATUS status = PID_NOT_PRESENT;
  USHORT bits_processed = 0;
  USHORT es_info_length;
  DESCRIPTOR_HEAD desc;
  BOOLEAN private_data_specifier_found = FALSE;
  BOOLEAN private_trigger_found = FALSE;
  PMT_HEADER pmthead;

  (void) ExtractPmtHeader(section, &bits_processed, &pmthead);
  bits_processed = pmthead.end_of_program_info;

  while((bits_processed < pmthead.end_of_section) && (es_pid[0] == PID_NOT_PRESENT))
  {
    if(RetrieveByteFromSection(section, &bits_processed) == STREAM_PRIVATE_DATA)
    {
      temp_es_pid = ProcessEsHeader(section, &bits_processed, &es_info_length);

      /* else need to confirm private data stream type refers to a Nds Private Trigger stream */
      while((bits_processed < es_info_length))
      {
        ExtractDescriptorHeader(section, &bits_processed, &desc);
        switch(desc.tag)
        {
          case DT_PRIVATE_TRIGGER:
            /*private_trigger_pid = temp_es_pid;*/
            private_trigger_found = TRUE;
            break;
          case DT_PRIVATE_DATA_SPECIFIER:
            private_data_specifier_found = IsNdsPrivateSpecifier(section, &bits_processed);
            break;
          default:
            break;
        }
        bits_processed = desc.end_of_descriptor;
      }
    }
    else
    {
      bits_processed += (BITS_RESERVED_3 + BITS_PID + BITS_RESERVED_4);
      es_info_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
      bits_processed += (USHORT)(es_info_length * BITS_IN_BYTE);
    }

    if((private_trigger_found == TRUE) &&
       (private_data_specifier_found == TRUE))
    {
      status = OK;
      es_pid[0] = temp_es_pid;
    }
  }

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : IsNdsPrivateSpecifier
 *  Description   : Determine if private data specifier is for NDS
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : TRUE, FALSE
 *
 ******************************************************************************/
static BOOLEAN IsNdsPrivateSpecifier(UBYTE *section, USHORT *bits_processed)
{
  BOOLEAN nds_private = FALSE;
  ULONG data_specifier;

  data_specifier = RetrieveLongFromSection(section, bits_processed);

  if(data_specifier == NDS_PRIVATE_DATA_SPECIFIER)
  {
    nds_private = TRUE;
  }

  return(nds_private);
}


/*******************************************************************************
 *
 *  Function Name : ExtractPmtHeader
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractPmtHeader(UBYTE *section,USHORT *bits_processed, PMT_HEADER *pmthead)
{
  bits_processed[0] += (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3);
  pmthead->end_of_section = RetrieveThreeNibblesFromSection(section, bits_processed);
  pmthead->service_id = RetrieveShortFromSection(section, bits_processed);
  bits_processed[0] += (BITS_RESERVED_2 + BITS_VERSION_NUMBER + BITS_CURRENT_NEXT);
  bits_processed[0] += (BITS_SECTION_NUMBER + BITS_LAST_SECTION_NUM + BITS_RESERVED_3);
  pmthead->pcr_pid = RetrieveShortBitsFromSection(section, bits_processed, BITS_PID);
  bits_processed[0] += BITS_RESERVED_4;
  pmthead->end_of_program_info = RetrieveThreeNibblesFromSection(section, bits_processed);
  pmthead->end_of_program_info = (USHORT)((pmthead->end_of_program_info * BITS_IN_BYTE) + bits_processed[0]);
  pmthead->end_of_section = (USHORT)(((pmthead->end_of_section  - LEN_CRC) + LEN_SEC_START) * BITS_IN_BYTE);
  return(OK);
}


/*******************************************************************************
 *
 *  Function Name : ExtractServiceId
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractPlaybackServiceId(USHORT * service_id, XCONNECTION xconnection)
{
  DB_ACCESS_CONTROL access;
  UBYTE *section;
  PMT_HEADER pmthead;
  STATUS status;
  USHORT bits_processed = 0;
  XC_PMT_TABLE_ACCESS pmt_access;

  status = XCGetPmtContext(xconnection,&pmt_access);

  if (status == OK)
  {
      status = (*(pmt_access.Lock))(xconnection, &section, &access, 0);

      if(status == OK)
      {
        status = ExtractPmtHeader(section, &bits_processed, &pmthead);

        if(status == OK)
        {
          *service_id = pmthead.service_id;
        }
      }

      (*(pmt_access.Unlock))(xconnection, &access);
  }

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : SearchPmtLanguages
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS SearchPmtLanguages(SERVICE_REF *service_ref, LANG_INF *inf, UBYTE type, XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status;
    XC_PMT_TABLE_ACCESS pmt_access;

    status = XCGetPmtContext(xconnection,&pmt_access);

    if (status == OK)
    {
        /* Lock PMT and get pointer */
        status = (*(pmt_access.Lock))(xconnection, &section, &access, service_ref->service_id);

        /* The order of query for available languages is now AC3+, AC3, AAC, MPEG4, MPEG2, MPEG1 */
        if(status == OK)
        {
            inf->stream = (UBYTE)STREAM_PRIVATE_DATA;
            inf->tag = (UBYTE)DT_AC3_PLUS_DVB_AUDIO_STREAM;
            status = PmtLanguages(section, inf, (UBYTE)DT_AC3_PLUS_DVB_AUDIO_STREAM, type);
            if (((status == OK) && (type == COUNT)) || ((status != OK) && (type == EXTRACT)))
            {
                /* AC3+ Search */
                inf->stream = (UBYTE)STREAM_ATSC_AC3_PLUS;
                status = PmtLanguages(section, inf, (UBYTE)DT_AC3_PLUS_DVB_AUDIO_STREAM, type);
                if (((status == OK) && (type == COUNT)) || ((status != OK) && (type == EXTRACT)))
                {
                    /* ATSC AC3 */
                    inf->stream = STREAM_ATSC_AC3;
                   /* according to the ATSC and SCTE specs. AC-3 should be signalled by a stream type of 0x81
                    * and a descriptor with a tag of 0x81. However, because a lot of the VOD content does not
                    * have the 0x81 descriptor, if we see a component with a stream type of 0x81 we will just
                    * assume that it is AC-3
                    */
                    status = PmtLanguages(section, inf, (UBYTE)DT_RESERVED_0, type);
                    if (((status == OK) && (type == COUNT)) || ((status != OK) && (type == EXTRACT)))
                    {
                        /* DVB AC3 */
                        inf->stream = STREAM_PRIVATE_DATA;
                        inf->tag = (UBYTE)DT_AC3_DVB_AUDIO_STREAM;
                        status = PmtLanguages(section, inf, (UBYTE)DT_AC3_DVB_AUDIO_STREAM, type);
                        if (((status == OK) && (type == COUNT)) || ((status != OK) && (type == EXTRACT)))
                        {
                            inf->stream = MPEG_4_AAC_AUDIO;
                            status = PmtLanguages(section, inf, (UBYTE)DT_RESERVED_0, type);
                            if (((status == OK) && (type == COUNT)) || ((status != OK) && (type == EXTRACT)))
                            {
                                inf->stream = MPEG_2_AAC_AUDIO;
                                status = PmtLanguages(section, inf, (UBYTE)DT_RESERVED_0, type);
                                if (((status == OK) && (type == COUNT)) || ((status != OK) && (type == EXTRACT)))
                                {
                                    inf->stream = MPEG_4_AUDIO;
                                    status = PmtLanguages(section, inf, (UBYTE)DT_RESERVED_0, type);
                                    if (((status == OK) && (type == COUNT)) || ((status != OK) && (type == EXTRACT)))
                                    {
                                        inf->stream = MPEG_2_AUDIO;
                                        status = PmtLanguages(section, inf, (UBYTE)DT_RESERVED_0, type);
                                        if (((status == OK) && (type == COUNT)) || ((status != OK) && (type == EXTRACT)))
                                        {
                                            inf->stream = MPEG_1_AUDIO;
                                            status = PmtLanguages(section, inf, (UBYTE)DT_RESERVED_0, type);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        /* Free PMT */
        (*(pmt_access.Unlock))(xconnection, &access);
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : SearchPmtForAudioDescriptor
 *  Description   : This function will parse the PMT & provide the audio lang,
 *                  type & component tag(if any) for every audio starting from
 *                  the given indx. The number of audios that is copied is
 *                  restricted by the application thro' num_audios
 *
 *  Parameters    : service_ref
 *                  xconnection
 *                  start_index
 *  Changes       : num_audios
 *                  descriptor
 *  Returns       :
 *
 ******************************************************************************/
static STATUS SearchPmtForAudioDescriptor(SERVICE_REF *service_ref,
                                          AUDIO_DESC_EX *descriptor,
                                          XCONNECTION xconnection,
                                          USHORT start_index,
                                          USHORT *num_audios)
{
    STATUS status = NOT_OK;
    XC_PMT_TABLE_ACCESS pmt_access;
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    USHORT bits_processed = 0;
    PMT_HEADER pmthead;
    AUDIO_COMPONENT_TYPE ret_stream_type;
    ULONG lang[2];
    UBYTE component_tag;
    UBYTE num_audio_in_this_stream = 0;
    UBYTE total_audio_in_pmt = 0;
    UBYTE indx;
    USHORT total_requested_audio = *num_audios;
    BOOLEAN first_reqd_index_found = FALSE;
    BOOLEAN audio_stream = FALSE;

    *num_audios = 0;

    status = XCGetPmtContext(xconnection,&pmt_access);

    if (status == OK)
    {   /* Lock PMT and get pointer */
        status = (*(pmt_access.Lock))(xconnection, &section, &access, service_ref->service_id);

        if(status == OK)
        {
            (void) ExtractPmtHeader(section, &bits_processed, &pmthead);
            bits_processed = pmthead.end_of_program_info;

            while ( bits_processed < pmthead.end_of_section )
            {
                ret_stream_type = NO_AUDIO;
                num_audio_in_this_stream = 0;
                component_tag = INVALID_COMPONENT_TAG;
                audio_stream = FALSE;
                indx = 0;
                lang[0] = 0x00;
                lang[1] = 0x00;
                /* Above are initialisations for each stream we come across. */

                audio_stream = CheckAndGetStreamInfo( section, &bits_processed, NULL,
                                                      &component_tag, &ret_stream_type,
                                                      &lang[0], &num_audio_in_this_stream);

                CalculateStartAndEndIndex( &num_audio_in_this_stream,
                                           &total_audio_in_pmt,
                                           &indx, &first_reqd_index_found,
                                           (UBYTE)start_index, total_requested_audio,
                                           num_audios);

                if ( ( first_reqd_index_found == TRUE ) &&
                     ( audio_stream == TRUE ) )
                { /* we should copy only after we have found the indx matching the start_index. */
                    while ( indx < num_audio_in_this_stream )
                    {
                        BinaryToIso639( lang[ ( indx % AUDIO_IN_ES_LOOP_EQUALS_2 ) ],
                                        &(descriptor[*num_audios].lang) );
                        descriptor[*num_audios].type = ret_stream_type;
                        descriptor[*num_audios].component_tag = component_tag;
                        (*num_audios)++;
                        indx++;
                    }
                }

                if ( *num_audios == total_requested_audio )
                {
                    break;
                }

            } /* end of while loop */

            (*(pmt_access.Unlock))(xconnection, &access);
        } /* end of if loop */
        else
        {
            AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SearchPmtForAudioDescriptor",
                        "Invalid Params: xconn:%d; serv:%d", xconnection, service_ref->service_id ));
        }
    }
    else
    {
        AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SearchPmtForAudioDescriptor",
                    "Invalid Xconnection:%d", xconnection));
    }

    if ( *num_audios == 0 )
    {
        status = NOT_OK;
    }

    AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SearchPmtForAudioDescriptor",
                "Exit status:%d; num_audio:%d", status, *num_audios ));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : PmtLanguages
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS PmtLanguages(UBYTE *section, LANG_INF *inf, UBYTE extra_tag, UBYTE type)
{
    STATUS status = ERROR;
    USHORT bits_processed = 0;
    USHORT end_of_es_info;
    DESCRIPTOR_HEAD desc;
    PMT_HEADER pmthead;
    BOOLEAN record_descriptor;
    UBYTE stream_type;
    ULONG lang;
    ISO639 language = {{0}};
    BOOLEAN lang_desc_found = FALSE;
    UBYTE audio_langs_per_pid = 0;

    if (type == COUNT)
    {
        status = OK;
    }
    (void) ExtractPmtHeader(section, &bits_processed, &pmthead);
    bits_processed = pmthead.end_of_program_info;
    while ((bits_processed < pmthead.end_of_section) && (status != FOUND))
    {
        stream_type = RetrieveByteFromSection(section, &bits_processed);
        lang_desc_found = FALSE;
        (void) ProcessEsHeader(section, &bits_processed, &end_of_es_info);
        if (stream_type == inf->stream)
        {
            record_descriptor = FALSE;

            if(extra_tag != (UBYTE)DT_RESERVED_0)
            {
                record_descriptor = SearchForDescriptor(section,
                                                        bits_processed,
                                                        end_of_es_info,
                                                        extra_tag);
            }
            else
            {
                record_descriptor = TRUE;
            }
            while ((bits_processed < end_of_es_info) && (status != FOUND))
            {
                ExtractDescriptorHeader(section, &bits_processed, &desc);

                if(record_descriptor != FALSE)
                {
                    if (desc.tag == (UBYTE)DT_ISO_639_LANGUAGE)
                    {
                        lang_desc_found = TRUE;
                        audio_langs_per_pid = 0;

                        while (bits_processed < desc.end_of_descriptor)
                        {
                            memset(language.lang, 0x00, sizeof(language.lang));
                            lang = RetrieveThreeBytesFromSection(section, &bits_processed);
                            BinaryToIso639(lang, &language);
                            /*CQ 1120227*/
                            Iso639ToLower(&language);
                            /*** CQ777860 ***/
                            /* Only first language code in case of AC3 and atmost two language
                             * codes for stereo will be considered, if more than one language
                             * code exists for audio pid in PMT Elementary Stream loop.
                             */

                            if((((stream_type == (UBYTE)STREAM_PRIVATE_DATA)||(stream_type == (UBYTE)STREAM_ATSC_AC3)||(stream_type == (UBYTE)STREAM_ATSC_AC3_PLUS))
                                &&(audio_langs_per_pid == (UBYTE)AUDIO_IN_ES_LOOP_EQUALS_1))
                               ||(audio_langs_per_pid == (UBYTE)AUDIO_IN_ES_LOOP_EQUALS_2))
                            {
                                break;
                            }
                            audio_langs_per_pid++;
                            bits_processed += BITS_AUDIO_TYPE;
                            /* Fill the inf passed in, with language code, only if it is EXTRACT. */
                            if (type != COUNT)
                            {
                                if (inf->language_count[0] == inf->language_number)
                                {
                                    inf->language->lang[0] = language.lang[0];
                                    inf->language->lang[1] = language.lang[1];
                                    inf->language->lang[2] = language.lang[2];
                                    status = FOUND;
                                    break;
                                }
                            }
                            inf->language_count[0] += 1;
                        }
                    }
                }
                bits_processed = desc.end_of_descriptor;
            }

            if ( ( lang_desc_found == FALSE ) &&
                 ( record_descriptor != FALSE ) )
            {
                /* This is the stream we are looking for, but it doesnt contain
                 * language descriptor. Hence fill { 0, 0, 0 } and send out. */
                if (type != COUNT )
                {
                    if (inf->language_count[0] == inf->language_number)
                    {
                        inf->language->lang[0] = 0x00;
                        inf->language->lang[1] = 0x00;
                        inf->language->lang[2] = 0x00;
                        status = FOUND;
                        break;
                    }
                }
                inf->language_count[0] += 1;
            }
        }
        bits_processed = end_of_es_info;
    }
    if (status == FOUND)
    {
        status = OK;
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : SearchPmtSubtitleLanguages
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS SearchPmtSubtitleLanguages(SERVICE_REF *service_ref, LANG_INF *inf, UBYTE type, XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL   access;
    UBYTE                   *section;
    STATUS                  status;
    USHORT                  bits_processed = 0;
    USHORT                  end_of_es_info;
    DESCRIPTOR_HEAD     desc;
    PMT_HEADER              pmthead;
    UBYTE                   stream_type;
    ULONG                   sub_lang;
    ULONG                   scte27_sub_lang;
    ULONG                   ttml_sub_lang;
    ULONG                   ttxt_lang;
    UBYTE                   ttxt_type;
    UBYTE                   sub_type;
    UBYTE                   ttml_sub_type;
    UBYTE                   desc_tag_ttml;
#ifdef CLOSED_CAPTIONS_USED
    UBYTE                   dig_cc = 0;
    ULONG                   cc_lang = 0;
    UBYTE                   no_of_cc_services = 0;
#endif /* CLOSED_CAPTIONS_USED */
    XC_PMT_TABLE_ACCESS pmt_access;

    status = XCGetPmtContext(xconnection,&pmt_access);

    if (status == OK)
    {
        /* Lock PMT and get pointer */
        status = (*(pmt_access.Lock))(xconnection, &section, &access, service_ref->service_id);

        if(status == OK)
        {
            status = ERR_NOT_AVAILABLE;
            bits_processed = 0;
            (void) ExtractPmtHeader(section, &bits_processed, &pmthead);
            bits_processed = pmthead.end_of_program_info;

            while((bits_processed < pmthead.end_of_section) && (status != FOUND))
            {
                stream_type = RetrieveByteFromSection(section, &bits_processed);

                (void) ProcessEsHeader(section, &bits_processed, &end_of_es_info);

                if(stream_type == inf->stream)
                {
                    while((bits_processed < end_of_es_info) && (status != FOUND))
                    {
                        ExtractDescriptorHeader(section, &bits_processed, &desc);

                        /* Checking for DVB subtitle Enable/Disable */
                        if(IsDvbSubtitleEnabled() == TRUE)
                        {
                            if(desc.tag == (UBYTE)DT_SUBTITLES)
                            {
                                while(bits_processed < desc.end_of_descriptor)
                                {
                                    sub_lang = RetrieveThreeBytesFromSection(section, &bits_processed);
                                    /*CQ 1120227*/
                                    BinaryToLower(&sub_lang);
                                    sub_type = RetrieveByteFromSection(section, &bits_processed);

                                    if(type == COUNT)
                                    {
                                        bits_processed += (BITS_PAGE_IDS + BITS_PAGE_IDS);
                                    }
                                    else
                                    {
                                        if(inf->language_count[0] == inf->language_number)
                                        {
                                            BinaryToIso639(sub_lang, inf->language);
                                            inf->standard   = STANDARD_DVB_SUBTITLE;
                                            inf->sub_type   = ConvertStreamSubTypeToAppSubType(sub_type);
                                            bits_processed += (BITS_PAGE_IDS + BITS_PAGE_IDS);
                                            status = FOUND;
                                            break;
                                        }
                                        else
                                        {
                                            bits_processed += (BITS_PAGE_IDS + BITS_PAGE_IDS);
                                        }
                                    }
                                    inf->language_count[0] += 1;
                                }
                            }
                        }

                        /* Checking for Teletext subtitle Enable/Disable */
                        if(IsTtxtSubtitleEnabled() == TRUE)
                        {
                            if(desc.tag == (UBYTE)DT_TELETEXT)     /* Teletext Descriptor Parsing */
                            {
                                while(bits_processed < desc.end_of_descriptor)
                                {
                                    ttxt_lang = RetrieveThreeBytesFromSection(section, &bits_processed);
                                    /*CQ 1120227*/
                                    BinaryToLower(&ttxt_lang);
                                    ttxt_type = RetrieveByteBitsFromSection(section,&bits_processed,5);

                                    if((ttxt_type == TTXT_SUBTITLE_TYPE_NOR) || (ttxt_type == TTXT_SUBTITLE_TYPE_HOH))
                                    {

                                        if(type == COUNT)
                                        {
                                            bits_processed += (BITS_TELETEXT_MAGAZINE + BITS_TELETEXT_PAGE);
                                        }
                                        else
                                        {
                                            if(inf->language_count[0] == inf->language_number)
                                            {
                                                BinaryToIso639(ttxt_lang, inf->language);
                                                inf->standard   = STANDARD_TXT_SUBTITLE;
                                                inf->sub_type   = ConvertStreamSubTypeToAppSubType(ttxt_type);
                                                bits_processed += (BITS_TELETEXT_MAGAZINE + BITS_TELETEXT_PAGE);
                                                status = FOUND;
                                                break;
                                            }
                                            else
                                            {
                                                bits_processed += (BITS_TELETEXT_MAGAZINE + BITS_TELETEXT_PAGE);
                                            }
                                        }

                                        inf->language_count[0] += 1;
                                    }
                                    else
                                    {
                                        bits_processed += (BITS_TELETEXT_MAGAZINE + BITS_TELETEXT_PAGE);
                                    }
                                }
                            }
                        }

                        /* Checking for TTML subtitle Enable/Disable */
                        if(IsTtmlSubtitleEnabled() == TRUE)
                        {
                            //TTML
                            if(desc.tag == (UBYTE)DT_EXTENSION_DESCRIPTOR)
                            {
                                desc_tag_ttml = RetrieveByteFromSection(section, &bits_processed);
                            }

                            /* parse desc tag ext refer from dvb ttml docs*/
                            if(desc_tag_ttml == (UBYTE)DT_SUBTITLE_TTML_EXT)
                            {
                                while(bits_processed < desc.end_of_descriptor)
                                {
                                    ttml_sub_lang = RetrieveThreeBytesFromSection(section, &bits_processed);

                                    /*CQ 1120227*/
                                    BinaryToLower(&ttml_sub_lang);
                                    ttml_sub_type = RetrieveByteFromSection(section, &bits_processed);

                                    if(type != COUNT)
                                    {
                                        if(inf->language_count[0] == inf->language_number)
                                        {
                                            BinaryToIso639(ttml_sub_lang, inf->language);
                                            inf->standard   = STANDARD_TTML_SUBTITLE;
                                            inf->sub_type   = ConvertStreamSubTypeToAppSubType(ttml_sub_type);
                                            status = FOUND;
                                            break;
                                        }
                                    }
                                    inf->language_count[0] += 1;
                                }
                            }
                        }

                        bits_processed = desc.end_of_descriptor;
                    }
                }
                /* SCTE-27 Parsing */
                else if ( ( stream_type == inf->scte27_stream ) &&
                          ( IsSCTESubtitlesEnabled() == TRUE ) )
                {
                    while((bits_processed < end_of_es_info) && (status != FOUND))
                    {
                        ExtractDescriptorHeader(section, &bits_processed, &desc);

                        if(desc.tag == (UBYTE)DT_ISO_639_LANGUAGE)
                        {
                            while(bits_processed < desc.end_of_descriptor)
                            {
                                scte27_sub_lang = RetrieveThreeBytesFromSection(section, &bits_processed);
                                bits_processed += BITS_AUDIO_TYPE;

                                if ( ( type != COUNT ) &&
                                     ( inf->language_count[0] == inf->language_number ) )
                                {
                                    BinaryToIso639(scte27_sub_lang, inf->language);
                                    inf->standard   = STANDARD_SCTE_SUBTITLE;
                                    inf->sub_type   = SUBTITLE_TYPE_NORMAL;
                                    status = FOUND;
                                    break;
                                }
                                inf->language_count[0] += 1;
                            }
                        }
                        bits_processed = desc.end_of_descriptor;
                    }
                }
#ifdef CLOSED_CAPTIONS_USED
                else if((MPEG_1_VIDEO == stream_type) || (MPEG_2_VIDEO == stream_type) ||(MPEG_4_VIDEO == stream_type) || (MPEG_4_PART2_VIDEO == stream_type) || (HEVC_VIDEO == stream_type)) /* Closed Caption Descriptor Parsing */

                {
                    while((bits_processed < end_of_es_info) && (status != FOUND))
                    {
                        ExtractDescriptorHeader(section, &bits_processed, &desc);
                        if (desc.tag == (UBYTE)DT_CLOSED_CAPTION)
                        {
                            /* Skip reserved */
                            bits_processed += BITS_RESERVED_3;
                            no_of_cc_services = RetrieveByteBitsFromSection(section, &bits_processed, 5);
                            while((0 != no_of_cc_services) && (bits_processed < desc.end_of_descriptor))
                            {
                                cc_lang = RetrieveThreeBytesFromSection(section, &bits_processed);
                                dig_cc  = RetrieveByteBitsFromSection(section, &bits_processed, 1);
                                /* Skip reserved bit */
                                bits_processed += BITS_RESERVED_1;
                                if(type == COUNT)
                                {
                                    if (dig_cc == (UBYTE)CC_SERVICE_608)
                                    {
                                        bits_processed +=  (BITS_RESERVED_5 + BITS_LINE_21_FIELD);
                                    }
                                    else
                                    {
                                        bits_processed += BITS_CAPTION_SERVICE;
                                    }
                                    bits_processed += (BITS_CC_EASY_READER + BITS_CC_WIDE_ASPECT_RATIO + BITS_RESERVED_14);
                                }
                                else
                                {
                                    if (dig_cc == (UBYTE)CC_SERVICE_708)
                                    {
                                        bits_processed += BITS_CAPTION_SERVICE;

                                        if(inf->language_count[0] == inf->language_number)
                                        {
                                            BinaryToIso639(cc_lang, inf->language);
                                            inf->standard   = STANDARD_CC708;
                                            inf->sub_type   = SUBTITLE_TYPE_NONE;
                                            bits_processed += (BITS_CC_EASY_READER + BITS_CC_WIDE_ASPECT_RATIO + BITS_RESERVED_14);
                                            status = FOUND;
                                            break;
                                        }
                                    }
                                    else  /* CLOSED_CAPTION_608 */
                                    {
                                        bits_processed +=  (BITS_RESERVED_5 + BITS_LINE_21_FIELD);
                                    }
                                    bits_processed += (BITS_CC_EASY_READER + BITS_CC_WIDE_ASPECT_RATIO + BITS_RESERVED_14);
                                }
                                if (dig_cc == (UBYTE)CC_SERVICE_708)
                                {
                                    inf->language_count[0] += 1;
                                }
                            }
                        }
                        bits_processed = desc.end_of_descriptor;
                    }
                }
#endif /* CLOSED_CAPTIONS_USED */
                bits_processed = end_of_es_info;
            }

            if((status == FOUND) || (type == COUNT))
            {
                status = OK;
            }
        }

        /* Free PMT */
        (*(pmt_access.Unlock))(xconnection, &access);
    }

    return(status);
}

/*****************************************************************************************************
 *  Function Name : ExtractComponentInfo
 *  Description   : This function goes through the given PMT section, and looks for the given Component
 *                  It then extracts the required number of component element details and returns it.
 *
 *
 *  Parameters    : IN    : section         - pointer to PMT section to search
 *                      : IN    : component       - component to be searched for in the PMT.
 *                       INOUT : num_elements : number of subtitles required to be
 *                          extracted from PMT.
 *                          Returns the number of subtitles actually extracted.
 *                  OUT:    num_pmt_elem_available : Total number of subtitles available
 *                          in PMT
 *                  INOUT:    no_of_cc_pmt_element : number of closed caption service details
 *                           required to be extracted from PMT
 *                          Returns the number of closed caption service details actually extracted.
 *                  OUT:    data : Array of subtitle details extracted
 *                          from PMT.
 *                  OUT:    cc_data : Array of closed caption details extracted
 *                          from PMT.
 *
 *****************************************************************************************************************/
STATUS ExtractComponentInfo(UBYTE *section,
                         PMT_COMPONENT component,
                         UBYTE *num_elements,
                         UBYTE *num_pmt_elem_available,
                         UBYTE *no_of_cc_pmt_element,
                         PMT_COMPONENT_DATA *data,
                         PMT_CLOSED_CAPTION_DATA *cc_data)

{
    STATUS status = OK;
    USHORT bits_processed = 0;
    USHORT es_info_length = 0;
    PMT_HEADER pmthead;
    USHORT temp_es_pid = PID_NOT_PRESENT;
    DESCRIPTOR_HEAD desc;
    UBYTE num_elements_extracted = 0;
    UBYTE stream_type;
    /*SUBTITLE*/
    ULONG language = 0;
    PMT_SUBTITLE_DATA *sub_data;

#ifdef CLOSED_CAPTIONS_USED
    UBYTE max_possible_cc_elements = *no_of_cc_pmt_element;
    ULONG                   cc_lang;
    UBYTE                   dig_cc;
    UBYTE                   no_of_cc_services = 0;
#endif /* CLOSED_CAPTIONS_USED*/

    *num_pmt_elem_available = 0;
    *no_of_cc_pmt_element   = 0;

    /* Skip PMT HEADER and descriptors describing service */
    (void) ExtractPmtHeader(section, &bits_processed, &pmthead);
    bits_processed = pmthead.end_of_program_info;

    /*
         * Go through the whole section searching for component stream_type and
         * descriptor tags of interest
         */

    while(bits_processed < pmthead.end_of_section)
    {
        stream_type = RetrieveByteFromSection(section, &bits_processed);

        switch (component)
            {
            /*SUBTITLE*/
            case PMT_COMPONENT_SUBTITLE:
                {
                if (STREAM_PRIVATE_DATA == stream_type)
                {
                    temp_es_pid = ProcessEsHeader(section, &bits_processed, &es_info_length);

                    while (bits_processed < es_info_length)
                    {
                        ExtractDescriptorHeader(section, &bits_processed, &desc);

	                 if((UBYTE)DT_EXTENSION_DESCRIPTOR == desc.tag)
                        {
                            desc.tag = RetrieveByteFromSection(section, &bits_processed);
                        }
			
                        if(((UBYTE)DT_SUBTITLES == desc.tag) || ((UBYTE)DT_TELETEXT == desc.tag) || ((UBYTE)DT_SUBTITLE_TTML_EXT== desc.tag))
                        {
                            while (bits_processed < desc.end_of_descriptor)
                            {
                                (*num_pmt_elem_available)++;

                                if (num_elements_extracted < *num_elements)
                                {
                                    language = RetrieveThreeBytesFromSection(section, &bits_processed);
                                    /*CQ 1120227*/
                                    BinaryToLower(&language);
                                    sub_data = &data[num_elements_extracted].comp_data.sub_data;

                                    /*Extract subtitle information*/
                                    data[num_elements_extracted].comp_type = PMT_COMPONENT_SUBTITLE;
                                    sub_data->pid = temp_es_pid;
                                    sub_data->language = language;

                                    if ((UBYTE)DT_SUBTITLES == desc.tag)
                                    {
                                        sub_data->subtitle_type = RetrieveByteBitsFromSection(section, &bits_processed, BITS_SUBTITLE_TYPE);
                                        sub_data->sub_comp_type = SUBTITLE_DVB;
                                        sub_data->subtitle_detail.dvb.composition_page_id = RetrieveShortFromSection(section, &bits_processed);
                                        sub_data->subtitle_detail.dvb.ancillary_page_id = RetrieveShortFromSection(section, &bits_processed);
                                    }
				     else if (DT_SUBTITLE_TTML_EXT == desc.tag)
				     {
                                        sub_data->subtitle_type = RetrieveByteBitsFromSection(section, &bits_processed, BITS_SUBTITLE_TYPE);
		                         sub_data->sub_comp_type   = SUBTITLE_TTML;
				     }
                                    else
                                    {
                                        sub_data->subtitle_type = RetrieveByteBitsFromSection(section, &bits_processed, BITS_TELETEXT_TYPE);
                                        sub_data->sub_comp_type = SUBTITLE_TTXT;
                                        sub_data->subtitle_detail.ttxt.magazine_no = RetrieveShortBitsFromSection(section, &bits_processed, BITS_TELETEXT_MAGAZINE);
                                        sub_data->subtitle_detail.ttxt.page_no  = RetrieveShortBitsFromSection(section, &bits_processed, BITS_TELETEXT_PAGE);
                                    }

                                    num_elements_extracted++;
                                }
                                else
                                {
                                    if ((UBYTE)DT_SUBTITLES == desc.tag)
                                    {
                                        bits_processed += (BITS_ISO639LANG +
                                                            BITS_SUBTITLE_TYPE +
                                                            BITS_PAGE_IDS +
                                                            BITS_PAGE_IDS);
                                    }
                                    else
                                    {
                                        bits_processed += (BITS_ISO639LANG +
                                                            BITS_TELETEXT_TYPE +
                                                            BITS_TELETEXT_MAGAZINE +
                                                            BITS_TELETEXT_PAGE);
                                    }
                                }
                            }
                        }
                        else
                        {
                            bits_processed = desc.end_of_descriptor;
                        }
                    }
                }
                else if ( STREAM_SCTE_SUB == stream_type )
                {
                    (*num_pmt_elem_available)++;
                    temp_es_pid = ProcessEsHeader(section, &bits_processed, &es_info_length);

                    while (bits_processed < es_info_length)
                    {
                        ExtractDescriptorHeader(section, &bits_processed, &desc);

                        /* Currently we process only Language descriptor */
                        if ( desc.tag == (UBYTE)DT_ISO_639_LANGUAGE )
                        {
                            language = RetrieveThreeBytesFromSection(section, &bits_processed);
                        }

                        bits_processed = desc.end_of_descriptor;
                    }
                    if (num_elements_extracted < *num_elements)
                    {
                        sub_data = &data[num_elements_extracted].comp_data.sub_data;
                        sub_data->language        = language;
                        sub_data->pid             = temp_es_pid;
                        sub_data->subtitle_type   = SCTE_SUBTITLE_NORMAL;
                        sub_data->sub_comp_type   = SUBTITLE_SCTE;
                        num_elements_extracted++;
                    }
                }
#ifdef CLOSED_CAPTIONS_USED
                else if((MPEG_1_VIDEO == stream_type) || (MPEG_2_VIDEO == stream_type) || (MPEG_4_VIDEO == stream_type) || (MPEG_4_PART2_VIDEO == stream_type)|| (HEVC_VIDEO == stream_type))
                {
                    temp_es_pid = ProcessEsHeader(section, &bits_processed, &es_info_length);

                    while(bits_processed < es_info_length)
                    {
                        ExtractDescriptorHeader(section, &bits_processed, &desc);
                        if (desc.tag == (UBYTE)DT_CLOSED_CAPTION)
                        {
                            /* Skip reserved  */
                            bits_processed += BITS_RESERVED_3;
                            no_of_cc_services = RetrieveByteBitsFromSection(section, &bits_processed, 5);
                            while((0 != no_of_cc_services ) &&(bits_processed < desc.end_of_descriptor))
                            {
                                if(*no_of_cc_pmt_element < max_possible_cc_elements)
                                {
                                    cc_lang = RetrieveThreeBytesFromSection(section, &bits_processed);
                                    dig_cc  = RetrieveByteBitsFromSection(section, &bits_processed, 1);
                                    cc_data[*no_of_cc_pmt_element].cc_details.service_type = (CLOSED_CAPTION_SERVICE_TYPE)dig_cc;
                                    /* Skip reserved bit */
                                    bits_processed += BITS_RESERVED_1;
                                    if (dig_cc == (UBYTE)CC_SERVICE_708)
                                    {
                                        cc_data[*no_of_cc_pmt_element].cc_details.cc_lang = cc_lang;
                                        cc_data[*no_of_cc_pmt_element].cc_details.service_ID = RetrieveByteBitsFromSection(section, &bits_processed, 6);
                                        cc_data[*no_of_cc_pmt_element].cc_details.easy_read = (CLOSED_CAPTION_EASY_READ)RetrieveByteBitsFromSection(section, &bits_processed, 1);
                                        cc_data[*no_of_cc_pmt_element].cc_details.aspect_ratio = (CLOSED_CAPTION_ASPECT_RATIO)RetrieveByteBitsFromSection(section, &bits_processed, 1);
                                        (*no_of_cc_pmt_element)++;
                                    }
                                    else  /* CLOSED_CAPTION_608 */
                                    {
                                        bits_processed +=  (BITS_RESERVED_5 + BITS_LINE_21_FIELD + BITS_CC_EASY_READER + BITS_CC_WIDE_ASPECT_RATIO );
                                    }
                                    bits_processed += BITS_RESERVED_14;
                                }
                                else
                                {
                                    bits_processed = desc.end_of_descriptor;
                                }
                            }
                        }
                        bits_processed = desc.end_of_descriptor;
                    }
                }
#endif /* CLOSED_CAPTIONS_USED*/
                else
                {
                    bits_processed += (BITS_RESERVED_3 + BITS_PID + BITS_RESERVED_4);
                    es_info_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
                    bits_processed += (USHORT)(es_info_length * BITS_IN_BYTE);
                }
             }
             break;
             default:
             break;
         }
    } /* while (for each component) */

    *num_elements = num_elements_extracted;

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetEsPidFromSectionData
 *  Description   : Returns the PID of a given component type.
 *                  If more than 1 instance of a given type is present, and
 *                  those components have 'stream identifier' descriptors
 *                  present, then the component with the lowest component tag
 *                  shall be returned.
 *                  If stream identifiers are not present, then return the first
 *                  component. If only 1 of 2 components has a stream identifier
 *                  descriptor, this one shall be selected.
 *
 *
 *  Parameters    : section         - pointer to section to search
 *                : stream_type     - desired stream type
 *                : es_pid          - Location to place pid
 *                : component_tag   - component tag corresponding to the pid
 *
 *  Changes       : es_pid          - pid found which matches stream type
 *
 *  Returns       : OK              - pid found
 *                  PID_NOT_PRESENT - pid not found
 *
 ******************************************************************************/
STATUS GetEsPidFromSectionData(UBYTE *section,
                                          UBYTE stream_type,
                                          USHORT *es_pid,
                                          UBYTE *comp_tag)
{
    return ProcessPmtEsPid(section, stream_type, es_pid, comp_tag);
}

/*******************************************************************************
 *
 *  Function Name : ProcessEsHeader
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static USHORT ProcessEsHeader(UBYTE *section, USHORT *bits_processed, USHORT*es_info_length)
{
  USHORT pid;

  bits_processed[0] += BITS_RESERVED_3;
  pid = RetrieveShortBitsFromSection(section, bits_processed, BITS_PID);
  bits_processed[0] += BITS_RESERVED_4;
  es_info_length[0] = RetrieveThreeNibblesFromSection(section, bits_processed);
  es_info_length[0] = (USHORT)(bits_processed[0] + (es_info_length[0] * BITS_IN_BYTE));

  return(pid);
}

/**************************AIT related PMT enquiries******************************/
#ifdef HBBTV_AIT_SUPPORT
/****************************************************************************
 *
 *  Function Name : ExtractAitInfo
 *  Description   : This functin will parse the PMT and extracts the information
 *                  in the Application Signalling Descriptor.
 *
 *  Input Params  : service_id
 *                  appln_type
 *                  xconnection
 *
 *  Output Params : ait_info
 *
 *  INOUT Params  : num_of_app_types
 *
 *  Changes       :
 *  Returns       : OK,
 *                  ERROR
 *
 ******************************************************************************/
STATUS ExtractAitInfo(USHORT                service_id,
                        XCONNECTION         xconnection,
                        PMT_AIT_INFO        *ait_info,
                        USHORT              *num_of_app_types,
                        AIT_APPLICATION_TYPE appln_type)
{
    DB_ACCESS_CONTROL access;
    UBYTE * section;
    STATUS status = NOT_OK;
    XC_PMT_TABLE_ACCESS pmt_access;
    UBYTE  pmt_stream_type;
    USHORT pmt_stream_pid;
    USHORT bits_processed = 0;
    USHORT es_info_length = 0;
    PMT_HEADER pmthead;
    DESCRIPTOR_HEAD desc;
    USHORT app_type_index = 0;
    USHORT req_no_of_app_types = 0;
    USHORT app_type = 0;
    UBYTE app_version = 0;

    CORE_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "ExtractAitInfo",
                "ExtractAitInfo xconn = %d", xconnection));

    req_no_of_app_types = *num_of_app_types;
    if(ait_info)
    {
        for(app_type_index = 0; app_type_index < req_no_of_app_types; app_type_index++)
        {
            ait_info[app_type_index].app_type       = DVB_INVALID_APPLICATION;
            ait_info[app_type_index].app_version    = AIT_INVALID_APP_VERSION;
            ait_info[app_type_index].pid            = AIT_INVALID_APP_PID;
        }
    }

    app_type_index = 0;
    *num_of_app_types = 0;

    /* Gets the pmt context */
    status = XCGetPmtContext(xconnection,&pmt_access);
    if (status == OK)
    {
        status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);
        if(status == OK)
        {
            /* Extract the pmt header */
            (void) ExtractPmtHeader(section, &bits_processed, &pmthead);
            bits_processed = pmthead.end_of_program_info;
            /* */
            while((bits_processed < pmthead.end_of_section))
            {
                /* Get stream type and es pid */
                pmt_stream_type = RetrieveByteFromSection(section, &bits_processed);
                pmt_stream_pid = ProcessEsHeader(section, &bits_processed, &es_info_length);
                if (pmt_stream_type == PRIVATE_SECTIONS)
                {
                    while(bits_processed < es_info_length)
                    {
                        /* Search for Application Signalling Descriptor */
                        ExtractDescriptorHeader(section, &bits_processed, &desc);
                        if(desc.tag == (UBYTE)DT_APPLICATION_SIGNALLING)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ExtractAitInfo","App Signaling Desc found..."));
                            while(bits_processed < desc.end_of_descriptor)
                            {
                                app_type = RetrieveShortFromSection(section, &bits_processed);
                                app_version = APPLICATION_VERSION_MASK & RetrieveByteFromSection(section, &bits_processed);

                                CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ExtractAitInfo","ExtractAitInfo  xconn(%d) app_type(%u) appVer(%d)",
                                    xconnection,
                                    app_type,
                                    app_version));

                                if((app_type == (USHORT)appln_type) ||
                                    (DVB_ALL_APPLICATIONS == appln_type))
                                {
                                    if(ait_info == NULL)
                                    {
                                        /*
                                         * Get the total number of application type's
                                         * listed in the Application Signalling Descriptor
                                         */
                                        (*num_of_app_types)++;
                                        CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ExtractAitInfo","ExtractAitInfo  NoOfAppTypes(%d)",
                                            *num_of_app_types));
                                    }
                                    else if(app_type_index < req_no_of_app_types)
                                    {
                                        /* Fill in the output parameters */
                                        ait_info[app_type_index].app_version = app_version;
                                        ait_info[app_type_index].pid = pmt_stream_pid;
                                        ait_info[app_type_index].app_type  = (AIT_APPLICATION_TYPE)app_type;

                                        CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ExtractAitInfo","ExtractAitInfo  appVer(%d) AIT_PID(0x%x) appType(%x) index(%u) reqNoOfApp(%u)",
                                            ait_info[app_type_index].app_version,
                                            ait_info[app_type_index].pid,
                                            ait_info[app_type_index].app_type,
                                            app_type_index,
                                            req_no_of_app_types));

                                        app_type_index++;
                                        (*num_of_app_types)++;
                                    }
                                    else
                                    {
                                        /* break from the Desc loop */
                                        bits_processed = (USHORT)es_info_length;
                                        break;
                                    }
                                }
                            }
                        }
                        bits_processed = desc.end_of_descriptor;
                    }
                }
                /* Increment the bits_processed till end of the es info */
                bits_processed = es_info_length;
                if ((app_type_index >= req_no_of_app_types) &&
                    (ait_info != NULL))
                {
                    /*
                     * If the application_type is found and extracted, break
                     */
                    break;
                }
            }
        }
        /* Free PMT access */
        (*(pmt_access.Unlock))(xconnection, &access);
    }
    CORE_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ExtractAitInfo","ExtractAitInfo  exit. NoOfAppTypes(%d)",
        (*num_of_app_types)));
    return(status);
}

#endif /* HBBTV_AIT_SUPPORT */
/*****************************Ait related ***************************************/

/**************************DSMCC related PMT enquiries******************************/
/***************************************************************************/

/****************************************************************************
 *
 *  Function Name : ExtractDsmPidFromAssocTag
 *  Description   : Get PID from PMTs assoc' tag mapping
 *
 *  Input Params  : service_id
 *                  assoc_tag
 *
 *  Output Params : p_es_pid
 *  Changes       :
 *  Returns       : OK,
 *                  ERROR
 *
 ******************************************************************************/
STATUS ExtractDsmPidFromAssocTag(USHORT service_id, USHORT assoc_tag, USHORT *p_es_pid, XCONNECTION xconnection)
{
  DB_ACCESS_CONTROL access;
  UBYTE *section;
  PMT_HEADER pmthead;
  STATUS status;
  USHORT bits_processed = 0;
  XC_PMT_TABLE_ACCESS pmt_access;

  status = XCGetPmtContext(xconnection,&pmt_access);

  if (status == OK)
  {
       /* Lock PMT and get pointer */
      status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);

      if(status == OK)
      {
        status = ExtractPmtHeader(section, &bits_processed, &pmthead);
        if(status == OK)
        {
          /* skip over descriptors resided in program info bytes */
          bits_processed = pmthead.end_of_program_info;

          /* search streams for carousel descriptor & association tag descriptor */
          status = SearchDsmPid(section,
                                &bits_processed,
                                pmthead.end_of_section,
                                assoc_tag,
                                p_es_pid);
        }
      }

      /* Free PMT */
      (*(pmt_access.Unlock))(xconnection, &access);
  }

  return(status);
}

#ifdef ENABLE_SARFT_SUPPORT
/****************************************************************************
 *
 *  Function Name : ExtractDSIPidFromPMT
 *  Description   : Get DSI PID from PMTs assoc' tag or stream identifier's component tag mapping
 *
 *  Input Params  : service_id
 *                  assoc_tag
 *                  xconnection
 *
 *  Output Params : p_es_pid (DSI pid)
 *  Changes       :
 *  Returns       : OK,
 *                  ERROR
 *
 ******************************************************************************/
STATUS ExtractDSIPidFromPMT(USHORT service_id, UBYTE component_tag, USHORT *p_es_pid, XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    PMT_HEADER pmthead;
    STATUS status;
    USHORT bits_processed = 0;
    XC_PMT_TABLE_ACCESS pmt_access;

    status = XCGetPmtContext(xconnection,&pmt_access);

    if (status == OK)
    {
        /* Lock PMT and get pointer */
        status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);

        if(status == OK)
        {
            status = ExtractPmtHeader(section, &bits_processed, &pmthead);
            if(status == OK)
            {
                /* skip over descriptors resided in program info bytes */
                bits_processed = pmthead.end_of_program_info;

                /* search streams for stream identifier descriptor & association tag descriptor */
                status = SearchDsiPid(section,
                                    &bits_processed,
                                    pmthead.end_of_section,
                                    component_tag,
                                    p_es_pid);
            }
            /* Free PMT */
            (*(pmt_access.Unlock))(xconnection, &access);
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : SearchDsiPid
 *  Description   : extract es info from PMT and map the target_assoc_tag with
 *                  stream identifier descriptor's component tag or with Association tag of
 *                  association tag descriptor.
 *
 *  Parameters    :
 *  input         : p_section
 *                  p_bits_processed
 *                  end_of_section
 *                  target_comp_tag
 *
 *  output          p_es_pid (DSI PID)
 *
 *  Changes       :
 *  Returns       : ERR_NO_DESCRIPTOR, OK
 *
 *********************************************************************************/
static STATUS SearchDsiPid( UBYTE *p_section,
                            USHORT *p_bits_processed,
                            USHORT end_of_section,
                            UBYTE target_comp_tag,
                            USHORT *p_es_pid)
{
    USHORT pid;
    USHORT es_info_end;
    DESCRIPTOR_HEAD desc;
    STATUS status = ERR_NO_DESCRIPTOR;
    USHORT bits_processed;
    UBYTE component_tag;

    bits_processed = *p_bits_processed;

    /* loop until end of section is reached or mapping found*/
    while((bits_processed < end_of_section )&&(status != OK))
    {
        /* start processing info of a stream */
        bits_processed += BITS_STREAM_TYPE;
        pid = ProcessEsHeader(p_section, &bits_processed, &es_info_end);

        /* loop until end of descriptor or until mapping found*/
        while((bits_processed < es_info_end )&&(status != OK))
        {
            /* extract descriptor info */
            ExtractDescriptorHeader(p_section,
                                    &bits_processed,
                                    &desc);

            /* Extract component tag from stream identifier descriptor */
            if(desc.tag == (UBYTE)DT_STREAM_IDENTIFIER)
            {
                component_tag = RetrieveByteFromSection(p_section, &bits_processed);

                SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SearchDsiPid"," <DT_STREAM_IDENTIFIER> available... ReqCompTag(0x%x) ES_CompTag(0x%x) ES_Pid(0x%x)",
                        target_comp_tag,
                        component_tag,
                        pid));

                if(component_tag == target_comp_tag)
                {
                    *p_es_pid = pid;
                    status = OK;

                    SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SearchDsiPid"," Obtained DSI PID(0x%x) Obtained...", *p_es_pid));
                }
            }

            /* update pointer to end of descriptor processed */
            bits_processed = desc.end_of_descriptor;
        }
        /* update pointer to end of es_info bytes of the processed stream */
        bits_processed = es_info_end;
    }

    /* Update passed parameter */
    *p_bits_processed = bits_processed;

    return(status);
}
#endif /* ENABLE_SARFT_SUPPORT */


/****************************************************************************
 *
 *  Function Name : ExtractDsmStartupParams
 *  Description   : Get PID for DSMCC startup (PID of DSI)
 *
 *  Input Params  : service_id
 *                  es_pid
 *                  xconnection
 *
 *  Output Params : p_trans_id
 *                  p_timeout
 *
 *  Changes       :
 *  Returns       : OK,
 *                  ERROR
 *
 ******************************************************************************/
STATUS ExtractDsmStartupParams(USHORT service_id, USHORT es_pid, ULONG *p_trans_id, ULONG *p_timeout, XCONNECTION xconnection)
{
  DB_ACCESS_CONTROL access;
  UBYTE *section;
  PMT_HEADER pmthead;
  STATUS status;
  USHORT bits_processed = 0;
  XC_PMT_TABLE_ACCESS pmt_access;

  status = XCGetPmtContext(xconnection,&pmt_access);

  if (status == OK)
  {
      /* Lock PMT and get pointer */
      status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);

      if(status == OK)
      {
        status = ExtractPmtHeader(section, &bits_processed, &pmthead);
        if(status == OK)
        {
          /* skip over descriptors resided in program info bytes */
          bits_processed = pmthead.end_of_program_info;

          /* search for descriptor  */
          status = SearchDsmStartUpParams(section,
                                          &bits_processed,
                                          pmthead.end_of_section,
                                          es_pid,
                                          p_trans_id,
                                          p_timeout);
        }
        /* Free PMT */
        (*(pmt_access.Unlock))(xconnection, &access);
      }
  }
  return(status);
}


/*******************************************************************************
 *
 *  Function Name : SearchDsmPid
 *  Description   : extract es info from PMT
 *
 *  Parameters    :
 *  input         : p_section
 *                  p_bits_processed
 *                  end_of_section
 *                  target_assoc_tag
 *
 *  output          p_es_pid
 *
 *  Changes       :
 *  Returns       : ERR_NO_DESCRIPTOR, OK
 *
 *********************************************************************************/
static STATUS SearchDsmPid(UBYTE *p_section,
                           USHORT *p_bits_processed,
                           USHORT end_of_section,
                           USHORT target_assoc_tag,
                           USHORT *p_es_pid)
{
    USHORT pid;
    USHORT es_info_end;
    USHORT assoc_tag;
    USHORT tag_use;
    USHORT local_bits_processed;
    ULONG  transac_id;
    ULONG  timeout;
    DESCRIPTOR_HEAD desc;
    STATUS status = ERR_NO_DESCRIPTOR;
    UBYTE stream_type = 0;

    local_bits_processed = *p_bits_processed;

    /* loop until end of section is reached or mapping found*/
    while((local_bits_processed < end_of_section )&&(status != OK))
    {
        /* start processing info of a stream */  
        stream_type = RetrieveByteFromSection(p_section, &local_bits_processed);

        pid = ProcessEsHeader(p_section,
                              &local_bits_processed,
                              &es_info_end);

        /* loop until end of descriptor or until mapping found*/
        while(
#ifdef CORE_DSMCC_OPEN_FILTER
              (stream_type == DSMCC_DATA) && 
#endif /* CORE_DSMCC_OPEN_FILTER */
              (local_bits_processed < es_info_end )&&(status != OK))
        {
            /* extract descriptor info */
            ExtractDescriptorHeader(p_section,
                                    &local_bits_processed,
                                    &desc);

            /* check for association tag descriptor */
            if(desc.tag == (UBYTE)DT_ASSOCIATION_TAG)
            {
                status = ERR_NOT_AVAILABLE;

                /* extract association tag and any related info */
                ExtractAssociationTagDescriptor(p_section,
                                                &local_bits_processed,
                                                &tag_use,
                                                &assoc_tag,
                                                &transac_id,
                                                &timeout);

                /*If we have found our assoc tag*/
                if(assoc_tag == target_assoc_tag)
                {
                    *p_es_pid = pid;
                    status = OK;
                }

            }
/*ULive01750983 - MHCore: Use Component tag for DSMCC if association tag is not present*/
#ifdef CORE_CONFIG_USE_COMPONENT_TAG_FOR_DSMCC
            else if((desc.tag == (UBYTE)DT_STREAM_IDENTIFIER))
            {
                /* it will fill the 8 bits component tag from this descriptor */
                assoc_tag = RetrieveByteFromSection(p_section, &local_bits_processed);

                if(assoc_tag == (target_assoc_tag & BYTE_MASK))
                {
                    *p_es_pid = pid;
                    status = OK;
                }
            }
#endif /* CORE_CONFIG_USE_COMPONENT_TAG_FOR_DSMCC */
            /* update pointer to end of descriptor processed */
            local_bits_processed = desc.end_of_descriptor;
        }
        /* update pointer to end of es_info bytes of the processed stream */
        local_bits_processed = es_info_end;
    }

    /*Update passed parameter*/
    *p_bits_processed = local_bits_processed;

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : SearchDsmStartUpParams
 *  Description   : extract start up info from PMT
 *
 *  Parameters    :
 *  input         :   p_section
 *                    p_bits_processed
 *                    end_of_section
 *                    es_pid
 *
 *  output            p_trans_id
 *                    p_dsi_timeout
 *
 *  Changes       :
 *  Returns       : ERR_NO_DESCRIPTOR, ERR_NOT_AVAILABLE, OK
 *
 *********************************************************************************/
static STATUS SearchDsmStartUpParams( UBYTE *p_section,
                                      USHORT *p_bits_processed,
                                      USHORT end_of_section,
                                      USHORT es_pid,
                                      ULONG *p_trans_id,
                                      ULONG *p_dsi_timeout)
{
  USHORT es_info_end;
  USHORT assoc_tag;
  USHORT tag_use;
  USHORT local_bits_processed;
  ULONG transac_id;
  ULONG timeout;
  DESCRIPTOR_HEAD desc;
  STATUS status = ERR_NO_DESCRIPTOR;

  local_bits_processed = *p_bits_processed;

  /* loop until end of section is reached or mapping found*/
  while((local_bits_processed < end_of_section )&&(status != OK))
  {
    /* start processing info of a stream */
    local_bits_processed += BITS_STREAM_TYPE;

    /* Only process ES info if it matches the PID we want */
    if (ProcessEsHeader(p_section, &local_bits_processed, &es_info_end) == es_pid)
    {
        /* loop until end of descriptor or until startup params found*/
        while ((local_bits_processed < es_info_end )&&(status != OK))
        {
          /* extract descriptor info */
          ExtractDescriptorHeader(p_section,
                                  &local_bits_processed,
                                  &desc);

          /* check for association tag descriptor */
          if (desc.tag == (UBYTE)DT_ASSOCIATION_TAG)
          {
            status = ERR_NOT_AVAILABLE;

            /* extract association tag and any related info */
            ExtractAssociationTagDescriptor(p_section,
                                            &local_bits_processed,
                                            &tag_use,
                                            &assoc_tag,
                                            &transac_id,
                                            &timeout);

            /*If we have found the start up params*/
            if(tag_use == DSI_USED)
            {
              *p_trans_id = transac_id;
              *p_dsi_timeout = timeout;

              status = OK;
            }
          }
/*ULive01750983 - MHCore: Use Component tag for DSMCC if association tag is not present*/
#ifdef CORE_CONFIG_USE_COMPONENT_TAG_FOR_DSMCC
          else if((desc.tag == (UBYTE)DT_STREAM_IDENTIFIER))
          {            
            *p_trans_id = 0xFFFFFFFF;
            *p_dsi_timeout = 0xFFFFFFFF;
            status = OK;
          }
#endif /* CORE_CONFIG_USE_COMPONENT_TAG_FOR_DSMCC */
          /* update pointer to end of descriptor processed */
          local_bits_processed = desc.end_of_descriptor;
        }
    }
    /* update pointer to end of es_info bytes of the processed stream */
    local_bits_processed = es_info_end;
  }

  /*Update passed param*/
  *p_bits_processed = local_bits_processed;

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : ExtractAssociationTagDescriptor
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractAssociationTagDescriptor(UBYTE *p_section,
                                            USHORT *p_bits_processed,
                                            USHORT *p_tag_use,
                                            USHORT *p_assocn_tag,
                                            ULONG *p_transacId,
                                            ULONG *p_timeout)
{
    *p_assocn_tag = RetrieveShortFromSection(p_section, p_bits_processed);
    *p_tag_use  = RetrieveShortFromSection(p_section, p_bits_processed);

    if(*p_tag_use == DSI_USED)
    {
        *p_bits_processed += BITS_IN_BYTE;
        *p_transacId = RetrieveLongFromSection(p_section, p_bits_processed);
        *p_timeout = RetrieveLongFromSection(p_section, p_bits_processed);
    }
}


static BOOLEAN SearchForDescriptor(UBYTE *section,
                                   USHORT start_pos,
                                   USHORT finish_pos,
                                   UBYTE tag_to_find)
{
    DESCRIPTOR_HEAD desc;

    while(start_pos < finish_pos)
    {
        ExtractDescriptorHeader(section, &start_pos, &desc);

        if(desc.tag == tag_to_find)
        {
            return(TRUE);
        }

        start_pos = desc.end_of_descriptor;
    }

    return(FALSE);
}

/*******************************************************************************
 *
 *  Function Name : ExtractStreamTypeFromPid
 *  Description   : Extracts stream type for the given es pid.
 *
 *  Parameters    : service id, es pid, xconnection. Location to store stream type.
 *  Changes       : stream type data.
 *                  if stream type is MPEG_4_AAC_AUDIO or MPEG_2_AAC_AUDIO, extracts aac_byte_value.
 *  Returns       : OK if pid is found. Else NOT_OK.
 *
 ******************************************************************************/
STATUS ExtractStreamTypeFromPid(USHORT service_id, UBYTE *stream_type, UBYTE *aac_type_byte, UBYTE *ac3_desc_type, USHORT es_pid, XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    UBYTE * section;
    STATUS status = NOT_OK;
    XC_PMT_TABLE_ACCESS pmt_access;

    USHORT bits_processed = 0;
    USHORT es_info_length;
    PMT_HEADER pmthead;
    DESCRIPTOR_HEAD desc;
    UBYTE aac_type_flag = 0;

    status = XCGetPmtContext(xconnection,&pmt_access);
    *aac_type_byte = 0;

    AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ExtractStreamTypeFromPid", "XCGetPmtContext returns %d", status));
    if (status == OK)
    {
        status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);
        AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ExtractStreamTypeFromPid", "PMT Lock returns %d", status));

        if(status == OK)
        {
            status = NOT_OK;
            (void) ExtractPmtHeader(section, &bits_processed, &pmthead);
            bits_processed = pmthead.end_of_program_info;

            while(bits_processed < pmthead.end_of_section)
            {
                *stream_type = RetrieveByteFromSection(section, &bits_processed);
                if (es_pid == ProcessEsHeader(section, &bits_processed, &es_info_length))
                {
                    AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ExtractStreamTypeFromPid", "Found pid type %d", *stream_type ));
                    status  = OK;
                    if (*stream_type == MPEG_4_AAC_AUDIO || *stream_type == MPEG_2_AAC_AUDIO)
                    {
                        while(bits_processed < es_info_length)
                        {

                           ExtractDescriptorHeader(section, &bits_processed, &desc);

                           if (desc.tag == (UBYTE)DT_AAC_DVB_AUDIO_STREAM)
                           {
                                /* Skip Profile and Level */
                                bits_processed = bits_processed + BITS_IN_BYTE;
                                /* Get the AAC type flag from AAC Descriptor */
                                aac_type_flag = RetrieveByteFromSection(section, &bits_processed);

                                if ( aac_type_flag & 0x80 )
                                {
                                    /* Get the AAC type from the AAC Descriptor */
                                    *aac_type_byte = RetrieveByteFromSection(section, &bits_processed);
                                }
                                else
                                {
                                    *aac_type_byte = 0x00;
                                }
                           }
                           bits_processed = desc.end_of_descriptor;
                        }
                    }
                    if ((*stream_type == STREAM_PRIVATE_DATA)||(*stream_type == STREAM_ATSC_AC3_PLUS))
                    {
                        while(bits_processed < es_info_length)
                        {
                            ExtractDescriptorHeader(section, &bits_processed, &desc);
                            if((desc.tag == (UBYTE)DT_AC3_PLUS_DVB_AUDIO_STREAM) || (desc.tag == (UBYTE)DT_AC3_DVB_AUDIO_STREAM))
                            {
                                *ac3_desc_type = desc.tag;
                            }
                            bits_processed = desc.end_of_descriptor;
                        }
                    }

                    break;
                }
                bits_processed = (USHORT)es_info_length;
            }
            /* Free PMT access */
            (*(pmt_access.Unlock))(xconnection, &access);
        }
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ExtractStreamComponentInfo
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *
 *  Returns       :
 ******************************************************************************/

STATUS ExtractStreamComponentInfo(
                                USHORT          service_id,
                                XCONNECTION     xconnection,
                                UBYTE           *stream_type,
                                DESCRIPTOR_TAGS *stream_content,
                                USHORT          *es_pid)
{
    DB_ACCESS_CONTROL access;
    UBYTE * section;
    STATUS status = NOT_OK;
    XC_PMT_TABLE_ACCESS pmt_access;
    UBYTE  pmt_stream_type;
    USHORT pmt_stream_pid;
    USHORT bits_processed = 0;
    USHORT es_info_length;
    PMT_HEADER pmthead;
    DESCRIPTOR_HEAD desc;
    USHORT data_broad_caster_id;
    UBYTE section_type;
    UBYTE section_data_length;

    status = XCGetPmtContext(xconnection,&pmt_access);

    if (status == OK)
    {
        status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);

        if (status == OK)
        {
            status = NOT_OK;

            (void) ExtractPmtHeader(section, &bits_processed, &pmthead);
            bits_processed = pmthead.end_of_program_info;

            while((bits_processed < pmthead.end_of_section) && (status != OK))
            {
                pmt_stream_type = RetrieveByteFromSection(section, &bits_processed);
                pmt_stream_pid = ProcessEsHeader(section, &bits_processed, &es_info_length);

                switch(*stream_type)
                {
                    case MPEG_1_VIDEO:
                    case MPEG_2_VIDEO:
                    case MPEG_4_VIDEO:
                    case MPEG_4_PART2_VIDEO:
                    case HEVC_VIDEO:
                        if ( pmt_stream_type == HEVC_VIDEO   || pmt_stream_type == MPEG_2_VIDEO || pmt_stream_type == MPEG_4_VIDEO ||
                             pmt_stream_type == MPEG_1_VIDEO || pmt_stream_type == MPEG_4_PART2_VIDEO )
                        {
                            *stream_type    = pmt_stream_type;
                            *stream_content = DT_VIDEO_STREAM;
                            *es_pid         = pmt_stream_pid;
                            status  = OK;
                        }
                        break;

                    case STREAM_ATSC_AC3:
                    case MPEG_1_AUDIO:
                    case MPEG_2_AUDIO:
                    case MPEG_4_AUDIO:
                    case MPEG_2_AAC_AUDIO:
                    case MPEG_4_AAC_AUDIO:
                    {
                        if (pmt_stream_type == MPEG_2_AUDIO || pmt_stream_type == MPEG_4_AUDIO || pmt_stream_type == MPEG_2_AAC_AUDIO || pmt_stream_type == MPEG_4_AAC_AUDIO || pmt_stream_type == MPEG_1_AUDIO)
                        {
                            *stream_type    = pmt_stream_type;
                            *stream_content = DT_AUDIO_STREAM;
                            *es_pid         = pmt_stream_pid;
                            status  = OK;
                        }
                        else if (pmt_stream_type == STREAM_PRIVATE_DATA || pmt_stream_type == STREAM_ATSC_AC3)
                        {
                            DESCRIPTOR_HEAD desc_head;

                            while((bits_processed < es_info_length))
                            {
                                ExtractDescriptorHeader(section, &bits_processed, &desc_head);

                                /* Check for AC3+ descriptor and for an AC3 descriptor against the corresponding stream type, */
                                /* depending on the method used to signal the AC3 stream - DVB vs. ATSC */
                                if ((pmt_stream_type == (UBYTE)STREAM_PRIVATE_DATA &&
                                    (desc_head.tag == (UBYTE)DT_AC3_PLUS_DVB_AUDIO_STREAM || desc_head.tag == (UBYTE)DT_AC3_DVB_AUDIO_STREAM) ) ||
                                    (pmt_stream_type == (UBYTE)STREAM_ATSC_AC3 && desc_head.tag == (UBYTE)DT_AC3_ATSC_AUDIO_STREAM))
                                {
                                    *stream_type    = pmt_stream_type;
                                    *stream_content = (DESCRIPTOR_TAGS)desc_head.tag;
                                    *es_pid         = pmt_stream_pid;
                                    status = OK;
                                    break;
                                }

                                bits_processed = desc_head.end_of_descriptor;
                            }
                        }
                    }
                        break;

                    case PRIVATE_SECTIONS: /* Used to find CNP pid for BDL */
                    {
                        if (pmt_stream_type == PRIVATE_SECTIONS)
                        {
                            while((bits_processed < es_info_length) && (status != OK))
                            {
                                ExtractDescriptorHeader(section, &bits_processed, &desc);

                                BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ExtractStreamComponentInfo", "desc tag %d",
                                            desc.tag));

                                if(desc.tag == (UBYTE)DT_DATA_BROADCAST_ID)
                                {
                                    data_broad_caster_id = RetrieveShortFromSection(section, &bits_processed);

                                    BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ExtractStreamComponentInfo", "data_broad_caster_id %d",
                                                data_broad_caster_id));

                                    if(data_broad_caster_id == NDS_DATA_BROADCASTER_ID)
                                    {
                                        while((status!= OK) && (bits_processed < (desc.end_of_descriptor-2))) /* -2 because databroadcaster is extracted */
                                        {
                                            section_type = RetrieveByteFromSection(section, &bits_processed);
                                            section_data_length = RetrieveByteFromSection(section, &bits_processed);

                                            BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ExtractStreamComponentInfo", "section_type %d section_data_length %d",
                                                        section_type,
                                                        section_data_length));

                                            if(section_type == DATA_BROADCASTER_ID_SECTION_TYPE_CNP) /* CNP found */
                                            {
                                                *stream_type    = pmt_stream_type;
                                                *stream_content = (DESCRIPTOR_TAGS)desc.tag;
                                                *es_pid         = pmt_stream_pid;
                                                status = OK;
                                                BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ExtractStreamComponentInfo", "CNP Found pid %d", pmt_stream_pid));
                                                break;
                                            }
                                            /* As currently we are not going to parse the section data just increment the bits processed */
                                            bits_processed = bits_processed + (section_data_length * BITS_IN_BYTE);
                                        }
                                    }
                                }
                                bits_processed = desc.end_of_descriptor;
                            }
                        }
                    }
                    break;
                    default:
                        break;
                }

                bits_processed = (USHORT)es_info_length;
            }
            /* Free PMT access */
            (*(pmt_access.Unlock))(xconnection, &access);
        }
    }
    return(status);
}

/*******************************************************************************
 *  Function Name : ValidComponentInNewPmt
 *  Description   :
 *                  1. Parses the PMT data for this xconnection and finds out the
 *                     PMT is valid.
 *                  2. This check is done only for recording xconnection when
 *                     new PMT arrives during recording. We should drop the PMT
 *                     and recording should not started if there is only data pid.
 *                  3. PMT is considered valid only if it has video and/or audio
 *                     pid.
 *
 *  Parameters    : XCONNECTION xconn_value
 *                  USHORT      service_id
 *
 *  Changes       : None.
 *
 *  Returns       : BOOLEAN TRUE  - If PMT is valid.
 *                          FALSE - If PMT is NULL. Even if we fail to read
 *                                  the section for some reason, we shall return
 *                                  false.
 *
 ******************************************************************************/
BOOLEAN ValidComponentInNewPmt( XCONNECTION xconn_value, USHORT service_id )
{
    BOOLEAN ret_value = FALSE;
    STATUS status;
    XC_PMT_TABLE_ACCESS pmt_access;
    DB_ACCESS_CONTROL   access;
    UBYTE               *section;
    USHORT              bits_processed = 0;
    PMT_HEADER          pmt_header;
    ES_LOOP_HEADER es_header;
    XCONNTYPE curr_xconn_type;

    status = XCGetPmtContext(xconn_value, &pmt_access);

    if ( status == OK )
    {
        (void)XCGetXconnType(xconn_value, &curr_xconn_type);
        status = (*(pmt_access.Lock))(xconn_value, &section, &access, service_id);

        if(OK == status)
        {
            (void)ExtractPmtHeader(section, &bits_processed, &pmt_header);

            XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"ValidComponentInNewPmt",
                               "xconn:%d; ser_id:%d; pmt_ver:%d",
                               xconn_value, service_id, (( section[5] & 0x3E ) >> 1 ) ));

            bits_processed = pmt_header.end_of_program_info;

            while ( ( bits_processed < pmt_header.end_of_section ) &&
                    ( ret_value != TRUE ) )
            {
                ExtractEsLoopHeader(section, &es_header, &bits_processed);

                /* Just a logical grouping of possible switch statements. */
                switch ( es_header.stream_type )
                {
                    /* Video is handled as a single group. */
                    case MPEG_1_VIDEO:
                    case MPEG_2_VIDEO:
                    case MPEG_4_VIDEO:
                    case MPEG_4_PART2_VIDEO:
                    case HEVC_VIDEO:
                        ret_value = TRUE;
                        break;

                    /* Audio which is directly obtained as stream type
                     * is handled as a single group.
                     */
                    case MPEG_1_AUDIO:
                    case MPEG_2_AUDIO:
                    case MPEG_4_AUDIO:
                    case MPEG_4_AAC_AUDIO:
                    case MPEG_2_AAC_AUDIO:
                    case STREAM_ATSC_AC3:
                        ret_value = TRUE;
                        break;

                    /* Audio obtained as a part of descriptor for
                     * stream type: STREAM_PRIVATE_DATA.
                     */
                    case STREAM_PRIVATE_DATA:
                        if ( curr_xconn_type == XCONNTYPE_LIVE_VIEWING )
                        {
                            ret_value = TRUE;
                        }
                        else
                        {
                            ret_value = SearchForDescriptor(section,
                                                            bits_processed,
                                                            es_header.end_of_es_loop,
                                                            (UBYTE)DT_AC3_PLUS_DVB_AUDIO_STREAM );
                            if ( ret_value == FALSE )
                            {
                                ret_value = SearchForDescriptor(section,
                                                                bits_processed,
                                                                es_header.end_of_es_loop,
                                                                (UBYTE)DT_AC3_DVB_AUDIO_STREAM );
                            }
                        }
                        break;

                    default:
                        /* XTV currently cannot handle data only recording.
                         * Ex: DSM-CC components only; hence for a recording
                         * xconnection, any component other than audio & video must not
                         * be considered. But in case of live, presence of ANY SINGLE
                         * components makes the PMT as valid.
                         */
                        if ( curr_xconn_type == XCONNTYPE_LIVE_VIEWING )
                        {
                            ret_value = TRUE;
                        }
                        else
                        {
                            ret_value = FALSE;
                        }
                        break;
                }

                bits_processed = es_header.end_of_es_loop;
            }
        }

        (*(pmt_access.Unlock))(xconn_value, &access);
    }

    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"ValidComponentInNewPmt", "ret_value:%s",
                    ( ret_value == TRUE ) ? "TRUE" : "FALSE" ));
    return ( ret_value );
}

#ifdef ENABLE_MHC_SUPPORT
/*******************************************************************************
 *  Function Name : ExtractPmtSectionData
 *  Description   : Extracts the PMT section data
 *
 *  Parameters    : XCONNECTION xconnection
 *                  UBYTE * section_buffer,
 *                  AUDIO_COMPONENT_TYPE audio_comp_type,
 *                  USHORT *section_length,
 *                  USHORT service_id,
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS  ExtractPmtSectionData(
                                XCONNECTION xconnection,
                                UBYTE * section_buffer,
                                USHORT *section_length,
                                USHORT service_id)
{
    XC_PMT_TABLE_ACCESS pmt_access;
    DB_ACCESS_CONTROL   access;
    STATUS              status;
    USHORT              section_size;
    UBYTE           *   section;

    status = XCGetPmtContext(xconnection, &pmt_access);
    if (OK == status)
    {
        status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);
        if(OK == status)
        {
            section_size = ExtractPmtSectionSize(section);
            if(section_size <= *section_length)
            {
                *section_length = section_size;
                memcpy(section_buffer,section,*section_length);
            }
            else
            {
                status = NOT_OK;
            }
        }
        /* Free PMT access */
        (*(pmt_access.Unlock))(xconnection, &access);
    }
    return (status);
}
#endif /* ENABLE_MHC_SUPPORT */

#if defined(ENABLE_XADS_SUPPORT) || defined(ENABLE_DAI_SDK_SESSION)
/*******************************************************************************
 *
 *  Function Name : ExtractPrivateStreamComponentInfo
 *  Description   : Extracts stream content for the given stream type and
 *                  sub stream type.
 *
 *  Parameters    : service id - Service Id
 *                  xconnection - Xconnection
 *                  *stream_type - Pointer to the Stream Type
 *                  *sub_stream_type - Pointer to the sub stream type.
 *                  *stream_content - Pointer to the stream content
 *                  *es_pid - Pid of the elementary stream
 *  Changes       :
 *  Returns       : OK if pid is found. Else NOT_OK.
 *
 ******************************************************************************/
STATUS ExtractPrivateStreamComponentInfo(
                                USHORT           service_id,
                                XCONNECTION      xconnection,
                                UBYTE            *stream_type,
                                ULONG            *sub_stream_type,
                                DESCRIPTOR_TAGS  *stream_content,
                                USHORT           *es_pid)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status = NOT_OK;
    XC_PMT_TABLE_ACCESS pmt_access;
    UBYTE pmt_stream_type;
    USHORT pmt_stream_pid;
    USHORT bits_processed = 0;
    USHORT es_info_length;
    PMT_HEADER pmthead;
    DESCRIPTOR_HEAD desc;
    CUE_DESCRIPTOR_HEAD cue_desc;
    BOOLEAN registration_flag = FALSE;

    status = XCGetPmtContext(xconnection,&pmt_access);

    if (status == OK)
    {
        status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);

        if (status == OK)
        {
            status = NOT_OK;

            (void) ExtractPmtHeader(section, &bits_processed, &pmthead);
            if((*sub_stream_type == CUE_STREAM_TYPE_SPLICE) || (*sub_stream_type == CUE_STREAM_TYPE_RULES))
            {
                while((bits_processed < pmthead.end_of_program_info))
                {

                    ExtractDescriptorHeader(section, &bits_processed, &desc);
                    if(desc.tag == (UBYTE)DT_REGISTRATION)
                    {
                        registration_flag = TRUE;
                        break;
                    }
                    bits_processed = desc.end_of_descriptor;
                }
            }
            bits_processed = pmthead.end_of_program_info;

            while((bits_processed < pmthead.end_of_section) && (status != OK))
            {
                pmt_stream_type = RetrieveByteFromSection(section, &bits_processed);
                pmt_stream_pid = ProcessEsHeader(section, &bits_processed, &es_info_length);

                if( (*stream_type == STREAM_PRIVATE_DATA) && (*sub_stream_type == SAD_SUB_STREAM_TYPE) )
                {
                    while((bits_processed < es_info_length))
                    {
                        ExtractDescriptorHeader(section, &bits_processed, &desc);

                        if ((pmt_stream_type == STREAM_PRIVATE_DATA)
                                   && (desc.tag == (UBYTE)DT_METADATA_TAG))
                        {
                            *stream_type    = pmt_stream_type;
                            *stream_content = (DESCRIPTOR_TAGS)desc.tag;
                            *es_pid         = pmt_stream_pid;
                            status = OK;
                            break;
                        }
                        bits_processed = desc.end_of_descriptor;
                    }
                }
                else if((*stream_type == STREAM_SPLICE_INFO) && (registration_flag == TRUE))
                {


                    if(*sub_stream_type == CUE_STREAM_TYPE_RULES)
                    {
                        while((bits_processed < es_info_length))
                        {
                            ExtractCueDescriptorHeader(section, &bits_processed, &cue_desc);

                            if ((pmt_stream_type == (UBYTE)STREAM_SPLICE_INFO)
                                     && (cue_desc.tag == (UBYTE)DT_CUE_IDENTIFIER)
                                     && (cue_desc.cue_stream_type == (UBYTE)CUE_STREAM_TYPE_RULES))
                            {
                                *stream_type    = pmt_stream_type;
                                *stream_content = (DESCRIPTOR_TAGS)cue_desc.tag;
                                *es_pid         = pmt_stream_pid;
                                status = OK;
                                break;
                            }
                            bits_processed = cue_desc.end_of_descriptor;
                        }
                    }
                    else if(*sub_stream_type == CUE_STREAM_TYPE_SPLICE)
                    {
                        while((bits_processed < es_info_length))
                        {
                            ExtractCueDescriptorHeader(section, &bits_processed, &cue_desc);

                            if ((pmt_stream_type == (UBYTE)STREAM_SPLICE_INFO)
                                     && (cue_desc.tag == (UBYTE)DT_CUE_IDENTIFIER)
                                     && (cue_desc.cue_stream_type == (UBYTE)CUE_STREAM_TYPE_SPLICE))
                            {
                                *stream_type    = pmt_stream_type;
                                *stream_content = (DESCRIPTOR_TAGS)cue_desc.tag;
                                *es_pid         = pmt_stream_pid;
                                status = OK;
                                break;
                            }
                            bits_processed = cue_desc.end_of_descriptor;
                        }
                    }
                }
                bits_processed = (USHORT)es_info_length;
            }
            /* Free PMT access */
            (*(pmt_access.Unlock))(xconnection, &access);
        }
    }
    return(status);
}
#endif /* ENABLE_XADS_SUPPORT || ENABLE_DAI_SDK_SESSION */

/****************************************************************************
 *
 *  Function Name : APIGetAudioLangDescEx
 *
 ******************************************************************************/
/*!
 *  \brief        This function extracts the ISO 639 language code and the audio component
 *                type (MPEG-1, MPEG-2 or Dolby AC-3) and component tagfrom the PMT for a
 *                specified audio component of a specified service on a given xconnection.
 *
 *  \param[in]     xconnection       The xconnection associated with the
 *                                   specified service.
 *
 *  \param[in]     *service_ref      Pointer to the service reference (service,
 *                                   transport stream and original  network
 *                                   identifications) of the service containing
 *                                   the audio component.
 *
 *  \param[in]     start_index       The starting indx from where application wants
 *                                   language code, audio component type & the component
 *                                   tag.
 *
 *  \param[in,out] *total_num_audios The total number of audios for which data is required,
 *                                   starting from the lang_num indx.
 *
 *  \param[out]   *descriptor        Pointer to the language code ,audio
 *                                   component type and component tag for the
 *                                   audio component.
 *
 *  \return       STATUS             OK
 *                                   ERROR
 *
 ******************************************************************************/
STATUS APIGetAudioLangDescEx( XCONNECTION xconnection, SERVICE_REF *service_ref,
                              USHORT start_index, USHORT *total_num_audios, AUDIO_DESC_EX *descriptor )
{
    STATUS status  = ILLEGAL_PARAMETER;

    if( ( NULL != total_num_audios ) &&
        ( NULL != descriptor ) &&
        ( NULL != service_ref ) &&
        ( XCONNECTION_INVALID != xconnection ) )
    {
        AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetAudioLangDescEx",
                    "Entry:: xconnection:%d; serv_ref:[%d %d %d]; lang_num:%d; total_audios:%d",
                    xconnection, service_ref->service_id, service_ref->transport_stream_id,
                    service_ref->original_network_id, start_index, *total_num_audios ));

        status = SearchPmtForAudioDescriptor( service_ref,
                                              descriptor,
                                              xconnection,
                                              start_index,
                                              total_num_audios );

        if ( status != OK )
        {
            status = ERROR;
        }

        AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetAudioLangDescEx",
                    "Exit:: status:%d; num_audio_returned:%d", status, *total_num_audios ));
    }
    else
    {
        AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetAudioLangDescEx", "Some param is Invalid" ));
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : SearchPmtForCurrentAudioInfo
 *  Description   : This function will find the currently decoding audio type
 *                  and the corresponding indx in PMT based on the current pid.
 *
 *  Parameters    : current_es_pid
 *                  current_lang
 *                  xconnection
 *                  service_id
 *
 *  Changes       : audio_info
 *  Returns       :
 *
 ******************************************************************************/
STATUS SearchPmtForCurrentAudioInfo( XCONNECTION xconnection, USHORT current_es_pid,
                                     ISO639 current_lang,
                                     CURRENT_AUDIO_INFO *audio_info, USHORT service_id )
{
    STATUS status = ERROR;
    XC_PMT_TABLE_ACCESS pmt_access;
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    USHORT bits_processed = 0;
    PMT_HEADER pmthead;
    USHORT str_pid = 0;
    AUDIO_COMPONENT_TYPE ret_stream_type;
    ULONG lang[2];
    UBYTE num_audio_in_this_stream = 0;
    UBYTE indx = 0;
    UBYTE total_num_audios_in_pmt = 1; /* Assigned to 1 so that we can subtract easily later.
                                        * required since the indexing must start from zero. */

    AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SearchPmtForCurrentAudioInfo",
             "xconn:%d; current_es_pid:%d; current_lang:%c%c%c", xconnection, current_es_pid,
             current_lang.lang[0], current_lang.lang[1], current_lang.lang[2]));

    audio_info->index = INVALID_LANGUAGE_INDEX;
    audio_info->type  = NO_AUDIO; /* initialisations */

    status = XCGetPmtContext(xconnection,&pmt_access);

    if (status == OK)
    {   /* Lock PMT and get pointer */
        status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);

        if(status == OK)
        {
            (void) ExtractPmtHeader(section, &bits_processed, &pmthead);
            bits_processed = pmthead.end_of_program_info;

            while ( bits_processed < pmthead.end_of_section )
            {
                ret_stream_type = NO_AUDIO;
                num_audio_in_this_stream = 0;
                /* Above are initialisations for each stream we come across. */

                if ( CheckAndGetStreamInfo( section, &bits_processed, &str_pid,
                                             NULL, &ret_stream_type,
                                             &lang[0], &num_audio_in_this_stream) == TRUE )
                {
                    if ( str_pid == current_es_pid )
                    {
                        if ( num_audio_in_this_stream >= AUDIO_IN_ES_LOOP_EQUALS_2 )
                        { /* Dual Mono Audio case */
                            while ( indx < num_audio_in_this_stream )
                            {
                                if ( LanguageMatch( lang[indx % AUDIO_IN_ES_LOOP_EQUALS_2], &current_lang ) == TRUE )
                                {
                                    audio_info->index = ( ( total_num_audios_in_pmt - 1 ) + indx );
                                    audio_info->type = ret_stream_type;
                                    status = OK;
                                    break;
                                }
                                indx++;
                            }
                        }
                        else if ( num_audio_in_this_stream == AUDIO_IN_ES_LOOP_EQUALS_1 )
                        {
                            audio_info->index = ( total_num_audios_in_pmt - 1 );
                            audio_info->type = ret_stream_type;
                            status = OK;
                        }
                        break;
                    }

                    total_num_audios_in_pmt += num_audio_in_this_stream;
                }
            } /* end of while loop */

            (*(pmt_access.Unlock))(xconnection, &access);

        } /* end of if loop */
        else
        {
            AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SearchPmtForCurrentAudioInfo",
                        "Invalid Params: xconn:%d; serv:%d", xconnection, service_id ));
        }
    }
    else
    {
        AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SearchPmtForCurrentAudioInfo",
                    "Invalid Xconnection:%d", xconnection));
    }

    AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SearchPmtForCurrentAudioInfo",
                "Exit status:%d; audio_info.indx:%d; audio_info.type:%d",
                status, audio_info->index, audio_info->type ));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : CheckAndGetStreamInfo
 *  Description   : Consider only audio stream type/stream private data
 *                  Rest is out of scope here.
 *
 *  Parameters    : section
 *                  bits_processed
 *                  component_tag
 *                  ret_stream_type
 *                  lang
 *                  num_audio_in_this_stream
 *
 *  Changes       : bits_processed
 *                  component_tag
 *                  ret_stream_type
 *                  lang
 *                  num_audio_in_this_stream
 *  Returns       : TRUE if audio
 *                  FALE
 *
 ******************************************************************************/
static BOOLEAN CheckAndGetStreamInfo( UBYTE *section,
                                      USHORT *bits_processed,
                                      USHORT *pid,
                                      UBYTE *component_tag,
                                      AUDIO_COMPONENT_TYPE *ret_stream_type,
                                      ULONG *lang,
                                      UBYTE *num_audio_in_this_stream)
{
    USHORT end_of_es_info;
    DESCRIPTOR_HEAD desc;
    UBYTE stream_type = 0;
    BOOLEAN audio_stream = FALSE;

    stream_type = RetrieveByteFromSection(section, bits_processed);

    if ( pid != NULL )
    {
        *pid = ProcessEsHeader(section, bits_processed, &end_of_es_info);;
    }
    else
    {
        (void)ProcessEsHeader(section, bits_processed, &end_of_es_info);
    }

    switch ( stream_type )
    {
        case MPEG_1_AUDIO:
        case MPEG_2_AUDIO:
        case MPEG_4_AUDIO:
        case MPEG_4_AAC_AUDIO:
        case MPEG_2_AAC_AUDIO:
        case STREAM_ATSC_AC3:
            *ret_stream_type = (AUDIO_COMPONENT_TYPE)MapStreamValueToAudioType(stream_type);
            audio_stream = TRUE;
        /* WARNING: No break here is intentional, please do not change. */
        case STREAM_PRIVATE_DATA:
        case STREAM_ATSC_AC3_PLUS:
            while ( *bits_processed < end_of_es_info )
            {
                ExtractDescriptorHeader(section, bits_processed, &desc);

                if  (desc.tag == (UBYTE) DT_AC3_DVB_AUDIO_STREAM)
                {
                    *ret_stream_type = AC3_AUDIO;
                    audio_stream = TRUE;

                }
                else if (desc.tag == (UBYTE) DT_AC3_PLUS_DVB_AUDIO_STREAM)
                {
                    *ret_stream_type = AC3_PLUS_AUDIO;
                    audio_stream = TRUE;
                }

                if (desc.tag == (UBYTE) DT_ISO_639_LANGUAGE)
                {
                   while (*bits_processed < desc.end_of_descriptor)
                   {
                       /* the below logic of ( *num_audio_in_this_stream % 2 ) is
                        * just a safety measure. We will not get more than 2
                        * lang descriptors for one stream(worst case is dual mono audio).
                        * If we get it in some strange case, handle it graciously.
                        */

                       /*** CQ777860 ***/
                       /* Only first language code in case of AC3 and atmost two language
                        * codes for stereo will be considered, if more than one language
                        * code exists for audio pid in PMT Elementary Stream loop.
                        */

                       if((((stream_type == (UBYTE)STREAM_PRIVATE_DATA)||(stream_type == (UBYTE)STREAM_ATSC_AC3)||(stream_type == (UBYTE)STREAM_ATSC_AC3_PLUS))
                           &&(*num_audio_in_this_stream == (UBYTE)AUDIO_IN_ES_LOOP_EQUALS_1))
                          ||(*num_audio_in_this_stream == (UBYTE)AUDIO_IN_ES_LOOP_EQUALS_2))
                       {
                           break;
                       }

                       lang[ ( *num_audio_in_this_stream % AUDIO_IN_ES_LOOP_EQUALS_2 ) ] = RetrieveThreeBytesFromSection(section, bits_processed);
                       /*CQ 1120227*/
                       BinaryToLower(&(lang[(*num_audio_in_this_stream % AUDIO_IN_ES_LOOP_EQUALS_2)]));
                       (void)RetrieveByteFromSection(section,bits_processed);
                       (*num_audio_in_this_stream)++;
                   }
                }

                if ( desc.tag == (UBYTE) DT_STREAM_IDENTIFIER )
                {
                    if ( component_tag != NULL )
                    {
                        *component_tag = RetrieveByteFromSection(section, bits_processed);
                    }
                    else
                    {
                        (void)RetrieveByteFromSection(section, bits_processed);
                    }
                }

                *bits_processed = desc.end_of_descriptor;
            } /* end of while( bits_processed < end_of_es_info ) */
            break;

        default:
            break;
    }

    *bits_processed = end_of_es_info;

    if ( ( *num_audio_in_this_stream == 0 ) &&
         ( *ret_stream_type != NO_AUDIO ) )
    {
        /* this means we have not found the language descriptor but we have
         * the audio component. In that case, language is set to
         * default = NULL.
         */
        *num_audio_in_this_stream = AUDIO_IN_ES_LOOP_EQUALS_1;
    }

    return ( audio_stream );
}

/*******************************************************************************
 *
 *  Function Name : CalculateStartAndEndIndex
 *  Description   : Given the data, we need to find the starting indx & also
 *                  the ending indx, between which the data will be copied to
 *                  the application buffer, ( by the caller )
 *  Parameters    : num_audio_in_this_stream
 *                  total_audio_in_pmt
 *                  indx
 *                  first_reqd_index_found
 *                  num_audios
 *                  total_requested_audio
 *                  start_index
 *
 *  Changes       : num_audio_in_this_stream
 *                  total_audio_in_pmt
 *                  indx
 *                  first_reqd_index_found
 *                  num_audios
 *  Returns       :
 *
 ******************************************************************************/
static void CalculateStartAndEndIndex( UBYTE *num_audio_in_this_stream,
                                       UBYTE *total_audio_in_pmt,
                                       UBYTE *indx, BOOLEAN *first_reqd_index_found,
                                       UBYTE start_index, USHORT total_requested_audio,
                                       USHORT *num_audios)
{
    if ( ( ( *num_audio_in_this_stream == AUDIO_IN_ES_LOOP_EQUALS_1 ) &&
           ( ( *total_audio_in_pmt + *num_audio_in_this_stream ) == ( start_index + 1 ) ) ) ||
         ( ( *num_audio_in_this_stream == AUDIO_IN_ES_LOOP_EQUALS_2 ) &&
           ( ( *total_audio_in_pmt + *num_audio_in_this_stream - 1 ) == ( start_index + 1 ) ) ) )
    {
        *indx = 0;
        *first_reqd_index_found = TRUE;
    }
    else if ( ( *num_audio_in_this_stream == AUDIO_IN_ES_LOOP_EQUALS_2 ) &&
              ( ( *total_audio_in_pmt + *num_audio_in_this_stream ) == ( start_index + 1 ) ) )
    {
        *indx = 1;
        *first_reqd_index_found = TRUE;
    }

    /*
     * Below code is to calculate the upper limit of copy.
     * In normal scenarios, this is not executed. Consider
     * an example:
     * 1. 5 audio components.
     * 2. Index 0,1 are stereo => 2. Index 2 & 3 are dual mono.
     * Now, if app has asked for 2 audio descriptors starting
     * from indx 2 then we are supposed to give only indx 1
     * and 2. But we find both 2 & 3 indices in a single flow
     * in the above switch case.
     * In such a case, the below if case will help us.
     */

    *total_audio_in_pmt += *num_audio_in_this_stream;

    if ( ( *num_audios + *num_audio_in_this_stream - *indx ) > total_requested_audio )
    {
        *num_audio_in_this_stream -= ( *indx + 1 );
    }
}

/*******************************************************************************
 *
 *  Function Name : ParsePMTForAudioComponents
 *
 *  Description   : This function takes the PMT section & finds all the audio
 *                  components present, pid, type & language for each one.
 *                  All the available data is extracted & filled in the array
 *
 *  Parameters    : [IN]section_data            : Pointer to the PMT section data.
 *                                                Locking the section is caller's
 *                                                responsibility.
 *                  [OUT]audio_info_in_pmt      : Pointer to the array of structures,
 *                                                to be filled with data.
 *                  [OUT]total_num_audio_in_pmt : to be filled with the number of audio
 *                                                found in the given PMT.
 *                  [IN]max_num_audios          : this is the size of "audio_info_in_pmt"
 *
 *  Changes       : audio_info_in_pmt      : Will be filled with the audio data found
 *                                           Each index in the array will be filled
 *                                           with each audio found.
 *                  total_num_audio_in_pmt : Actual number of audio found will be
 *                                           returned in this.
 *  Returns       : None.
 *
 ******************************************************************************/
void ParsePMTForAudioComponents( UBYTE *section_data, AUDIO_COMPONENT_IN_PMT *audio_info_in_pmt,
                                 UBYTE* total_num_audio_in_pmt, UBYTE max_num_audios )
{
    /* variables to handle the section & various headers */
    USHORT bits_processed = 0;
    PMT_HEADER pmt_head = { 0, 0, 0, 0 };
    USHORT es_info_length = 0;
    DESCRIPTOR_HEAD desc = { 0, 0, 0 };
    /* variables to handle language in different formats */
    ULONG lang;
    ISO639 language[NUM_OF_LANGUAGE_IN_SINGLE_AUDIO] = {{{0,0,0}},{{0,0,0}},{{0,0,0}},{{0,0,0}},{{0,0,0}}};
    /* variables to handle actual audio info before filling to the array */
    UBYTE stream_type;
    AUDIO_COMPONENT_TYPE audio_type = NO_AUDIO;
    USHORT es_pid = NOT_PRESENT;
    UBYTE audio_routing = 0xFF;
    UBYTE num_audio_in_this_es = 0;
    UBYTE count = 0, component_tag = 0xFF;

    (void)ExtractPmtHeader(section_data,&bits_processed,&pmt_head);

    bits_processed = pmt_head.end_of_program_info;

    while ( ( bits_processed < pmt_head.end_of_section ) &&
            ( *total_num_audio_in_pmt < max_num_audios ) )
    {
        /*
         * Initialise all the variables at the start of the loop
         * so that junk/previous loop values are not used
         * unintentionally.
         */
        audio_routing        = 0xFF;
        es_pid               = NOT_PRESENT;
        lang                 = 0x00;
        audio_type           = NO_AUDIO;
        num_audio_in_this_es = 0;
        count                = 0;
        component_tag        = 0xFF;

        /*
         * Retrieve stream type & pid. If the type is audio, pid value is utilised,
         * else it will used to bits_processed at the end of while loop.
         */
        stream_type = RetrieveByteFromSection(section_data, &bits_processed);
        es_pid = ProcessEsHeader(section_data, &bits_processed, &es_info_length);

        switch ( stream_type )
        {
            case MPEG_1_AUDIO:
            case MPEG_2_AUDIO:
            case MPEG_4_AUDIO:
            case MPEG_4_AAC_AUDIO:
            case MPEG_2_AAC_AUDIO:
            case STREAM_ATSC_AC3:
                audio_type = (AUDIO_COMPONENT_TYPE)MapStreamValueToAudioType(stream_type);
                /* WARNING: No break here is intentional, please do not change. */

            case STREAM_PRIVATE_DATA:
            case STREAM_ATSC_AC3_PLUS:
                /* Parse All Descriptors in this component */
                while ( bits_processed < es_info_length )
                {
                    ExtractDescriptorHeader(section_data, &bits_processed, &desc);

                    switch ( desc.tag )
                    {
                        case DT_ISO_639_LANGUAGE:
                            while ( ( bits_processed < desc.end_of_descriptor ) &&
                                    ( num_audio_in_this_es < NUM_OF_LANGUAGE_IN_SINGLE_AUDIO ) )
                            {
                                lang = RetrieveThreeBytesFromSection(section_data, &bits_processed);
                                BinaryToIso639(lang, &(language[num_audio_in_this_es]));
                                /*CQ 1120227*/
                                Iso639ToLower(&(language[num_audio_in_this_es]));
                                num_audio_in_this_es++;
                                (void)RetrieveByteFromSection(section_data, &bits_processed );
                            }
                            break;

                        case DT_AC3_PLUS_DVB_AUDIO_STREAM:
                            audio_type = AC3_PLUS_AUDIO;
                            break;

                        case DT_AC3_DVB_AUDIO_STREAM:
                            audio_type = AC3_AUDIO;
                            break;

                        case DT_STREAM_IDENTIFIER:
                            component_tag = RetrieveByteFromSection(section_data, &bits_processed );
                            break;
                        default:
                            break;
                    }

                    bits_processed = desc.end_of_descriptor;
                }
                break;

            default:
                break;
        } /* End of switch */

        bits_processed = es_info_length;

        /* No language desc found case must be handled too! */
        if ( ( audio_type != NO_AUDIO ) &&
             ( num_audio_in_this_es == 0 ) )
        {
            language[0].lang[0]  = language[0].lang[1] = language[0].lang[2] = 0x00;
            num_audio_in_this_es = AUDIO_IN_ES_LOOP_EQUALS_1;
        }

        /* This below line is only to keep the further code simpler.
           The routing logic in Core is as follows:
         * 1. Stereo:    Only one audio will be available in a pid,
                         hence num_audio_in_this_es will be 1.
                         In this case, the routing should be 0xFF.
         *
         * 2. Dual Mono: This is when you have 2 audio in the same pid, so
                         num_audio_in_this_es will be equal to 2.
                         Routing is set as 0 for the first audio => left routing.
                         Routing is set as 1 for the second audio => right routing.
         *
         * 3. The 1 line code below handles all this within the "while" loop
              that follows.
         */
        audio_routing = ( ( num_audio_in_this_es == AUDIO_IN_ES_LOOP_EQUALS_1 ) ? 0xFE : 0xFF );

        while ( ( *total_num_audio_in_pmt < max_num_audios ) &&
                ( count < num_audio_in_this_es ) )
        {
            audio_routing++;
            SET_AUDIO_COMPONENT_INFO( audio_info_in_pmt, *total_num_audio_in_pmt, language[count],
                                      audio_routing, audio_type, es_pid, component_tag );
            (*total_num_audio_in_pmt)++;
            count++;
        }
    } /* End of Section */
}


/*******************************************************************************
 *
 *  Function Name : ConvertStreamSubTypeToAppSubType
 *  Description   : This function converts the value of subtitle type specified
 *                  in dvb spec to values defined inside core.
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static SUB_TYPE ConvertStreamSubTypeToAppSubType(UBYTE stream_sub_type)
{
    SUB_TYPE app_sub_type = SUBTITLE_TYPE_NONE;

    switch (stream_sub_type)
    {
        case TTXT_SUBTITLE_TYPE_NOR:
        case DVB_SUBTITLE_TYPE_NOR:
        case DVB_SUBTITLE_TYPE_NOR_4_3:
        case DVB_SUBTITLE_TYPE_NOR_16_9:
        case DVB_SUBTITLE_TYPE_NOR_2_21_1:
        case DVB_SUBTITLE_TYPE_NOR_HD:
        case TTML_SUBTITLE_NORMAL_1:
        case TTML_SUBTITLE_NORMAL_2:
        case TTML_SUBTITLE_NORMAL_3:
        {
            app_sub_type = SUBTITLE_TYPE_NORMAL;
        }
        break;
        case TTXT_SUBTITLE_TYPE_HOH:
        case DVB_SUBTITLE_TYPE_HOH:
        case DVB_SUBTITLE_TYPE_HOH_4_3:
        case DVB_SUBTITLE_TYPE_HOH_16_9:
        case DVB_SUBTITLE_TYPE_HOH_2_21_1:
        case DVB_SUBTITLE_TYPE_HOH_HD:
        case TTML_SUBTITLE_HOH_1:
        case TTML_SUBTITLE_HOH_2:
        case TTML_SUBTITLE_HOH_3:
        {
            app_sub_type = SUBTITLE_TYPE_HARD_OF_HEARING;
        }
        break;
        default:
        break;
    }

    return (app_sub_type);
}

/*******************************************************************************
 *
 *  Function Name : MapStreamTypeToVideoType
 *
 *  Description   : Convert the stream value from dvb standard to enumeration.
 *
 *  Parameters    : [IN] type  : stream type obtained from PMT.
 *
 *  Changes       : None
 *  Returns       : Corresponding enumeration value
 *
 ******************************************************************************/
static VIDEO_TYPE MapStreamTypeToVideoType( UBYTE type )
{
    VIDEO_TYPE ret_type = VIDEO_TYPE_NONE;

    switch (type)
    {
        case MPEG_1_VIDEO:
            ret_type = VIDEO_TYPE_MPEG_1;
            break;

        case MPEG_2_VIDEO:
            ret_type = VIDEO_TYPE_MPEG_2;
            break;

        case MPEG_4_VIDEO:
            ret_type = VIDEO_TYPE_MPEG_4;
            break;


        case MPEG_4_PART2_VIDEO:
            ret_type = VIDEO_TYPE_MPEG_4_PART_2;
            break;

       case HEVC_VIDEO:
            ret_type = VIDEO_TYPE_HEVC;
            break;
    }

    return (ret_type);
}

/*******************************************************************************
 *
 *  Function Name : ParsePMTForVideoComponents
 *
 *  Description   : This function takes the PMT section & finds all the video
 *                  components present, pid & type for each one.
 *                  All the available data is extracted & filled in the array
 *
 *  Parameters    : [IN]section_data   : Pointer to the PMT section data.
 *                                       Locking the section is caller's
 *                                       responsibility.
 *                  [OUT]video_info    : Pointer to the array of structures,
 *                                       to be filled with data.
 *                  [OUT]num_video     : to be filled with the number of video
 *                                       found in the given PMT.
 *                  [IN]max_num_video  : this is the size of "video_info"
 *
 *  Changes       : video_info         : Will be filled with the video data found
 *                                       Each index in the array will be filled
 *                                       with each video found.
 *                  num_video          : Actual number of video found will be
 *                                       returned in this.
 *  Returns       : None.
 *
 ******************************************************************************/
void ParsePMTForVideoComponents( UBYTE *section_data, VIDEO_COMPONENT_IN_PMT *video_info,
                                 UBYTE *num_video, UBYTE max_num_video )
{
    PMT_HEADER pmt_head    = { 0, 0, 0, 0 };
    DESCRIPTOR_HEAD desc   = { 0, 0, 0 };
    BOOLEAN is_video_pid   = FALSE;
    USHORT bits_processed  = 0;
    USHORT es_pid          = NOT_PRESENT;
    USHORT es_info_length  = 0;
    UBYTE component_tag    = 0xFF;
    UBYTE stream_type      = 0X00;
    VIDEO_TYPE type        = VIDEO_TYPE_NONE;

    (void)ExtractPmtHeader(section_data,&bits_processed,&pmt_head);

    bits_processed = pmt_head.end_of_program_info;

    while ( ( bits_processed < pmt_head.end_of_section ) &&
            ( *num_video < max_num_video ) )
    {
        /*
         * Initialise all the variables at the start of the loop
         * so that junk/previous loop values are not used
         * unintentionally.
         */
        es_pid        = NOT_PRESENT;
        component_tag = 0xFF;
        is_video_pid  = FALSE;

        /*
         * Retrieve stream type & pid. If the type is video, pid value is utilised,
         * else it will used to bits_processed at the end of while loop.
         */
        stream_type = RetrieveByteFromSection(section_data, &bits_processed);
        es_pid = ProcessEsHeader(section_data, &bits_processed, &es_info_length);

        switch ( stream_type )
        {
            case MPEG_1_VIDEO:
            case MPEG_2_VIDEO:
            case MPEG_4_VIDEO:
            case MPEG_4_PART2_VIDEO:
            case HEVC_VIDEO:
            {
                is_video_pid = TRUE;
                
                type = MapStreamTypeToVideoType(stream_type);
                
                while ( bits_processed < es_info_length )
                {
                    ExtractDescriptorHeader(section_data, &bits_processed, &desc);

                    if ( desc.tag == (UBYTE)DT_STREAM_IDENTIFIER)
                    {
                        component_tag = RetrieveByteFromSection(section_data, &bits_processed );
                    }

                    bits_processed = desc.end_of_descriptor;
                }
            }
            break;

            default:
                break;
        }

        bits_processed = es_info_length;

        if ( is_video_pid == TRUE )
        {
            video_info[*num_video].pid           = es_pid;
            video_info[*num_video].type          = type;
            video_info[*num_video].component_tag = component_tag;
            (*num_video)++;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : ParsePMTForESComponents
 *
 *  Description   : This function takes the PMT section & finds all 'other es' 
 *                  category components present, pid & type for each one.
 *                  All the available data is extracted & filled in the array
 *
 *  Parameters    : [IN] section_data       : Pointer to the PMT section data.
 *                                            Locking the section is caller's
 *                                            responsibility.
 *                  [OUT] component_info    : Pointer to the array of structures,
 *                                            to be filled with data.
 *                  [OUT] num_components    : to be filled with the number of es
 *                                            found in the given PMT.
 *                  [IN] max_num_components : this is the size of "component_info"
 *                  [IN] reference_pid_list : List of audio/video; to ignore them as 'other es'
 *                  [IN] num_aud_vid_pids   : toal number of audio/video pids
 *
 *  Changes       : component_info          : Will be filled with the es data found
 *                                            Each index in the array will be filled
 *                                            with each es module found.
 *                  num_components          : Actual number of es modules found will be
 *                                            returned in this.
 *  Returns       : None.
 *
 ******************************************************************************/
void ParsePMTForESComponents( UBYTE *section_data, MODULE_ES_INFO *component_info,
                              UBYTE *num_components, UBYTE max_num_components)
{
    PMT_HEADER pmt_head    = { 0, 0, 0, 0 };
    DESCRIPTOR_HEAD desc   = { 0, 0, 0 };
    USHORT bits_processed  = 0;
    USHORT es_pid          = NOT_PRESENT;
    USHORT es_info_length  = 0;
    UBYTE component_tag    = 0xFF;
    UBYTE stream_type      = 0X00;
    BOOLEAN is_audio_video_pid = FALSE;

    (void)ExtractPmtHeader(section_data,&bits_processed,&pmt_head);

    bits_processed = pmt_head.end_of_program_info;

    while ( ( bits_processed < pmt_head.end_of_section ) &&
            ( *num_components < max_num_components ) )
    {
        /*
         * Initialise all the variables at the start of the loop
         * so that junk/previous loop values are not used
         * unintentionally.
         */
        component_tag = 0xFF;
        is_audio_video_pid = FALSE;

        stream_type = RetrieveByteFromSection(section_data, &bits_processed);
        es_pid = ProcessEsHeader(section_data, &bits_processed, &es_info_length);

        switch ( stream_type )
        {
            case MPEG_1_VIDEO:
            case MPEG_2_VIDEO:
            case MPEG_4_VIDEO:
            case MPEG_4_PART2_VIDEO:
            case MPEG_1_AUDIO:
            case MPEG_2_AUDIO:
            case MPEG_4_AUDIO:
            case MPEG_4_AAC_AUDIO:
            case MPEG_2_AAC_AUDIO:
            case STREAM_ATSC_AC3:
            case HEVC_VIDEO:
                is_audio_video_pid = TRUE;
                 break;

            case STREAM_PRIVATE_DATA:
            case STREAM_ATSC_AC3_PLUS:
                while ( bits_processed < es_info_length )
                {
                    ExtractDescriptorHeader(section_data, &bits_processed, &desc);

                    if ( desc.tag == (UBYTE)DT_STREAM_IDENTIFIER)
                    {
                        component_tag = RetrieveByteFromSection(section_data, &bits_processed );
                    }

                    else if ( ( desc.tag == (UBYTE)DT_AC3_DVB_AUDIO_STREAM ) || 
                              ( desc.tag == (UBYTE)DT_AC3_PLUS_DVB_AUDIO_STREAM ) )
                    {
                        is_audio_video_pid = TRUE;
                    }

                    bits_processed = desc.end_of_descriptor;
                }
                break;

            default:
                break;

        }
        
        if ( is_audio_video_pid == FALSE )
        {
            component_info[*num_components].es_pid              = es_pid;
            component_info[*num_components].module_type.es_type = stream_type;
            component_info[*num_components].component_tag       = component_tag;
            (*num_components)++;
        }
        
        bits_processed = es_info_length;
    }
}

