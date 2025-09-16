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
*  File Name            :   cmediasessionfactory.cpp
*  Author               :   R.Vijay
*  Originated           :   14/05/2007
*
*  Description          :   Implementation of class CMediaSessionFactory.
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

#include "cmediasessionfactory.hpp"

MSP_STATUS CMediaSessionFactory::CreateSession (MEDIA_SESSION_TYPE sessType,
                                                MEDIA_SESSION_HANDLE *sessionHandle)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    CMediaSession *pSession = NULL;

    do {

        switch (sessType) {

        case E_UNDEFINED_MEDIA_SESSION:
            pSession = new CMediaSession;
            break;

#ifdef ENABLE_PDL_SUPPORT
        case E_CDL_MEDIA_SESSION:
            pSession = new CDownloadSession;
            break;
#endif

#ifdef ENABLE_SYNC_AND_GO
        case E_TRANSCODE_MEDIA_SESSION:
            pSession = new CTranscodeSession;
            break;

        case E_TRANSFER_MEDIA_SESSION:
            pSession = new CTransferSession;
            break;
#endif /* ENABLE_SYNC_AND_GO */

#ifdef FEATURE_VOD_DLD_SUPPORT
        case E_ABR_VOD_DLD_MEDIA_SESSION:
            pSession = new CAbrVodDldSession;
            break;
#endif

        default:
            stat = MSP_STATUS_INVALID_REQUEST;
            break;
        }

        if (!pSession) {

            break;
        }

        *sessionHandle = (MEDIA_SESSION_HANDLE) pSession;

    } while (FALSE);

    return stat;
}
