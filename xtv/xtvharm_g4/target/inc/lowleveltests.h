/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================

\*****************************************************************************/
#ifndef _LOWLEVELTESTS_H_
#define _LOWLEVELTESTS_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

#include "xtvtypes.h"
#include "xtvlite.h"
#include "xtvliteh.h"

typedef enum _LLT_CONNECTION_TYPE {
    LLT_CONNECTION_TYPE_INVALID=0,
    LLT_CONNECTION_TYPE_RECORD,
    LLT_CONNECTION_TYPE_PLAYBACK,
    LLT_CONNECTION_TYPE_LIVE,
        LLT_CONNECTION_TYPE_LIVE_USING_VG_SESSION,
	LLT_CONNECTION_TYPE_STREAMING,
	LLT_CONNECTION_TYPE_OTT,
        LLT_CONNECTION_TYPE_OTT_DRM,
	LLT_CONNECTION_TYPE_NON_TS,
	LLT_CONNECTION_TYPE_DTT,
	LLT_CONNECTION_TYPE_DTT_RECORD,
	LLT_CONNECTION_TYPE_DTT_PLAYBACK,
	LLT_CONNECTION_TYPE_UDP_MULTICAST_STREAMING,
	LLT_CONNECTION_TYPE_SMOOTH_STREAMING_VOD,
	LLT_CONNECTION_TYPE_LIVE_ON_CLIENT
} LLT_CONNECTION_TYPE;

typedef enum _LLT_TEST_STATUS {
    E_LLT_TEST_STATUS_NOT_RUN,
    E_LLT_TEST_STATUS_RUNNING,
    E_LLT_TEST_STATUS_PASSED,
    E_LLT_TEST_STATUS_WARNING,
    E_LLT_TEST_STATUS_FAILED,
    E_LLT_TEST_STATUS_TO_RESUME
} LLT_TEST_STATUS;

typedef void (*LLT_TEST)(void);

typedef struct _LLT_TEST_DATA {
    LLT_TEST func;
    LLT_TEST_STATUS result;
    char * name;
} LLT_TEST_DATA;

void            LLT_Init(void);
void            LLT_Task(void *v);

char *			GetXconType(int type);
XSTATUS         LLT_StartRecord(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG tuner, XL_STREAM_CONFIG * streamConfig, char *filename);
XSTATUS         LLT_StopRecord(XCONNECTION xcon);
XSTATUS         LLT_StartPlay(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XL_STREAM_CONFIG * streamConfig, char *filename, XLONG position, XH_SEEK_MODE mode, XLONG speed);
XSTATUS         LLT_StopPlay(XCONNECTION xcon);
XSTATUS         LLT_Seek(XCONNECTION xcon, XLONG position, XH_SEEK_MODE mode);
XSTATUS         LLT_GetPosition(XCONNECTION xcon, XULONG * position);
//XSTATUS         LLT_SetPosition_OTT(XCONNECTION xcon, MS_POSITION position, XBOOL bstartDecoders);
XSTATUS         LLT_SetSpeed(XCONNECTION xcon, XLONG speed);
XSTATUS         LLT_StartLive(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XULONG tuner, XL_STREAM_CONFIG * streamConfig);
XSTATUS         LLT_StopLive(XCONNECTION xcon);
XSTATUS         LLT_StartLive_OTT(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XL_STREAM_CONFIG * streamConfig,char *url, XLONG position, XH_SEEK_MODE mode, XLONG speed);
XSTATUS         LLT_StopLive_OTT(XCONNECTION xcon);
XSTATUS         LLT_StartPlay_NET(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XL_STREAM_CONFIG * streamConfig,char *url, XLONG position, XH_SEEK_MODE mode, XLONG speed);
XSTATUS         LLT_StopPlay_NET(XCONNECTION xcon);
XSTATUS         LLT_Start_NON_TS(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XL_STREAM_CONFIG * streamConfig,char *url, XLONG position, XH_SEEK_MODE mode, XLONG speed);
XSTATUS         LLT_Stop_NON_TS(XCONNECTION xcon);
XSTATUS         LLT_StopDTTLive(XCONNECTION xcon);
        
XSTATUS         LLT_StartDTTLive(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XULONG tuner, XL_STREAM_CONFIG * streamConfig, DTTV_MODULATION_PARAMS *DTT_streamConfig);
XSTATUS         LLT_StartRecord_DTT(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG tuner, XL_STREAM_CONFIG * streamConfig, char *filename, DTTV_MODULATION_PARAMS *DTT_streamConfig);
XSTATUS         LLT_StopRecord_DTT(XCONNECTION xcon);

XSTATUS         LLT_StartPlay_UDP(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XL_STREAM_CONFIG * streamConfig,char *url, XLONG position, XH_SEEK_MODE mode, XLONG speed);
XSTATUS         LLT_StopPlay_UDP(XCONNECTION xcon);
#ifdef LLT_DRM_OTT 
XSTATUS         LLT_StartLive_OTT_DRM(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XL_STREAM_CONFIG * streamConfig,char *url,char *asset_id, XLONG position, XH_SEEK_MODE mode, XLONG speed); 
XSTATUS         LLT_StopLive_OTT_DRM(XCONNECTION xcon);
XSTATUS         LLT_StartLive_Using_VG_SESSION(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XULONG tuner, XL_STREAM_CONFIG * streamConfig,unsigned short network_id,unsigned short service_id,unsigned short CAS_ID);
XSTATUS         LLT_StopLive_Using_VG_SESSION(XCONNECTION xcon);
#endif
XSTATUS         LLT_GetStreamConfig(char *streamName, XL_STREAM_CONFIG * streamConfig);
XSTATUS         LLT_GetProgramDescriptor(char *streamName, char *channelName, XH_PROGRAM_DESCRIPTOR * programDescriptor);

XSTATUS         LLT_GetDevices(LLT_CONNECTION_TYPE type, int idx, XCONNECTION * xcon, XULONG * tuner, XULONG * demux, XULONG *decoder);

/* Not implemented -- API needs to be finalized */
XSTATUS         LLT_GetProgramDescriptorFromStream(XUSHORT pmt_pid, XL_STREAM_CONFIG * streamConfig, XH_PROGRAM_DESCRIPTOR * programDescriptor);


XSTATUS LLT_GetFileLength (char* filename, XI64 *pFileLength);


XSTATUS LLT_StoreTests(char * filename);
XSTATUS LLT_LoadTests(char * filename);
XSTATUS LLT_DeleteTests(char * filename);
XSTATUS LLT_SetResume(LLT_TEST test);
XSTATUS LLT_ClearResume(void);
XSTATUS LLT_GetNextTest(LLT_TEST * test);
XSTATUS LLT_SetTestResult(LLT_TEST test, LLT_TEST_STATUS result);
void LLT_Reboot(void);
void LLT_PrintTestStatus(void);

XSTATUS LLT_StartGatewayLive(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG tuner, XL_STREAM_CONFIG * streamConfig, char *filename,int socdesc);

XSTATUS LLT_StopGatewayLive(XCONNECTION xcon);
XSTATUS LLT_StartMGWClientLive(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG tuner,XULONG decoder, XL_STREAM_CONFIG * streamConfig,int socdesc);
XSTATUS LLT_StopMGWClientLive(XCONNECTION xcon);


#ifdef __cplusplus
extern }
#endif /* __cplusplus */

#endif /* _LOWLEVELTESTS_H_ */ 
