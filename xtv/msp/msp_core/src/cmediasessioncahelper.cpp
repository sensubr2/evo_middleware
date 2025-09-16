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
*  File Name            :   cmediasessioncahelper.cpp
*  Author               :   R.Vijay
*  Originated           :   04/04/2008
*
*  Description          :   Implementation of class CMediaSessionCAHelper.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*  Apr 04, 2008     1.00        vijayr          Initial version
*
******************************************************************************/

#include "cmediasessioncahelper.hpp"

// CA message base which is added to the original id from n3t009.h
#define CA_EV_BASE                  0x8000

// Unique payload sent to the verifier in order to get the
// last msg payload from the verifier

#define CA_LAST_PAYLOAD_HANDLE      (0xFFFFFFFF)
#define CA_XTV_ENTITLEMENT_MASK     (0x80)


CMediaSessionCAHelper::CMediaSessionCAHelper ()
                                      : CLoggedObject ("CAHLP"),
                                      m_caHelperMutex ()
{
#ifndef WIN32
    m_isCardReady = FALSE;
    m_isXTVEntitled = FALSE;
    m_isCardPaired  = FALSE;
#ifdef ENABLE_SYNC_AND_GO
    m_isSideloadingEntitled = FALSE;
#endif /* ENABLE_SYNC_AND_GO */
#ifdef ENABLE_DRM_SUPPORT
#ifdef ENABLE_MEDIA_GATEWAY
    m_isDRMServicePVREnabled = FALSE;
#else
    m_isDRMActive = FALSE;
    m_sacStatus = (SAC_STATUS)0;
#endif /* ENABLE_MEDIA_GATEWAY */
    m_isDRMServiceGWEnabled = FALSE;
#endif /* ENABLE_DRM_SUPPORT */
#else
    m_isCardReady = TRUE;
    m_isXTVEntitled = TRUE;
    m_isCardPaired  = TRUE;
#ifdef ENABLE_SYNC_AND_GO
    m_isSideloadingEntitled = TRUE;
#endif /* ENABLE_SYNC_AND_GO */
#ifdef ENABLE_DRM_SUPPORT
#ifdef ENABLE_MEDIA_GATEWAY
    m_isDRMServicePVREnabled = TRUE;
#else
    m_isDRMActive = TRUE;
#endif /* ENABLE_MEDIA_GATEWAY */
    m_isDRMServiceGWEnabled = TRUE;
#endif /* ENABLE_DRM_SUPPORT */
#endif
}


CMediaSessionCAHelper* CMediaSessionCAHelper::GetInstance ()
{
    static CMediaSessionCAHelper caHlpr;

    return &caHlpr;
}

MSP_STATUS CMediaSessionCAHelper::Init ()
{
    MSP_STATUS stat = MSP_STATUS_OK;
#ifdef MW_OTV
    int retStatus;
    int handle;
#endif
#if defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_DRM_SUPPORT)
    USHORT status;
#endif /* defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_DRM_SUPPORT) */
#ifdef ENABLE_SYNC_AND_GO
    ULONG eventMask = EV_SIDELOADING_FEATURE_STATUS_UPDATE;
#endif  /* ENABLE_SYNC_AND_GO */
#ifdef ENABLE_DRM_SUPPORT
    DRM_SERVICE_NOTIFY_TYPE notify_type;
#endif /* ENABLE_DRM_SUPPORT */

    do {

#ifdef MW_CORE
        // Register callback with CASM
        CA_NotifyN3T009Event (&(CMediaSessionCAHelper::HandleN3T009Event));
#endif
#ifdef MW_OTV
        // Register callback with CA Glue
        retStatus = caglue_register_for_native_009_notifications(&(CMediaSessionCAHelper::HandleOTVN3T009Event), &handle);

        //Callback Registeration Failed
        if (retStatus != MSP_STATUS_OK) {
            stat = MSP_STATUS_ERR;
            break;
        }

#endif

        stat = ProcessEvent ((CA_EV_BASE + CA_EV_CARD_STATUS), CA_LAST_PAYLOAD_HANDLE);

        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_SEVERE, "ProcessEvent failed for CA_EV_CARD_STATUS!!!");
            break;
        }

        stat = ProcessEvent ((CA_EV_BASE + CA_EV_CA_MODULE_CONFIG), CA_LAST_PAYLOAD_HANDLE);

        if (stat != MSP_STATUS_OK) {

            Log (E_LEVEL_SEVERE, "ProcessEvent failed for CA_EV_CA_MODULE_CONFIG!!!");
            break;
        }

