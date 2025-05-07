/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CORE 1.5
*  Task/Module Name    : SERVICE MONITOR 
*  File Name           : svmsub.h
*  Author              : John Wood 
*  Originated          : 19/11/96 16:49:58
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   MARKARIK  $$Date:   Sep 12 2001 12:17:46  $
*
******************************************************************************/

#ifndef SVMSUB_HEADER
#define SVMSUB_HEADER

#include "hdishim_common.h"

#define CMP_INVALID_SUBTITLE        (UBYTE)0xFF
#define CMP_TTXT_SUBTITLE           (UBYTE)0
#define CMP_DVB_SUBTITLE            (UBYTE)1
#define CMP_SCTE_SUBTITLE           (UBYTE)2
#define CMP_CLOSED_CAPTION_708      (UBYTE)3
#define CMP_CLOSED_CAPTION_608      (UBYTE)4
#define CMP_TTML_SUBTITLE           (UBYTE)5
#define MAX_PREF_LANG               (6)
#define MAX_SUBTITLE_ELEM           (20)
#define MAX_CLOSED_CAPTION_ELEM           (16)

#define CC608_SERVICE_ID_1 (1)
#define CC608_SERVICE_ID_2 (2)
#define CC608_SERVICE_ID_3 (3)
#define CC608_SERVICE_ID_4 (4)

#ifdef BUILD_SUB_PREF_LANG_TABLE
typedef struct
{
  PMT_SUBTITLE_DATA sub_pmt_data[MAX_PREF_LANG][MAX_SUBTITLE_ELEM];
  UBYTE  lang_count[MAX_PREF_LANG];
} PMT_SUB_LANG_DATA;
#endif

void InitSVMSubtitleModule(void);
MODULE *GetSVMSubtitleModule (UBYTE module_indx);
#ifdef ENABLE_SUBT_SUPPORT
STATUS ActionActivateSubtitles(void *payload);
STATUS ActionDeactivateSubtitles(void *payload);
STATUS ActionSetSubCCUserPref(void *payload);
STATUS ActionSubtitlesLang(void *payload);
STATUS ActionSubtitlesPrefType(void *payload);
#ifdef ENABLE_TTML_SUBTITLES
STATUS ActionClearTTMLDevice(void *payload);
STATUS ActionGetTtmlSegTimeline(ClockValue pts ,ClockValue *seg_start_time);
#endif
#endif /* ENABLE_SUBT_SUPPORT */
/***********************************************************************************
 *
 *  Function Name : GetPreferedSubtitlePid
 *
 *  Description   : Get Subtitle ES PID from PMT section
 *  Parameters    : IN xcon        : xconnection
 *                  IN section   :   PMT section
 *                  OUT subtitle_pid     : Subtitle PID returned.
 *
 *
 ************************************************************************************/
void GetPreferedSubtitlePid(XCONNECTION xconnection, UBYTE *section, USHORT *subtitle_pid);

#endif


