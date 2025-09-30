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
*  Task/Module Name    :  Quickset
*  File Name           :  qs_thread.h
*  Author              :  Uvaraja Pandian
*
*  Description         :  The thread functionality related function
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef QS_THREAD_H_
#define QS_THREAD_H_

#ifdef __cplusplus
extern "C"{
#endif

/* Internal Defines */
#define QS_INTERNAL_THREAD_PRIORITY (238)
#define QS_SERVICE_ADAPTOR_THREAD_PRIORITY (220)
#define QS_STACK_SIZE (8 * 1024)
#define QS_Q_SIZE (150)

/*****************************************************************************
* Function Name :   QS_ServiceAdaptor
* Description   :   API to init the dbus thread.
* Parameters    :   Nothing
* Changes       :
* Returns       :   Nothing
*****************************************************************************/
void QS_ServiceAdaptor();

/*****************************************************************************
* Function Name :   QSTHREAD_GetOSQ
* Description   :   API to get the OS queue
* Parameters    :   Nothing
* Changes       :
* Returns       :   Nothing
*****************************************************************************/
OS_EVENT * QSTHREAD_GetOSQ();

/*****************************************************************************
* Function Name :   QSServiceAdaptor_Init
* Description   :   API to init the dbus adaptor for quickset service.
* Parameters    :   Nothing
* Changes       :
* Returns       :   Nothing
*****************************************************************************/
void QSServiceAdaptor_Init(void);

/*****************************************************************************
* Function Name :   QSServiceAdaptor_NotifyCbk
* Description   :   API to notify the callback from quickset component to the dbus.
* Parameters    :   QS_SESSION_HANDLE session_handle - session handle
*                   QS_SIGNAL_TYPE signal_type - Type of signal
*                   QS_SIGNAL_PAYLOAD *payload - Payload
* Changes       :
* Returns       :   Nothing
*****************************************************************************/
void QSServiceAdaptor_NotifyCbk(_in_ QS_SESSION_HANDLE session_handle, _in_ QS_SIGNAL_TYPE signal_type, _in_ QS_SIGNAL_PAYLOAD *payload);

/*****************************************************************************
* Function Name :   QS_SendSelfPostEventAsync
* Description   :   API to selft post to Qucikset internal thread.
* Parameters    :   QS_UINT32 event - self post to the event
*                   void *payload - pointer to payload
*                   QS_UINT32 *payload_Size - size of the payload
* Changes       :
* Returns       :   QS_API_STATUS_INVALID_PARAMETER - If param error
*                   QS_API_STATUS_FAILED - If any OS error
*                   QS_API_STATUS_SUCCESS - If all OK
*****************************************************************************/
QS_API_STATUS QS_SendSelfPostEventAsync(QS_UINT32 event, void *payload, QS_UINT32 payload_Size);

#ifdef __cplusplus
}
#endif

#endif /* !QS_THREAD_H_ */

