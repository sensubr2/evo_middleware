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
#ifndef _NDS_CDL_PARAMETERSBAG_H_
#define _NDS_CDL_PARAMETERSBAG_H_

/* Max supported PID */
#define CDL_MAX_PIDS 32

/* Define the parameters list types */
enum CDL_ParamType_tag 
{
	CDL_PARAM_PMT,
	CDL_PARAM_TRANSPORT,
	CDL_PARAM_NUM_OF_PIDS,
	CDL_PARAM_PIDS_LIST,
	CDL_PARAM_SPEED,
	CDL_PARAM_LNB_POLARISATION,
	CDL_PARAM_LNB_BAND,
	CDL_PARAM_FEC,
	CDL_PARAM_TUNER_MODULATION,
	CDL_PARAM_TUNER_INVERSION,
	CDL_PARAM_TUNER_ROLL_OFF,
	CDL_PARAM_TUNER_FREQUENCY,
	CDL_PARAM_TUNER_SYMBOL_RATE,
	CDL_PARAM_VIDEO_CODING,
	CDL_PARAM_AUDIO_CODING,
	CDL_PARAM_ELEMENTRY_CODING,
	CDL_PARAM_TUNER_CAPS,
	CDL_PARAM_STREAM_FORMAT,
	CDL_PARAM_LAST
}CDL_ParamType;




/* Set Parameter *
 * 
 * Set new value for specific parameter on the Media Connection Parameter Bug
 *
 * _in_  mediaConnection  - handle to the media connection
 * _in_  CDL_ParamID      - Parameter ID, on of the CDL_ParamType list.
 * _in_  param            - the new value to be set.
 *
 * return  0 - on Success, other on failure 
 */
int CDL_SetParam(int mediaConnection,int CDL_ParamID,void *param);

/* Get Parameter *
 * 
 * Get value form specific parameter on the Media Connection Parameter Bug
 *
 * _in_  mediaConnection  - handle to the media connection
 * _in_  CDL_ParamID      - Parameter ID, on of the CDL_ParamType list.
 * _out_  param           - the new value to be set.
 *
 * return  0 - on Success, other on failure 
 */
int CDL_GetParam(int mediaConnection,int CDL_ParamID,void **param);

enum CDL_PidType_
{
	CDL_PID_TYPE_AUDIO = 0,
	CDL_PID_TYPE_VIDEO,
	CDL_PID_TYPE_PCR,
	CDL_PID_TYPE_DATA
}CDL_PidType;

enum CDL_StreamFormat_
{
	CDL_STREAM_FORMAT_MPEG1_PACKET = 0,
	CDL_STREAM_FORMAT_MPEG_PES,
	CDL_STREAM_FORMAT_DSS_MPEG_ES
}CDL_StreamFormat;

/* Define the sructure type for one PID in the Pids list */
typedef struct pid_list_
{
	struct 
	{
		int Value;
		int Type;
	}Pids[CDL_MAX_PIDS];
	int Count;
}PidList;

 
typedef struct 
{
  int mode;
  int frequencyMin;
  int frequencyMax;
  int symbolRateMin;
  int symbolRateMax;
  int fecs;
  int carrierLockTimeMax;
  int signalStrengthMin;
  int signalStrengthMax;
  int numLNBConnections;
  int codeRates;
}cdlTunerCaps;


#endif /* _NDS_CDL_PARAMETERSBAG_H_*/ 


