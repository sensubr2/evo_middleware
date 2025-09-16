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
*  File Name            :   cmediasessioncahelper.hpp
*  Author               :   R.Vijay
*  Originated           :   04/04/2008
*
*  Description          :   Definition of class CMediaSessionCAHelper.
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

#ifndef CMEDIASESSIONCAHELPER_HPP
#define CMEDIASESSIONCAHELPER_HPP

#include "mspinc.h"

extern "C" {
#ifdef MW_CORE
#include "ca_core.h"
#endif
#include "ndstypes.h"
#include "n3t009.h"

#ifdef ENABLE_DRM_SUPPORT
#include "vgc_drm.h"
#include "vgc_dsam.h"
#include "vg_dsam.h"
#endif  /*ENABLE_DRM_SUPPORT */

#ifdef MW_OTV
#include "n3t008.h"
#include "caglue.h"
#endif
}
#include "cmsphelper.hpp"

#define CARD_ID_LENGTH          (4) //bytes
#define SUBSCRIBER_ID_LENGTH    (4) //bytes

class CMediaSessionCAHelper : public CLoggedObject  {

    private:
    BOOL        m_isCardReady;
    BOOL        m_isXTVEntitled;
    CMutex      m_caHelperMutex;
    BOOL        m_isCardPaired;
#ifdef ENABLE_SYNC_AND_GO
    BOOL        m_isSideloadingEntitled;
#endif
#ifdef ENABLE_DRM_SUPPORT
#ifdef ENABLE_MEDIA_GATEWAY
/* m_isDRMServicePVREnabled is used to store the updated value of DRM PVR service */
    BOOL        m_isDRMServicePVREnabled;
#else
    BOOL        m_isDRMActive;
    SAC_STATUS  m_sacStatus;
#endif
    BOOL        m_isDRMServiceGWEnabled;
#endif

    CMediaSessionCAHelper ();

    BOOL IsCAEventToBeHandled (ULONG event);

    void ExtractDescHeader (UBYTE *pBuffer, ULONG *pBytesProcessed,
                            UBYTE *pDescTag, UBYTE *pDescLength);

    MSP_STATUS HandleCardStatusEvent (UBYTE *pBuffer,
                                      ULONG length);

    MSP_STATUS HandleModuleConfigEvent (UBYTE *pBuffer,
                                        ULONG length);

    public:

    static CMediaSessionCAHelper* GetInstance ();

    MSP_STATUS Init (void);

    static int HandleN3T009Event (ULONG eventId, UBYTE *payload);

    static int HandleOTVN3T009Event (ULONG eventId,
                                     UBYTE payloadLength,
                                     UBYTE *payload);


    BOOL IsXTVEntitled (void);

    BOOL IsCardReady (void);

    BOOL IsCardPaired (void);

    MSP_STATUS ProcessEvent (ULONG caEvent,
                             ULONG payloadHandle);

#ifdef ENABLE_SYNC_AND_GO
    BOOL IsSideloadingEntitled (void);

    void SetSideloadingEntitlementStatus (BOOL entitlementStatus);

    static USHORT HandleSystemUpdatesEvent (ULONG event,
                                            void *payload,
                                            USHORT payloadSize);
#endif /* ENABLE_SYNC_AND_GO */

#ifdef ENABLE_DRM_SUPPORT
    BOOL IsDRMServiceReady ();

#ifdef ENABLE_MEDIA_GATEWAY
    BOOL IsDRMServicePVRReady();
    BOOL IsDRMServiceGWReady();
#endif

    void SetDRMActivationStatus (BOOL isActive);

    void SetDRMSacStatus (SAC_STATUS sacStatus);

    void SetDRMServiceGWStatus (BOOL isServiceGWEnabled);

#ifdef ENABLE_MEDIA_GATEWAY
    void SetDRMServicePVRStatus (BOOL isServicePVREnabled);
#endif

    void HandleDRMActivationStatusUpdate (UBYTE activationStatus);

    void HandleSACStatusUpdate (ULONG sacStatus, ULONG sacError);

    void HandleDRMServiceStatusUpdate (ULONG serviceStatus);

    void GetDRMSACStatus (SAC_STATUS *sacStatus);

    void GetDRMActivationAndServiceStatus (void);

#ifdef ENABLE_MEDIA_GATEWAY
    void GetDRMServicePVRStatus (void);
#endif

    static void HandleDRMServiceUpdateEvent (ULONG notificationType,
                                             DRM_SERVICE_STATUS service_status);
#endif /* ENABLE_DRM_SUPPORT */
};

#endif
