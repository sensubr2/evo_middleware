#ifndef ABR_WRAPPER_SESSION_INTERFACE_H__
#define ABR_WRAPPER_SESSION_INTERFACE_H__ 1
#include "avcu_api.h"

namespace AbrWrapper {
    class SessionInterface {
        public:
            virtual ~SessionInterface() {}

            virtual void disk_failure_notify(uint32_t error_code) = 0;
    };

};
#endif

