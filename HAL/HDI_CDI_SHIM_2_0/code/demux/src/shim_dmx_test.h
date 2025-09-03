/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_dmx_test.h
*  Author              :  Babu Shanmugam
*  Originated          :  01/09/2008
*
*  Description         :  Demux code
*
*******************************************************************************/

typedef struct {
    int video_pid;
    int audio_pid;
    int pcr_pid;
    int mode;
    uint32_t frequency;
    int fec;
    int inversion;
    int symbolrate;
}CHANNEL_CHANGE_PARAMS;


CHANNEL_CHANGE_PARAMS channel_params[] = {
    {.video_pid = 532, .audio_pid = 632, .pcr_pid = 532, .mode = TUNER_MODE_SAT_DVB_S, .frequency = 1166000, .fec = TUNER_FEC_3_4, .inversion = TUNER_INVERSION_AUTO, .symbolrate = 27500000},
    {.video_pid = 801, .audio_pid = 802, .pcr_pid = 801, .mode = TUNER_MODE_SAT_DVB_S, .frequency = 1166000, .fec = TUNER_FEC_3_4, .inversion = TUNER_INVERSION_AUTO, .symbolrate = 27500000},
    {.video_pid = 512, .audio_pid = 640, .pcr_pid = 512, .mode = TUNER_MODE_SAT_DVB_S, .frequency = 1950000, .fec = TUNER_FEC_3_4, .inversion = TUNER_INVERSION_AUTO, .symbolrate = 27500000}
};
