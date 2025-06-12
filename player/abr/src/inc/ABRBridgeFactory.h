#include "ABRBridgeBase.h"
#include "ABR.h"
#include "StaticPolicy.h"
#include "EnableSupportedFormats.h"
#include "SessionLogGuard.h"

#ifndef ABR_BRIDGE_FACTORY_INCLUDED
#define ABR_BRIDGE_FACTORY_INCLUDED

namespace abr {

class AbrBridgeFactory {

    /**
     * Enable registration of supported formats.
     *
     * This enables the FileParserBase::factory() function to work
     * For async code this is unnecessary, since the file parsers are selected differently
     * If any sync unit tests are compiled in, the EnableSupportedFormats class needs to be constructed
     * GCC is "smart" enough to completely eliminate the ABRBridgeNDS class which used to construct this
     */
    static Static<EnableSupportedFormats,ABR_STATIC_POLICY> m_enableSupportedFormats;
public:
    /** Create an ABR bridge for the specified protocol type */
    static AbrBridgeBase * CreateAbrBridge(enum ABR_PROTOCOL_TYPE     protocol,
                                           const ABR_CALLBACKS &      callbacks,
                                           const ABR_SESSION_CONFIG & config,
                                           SessionLogGuard& logGuard);
};

}

#endif

