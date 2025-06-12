#ifndef ABR_WRAPPER_HTTP_MAPPER_H__
#define ABR_WRAPPER_HTTP_MAPPER_H__ 1
#include "avcu_api.h"
#include "abr_wrapper_http_manager.hpp"

namespace AbrWrapper {
    class HttpMapper : public AVCUAllocation {
        public:
            virtual ~HttpMapper() {}

            virtual HttpManager*        get_http_manager(MemoryPoolType type) = 0;
            virtual HttpManager*        get_http_manager(ABR_STREAM_TYPE type) = 0;
    };

};
#endif
