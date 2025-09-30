/* 
**  PROJECT   	 : CMA-S
**  PACKAGE  	 : 
**
**  COMPONENT	 : 
**  IDENTIFIER	 : $Id: ip_zapper.c,v 1.14 2006/12/14 16:01:51 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 12 Decembre 2006 (16:39) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/

/* #define TSTU_RUN */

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
#include <port/MhwNetMemory.h>
#include <util/util.h>

#define CHUNK_SOURCE      6
#define TUNER_SOURCE      2
#define PCR_MASTER_MODE   0
#define VIDEO_MASTER_MODE 1

extern int initZapper(void);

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

static Int32 setPIDType(Int16 video, Int16 audio, unsigned char vtype, unsigned char atype);
extern int start_ip_service (char *group, unsigned short port);
extern int stop_ip_service  (char *group, unsigned short port);
extern void ip_tuner_init   (void);

#ifndef TSTU_RUN

static int zapp_process_active = 0;
static void *zapp_process(void* args);


static int playIPService(int index);
static int stopIPService(int index);

#include "ip_params.h"
extern struct Service_ID ip_service_maddr [];
extern int ip_service_count;

static int current_service = -1;
static int s_ServiceBeingPlayed   = 0;

/* Int32 loadSections(Card16 pid, Card8 tid); */
static int pat_section_id = -1;
static int nit_section_id = -1;
static int   pat_printed = 0;

#ifdef INJ_LOCAL_STREAM
extern unsigned short trp_pid_video;
extern unsigned short trp_pid_audio;
#endif /* INJ_LOCAL_STREAM */

Int32 playIPService(int index) {
  Int32 err = 0;
#ifndef INJ_LOCAL_STREAM

  if (zapper_debug) {
	MhwTraces (0, "playIPService : ip=%s / port=%d / pid v=%d / pid a=%d / pid v type = %d / pid a type = %d\n",
			 ip_service_maddr[index].name, ip_service_maddr[index].port, ip_service_maddr[index].pid_v, ip_service_maddr[index].pid_a,
			   ip_service_maddr[index].pid_type_v, ip_service_maddr[index].pid_type_a);
  }
  if (index == current_service) {
	MhwTraces (0, "playIPService : service already started (%d)\n", index);
	return 0;
  }

  if (index < 0 || index >= ip_service_count) {
	MhwTraces (0, "playIPService : bad service id (%d)\n", index);
	return 0;
  }

  if (s_ServiceBeingPlayed == 1)
    {
	  err = stopIPService (current_service);
	  if (err)
		MhwTraces (0, "playIPService : stopIPService failed <error : %d>\n", err);
      s_ServiceBeingPlayed = 0;
    }
	 
#endif /* INJ_LOCAL_STREAM */

  err = MhwChunkProcessStart();
  if (err == -1) {
	MhwTraces (0, "The Injector Process is not yet initialized / it cannot be started");
	return -1;
  }
  if (zapper_debug) MhwTraces (0, "### chunk process is started\n");

#if ((!defined(TSTU_RUN)) && !(defined (ST40_CC5_1_0)))
  err = configureDEMUX0(CHUNK_SOURCE); 
  if (err) MhwTraces (0, "### playIPService TEST : configureDEMUX0(CHUNK_SOURCE)  <error : %d>\n", err);
#endif /* TSTU_RUN && !ST40_CC5_1_0 */

/*   err = configureDEMUX1(TUNER_SOURCE); */
/*   if (err) MhwTraces (0, "### playIPService TEST : configureDEMUX1(TUNER_SOURCE)  <error : %d>\n", err); */
#ifndef INJ_LOCAL_STREAM
  if (ip_service_maddr[index].pid_v != 0 &&  ip_service_maddr[index].pid_a != 0) {
	err = setPIDType(ip_service_maddr[index].pid_v, ip_service_maddr[index].pid_a, ip_service_maddr[index].pid_type_v, ip_service_maddr[index].pid_type_a);
	if (err) MhwTraces (0, "### playIPService TEST : setPIDs  <error : %d>\n", err);

#if ((!defined(TSTU_RUN)) && !(defined (ST40_CC5_1_0)))
	err = setSynchro(VIDEO_MASTER_MODE);
	if (err) MhwTraces (0, "### playIPService TEST : setSynchro(VIDEO_MASTER_MODE)  <error : 0x%x>\n", err);
#endif /* TSTU_RUN && !ST40_CC5_1_0 */

	err = startService();
	if (err) MhwTraces (0, "### playIPService TEST :  startService <error : %d>\n", err);
  }

  s_ServiceBeingPlayed = 1;

  /**/
  current_service = index;
  start_ip_service (ip_service_maddr [index].name, ip_service_maddr [index].port);

  pat_printed = 0;


/*   if (ip_service_maddr[index].pid_v != 0 &&  ip_service_maddr[index].pid_a != 0) */
/* 	pat_section_id = loadSections(0, 0); */
/*   else */
/* 	nit_section_id = loadTableSections(16, 64); */
#else  /* INJ_LOCAL_STREAM */
	err = setPIDs(trp_pid_video, trp_pid_audio); 
	if (err) MhwTraces (0, "### playIPService TEST : setPIDs  <error : %d>\n", err);

#if ((!defined(TSTU_RUN)) && !(defined (ST40_CC5_1_0)))
	err = setSynchro(VIDEO_MASTER_MODE);
	if (err) MhwTraces (0, "### playIPService TEST : setSynchro(VIDEO_MASTER_MODE)  <error : 0x%x>\n", err);
#endif /* !TSTU_RUN && !ST40_CC5_1_0 */

	err = startService();
	if (err) MhwTraces (0, "### playIPService TEST :  startService <error : %d>\n", err);
#endif /* INJ_LOCAL_STREAM */

  return err;
}

