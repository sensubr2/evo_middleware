/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description: 
  ~~~~~~~~~~~~


  =======================================
\*****************************************************************************/


/*===========================================================================*/

#ifndef _NDS_CDL_BASICSERVICES_H_
#define _NDS_CDL_BASICSERVICES_H_

/* Open a CDI decvice */
int CDL_openDevice(char* cdiDeviceEntry,int *cdiDeviceHandle);

/* Open a CDI decvice - indexed*/
int CDL_openDevice_indexed(int mediaConnection,int CDL_DeviceType,int index1,int *cdiDeviceHandle);

/* Close a CDI decvice */
int CDL_closeDevice(int cdiDeviceHandle);

/* Close a CDI decvice - indexed*/
int CDL_closeDevice_indexed(int mediaConnection,int CDL_DeviceType,int index1);

/* Attach TS Chanel to TUNER */
int CDL_Attach_TSChanel_Tuner(int mediaConnection, int  cdiDeviceHandle,char* cdiDeviceEntry);

/* Attach TS channel to Input buffer (chunk input) */
int CDL_Attach_TSChannel_InputBuffer(int mediaConnection);

/* Configure TS Channel */
int CDL_Set_TSChannel_TSMode(int mediaConnection);

/* */
int CDL_Attach_Remux_OutputBuffer(int mediaConnection);

/* Configure the remux */
int CDL_Set_Remux_normal(int mediaConnection);

/* */
int CDL_Set_Demux_Remux_addAllPids(int mediaConnection);

/* */
int CDL_Start_All_Demux_ElementryFilter(int mediaConnection);

/* */
int CDL_Stop_Demux_ElementryFilter(int mediaConnection);

/* */
int CDL_Start_Demux_ClockFilter(int mediaConnection);

/* */
int CDL_Stop_Demux_ClockFilter(int mediaConnection);

/* */
int CDL_Set_VideoDecoder_SpeedNormal(int mediaConnection);

/* */
int CDL_Set_VideoDecoder_Speed(int mediaConnection);

/* Start the Video decoder */
int CDL_Start_VideoDecoder(int mediaConnection,int cdiDeviceHandle);

/* Stop the Video decoder */
int CDL_Stop_VideoDecoder(int mediaConnection);

/* Start the Video decoder */
int CDL_Start_AudioDecoder(int mediaConnection,int cdiDeviceHandle);

/* Stop the Video decoder */
int CDL_Stop_AudioDecoder(int mediaConnection);

/* Power on the LNB */
int CDL_Set_LNB_On(int mediaConnection);

/* Power off the LNB */
int CDL_Set_LNB_Off(int mediaConnection);

/* attach tuner to LNB */
int CDL_Attach_Tuner_LNB(int tuner_handle, int lnb_id);

/* attach tuner to LNB */
int CDL_Set_LNB(int mediaConnection, int lnb_handle);

/* Configure Tuner - Tune */
int CDL_Set_Tuner_Tune(int mediaConnection,int cdiDeviceHandle);

 /* set Demux TS mode */
int CDL_Set_Demux_TSMode(int mediaConnection,int cdiDeviceHandle);

/* attach All TPID Filter to TS channel */
int CDL_Attach_All_TPIDFilter_TSChannel(int mediaConnection);

/* set All TPIDFilter - PID to filter */
int CDL_Set_All_TPIDFilter_SetPid(int mediaConnection,int cdiDeviceHandle,int cdiDeviceID);

/* Attach All Elementry Filters (Video or Audio Pids only) to TPIDFilters  */
int CDL_Attach_All_ElemetnryFilter_TPIDFilter_AV(int mediaConnection);

/* Set All Video Pids to ElemetryFilters */
int CDL_Set_All_ElemetryFilters_VideoPids(int mediaConnection);

/* Set All audio Pids to ElemetryFilters */
int CDL_Set_All_ElemetryFilters_AudioPids(int mediaConnection);

/* connect clock filter to clock sync device */
int CDL_Attach_ClockFilter_SyncDevice(int mediaConnection);

/* Attach ClockFilter (PCR Pid) to TPID filter*/
int CDL_Attach_ClockFilter_TPIDfilter(int mediaConnection);

