#include "fff.h"

EXTERN_C
#include <pthread.h>
#include "log.h"
#include "avcu_api.h"
#include "avcu_server_ipc.h"
#include "avcu_ipc_common.h"
#include "avcu_common.h"
#include "avcu_mem.h"
#include "opt.h"
#include "avformat.h"
#include "mem.h"

END_EXTERN_C
typedef void (*AVCU_API_LogCallback)(void*, int, const char*, va_list);
FAKE_VOID_FUNCTION1(av_log_set_level, int)

FAKE_VALUE_FUNCTION0(SYSTEM_STATUS, AVCU_MEM_Init)
FAKE_VALUE_FUNCTION0(SYSTEM_STATUS, AVCU_SVR_IPC_Init)
FAKE_VALUE_FUNCTION0(SYSTEM_STATUS, AVCU_SVR_IPC_Term)
FAKE_VALUE_FUNCTION0(SYSTEM_STATUS, AVCU_MEM_Term)
FAKE_VALUE_FUNCTION0(SYSTEM_STATUS, AVCU_CDM_API_Init)
FAKE_VALUE_FUNCTION0(SYSTEM_STATUS, AVCU_CDM_API_Term)

FAKE_VALUE_FUNCTION3(int64_t,av_get_int, void*, const char*, const AVOption**)
FAKE_VALUE_FUNCTION4(int, avformat_open_input, AVFormatContext**, const char*, AVInputFormat*, AVDictionary**)

FAKE_VALUE_FUNCTION1(int, av_has_duration, AVFormatContext*)
FAKE_VALUE_FUNCTION4(int, av_opt_set, void*, const char*, const char*, int)
FAKE_VALUE_FUNCTION1(void*,av_malloc,size_t)
FAKE_VOID_FUNCTION1(av_free, void*)
FAKE_VOID_FUNCTION1(av_free_packet, AVPacket*)
FAKE_VALUE_FUNCTION2(int, av_read_frame, AVFormatContext*, AVPacket*)
FAKE_VALUE_FUNCTION1(int64_t, avio_size, AVIOContext*)
FAKE_VALUE_FUNCTION4(int, av_seek_frame, AVFormatContext*,int,int64_t, int)
FAKE_VALUE_FUNCTION8(int, av_bitstream_filter_filter, AVBitStreamFilterContext*,AVCodecContext*, const char*, uint8_t**, int*, const uint8_t*, int, int)
FAKE_VALUE_FUNCTION1(AVBitStreamFilterContext*,av_bitstream_filter_init,const char*)
FAKE_VALUE_FUNCTION0(int, av_log_get_level)
FAKE_VALUE_FUNCTION2(int,avformat_find_stream_info,AVFormatContext*,AVDictionary**)
FAKE_VOID_FUNCTION1(avformat_close_input,AVFormatContext**)
FAKE_VOID_FUNCTION1(av_bitstream_filter_close,AVBitStreamFilterContext*)
FAKE_VOID_FUNCTION1(av_log_set_callback,AVCU_API_LogCallback)
FAKE_VOID_FUNCTION0(av_register_all)
FAKE_VALUE_FUNCTION1(SYSTEM_STATUS,AVCU_GetVersionString,char*)
FAKE_VALUE_FUNCTION3(SYSTEM_STATUS,PDM_FS_GetMountPoint,const uint8_t*,uint8_t*,size_t)
FAKE_VALUE_FUNCTION4(int,av_opt_set_int,void*,const char*,int64_t,int)
FAKE_VALUE_FUNCTION4(AVDictionaryEntry*,av_dict_get,AVDictionary*, const char*, const AVDictionaryEntry*, int)
FAKE_VALUE_FUNCTION1(AVInputFormat*,av_find_input_format, const char*);