Int32 stopIPService(int index) {
  int err = 0;

  if (zapper_debug) MhwTraces (0, "stopIPService : stopping the current service\n");
  
  if (current_service != -1) {
	if (index != current_service) {
	  MhwTraces (0, "stopIPService : BAD SERVICE ID => current = %d / argument = %d\n", current_service, index);
	  return -1;
	}

	if (pat_section_id != -1) 	abortSections(pat_section_id);
	if (nit_section_id != -1) 	abortSections(nit_section_id);

	stop_ip_service (ip_service_maddr [current_service].name, ip_service_maddr [current_service].port);
	current_service = -1;
  }
  
  err = MhwChunkProcessStop ();
  if (err) MhwTraces (0, "playIPService : MhwChunkProcessStop failed <error : %d>\n", err);

  if (ip_service_maddr[index].pid_v != 0 &&  ip_service_maddr[index].pid_a != 0) {
	err = stopService();
  }
  if (err) MhwTraces (0, "playIPService : stopService failed <error : %d>\n", err);
  return err;
}
static int zapp_process_counter = 0;

void *zapp_process(void* args) {
  unsigned int i = 0;
  MhwTraces (1, "### >>> natif zapper thread ID = 0x%x <<< ###\n", net_thread_id () );
  while (zapp_process_active) {
	if (current_service != -1) {
	  i = (current_service + 1) % ip_service_count;
	}
	playIPService (i);
	i++;
	MhwTraces (0, "%d) zapp_process <%d>\n", zapp_process_counter++, i);
	MhwNetSleep (1);

	if (nit_section_id != -1) {
	  abortSections(nit_section_id);
	  nit_section_id = -1;
	}
	if (pat_section_id != -1) {
	  abortSections(pat_section_id);
	  pat_section_id = -1;
	}
	MhwNetSleep (4);
  }
  zapp_process_counter = 0;
  return 0;
}

#endif /* TSTU_RUN */

/* initializations */
int testInit(void) {
  if (zapper_debug) MhwTraces (0, "ZAPPER INITIALISATION");
  initDevices();
#ifdef TUNE_AT_THE_BEGINNING
  tuneCarrier(GET_FREQUENCY(0));
#endif /* TUNE_AT_THE_BEGINNING */

  /**
   * injector process initialization
   * this initialisation is made only once
   */
/* #ifndef TSTU_RUN */
/*   ip_service_count = sizeof (ip_service_maddr) / sizeof (struct Service_ID); */
/* #endif  *//* TSTU_RUN */
  ip_tuner_init ();
  MhwChunkProcessInit((long) DEMUX0ClientId);

  return 0;
}

/*************************************/
/* MAIN FUNCTION                     */
/*************************************/

void *zapper_thread(void* args);
extern int dhcp_renew (unsigned short port);

#define MHW_MANUAL_CONF 1

extern unsigned short mhw_dhcp_port;
#ifdef MHW_MANUAL_CONF
extern unsigned char mhw_mac_address [];
extern char *mhw_ird_ip_address;
extern char *mhw_remote_server_address;
extern char *mhw_ip_host_mask;
extern char *mhw_ip_net_mask;
extern char *mhw_ip_gateway;
#endif /* MHW_MANUAL_CONF */

int initZapper(void) {
  int error = 0;

#ifdef TSTU_RUN
  MhwTraces(1, "\ninitZapper (TSTU_RUN) : dhcp renew ...\n");

#ifndef MHW_MANUAL_CONF
  error = dhcp_renew (mhw_dhcp_port);
#else /* MHW_MANUAL_CONF */
  error = startup_ethernet_interface (mhw_ird_ip_address, mhw_ip_host_mask, mhw_ip_net_mask, mhw_ip_gateway);
#endif /* MHW_MANUAL_CONF */
  if (error < 0)
	return error;
#endif /*  TSTU_RUN*/
  testInit();
  error = (int) net_thread_create ("loop_zapper", 30 /* MHOK_MIN_P4_PRIO - 2*/, zapper_thread, (void*)0);
  if (error == 0)
	error = -1;
  else
	error = 0;
  return error;
}

void *zapper_thread(void* args) {
  (void)args;

  MhwTraces (1, "### >>> zapper event catcher thread ID = 0x%x <<< ###\n", net_thread_id () );
  
#ifndef TSTU_RUN
#ifdef INJ_LOCAL_STREAM
  playIPService(0);
#endif /* INJ_LOCAL_STREAM */
  mhwEvtCatch((int) -1);

  while(1)
    {
      mhwEvtCatch((int) 0);
    }
#endif /* TSTU_RUN */
  MhwTraces(0, "### MVM Killed");

  return NULL;
}

#ifndef TSTU_RUN
static void parsePAT(unsigned char *buffer);
#endif /* TSTU_RUN */

Int32 callbackMLOAD0Device(T_Evt evt) {
  Int32 error,err;
  Int16 code;
  char *pBuff;

  code  = evt.evtCode;
  error = (Int32) evt.error;
  

  switch (code) {
  case MLOAD0_SECTION_ALL_EVT_VAL:      
	if (error == 0 && evt.adrBuff != 0) {
	  /* A section is available */
	  pBuff = (char *) evt.adrBuff;
#ifndef TSTU_RUN
	  parsePAT((unsigned char*)pBuff);
#endif /* TSTU_RUN */
	  /* Delete the table from memory */
	  Device_Free_Buffer(MLOAD0ClientId,
						 pBuff,
						 &err);
	  
	  if (err != 0)
	    {
	      MhwTraces (0,"### Error Device_Free_Buffer / err = 0x%X", err);
	    }
	} else {
	  if (error == E_TIME_OUT)
	    MhwTraces(0, "### \n!!! Cannot load Section: Time Out!!!\n");
	  else if (error == W_SECTION_DONE)
		MhwTraces(0, "### \n Event Mode = 1, a section has been loaded\n");
	  else if (error == E_TIME_OUT_CRC32)
	    MhwTraces(0, "### \n!!! Cannot load Section: Bad CRC32 !!!\n");
	  else if (error == E_NO_BUFFER)
	    MhwTraces(0, "### \n!!! Cannot load Section: No more buffer !!!\n");
	  else {
		MhwTraces (0,"### \n!!! Cannot load Section, error = %d/0x%x",error,error);
	  }
	}
      
	break;
      
  default:
	proc("### callbackMLOADDevice evtCode unknown!!!");
	break;
  }
  
 
  error = 0;
  return error;
}


