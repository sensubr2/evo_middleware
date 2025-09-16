#include "item.hpp"
#include "ms_fusion.hpp"
using namespace MSCPP;
extern "C"
{

#include "ms_transcoding.h"

    SYSTEM_STATUS MS_TRANSCODING_RegisterTranscodeOutputTimingHandler(
	MCM_MEDIACONN_HANDLE hMC,
	MSM_TIMING_NOTIFY_FUNC pfn_transcode_timing)
    {
#ifdef ENABLE_TRANSCODING
	return MS_FUSION::RegisterTranscodeOutputTimingHandler(hMC, pfn_transcode_timing);
#else
	return MSM_TRANSCODING_STATUS_OK; 
#endif

    }
    
    SYSTEM_STATUS MS_TRANSCODING_UnregisterTranscodeOutputTimingHandler(
	MCM_MEDIACONN_HANDLE hMC)
    {
#ifdef ENABLE_TRANSCODING
	return MS_FUSION::UnregisterTranscodeOutputTimingHandler(hMC);
#else
	return MSM_TRANSCODING_STATUS_OK ;
#endif
    }

    SYSTEM_STATUS MS_TRANSCODING_GetNextDRMSubLicense(
		MCM_MEDIACONN_HANDLE			h_media_connection,
		MSM_TRANSCODING_SUBLICENSE_NOTIFY_FUNC  pfn_next_sublicense)
    {
#ifdef ENABLE_TRANSCODING
	return MS_FUSION::GetNextDRMSubLicense(h_media_connection,
                                               pfn_next_sublicense);
#else
	return MSM_TRANSCODING_STATUS_OK ;
#endif
    }        
	
    SYSTEM_STATUS MS_TRANSCODING_SetSourceGrowingStatus(
        MCM_MEDIACONN_HANDLE hMC,
        bool is_growing)
    {
#ifdef ENABLE_TRANSCODING
	return MS_FUSION::SetTranscoderSourceGrowingStatus(hMC, is_growing);
#else
	return MSM_TRANSCODING_STATUS_OK ;
#endif
    }
}/*extern "C"*/
