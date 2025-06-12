/*
 * Copyright (c) 2012: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#include "ABRBridgeFactory.h"
#include "AsyncBridgeBase.h"

namespace abr {

/// Enable registration of supported formats.
Static<EnableSupportedFormats,ABR_STATIC_POLICY> AbrBridgeFactory::m_enableSupportedFormats;

/** Create an ABR bridge for the specified protocol type */
AbrBridgeBase * AbrBridgeFactory::CreateAbrBridge(enum ABR_PROTOCOL_TYPE     protocol,
                                                  const ABR_CALLBACKS &      callbacks,
                                                  const ABR_SESSION_CONFIG & config,
                                                  SessionLogGuard& logGuard)
{
    AbrBridgeBase * rv = NULL;

    LOG_MESSAGE("Creating bridge with Protocol=" + paramToStr(protocol) + " HttpClient=" + paramToStr(AbrGetHttpApiType()));
    switch (protocol)
    {
    case ABR_PROTOCOL_TYPE_NDS:
    case ABR_PROTOCOL_TYPE_HLS:
    case ABR_PROTOCOL_TYPE_DASH:
        if(config._sessionType == ABR_SESSION_TYPE_DOWNLOAD) {
            LOG_ERROR("Download sessions are not supported by NDS protocol type!");
        } else {
            if (AsyncBridgeBase::ValidateParams(callbacks, config)) {
                rv = static_cast<AbrBridgeBase *>(new AsyncBridgeBase(callbacks, config, logGuard));
            }
        }
        break;
    default:
        LOG_ERROR("Bad protocol: "+ porting::lexical_cast<porting::string>(protocol));
        break;
    }

    return rv;
}

} // LCOV_EXCL_LINE
