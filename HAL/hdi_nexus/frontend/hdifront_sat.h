/****************************************************************************
    Debug Defines
****************************************************************************/

#include "nexus_frontend.h"

#ifdef ENABLE_NEXUS_DRIVER
#include "nexus_cfg.h"
#else
#Need the config file to compile hdi_nexus nexus_cfg.c/.h
#endif
/****************************************************************************
    Debug Defines
****************************************************************************/
//#define DBG_TUNER_STATUS_TIMER

/****************************************************************************
    Defines
****************************************************************************/
#define HDI_LOWER_FREQUENCY		900000
#define HDI_UPPER_FREQUENCY		2200000
#define HDI_LOWER_SYMBOLERATES	100000
#define HDI_UPPER_SYMBOLERATES	5000000
#define	HDI_MAX_NUM_RATE_PARAMS     4 /*Spec says that this number is less than 5.*/
#define HDI_SYM_RATE_UNITS          10
#define HDI_FREQUENCY_UNITS         1000

/* BER bitrate window. Multiple our instantaneous data bitrate by this value
 * to come up with a bit window.
*/
#define BCMFRONT_BER_BIT_WINDOW     2	/* To accumulate 2 Window, we need 1 second*/
#define BCMFRONT_WINDOWCOUNT_BER 	10000000 /*For LDPC, this is error count*/

/* Put a cap on the number of tuners supported. There shouldn't be any
 * problem increasing this number if necessary. It should just work
*/
#define BCMFRONT_LOCK_TIMEOUT       2000 /* 2s frontend lock timer */
#define BCMFRONT_DEBOUNCE_TIMEOUT   100 /* 100ms debounce timer */
#define BCMFRONT_STATUS_FREQ        2000

/* BER_BIT_WINDOW/2 means the time to collect ber_window count*/
#define BCMFRONT_MONITOR_BER        			(BCMFRONT_BER_BIT_WINDOW / 2)* 1000

#define BCMFRONT_UNLOCK_PERIODIC    			1000 			/*1sec periodic DiseqCommand and Lnbp recovery*/
#define BCMFRONT_DISEQC_COMMAND_BUF_SIZE    10 /*This valuse comes from M1*/
#define BCMFRONT_DISEQC_REPLY_BUF_SIZE      16 /*This valuse comes from Magnum*/
#define BCMFRONT_DISEQC_COMMAND_BYTE        3   /*Third command is command byte*/
#define BCMFRONT_DISEQC_SET_POS_A           0x22
#define BCMFRONT_DISEQC_SET_POS_B           0x26
#define BCMFRONT_DISEQC_SATCR_A	            0x5A
#define BCMFRONT_DISEQC_SATCR_B	            0x5B

/* For 10byte command, Diseqc complete response usually is done inner 150 msec. Os timer margin is 50msec to cover timer variation from OS.
 * DISEQC rx reply timeout has longer complete response(+150 in 6byte error, 1byte is 25msec). For 10 byte, +250msec.
 *
 * 450 msec(BCMFRONT_DISEQC_TIMEOUT_COMPLETE) = 150 msec(10 byte sending) +250 msec(10 byte rx reply timeout) + 50msec(OS timer margin)
 *
 * Normally BCMFRONT_DISEQC_TIMEOUT_COMPLETE has nothing but Diseqc H/W error case, Diseqc H/W will be reset after waiting for command complete
 * by 450 msec. Because 450msec is not delay, it's okay to change from 200 msec to 450 msec. To avoid frequent diseqc rest, to enlarge timeout is more essential.
*/

#define BCMFRONT_DISEQC_TIMEOUT_COMPLETE    450

/****************************************************************************
    Enums
****************************************************************************/
typedef enum
{
    BCMFRONT_P_TunerMsg_eRequestTune,
    BCMFRONT_P_TunerMsg_eLockInterrupt,
    BCMFRONT_P_TunerMsg_eUnlockInterrupt,
    BCMFRONT_P_TunerMsg_eDebounceTimeout,
    BCMFRONT_P_TunerMsg_eLockTimeout,
    BCMFRONT_P_TunerMsg_ePeriodicStatus,
    BCMFRONT_P_TunerMsg_eMonitorBer,
    BCMFRONT_P_TunerMsg_eUnlockPeriodic,
} BCMFRONT_P_TunerMsg;

