/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  RFRemoteApp
*  Task/Module Name    :  quickset
*  File Name           :  qs.h
*  Author              :  Uvaraja Pandian
*
*  Description         :
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef __QS_NOTIFY_H__
#define __QS_NOTIFY_H__

#ifdef __cplusplus
extern "C"{
#endif
/*prototypes*/
/*****************************************************************************
* Function Name :   QNOTIFY_Signal
* Description   :   API to start the quickset library.
* Parameters    :   QS_STRING db_path - Path of the database.
*                   QS_SESSION_MODE session_mode - Mode of the session
*                   QS_LOCALE_INFO qs_region - Region for which the db is created
*                   QS_UINT32 *ext_status - OUT UEI status, if API_STATUS is QS_API_STATUS_INTERNAL_FAILURE
* Changes       :
* Returns       :   QS_API_STATUS_SUCCESS - Success
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_FAILED - Other failures
*****************************************************************************/
QS_API_STATUS QNOTIFY_Signal(QS_SESSION_HANDLE session_handle, QS_SIGNAL_TYPE type, QS_SIGNAL_PAYLOAD *payload);

#ifdef __cplusplus
}
#endif

#endif /* __QS_NOTIFY_H__ */


