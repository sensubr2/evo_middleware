#include "channel_info.h"

#ifdef STBS_PROBLEMS
ChannelInfo  channelTuningInfo[1];
#else
ChannelInfo  channelTuningInfo[] = {
#if defined(QAM_CHANNELS)
	{ /* Bitrate on QAM: 26,970,000 */
		.name = "NDS: FRANCE LipSync 1:",
		MODULATOR_3_TUNING_INFO,
		.symbolRate = 5056875,
		.videoPid   = 0x0064,
		.audioPid   = 0x0065,
		.pcrPid     = 0x0064,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{ /* Bitrate on QAM: 26,970,000 */
		.name = "NDS: FRANCE LipSync 2:",
		MODULATOR_3_TUNING_INFO,
		.symbolRate = 5056875,
		.videoPid   = 0x012C,
		.audioPid   = 0x012D,
		.pcrPid     = 0x012C,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "Closed Caption 1",
		MODULATOR_2_TUNING_INFO,
		.symbolRate = 3448157,
		.videoPid   = 0x0021,
		.audioPid   = 0x0024,
		.pcrPid     = 0x0021,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "NDS: FRANCE OCAP 1: 0x0064(MPEG-2, 704x480i 29.97FPS 4:3) 0x0065(MPEG-2, 44.1Khz, 192Kbps Stereo) 0x0064",
		MODULATOR_3_TUNING_INFO,
		.symbolRate = 5056875,
		.videoPid   = 0x0064,
		.audioPid   = 0x0065,
		.pcrPid     = 0x0064,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "NDS: FRANCE OCAP 2: 0x00C8(MPEG-2, 704x480i 29.97FPS 4:3) 0x00C9(MPEG-2, 44.1Khz, 192Kbps Stereo) 0x00C8",
		MODULATOR_3_TUNING_INFO,
		.symbolRate = 5056875,
		.videoPid   = 0x00C8,
		.audioPid   = 0x00C9,
		.pcrPid     = 0x00C8,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "NDS: FRANCE OCAP 3: 0x012C(MPEG-2, 704x480i 29.97FPS 4:3) 0x012D(MPEG-2, 44.1Khz, 192Kbps Stereo) 0x012C",
		MODULATOR_3_TUNING_INFO,
		.symbolRate = 5056875,
		.videoPid   = 0x012C,
		.audioPid   = 0x012D,
		.pcrPid     = 0x012C,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "NDS: FRANCE OCAP 4: 0x0190(MPEG-2, 704x480i 29.97FPS 4:3) 0x0191(MPEG-2, 44.1Khz, 192Kbps Stereo) 0x0190",
		MODULATOR_3_TUNING_INFO,
		.symbolRate = 5056875,
		.videoPid   = 0x0190,
		.audioPid   = 0x0191,
		.pcrPid     = 0x0190,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "NDS: FRANCE OCAP 5: 0x01F4(MPEG-2, 704x480i 29.97FPS 4:3) 0x01F5(MPEG-2, 44.1Khz, 192Kbps Stereo) 0x01F4",
		MODULATOR_3_TUNING_INFO,
		.symbolRate = 5056875,
		.videoPid   = 0x01F4,
		.audioPid   = 0x01F5,
		.pcrPid     = 0x01F4,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "NDS: Lost Without a Kiss: 0x003C(AVC, 1280x720) 0x0100(AC3, 48Khz, 2/0) 0x1FFE",
		MODULATOR_2_TUNING_INFO,
		.symbolRate = 2250000,
		.videoPid   = 0x003C,
		.audioPid   = 0x0100,
		.pcrPid     = 0x1FFE,
		.audType    = AUDIO_DECODER_ENCODED_AC3,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC
	},

	{
		.name = "NDS: Lost Without a Kiss: 0x003C(AVC, 1280x720) 0x0101(MPEG-2 Layer III, 48Khz, Stereo) 0x1FFE",
		MODULATOR_2_TUNING_INFO,
		.symbolRate = 2250000,
		.videoPid   = 0x003C,
		.audioPid   = 0x0101,
		.pcrPid     = 0x1FFE,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC
	},
	{
		.name = "Jurassic Park",
		MODULATOR_2_TUNING_INFO,
		.symbolRate = 5056900,
		.videoPid   = 0x0021,
		.audioPid   = 0x0024,
		.pcrPid     = 0x0021,
		.audType    = AUDIO_DECODER_ENCODED_AC3,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "South Carolina",
		MODULATOR_3_TUNING_INFO,
		.symbolRate = 5056900,
		.videoPid   = 0x0031,
		.audioPid   = 0x0034,
		.pcrPid     = 0x0031,
		.audType    = AUDIO_DECODER_ENCODED_AC3,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "Japan Video(9Mbps 704x408p 59.94FPS 16:9AR) Audio(256Kbps AC3 2/0LR)",
		MODULATOR_4_TUNING_INFO,
		.symbolRate = 5056941,
		.videoPid   = 0x0011,
		.audioPid   = 0x0014,
		.pcrPid     = 0x0011,
		.audType    = AUDIO_DECODER_ENCODED_AC3,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "Colorado",
		MODULATOR_2_TUNING_INFO,
		.symbolRate = 5056941,
		.videoPid   = 0x0011,
		.audioPid   = 0x0014,
		.pcrPid     = 0x0011,
		.audType    = AUDIO_DECODER_ENCODED_AC3,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
#endif /* QAM_CHANNELS */

#if defined (DVB_CHANNELS)
	{
		.name = "NDS: Basic Rasp Indexer: 0x10, 0x11, 0x10",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 27500003,
		.videoPid   = 0x0010,
		.audioPid   = 0x0011,
		.pcrPid     = 0x0010,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "NDS: Basic Rasp Indexer: 0x20, 0x21, 0x20",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 27500003,
		.videoPid   = 0x0020,
		.audioPid   = 0x0021,
		.pcrPid     = 0x0020,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "NDS: Basic Rasp Indexer: 0x30, 0x31, 0x30",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 27500003,
		.videoPid   = 0x0030,
		.audioPid   = 0x0031,
		.pcrPid     = 0x0030,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "NDS: Basic Rasp Indexer: 0x40, 0x41, 0x40",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 27500003,
		.videoPid   = 0x0040,
		.audioPid   = 0x0041,
		.pcrPid     = 0x0040,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "NDS: Advanced Rasp Indexer: 0x50, 0x51, 0x80 Video(1920x1080i 25FPS 16:9 27Mbps) Audio(MPEG1-II 48Khz 256Kbps)",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 27500003,
		.videoPid   = 0x0050,
		.audioPid   = 0x0051,
		.pcrPid     = 0x0080,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},

	{
		.name = "NDS: Lost Without a Kiss: 0x003C(AVC, 1280x720) 0x0100(AC3, 48Khz, 2/0) 0x1FFE",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 9765957,
		.videoPid   = 0x003C,
		.audioPid   = 0x0100,
		.pcrPid     = 0x1FFE,
		.audType    = AUDIO_DECODER_ENCODED_AC3,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC
	},

	{
		.name = "NDS: Lost Without a Kiss: 0x003C(AVC, 1280x720) 0x0101(MPEG-2 Layer III, 48Khz, Stereo) 0x1FFE",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 9765957,
		.videoPid   = 0x003C,
		.audioPid   = 0x0101,
		.pcrPid     = 0x1FFE,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC
	},

	{
		.name = "NDS: SD_MPEG2 auvts_sat_2.2",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 27500000,
		.videoPid   = 120,
		.audioPid   = 121,
		.pcrPid     = 120,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "NDS: HD stream : LWAK-720p60",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 26042553,
		.videoPid   = 4112,
		.audioPid   = 4114,
		.pcrPid     = 4112,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC
	},
	{
		.name = "NDS: HD_AVC 1920x1088",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 27500003,
		.videoPid   = 0x0200,
		.audioPid   = 0x028A,
		.pcrPid     = 0x0080,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC
	},

	{ /* Stream Name : HD-10-minutes.ts */
		.name = "NDS: HD 101 (TF1): Video(1920x1088 AVC 25FPS) Audio(Stereo, 48Khz, MPEG2-II)",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 27500003,
		.videoPid   = 0x0200,
		.audioPid   = 0x028A,
		.pcrPid     = 0x0080,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC
	},

	{ /* Stream Name : HD-10-minutes.ts */
		.name = "NDS: HD 102 (Discovery): Video(528x576i MPEG2 25FPS 4:3) Audio(Stereo, 48Khz, MPEG1-II)",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 27500003,
		.videoPid   = 0x0901,
		.audioPid   = 0x0902,
		.pcrPid     = 0x0901,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{ /* Stream Name : HD-Short.ts */
		.name = "NDS: HD Short (TPS1 or HD Channel1): Video(1920x1080i MPEG-2 25FPS 16:9 13Mbps) Audio(Stereo, 48Khz, MPEG1-II)",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 27500003,
		.videoPid   = 0x0201,
		.audioPid   = 0x0295,
		.pcrPid     = 0x0081,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{ /* Stream Name : HD-Short.ts */
		.name = "NDS: HD Short (TPS2 or HD Channel2): Video(1920x1080i MPEG-2 25FPS 16:9 10Mbps) Audio(Stereo, 48Khz, MPEG1-II)",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 27500003,
		.videoPid   = 0x0901,
		.audioPid   = 0x0903,
		.pcrPid     = 0x0902,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "NDS: FRANCE OCAP 1: 0x0064(MPEG-2, 704x480i 29.97FPS 4:3) 0x0065(MPEG-2, 44.1Khz, 192Kbps Stereo) 0x0064",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 21948989,
		.videoPid   = 0x0064,
		.audioPid   = 0x0065,
		.pcrPid     = 0x0064,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "NDS: FRANCE OCAP 2: 0x00C8(MPEG-2, 704x480i 29.97FPS 4:3) 0x00C9(MPEG-2, 44.1Khz, 192Kbps Stereo) 0x00C8",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 21948989,
		.videoPid   = 0x00C8,
		.audioPid   = 0x00C9,
		.pcrPid     = 0x00C8,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "NDS: FRANCE OCAP 3: 0x012C(MPEG-2, 704x480i 29.97FPS 4:3) 0x012D(MPEG-2, 44.1Khz, 192Kbps Stereo) 0x012C",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 21948989,
		.videoPid   = 0x012C,
		.audioPid   = 0x012D,
		.pcrPid     = 0x012C,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "NDS: FRANCE OCAP 4: 0x0190(MPEG-2, 704x480i 29.97FPS 4:3) 0x0191(MPEG-2, 44.1Khz, 192Kbps Stereo) 0x0190",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 21948989,
		.videoPid   = 0x0190,
		.audioPid   = 0x0191,
		.pcrPid     = 0x0190,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},
	{
		.name = "NDS: FRANCE OCAP 5: 0x01F4(MPEG-2, 704x480i 29.97FPS 4:3) 0x01F5(MPEG-2, 44.1Khz, 192Kbps Stereo) 0x01F4",
		MODULATOR_1_TUNING_INFO,
		.symbolRate = 21948989,
		.videoPid   = 0x01F4,
		.audioPid   = 0x01F5,
		.pcrPid     = 0x01F4,
		.audType    = AUDIO_DECODER_ENCODED_MPEG,
		.vidType    = VIDEO_DECODER_ENCODED_FORMAT_MPEG2
	},

#endif /* DVB_CHANNELS */
};
#endif /* else STBS */

int gTotalchannelCount = (sizeof(channelTuningInfo)/sizeof(ChannelInfo));

void ShowChannelList(void)
{
	int         k;

	printf("==================Channel List=====================\n");
	for (k = 0 ; k < NUMBER_OF_CHANNELS ; k++) {
		printf("CH %2d[%4s]: %s\n", k, 
				(channelTuningInfo[k].modulation == QAM_64_MODULATION) ? "QAM" : "QPSK", channelTuningInfo[k].name);
	}
	printf("===================================================\n");
}

