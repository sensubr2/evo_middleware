
/*
*
* TO BE REMOVED: DLI STUBS
*
*/
#define DEMUX_INFO_CHUNK 0x025F
#define DEMUX_FLUSH_BUFFER 0x0262
#define DEMUX_RELEASE_CHUNK 0x0261
#define EV_DEMUX_CHUNK_COMPLETE 0x00F0
#define MLOAD_SECTION_BY_FRAME_CB 0x0511

#include "params.h"

#if 0
/**
 * stream specific 
 */
extern unsigned long frequency;
extern unsigned short pid_outer;
extern unsigned short pid_inner_video[];
extern unsigned short pid_inner_audio[];
extern unsigned short pid_outer_video[];
extern unsigned short pid_outer_audio[];
#endif /* 0 */

/* #define DBG_DEVICE */

/* DEMUX and MLOAD Double Intance Mgt */
#define DEMUX0_DEVICE_ID DEMUX_DEVICE_ID
#define DEMUX1_DEVICE_ID (0x00010000 | DEMUX_DEVICE_ID)
#define MLOAD0_DEVICE_ID MLOAD_DEVICE_ID
#define MLOAD1_DEVICE_ID (0x00010000 | MLOAD_DEVICE_ID)

/*
********************* 
* Event Code Values 
*********************
*/
#define LCARD_RESET_EVT_VAL        1000
#define LCARD_OUTPUT_EVT_VAL       1001
#define TUNER_TUNING_SET_EVT_VAL   1002
#define CLOCK_TIME_SET_EVT_VAL     1003
#define CA_EMM_START_EVT_VAL       1004
#define NET_MLOAD_SECTION_EVT_VAL  1005
#define NETWORK_EVT_VAL            1006
#define NETMODEM_EVT_VAL           1007
#define LCARD_INPUT_EVT_VAL        1008
#define MLOAD0_SECTION_EVT_VAL     1009
#define MLOAD1_SECTION_EVT_VAL     1010
#define MLOAD0_SECTION_ALL_EVT_VAL 1020
#define MLOAD1_SECTION_ALL_EVT_VAL 0x000103FD /* 1021 instance 1 */

#define K_RELEASE 160
#define RC_0 601
#define RC_1 602
#define RC_2 603
#define RC_3 604
#define RC_4 605
#define RC_5 606
#define RC_6 607
#define RC_7 608
#define RC_8 609
#define RC_9 610
#define RC_PPLUS  631
#define RC_PMOINS 632
#define RC_VPLUS  633
#define RC_VMOINS 615

/* AMINO BOX */
/* ========= */
#define RC_RED    611
#define RC_GREEN  612
#define RC_YELLOW 613
#define RC_BLEU   614

typedef struct
{
  int clientId;
  int evtCode;
  int adrBuff;
  short error;
  short prio;
} T_Evt;


/*
**********************************************
*
*  EVENT FUCNTIONS
*
**********************************************
*/
short mhwKeyboardEvtReady(int keypress, 
			  int keycode);
short mhwDeviceEvtReady(int code_id,
			int client_id);
int subscribeEvent(int ClientId,
		     int DevId,
		     int evtCmd,
		     int evtCode);

/*
**********************************************
*
*  DEVICE FUCNTIONS
*
**********************************************
*/
int initDevice(int *clientId, int deviceId, const char *deviceName);
int initTUNERDevice(void);
int initDEMUX0Device(void);
int initDEMUX1Device(void);
int initMLOAD0Device(void);
int initMLOAD1Device(void);
int initSERVICEDevice(void);
int initAUDIODevice(void);
int initCLOCKDevice(void);
int initDevices(void);
int IO(int ClientId,
	 int DevId,
	 int IO_Cmd,
	 int EvtCode,
	 char*  Em_Adr,
	 char*  Rec_Adr);
int Call(int ClientId,
	   int DevId,
	   int Call_Cmd,
	   char*  Em_Adr,
	   char*  Rec_Adr);


/*
**********************************************
*
*  DEVICE FUCNTIONS
*
**********************************************
*/
int callbackTUNERDevice(T_Evt evt);
int callbackSERVICEDevice(T_Evt evt);
int callbackCLOCKDevice(T_Evt evt);
int callbackMLOAD0Device(T_Evt evt);
int callbackMLOAD1Device(T_Evt evt);
#ifndef CHUNK_CALLBACK
int callbackDEMUX0Device(T_Evt evt);
#endif /* CHUNK_CALLBACK */
int callbackDEMUX1Device(T_Evt evt);

/*
*
* MISC
*
*/

#define NO_INJECTION 0
#define INJECTION 1

void run(void);
int testInit(void);
int afterTuningSet(int adrBuff, short error);
int getFreqInfo(void);
int tuneCarrier(unsigned long freq);
void devFillFilter(char **PBuff);
void setPositiveMode(char **PBuff);
void resetBuffers(void);
int loadSections(unsigned short pid, unsigned char tid);
int loadTableSections(Card16 pid, Card8 tid);
int computeSection(char *s);
int loadSectionsIPMPEPID(unsigned short pid);
int abortSections(int loadID);
int abortSectionsIPMPE(int loadID);
int loadSectionsIPMPEPID_CB(unsigned short pid);
int configureDEMUX0(int source);
int configureDEMUX1(int source);
int initChunks(void);
int initChunksTH(void);
int demuxFlushBuffers(void);
int stopService(void);
int setPIDs(short video, short audio);
int setSynchro(unsigned char syncMode);
int processTransportStream(void);
int getLoopPAT(unsigned short pid);
int playLoopVideoSample(void);

int demux_chunk_onoff (int onoff, int injection_mode, int);
int startService(void);
int playRegularService(unsigned short pid_v, unsigned short pid_a);
int playLoopService(unsigned short pidouter, unsigned short pid_v, unsigned short pid_a);
int testCallBack(unsigned short pid, int injection_onoff);
int directInjection_of_VideoSample(unsigned short pid_v, unsigned short pid_a);
void playAnyService(int choice);

void MhwTraces (int type, const char* msg, ...);
