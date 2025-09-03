
#ifndef DRVDEMUX_H
#define DRVDEMUX_H

extern HDI_STATUS DeallocateDemuxResource(DEVICE_NO demux_no);

extern int Demux_StartStopAudioElementryFilter(XCONNECTION xconn,unsigned char start);
extern int Demux_StartStopVideoElementryFilter(XCONNECTION xconn ,unsigned char start);


/* Interface for Mediastreamer should be clearly defined in dedicated header file for MS. */
int SHIM_Mute(XCONNECTION xconn,int mutecontrol);

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
extern bool SHIM_SWTSP_IsBaselineSwitchEnabled (void);
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

#endif