#ifdef ENABLE_SYNC_AND_GO

        status = APIRegisterForSystemUpdates (eventMask,
                                              &(CMediaSessionCAHelper::HandleSystemUpdatesEvent ));

        if (status != OK) {

            stat = MSP_STATUS_ERR;
            Abort (__FILE__, __LINE__, "Register for system update failed .. status %d!!!", status);
            break;
        }
#endif
#ifdef ENABLE_DRM_SUPPORT
        notify_type.type |= (
#ifndef ENABLE_MEDIA_GATEWAY
                            VGC_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION |
                             VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SAC |
#endif
                             VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SERVICES);

        notify_type.activation_type = VGC_DSAM_ACTIVATION_TYPE_TWO_WAY;

        status = CA_RegisterForDRMServiceStatus ( notify_type,
                                                    &(CMediaSessionCAHelper::HandleDRMServiceUpdateEvent));

        if (status != OK) {

            stat = MSP_STATUS_ERR;
            Abort (__FILE__, __LINE__, "Register for DRM service  update failed .. status %d!!!", status);
            break;
        }
#endif

    } while (FALSE);

    return stat;
}

BOOL CMediaSessionCAHelper::IsCAEventToBeHandled (ULONG caEvent)
{
    BOOL retVal = FALSE;

    switch (caEvent) {

        case CA_EV_CARD_STATUS:
        case CA_EV_CA_MODULE_CONFIG:
            retVal = TRUE;
            break;

        default:
            retVal = FALSE;
            break;
    }

    return retVal;
}

void CMediaSessionCAHelper::ExtractDescHeader (UBYTE *pBuffer,
                                               ULONG *pBytesProcessed,
                                               UBYTE *pDescTag,
                                               UBYTE *pDescLength)
{
    *pDescTag = pBuffer[*pBytesProcessed];
    (*pBytesProcessed)++;
    *pDescLength = pBuffer[*pBytesProcessed];
    (*pBytesProcessed)++;
}

MSP_STATUS CMediaSessionCAHelper::HandleCardStatusEvent (UBYTE *pBuffer, ULONG length)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    UBYTE descTag, descLength;
    ULONG bytesProcessed = 0;
    UBYTE cardType, cardStatus;
    MEDIA_SESSION_EVENT mspEvent = {0};

    do {

        PrintBuff (E_LEVEL_NOISE, pBuffer, length);

        ExtractDescHeader (pBuffer, &bytesProcessed, &descTag, &descLength);

        switch (descTag) {

            case CARD_STATUS_DESCRIPTOR_TAG:

                cardType = pBuffer [bytesProcessed];
                cardStatus = pBuffer [bytesProcessed + sizeof (UBYTE)];

                Log (E_LEVEL_NOISE, "Card Type = %d Status = %d", cardType, cardStatus);

                if (cardType != VIEWING_CARD)
                break;

                switch (cardStatus) {

                    case CARD_READY:
                        mspEvent.event = E_MSP_EVENT_SMART_CARD_READY;
                        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
                        m_isCardReady = TRUE;
                        break;

                    case CARD_REMOVED:
                    case CARD_FAILURE:
                    case CARD_INVALID:
                    case CARD_CLOSED:
                    case CARD_TRANSITION:
                    case CARD_INSERTED:
                    default:
                        mspEvent.event = E_MSP_EVENT_SMART_CARD_NOT_READY;
                        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
                        m_isCardReady = FALSE;
                        break;
                }
                break;

                default:
                break;
            }

        bytesProcessed += descLength;

    } while (bytesProcessed < length);

    return stat;
}