static int ctsection   = 0;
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
/*       if (abortCalled == 0) */
/* 	abortSectionsIPMPE(s_loadIDIPMPE); */
    }
  

  switch (code)
    {
    case MLOAD1_SECTION_ALL_EVT_VAL:
#ifdef DBGMLOAD
      MhwTraces (0, "### callbackMLOAD1Device MLOAD1_SECTION_ALL evt received.");
#endif

/*       MhwTraces (0,"### MLOAD1_SECTION_ALL evt received error = %d / evt.adrBuff = 0x%x", error,evt.adrBuff); */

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
	      MhwTraces (0,"### Error Device_Free_Buffer / err = %d", err);
	    }
	}
      else
	{
	  if (error == E_TIME_OUT)
	    MhwTraces (0, "### \n!!! Cannot load Section: Time Out!!!\n");
	  else if (error == W_SECTION_DONE)
	    MhwTraces (0, "### \n Event Mode = 1, a section has been loaded\n");
	  else if (error == E_TIME_OUT_CRC32)
	    MhwTraces (0, "### \n!!! Cannot load Section: Bad CRC32 !!!\n");
	  else if (error == E_NO_BUFFER)
	    MhwTraces (0, "### \n!!! Cannot load Section: No more buffer !!!\n");
	  else
	    {
	      MhwTraces (0,"### \n!!! Cannot load Section, error = %d/0x%x",error,error);
	    }
	}
      
      break;
      
    default:
      MhwTraces (0,"### callbackMLOAD1Device evtCode unknown: 0x%x",code);
      break;
    }
  
 
  error = 0;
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
      MhwTraces (0, "### callbackTUNERDevice TUNER_TUNING_SET evt received.");
#endif      
/*       error = afterTuningSet(evt.adrBuff, evt.error); */
      break;
      
    default:
      MhwTraces (0, "### callbackTUNERDevice evtCode unknown!!!");
      break;
    }

  error = 0;
  return error;
}

static struct net_timespec start_zapp_time;
static struct net_timespec end_zapp_time;
extern int dump_beginning_of_ethernet_frame;

#ifndef TSTU_RUN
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
  MhwTraces(0, "### -->mhwDeviceEvt()");
  MhwTraces (0,"### prio      = %d / 0x%x",prio,prio);
  MhwTraces (0,"### code_id   = %d / 0x%x",code_id,code_id);
  MhwTraces (0,"### client_id = %d / 0x%x",client_id,client_id);
  MhwTraces (0,"### param1    = %d / 0x%x",param1,param1);
  MhwTraces (0,"### param2    = %d / 0x%x",param2,param2);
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
		MhwTraces(1, "### ClientId unknown %d !!!", client_id);
	  }
    return 0;
}

Int16 mhwKeyboardEvt(Int32 keypress, Int32 keycode) {
#ifndef INJ_LOCAL_STREAM
  int idx = -1;
  Int32 err = 0;

  MhwTraces (1, "<mhwKeyboardEvt call> Key pressed => %d / key code => %d\n", keypress, keycode);

  if (keypress == K_RELEASE) {

	MhwGetTimeOfDay (&start_zapp_time);

	MhwTraces (1, "#############################################################################\n");
	zapp_process_active = 0;
	switch (keycode) {
	case RC_0:
	  MhwTraces (0, "mhwKeyboardEvt : playIPService 0\n");	  
	  err = playIPService(0%ip_service_count);
	  break;
	case RC_1:
	  MhwTraces (0, "mhwKeyboardEvt : playIPService 1\n");
	  err = playIPService(1%ip_service_count);
	  break;
	case RC_2:
	  MhwTraces (0, "mhwKeyboardEvt : playIPService 2\n");
	  err = playIPService(2%ip_service_count);
	  break;
	case RC_3:
	  MhwTraces (0, "mhwKeyboardEvt : playIPService 3\n");
	  err = playIPService(3%ip_service_count);
	  break;
	case RC_4:
	  MhwTraces (0, "mhwKeyboardEvt : playIPService 4\n");
	  err = playIPService(7%ip_service_count);
	break;
	case RC_5:
	  MhwTraces (0, "mhwKeyboardEvt : playIPService 5\n");
	  err = playIPService(9%ip_service_count);
	  break;
	case RC_6:
	  err = start_ip_data_channel ("239.1.2.1", 1314);
/* 	  MhwTraces (0, "RC Key %d not used\n", keycode); */
	  break;
	case RC_7:
	  err = stop_ip_data_channel ("239.1.2.1", 1314);
/* 	  MhwTraces (0, "RC Key %d not used\n", keycode); */
	  break;
	case RC_8: 
	  MhwTraces (0, "Automatic zapper (every 5 secondes)\n");
	  zapp_process_active = 1;
	  net_thread_create ("zapp proc", NET_PRIO_LOW, zapp_process, (void*)0);
	  break;
	case RC_9:
	  MhwTraces (0, "mhwKeyboardEvt : playIPService NIT\n");
	  err = playIPService(7%ip_service_count);
	  break;
	case RC_PPLUS :
	  if (current_service == 0)
		idx = 0;
	  else
		idx = (current_service + 1) % ip_service_count;
	  playIPService(idx);
	  break;
	case RC_PMOINS :
	  if (current_service == 0)
		idx = 5;
	  else
		idx = (current_service - 1) % ip_service_count;
	  playIPService(idx);
	  break;
	case RC_VPLUS :
	case RC_VMOINS :
	  MhwTraces(1, "RC Key %d not used", keycode);
	  break;
	case RC_RED :
	  MhwTraces(1, "RC Key %d : RED KEY", keycode);
#if (defined (ST40_CC5_1_0) && defined (USE_IP_NATIF_ZAPPER))
	  err = profile_stop ();
	  err = profile_write ("/home/users/lelalem/profile_st40.txt");
#endif /* defined (ST40_CC5_1_0) && defined (USE_IP_NATIF_ZAPPER) */
	  break;
	case RC_GREEN :
	  MhwTraces(1, "RC Key %d : GREEN KEY", keycode);
#if (defined (ST40_CC5_1_0) && defined (USE_IP_NATIF_ZAPPER))
	  err = profile_start_all ();
#endif /* defined (ST40_CC5_1_0) && defined (USE_IP_NATIF_ZAPPER) */
	  break;
	case RC_YELLOW :
	  MhwTraces(1, "RC Key %d : YELLOW KEY", keycode);
	  dump_beginning_of_ethernet_frame = 0;
	  break;
	case RC_BLEU :
	  MhwTraces(1, "RC Key %d : BLEU KEY", keycode);
	  dump_beginning_of_ethernet_frame = 1;
	  break;
	default:
	  MhwTraces(1, "RC Key %d not used", keycode);
	  break;
	}
    }
#endif /* INJ_LOCAL_STREAM */
  return 0;
}