typedef enum
{
    BCMFRONT_P_TunerState_eUnlocked,
    BCMFRONT_P_TunerState_eLocking,
    BCMFRONT_P_TunerState_eInitialLock,
    BCMFRONT_P_TunerState_eStableLock,
    BCMFRONT_P_TunerState_eLosingLock,
} BCMFRONT_P_TunerState;

/****************************************************************************
    Structures
****************************************************************************/


typedef struct
{
    uint16_t snrDb10times;
    uint32_t errorCount;
} BCMFRONT_BER_TRANSFORM;

const BCMFRONT_BER_TRANSFORM gBerTransform[] =
{
	{ 61,216960}, { 62,205110}, { 63,193686}, { 64,182684}, { 65,172101}, { 66,161933}, { 67,152176}, { 68,142823}, { 69,133870}, { 70,125311},
	{ 71,117139}, { 72,109347}, { 73,101928}, { 74, 94873}, { 75, 88174}, { 76, 81824}, { 77, 75812}, { 78, 70130}, { 79, 64768}, { 80, 59716},
	{ 81, 54964}, { 82, 50502}, { 83, 46320}, { 84, 42406}, { 85, 38750}, { 86, 35342}, { 87, 32171}, { 88, 29226}, { 89, 26496}, { 90, 23971},
	{ 91, 21640}, { 92, 19493}, { 93, 17520}, { 94, 15711}, { 95, 14055}, { 96, 12544}, { 97, 11168}, { 98,  9918}, { 99,  8786}, {100,  7762},
	{101,  6839}, {102,  6010}, {103,  5266}, {104,  4601}, {105,  4008}, {106,  3481}, {107,  3014}, {108,  2602}, {109,  2239}, {110,  1920},
	{111,  1641}, {112,  1398}, {113,  1186}, {114,  1003}, {115,   845}, {116,   710}, {117,   593}, {118,   494}, {119,   410}, {120,   339},
	{121,   279}, {122,   228}, {123,   186}, {124,   151}, {125,   122}, {126,    98}, {127,    79}, {128,    63}, {129,    50}, {130,    39},
	{131,    31}, {132,    24}, {133,    19}, {134,    14}, {135,    11}, {136,     8}, {137,     6}, {138,     5}, {139,     4}, {140,     3},
	{141,     2}, {142,     1}, {143,     1}, {144,     1}, {145,     1}, {146,     0}, {147,     0}, {148,     0}, {149,     0}, {150,     0}
};

/****************************************************************************
	Transform code_rate from enum to array that is used in nexus
****************************************************************************/
typedef struct
{
	NEXUS_FrontendSatelliteCodeRate 	CodeRate;
	FEC_RATES						eFecRate;
}BCMFRONT_FEC_TRANSFORM;

BCMFRONT_FEC_TRANSFORM gFecTransform[] =
{
	{{1, 2, 0}, FEC_1_2},
	{{2, 3, 0}, FEC_2_3},
	{{3, 4, 0}, FEC_3_4},
	{{5, 6, 0}, FEC_5_6},
	{{7 ,8 ,0}, FEC_7_8},
	{{1 ,3 ,0}, FEC_1_3},
	{{1, 4, 0}, FEC_1_4},
	{{2, 4, 0}, FEC_2_4},
	{{2, 5, 0}, FEC_2_5},
	{{3, 5, 0}, FEC_3_5},
	{{4, 5, 0}, FEC_4_5},
	{{8, 9, 0}, FEC_8_9},
	{{9,10, 0}, FEC_9_10},
	{{0, 0, 0}, FEC_AUTO}
};


/****************************************************************************
    Describe diseqc parameters
****************************************************************************/
typedef struct
{
    TAG  	tag; /* the tag associated with the command */
    uint8_t command[BCMFRONT_DISEQC_COMMAND_BUF_SIZE];
    uint8_t length;
    BOOLEAN bSatCr;
    BOOLEAN bNewMessage;
} BCMFRONT_DISEQC_PARAMS;

