/********
*********************************************************************\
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

#include <stdio.h>
#include <string.h>
#include "CDL_Debug.h"
#include "CDL_ParameterBag.h"
#include "CDL_DeviceManager.h"
#include "pmt.h"


/* private method */
int PrintPidList(int mediaConnection);



/* struct that define all possible parameters */
typedef struct ParamBag_
{
    int 		TRANSPORT;
    int 		SPEED;
    int 		LNB_POLARISATION;
    int 		LNB_BAND;
    int 		FEC;
    int 		TUNER_MODULATION;
    int 		TUNER_INVERSION;
    int 		TUNER_ROLL_OFF;
    int 		TUNER_FREQUENCY;
    int 		TUNER_SYMBOL_RATE;
    int 		VIDEO_CODING;
    int 		AUDIO_CODING;
    int 		ELEMENTRY_CODING;
    int 		STREAM_FORMAT;
    PidList 		PIDS_LIST;
    TEST_PMT_DATA 	PMT;
    cdlTunerCaps 	TUNER_CAPS;
} ParamBag;



/* main Global Array that save all parameters per 'MediaConnection' */
ParamBag ParamBagArray[MAX_MEDIA_CONNECTION];


/* Set  parameters operation - insert parameter into the Bag*/
int CDL_SetParam(int mediaConnection,int CDL_ParamID,void *param)
{
    if (param == NULL)
    {
	CDL_TRACE(CDL_ERR,"CDL_SetParam() failed, param = NULL");
	return 1;
    }

    switch(CDL_ParamID)
    {
	case CDL_PARAM_PMT:
	    memcpy((void*)&ParamBagArray[mediaConnection].PMT,
		   param,
		   sizeof(TEST_PMT_DATA));
	    break;
	    
	case CDL_PARAM_TRANSPORT:
	    ParamBagArray[mediaConnection].TRANSPORT = (int)param;
	    CDL_TRACE(CDL_NORM,"CDL_SetParam(mCon = %d) Set Transport = %d ",mediaConnection,(int)param);
	    break;	
	case CDL_PARAM_SPEED:
	    ParamBagArray[mediaConnection].SPEED = (int)param;
	    CDL_TRACE(CDL_NORM,"CDL_SetParam(mCon = %d) Set Speed = %d ",mediaConnection,(int)param);
	    break;
	case CDL_PARAM_LNB_POLARISATION:
	    ParamBagArray[mediaConnection].LNB_POLARISATION = (int)param;
	    CDL_TRACE(CDL_NORM,"CDL_SetParam(mCon = %d) Set LNB Polarisation = %d ",mediaConnection,(int)param);
	    break;
	case CDL_PARAM_LNB_BAND:
	    ParamBagArray[mediaConnection].LNB_BAND = (int)param;
	    CDL_TRACE(CDL_NORM,"CDL_SetParam(mCon = %d) Set LNB Band = %d ",mediaConnection,(int)param);
	    break;
	case CDL_PARAM_FEC:
	    ParamBagArray[mediaConnection].FEC = (int)param;
	    CDL_TRACE(CDL_NORM,"CDL_SetParam(mCon = %d) Set FEC = %d ",mediaConnection,(int)param);
	    break;
	case CDL_PARAM_TUNER_MODULATION:
	    ParamBagArray[mediaConnection].TUNER_MODULATION = (int)param;
	    CDL_TRACE(CDL_NORM,"CDL_SetParam(mCon = %d) Set Tuner Modulation = %d ",mediaConnection,(int)param);
	    break;
	case CDL_PARAM_TUNER_INVERSION:
	    ParamBagArray[mediaConnection].TUNER_INVERSION = (int)param;
	    CDL_TRACE(CDL_NORM,"CDL_SetParam(mCon = %d) Set Tuner Inveraion = %d ",mediaConnection,(int)param);
	    break;
	case CDL_PARAM_TUNER_ROLL_OFF:
	    ParamBagArray[mediaConnection].TUNER_ROLL_OFF = (int)param;
	    CDL_TRACE(CDL_NORM,"CDL_SetParam(mCon = %d) Set Tuner Roll Off = %d ",mediaConnection,(int)param);
	    break;
	case CDL_PARAM_TUNER_FREQUENCY:
	    ParamBagArray[mediaConnection].TUNER_FREQUENCY = (int)param;
	    CDL_TRACE(CDL_NORM,"CDL_SetParam(mCon = %d) Set Tuner Frequency = %d ",mediaConnection,(int)param);
	    break;
	case CDL_PARAM_TUNER_SYMBOL_RATE:
	    ParamBagArray[mediaConnection].TUNER_SYMBOL_RATE = (int)param;
	    CDL_TRACE(CDL_NORM,"CDL_SetParam(mCon = %d) Set Tuner Symbol Rate = %d ",mediaConnection,(int)param);
	    break;
	case CDL_PARAM_VIDEO_CODING:
	    ParamBagArray[mediaConnection].VIDEO_CODING = (int)param;
	    CDL_TRACE(CDL_NORM,"CDL_SetParam(mCon = %d) Set Video Coding = %d ",mediaConnection,(int)param);
	    break;
	case CDL_PARAM_AUDIO_CODING:
	    ParamBagArray[mediaConnection].AUDIO_CODING = (int)param;
	    CDL_TRACE(CDL_NORM,"CDL_SetParam(mCon = %d) Set Audio Coding = %d ",mediaConnection,(int)param);
	    break;
	case CDL_PARAM_ELEMENTRY_CODING:
	    ParamBagArray[mediaConnection].ELEMENTRY_CODING = (int)param;
	    CDL_TRACE(CDL_NORM,"CDL_SetParam(mCon = %d) Set Elementry Coding = %d ",mediaConnection,(int)param);
	    break;
	case CDL_PARAM_PIDS_LIST:
	    memcpy((void*)&ParamBagArray[mediaConnection].PIDS_LIST,param,sizeof(PidList));
	    CDL_TRACE(CDL_NORM,"CDL_SetParam(mCon = %d) Set Pids List... ",mediaConnection);
	    /* Print pid list */
	    PrintPidList(mediaConnection);			
	    break;

	case CDL_PARAM_TUNER_CAPS:
	    memcpy((void*)&ParamBagArray[mediaConnection].TUNER_CAPS,param,sizeof(cdlTunerCaps));
	    CDL_TRACE(CDL_NORM,"CDL_SetParam(mCon = %d) Set Tuner Caps = %d ",mediaConnection,(int)param);
	    break;

	case CDL_PARAM_STREAM_FORMAT:
	    ParamBagArray[mediaConnection].STREAM_FORMAT = (int)param;
	    CDL_TRACE(CDL_NORM,"CDL_SetParam(mCon = %d) Set Stream Format = %d ",mediaConnection,(int)param);
	    break;

	default:
	    CDL_TRACE(CDL_ERR,"CDL_SetParam() failed, param = %d, not define",CDL_ParamID);
	    return 1;
    }
    return 0;
}