Int16 mhwKeyboardEvtReady(Int32 keypress, 
			  Int32 keycode)
{
/* #ifdef DBG_DEVICE_EVT */
#if 1
  char b [256];
  sprintf (b, "### -->mhwKeyboardEvtReady :  keypress = %d / keycode  = %d", keypress, keycode);
  proc(b);
#else
  (void) keypress;
  (void) keycode;
#endif

  return 0;
}

Int16 mhwDeviceEvtReady(Int32 code_id,
			Int32 client_id)
{
  (void) code_id;
  (void) client_id;
  return 0;
}
#endif /*  TSTU_RUN*/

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
       MhwTraces(0, "### Device_Call <report:0x%x / code:0x%x>", Call_Report, Error_Code);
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
       MhwTraces(0, "### Device_Io <report:0x%x / code:0x%x>", IO_Report, Error_Code);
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
	  MhwTraces (0,"### Error Device_Open_Channel %s  = %d", deviceName, error);
#endif
	  error = -1;
	}
      else
	{
#ifdef DBG_DEVICE
	  MhwTraces (0,"### Device_Open_Channel %s OK.", deviceName);
#endif
	  Device_Open_Device(*clientId, deviceId, &error);
	  if (error != 0)
	    {
	      Device_Close_Channel(*clientId, &error);
	      *clientId = -1;
#ifdef DBG_DEVICE
	      MhwTraces (0,"### Error Device_Open_Device %s  = %d", deviceName, error);
#endif
	      error = -1;
	    }
	  else
	    {
#ifdef DBG_DEVICE
	      MhwTraces (0,"### Device_Open_Device %s OK.", deviceName);
#endif
	      error = 0;
	    }
	}
    }
  else
    {
#ifdef DBG_DEVICE
       MhwTraces (0,"### Device %s already opened.", deviceName);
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
      MhwTraces (0,"### Device_Event Error_Code = %d / 0x%x",error,error);
      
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
    MhwTraces (0, "### ERROR subscribeEvent EV_DEMUX_CHUNK_COMPLETE");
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

  error = initDEMUX0Device()
#ifndef  TSTU_RUN
	+ initSERVICEDevice()
	+ initMLOAD0Device()
#endif /*  TSTU_RUN*/
/* 	+ initDEMUX1Device() */
/* 	+ initMLOAD1Device() */
/* 	+ initTUNERDevice() */
/* 	+ initAUDIODevice()  */
/* 	+ initCLOCKDevice() */
	;
  if (error == 0)
    MhwTraces (0, "All devices are opened.");
  else
    MhwTraces(0, "Error some devices are not opened.");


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
	  MhwTraces (0, "### Time Set OK.");
	}
      else
	{
	  MhwTraces (0, "### !!! Time Set Failure (Clock/Calendar circuit failure...) !!!");
	}
      break;
    default:
      break;
    }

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
      MhwTraces (0, "### callbackSERVICEDevice EV_SERVICE_OFF evt received.");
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
			  MhwTraces (0, "### \n!!!!! ABSENCE OF DATA OR INCORRECT DATA !!!!!");
            }
		  switch (type)
			{
			case 0x00:
			  if(tracesON){MhwTraces (0, "### Decoding problem of the VIDEO component");}
			  break;
			case 0x01:
			  if(tracesON){MhwTraces (0, "### Decoding problem of the AUDIO component");}
			  break;
			case 0x02:
			  if(tracesON){MhwTraces (0, "### Decoding problem of the TELETEXT component");}
			  break;
			case 0x03:
			  if(tracesON){MhwTraces (0, "### Decoding problem of the SUBTITLES component");}
			  break;
			case 0x04:
			  if(tracesON){MhwTraces (0, "### Decoding problem of the PCR component");}
			  break;
			default:
			  if(tracesON){MhwTraces (0, "### Unknown component!!!");}
			  break;
			}

		  switch (error)
			{
			case 0x00:
			  if(tracesON){MhwTraces (0,"### No data carried by the PID : %d!!!\n",pid);}
			  break;
			case 0x01:
			  if(tracesON){MhwTraces (0,"### Incorrect data carried by the PID : %d!!!\n",pid);}
			  break;
			default:
			  if(tracesON){MhwTraces (0, "### Unknown error!!!");}
			  break;
			}	  
	  

		  /* free the buffer allocated by the device */
		  Device_Free_Buffer(SERVICEClientId,
							 pBuff,
							 &err);
#ifdef DBG_DEVICE
		  MhwTraces (0,"### Device_Free_Buffer error = 0x%x",err);
#endif
		}
      else
		{
		  MhwTraces (0,"### Event reception error = %d!!!",error);
		}
      break;
      
    case EV_SERVICE_STATUS:
