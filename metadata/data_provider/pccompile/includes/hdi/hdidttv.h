/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hdidttv.h
*  Author              : 
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
* 
******************************************************************************/

#ifndef _HDIDTTV_H
#define _HHIDTTV_H


typedef enum dttv_lock_failures 
{
    NOT_RESET                   =1,
    TIMING_RECOVERY_IN_LOCK     =2,
    AFC_IN_LOCK                 =3,
    AGC_OK                      =4,
    TPS_IN_LOCK                 =5,
    OUTPUT_ERROR_BELOW_THRESHOLD =6,
    POWER_UP_FAULT              =7
} DTTV_LOCK_FAILURES;


typedef enum dttv_lock_state
{
    DTTV_FRONT_END_NOT_LOCKED  = 0,
    DTTV_FRONT_END_LOCKED      = 1
} DTTV_LOCK_STATE;

 typedef enum guard_interval
{
    PACKET_1_32	  	= 0,
    PACKET_1_16  	= 1,
    PACKET_1_8  	= 2,
    PACKET_1_4  	= 3
} GUARD_INTERVAL;

typedef enum tune_correction
{
    MINUS_EIGHT_STEPS = -8,
	MINUS_SEVEN_STEPS = -7,
	MINUS_SIX_STEPS	= -6,
	MINUS_FIVE_STEPS = -5,
	MINUS_FOUR_STEPS = -4,
	MINUS_THREE_STEPS = -3,
	MINUS_TWO_STEPS = -2,
    MINUS_ONE_STEP	= -1,
    ZERO_STEPS 		= 0,
    PLUS_ONE_STEP  = 1,
	PLUS_TWO_STEPS = 2,
	PLUS_THREE_STEPS = 3,
	PLUS_FOUR_STEPS = 4,
	PLUS_FIVE_STEPS = 5,
	PLUS_SIX_STEPS = 6,
	PLUS_SEVEN_STEPS = 7

} TUNE_CORRECTION;

typedef struct dttv_modulation_params
{
    UBYTE           chan_num;
    GUARD_INTERVAL	guard;
	TUNE_CORRECTION tune_correct;
} DTTV_MODULATION_PARAMS;



typedef struct dttv_lock_status
{
    BOOLEAN    timing_recovery;
    BOOLEAN    afc_lock_state;
    BOOLEAN    tps_lock_state;
	BOOLEAN    output_error_state;
	BOOLEAN    power_up_state;
} DTTV_LOCK_STATUS;


typedef enum hierarchy_type
{
    NON_HIERARCHICAL   = 0,
    HIERARCHIY_ONE     = 1,
	HIERARCHY_TWO	   = 2,
	HIERARCHY_FOUR     = 4
} HIERARCHY_TYPE;

typedef enum qam_mode
{
    MOD_QPSK 		   = 0,
    MOD_16QAM 		   = 1,
	MOD_64QAM		   = 2
} QAM_MODE;


typedef enum dttv_coderate
{
    CODE_RATE_1_2    = 0,
    CODE_RATE_2_3    = 1,
	CODE_RATE_3_4    = 2,
	CODE_RATE_5_6    = 3,
	CODE_RATE_7_8	 = 4
} DTTV_CODERATE;

typedef enum DTTV_CARRIER_MODE
{
    TWO_K_OFDM       =0,
    EIGHT_K_OFDM         =1
} DTTV_CARRIER_MODE;
    
typedef struct dttv_signal_params
{
    UBYTE      		chan_num;
    GUARD_INTERVAL  guard;
    TUNE_CORRECTION	tune_correct;
	HIERARCHY_TYPE  hierarchy;
	QAM_MODE 		qam_mode;
	DTTV_CODERATE    code_low;
	DTTV_CODERATE   code_high;
    DTTV_CARRIER_MODE  carrier_modes;
} DTTV_SIGNAL_PARAMS;


extern HDI_STATUS DTTVDriverInit(void);

extern HDI_STATUS PHDIRequestDTTVLock (DTTV_MODULATION_PARAMS *modulation_p);
extern HDI_STATUS PHDIRequestDTTVStatus (DTTV_LOCK_STATUS *dttv_status_p,
											DTTV_SIGNAL_PARAMS *dttv_params_p);
extern HDI_STATUS PHDIGetDTTVSignalPreBER (ULONG *error_count_p, ULONG count_window_p);

extern HDI_STATUS PHDIGetDTTVSignalPostBER (ULONG *error_count_p, ULONG count_window_p);
                                                                      
extern HDI_STATUS PHDISetDTTVSignalDegridation (BOOLEAN required_state);

extern HDI_STATUS PHDIGetDTTVInfo (USHORT *version_number_p);

extern HDI_STATUS PHDIGetDTTVCarrierMode (DTTV_CARRIER_MODE *carrier_mode_p);

#endif /* _HDIDTTV_H */