/* connect clock filter to clock sync device */
int CDL_Attach_Demux_Remux_TSChannel(int mediaConnection);

/* connect Video Decoder to Clock Sync*/
int CDL_Attach_VideoDecoder_ClockSync(int mediaConnection, int cdiDeviceHandle, int  cdiDeviceID);

/* connect Video Decoder to Clock Sync*/
int CDL_Attach_AudioDecoder_ClockSync(int mediaConnection, int cdiDeviceHandle, int  cdiDeviceID);

/* connect CLOCK_SYNC to clock filter */
int CDL_Attach_ClockSync_ClockFilter(int mediaConnection);

/* connect CLOCK_SYNC to video decoder */
int CDL_Attach_ClockSync_VideoDecoder(int mediaConnection, int cdiDeviceHandle, char* cdiDeviceEntry);

/* connect DEVICE_SURFACE to video decoder */
int CDL_Attach_Surface_VideoDecoder(int mediaConnection, int cdiDeviceHandle,char* cdiDeviceEntry);

/* configure surface */
int CDL_Set_Surface(int mediaConnection,int cdiDeviceHandle);

/* Attach viewport */
int CDL_Attach_Viewport_Surface(int mediaConnection);

/* configure viewport */
int CDL_Set_Viewport_Coding(int mediaConnection);

/* Attach viewport - Set Alpha */
int CDL_Set_Viewport_Alpha(int mediaConnection);

/* configure blender */
int CDL_Set_Blender(int mediaConnection);

/* set Blender Z-List */
int CDL_Set_Blender_Zlist(int mediaConnection);

/* set Blender Z-List */
int CDL_Set_Blender_Zlist_EX(int mediaConnection);

/* Set_Audio Mixer (for spinto) */
int CDL_Set_AudioMixer(int mediaConnection);

/* configure CDL_DEVICE_DENC */
int CDL_Set_DencArgs(int mediaConnection);

/* Attach Denc to */
int CDL_Attach_Denc_blender(int mediaConnection);

/* Attach Denc to */
int CDL_Set_Denc_index(int mediaConnection);

/* onfigure CDL_DEVICE_HDDAC */
int CDL_Set_HDDAC(int mediaConnection);

/* configure AUDIO OUTPUT Speakers - only on SpinTo*/
int CDL_Set_AudioOutput_Speakers(int mediaConnection);

/* Attach AUDIO OUTPUT to decoder*/
int CDL_Attach_AudioOutput_AudioDecoder(int mediaConnection);

/* Attach AUDIO OUTPUT to audio mixer*/
int CDL_Attach_AudioOutput_AudioMixer(int mediaConnection);

/* configure SPDIF (dont know why this is always configured) */
int CDL_Attach_SPDIF_AudioDecoder(int mediaConnection);

/* configure SPDIF (dont know why this is always configured) */
int CDL_Attach_SPDIF_AudioDecoder_AudioMixer(int mediaConnection);

/* configure SPDIF (dont know why this is always configured) */
int CDL_Set_SPDIF(int mediaConnection);

/* Attach HDMI AudioMixer */
int CDL_Attach_HDMI_AudioMixer(int mediaConnection);

/* Attach HDMI  */
int CDL_Attach_HDMI_none(int mediaConnection);

/* Config HDMI  */
int CDL_Set_HDMI_Resolution(int mediaConnection);

/* Config HDMI  */
int CDL_Set_HDMI_AudioMode(int mediaConnection);

/* Config HDMI  */
int CDL_Set_HDMI_StartAV(int mediaConnection);

/* */
int CDL_Set_AudioDecoder(int mediaConnection, int cdiDeviceHandle);

/* */
int CDL_Set_VideoDecoder(int mediaConnection, int cdiDeviceHandle);


/* added by danny */
int CDL_GetCaps_LNB(int mediaConnection);

int CDL_GetCaps_TunerMode(int mediaConnection, int tuner_handle);

int CDL_GetCaps_TunerCaps(int mediaConnection);

int CDL_Print_TunerCaps(int mediaConnection);

int CDL_GetCaps_TunerGetScanCaps(int mediaConnection);

int CDL_Set_TunerScanConfigure(int mediaConnection);



/*   */






















#endif /* _NDS_CDL_BASICSERVICES_H_ */