MSP_STATUS CMediaSessionCAHelper::HandleModuleConfigEvent (UBYTE *pBuffer, ULONG length)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    UBYTE descTag, descLength;
    ULONG bytesProcessed = 0;
    UBYTE info;
    MEDIA_SESSION_EVENT mspEvent = {0};

    do {

        ExtractDescHeader (pBuffer, &bytesProcessed, &descTag, &descLength);

        switch(descTag) {

            case EXTENDED_CONFIG_INFO_DESCRIPTOR_TAG:

                info  = pBuffer [bytesProcessed];

                if ((info & CA_XTV_ENTITLEMENT_MASK) != 0) {

                    m_isXTVEntitled = TRUE;
                    mspEvent.event = E_MSP_EVENT_XTV_ENTITLED;
                }
                else {

                    m_isXTVEntitled = FALSE;
                    mspEvent.event = E_MSP_EVENT_XTV_NOT_ENTITLED;
                }

                (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
                break;

            case VIEWING_CARD_CONFIG_DESCRIPTOR_TAG:
                //skip first 8 bytes as we are not interested in card_id and subscriber_id
                info = pBuffer[bytesProcessed + CARD_ID_LENGTH + SUBSCRIBER_ID_LENGTH];

                //value 0 means card not paired
                //value 1 means card paired
                if (info) {
                    m_isCardPaired = TRUE;
                    mspEvent.event = E_MSP_EVENT_SMART_CARD_PAIRED;
                }
                else {
                    m_isCardPaired = FALSE;
                    mspEvent.event = E_MSP_EVENT_SMART_CARD_NOT_PAIRED;
                }

                (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

                break;

            default:
                break;
        }

        bytesProcessed += descLength;

    } while (bytesProcessed < length);

    return stat;
}

MSP_STATUS CMediaSessionCAHelper::ProcessEvent (ULONG caEvent, ULONG payloadHandle)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    NDS_STATUS status;
    int payloadLength, copiedLength;
    UBYTE *pBuffer = NULL;
    CLock lock (m_caHelperMutex);

    do {

        caEvent -= CA_EV_BASE;

        if (FALSE == IsCAEventToBeHandled (caEvent))
            break;

        Log (E_LEVEL_INFO, "Processing CA event %d", caEvent);

        // Get Payload length.
        status = CaApi_GetCaEventPayloadLength ((caEvent + CA_EV_BASE), payloadHandle, &payloadLength);

        if (status != NDS_OK) {

            if ((INFO_NOT_AVAILABLE != status) && (ACTION_FAILED != status))
                stat = MSP_STATUS_ERR;

            Log (E_LEVEL_SEVERE, "CaApi_GetCaEventPayloadLength fails with err %d", status);
            break;
        }

        pBuffer = (UBYTE *) malloc (payloadLength);

        if (!pBuffer)
            break;

        status = CaApi_GetCaEventPayload ((caEvent + CA_EV_BASE), payloadHandle, payloadLength, &copiedLength, pBuffer);

        if (status != NDS_OK) {

            free (pBuffer);

            if ((INFO_NOT_AVAILABLE != status) && (ACTION_FAILED != status))
                stat = MSP_STATUS_ERR;

            Log (E_LEVEL_SEVERE, "CaApi_GetCaEventPayloadLength fails with err %d", status);

            break;
        }

        if (copiedLength != payloadLength)
            Log (E_LEVEL_SEVERE, "ERR: Payload length = %d, Copied Length = %d", payloadLength, copiedLength);

        PrintBuff (E_LEVEL_NOISE, pBuffer, copiedLength);

        switch (caEvent) {

            case CA_EV_CARD_STATUS:
            stat = HandleCardStatusEvent (pBuffer, copiedLength);
            break;

            case CA_EV_CA_MODULE_CONFIG:
            stat = HandleModuleConfigEvent (pBuffer, copiedLength);
            break;

            default:
            Abort (__FILE__, __LINE__, "Unhandled T009 event %d", caEvent);
            break;
        }

        free (pBuffer);

    } while (FALSE);

    return stat;
}

