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
#include "ABRBridgeNDS.h"
#include "ABRBridgeBase.h"

namespace legacy_abr {

/** Create an ABR bridge for the specified protocol type */
AbrBridgeBase * AbrBridgeFactory::CreateAbrBridge(enum DEPRECATED_ABR_PROTOCOL_TYPE     protocol,
                                                  const DEPRECATED_ABR_CALLBACKS &      callbacks,
                                                  const DEPRECATED_ABR_SESSION_CONFIG & config)
{
    AbrBridgeBase * rv = 0;

    switch (protocol)
    {
        case DEPRECATED_ABR_PROTOCOL_TYPE_NDS:
        case DEPRECATED_ABR_PROTOCOL_TYPE_ISOBMFF_FILE:
            rv = static_cast<AbrBridgeBase *>(new AbrBridgeNDS(callbacks, config));
            break;

#ifdef HOME_NETWORK_MS_SMOOTH_STREAMING
        case DEPRECATED_ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING:
            if (config._sessionType == DEPRECATED_ABR_SESSION_TYPE_PLAYBACK) {
                rv = CreateAbrBridgeSmoothStream(callbacks, config);
            } else {
                rv = CreateAbrBridgeSmoothStreamDownload(callbacks, config);
            }
            break;
#endif

        default:
            LOG_ERROR("Bad protocol: "+ porting::lexical_cast<porting::string>(protocol));
            break;
    }

    return rv;
}

}