#ifdef DBGSERVICE
      MhwTraces (0, "### callbackSERVICEDevice EV_SERVICE_STATUS evt received.");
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
			  MhwTraces (0, "### \n!!!!! SCRAMBLED / UNSCRAMBLED STATUS CHANGE !!!!!");
            }
		  switch (type)
			{
			case 0x00:
			  if(tracesON){MhwTraces (0, "### Status changed for the VIDEO component");}
			  break;
			case 0x01:
			  if(tracesON){MhwTraces (0, "### Status changed for the AUDIO component");}
			  break;
			case 0x02:
			  if(tracesON){MhwTraces (0, "### Status changed for the TELETEXT component");}
			  break;
			case 0x03:
			  if(tracesON){MhwTraces (0, "### Status changed for the SUBTITLES component");}
			  break;
			default:
			  if(tracesON){MhwTraces (0, "### Unknown component!!!");}
			  break;
			}

		  switch (status)
			{
			case 0x00:
			  if(tracesON){MhwTraces (0,"### PID : %d Unscrambled!!!\n",pid);}
			  break;
			case 0x01:
			  if(tracesON){MhwTraces (0,"### PID : %d Scrambled!!!\n",pid);}
			  break;
			default:
			  if(tracesON){MhwTraces (0, "### Unknown error!!!\n");}
			  break;
			}	  
	  

		  /* free the buffer allocated by the device */
		  Device_Free_Buffer(SERVICEClientId,
							 pBuff,
							 &err);
#ifdef DBG_DEVICE
		  MhwTraces (0,"### Device_Free_Buffer error = 0x%x",err);
#endif
		}
      else
		{
#ifdef DBG_DEVICE
		  MhwTraces (0,"### Event reception error = %d!!!",error);
#endif	
		}
      break;


	case EV_SERVICE_ON:
#ifdef DBGSERVICE
      MhwTraces (0, "callbackSERVICEDevice EV_SERVICE_ON evt received.");
#endif     
      if (evt.error == 0 && evt.adrBuff != 0)
		{
		  pBuff  = (Card8 *) evt.adrBuff;
		  type   = MHW_BUFFER_READ_VALUE8(pBuff);
		  pid    = MHW_BUFFER_READ_VALUE16(pBuff);
		  pBuff  = (Card8 *) evt.adrBuff;
		  {
			long sec, nsec;
			MhwGetTimeOfDay (&end_zapp_time);
			sec  = end_zapp_time.tv_sec  - start_zapp_time.tv_sec;
			nsec = end_zapp_time.tv_nsec - start_zapp_time.tv_nsec;
			if (nsec < 0) {
			  sec--;
			  nsec += 1000000000;
			}
			if (nsec >= 1000000000) {
			  sec ++;
			  nsec -= 1000000000;
			}

			MhwGetTimeOfDay (&end_zapp_time);
			MhwTraces (1, "############################# zapp time (pid:%d) = %d sec %d nano ###\n", pid, sec, nsec);
		  }

		  if(tracesON)
			{
              MhwTraces (0, "### \n**** CORRECT MPEG DECODING ****");
			}
		  switch (type)
			{
			case 0x00:
			  if(tracesON){MhwTraces (0,"### Correct data carried for the VIDEO component / PID = %d\n",pid);}
			  break;
			case 0x01:
			  if(tracesON){MhwTraces (0,"### Correct data carried for the AUDIO component / PID = %d\n",pid);}
			  break;
			case 0x02:
			  if(tracesON){MhwTraces (0,"### Correct data carried for the TELETEXT component / PID = %d\n",pid);}
			  break;
			case 0x03:
			  if(tracesON){MhwTraces (0,"### Correct data carried for the SUBTITLES component / PID = %d\n",pid);}
			  break;
			case 0x04:
			  if(tracesON){MhwTraces (0,"### Correct data carried for the PCR component / PID = %d\n",pid);}
			  break;
			default:
			  if(tracesON){MhwTraces (0, "### Unknown component!!!");}
			  break;
			}

		  /* free the buffer allocated by the device */
		  Device_Free_Buffer(SERVICEClientId,
							 pBuff,
							 &err);
#ifdef DBG_DEVICE
		  MhwTraces (0,"### Device_Free_Buffer error = 0x%x",err);
#endif
		}
      else
		{
#ifdef DBG_DEVICE
		  MhwTraces (0,"### Event reception error = %d!!!",error);
#endif
		}
      break;


    default:
      MhwTraces (0, "### callbackSERVICEDevice evtCode unknown!!!");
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
	  MhwTraces (0, "### callbackDEMUX0Device : EV_DEMUX_CHUNK_COMPLETE");
#endif
      
      if (evt.error == 0 || evt.error == 1) /* status => 0 : one chunk / 1 : all chunks are flushed */
	{
	  chunkAdd  = (char *) evt.adrBuff;
/* 	  if (chunkAdd == NULL) */
/* 	    MhwTraces (0, "### !!! CHUNK ADD IS NULL !!!"); */
/* 	  else */
/* 	    { */
#ifdef DBG_DEVICE
	  MhwTraces (0, "### callbackDEMUX0Device : EV_DEMUX_CHUNK_COMPLETE (demux_chunk_complete_event_cb call)");
#endif

	  err = (long)demux_chunk_complete_event_cb(
												(long)  DEMUX0ClientId, 
												(long)  DEMUX0_DEVICE_ID, 
												(long)  evt.evtCode,
												(long)  evt.adrBuff,
												(short) evt.error);
	  if (err != 0)
		{
		  MhwTraces (0,"### ERROR demux_chunk_complete_event_cb: %d", err);
		}
/* 	    } */
	}
      else
	{
	  MhwTraces (0,"### ERROR EV_DEMUX_CHUNK_COMPLETE rcv: 0x%x\n", evt.error);
	}
      
      break;
      
    default:
      MhwTraces (0, "### callbackDEMUX0Device evtCode unknown!!!");
      break;
    }

  return 0;
}
#endif /* CHUNK_CALLBACK */	  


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
  default : MhwTraces (0, "### configureDEMUX0 error: unknown source !!!");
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
	  MhwTraces (0,"### Error DEMUX0_SET_SOURCE = 0x%X", err);
	}
