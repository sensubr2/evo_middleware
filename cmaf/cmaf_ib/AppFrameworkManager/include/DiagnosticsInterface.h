/**
 *  Copyright (c) Synamedia Limited 2020
 *
 *  P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  Synamedia Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with Synamedia Limited.
 *  Use of this material without an express license from Synamedia Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 */


#ifndef __DIAGNOSTICSINTERFACE_H__
#define __DIAGNOSTICSINTERFACE_H__

/*
 *========================
 * DiagnosticsInterface.h
 *========================
 * This Class is responsible for providing Diagnostics Information of the Pre-Integrated
 * OTT Application to Middleware Process using the AppEngine RPC Client.
 */

#include <QObject>
#include "AFMDefs.h"
#include "AFMRPCClient.h"
#include "PreIntOttAppln.h"

using namespace cmaf_appframeworkmgr;

namespace cmaf_appframeworkmgr
{

/**
 * @brief DiagnosticsInterface, this Class is responsible for providing Diagnostics Information
 *        of the Pre-Integrated OTT Application to Middleware Process using the AppEngine RPC Client.
 */

class DiagnosticsInterface : public QObject {
    Q_OBJECT

private:
    /**
     * @brief DiagnosticsInterface() - constructor for DiagnosticsInterface.
     */
    DiagnosticsInterface ();

public:
    /**
     * @brief ~DiagnosticsInterface() - destructor for DiagnosticsInterface.
     */
    ~DiagnosticsInterface ();

private:
    static DiagnosticsInterface *m_pDiagInterfaceInstance; // Singleton Instance of Diagnostics Interface
    AFMRPCClient                *m_pAFMRPCClientInstance;  // Singleton Instance of the AFM RPC Client

public:
    /**
     * @brief  getInstance() - provides Singleton Instance of DiagnosticsInterface.
     * @param  None.
     * @return Returns DiagnosticsInterface Instance on Success and NULL on Failure.
     */
    static DiagnosticsInterface* getInstance(void);

    /**
     * @brief init() - Initializes Diagnostics Interface.
     * @param  None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status init();

    /**
     * @brief term() - Terminates Diagnostics Interface.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status term();

    /**
     * @brief setOttAppCount() - Sets OTT App Count required for App Diagnostics using RPC Client.
     * @param ottAppCount - OTT Application Count.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setOttAppCount(uint8_t ottAppCount);

    /**
     * @brief setOttAppInfo() - Sets OTT App Info required for App Diagnostics using RPC Client.
     * @param ottAppIndex - OTT Application Index
     * @param ottAppInfo - OTT Application Info containing Name, Version, Metadata.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setOttAppInfo(uint8_t ottAppIndex, PreIntOttApplnInfo ottAppInfo);

};

}
#endif /* __DIAGNOSTICSINTERFACE_H__ */