/* Get parameters operation - extract parameter from the Bag*/
int CDL_GetParam(int mediaConnection,int CDL_ParamID,void** param)
{
    if (param == NULL)
    {
	CDL_TRACE(CDL_ERR,"CDL_GetParam() failed, param = NULL");
	return 1;
    }

    switch(CDL_ParamID)
    {
	case CDL_PARAM_PMT:
	    *param = (void*)(&ParamBagArray[mediaConnection].PMT);
	    break;
	case CDL_PARAM_TRANSPORT:
	    *param = (void*)ParamBagArray[mediaConnection].TRANSPORT;
	    break;	
	case CDL_PARAM_SPEED:
	    *param = (void*)ParamBagArray[mediaConnection].SPEED;
	    break;
	case CDL_PARAM_LNB_POLARISATION:
	    *param = (void*)ParamBagArray[mediaConnection].LNB_POLARISATION;
	    break;
	case CDL_PARAM_LNB_BAND:
	    *param = (void*)ParamBagArray[mediaConnection].LNB_BAND;
	    break;
	case CDL_PARAM_FEC:
	    *param = (void*)ParamBagArray[mediaConnection].FEC;
	    break;
	case CDL_PARAM_TUNER_MODULATION:
	    *param = (void*)ParamBagArray[mediaConnection].TUNER_MODULATION;
	    break;
	case CDL_PARAM_TUNER_INVERSION:
	    *param = (void*)ParamBagArray[mediaConnection].TUNER_INVERSION;
	    break;
	case CDL_PARAM_TUNER_ROLL_OFF:
	    *param = (void*)ParamBagArray[mediaConnection].TUNER_ROLL_OFF;
	    break;
	case CDL_PARAM_TUNER_FREQUENCY:
	    *param = (void*)ParamBagArray[mediaConnection].TUNER_FREQUENCY;
	    break;
	case CDL_PARAM_TUNER_SYMBOL_RATE:
	    *param = (void*)ParamBagArray[mediaConnection].TUNER_SYMBOL_RATE;
	    break;
	case CDL_PARAM_VIDEO_CODING:
	    *param = (void*)ParamBagArray[mediaConnection].VIDEO_CODING;
	    break;
	case CDL_PARAM_AUDIO_CODING:
	    *param = (void*)ParamBagArray[mediaConnection].AUDIO_CODING;
	    break;
	case CDL_PARAM_ELEMENTRY_CODING:
	    *param = (void*)ParamBagArray[mediaConnection].ELEMENTRY_CODING;
	    break;
	case CDL_PARAM_PIDS_LIST:
	    memcpy(param,(void*)&(ParamBagArray[mediaConnection].PIDS_LIST),sizeof(PidList));
	    break;
	case CDL_PARAM_TUNER_CAPS:
	    memcpy(param,(void*)&ParamBagArray[mediaConnection].TUNER_CAPS,sizeof(cdlTunerCaps));
	    break;
	case CDL_PARAM_STREAM_FORMAT:
	    *param = (void*)ParamBagArray[mediaConnection].STREAM_FORMAT;
	    break;
	default:
	    CDL_TRACE(CDL_ERR,"CDL_GetParam() failed, param = %d, not define",CDL_ParamID);
	    return 1;
    }
    return 0;
}




/* Internal - just for debugging */
int PrintPidList(int mediaConnection)
{
    int i=0;

    if (ParamBagArray[mediaConnection].PIDS_LIST.Count > CDL_MAX_PIDS)
    {
	CDL_TRACE(CDL_ERR,"Pid List count (%d) is bigger than CDL_MAX_PIDS (%d)",ParamBagArray[mediaConnection].PIDS_LIST.Count,CDL_MAX_PIDS);
	return 1;
    }

    CDL_TRACE(CDL_NORM,"Pid List Table for mCon %d",mediaConnection);
    CDL_TRACE(CDL_NORM,"---------------------------",mediaConnection);

    for (i=0;i<ParamBagArray[mediaConnection].PIDS_LIST.Count;i++)
    {
	CDL_TRACE(CDL_NORM,"%d) Pid - 0x%X, Type - %d",
		  i,
		  ParamBagArray[mediaConnection].PIDS_LIST.Pids[i].Value,
		  ParamBagArray[mediaConnection].PIDS_LIST.Pids[i].Type);
    }
    CDL_TRACE(CDL_NORM,"---------------------------",mediaConnection);

    return 0;
}