int CMediaSessionCAHelper::HandleN3T009Event (ULONG eventId, UBYTE *payload)
{
    MEDIA_SESSION_EVENT mspEvent = {0};
    ULONG caPayloadHandle = 0;

    do {

        memcpy((void *)&caPayloadHandle, (void *)payload, sizeof(caPayloadHandle));

        // Meant for session manager.
        // In future, T009 events can be forwarded to multiple sessions who can
        // register listeners with CAHelper

        mspEvent.sess_handle = INVALID_HANDLE_VALUE;
        mspEvent.src_type = E_EVENT_SRC_TYPE_VERIFIER;
        mspEvent.event = eventId;
        mspEvent.data = caPayloadHandle;

        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

    } while (FALSE);

    return 0;
}

int CMediaSessionCAHelper::HandleOTVN3T009Event (ULONG eventId, UBYTE payloadLength, UBYTE *payload)
{
    int stat;

    stat = HandleN3T009Event (eventId, payload);

    return stat;
}

BOOL CMediaSessionCAHelper::IsXTVEntitled ()
{
    CLock lock (m_caHelperMutex);
    return m_isXTVEntitled;
}

BOOL CMediaSessionCAHelper::IsCardReady ()
{
    CLock lock (m_caHelperMutex);
    return m_isCardReady;
}

BOOL CMediaSessionCAHelper::IsCardPaired ()
{
    CLock lock (m_caHelperMutex);
    return m_isCardPaired;
}

#ifdef ENABLE_SYNC_AND_GO

BOOL CMediaSessionCAHelper::IsSideloadingEntitled (void)
{
    CLock lock (m_caHelperMutex);

    return m_isSideloadingEntitled;
}

void CMediaSessionCAHelper::SetSideloadingEntitlementStatus (BOOL entitlementStatus)
{
    CLock lock(m_caHelperMutex);

    m_isSideloadingEntitled = entitlementStatus;
}

