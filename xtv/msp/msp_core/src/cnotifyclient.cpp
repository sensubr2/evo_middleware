/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :   PDL
*  Task/Module Name     :   Media Session Provider (MSP)
*  File Name            :   cnotifyclient.cpp
*  Author               :   R.Vijay
*  Originated           :   14/05/2007
*
*  Description          :   Implementation of class CNotifyClient.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007     1.00        vijayr          Initial version
*
******************************************************************************/

#include "cnotifyclient.hpp"
#include "cmediasession.hpp"


CNotifyClient::CNotifyClient (MSP_CLIENT_ID clientId,
                              List sessTypeList,
                              List sessHandleList,
                              MSP_NOTIFY_FUNC notifyFunc)
            : m_sessTypeList(sessTypeList), m_sessHandleList (sessHandleList)
{
    m_clientId = clientId;
    m_notifyFunc = notifyFunc;
}


CNotifyClient::~CNotifyClient ()
{
}

MSP_CLIENT_ID CNotifyClient::GetClientId ()
{
    return m_clientId;
}

MSP_STATUS CNotifyClient::Notify (MSP_NOTIFY_PAYLOAD *pNotifyInfo)
{
    MSP_CLIENT_ID clientId;
    BOOL bContinue = TRUE;
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_HANDLE sessHandle, notifySessionHandle;
    MEDIA_SESSION_TYPE sessType, notifySessionType;
    CMediaSession *pSession;

    do {

        notifySessionHandle = pNotifyInfo->identifier;
        pSession = (CMediaSession *) notifySessionHandle;

        // Check Id only in case of session notifications.
        // And client id is not set to MSP_CLIENT_ID_ALL (or) MSP_CLIENT_ID_ALL_PLANNER
        // CR-1920441
        if ((notifySessionHandle != INVALID_HANDLE_VALUE) &&
            (m_clientId != MSP_CLIENT_ID_ALL) && (m_clientId != MSP_CLIENT_ID_ALL_PLANNER)) {

            stat = pSession->GetProperty (E_SESSION_PROP_CLIENT_ID, &clientId);

            if ((stat != MSP_STATUS_OK) || (clientId != m_clientId))
                break;
        }

        // Need not check session types / handles for MSP notifications.

        if (notifySessionHandle != INVALID_HANDLE_VALUE) {

            pSession->GetProperty (E_SESSION_PROP_TYPE, (void *) &notifySessionType);

            if (m_sessTypeList.Count () > 0) {

                bContinue = FALSE;

#ifdef ENABLE_LP64_SUPPORT
                for (sessType = (MEDIA_SESSION_TYPE) ((uintptr_t) m_sessTypeList.GetFirst ()); sessType;
                     sessType = (MEDIA_SESSION_TYPE) ((uintptr_t) m_sessTypeList.GetNext ())) {


#else
                for (sessType = (MEDIA_SESSION_TYPE) ((int) m_sessTypeList.GetFirst ()); sessType;
                     sessType = (MEDIA_SESSION_TYPE) ((int) m_sessTypeList.GetNext ())) {
#endif
                    if (sessType == notifySessionType) {

                        bContinue = TRUE;
                        break;
                    }
                }
            }
        }

        if (!bContinue) {

            break;
        }

        if (notifySessionHandle != INVALID_HANDLE_VALUE) {

            if (m_sessHandleList.Count () > 0) {

                bContinue = FALSE;

                for (sessHandle = (MEDIA_SESSION_HANDLE) m_sessHandleList.GetFirst (); sessHandle;
                     sessHandle = (MEDIA_SESSION_HANDLE) m_sessHandleList.GetNext ()) {

                    if (sessHandle == notifySessionHandle) {

                        bContinue = TRUE;
                        break;
                    }
                }
            }
        }

        if (!bContinue) {

            break;
        }

        (m_notifyFunc) (pNotifyInfo);


    } while (FALSE);

    return stat;
}
