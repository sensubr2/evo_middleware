#ifndef ABR_WRAPPER_COMMON_TYPES_H_
#define ABR_WRAPPER_COMMON_TYPES_H_ 

#include "avcu_common_porting_stl.h"

#include "xstd.h"

using namespace avcu;

namespace AbrWrapper {
    struct Subchannel {
        int canBeSelected;
        uint32_t bitrateKbps;
        int32_t horizontalRes;
        int32_t verticalRes;
        porting::string name;
    };
}

typedef struct AVCU_ES_DATA_tag {
    AVCU_API_STREAM_ENCODING_TYPE   encodingType;
    uint16_t    stream_type;
    uint16_t    es_pid;
    char        lang[AVCU_API_LANG_CODE_SIZE];
} AVCU_ES_DATA;

typedef struct AVCU_PMT_DATA_tag {
    uint32_t        num_es_data;
    AVCU_ES_DATA    es_data[AVCU_API_MAX_ES_IN_STREAM];
} AVCU_PMT_DATA;

#endif