#ifdef SET_SOURCE_DEBUG
      else
	{
	  switch (source) { 
	  case DISCONNECT:
	    MhwTraces (0, "### !!! DEMUX 0 DISCONNECTED !!!");
	    break;
	  case CHUNK_SOURCE:
	    MhwTraces (0, "### !!! DEMUX 0 CONNECTED TO CHUNCK !!!");
	    break;
	  case TUNER_SOURCE:
	    MhwTraces (0, "### !!! DEMUX 0 CONNECTED TO TUNER !!!");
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
  default : MhwTraces (0, "### configureDEMUX1 error: unknown source !!!");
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
	  MhwTraces (0,"### Error DEMUX1_SET_SOURCE = 0x%X", err);
	} 
#ifdef SET_SOURCE_DEBUG
      else
	{
	  switch (source) { 
	  case DISCONNECT:
	    MhwTraces (0, "### !!! DEMUX 1 DISCONNECTED !!!");
	    break;
	  case TUNER_SOURCE:
	    MhwTraces (0, "### !!! DEMUX 1 CONNECTED TO TUNER !!!");
	    break;
	  }
	}
#endif /* SET_SOURCE_DEBUG */
    }

  return err;
}


#ifndef TSTU_RUN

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
      MhwTraces (0,"### Error SERVICE_STOP = 0x%X", err);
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
      MhwTraces (0,"### Error SERVICE_SET_PID = 0x%X", err);
    } 
  

  return err;
}

Int32 setPIDType(Int16 video, Int16 audio, unsigned char vtype, unsigned char atype) {
  Int32 err=0;
  Card8 buff[32];
  Card16 tmp16;
  Card8 tmp8;
  Card8 *pBuff;
  Card16 pcrPID;

  net_memset (buff, 0, 28);
  pBuff  = &buff[0];
  tmp16  = 0xFFFF;
  tmp8   = 0xFF;
  pcrPID = 0xFFFF;

  MHW_BUFFER_WRITE_8(pBuff, vtype); /* video type : mpeg2, h264, VC1 */
  MHW_BUFFER_WRITE_16(pBuff, video);

  MHW_BUFFER_WRITE_8(pBuff, atype); /* audio type : mpeg, ac3, aac */
  MHW_BUFFER_WRITE_16(pBuff, audio);

  pBuff++; /* reserved for Future Use */
  MHW_BUFFER_WRITE_16(pBuff, tmp16); /* No Teletext  */
  pBuff++; /* reserved for Future Use */
  MHW_BUFFER_WRITE_16(pBuff, tmp16); /* No Subtiltes */

  pBuff++; /* reserved for Future Use */
  MHW_BUFFER_WRITE_16(pBuff, pcrPID); /* pcr = video  */

  MHW_BUFFER_WRITE_8(pBuff, tmp8); /* Desc ID Video     */
  MHW_BUFFER_WRITE_8(pBuff, tmp8); /* Desc ID Audio     */
  MHW_BUFFER_WRITE_8(pBuff, tmp8); /* Desc ID Teletext  */
  MHW_BUFFER_WRITE_8(pBuff, tmp8); /* Desc ID Subtiltes */

  MHW_BUFFER_WRITE_16(pBuff, tmp16); /* No SuperImpose */
  MHW_BUFFER_WRITE_8(pBuff, tmp8);   /* Desc ID SuperImpose */


  err = Call(SERVICEClientId,
	     SERVICE_DEVICE_ID,
	     SERVICE_SET_PID_TYPE,
	     &buff[0],
	     (char *) NULL);

  if (err != 0)
    {
      MhwTraces (0,"### Error SERVICE_SET_PID = 0x%X", err);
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
	  MhwTraces (0, "### Error SERVICE_START = 0x%x", err);
    }
  
  return err;
}

#define PCR_MASTER_MODE   0
#define VIDEO_MASTER_MODE 1
int setSynchro(Card8 syncMode) {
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

/*   if (err != 0) */
/*     { */
/* 	  MhwTraces (0, "### Error SERVICE_SET_SYNCHRO = 0x%x", err); */
/*     } */
  
  return err;
}

/************ PAT TEST *****************/
static char mloadBuffer [2*4096];
#define FILTER_LENGTH   8
static Card8 hardFilterValue[FILTER_LENGTH];
static Card8 hardFilterMask[FILTER_LENGTH];
static Card8 softFilterValue[FILTER_LENGTH];
static Card8 softFilterMask[FILTER_LENGTH];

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


Int32 loadSections(Card16 pid, Card8 tid)
{
  Card32 tmp32;
  Card16 tmp16;
  Card8  tmp8;
  Card8  out[2];
  char   *pBuff;
  Int32  loadId,err;
  
  if (zapper_debug) MhwTraces (0, "loadSections (pid = %d, tid = %d)\n", pid, tid);
  net_bzero (mloadBuffer, sizeof (mloadBuffer));
  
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
/*       if (zapper_debug) MhwTraces (0, "### LoadID = %d FOR MLOAD0", loadId); */
    }
  else
    {
      loadId = (Int32) -1;
      MhwTraces(0, "### Error MLOAD0_SECTION_ALL = 0x%X", err);;
    }

  if (zapper_debug) MhwTraces (0, "loadSections (loadID = %d)\n", loadId);
  return loadId;
}

void cmd_dump (unsigned char *b, int len);
void cmd_dump (unsigned char *b, int len) {
  int i;
  unsigned char buff[1024];
  unsigned char c;

  net_bzero (buff, 256);

  for (i = 0; i < len; i++) {
	c = (unsigned char)b [i];
	snprintf (&buff[i*3], 1024, "%02x.", c);
  }
  MhwTraces (0, "\nCommand : %s\n", buff);
}


