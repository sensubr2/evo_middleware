/*****************************************************************************
*  Copyright (c) 2010  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :
*  Task/Module Name     :
*  File Name            : pvrquery.h
*  Author               :
*  Originated           :
*
*  Description          :
*
******************************************************************************/
#ifndef __INC_SIGNUP_UTIL_H__
#define __INC_SIGNUP_UTIL_H__

void SignupInit(void);
XSTATUS SignupAddProgram(_in_ XULONG id);
ULONG SignupGetID(void);
USHORT SignupFormatContentQuery(
                    _in_ ULONG signup_id,
                    _in_ DBP_SIGNUP_CONTENT_ELEMENT *update_content_element,
                    _in_ UBYTE *sql_query,
                    _in_ FORMAT_CONTENT_TYPE type);

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
SYSTEM_STATUS DBP_AddSeriesTranscodeProgram(
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ E_XSIGNUP_ADD_ACTION action,
                                _in_out_ ULONG *trans_prog_id);
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

#endif /* __INC_SIGNUP_UTIL_H__ */

