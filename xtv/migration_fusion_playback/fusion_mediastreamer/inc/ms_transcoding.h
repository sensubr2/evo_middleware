#ifndef MS_TRANSCODING_H_
#define MS_TRANSCODING_H_
#include "msm_transcoding.h"
/*===========================================================================*/
SYSTEM_STATUS MS_TRANSCODING_RegisterTranscodeOutputTimingHandler(
		MCM_MEDIACONN_HANDLE hMC,
		MSM_TIMING_NOTIFY_FUNC pfn_transcode_timing);
/*===========================================================================*/
SYSTEM_STATUS MS_TRANSCODING_UnregisterTranscodeOutputTimingHandler(
		MCM_MEDIACONN_HANDLE hMC);
/*===========================================================================*/
SYSTEM_STATUS MS_TRANSCODING_SetSourceGrowingStatus(
                MCM_MEDIACONN_HANDLE hMC,
                bool is_growing);
/*===========================================================================*/
SYSTEM_STATUS MS_TRANSCODING_GetNextDRMSubLicense(
			MCM_MEDIACONN_HANDLE			h_media_connection,
			MSM_TRANSCODING_SUBLICENSE_NOTIFY_FUNC  pfn_next_sublicense);
#endif /*Ms_Transcoding_H_*/