USHORT CMediaSessionCAHelper::HandleSystemUpdatesEvent (ULONG event, void * payload, USHORT payloadSize)
{
    PL_SIDELOADING_FEATURE_STATUS *entitlementStatus = (PL_SIDELOADING_FEATURE_STATUS*)payload;
    MEDIA_SESSION_EVENT mspEvent = {0};
    CMediaSessionCAHelper *caHlpr = CMediaSessionCAHelper::GetInstance ();

    switch (event) {

        case EV_SIDELOADING_FEATURE_STATUS_UPDATE:

            if (entitlementStatus->status) {

                caHlpr->SetSideloadingEntitlementStatus (TRUE);

                mspEvent.event = E_MSP_EVENT_SIDELOADING_ENTITLED;

                (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
            }
            else {

                caHlpr->SetSideloadingEntitlementStatus (FALSE);

                mspEvent.event = E_MSP_EVENT_SIDELOADING_NOT_ENTITLED;

                (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
            }
            caHlpr->Log (E_LEVEL_INFO, " Sideloading Feature Entitlement status : %d",
                         entitlementStatus->status);

            break;

        default:
            caHlpr->Log (E_LEVEL_INFO, " Unhandled Event : %d", event);
            break;

    }
    return 0;
}
#endif /*ENABLE_SYNC_AND_GO*/

#ifdef ENABLE_DRM_SUPPORT

#ifdef ENABLE_MEDIA_GATEWAY
BOOL CMediaSessionCAHelper::IsDRMServicePVRReady () {
    CLock lock (m_caHelperMutex);

    if (TRUE == m_isDRMServicePVREnabled)
    {
        return TRUE;
    }

    return FALSE;
}

BOOL CMediaSessionCAHelper::IsDRMServiceGWReady () {
    CLock lock (m_caHelperMutex);

    if (TRUE == m_isDRMServiceGWEnabled)
    {
        return TRUE;
    }

    return FALSE;
}

#else
BOOL CMediaSessionCAHelper::IsDRMServiceReady ()
{
    CLock lock (m_caHelperMutex);

    // DRM Activation status must be ACTIVE and GW service should be Enabled to
    // trigger transcoding..
    if ((TRUE == m_isDRMActive) &&
         (TRUE == m_isDRMServiceGWEnabled)) {

        return TRUE;
    }

    return FALSE;
}
void CMediaSessionCAHelper::GetDRMSACStatus (SAC_STATUS *sacStatus)
{
    CLock lock (m_caHelperMutex);

    *sacStatus = m_sacStatus;

    return;
}
#endif

void CMediaSessionCAHelper::GetDRMActivationAndServiceStatus (void)
{
#ifndef ENABLE_MEDIA_GATEWAY
    UBYTE activationStatus = 0;
#endif
    ULONG activeServices = 0;
    USHORT status = 0;
    CMediaSessionCAHelper *caHlpr = CMediaSessionCAHelper::GetInstance ();

    do {
#ifndef ENABLE_MEDIA_GATEWAY
        status = VGDRM_Support_GetActivationState (&activationStatus);

        if (status != OK)
        {
            Log (E_LEVEL_SEVERE, "GetActivationStatus failed  status: %d!!!", status);
            break;
        }

        if (VGC_DSAM_ACTIVATION_STATUS_ACTIVE == activationStatus)
        {
            caHlpr->SetDRMActivationStatus (TRUE);
        }
        else
        {
            caHlpr->SetDRMActivationStatus (FALSE);
        }
#endif

        status = VGDRM_Support_GetActiveServices(&activeServices);

        if (status != OK)
        {
            Log (E_LEVEL_SEVERE, "GetActiveServices  failed  status: %d!!!", status);
            break;
        }

        if ((VGC_DSAM_ACTIVE_SERVICE_GW & activeServices))
        {
            caHlpr->SetDRMServiceGWStatus (TRUE);
        }
        else
        {
            caHlpr->SetDRMServiceGWStatus (FALSE);
        }

    } while (FALSE);
}

void CMediaSessionCAHelper::SetDRMServiceGWStatus (BOOL isServiceGWEnabled)
{
    CLock lock (m_caHelperMutex);

    m_isDRMServiceGWEnabled = isServiceGWEnabled;
}

#ifdef ENABLE_MEDIA_GATEWAY
void CMediaSessionCAHelper::GetDRMServicePVRStatus(void)
{
    ULONG activeServices = 0;
    USHORT status = 0;
    CMediaSessionCAHelper *caHlpr = CMediaSessionCAHelper::GetInstance ();

    do
    {
        status = VGDRM_Support_GetActiveServices(&activeServices);

        if (status != OK)
        {
            Log (E_LEVEL_SEVERE, "GetActiveServices  failed  status: %d!!!", status);
            break;
        }

        if ((VGC_DSAM_ACTIVE_SERVICE_PVR & activeServices))
        {
            caHlpr->SetDRMServicePVRStatus (TRUE);
        }
        else
        {
            caHlpr->SetDRMServicePVRStatus (FALSE);
        }
    } while (FALSE);

}

void CMediaSessionCAHelper::SetDRMServicePVRStatus (BOOL isServicePVREnabled)
{
    CLock lock (m_caHelperMutex);

    m_isDRMServicePVREnabled = isServicePVREnabled;
}

#else
void CMediaSessionCAHelper::SetDRMActivationStatus (BOOL isActive)
{
    CLock lock (m_caHelperMutex);

    m_isDRMActive = isActive;
}

void CMediaSessionCAHelper::SetDRMSacStatus (SAC_STATUS sacStatus)
{
    CLock lock (m_caHelperMutex);

   // SAC_STATUS_OK - STB is registered successfully with Head-end

    m_sacStatus = sacStatus;
}

void CMediaSessionCAHelper::HandleDRMActivationStatusUpdate (UBYTE activationStatus)
{
    MEDIA_SESSION_EVENT mspEvent = {0};
    CMediaSessionCAHelper *caHlpr = CMediaSessionCAHelper::GetInstance ();

    caHlpr->Log (E_LEVEL_INFO, " DRM Activation Status : %d", activationStatus);

    if (VGC_DSAM_ACTIVATION_STATUS_ACTIVE == activationStatus) {

        caHlpr->SetDRMActivationStatus (TRUE);
        mspEvent.event = E_MSP_EVENT_DRM_READY;
        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

    }
    else {

        caHlpr->SetDRMActivationStatus (FALSE);
        mspEvent.event = E_MSP_EVENT_DRM_NOT_READY;
        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
    }
}

void CMediaSessionCAHelper::HandleSACStatusUpdate (ULONG sacStatus, ULONG sacError)
{
    MEDIA_SESSION_EVENT mspEvent = {0};
    CMediaSessionCAHelper *caHlpr = CMediaSessionCAHelper::GetInstance ();

    caHlpr->SetDRMSacStatus ((SAC_STATUS)sacError);

    caHlpr->Log (E_LEVEL_INFO, " DRM SAC Status : %d SAC error : %d ", sacStatus, sacError);
}
#endif

void CMediaSessionCAHelper::HandleDRMServiceStatusUpdate (ULONG serviceStatus)
{
    MEDIA_SESSION_EVENT mspEvent = {0};
    CMediaSessionCAHelper *caHlpr = CMediaSessionCAHelper::GetInstance ();

    if ((VGC_DSAM_ACTIVE_SERVICE_GW & serviceStatus))
    {
        caHlpr->SetDRMServiceGWStatus (TRUE);
        caHlpr->Log (E_LEVEL_INFO, " DRM Service Gateway Enabled ");

#ifdef ENABLE_MEDIA_GATEWAY
        caHlpr->SetDRMServicePVRStatus (TRUE);
        caHlpr->Log (E_LEVEL_INFO, " DRM Service PVR Enabled ");
#endif

        mspEvent.event = E_MSP_EVENT_DRM_READY;
        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

    }
#ifdef ENABLE_MEDIA_GATEWAY
    else if ((VGC_DSAM_ACTIVE_SERVICE_PVR & serviceStatus))
    {
        caHlpr->SetDRMServicePVRStatus (TRUE);
        caHlpr->Log (E_LEVEL_INFO, " DRM Service PVR Enabled ");

        mspEvent.event = E_MSP_EVENT_DRM_PVR_READY;
        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

        caHlpr->SetDRMServiceGWStatus (FALSE);
        caHlpr->Log (E_LEVEL_INFO, " DRM Service Gateway Not Enabled ");

        mspEvent.event = E_MSP_EVENT_DRM_NOT_READY;
        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

    }
#endif
    else
    {
        caHlpr->SetDRMServiceGWStatus (FALSE);
        caHlpr->Log (E_LEVEL_INFO, " DRM Service Gateway Not Enabled ");

        mspEvent.event = E_MSP_EVENT_DRM_NOT_READY;
        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);

#ifdef ENABLE_MEDIA_GATEWAY
        caHlpr->SetDRMServicePVRStatus (FALSE);
        caHlpr->Log (E_LEVEL_INFO, " DRM Service PVR Not Enabled ");

        mspEvent.event = E_MSP_EVENT_DRM_PVR_NOT_READY;
        (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
#endif

    }

}

void CMediaSessionCAHelper::HandleDRMServiceUpdateEvent (ULONG notificationType,
                                                         DRM_SERVICE_STATUS status)
{
    CMediaSessionCAHelper *caHlpr = CMediaSessionCAHelper::GetInstance ();

#ifndef ENABLE_MEDIA_GATEWAY
    if (notificationType & VGC_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION) {

        caHlpr->HandleDRMActivationStatusUpdate (status.activation_status);
    }

    if (notificationType & VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SAC) {

        caHlpr->HandleSACStatusUpdate (status.sac_status, status.sac_error);
    }
#endif

    if (notificationType & VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SERVICES) {

        caHlpr->HandleDRMServiceStatusUpdate (status.service_status);
    }

    return;
}

#endif /* ENABLE_DRM_SUPPORT */
