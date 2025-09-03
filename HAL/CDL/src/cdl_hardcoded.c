#include <stdio.h>
//#include "xcon.h"
//#include "pmt.h"
//#include "cdi_proxy_stub.h"
#include "CDL_BasicServices.h"
#include "CDL_ComplexServices.h"
#include "CDL_DeviceManager.h"
#include "CDL_ParameterBag.h"
#include "CDL_temp.h"
#include "CDL_proxy.h"
#include "CDL_external_api.h"
#include "pmt.h"



void CDL_SetPmt(int  CDL_MediaConnection, const TEST_PMT_DATA *p_pmt)
{
    CDL_SetParam(CDL_MediaConnection, CDL_PARAM_PMT, p_pmt);
}

TEST_PMT_DATA *CDL_GetPmt(int  CDL_MediaConnection)
{
    TEST_PMT_DATA *p_pmt;
    
    if (CDL_GetParam(CDL_MediaConnection, CDL_PARAM_PMT, &p_pmt) != 0)
    {
	return NULL;
    }
    
    return p_pmt;
}

void CDL_setpids(int CDL_MediaConnection, const TEST_PMT_DATA *p_pmt)
{
	PidList  cdlPidList;

	//set_pmt();
	/* Set Pids List structure */
	cdlPidList.Pids[1].Value = p_pmt->v_tpid;
	cdlPidList.Pids[1].Type  = CDL_PID_TYPE_VIDEO;
	cdlPidList.Pids[0].Value = p_pmt->a_tpid;
	cdlPidList.Pids[0].Type  = CDL_PID_TYPE_AUDIO;
	cdlPidList.Count = 2;


	/* Set Parameters for CDL */
	CDL_SetParam(CDL_MediaConnection, CDL_PARAM_PIDS_LIST        ,&cdlPidList);
}

void CDL_setvideoaudio(int CDL_MediaConnection, const TEST_PMT_DATA *p_pmt)
{
	CDL_SetParam(CDL_MediaConnection, CDL_PARAM_TRANSPORT        ,(void*)XL_TRANSPORT_SAT_DVB_S);
	CDL_SetParam(CDL_MediaConnection, CDL_PARAM_ELEMENTRY_CODING ,(void*)XL_ELEMENTRY_MPEG2);//p_pmt->video_type
	CDL_SetParam(CDL_MediaConnection, CDL_PARAM_STREAM_FORMAT    ,(void*)CDL_STREAM_FORMAT_MPEG_PES);
	CDL_SetParam(CDL_MediaConnection, CDL_PARAM_AUDIO_CODING     ,(void*)XL_AUDIO_ENCODING_MPEG);//p_pmt->audio_type
	CDL_SetParam(CDL_MediaConnection, CDL_PARAM_VIDEO_CODING     ,(void*)XL_VIDEO_ENCODING_SD_720x576);
}

void CDL_settuner(int CDL_MediaConnection, CDL_TUNER_PARAM tuner_param)
{

	CDL_SetParam(CDL_MediaConnection, CDL_PARAM_LNB_POLARISATION ,(void*)tuner_param.lnb_polarity);
	CDL_SetParam(CDL_MediaConnection, CDL_PARAM_LNB_BAND         ,(void*)tuner_param.lnb_band);

	CDL_SetParam(CDL_MediaConnection, CDL_PARAM_FEC ,(void*)tuner_param.Fec);
	CDL_SetParam(CDL_MediaConnection, CDL_PARAM_TUNER_MODULATION ,(void*)tuner_param.Modulation);
	CDL_SetParam(CDL_MediaConnection, CDL_PARAM_TUNER_INVERSION  ,(void*)tuner_param.Inversion);
	CDL_SetParam(CDL_MediaConnection, CDL_PARAM_TUNER_ROLL_OFF   ,(void*)tuner_param.RollOff);
	CDL_SetParam(CDL_MediaConnection, CDL_PARAM_TUNER_FREQUENCY  ,(void*)tuner_param.Frequency);
	CDL_SetParam(CDL_MediaConnection, CDL_PARAM_TUNER_SYMBOL_RATE,(void*)tuner_param.SymbolRate);
	CDL_SetParam(CDL_MediaConnection, CDL_PARAM_TRANSPORT        ,(void*)tuner_param.Transport);
	 
}

void CDL_setproxy_videoaudio (int CDL_MediaConnection)
{
	int      cdiDeviceHandle = 0;
	int      cdiDeviceID     = 0;

	CDL_proxy_init(2,2,2,2);

	/* Set CDI Proxy - Video decoder*/
	CDL_GetDeviceHandle(CDL_MediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER, 0,&cdiDeviceHandle);
	CDL_GetDeviceID    (CDL_MediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER, &cdiDeviceID);
	CDL_proxy_setHandle(CDL_DEVICE_VIDEO_DECODER, cdiDeviceID, cdiDeviceHandle);

	/* Set CDI Proxy - Audio decoder*/
	CDL_GetDeviceHandle(CDL_MediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,0,&cdiDeviceHandle);
	CDL_GetDeviceID(CDL_MediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,&cdiDeviceID);
	CDL_proxy_setHandle(CDL_DEVICE_AUDIO_DECODER, cdiDeviceID, cdiDeviceHandle);
}

void CDL_setproxy_remux (int connection_handle)
{
	int      cdiDeviceHandle = 0;
	int      cdiDeviceID     = 0;

	CDL_proxy_init(2,2,2,2);
	CDL_GetDeviceHandle(connection_handle,CDL_DEVICE_TYPE_DEMUX_REMUX, 0,&cdiDeviceHandle);
	CDL_GetDeviceID    (connection_handle,CDL_DEVICE_TYPE_DEMUX_REMUX, &cdiDeviceID);
	CDL_proxy_setHandle(CDL_DEVICE_DEMUX_REMUX, cdiDeviceID, cdiDeviceHandle);

}

