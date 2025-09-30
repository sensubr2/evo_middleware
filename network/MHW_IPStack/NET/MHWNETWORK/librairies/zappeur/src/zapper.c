/* Copyright © 2004 - 2005 : NDS Ltd
 *
 *	 PROPRIETARY & CONFIDENTIAL	
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior  
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

/* 
**  PROJECT   	 : CMA-S
**  PACKAGE  	 : 
**
**  COMPONENT	 : 
**  IDENTIFIER	 : $Id: zapper.c,v 1.6 2006/09/06 12:08:11 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 06 Septembre 2006 (14:07) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/
#ifndef USE_IP_NATIF_ZAPPER
static char to_avoid_compilation_error = 0; /* empty lib is not supported by cc ! in case no index the cc shouts :-) */
#else /* USE_IP_NATIF_ZAPPER */
#include <stdio.h>
#include "include/MhwBufferRW.h"
#include "include/MhwDli_v4_10.h"
#include "include/MhwMemory.h"
#include "zapper.h"
#include <port/chunk_interface.h>

#include <port/types.h>
#include <port/internal.h>
#include <port/os_dep.h>
#include <port/rt_api.h>
#include <util/util.h>

extern int initZapper(void);

#define BUFFER_TRACES_LEN 2048
static char buffTrace[BUFFER_TRACES_LEN];
static int zapper_debug = 0;

/* Device Client Id declaration */
static Int32 DEMUX0ClientId     = -1;
static Int32 DEMUX1ClientId     = -1;
static Int32 MLOAD0ClientId     = -1;
static Int32 MLOAD1ClientId     = -1;
static Int32 TUNERClientId      = -1;
static Int32 SERVICEClientId    = -1;
static Int32 CLOCKClientId      = -1;
static Int32 AUDIOClientId      = -1;

/* MLOAD CALLBACK */
static unsigned long s_CBADDS[2];

/* 
***********************
Tuning Static Vars 
***********************
*/
static Card8  tunerBuffIn[20];
static Card8  tunerBuffOut[20];
static Card32 freqMin;
static Card32 freqMax;

/*
*************************
*
*    MLOAD VARS
*
*************************
*/
#define FILTER_LENGTH   8
#define MLOAD_BUFF_SIZE 80
static Card8 mloadBuffer[MLOAD_BUFF_SIZE];
static Card8 hardFilterValue[FILTER_LENGTH];
static Card8 hardFilterMask[FILTER_LENGTH];
static Card8 softFilterValue[FILTER_LENGTH];
static Card8 softFilterMask[FILTER_LENGTH];
static Int32 s_loadIDIPMPE;
static Int32 s_loadIDPAT;
static Int32 s_loadIDIPMPE_CB;

/*
***********************************************************
*
*              EVT FUNCTIONS
*
***********************************************************
*/
Int16  mhwDeviceEvt(Int16 prio,
		    Int32 code_id,
		    Int32 client_id,
		    Int32 param1,
		    Int16 param2)
{
  T_Evt evt;
  Int32 error;

#ifdef DBG_DEVICE_EVT
  MhwTraces(1, "NDS::-->mhwDeviceEvt()");
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::prio      = %d / 0x%x",prio,prio); MhwTraces(1, buffTrace);
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::code_id   = %d / 0x%x",code_id,code_id); MhwTraces(1, buffTrace);
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::client_id = %d / 0x%x",client_id,client_id); MhwTraces(1, buffTrace);
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::param1    = %d / 0x%x",param1,param1); MhwTraces(1, buffTrace);
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::param2    = %d / 0x%x",param2,param2); MhwTraces(1, buffTrace);
#else
  (void) prio;
#endif

  evt.clientId = client_id;
  evt.evtCode  = code_id;
  evt.adrBuff  = param1;
  evt.error    = param2;
  evt.prio     = prio;

#ifndef CHUNK_CALLBACK
  if (client_id == DEMUX0ClientId)
    {
      error = callbackDEMUX0Device(evt);
    }
  else 
#endif /* CHUNK_CALLBACK */
	
	if (client_id == MLOAD0ClientId)
	  {
		error = callbackMLOAD0Device(evt);
	  }
	else if (client_id == MLOAD1ClientId)
	  {
		error = callbackMLOAD1Device(evt);
	  }
	else if (client_id == TUNERClientId)
	  {
		error = callbackTUNERDevice(evt);
	  }
	else if (client_id == SERVICEClientId)
	  {
		error = callbackSERVICEDevice(evt);
	  }
	else if (client_id == CLOCKClientId)
	  {
		error = callbackCLOCKDevice(evt);
	  }
	else
	  {
		snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::ClientId unknown %d !!!",client_id); MhwTraces(1, buffTrace);
	  }
  
#ifdef DBG_DEVICE_EVT
  MhwTraces(1, "NDS::<--mhwDeviceEvt()");
#endif
  return 0;
}

static int zapp_process_active = 0;
static void *zapp_process(void* args);

Int16 mhwKeyboardEvt(Int32 keypress, 
		     Int32 keycode)
{
  Int32 err = 0;
  MhwTraces (0, "NDS:: <mhwKeyboardEvt call> Key pressed => %d / key code => %d\n", keypress, keycode);

#ifdef DBG_DEVICE_EVT
  MhwTraces(1, "NDS::-->mhwKeyboardEvt()");
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::keypress = %d / 0x%x",keypress,keypress); MhwTraces(1, buffTrace);
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::keycode  = %d / 0x%x",keycode,keycode); MhwTraces(1, buffTrace);
#else
  /*
  (void) keypress;
  (void) keycode;
  
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::keypress = %d / 0x%x",keypress,keypress); MhwTraces(1, buffTrace);
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::keycode  = %d / 0x%x",keycode,keycode); MhwTraces(1, buffTrace);
  */

  if (keypress == K_RELEASE)
    {
	  zapp_process_active = 0;
      switch (keycode)
	{
	case RC_0:
	  MhwTraces (0, "NDS::RC Key %d not used\n", keycode);
	  break;
	case RC_1:
	  MhwTraces (0, "play Loop service : playLoopService 2 Mbs\n");
	  err = playLoopService(GET_PID_OUTER(LOOP_RATE_2), GET_INNER_PID_VIDEO(LOOP_RATE_2,0), GET_INNER_PID_AUDIO(LOOP_RATE_2,0));
	  break;
	case RC_2:
	  MhwTraces (0, "play Loop service : playLoopService 4 Mbs\n");
	  err = playLoopService(GET_PID_OUTER(LOOP_RATE_4), GET_INNER_PID_VIDEO(LOOP_RATE_4,0), GET_INNER_PID_AUDIO(LOOP_RATE_4,0));
	  break;
	case RC_3:
	  MhwTraces (0, "play Loop service : playLoopService 6 Mbs\n");
	  err = playLoopService(GET_PID_OUTER(LOOP_RATE_6), GET_INNER_PID_VIDEO(LOOP_RATE_6,0), GET_INNER_PID_AUDIO(LOOP_RATE_6,0));
	  break;
	case RC_4:
	  MhwTraces (0, "playAnyService : playLoopService 10 Mbs\n");
	  err = playLoopService(GET_PID_OUTER(LOOP_RATE_10), GET_INNER_PID_VIDEO(LOOP_RATE_10,0), GET_INNER_PID_AUDIO(LOOP_RATE_10,0));
	break;
	case RC_5:
	  MhwTraces (0, "NDS::RC Key %d not used\n", keycode);
	  break;
	case RC_6:
	  MhwTraces (0, "NDS::RC Key %d not used\n", keycode);
/* 	  err = directInjection_of_VideoSample(55, 56); */
	  break;
	case RC_7:
#ifndef TUNE_AT_THE_BEGINNING
	  MhwTraces (0, "\n\t# # # tune carrier # # #\n");
	  tuneCarrier(GET_FREQUENCY(0));
#endif /* !TUNE_AT_THE_BEGINNING */
	  break;
	case RC_8: 
/* 	  MhwTraces(1, "NDS::RC Key 8 not used"); */
	  MhwTraces (0, "NDS::Automatic zapper (every 5 secondes)\n");
	  zapp_process_active = 1;
	  net_thread_create ("zapp proc", NET_PRIO_LOW, zapp_process, (void*)0);
	  break;
	case RC_9:
	  MhwTraces (0, "NDS::regular service\n");
	   err = playRegularService(GET_OUTER_PID_VIDEO(0,0), GET_OUTER_PID_AUDIO(0,0));
	  break;
	case RC_PPLUS :
	  playAnyService(test_scenario [test_scenario_index]);
	  test_scenario_index = (test_scenario_index + 1) % TEST_SCENARIO_LENGTH;
	  break;
	case RC_PMOINS :
	  playAnyService(test_scenario [test_scenario_index]);
	  test_scenario_index = (test_scenario_index - 1);
	  if (test_scenario_index < 0) test_scenario_index = (TEST_SCENARIO_LENGTH-1);
	  break;
	case RC_VPLUS :
	case RC_VMOINS :
	default:
	  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::RC Key %d not used",keycode); MhwTraces(1, buffTrace);
	  break;
	}
    }
  
#endif
  
#ifdef DBG_DEVICE_EVT
  MhwTraces(1, "NDS::<--mhwKeyboardEvt()");
#endif
  return 0;
}