/****************************************************************************
    Describe a single tuner. We can have multiple tuners in the system
****************************************************************************/
typedef struct
{
	NEXUS_FrontendHandle	frontend;
	NEXUS_InputBand			InputBand;
	const BSPCFG_FrontendSatConfig * pFrontendSatConfig;
	RATE_PARAMS          rateParams;
	MODULATION_PARAMS_EX modParams;
	LONG                 usageCount;
	XCONNECTION          xconn[BCMFRONT_MAX_XCONNECTIONS];

	SAT_LOCK_STATUS   eSatLockStatus;
	SAT_LOCK_STATUS   eSatLockStatusLast;

	/*To Ger biterros per count_window*/
	bool					validBiterrors;
	uint32_t				preAccumulatedBiterros;
	uint32_t				bitErros;
	uint32_t				count_window;

	/* We're no longer using an OS message Q to send messages to our state
	 machine. Make sure we protect it against re-entry
	*/
	BKNI_MutexHandle		hStateMachineMutex;
	BCMFRONT_P_TunerState	eTunerState;
	NTIMER_TimerHandle 		hTimerLock;
	NTIMER_TimerHandle 		hTimerDebounce;
	NTIMER_TimerHandle 		hTimerStatus;
	NTIMER_TimerHandle 		hTimerMonitorBer;
	NTIMER_TimerHandle 		hTimerDiseqcPeriodic;
	POLARISATION_MODES 		ePolarizationMode;
	POLARISATION	   		polarisation;

#ifdef DBG_TUNER_STATUS_TIMER
	  /* Use this to dump periodic status on this tuner */
	  BALTIMER_TimerHandle hStatusTimer;
#endif

	/* Event payload to NDS */
	HDI_PL_SAT_FRONT_END_LOCKED_XT		PlDigitalLocked;
	HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT	PlDigitalNotLocked;

    /* Synchronization objects for handling diseqc messages. The assumption is that
	* we can only deal with 1 diseqc message at a time.
	* If we support multiple frontends that can send diseqc control messages simultaneously,
	* we need to re-work this logic, and we'll need a diseqc "Send" task for each
	* frontend.
    */
	BCMFRONT_DISEQC_PARAMS    	diseqcCommand;
	BCMFRONT_DISEQC_PARAMS		savedDiseqcCommand;
	BKNI_MutexHandle 			hDiseqcMessageMutex;
	BKNI_EventHandle 			hDiseqcSendEvent;
	BKNI_EventHandle 			hDiseqcDoneEvent;
	NEXUS_CallbackDesc 			cbDiseqcComplete;

} BCMFRONT_SAT_Tuner;

/****************************************************************************
    SAT frontend component context
****************************************************************************/
typedef struct
{
    ULONG 					ulNumSatTuners;
    BCMFRONT_SAT_Tuner	astTuners[BSPCFG_NUM_SATTUNERS];/* Additional rate parameters to be used by all tuners */
    LONG         			iNumRateParams;
    RATE_PARAMS  			astRateParams[HDI_MAX_NUM_RATE_PARAMS];
    BKNI_MutexHandle 	hFrontendMutex;	/* General purpose frontend mutex */
} BCMFRONT_SAT_Context;

static BCMFRONT_SAT_Context gSatContext;
/****************************************************************************
    Static Functions
****************************************************************************/
static void BCMFRONT_P_GotoState(BCMFRONT_SAT_Tuner * pTuner, BCMFRONT_P_TunerState TunerState);
static void BCMFRONT_P_TuneStateMachine(BCMFRONT_SAT_Tuner * pTuner, BCMFRONT_P_TunerMsg msg);
static ULONG BCMFRONT_P_BerGetErrorCnt(ULONG snrDb100times, ULONG uCountWindow);
static HDI_STATUS BCMFRONT_P_PrintStatus(BCMFRONT_SAT_Tuner *pTuner);
static void BCMFRONT_P_TuneTimer_Callback(void * pParm1, int iParm2);
static void FRONT_P_LockStatus_Callback(void *context, int param);
static void BCMFRONT_P_Diseqc_Callback(void *context, int param);
static HDI_STATUS BCMFRONT_P_Calculate_ber(BCMFRONT_SAT_Tuner * pTuner);
static NEXUS_FrontendSatelliteMode
BCMFRONT_P_GetModulationType( SAT_MODULATION_SYSTEM mod_sys, SAT_MODULATION modulation);
static NEXUS_FrontendSatelliteCodeRate
BCMFRONT_P_GetCodeRateParams(FEC_RATES eFecRate, bool bFecAutoAlways);
static void BCMFRONT_P_DiseqcSendTask(void *param);
static NEXUS_FrontendHandle BCMFRONT_P_SatOpen(uint8_t frontNum, bool bIsCustomerLna);
static void BCMFRONT_P_GetInputPower(uint32_t lnaAgc, uint32_t bbAgc, uint32_t rfagc, uint32_t ifagc,
												int32_t agf,uint32_t tuner_freq, int *pPower);
