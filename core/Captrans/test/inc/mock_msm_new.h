#ifndef __MOCK_MSM_NEW_H__
#define __MOCK_MSM_NEW_H__

//#include "ms.h"

typedef SYSTEM_STATUS (*FUNC_TYPE_MS_RegisterTranscodeOutputTimingHandler)(MCM_MEDIACONN_HANDLE h_media_connection, MS_TIMING_NOTIFY_FUNC pfn_transcode_timing);
void Register_Mock_MSM_RegisterTranscodeOutputTimingHandler(FUNC_TYPE_MS_RegisterTranscodeOutputTimingHandler fn_ptr);

typedef SYSTEM_STATUS (*FUNC_TYPE_MS_UnregisterTranscodeOutputTimingHandler)(MCM_MEDIACONN_HANDLE h_media_connection);
void Register_Mock_MSM_UnregisterTranscodeOutputTimingHandler(FUNC_TYPE_MS_UnregisterTranscodeOutputTimingHandler fn_ptr);

#endif /*__MOCK_MSM_NEW_H__*/