Int16 mhwKeyboardEvtReady(Int32 keypress, 
			  Int32 keycode)
{
#ifdef DBG_DEVICE_EVT
  MhwTraces(1, "NDS::-->mhwKeyboardEvtReady()");
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::keypress = %d / 0x%x",keypress,keypress); MhwTraces(1, buffTrace);
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::keycode  = %d / 0x%x",keycode,keycode); MhwTraces(1, buffTrace);
#else
  (void) keypress;
  (void) keycode;
#endif

#ifdef DBG_DEVICE_EVT
  MhwTraces(1, "NDS::<--mhwKeyboardEvtReady()");
#endif
  return 0;
}

Int16 mhwDeviceEvtReady(Int32 code_id,
			Int32 client_id)
{
#ifdef DBG_DEVICE_EVT
  MhwTraces(1, "NDS::-->mhwDeviceEvtReady()");
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::code_id   = %d / 0x%x",code_id,code_id); MhwTraces(1, buffTrace);
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::client_id = %d / 0x%x",client_id,client_id); MhwTraces(1, buffTrace);
#else
  (void) code_id;
  (void) client_id;
#endif


#ifdef DBG_DEVICE_EVT
  MhwTraces(1, "NDS::<--mhwDeviceEvtReady()");
#endif
  return 0;
}





/*
***********************************************************
*
*              DEVICE FUNCTIONS
*
***********************************************************
*/
Int32 Call(Int32 ClientId,
	   Int32 DevId,
	   Int32 Call_Cmd,
	   char*  Em_Adr,
	   char*  Rec_Adr)
{
  Int32 err = 0;
  Int32 Call_Report = 0;
  Int32 Error_Code = 0;
    
  err = Device_Call(ClientId,
		    DevId,
		    Call_Cmd,
		    Em_Adr,
		    Rec_Adr,
		    &Call_Report,
		    &Error_Code);
  
  if (Call_Report != 0 || Error_Code != 0)
    {
       MhwTraces(0, "NDS::Device_Call <report:0x%x / code:0x%x>", Call_Report, Error_Code);
    }

  err = Call_Report + Error_Code;
  return err;
}

Int32 IO(Int32 ClientId,
	 Int32 DevId,
	 Int32 IO_Cmd,
	 Int32 EvtCode,
	 char*  Em_Adr,
	 char*  Rec_Adr)
{
  Int32 err = 0;
  Int32 IO_Report = 0;
  Int32 Error_Code = 0;
    
  err = Device_Io(ClientId,
		  DevId,
		  IO_Cmd,
		  EvtCode,
		  (Int32)  0x01,
		  Em_Adr,
		  Rec_Adr,
		  &IO_Report,
		  &Error_Code);
  

  if (IO_Report != 0 || Error_Code != 0)
    {
       MhwTraces(0, "NDS::Device_Io <report:0x%x / code:0x%x>", IO_Report, Error_Code);
    }
  

  err = IO_Report + Error_Code;
  return err;
}

Int32 initDevice(Int32 *clientId, Int32 deviceId, const char *deviceName)
{
  Int32 error;

  if (*clientId == -1)
    {
      Device_Open_Channel(clientId, &error);
      if (error != 0)
	{
	  *clientId = -1;
#ifdef DBG_DEVICE
	  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Error Device_Open_Channel %s  = %d", deviceName, error); MhwTraces(1, buffTrace);
#endif
	  error = -1;
	}
      else
	{
#ifdef DBG_DEVICE
	  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Device_Open_Channel %s OK.", deviceName); MhwTraces(1, buffTrace);
#endif
	  Device_Open_Device(*clientId, deviceId, &error);
	  if (error != 0)
	    {
	      Device_Close_Channel(*clientId, &error);
	      *clientId = -1;
#ifdef DBG_DEVICE
	      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Error Device_Open_Device %s  = %d", deviceName, error); MhwTraces(1, buffTrace);
#endif
	      error = -1;
	    }
	  else
	    {
#ifdef DBG_DEVICE
	      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Device_Open_Device %s OK.", deviceName); MhwTraces(1, buffTrace);
#endif
	      error = 0;
	    }
	}
    }
  else
    {
#ifdef DBG_DEVICE
       snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Device %s already opened.", deviceName); MhwTraces(1, buffTrace);
#endif
       error = 0;
    }

  return error;
}


Int32 subscribeEvent(Int32 ClientId,
		     Int32 DevId,
		     Int32 evtCmd,
		     Int32 evtCode)
{
  Int32 error;

  Device_Event(ClientId,
	       DevId,
	       evtCmd,
	       evtCode,
	       (Int32)  0x01,
	       &error);
  
  if (error != 0)
    {
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Device_Event Error_Code = %d / 0x%x",error,error);
      proc(buffTrace);
    }
  
  
  return error;
}


Int32 initTUNERDevice(void)
{
  Int32 error;
  const char *T = "TUNER";

  error = initDevice(&TUNERClientId, TUNER_DEVICE_ID, T);

  return error;
}

Int32 initDEMUX0Device(void)
{
  Int32 error;
  const char *ML = "DEMUX0";
  
  error = initDevice(&DEMUX0ClientId, DEMUX0_DEVICE_ID, ML);

#if 0
  error = subscribeEvent(DEMUX0ClientId,
 			 DEMUX0_DEVICE_ID,
 			 GET_EVENT,
 			 EV_DEMUX_CHUNK_COMPLETE);
  if (error != 0)
    MhwTraces(1, "NDS::ERROR subscribeEvent EV_DEMUX_CHUNK_COMPLETE");
#endif
  
  return error;
}


Int32 initDEMUX1Device(void)
{
  Int32 error;
  const char *ML = "DEMUX1";
  
  error = initDevice(&DEMUX1ClientId, DEMUX1_DEVICE_ID, ML);

  return error;
}

Int32 initMLOAD0Device(void)
{
  Int32 error;
  const char *ML = "MLOAD0";

  error = initDevice(&MLOAD0ClientId, MLOAD0_DEVICE_ID, ML);


  return error;
}


Int32 initMLOAD1Device(void)
{
  Int32 error;
  const char *ML = "MLOAD1";
  
  error = initDevice(&MLOAD1ClientId, MLOAD1_DEVICE_ID, ML);

  return error;
}


Int32 initSERVICEDevice(void)
{
  Int32 error;
  const char *S = "SERVICE";

  error = initDevice(&SERVICEClientId, SERVICE_DEVICE_ID, S);

  
#if 0
  error = subscribeEvent(SERVICEClientId,
			 SERVICE_DEVICE_ID,
			 GET_EVENT,
			 EV_SERVICE_OFF);


  error = subscribeEvent(SERVICEClientId,
			 SERVICE_DEVICE_ID,
			 GET_EVENT,
			 EV_SERVICE_STATUS);


#endif
  error = subscribeEvent(SERVICEClientId,
			 SERVICE_DEVICE_ID,
			 GET_EVENT,
			 EV_SERVICE_ON);
 

  return error;
}

Int32 initAUDIODevice(void)
{
  Int32 error;
  const char *A = "AUDIO";

  error = initDevice(&AUDIOClientId, AUDIO_DEVICE_ID, A);

  return error;
}

Int32 initCLOCKDevice(void)
{
  Int32 error;
  const char *CLK = "CLOCK";

  error = initDevice(&CLOCKClientId, CLOCK_DEVICE_ID, CLK);

  return error;
}

Int32 initDevices(void)
{
  Int32 error;

  error = initDEMUX0Device()+ initDEMUX1Device() 
    + initMLOAD0Device()+ initMLOAD1Device() 
    + initTUNERDevice() + initSERVICEDevice()
    + initAUDIODevice() + initCLOCKDevice();
  
  if (error == 0)
    MhwTraces(1, "NDS::All devices are opened.");
  else
    MhwTraces(1, "NDS::Error some devices are not opened.");


  return error;
}

/*
***********************************************************
*
*              DEVICE CALLBACK FUNCTIONS
*
***********************************************************
*/
Int32 callbackCLOCKDevice(T_Evt evt)
{
  Int32 error;
  Int16 code;
  
  code  = evt.evtCode;
  error = (Int32) evt.error;

  switch (code)
    {
    case CLOCK_TIME_SET_EVT_VAL:
      if (error == 0)
	{
	  MhwTraces(1, "NDS::Time Set OK.");
	}
      else
	{
	  MhwTraces(1, "NDS::!!! Time Set Failure (Clock/Calendar circuit failure...) !!!");
	}
      break;
    default:
      break;
    }

  return error;
}

Int32 callbackTUNERDevice(T_Evt evt)
{
  Int32 error;
  Int16 code;
  
  code = evt.evtCode;
  
  switch (code)
    {
    case TUNER_TUNING_SET_EVT_VAL:
#ifdef DBGTUNER
      MhwTraces(1, "NDS::callbackTUNERDevice TUNER_TUNING_SET evt received.");
#endif      
      error = afterTuningSet(evt.adrBuff, evt.error);
      break;
      
    default:
      MhwTraces(1, "NDS::callbackTUNERDevice evtCode unknown!!!");
      break;
    }

  error = 0;
  return error;
}