int loadTableSections(Card16 pid, Card8 tid)
{
/*   Card32 tmp32; */
  Card16 tmp16;
  Card8  tmp8;
  Card8  out[2];
  char   *pBuff;
  Int32  loadId,err;
  
  if (zapper_debug) MhwTraces (0, "loadTableSections (pid = %d, tid = %d)\n", pid, tid);
  net_bzero (mloadBuffer, sizeof (mloadBuffer));
  
  /* Values that never change */
  pBuff = (char *) &mloadBuffer[0];                  /* Go offset 0            */
  net_memcpy(pBuff, "PASCALKO", 8); pBuff+=8;        /* name */

  pBuff = (char *) &mloadBuffer[8];                  /* Go offset 8            */
  MHW_BUFFER_WRITE_16(pBuff, pid);                   /* PID 
                   */
  pBuff = (char *) &mloadBuffer[10];                  /* Go offset 10            */
  tmp8 = (Card8) -1;MHW_BUFFER_WRITE_8(pBuff, tmp8);  /* NO DESCRAMBLER ID      */

  pBuff = (char *) &mloadBuffer[14];                    /* go to offset 14*/
  tmp8 = (Card8) tid; MHW_BUFFER_WRITE_8(pBuff, tmp8);  /* hard filter val  : 40 00 00 00 00 00 00 00     */

  pBuff = (char *) &mloadBuffer[22];                   /* go to offset 22*/
  tmp8 = (Card8)0xff; MHW_BUFFER_WRITE_8(pBuff, tmp8); /* hard filter mask : ff 00 00 00 00 00 00 00      */

  pBuff = (char *) &mloadBuffer[48];                  /* go to offset 48 */
  tmp16 = 4096; MHW_BUFFER_WRITE_16(pBuff, tmp16);    /* SECTION LENGTH */

  pBuff = (char *) &mloadBuffer[50];                /* go to offset 50 */
  tmp16 = 200; MHW_BUFFER_WRITE_16(pBuff, tmp16);    /* TIMEOUT         */

  pBuff = (char *) &mloadBuffer[52];                 /* go to offset 52 */
  tmp8 = (Card8) 0;MHW_BUFFER_WRITE_8(pBuff, tmp8); /* event mode */

  /* hard filter mode */
  pBuff = (char *) &mloadBuffer[56];             /* go to offset 56 */
  tmp8 = 0xff;MHW_BUFFER_WRITE_8(pBuff, tmp8);    /*          */
  tmp8 = 0xff;MHW_BUFFER_WRITE_8(pBuff, tmp8);    /*          */
  tmp8 = 0xff;MHW_BUFFER_WRITE_8(pBuff, tmp8);    /*          */
  tmp8 = 0xff;MHW_BUFFER_WRITE_8(pBuff, tmp8);    /*          */
  tmp8 = 0xff;MHW_BUFFER_WRITE_8(pBuff, tmp8);    /*          */
  tmp8 = 0xff;MHW_BUFFER_WRITE_8(pBuff, tmp8);    /*          */
  tmp8 = 0xff;MHW_BUFFER_WRITE_8(pBuff, tmp8);    /*          */
  tmp8 = 0xff;MHW_BUFFER_WRITE_8(pBuff, tmp8);    /*          */

  /* soft filter mode */
  pBuff = (char *) &mloadBuffer[64];             /* go to offset 64 */
  tmp8 = 0xff;MHW_BUFFER_WRITE_8(pBuff, tmp8);    /*          */
  tmp8 = 0xff;MHW_BUFFER_WRITE_8(pBuff, tmp8);    /*          */
  tmp8 = 0xff;MHW_BUFFER_WRITE_8(pBuff, tmp8);    /*          */
  tmp8 = 0xff;MHW_BUFFER_WRITE_8(pBuff, tmp8);    /*          */
  tmp8 = 0xff;MHW_BUFFER_WRITE_8(pBuff, tmp8);    /*          */
  tmp8 = 0xff;MHW_BUFFER_WRITE_8(pBuff, tmp8);    /*          */
  tmp8 = 0xff;MHW_BUFFER_WRITE_8(pBuff, tmp8);    /*          */
  tmp8 = 0xff;MHW_BUFFER_WRITE_8(pBuff, tmp8);    /*          */

  cmd_dump (mloadBuffer, 128);
  err = IO(MLOAD0ClientId,
	   MLOAD0_DEVICE_ID,
	   MLOAD_TABLE_LOAD,
	   MLOAD0_SECTION_ALL_EVT_VAL,
	   (char *) &mloadBuffer[0],
	   (char *) &out[0]);

  if (err == 0)
    {
      pBuff = &out[0]; 
      MHW_BUFFER_READ_16(pBuff, tmp16);
      loadId = (Int32) tmp16;
/*       if (zapper_debug) MhwTraces (0, "### LoadID = %d FOR MLOAD0", loadId); */
    }
  else
    {
      loadId = (Int32) -1;
      MhwTraces(0, "### Error MLOAD_TABLE_LOAD = 0x%x", err);;
    }

  if (zapper_debug) MhwTraces (0, "loadSections.MLOAD_TABLE_LOAD (loadID = %d)\n", loadId);
  return loadId;
}

/*
*
* Abort SECTIONS ON DMX 0
*
*/
Int32 abortSections(Int32 loadID) {
  Int32 err;
  Card16 tmp16;
  Card8 buff[2];
  Card8 *pBuff;

  MhwTraces (0,"abortSections : ID = %d\n", loadID);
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
      MhwTraces(0, "### Error MLOAD0_ABORT ID = %d / Err = %d", loadID,err);
    }

  return err;
}

/**
 * PAT processing
 * ==============
 */
