#include "ABRBridgeBase.h"
#include "ABR_legacy.h"

#ifndef ABR_BRIDGE_FACTORY_INCLUDED
#define ABR_BRIDGE_FACTORY_INCLUDED

namespace legacy_abr {

class AbrBridgeFactory {
public:
    /** Create an ABR bridge for the specified protocol type */
    static AbrBridgeBase * CreateAbrBridge(enum DEPRECATED_ABR_PROTOCOL_TYPE     protocol,
                                           const DEPRECATED_ABR_CALLBACKS &      callbacks,
                                           const DEPRECATED_ABR_SESSION_CONFIG & config);
};

}

#endif

