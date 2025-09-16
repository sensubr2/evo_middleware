#ifndef __CHANNEL_INFO_H__
#define __CHANNEL_INFO_H__
#include <stdio.h>
#include <stdint.h>
#include <nds_devices.h>
#include <audiodecoder.h>
#include <videodecoder.h>

#define QAM_CHANNELS    // Comment out for only ATSC channels
#define DVB_CHANNELS

#define ATSC_MODULATION     (0)
#define QAM_64_MODULATION   (1)
#define QPSK_MODULATION     (2)

#define MODULATOR_1_TUNING_INFO \
	.frequency = (1699000), \
	.modulation = (QPSK_MODULATION), \
	.tunerType = 0

#define MODULATOR_2_TUNING_INFO \
	.frequency = (442000), \
	.modulation = (QAM_64_MODULATION), \
	.tunerType = 1

#define MODULATOR_3_TUNING_INFO \
	.frequency = (532000), \
	.modulation = (QAM_64_MODULATION), \
	.tunerType = 1

#define MODULATOR_4_TUNING_INFO \
	.frequency = (430000), \
	.modulation = (QAM_64_MODULATION), \
	.tunerType = 1

#define NUMBER_OF_CHANNELS (gTotalchannelCount)

typedef struct {
	char        *name ;
	uint32_t    frequency;
	uint32_t    symbolRate;
	uint32_t    videoPid;
	uint32_t    audioPid;
	uint32_t    modulation;
	uint32_t    pcrPid;
	uint32_t    tunerType;
	uint32_t    audType;
	uint32_t    vidType;
} ChannelInfo;

extern int gTotalchannelCount;
extern ChannelInfo  channelTuningInfo[];

extern void ShowChannelList(void);

#endif /* __CHANNEL_INFO_H__ */