#define TABLE_ID_OFFSET       0x00
#define TABLE_ID_LENGTH       0x01
#define SECTION_LENGTH_OFFSET TABLE_ID_OFFSET+TABLE_ID_LENGTH
#define SECTION_LENGTH_LENGTH 0x02
#define TABLE_ID_EXT_OFFSET   SECTION_LENGTH_OFFSET+SECTION_LENGTH_LENGTH
#define TABLE_ID_EXT_LENGTH   0x02
#define VERSION_OFFSET        TABLE_ID_EXT_OFFSET + TABLE_ID_EXT_LENGTH
#define VERSION_LENGTH        0x01
#define SECTION_NUMBER_OFFSET VERSION_OFFSET + VERSION_LENGTH
#define SECTION_NUMBER_LENGTH 0x01;
#define PAT_DESCRIPTORS_OFFSET 0x8
#define PROGRAM_DESCRIPTOR_LENGTH 0x4
#define PNUM_OFFSET 0x0
#define PNUM_LENGTH 0x02
#define PID_OFFSET  PNUM_OFFSET+PNUM_LENGTH
#define PID_LENGTH  0x02

typedef struct _PD {
    short pNum;
    short pid;
} PD;

typedef struct _PAT {
    unsigned char tableId;
    short         length;
    short         version;
    int           serviceId;
    PD            *pd;
    int           nbPd;
} PAT;

void parsePAT(unsigned char *buffer) {
    int theoffset = PAT_DESCRIPTORS_OFFSET;
    int i;
	PAT pat;

	if (pat_printed == 1)
	  return;

    pat.tableId   = buffer[TABLE_ID_OFFSET];
    pat.length    = (short)(((buffer[SECTION_LENGTH_OFFSET] & 0x0f) << 8) + (buffer[SECTION_LENGTH_OFFSET + 1] & 0xff));
    pat.version   = (short)((buffer[VERSION_OFFSET] & 0x3E) >> 1);
    pat.serviceId = (((buffer[TABLE_ID_EXT_OFFSET] & 0xFF) << 8) + (buffer[TABLE_ID_EXT_OFFSET + 1] & 0xFF)) & 0xFFFF;
    pat.nbPd      = (pat.length - PAT_DESCRIPTORS_OFFSET) / PROGRAM_DESCRIPTOR_LENGTH;
    pat.pd        = (PD*) NetMalloc(sizeof(PD) * pat.nbPd, 0);

    for (i=0; i<pat.nbPd; i++) {
	  pat.pd[i].pNum = (short)(((buffer[theoffset + PNUM_OFFSET]    & 0xFF) << 8) + 
							   (buffer[theoffset + PNUM_OFFSET + 1] & 0xFF));
	  pat.pd[i].pid  = (short)(((buffer[theoffset + PID_OFFSET]     & 0x1F) << 8) + 
							   (buffer[theoffset + PID_OFFSET+1]    & 0xFF));	  
	  theoffset += PROGRAM_DESCRIPTOR_LENGTH;
    }

	if (zapper_debug) {
	  MhwTraces (0,"\n## pat/nit section received ##\n");
	  MhwTraces (1, "tableId   = <%d> / version   = <%d> / serviceId = <%d> / length    = <%d>\n", 
				 pat.tableId, pat.version, pat.serviceId, pat.length);
	  
	  for (i=0; i<pat.nbPd; i++) {
        MhwTraces (1, "(%d) current service : <%d : %s> / prg number : <%d> / pid = <%d>\n", 
				   i, current_service, ip_service_maddr [current_service].name, pat.pd[i].pNum, pat.pd[i].pid);
	  }
	  pat_printed = 1;
	}
}
#endif /*  TSTU_RUN*/

#ifdef TSTU_RUN
struct ServiceId {
  char addr [32];
  unsigned short port;
};
struct ServiceId service_id;

int IPINJ_Init(void);
int IPINJ_Start (unsigned char* ip_multi, unsigned short port, unsigned int *channelID);
int IPINJ_Stop  (unsigned int id);

int IPINJ_Init(void) {
  int error = 0;
  net_bzero (&service_id, sizeof (service_id));

  error = initZapper();
  if (error < 0) {
	MhwTraces (0, "IPINJ_Init: injector process initialization has failed\n");
	return -1;
  }
  return 0;
}

int IPINJ_Start (unsigned char* ip_multi, unsigned short port, unsigned int *channelID) {
  Int32 err = 0;

  if (zapper_debug) MhwTraces (0, "IPINJ_Start: ip=%s / port=%d\n", ip_multi, port);

  err = MhwChunkProcessStart();
  if (err == -1) {
	MhwTraces (0, "IPINJ_Start: The Injector Process is not yet initialized / it cannot be started");
	return -1;
  }
  if (zapper_debug) MhwTraces (0, "IPINJ_Start: chunk process is started\n");

#if ((!defined(TSTU_RUN)) && !(defined (ST40_CC5_1_0)))
  err = configureDEMUX0(CHUNK_SOURCE);
  if (err) {
	MhwTraces (0, "IPINJ_Start: configureDEMUX0(CHUNK_SOURCE)  <error : %d>\n", err);
	return -1;
  }
#endif /* !TSTU_RUN && !ST40_CC5_1_0*/

  start_ip_service (ip_multi, port);
  net_memcpy (service_id.addr, ip_multi, net_strlen (ip_multi));
  service_id.port = port;
  *channelID = (unsigned int) &service_id;

  return 0;
}

int IPINJ_Stop  (unsigned int id) {
  int err = 0;

  if (id != (unsigned int)&service_id) {
	MhwTraces (0, "IPINJ_Stop : bad command ID (%d)\n", id);
	return -1;
  }

  if (zapper_debug) MhwTraces (0, "IPINJ_Stop : stopping the current service\n");

  err = stop_ip_service (service_id.addr, service_id.port);
    if (err) {
	MhwTraces (0, "IPINJ_Stop : stop_ip_service failed <error : %d>\n", err);
  }

  err = MhwChunkProcessStop ();
  if (err) {
	MhwTraces (0, "IPINJ_Stop : MhwChunkProcessStop failed <error : %d>\n", err);
	return -1;
  }
  return 0;
}

#endif /*  TSTU_RUN*/

#endif /* USE_IP_NATIF_ZAPPER */
