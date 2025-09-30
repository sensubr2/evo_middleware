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
*  File Name            : pvrxctlg.h
*  Author               :
*  Originated           :
*
*  Description          :
*
******************************************************************************/
#ifndef _PVRXSIGNUP_H_
#define _PVRXSIGNUP_H_

SYSTEM_STATUS PVRXSIGNUP_OpenXSignup(void);
SYSTEM_STATUS PVRXSIGNUP_CloseXSignup(void);
void PVRXSIGNUP_SetDPSyncInProgress(BOOLEAN sync_in_progress);

SYSTEM_STATUS PVRXSIGNUP_RemoveInvalidSignupEntries(void);
SYSTEM_STATUS PVRXSIGNUP_DeleteInvalidDPSignupEntries(_out_ ULONG *singup_ids_to_compare
                                                   ,_out_ ULONG *valid_signup_id_count);
SYSTEM_STATUS PVRXSIGNUP_DeleteInvalidXSignupEntries(_in_ ULONG *signup_ids
                                                    ,_in_ ULONG signup_id_count);
SYSTEM_STATUS PVRXSIGNUP_SynchronizeSignupWithXSignup(void);
SYSTEM_STATUS PVRXSIGNUP_SyncSignupPropsWithXSignupProps(_in_ ULONG signup_id
                                                        , _in_ DBP_CONTENT_ELEMENT *res_data);
BOOLEAN PVRXSIGNUP_IsEntryExistInXSignup(_in_ ULONG signup_id);
SYSTEM_STATUS PVRXSIGNUP_UpdateXSignupProperty(_in_ DBP_CONTENT_ELEMENT *filter_content
                                                ,_in_ DBP_CONTENT_ELEMENT *update_content);
SYSTEM_STATUS PVRXSIGNUP_ImportPrograms(void);

#endif /* _PVRXSIGNUP_H_ */

