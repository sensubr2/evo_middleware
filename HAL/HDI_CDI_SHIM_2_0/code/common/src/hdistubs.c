/*CQ=>ULive00461550 	LNB power ON/OFF functionality 	*/
/*CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 */
/*CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.73 */

#include "type.h"
#include "hditype.h"
#include "videodecoder.h"
#include "swconfig.h" /* Add this temp. to provide support for OLD stack. Revisit to remove */

extern HDI_STATUS HDISetDemuxInputThresholdXt(DEVICE_NO demux, ULONG high_threshold, ULONG low_threshold);
extern HDI_STATUS HDISendDataToDemuxXt(DEVICE_NO demux, UBYTE * data_buffer, ULONG size);
extern HDI_STATUS HDIGetDemuxInputBufferSizeXt(DEVICE_NO demux, ULONG * size);
extern HDI_STATUS HDIGetVideoPTSXt(DEVICE_NO decoder, PTS * video_pts);
extern HDI_STATUS HDIGetAudioPTSXt(DEVICE_NO decoder, PTS * audio_pts);
extern HDI_STATUS HDIStartIEC958AC3AudioXt(DEVICE_NO decoder);
extern HDI_STATUS HDIStopIEC958AC3AudioXt(DEVICE_NO decoder);

extern HDI_STATUS HDIStartDigitalAudioXt(DEVICE_NO decoder,
                                  DIGITAL_AUDIO_OUTPUT output );
extern HDI_STATUS HDIStopDigitalAudioXt(DEVICE_NO decoder ,
                                  DIGITAL_AUDIO_OUTPUT output);

extern HDI_STATUS HDISetTsBufferInputThresholdXt (RF_FRONT_ENDS front_end,
                                           DEVICE_NO device_no,
                                           ULONG high_threshold,
                                           ULONG low_threshold);
extern HDI_STATUS HDIGetTsBufferLevelXt(RF_FRONT_ENDS front_end,
                                 DEVICE_NO device_no,
                                 ULONG *buffer_level_p);
extern HDI_STATUS HDIGetDeviceSoftwareAddress(void** image_address_p);
extern HDI_STATUS HDIUpdateDeviceSoftware(ULONG device_id,
				   DEVICE_NO device_no,
				   UBYTE* image_p,
				   ULONG  image_size,
				   ULONG  image_version);

extern HDI_STATUS HDISetLNBPower (BOOLEAN bLNBPower);

#ifdef HDI_TT
extern HDI_STATUS CORESetSupportedIRUnits(UBYTE num_supported_irs);
extern void HDSurface_attach(void);
#endif

HDI_STATUS HDISetDemuxInputThresholdXt(DEVICE_NO demux, ULONG high_threshold, ULONG low_threshold)
{
	return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISendDataToDemuxXt(DEVICE_NO demux, UBYTE * data_buffer, ULONG size)
{
	return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetDemuxInputBufferSizeXt(DEVICE_NO demux, ULONG * size)
{
	return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetVideoPTSXt(DEVICE_NO decoder, PTS * video_pts)
{
	return FEATURE_NOT_SUPPORTED;
}
HDI_STATUS HDIGetAudioPTSXt(DEVICE_NO decoder, PTS * audio_pts)
{
	return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIStartIEC958AC3AudioXt(DEVICE_NO decoder)
{
	return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIStopIEC958AC3AudioXt(DEVICE_NO decoder)
{
	return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIStartDigitalAudioXt(DEVICE_NO decoder,
                                  DIGITAL_AUDIO_OUTPUT output )
{
    return FEATURE_NOT_SUPPORTED;
}
HDI_STATUS HDIStopDigitalAudioXt(DEVICE_NO decoder ,
                                  DIGITAL_AUDIO_OUTPUT output)
{
    return FEATURE_NOT_SUPPORTED;
}
HDI_STATUS HDISetTsBufferInputThresholdXt (RF_FRONT_ENDS front_end,
                                           DEVICE_NO device_no,
                                           ULONG high_threshold,
                                           ULONG low_threshold)
{
        return FEATURE_NOT_SUPPORTED;
}
HDI_STATUS HDIGetTsBufferLevelXt(RF_FRONT_ENDS front_end,
                                 DEVICE_NO device_no,
                                 ULONG *buffer_level_p)
{
        return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetDeviceSoftwareAddress(void** image_address_p)
{
    return FEATURE_NOT_SUPPORTED;
}



HDI_STATUS HDIUpdateDeviceSoftware(ULONG device_id,
				   DEVICE_NO device_no,
				   UBYTE* image_p,
				   ULONG  image_size,
				   ULONG  image_version)
{
    return FEATURE_NOT_SUPPORTED;
}


HDI_STATUS HDISetLNBPower (BOOLEAN bLNBPower)
{
    return FEATURE_NOT_SUPPORTED;
}

#ifdef HDI_TT
HDI_STATUS CORESetSupportedIRUnits(UBYTE num_supported_irs)
{
    return OK;
}
void HDSurface_attach(void)
{
	return;
}
#endif
