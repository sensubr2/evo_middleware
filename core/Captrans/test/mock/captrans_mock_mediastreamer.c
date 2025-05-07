#include "stdio.h"
#include "stdint.h"
#include "ms.h"
#include "xtvtypes.h"


MS_TIMING_NOTIFY_FUNC ms_transcodeTimingListener;

PUBFUNC MS_STATUS MS_RegisterTranscodeOutputTimingHandler(
                                XCONNECTION xconn,
                                MS_TIMING_NOTIFY_FUNC pfn_transcode_timing)
{
   ms_transcodeTimingListener = pfn_transcode_timing;
   return MS_STATUS_OK;
}


PUBFUNC MS_STATUS MS_UnregisterTranscodeOutputTimingHandler(XCONNECTION xconn)
{
    ms_transcodeTimingListener = NULL;
    return MS_STATUS_OK;
}

PUBFUNC MS_STATUS MS_RegisterNfyTranscodeSeek(XCONNECTION xconn, MS_TRANSCODE_SEEK_NOTIFY_FUNC pfn_notify_seek)
{
    return MS_STATUS_OK;
}

PUBFUNC MS_STATUS MS_UnRegisterNfyTranscodeSeek(XCONNECTION xconn)
{
     return MS_STATUS_OK;
}