Int32 callbackSERVICEDevice(T_Evt evt)
{
  Card8  type = 0, error = 0, status = 0;
  Card16 pid = 0;
  Card8 *pBuff;
  Int32 err = 0;
  int tracesON = 0;

  switch (evt.evtCode)
    {
    case EV_SERVICE_OFF:
#ifdef DBGSERVICE
      MhwTraces(1, "NDS::callbackSERVICEDevice EV_SERVICE_OFF evt received.");
#endif
      if (evt.error == 0 && evt.adrBuff != 0)
		{
		  pBuff = (Card8 *) evt.adrBuff;
		  type  = MHW_BUFFER_READ_VALUE8(pBuff);
		  error = MHW_BUFFER_READ_VALUE8(pBuff);
		  pid   = MHW_BUFFER_READ_VALUE16(pBuff);
		  pBuff = (Card8 *) evt.adrBuff;

		  if(tracesON)
            {
			  MhwTraces(1, "NDS::\n!!!!! ABSENCE OF DATA OR INCORRECT DATA !!!!!");
            }
		  switch (type)
			{
			case 0x00:
			  if(tracesON){MhwTraces(1, "NDS::Decoding problem of the VIDEO component");}
			  break;
			case 0x01:
			  if(tracesON){MhwTraces(1, "NDS::Decoding problem of the AUDIO component");}
			  break;
			case 0x02:
			  if(tracesON){MhwTraces(1, "NDS::Decoding problem of the TELETEXT component");}
			  break;
			case 0x03:
			  if(tracesON){MhwTraces(1, "NDS::Decoding problem of the SUBTITLES component");}
			  break;
			case 0x04:
			  if(tracesON){MhwTraces(1, "NDS::Decoding problem of the PCR component");}
			  break;
			default:
			  if(tracesON){MhwTraces(1, "NDS::Unknown component!!!");}
			  break;
			}

		  switch (error)
			{
			case 0x00:
			  if(tracesON){snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::No data carried by the PID : %d!!!\n",pid); MhwTraces(1, buffTrace);}
			  break;
			case 0x01:
			  if(tracesON){snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Incorrect data carried by the PID : %d!!!\n",pid); MhwTraces(1, buffTrace);}
			  break;
			default:
			  if(tracesON){MhwTraces(1, "NDS::Unknown error!!!");}
			  break;
			}	  
	  

		  /* free the buffer allocated by the device */
		  Device_Free_Buffer(SERVICEClientId,
							 pBuff,
							 &err);
#ifdef DBG_DEVICE
		  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Device_Free_Buffer error = 0x%x",err); MhwTraces(1, buffTrace);
#endif
		}
      else
		{
		  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Event reception error = %d!!!",error); MhwTraces(1, buffTrace);
		}
      break;
      
    case EV_SERVICE_STATUS:
#ifdef DBGSERVICE
      MhwTraces(1, "NDS::callbackSERVICEDevice EV_SERVICE_STATUS evt received.");
#endif     
      if (evt.error == 0 && evt.adrBuff != 0)
		{

		  pBuff  = (Card8 *) evt.adrBuff;
		  type   = MHW_BUFFER_READ_VALUE8(pBuff);
		  status = MHW_BUFFER_READ_VALUE8(pBuff);
		  pid    = MHW_BUFFER_READ_VALUE16(pBuff);
		  pBuff  = (Card8 *) evt.adrBuff;

          if(tracesON)
            {
			  MhwTraces(1, "NDS::\n!!!!! SCRAMBLED / UNSCRAMBLED STATUS CHANGE !!!!!");
            }
		  switch (type)
			{
			case 0x00:
			  if(tracesON){MhwTraces(1, "NDS::Status changed for the VIDEO component");}
			  break;
			case 0x01:
			  if(tracesON){MhwTraces(1, "NDS::Status changed for the AUDIO component");}
			  break;
			case 0x02:
			  if(tracesON){MhwTraces(1, "NDS::Status changed for the TELETEXT component");}
			  break;
			case 0x03:
			  if(tracesON){MhwTraces(1, "NDS::Status changed for the SUBTITLES component");}
			  break;
			default:
			  if(tracesON){MhwTraces(1, "NDS::Unknown component!!!");}
			  break;
			}

		  switch (status)
			{
			case 0x00:
			  if(tracesON){snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::PID : %d Unscrambled!!!\n",pid); MhwTraces(1, buffTrace);}
			  break;
			case 0x01:
			  if(tracesON){snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::PID : %d Scrambled!!!\n",pid); MhwTraces(1, buffTrace);}
			  break;
			default:
			  if(tracesON){MhwTraces(1, "NDS::Unknown error!!!\n");}
			  break;
			}	  
	  

		  /* free the buffer allocated by the device */
		  Device_Free_Buffer(SERVICEClientId,
							 pBuff,
							 &err);
#ifdef DBG_DEVICE
		  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Device_Free_Buffer error = 0x%x",err); MhwTraces(1, buffTrace);
#endif
		}
      else
		{
#ifdef DBG_DEVICE
		  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Event reception error = %d!!!",error); MhwTraces(1, buffTrace);
#endif	
		}
      break;


	case EV_SERVICE_ON:
#ifdef DBGSERVICE
      MhwTraces(1, "NDS::callbackSERVICEDevice EV_SERVICE_ON evt received.");
#endif     
      if (evt.error == 0 && evt.adrBuff != 0)
		{
		  pBuff  = (Card8 *) evt.adrBuff;
		  type   = MHW_BUFFER_READ_VALUE8(pBuff);
		  pid    = MHW_BUFFER_READ_VALUE16(pBuff);
		  pBuff  = (Card8 *) evt.adrBuff;


		  if(tracesON)
			{
              MhwTraces(1, "NDS::\n**** CORRECT MPEG DECODING ****");
			}
		  switch (type)
			{
			case 0x00:
			  if(tracesON){snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Correct data carried for the VIDEO component / PID = %d\n",pid); MhwTraces(1, buffTrace);}
			  break;
			case 0x01:
			  if(tracesON){snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Correct data carried for the AUDIO component / PID = %d\n",pid); MhwTraces(1, buffTrace);}
			  break;
			case 0x02:
			  if(tracesON){snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Correct data carried for the TELETEXT component / PID = %d\n",pid); MhwTraces(1, buffTrace);}
			  break;
			case 0x03:
			  if(tracesON){snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Correct data carried for the SUBTITLES component / PID = %d\n",pid); MhwTraces(1, buffTrace);}
			  break;
			case 0x04:
			  if(tracesON){snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Correct data carried for the PCR component / PID = %d\n",pid); MhwTraces(1, buffTrace);}
			  break;
			default:
			  if(tracesON){MhwTraces(1, "NDS::Unknown component!!!");}
			  break;
			} 

		  /* free the buffer allocated by the device */
		  Device_Free_Buffer(SERVICEClientId,
							 pBuff,
							 &err);
#ifdef DBG_DEVICE
		  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Device_Free_Buffer error = 0x%x",err); MhwTraces(1, buffTrace);
#endif
		}
      else
		{
#ifdef DBG_DEVICE
		  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Event reception error = %d!!!",error); MhwTraces(1, buffTrace);
#endif
		}
      break;


    default:
      MhwTraces(1, "NDS::callbackSERVICEDevice evtCode unknown!!!");
      break;
    }

  return 0;
}

/**
 * EVT_DEMUX_COMPLETE_CHUNK event processing
 */
#ifndef CHUNK_CALLBACK
extern long demux_chunk_complete_event_cb (long client_id, long device_id, long evt_code, long p1, short p2);
#endif /* CHUNK_CALLBACK */

#ifndef CHUNK_CALLBACK
Int32 callbackDEMUX0Device(T_Evt evt)
{
  Int32 err = 0;
  char *chunkAdd;
  Int16 code = 0;
  
  code = evt.evtCode;

  switch (code)
    {
    case EV_DEMUX_CHUNK_COMPLETE:
#ifdef DBG_DEVICE
	  MhwTraces(1, "NDS::callbackDEMUX0Device : EV_DEMUX_CHUNK_COMPLETE");
#endif
      
      if (evt.error == 0 || evt.error == 1) /* status => 0 : one chunk / 1 : all chunks are flushed */
	{
	  chunkAdd  = (char *) evt.adrBuff;
/* 	  if (chunkAdd == NULL) */
/* 	    MhwTraces(1, "NDS::!!! CHUNK ADD IS NULL !!!"); */
/* 	  else */
/* 	    { */
#ifdef DBG_DEVICE
	  MhwTraces(1, "NDS::callbackDEMUX0Device : EV_DEMUX_CHUNK_COMPLETE (demux_chunk_complete_event_cb call)");
#endif

	  err = (long)demux_chunk_complete_event_cb(
												(long)  DEMUX0ClientId, 
												(long)  DEMUX0_DEVICE_ID, 
												(long)  evt.evtCode,
												(long)  evt.adrBuff,
												(short) evt.error);
	  if (err != 0)
		{
		  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::ERROR demux_chunk_complete_event_cb: %d", err); MhwTraces(1, buffTrace);
		}
/* 	    } */
	}
      else
	{
	  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::ERROR EV_DEMUX_CHUNK_COMPLETE rcv: 0x%x\n", evt.error); MhwTraces(1, buffTrace);
	}
      
      break;
      
    default:
      MhwTraces(1, "NDS::callbackDEMUX0Device evtCode unknown!!!");
      break;
    }

  return 0;
}
#endif /* CHUNK_CALLBACK */	  

Int32 callbackMLOAD0Device(T_Evt evt)
{
  Int32 error,err;
  Int16 code;
  char *pBuff;

  code  = evt.evtCode;
  error = (Int32) evt.error;
  

  switch (code)
    {
    case MLOAD0_SECTION_ALL_EVT_VAL:
#ifdef DBGMLOAD
      MhwTraces(1, "NDS::callbackMLOAD0Device MLOAD0_SECTION_ALL evt received.");
#endif      
      
      if (error == 0 && evt.adrBuff != 0)
	{
	  /* A section is available */
	  pBuff = (char *) evt.adrBuff;

	  /* Delete the table from memory */
	  Device_Free_Buffer(MLOAD0ClientId,
			     pBuff,
			     &err);
	  
	  if (err != 0)
	    {
	      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Error Device_Free_Buffer / err = 0x%X", err); MhwTraces(1, buffTrace);
	    }
	}
      else
	{
	  if (error == E_TIME_OUT)
	    MhwTraces(1, "NDS::\n!!! Cannot load Section: Time Out!!!\n");
	  else if (error == W_SECTION_DONE)
	    MhwTraces(1, "NDS::\n Event Mode = 1, a section has been loaded\n");
	  else if (error == E_TIME_OUT_CRC32)
	    MhwTraces(1, "NDS::\n!!! Cannot load Section: Bad CRC32 !!!\n");
	  else if (error == E_NO_BUFFER)
	    MhwTraces(1, "NDS::\n!!! Cannot load Section: No more buffer !!!\n");
	  else
	    {
	      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::\n!!! Cannot load Section, error = %d/0x%x",error,error); MhwTraces(1, buffTrace);
	    }
	}
      
      break;
      
    default:
      MhwTraces(1, "NDS::callbackMLOADDevice evtCode unknown!!!");
      break;
    }
  
 
  error = 0;
  return error;
}


static int ctsection   = 0;
static int abortCalled = 0;
Int32 callbackMLOAD1Device(T_Evt evt)
{
  Int32 error,err;
  Int16 code;
  char *pBuff;

  code  = evt.evtCode;
  error = (Int32) evt.error;
  

  
  ctsection++;
  if (ctsection > 10)
    {
      if (abortCalled == 0)
	abortSectionsIPMPE(s_loadIDIPMPE);
    }
  

  switch (code)
    {
    case MLOAD1_SECTION_ALL_EVT_VAL:
#ifdef DBGMLOAD
      MhwTraces(1, "NDS::callbackMLOAD1Device MLOAD1_SECTION_ALL evt received.");
#endif      
      
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::MLOAD1_SECTION_ALL evt received error = %d / evt.adrBuff = 0x%x", error,evt.adrBuff); MhwTraces(1, buffTrace);

      if (error == 0 && evt.adrBuff != 0)
	{
	  /* A section is available */
	  pBuff = (char *) evt.adrBuff;

	  /* Delete the table from memory */
	  Device_Free_Buffer(MLOAD1ClientId,
			     pBuff,
			     &err);
	  
	  if (err != 0)
	    {
	      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Error Device_Free_Buffer / err = %d", err); MhwTraces(1, buffTrace);
	    }
	}
      else
	{
	  if (error == E_TIME_OUT)
	    MhwTraces(1, "NDS::\n!!! Cannot load Section: Time Out!!!\n");
	  else if (error == W_SECTION_DONE)
	    MhwTraces(1, "NDS::\n Event Mode = 1, a section has been loaded\n");
	  else if (error == E_TIME_OUT_CRC32)
	    MhwTraces(1, "NDS::\n!!! Cannot load Section: Bad CRC32 !!!\n");
	  else if (error == E_NO_BUFFER)
	    MhwTraces(1, "NDS::\n!!! Cannot load Section: No more buffer !!!\n");
	  else
	    {
	      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::\n!!! Cannot load Section, error = %d/0x%x",error,error); MhwTraces(1, buffTrace);
	    }
	}
      
      break;
      
    default:
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::callbackMLOAD1Device evtCode unknown: 0x%x",code); MhwTraces(1, buffTrace);
      break;
    }
  
 
  error = 0;
  return error;
}


static Card16 savCont = 0;
static Card32 secRcv = 0;
int computeSection(char *s)
{
  Card8 tid;
  Card16 secLen;
  Card16 cont;
  
  MHW_BUFFER_READ_8(s, tid);
  MHW_BUFFER_READ_16(s, secLen);
  secLen = secLen & 0x0FFF;
  s+=33;
  MHW_BUFFER_READ_16(s, cont);
  
  if (((cont - savCont) != 1) && ((cont - savCont) > 0) && (secRcv != 0)) {
    snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Discontinuty: %d / %d / secRcv = %d", savCont, cont, secRcv); MhwTraces(1, buffTrace);
  }
  
  if ((cont - savCont) < 0 && (secRcv != 0))
    {
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Loop: %d / %d / secRcv = %d", savCont, cont, secRcv); MhwTraces(1, buffTrace);
    }
  
  secRcv++;
  savCont = cont;
  
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Tid = %d / secLen = %d / count = %d / secRcv = %d", tid, secLen, cont, secRcv); MhwTraces(1, buffTrace);
  
  return 0;
}



/*
****************************************************
*
*              DEMUX SOURCE CONFIGURATION
*
****************************************************
*/
#define DISCONNECT   0
#define TUNER_SOURCE 2
#define CHUNK_SOURCE 6
Int32 configureDEMUX0(int source)
{
  Int32 err = 0;
  Card8 buff[5];
  Card8 *pBuff;
  Card8 tmp8;
  Card32 tmp32;
  
  pBuff = &buff[0];
  

  switch (source) { 
  case DISCONNECT:
    tmp8 = (Card8) source;
    MHW_BUFFER_WRITE_8(pBuff, tmp8);
    break;
  case CHUNK_SOURCE:
    tmp8 = (Card8) source;
    MHW_BUFFER_WRITE_8(pBuff, tmp8);
    break;
  case TUNER_SOURCE:
    tmp8 = (Card8) source;
    MHW_BUFFER_WRITE_8(pBuff, tmp8);
    tmp32 = TUNER_DEVICE_ID;
    MHW_BUFFER_WRITE_32(pBuff, tmp32);
    break;
  default : MhwTraces(1, "NDS::configureDEMUX0 error: unknown source !!!");
    err = -1;
    break; 
  } 
  
  if (err != -1)
    {
      err = Call(DEMUX0ClientId,
		 DEMUX0_DEVICE_ID,
		 DEMUX_SET_SOURCE,
		 &buff[0],
		 (char*) NULL);

      if (err != 0)
	{
	  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Error DEMUX0_SET_SOURCE = 0x%X", err); MhwTraces(1, buffTrace);
	}
#ifdef SET_SOURCE_DEBUG
      else
	{
	  switch (source) { 
	  case DISCONNECT:
	    MhwTraces(1, "NDS::!!! DEMUX 0 DISCONNECTED !!!");
	    break;
	  case CHUNK_SOURCE:
	    MhwTraces(1, "NDS::!!! DEMUX 0 CONNECTED TO CHUNCK !!!");
	    break;
	  case TUNER_SOURCE:
	    MhwTraces(1, "NDS::!!! DEMUX 0 CONNECTED TO TUNER !!!");
	    break;
	  }
	}
#endif /* SET_SOURCE_DEBUG */
    }
  
  return err;
}


Int32 configureDEMUX1(int source)
{
  Int32 err=0;
  Card8 buff[5];
  Card8 *pBuff;
  Card8 tmp8;
  Card32 tmp32;
  
  pBuff = &buff[0];
  

  switch (source) { 
  case DISCONNECT:
    tmp8 = (Card8) source;
    MHW_BUFFER_WRITE_8(pBuff, tmp8);
    break;
  case TUNER_SOURCE:
    tmp8 = (Card8) source;
    MHW_BUFFER_WRITE_8(pBuff, tmp8);
    tmp32 = TUNER_DEVICE_ID;
    MHW_BUFFER_WRITE_32(pBuff, tmp32);
    break;
  default : MhwTraces(1, "NDS::configureDEMUX1 error: unknown source !!!");
    err = -1;
    break; 
  } 
  
  if (err != -1)
    {
      err = Call(DEMUX1ClientId,
		 DEMUX1_DEVICE_ID,
		 DEMUX_SET_SOURCE,
		 &buff[0],
		 (char*) NULL);

      if (err != 0)
	{
	  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Error DEMUX1_SET_SOURCE = 0x%X", err); MhwTraces(1, buffTrace);
	} 
#ifdef SET_SOURCE_DEBUG
      else
	{
	  switch (source) { 
	  case DISCONNECT:
	    MhwTraces(1, "NDS::!!! DEMUX 1 DISCONNECTED !!!");
	    break;
	  case TUNER_SOURCE:
	    MhwTraces(1, "NDS::!!! DEMUX 1 CONNECTED TO TUNER !!!");
	    break;
	  }
	}
#endif /* SET_SOURCE_DEBUG */
    }

  return err;
}

/*
****************************************************
*
*              SERVICE DEVICE MANAGEMENT
*
****************************************************
*/
Int32 stopService(void)
{
  Int32 err=0;

  err = Call(SERVICEClientId,
	     SERVICE_DEVICE_ID,
	     SERVICE_STOP,
	     (char*) NULL,
	     (char*) NULL);

 
  if (err != 0)
    {
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Error SERVICE_STOP = 0x%X", err); MhwTraces(1, buffTrace);
    } 
  
  
  return err;
}

Int32 setPIDs(Int16 video, Int16 audio)
{
  Int32 err=0;
  Card8 buff[28];
  Card16 tmp16;
  Card8 tmp8;
  Card8 *pBuff;
  Card16 pcrPID;

  net_memset (buff, 0, 28);

  pBuff  = &buff[0];
  tmp16  = 0xFFFF;
  tmp8   = 0xFF;
  pcrPID = 0xFFFF;
  MHW_BUFFER_WRITE_16(pBuff, video);
  MHW_BUFFER_WRITE_16(pBuff, audio);
  MHW_BUFFER_WRITE_16(pBuff, tmp16); /* No Teletext  */
  MHW_BUFFER_WRITE_16(pBuff, tmp16); /* No Subtiltes */
  MHW_BUFFER_WRITE_16(pBuff, pcrPID); /* pcr = video  */

  MHW_BUFFER_WRITE_8(pBuff, tmp8); /* Desc ID Video     */
  MHW_BUFFER_WRITE_8(pBuff, tmp8); /* Desc ID Audio     */
  MHW_BUFFER_WRITE_8(pBuff, tmp8); /* Desc ID Teletext  */
  MHW_BUFFER_WRITE_8(pBuff, tmp8); /* Desc ID Subtiltes */

  MHW_BUFFER_WRITE_16(pBuff, tmp16); /* No SuperImpose */
  MHW_BUFFER_WRITE_8(pBuff, tmp8);   /* Desc ID SuperImpose */


  err = Call(SERVICEClientId,
	     SERVICE_DEVICE_ID,
	     SERVICE_SET_PID,
	     &buff[0],
	     (char *) NULL);

  if (err != 0)
    {
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Error SERVICE_SET_PID = 0x%X", err); MhwTraces(1, buffTrace);
    } 
  

  return err;
}

Int32 startService(void)
{
  Int32 err=0;


  err = Call(SERVICEClientId,
	     SERVICE_DEVICE_ID,
	     SERVICE_START,
	     (char *) NULL,
	     (char *) NULL);

  if (err != 0)
    {
	  MhwTraces (0, "NDS::Error SERVICE_START = 0x%x", err);
    }
  
  return err;
}



#define PCR_MASTER_MODE   0
#define VIDEO_MASTER_MODE 1
Int32 setSynchro(Card8 syncMode)
{
  Int32 err=0;
  Card8 buff[1];
  Card8 *pBuff;

  pBuff = &buff[0];
  MHW_BUFFER_WRITE_VALUE8(pBuff, syncMode);

  err = Call(SERVICEClientId,
	     SERVICE_DEVICE_ID,
	     SERVICE_SET_SYNCHRO,
	     (char *) &buff[0],
	     (char *) NULL);

  if (err != 0)
    {
	  MhwTraces (0, "NDS::Error SERVICE_SET_SYNCHRO = 0x%x", err);
    }
  
  return err;
}

/*
****************************************************
*
*              SECTION LOADING
*
****************************************************
*/
void resetBuffers()
{
  register Int32 i;
  for(i = 0; i < MLOAD_BUFF_SIZE; i++)
    {
      mloadBuffer[i] = 0x00;
    }
  for (i = 0; i < 4; i++)
    {
      hardFilterValue[i] = 0x00;
      hardFilterMask[i]  = 0x00;
    }
}

void devFillFilter(char **PBuff)
{
  char *hard_filter_value = (char *)hardFilterValue;
  char *hard_filter_mask  = (char *)hardFilterMask;
  char *soft_filter_value = (char *)softFilterValue;
  char *soft_filter_mask  = (char *)softFilterMask;
  Int16 tmp16;

  register Int32 i;

  Card8 *buff_ptr1 = (Card8 *)*PBuff;
  Card8 *buff_ptr2 = buff_ptr1 + FILTER_LENGTH;

  /* Hard Filter Value and Mask */
  for (i = 0; i < FILTER_LENGTH; i++)
    {
      *buff_ptr1++ = (Card8) *(hard_filter_value++);
      *buff_ptr2++ = (Card8) *(hard_filter_mask++);
    }

  /** Forward the written buffer **/
  buff_ptr1 = buff_ptr2;
  
  /* Soft Filter OffSet */
  tmp16 = 0;
  MHW_BUFFER_WRITE_VALUE16(buff_ptr1, tmp16);
  
  /* Soft Filter Value and Mask */
  buff_ptr2 = buff_ptr1 + FILTER_LENGTH;

  for (i = 0; i < FILTER_LENGTH; i++)
    {
      *buff_ptr1++ = (Card8) *(soft_filter_value++);
      *buff_ptr2++ = (Card8) *(soft_filter_mask++);
    }

  /** Forward the written buffer **/
  *PBuff = (char *)buff_ptr2;
	
  return;
}


void setPositiveMode(char **PBuff)
{
  register Int32 i;

  Card8 *buff_ptr1 = (Card8 *)*PBuff;
  Card8 *buff_ptr2 = buff_ptr1 + FILTER_LENGTH;

  /* Hard Filter & Soft Filter Mode Bytes set to 1 */
  for (i = 0; i < FILTER_LENGTH; i++)
    {
      *buff_ptr1++ = (Card8) 0xFF;
      *buff_ptr2++ = (Card8) 0xFF;
    }

  /** Forward the written buffer **/
  *PBuff = (char *)buff_ptr2;
	
  return;
}


/*
*
* Abort SECTIONS ON DMX 0
*
*/
Int32 abortSections(Int32 loadID)
{
  Int32 err;
  Card16 tmp16;
  Card8 buff[2];
  Card8 *pBuff;

/*   snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::abortSections : ID = %d\n", loadID); MhwTraces(1, buffTrace); */
  tmp16 = (Card16) loadID;
  pBuff = &buff[0];
  MHW_BUFFER_WRITE_16(pBuff, tmp16);
  pBuff = &buff[0];
  

  err = Call(MLOAD0ClientId,
	     MLOAD0_DEVICE_ID,
	     MLOAD_LOAD_ABORT,
	     &buff[0],
	     (char*) NULL);

  if (err != 0)
    {
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Error MLOAD0_ABORT ID = %d / Err = %d", loadID,err); MhwTraces(1, buffTrace);
    }

  return err;
}

Int32 loadSections(Card16 pid, Card8 tid)
{
  Card32 tmp32;
  Card16 tmp16;
  Card8  tmp8;
  Card8  out[2];
  char   *pBuff;
  Int32  loadId,err;
  
  if (zapper_debug) MhwTraces (0, "NDS::MLOAD0_SECTION_ALL(pid = %d, tid = %d)", pid, tid);
  resetBuffers();
  
  /* Values that never change */
  pBuff = (char *) &mloadBuffer[0];                  /* Go offset 0            */
  MHW_BUFFER_WRITE_16(pBuff, pid);                   /* PID                    */
  tmp8 = (Card8) -1;MHW_BUFFER_WRITE_8(pBuff, tmp8); /* NO DESCRAMBLER ID      */

  pBuff = (char *) &mloadBuffer[0], pBuff+=40;       /* Go offset 40           */
  tmp16 = 2048;MHW_BUFFER_WRITE_16(pBuff, tmp16);    /* SECTION LENGTH         */
  tmp8  = 0;MHW_BUFFER_WRITE_8(pBuff, tmp8);         /* CRC32                  */

  pBuff = (char *) &mloadBuffer[0], pBuff+=60;       /* Go offset 60           */
  tmp32 = 0;MHW_BUFFER_WRITE_32(pBuff, tmp32);       /* BUFFER_OFFSET 0        */
  tmp8  = 0;MHW_BUFFER_WRITE_8(pBuff, tmp8);         /* EVENT MODE             */

  tmp32 = 0;MHW_BUFFER_WRITE_32(pBuff, tmp32);       /* CALL BACK 1            */
  tmp32 = 0;MHW_BUFFER_WRITE_32(pBuff, tmp32);       /* CALL BACK 2            */

  hardFilterValue[0]   = tid;
  hardFilterMask[0]    = 0xFF;
  

  pBuff = &mloadBuffer[0], pBuff += 6;
  devFillFilter(&pBuff);
  
  pBuff = &mloadBuffer[0], pBuff += 44;
  setPositiveMode(&pBuff);

  err = IO(MLOAD0ClientId,
	   MLOAD0_DEVICE_ID,
	   MLOAD_SECTION_ALL,
	   MLOAD0_SECTION_ALL_EVT_VAL,
	   (char *) &mloadBuffer[0],
	   (char *) &out[0]);

  if (err == 0)
    {
      pBuff = &out[0]; 
      MHW_BUFFER_READ_16(pBuff, tmp16);
      loadId = (Int32) tmp16;
      if (zapper_debug) MhwTraces (0, "NDS::LoadID = %d FOR MLOAD0", loadId);
    }
  else
    {
      loadId = (Int32) -1;
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Error MLOAD0_SECTION_ALL = 0x%X", err); MhwTraces(1, buffTrace);
    }


  return loadId;
}


/*
*
* LOAD SECTIONS ON DMX 1 with no TID filter
*
*/
Int32 abortSectionsIPMPE(Int32 loadID)
{
  Int32 err;
  Card16 tmp16;
  Card8 buff[2];
  Card8 *pBuff;

  if (zapper_debug) MhwTraces (0, "NDS::abortSectionsIPMPE : ID = %d\n", loadID);
  tmp16 = (Card16) loadID;
  pBuff = &buff[0];
  MHW_BUFFER_WRITE_16(pBuff, tmp16);
  pBuff = &buff[0];
  

  err = Call(MLOAD1ClientId,
	     MLOAD1_DEVICE_ID,
	     MLOAD_LOAD_ABORT,
	     &buff[0],
	     (char*) NULL);

  if (err != 0)
    {
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Error MLOAD1_ABORT SECTION IPMPE = 0x%X", err); MhwTraces(1, buffTrace);
    }

  return err;
}

Int32 loadSectionsIPMPEPID(Card16 pid)
{
  Card32 tmp32;
  Card16 tmp16;
  Card8  tmp8;
  Card8  out[2];
  char   *pBuff;
  Int32  loadId,err;
  
  if (zapper_debug) MhwTraces (0, "NDS::-->MLOAD1 loadSectionsIPMPE(pid = %d)", pid);
  resetBuffers();
  
  /* Values that never change */
  pBuff = (char *) &mloadBuffer[0];                  /* Go offset 0            */
  MHW_BUFFER_WRITE_16(pBuff, pid);                   /* PID                    */
  tmp8 = (Card8) -1;MHW_BUFFER_WRITE_8(pBuff, tmp8); /* NO DESCRAMBLER ID      */

  pBuff = (char *) &mloadBuffer[0], pBuff+=40;       /* Go offset 40           */
  tmp16 = 2048;MHW_BUFFER_WRITE_16(pBuff, tmp16);    /* SECTION LENGTH         */
  tmp8  = 0;MHW_BUFFER_WRITE_8(pBuff, tmp8);         /* CRC32                  */

  pBuff = (char *) &mloadBuffer[0], pBuff+=60;       /* Go offset 60           */
  tmp32 = 0;MHW_BUFFER_WRITE_32(pBuff, tmp32);       /* BUFFER_OFFSET 0        */
  tmp8  = 0;MHW_BUFFER_WRITE_8(pBuff, tmp8);         /* EVENT MODE             */

  tmp32 = 0;MHW_BUFFER_WRITE_32(pBuff, tmp32);       /* CALL BACK 1            */
  tmp32 = 0;MHW_BUFFER_WRITE_32(pBuff, tmp32);       /* CALL BACK 2            */

  pBuff = &mloadBuffer[0], pBuff += 6;
  devFillFilter(&pBuff);
  
  pBuff = &mloadBuffer[0], pBuff += 44;
  setPositiveMode(&pBuff);

  err = IO(MLOAD1ClientId,
	   MLOAD1_DEVICE_ID,
	   MLOAD_SECTION_ALL,
	   MLOAD1_SECTION_ALL_EVT_VAL,
	   (char *) &mloadBuffer[0],
	   (char *) &out[0]);

  if (err == 0)
    {
      pBuff = &out[0]; 
      MHW_BUFFER_READ_16(pBuff, tmp16);
      loadId = (Int32) tmp16;
      
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::MLOAD1 Section PID %d LoadID = %d", pid,loadId); MhwTraces(1, buffTrace);
    }
  else
    {
      loadId = (Int32) -1;
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Error MLOAD1_SECTION_ALL = 0x%X on pid %d", err,pid); MhwTraces(1, buffTrace);
    }


  return loadId;
}


Int32 loadSectionsIPMPEPID_CB(Card16 pid)
{
  Card32 tmp32;
  Card16 tmp16;
  Card8  tmp8;
  Card8  out[2];
  char   *pBuff;
  Int32  loadId,err;
  unsigned long *ptmp;
  
  if (zapper_debug) MhwTraces (0, "NDS::MLOAD1_SECTION_BY_FRAME_CB PID = %d", pid);
  resetBuffers();
  
  /* Values that never change */
  pBuff = (char *) &mloadBuffer[0];                  /* Go offset 0            */
  MHW_BUFFER_WRITE_16(pBuff, pid);                   /* PID                    */
  tmp8 = (Card8) -1;MHW_BUFFER_WRITE_8(pBuff, tmp8); /* NO DESCRAMBLER ID      */

  pBuff = (char *) &mloadBuffer[0], pBuff+=40;       /* Go offset 40           */
  tmp16 = 2048;MHW_BUFFER_WRITE_16(pBuff, tmp16);    /* SECTION LENGTH         */
  tmp8  = 0;MHW_BUFFER_WRITE_8(pBuff, tmp8);         /* CRC32                  */

  pBuff = (char *) &mloadBuffer[0], pBuff+=60;       /* Go offset 60           */
  tmp32 = 0;MHW_BUFFER_WRITE_32(pBuff, tmp32);       /* BUFFER_OFFSET 0        */
  tmp8  = 0;MHW_BUFFER_WRITE_8(pBuff, tmp8);         /* EVENT MODE             */

  ptmp = &s_CBADDS[0];
  tmp32 = *ptmp;MHW_BUFFER_WRITE_32(pBuff, tmp32);   /* CALL BACK 1            */
/*   snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::CALL BACK 1 @ = 0x%x", tmp32); MhwTraces(1, buffTrace); */
  ptmp++; tmp32 = *ptmp;
  MHW_BUFFER_WRITE_32(pBuff, tmp32);                 /* CALL BACK 2            */
/*   snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::CALL BACK 2 @ = 0x%x", tmp32); MhwTraces(1, buffTrace); */

  pBuff = &mloadBuffer[0], pBuff += 6;
  devFillFilter(&pBuff);
  
  pBuff = &mloadBuffer[0], pBuff += 44;
  setPositiveMode(&pBuff);

  err = IO(MLOAD1ClientId,
	   MLOAD1_DEVICE_ID,
	   MLOAD_SECTION_BY_FRAME_CB,
	   MLOAD1_SECTION_ALL_EVT_VAL,
	   (char *) &mloadBuffer[0],
	   (char *) &out[0]);

  if (err == 0)
    {
      pBuff = &out[0]; 
      MHW_BUFFER_READ_16(pBuff, tmp16);
      loadId = (Int32) tmp16;
      
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::MLOAD1_SECTION_BY_FRAME_CB PID %d / LoadID = %d", pid,loadId); MhwTraces(1, buffTrace);
    }
  else
    {
      loadId = (Int32) -1;
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Error MLOAD1_SECTION_BY_FRAME_CB = 0x%X on pid %d", err,pid); MhwTraces(1, buffTrace);
    }


  return loadId;
}


/*
****************************************************
*
*              TUNING
*
****************************************************
*/
Int32 getFreqInfo(void)
{
  Int32 err;
  Card8 *pBuff;
  Card32 tmp32;
  
  err = Call(TUNERClientId,
	     TUNER_DEVICE_ID,
	     TUNER_FREQ_INFO,
	     (char*) NULL,
	     &tunerBuffOut[0]);


  pBuff = &tunerBuffOut[0];

  freqMin = MHW_BUFFER_READ_VALUE32(pBuff);
  freqMax = MHW_BUFFER_READ_VALUE32(pBuff);
  tmp32   = MHW_BUFFER_READ_VALUE32(pBuff);
  
  
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::***********************************"); MhwTraces(1, buffTrace);
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::*** TUNER INFORMATION"); MhwTraces(1, buffTrace);
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::*** FREQ MIN = %d", freqMin); MhwTraces(1, buffTrace);
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::*** FREQ MAX = %d", freqMax); MhwTraces(1, buffTrace);
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::*** FREQ INC = %d", tmp32); MhwTraces(1, buffTrace);
  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::***********************************"); MhwTraces(1, buffTrace);

  return err;
}


Int32 tuneCarrier(unsigned long freq)
{
  Int32 err;
  Card8 *pBuff;

  snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::tuneCarrier %d KHz",(((unsigned int)freq)/1000)); MhwTraces(1, buffTrace);

  pBuff = &tunerBuffIn[0];
  MHW_BUFFER_WRITE_32(pBuff, freq);      /* freq 4 bytes           */
  MHW_BUFFER_WRITE_8(pBuff,  D_SYMB);    /* symbol rate 1 byte     */
  MHW_BUFFER_WRITE_8(pBuff,  C_CODE);    /* convolutiv code 1 byte */
  MHW_BUFFER_WRITE_8(pBuff,  POLAR);     /* polar 1 byte           */
  MHW_BUFFER_WRITE_8(pBuff,  CMD_AUX);   /* cmd aux 1 byte         */
  MHW_BUFFER_WRITE_8(pBuff,  ALIM_LNB);  /* alim lnb               */
  MHW_BUFFER_WRITE_8(pBuff,  CAR_TYPE);  /* carrier type           */
  MHW_BUFFER_WRITE_8(pBuff,  IQ_MODE);   /* iq mode                */
  MHW_BUFFER_WRITE_8(pBuff,  RF_SWITCH); /* rf switch              */
  MHW_BUFFER_WRITE_8(pBuff,  TRELLIS);   /* trellis                */
  MHW_BUFFER_WRITE_8(pBuff,  DVB_PSK);
  MHW_BUFFER_WRITE_8(pBuff,  ROLL_OFF);
  MHW_BUFFER_WRITE_8(pBuff,  CODING_MOD);
  MHW_BUFFER_WRITE_8(pBuff,  FEC_FRAME);


#ifdef DBGTUNER
  MhwTraces(1, "NDS::Before TUNER_TUNING_SET");
#endif
  err = IO(TUNERClientId,
	   TUNER_DEVICE_ID,
	   TUNER_TUNING_SET,
	   TUNER_TUNING_SET_EVT_VAL,
	   &tunerBuffIn[0],
	   &tunerBuffOut[0]);
#ifdef DBGTUNER
  MhwTraces(1, "NDS::After TUNER_TUNING_SET");
#endif

  return err;
}


Int32 afterTuningSet(Int32 adrBuff, Int16 error)
{
  Int32 err;

#ifdef DBGTUNER
  MhwTraces(1, "NDS::-->afterTuningSet()");
#endif

  if (adrBuff == 0)
    {
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::afterTuningSet adrBuff is null"); MhwTraces(1, buffTrace);
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::afterTuningSet error = %d / 0x%x",error,error); MhwTraces(1, buffTrace);
    }

  if (error != 0)
    {
#ifdef DBGTUNER
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::afterTuningSet error = %d / 0x%x",error,error); MhwTraces(1, buffTrace);
#endif
      MhwTraces(1, "NDS::!!! No Carrier detected !!!");
      MhwTraces(1, "NDS::!!! UNABLE TO START LOOP TESTS !!!");

      MhwTraces(1, "NDS::!!! GOT TO TUNE FIRST !!!");
      err = -1;
    }
  else
    {

      Card32 freq;
      Card8 agc,ber;
      Card8 *pBuff;

      pBuff = &tunerBuffOut[0];

      freq = MHW_BUFFER_READ_VALUE32(pBuff);
      pBuff = &tunerBuffOut[0];
      pBuff+=6;
      agc = MHW_BUFFER_READ_VALUE8(pBuff);
      ber = MHW_BUFFER_READ_VALUE8(pBuff);


      MhwTraces(1, "NDS::\n!!! Carrier detected !!!");
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Freq = %d",freq); MhwTraces(1, buffTrace);
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Agc  = %d",agc); MhwTraces(1, buffTrace);
      snprintf(buffTrace, BUFFER_TRACES_LEN, "NDS::Ber  = %d\n",ber); MhwTraces(1, buffTrace);

#ifdef TUNE_AT_THE_BEGINNING 
      processTransportStream();
#endif /* TUNE_AT_THE_BEGINNING */
    }
  
#ifdef DBGTUNER
  MhwTraces(1, "NDS::<--afterTuningSet()");
#endif
  return err;
}


static int s_ServiceBeingPlayed   = 0;
static int s_LoopStackStarted = 0;
static int s_PatLoading = 0;
Int32 playRegularService(unsigned short pid_v, unsigned short pid_a)
{
  Int32 err = 0;
  
  if (zapper_debug) MhwTraces(0, "\nNDS::playRegularService TEST => pid video=%d / pid audio= %d", pid_v, pid_a);

  if (s_ServiceBeingPlayed == 1)
    {
      err = stopService();
	  if (err) MhwTraces (0, "NDS::playRegularService TEST : stop service <error : %d>\n", err);
      s_ServiceBeingPlayed = 0;
    }

  if (s_PatLoading == 1)
    {
      err = abortSections(s_loadIDPAT);
	  if (err) MhwTraces (0, "NDS::playRegularService TEST : abort sections <id : %d / error : %d>\n", s_loadIDPAT, err);
	  s_PatLoading = 0;
    }
  
  err = demux_chunk_onoff (0, 0, s_loadIDIPMPE_CB);
  if (err == -1)
    {
	  return err;
    }
  
  err = configureDEMUX0(TUNER_SOURCE); 
  if (err) MhwTraces (0, "NDS::playRegularService TEST : configureDEMUX0(TUNER_SOURCE)  <error : %d>\n", err);
  err = configureDEMUX1(DISCONNECT);
  if (err) MhwTraces (0, "NDS::playRegularService TEST : configureDEMUX1(DISCONNECT)  <error : %d>\n", err);
  err = setPIDs(pid_v, pid_a); 
  if (err) MhwTraces (0, "NDS::playRegularService TEST : setPIDs  <error : %d>\n", err);
  err = setSynchro(PCR_MASTER_MODE);
  if (err) MhwTraces (0, "NDS::playRegularService TEST : setSynchro(PCR_MASTER_MODE)  <error : %d>\n", err);
  err = startService();
  if (err) MhwTraces (0, "NDS::playRegularService TEST :  startService <error : %d>\n\n", err);
  s_ServiceBeingPlayed = 1;

  return err;
}

Int32 playLoopService(unsigned short pidouter, unsigned short pid_v, unsigned short pid_a)
{
  Int32 err = 0;

  if (zapper_debug) MhwTraces (0, "\nNDS::playLoopService TEST : outer:%d / inner piodvideo:%d / inner pid audio:%d\n",
			 pidouter, pid_v, pid_a);
  if (s_ServiceBeingPlayed == 1)
    {
      err = stopService();
	  if (err) MhwTraces (0, "NDS::playLoopService TEST : stop service <error : %d>\n", err);
      s_ServiceBeingPlayed = 0;
    }

  if (s_PatLoading == 1)
    {
      err = abortSections(s_loadIDPAT);
	  if (err) MhwTraces (0, "NDS::playLoopService TEST : abort section <id: %d / error : %d>\n", s_loadIDPAT, err);
	  s_PatLoading = 0;
    }
  
  err = demux_chunk_onoff (1, INJECTION, s_loadIDIPMPE_CB);

  if (err == -1)
    {
	  return err;
    }
  
  err = configureDEMUX0(CHUNK_SOURCE); 
  if (err) MhwTraces (0, "NDS::playLoopService TEST : configureDEMUX0(CHUNK_SOURCE)  <error : %d>\n", err);
  err = configureDEMUX1(TUNER_SOURCE);
  if (err) MhwTraces (0, "NDS::playLoopService TEST : configureDEMUX1(TUNER_SOURCE)  <error : %d>\n", err);
  err = setPIDs(pid_v, pid_a); 
  if (err) MhwTraces (0, "NDS::playLoopService TEST : setPIDs  <error : %d>\n", err);
  err = setSynchro(VIDEO_MASTER_MODE);
  if (err) MhwTraces (0, "NDS::playLoopService TEST : setSynchro(VIDEO_MASTER_MODE)  <error : %d>\n", err);
  err = startService();
  if (err) MhwTraces (0, "NDS::playLoopService TEST :  startService <error : %d>\n", err);
  s_ServiceBeingPlayed = 1;


  /* Start loading sections */
  s_loadIDIPMPE_CB = loadSectionsIPMPEPID_CB((Card16) pidouter);
  if (zapper_debug) MhwTraces (0, "NDS::playLoopService TEST : Start loading sections <ID : %d>\n\n", s_loadIDIPMPE_CB);

  return err;
}


extern unsigned short trp_pid_video;
extern unsigned short trp_pid_audio;

Int32 playLoopVideoSample(void)
{
  Int32 err;
  
  MhwTraces(1, "\n\nNDS::playLoopVideoSample TEST");

  if (s_ServiceBeingPlayed == 1)
    {
      err = stopService();
      s_ServiceBeingPlayed = 0;
    }

  if (s_PatLoading == 1)
    {
      err = abortSections(s_loadIDPAT);
	  s_PatLoading = 0;
    }
  
  err = demux_chunk_onoff (1, INJECTION, s_loadIDIPMPE_CB);

  if (err == -1)
    {
	  return err;
    }

  err = configureDEMUX0(CHUNK_SOURCE); 
  err = configureDEMUX1(TUNER_SOURCE);
  err = setPIDs(trp_pid_video, trp_pid_audio); 
  err = setSynchro(VIDEO_MASTER_MODE);
  err = startService();
  s_ServiceBeingPlayed = 1;


  /* Start loading sections */
	MhwSimulTRPInjection ();
	
  return err;
}

Int32 directInjection_of_VideoSample(unsigned short pid_v, unsigned short pid_a) {
  Int32 err;
  
  MhwTraces(1, "\n\nNDS::directInjection_of_VideoSample TEST");

  if (s_ServiceBeingPlayed == 1)
    {
      err = stopService();
      s_ServiceBeingPlayed = 0;
    }

  if (s_PatLoading == 1)
    {
      err = abortSections(s_loadIDPAT);
	  s_PatLoading = 0;
    }
  
  err = demux_chunk_onoff (1, INJECTION, s_loadIDIPMPE_CB);

  if (err == -1)
    {
	  return err;
    }

  err = configureDEMUX1(TUNER_SOURCE);
  err = setPIDs(pid_v, pid_a); 
  err = setSynchro(VIDEO_MASTER_MODE);
  err = startService();
  s_ServiceBeingPlayed = 1;


  /* Start loading sections */
	MhwSimulTRPInjection ();
	
  return err;
}

Int32 getLoopPAT(unsigned short pid)
{
  Int32 err;
  
  MhwTraces(1, "\n\nNDS::getLoopPAT TEST");  

  if (s_ServiceBeingPlayed == 1)
    {
      err = stopService();
      s_ServiceBeingPlayed = 0;
    }

  if (s_PatLoading == 1)
    {
      err = abortSections(s_loadIDPAT);
	  s_PatLoading = 0;
    }

  err = demux_chunk_onoff (1, INJECTION, s_loadIDIPMPE_CB);

  if (err == -1)
    {
	  return err;
    }

  err = configureDEMUX0(CHUNK_SOURCE); 
  err = configureDEMUX1(TUNER_SOURCE);
 
  s_loadIDPAT = loadSections(0x0000, 0x00);
  s_PatLoading = 1;

  /* Start loading sections */
  s_loadIDIPMPE_CB = loadSectionsIPMPEPID_CB((Card16) pid);

  return err;
}


Int32 processTransportStream(void)
{
  Int32 err=0;

 

 MhwTraces(1, " ");
 MhwTraces(1, " ");
 MhwTraces(1, "NDS::START LOOP TESTS");
 
  return err;
}


/* #ifdef ZAPPER_LOCAL_TEST */
/* void net_notify (int sig); */
/* void net_notify (int sig) { */

/* (void) sig; */

/* } */
/* #endif */



int testInit(void) {
  Int32 error;
#ifdef ZAPPER_LOCAL_TEST

  unsigned char info;

#if 0
  error = MHOK_init();/* MHOK initialization */
  if (error == -1) {
    printf("unable to initialize MHOK module\n");
  }
  
  if (error != -1) MhwTraces("\nMHOK Initialization -> OK\n");
#endif

  if ((error = MhwMemInit(0.05, 0)) != 0)
    {
      printf("MhwMemInit has failed error=%d", error);
      return -1;
    }

 
  info = (unsigned char) 0x01;
  error = InitTrace(&info,&error);
#endif /* ZAPPER_LOCAL_TEST */

  s_loadIDIPMPE = 0;
  s_loadIDPAT   = 0;
  s_loadIDIPMPE_CB = 0;
  

  if (zapper_debug) MhwTraces (0, "\n\nNDS::!!! zapper V3.0 !!!");
  initDevices();
  getFreqInfo();
#ifdef TUNE_AT_THE_BEGINNING
  tuneCarrier(GET_FREQUENCY(0));
#else /* TUNE_AT_THE_BEGINNING */
  processTransportStream();
#endif /* TUNE_AT_THE_BEGINNING */

  /**
   * injector process initialization
   * this initialisation is made only once
   */
  MhwchunkprocessgetCallBacks(s_CBADDS);
  MhwChunkProcessInjectionONOFF(INJECTION); /* injection is enabled */
  error = MhwChunkProcessInit((long) DEMUX0ClientId);

  return 0;
}

/*************************************/
/* MAIN FUNCTION                     */
/*************************************/

#ifdef ZAPPER_LOCAL_TEST
void run(void)
#else /* !ZAPPER_LOCAL_TEST */

void *zapper_thread(void* args);

int initZapper(void)
#endif /* ZAPPER_LOCAL_TEST */
{
#ifndef ZAPPER_LOCAL_TEST
  net_thread_create ("loop_zapper", 30 /* MHOK_MIN_P4_PRIO - 2*/, zapper_thread, (void*)0);

#else /* ZAPPER_LOCAL_TEST */

  testInit();
  
  mhwEvtCatch((int) -1);

  while(1)
    {
      mhwEvtCatch((int) 0);
    }
  MhwTraces(1, "NDS::MVM Killed");

#endif /* ZAPPER_LOCAL_TEST */
  return;
}

#ifndef ZAPPER_LOCAL_TEST
void *zapper_thread(void* args) {
  (void)args;
#ifdef LOOP_CPU_USE
  net_thread_create ("idle_time_2", 0/**/, loop_idle, (void*)0);
#endif /* LOOP_CPU_USE */
  MhwTraces (1, "### >>> zapper event catcher thread ID = 0x%x <<< ###\n", net_thread_id () );
  testInit();

  mhwEvtCatch((int) -1);

  while(1)
    {
      mhwEvtCatch((int) 0);
    }
  MhwTraces(1, "NDS::MVM Killed");

  return NULL;
}
#endif /* ZAPPER_LOCAL_TEST */

/**
 * onoff : 0 or 1
 * 0 : stop
 * 1 : start
 **
 * in case onoff == 1 => injection_mode : NO_INJECTION or INJECTION
 **
 * loadid : mload command id
 */
int demux_chunk_onoff (int onoff, int injection_mode, int loadid) {
  int err = -1;
  if (onoff == 0) {
	(void)injection_mode;/* ignored : to avoid compiler warn */
	if (s_LoopStackStarted == 1)
	  {
		err = abortSectionsIPMPE(loadid);
		err = MhwChunkProcessStop();
		s_LoopStackStarted = 0;
	  }
  }

  if (onoff == 1) {
	if (s_LoopStackStarted == 1)
	  {
		err = abortSectionsIPMPE(loadid);
		err = MhwChunkProcessStop();
		s_LoopStackStarted = 0;
	  }
      if (zapper_debug) MhwTraces (0, "NDS::starting chunk process (injection is %s) ....", (injection_mode == NO_INJECTION) ? "disabled" : "enabled");
      MhwChunkProcessInjectionONOFF(injection_mode);
      err = MhwChunkProcessStart();
	  if (err == -1) {
		MhwTraces (0, "The Injector Process is not yet initialized / it cannot be started");
		return -1;
	  }
      if (zapper_debug) MhwTraces (0, "NDS::chunk process is started\n");
      s_LoopStackStarted = 1;
  }


  return 0;
}

Int32 testCallBack(unsigned short pid, int injection_onoff)
{
  Int32 err;
/*   MhwTraces (0, "\n\nNDS::testCallBack TEST : pid=%d / %s", (injection_onoff == INJECTION) ? "with injection" : "without injection"); */

  if (s_ServiceBeingPlayed == 1)
    {
      err = stopService();
      s_ServiceBeingPlayed = 0;
    }

  if (s_PatLoading == 1)
    {
      err = abortSections(s_loadIDPAT);
	  s_PatLoading = 0;
    }

  demux_chunk_onoff (0, 0, s_loadIDIPMPE_CB);            /* stop injection pump */
  demux_chunk_onoff (1, injection_onoff, 0);                /* start injection pump */

  err = configureDEMUX0(CHUNK_SOURCE); 
  err = configureDEMUX1(TUNER_SOURCE);


  /* Start loading sections */
  s_loadIDIPMPE_CB = loadSectionsIPMPEPID_CB((Card16)pid);

  return err;
  
}

void playAnyService(int choice) {
  int err;
  switch (choice) {
  case NORMALE_SERVICE :
	if (zapper_debug) MhwTraces (0, "playAnyService : playRegularService\n");
	err = playRegularService(GET_OUTER_PID_VIDEO(0,0), GET_OUTER_PID_AUDIO(0,0));
	break;
  case LOOP_SERVICE_2 :
	if (zapper_debug) MhwTraces (0, "playAnyService : playLoopService 2 Mbs\n");
	err = playLoopService(GET_PID_OUTER(LOOP_RATE_2), GET_INNER_PID_VIDEO(LOOP_RATE_2,0), GET_INNER_PID_AUDIO(LOOP_RATE_2,0));
	break;
  case LOOP_SERVICE_4 :
	if (zapper_debug) MhwTraces (0, "playAnyService : playLoopService 4 Mbs\n");
	err = playLoopService(GET_PID_OUTER(LOOP_RATE_4), GET_INNER_PID_VIDEO(LOOP_RATE_4,0), GET_INNER_PID_AUDIO(LOOP_RATE_4,0));
	break;
  case LOOP_SERVICE_6 :
	if (zapper_debug) MhwTraces (0, "playAnyService : playLoopService 6 Mbs\n");
	err = playLoopService(GET_PID_OUTER(LOOP_RATE_6), GET_INNER_PID_VIDEO(LOOP_RATE_6,0), GET_INNER_PID_AUDIO(LOOP_RATE_6,0));
	break;
  case LOOP_SERVICE_10 :
	if (zapper_debug) MhwTraces (0, "playAnyService : playLoopService 10 Mbs\n");
	err = playLoopService(GET_PID_OUTER(LOOP_RATE_10), GET_INNER_PID_VIDEO(LOOP_RATE_10,0), GET_INNER_PID_AUDIO(LOOP_RATE_10,0));
	break;
  default:
	MhwTraces (0, "playAnyService : choice not supported (%d)\n", choice);
	break;
  }
}

void *zapp_process(void* args) {
  unsigned int i = 0;
  MhwTraces (1, "### >>> zapper thread ID = 0x%x <<< ###\n", net_thread_id () );
  while (zapp_process_active) {
	playAnyService (i % TEST_SCENARIO_LENGTH);
	i++;
	MhwNetSleep (5); /* every 100 msec */
  }
  return 0;
}

#ifdef LOOP_CPU_USE
static unsigned int c1 = 0, c2 = 0; /* time = (c2 != 0) ? c1 * c2 : c1 */
void *loop_idle (void *args) {
  MhwTraces (1, "### >>> loop_idle thread ID = 0x%x <<< ###\n", net_thread_id () );
  for (;;) {
	c1++;
	if (c1 == 0)
	  c2 ++;
  }
}
#endif /* LOOP_CPU_USE */
#endif /* USE_IP_NATIF_ZAPPER */
