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
*  File Name           : hdifront.h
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
*  $Revision:   1.14  $$Author:   hoonlee  $$Date:   Oct 14 2008 15:51:02  $
*
******************************************************************************/

#ifndef _HDIFRONT_H
#define _HDIFRONT_H

#include "xtvtypes.h"

/***********************************/
/******  DVB C, S T & SC  **********/
/***********************************/
typedef enum fec_rates
{
    FEC_1_2   = 0,
    FEC_2_3   = 1,
    FEC_3_4   = 2,
    FEC_5_6   = 3,
    FEC_7_8   = 4,
    FEC_1_3   = 5,
    FEC_1_4   = 6,
    FEC_2_4   = 7,
    FEC_2_5   = 8,
    FEC_3_5   = 9,
    FEC_4_5   = 10,
    FEC_8_9   = 11,
    FEC_9_10  = 12,
    FEC_AUTO  = 254,
    FEC_NONE  = 255
} FEC_RATES;


/***********************/
/****** DVB_C **********/
/***********************/
#define SYMBOL_RATE_UNKNOWN 0xffffffff

typedef enum cable_qam_mode
{
    CABLE_QAM16         = 0,
    CABLE_QAM32         = 1,
    CABLE_QAM64         = 2,
    CABLE_QAM128        = 3,
    CABLE_QAM256        = 4,
    CABLE_QAM_UNKNOWN   = 255
} CABLE_QAM_MODE;

typedef enum cable_inputs
{
    DIGITAL_CABLE_1 = 0,
    DIGITAL_CABLE_2 = 1
} CABLE_INPUTS;

typedef enum cable_lock_status
{
    CABLE_FRONT_END_NOT_LOCKED  = 0,
    CABLE_FRONT_END_LOCKED      = 1
} CABLE_LOCK_STATUS;

typedef enum fec_outers
{
    OUTERS_NO_FEC       = 1,
    OUTERS_REED_SOLOMON = 2
} FEC_OUTERS;

/* Supported QAM Modes */
#define CABLE_QAM16_BITMASK     (0x01)
#define CABLE_QAM32_BITMASK     (0x02)
#define CABLE_QAM64_BITMASK     (0x04)
#define CABLE_QAM128_BITMASK    (0x08)
#define CABLE_QAM256_BITMASK    (0x10)


typedef struct dvb_cable_params
{
    ULONG           frequency;
    ULONG           symbol_rate;
    CABLE_QAM_MODE  cable_qam_mode;
    FEC_RATES       code_rate;
    FEC_OUTERS      outer_coding;
} DVB_CABLE_PARAMS;

typedef struct cable_front_end_caps
{
    void*       extension_info;
    ULONG       upper_limit;
    ULONG       lower_limit;
    ULONG       tuning_step;
    BOOLEAN auto_scanning;
    BOOLEAN analogue_fe;
    BOOLEAN auto_symbol;
    USHORT      supported_qam_bitmap;
    USHORT      channel_width;
    USHORT      capture_range;
} CABLE_FRONT_END_CAPS;


/***********************************/
/*******    DVB_SC    **************/
/***********************************/

typedef enum qam_type
{
    QAM16  = 0,
    QAM32  = 1,
    QAM64  = 2,
    QAM128  = 3,
    QAM256  = 4,
    QAM_UNKNOWN = 5
} QAM_TYPE;

typedef enum polarisation
{
    VERTICAL    = 0,
    HORIZONTAL  = 1,
    LHCP        = 2,
    RHCP        = 3
} POLARISATION;

typedef struct satellite_params
{
    ULONG        frequency;
    POLARISATION polarisation;
} *SATELLITE_PARAMSP, SATELLITE_PARAMS;

typedef struct cable_params
{
    ULONG        frequency;
    ULONG        baud_rate;
    QAM_TYPE     QAM_type;
} *CABLE_PARAMSP, CABLE_PARAMS;


/*********************/
/***** DVB_T, T2 *****/
/*********************/
#define DVB_TERRESTRIAL_SUPPORTED             0x01
#define ATSC_TERRESTRIAL_SUPPORTED            0x02
#define DVB_SATELLITE_GENERIC_SUPPORTED       0x04
#define DVB_T2_TERRESTRIAL_SUPPORTED          0x08
#define ISDB_TERRESTRIAL_SUPPORTED            0x10
#define MAX_PLP_NUM                           256

typedef enum dttv_carrier_mode
{
    TWO_K_OFDM        = 0,
    EIGHT_K_OFDM      = 1,
    AUTO_OFDM         = 2,
    FOUR_K_OFDM       = 3,
    ONE_K_OFDM        = 4,
    SIXTEEN_K_OFDM    = 5,
    THIRTY_TWO_K_OFDM = 6,
    
    /* ISDBT carrier mode */
    ISDBT_MODE_1     = 0,
    ISDBT_MODE_2     = 1,
    ISDBT_MODE_3     = 2
} DTTV_CARRIER_MODE;

typedef enum dttv_bandwidth
{
    BANDWIDTH_8MHZ      = 0,
    BANDWIDTH_7MHZ      = 1,
    BANDWIDTH_6MHZ      = 2,
    BANDWIDTH_5MHZ      = 3,
    BANDWIDTH_10MHZ     = 4,
    BANDWIDTH_1_712MHZ  = 5,
    BANDWIDTH_AUTO      = 255
} DTTV_BANDWIDTH;

typedef enum dttv_guard_interval
{
    PACKET_1_32     = 0,
    PACKET_1_16     = 1,
    PACKET_1_8      = 2,
    PACKET_1_4      = 3,
    PACKET_AUTO     = 4,
    PACKET_1_128    = 5,
    PACKET_19_128   = 6,
    PACKET_19_256   = 7 
} DTTV_GUARD_INTERVAL;

typedef enum dttv_spectrum_mode
{
    DTTV_SPECTRUM_NORMAL    = 0,
    DTTV_SPECTRUM_INVERT    = 1,
    DTTV_SPECTRUM_AUTO      = 2
} DTTV_SPECTRUM_MODE;

typedef enum dttv_qam_mode
{
    MOD_4QAM        = 0,
    MOD_16QAM       = 1,
    MOD_64QAM       = 2,
    MOD_AUTO_QAM    = 3,
    MOD_DQPSK       = 4
} DTTV_QAM_MODE;

typedef enum dttv_code_rate
{
    CODE_RATE_1_2   = 0,
    CODE_RATE_2_3   = 1,
    CODE_RATE_3_4   = 2,
    CODE_RATE_5_6   = 3,
    CODE_RATE_7_8   = 4,
    CODE_RATE_AUTO  = 5
} DTTV_CODE_RATE;

typedef enum dttv_hierarchy
{
    NON_HIERARCHICAL        = 0,
    HIERARCHY_ALPHA_ONE     = 1,
    HIERARCHY_ALPHA_TWO     = 2,
    HIERARCHY_ALPHA_FOUR    = 3,
    HIERARCHY_AUTO          = 4
} DTTV_HIERARCHY;

typedef enum dttv_hierarchy_stream
{
    LOW_PRIORITY_STREAM     = 1,
    HIGH_PRIORITY_STREAM    = 2
} DTTV_HIERARCHY_STREAM;

typedef enum {
    SISO             = 0,
    MISO             = 1,
    IN_OUT_MODE_AUTO = 2
} DTTV_IN_OUT_MODE;

typedef struct {
    ULONG   front_end_supported;
    ULONG   reserved[8];
} DIGITAL_FRONTEND_CAPS;

typedef struct dttv_modulation_params
{
    ULONG frequency;
    DTTV_CARRIER_MODE carrier_mode;
    DTTV_BANDWIDTH bandwidth;
    DTTV_GUARD_INTERVAL guard;
    DTTV_SPECTRUM_MODE spectrum_mode;
    DTTV_QAM_MODE qam_mode;
    DTTV_CODE_RATE code_rate;
    DTTV_HIERARCHY hierarchy;
    DTTV_HIERARCHY_STREAM stream_hierarchy;
    TAG tune_request;
} DTTV_MODULATION_PARAMS;

typedef struct dttv_lock_status
{
    BOOLEAN timing_recovery;
    BOOLEAN afc_lock_state;
    BOOLEAN tps_lock_state;
    BOOLEAN output_error_state;
    BOOLEAN power_up_state;
} DTTV_LOCK_STATUS;

/* Definitions for DTTV info */
/* Bandwidth */
#define DT_SIX_MHZ      1
#define DT_SEVEN_MHZ    2
#define DT_EIGHT_MHZ    4

/* Guard intervals */
#define DT_GUARD_1_32   1
#define DT_GUARD_1_16   2
#define DT_GUARD_1_8    4
#define DT_GUARD_1_4    8

/* Hierarchy Types */
#define DT_NON_HIERARCHICAL 1
#define DT_ALPHA_1              2
#define DT_ALPHA_2              4
#define DT_ALPHA_4              8

/* Stream Hierarchy Types */
#define DT_LOW_PRIORITY 1
#define DT_HIGH_PRIORITY    2

/* QAM modes */
#define DT_QAM_4    1
#define DT_QAM_16   2
#define DT_QAM_64   4

/* Code Rates */
#define DT_CODE_RATE_1_2    1
#define DT_CODE_RATE_2_3    2
#define DT_CODE_RATE_3_4    4
#define DT_CODE_RATE_5_6    8
#define DT_CODE_RATE_7_8    16

/* Carrier Modes */
#define DT_TWO_K_OFDM       1
#define DT_EIGHT_K_OFDM 2

/* Spectrum Modes */
#define DT_SPECTRUM_NORMAL      1
#define DT_SPECTRUM_INVERSE 2


/* Definitions for ISDBT info */
#define ISDB_TUNING_DATA_SIZE 12
#define AC_DATA_BUFFER_SIZE   32 

typedef struct dttv_info
{
    ULONG min_frequency;
    ULONG max_frequency;
    UBYTE dttv_id[20];
    UBYTE dttv_sw_ver[20];
    UBYTE bandwidth;
    UBYTE guard_interval;
    UBYTE hierarchy_type;
    UBYTE stream_hierarchy_type;
    UBYTE qam_mode;
    UBYTE code_rate;
    UBYTE carrier_mode;
    UBYTE spectrum_mode;
} DTTV_INFO;


/******************/
/****** DVB_S *****/
/******************/

typedef enum sat_modulation_system
{
    SAT_DVB_S = 0,
    SAT_DVB_S2 = 1
} SAT_MODULATION_SYSTEM;

typedef enum sat_modulation
{
    QPSK_SPECT_NON_INV  = 0,
    QPSK_SPECT_INV      = 1,
    BPSK_TYPE_1         = 2,
    BPSK_TYPE_2         = 3,
    SAT_8PSK_SPECT_NON_INV = 4,
    SAT_8PSK_SPECT_INV = 5,
    SAT_16APSK_SPECT_NON_INV = 6,
    SAT_16APSK_SPECT_INV = 7,
    SAT_32APSK_SPECT_NON_INV = 8,
    SAT_32APSK_SPECT_INV = 9
} SAT_MODULATION;

typedef enum rolloff_factors
{
    ROLLOFF_0_35 = 0,
    ROLLOFF_0_25 = 1,
    ROLLOFF_0_20 = 2,
    ROLLOFF_AUTO = 3
} ROLLOFF_FACTORS;

typedef struct modulation_params
{
    ULONG           frequency;
    SAT_MODULATION  modulation;
} MODULATION_PARAMS;

typedef struct modulation_params_ex
{
    SAT_MODULATION_SYSTEM mod_sys;
    ULONG frequency;
    SAT_MODULATION modulation;
    ROLLOFF_FACTORS rolloff;
    LONG reserved;
} MODULATION_PARAMS_EX;

typedef struct rate_params
{
    TAG        rate_params_index;
    ULONG      symbol_rate;
    FEC_RATES  code_rate;
} RATE_PARAMS;

typedef enum sat_lock_status
{
    SAT_FRONT_END_NOT_LOCKED = 0,
    SAT_FRONT_END_LOCKED     = 1
} SAT_LOCK_STATUS;

typedef enum sat_lock_failures
{
    SAT_NO_SIGNAL = 0,
    SAT_LNB_FAULT = 1
} SAT_LOCK_FAILURES;

typedef enum analogue_lock_failures
{
    ANAL_NO_SIGNAL  = 0,
    ANAL_UNKNOWN    = 1
} ANALOGUE_LOCK_FAILURES;

typedef enum sat_modulation_caps
{
    SAT_CAPS_MODULATION_RESERVED = 0x0001,
    SAT_CAPS_QPSK_MODULATION = 0x0002,
    SAT_CAPS_8PSK_MODULATION = 0x0004,
    SAT_CAPS_16APSK_MODULATION = 0x0008,
    SAT_CAPS_32APSK_MODULATION = 0x0010
} SAT_MODULATION_CAPS;

typedef enum sat_rolloff_caps
{
    SAT_CAPS_ROLLOFF_0_35 = 0x0001,
    SAT_CAPS_ROLLOFF_0_25 = 0x0002,
    SAT_CAPS_ROLLOFF_0_20 = 0x0004,
    SAT_CAPS_ROLLOFF_AUTO = 0x8000
} SAT_ROLLOFF_CAPS;

typedef struct sat_front_end_caps
{
    BOOLEAN dvbs;
    BOOLEAN dvbs2;
    SAT_MODULATION_CAPS sat_mode;
    SAT_ROLLOFF_CAPS rolloff;
} SAT_FRONT_END_CAPS;


/*
** Generic tune request function.
**  Currently used for -
**                      DVB Terrestrial
**                      ATSC Terrestrial
*/

typedef enum digital_tune_mode {
   DVB_TERRESTRIAL,
   ATSC_TERRESTRIAL,
   DVB_SATELLITE_GENERIC,
   DVB_T2_TERRESTRIAL,
   ISDB_TERRESTRIAL
} DIGITAL_TUNE_MODE;

typedef enum atsc_modulation {
   SCTE_MODE_1  = 2,
   SCTE_MODE_2  = 3,
   ATSC_8VSB    = 4,
   ATSC_16VSB   = 5
} ATSC_MODULATION;

typedef enum satellite_west_est_flag{
    SATELLITE_WEST = 0,
    SATELLITE_EAST = 1
} SATELLITE_WEST_EAST_FLAG;

typedef enum 
{
    DIGITAL_FRONT_END_NOT_LOCKED = 0,
    DIGITAL_FRONT_END_LOCKED = 1
} DIGITAL_LOCK_STATUS;

typedef struct atsc_tune_request_struct {
   TAG              locked_tag;
   ULONG            frequency;
   ATSC_MODULATION  modulation;
}ATSC_TUNE_REQUEST;

typedef struct dvb_satellite_generic {
    TAG                         tune_request;
    ULONG                       frequency;
    SAT_MODULATION              modulation;
    FEC_RATES                   code_rate;
    ULONG                       symbol_rate;
    POLARISATION                polarisation;
    SATELLITE_WEST_EAST_FLAG    west_east_flag;
    USHORT                      orbital_position;
    UBYTE                       reserved[10];
} DVB_SATELLITE_GENERIC_REQUEST;

typedef enum
{
    CONSTELLATION_NORMAL   = 0,
    CONSTELLATION_ROTATED  = 1,
    CONSTELLATION_AUTO     = 255
} DTTV_CONST_ROTATION;

typedef enum
{
    CARRIER_MODE_NORMAL   = 0,
    CARRIER_MODE_EXTENDED = 1,
    CARRIER_MODE_AUTO     = 255
} DTTV_EXT_CARRIER;

typedef enum
{
    PAPR_DISABLED = 0,
    PAPR_ACE      = 1, 
    PAPR_TR       = 2,
    PAPR_ACE_TR   = 3,
    PAPR_AUTO     = 255
}DTTV_PAPR_MODE;

typedef enum
{
    PILOT_PP1  = 1,
    PILOT_PP2  = 2,
    PILOT_PP3  = 3,
    PILOT_PP4  = 4,
    PILOT_PP5  = 5,
    PILOT_PP6  = 6,
    PILOT_PP7  = 7,
    PILOT_PP8  = 8,
    PILOT_AUTO = 255
}DTTV_PILOT_PATTERN;

typedef enum
{
    TUNER_TPS_DVBT2_PLP_TYPE_1_ONLY   = 0,
    TUNER_TPS_DVBT2_PLP_TYPE_2_ONLY   = 1,
    TUNER_TPS_DVBT2_PLP_TYPE_1_COMMON = 2,
    TUNER_TPS_DVBT2_PLP_TYPE_2_COMMON = 3,
    TUNER_TPS_DVBT2_PLP_TYPE_AUTO     = 255
}DTTV_PLP_TYPE;

typedef enum {
    DIGITAL_TUNE_L1,
    DIGITAL_TUNE_PLP,
    DIGITAL_TUNE_ALL
} DIGITAL_TUNE_TYPE;

typedef struct{
    UBYTE num_plp;
    UBYTE num_common_plp;
    UBYTE plp_ids[MAX_PLP_NUM];
}PLP_INFO;

typedef struct {
    TAG                  tune_request;
    DIGITAL_TUNE_TYPE    tune_type;
    ULONG                frequency; 
    DTTV_CARRIER_MODE    carrier_mode; 
    DTTV_BANDWIDTH       bandwidth; 
    DTTV_GUARD_INTERVAL  guard; 
    DTTV_IN_OUT_MODE     io_mode;
    DTTV_PAPR_MODE       papr_mode;
    DTTV_PILOT_PATTERN   pilot;
    DTTV_EXT_CARRIER     ext_carrier;
    DTTV_CONST_ROTATION  const_rotation;
    DTTV_SPECTRUM_MODE   spectrum;
    DTTV_PLP_TYPE        plp_type;
    USHORT               plp_id;
    UBYTE                reserved[10];
} DVB_T2_TUNE_REQUEST;

typedef enum
{
    ISDBT_TUNE_NORMAL = 0
}ISDBT_TUNE_TYPE;

typedef struct 
{
    TAG                  tune_request;
    ISDBT_TUNE_TYPE      tune_type;
    ULONG                frequency; 
    DTTV_CARRIER_MODE    carrier_mode; 
    DTTV_BANDWIDTH       bandwidth; 
    DTTV_GUARD_INTERVAL  guard; 
    DTTV_SPECTRUM_MODE   spectrum;
    UBYTE                tuning_data_size;
    UBYTE                tuning_data[ISDB_TUNING_DATA_SIZE];
    UBYTE                reserved[8];
}ISDBT_TUNE_REQUEST;

typedef struct digital_tune_request_struct {
   DIGITAL_TUNE_MODE mode;
   union {
           ATSC_TUNE_REQUEST                *atsc_request;
           DTTV_MODULATION_PARAMS           *dvb_request;
           DVB_SATELLITE_GENERIC_REQUEST    *sat_generic_request;
           DVB_T2_TUNE_REQUEST              *dvb_t2_request;
           ISDBT_TUNE_REQUEST               *isdbt_request;
         }digital_type;
} DIGITAL_TUNE_REQUEST, DIGITAL_TUNE_PARAMS;

typedef struct{
    DTTV_IN_OUT_MODE     io_mode;
    DTTV_GUARD_INTERVAL  guard;
    DTTV_CARRIER_MODE    carrier_mode;
    DTTV_PAPR_MODE       papr_mode;
    DTTV_PILOT_PATTERN   pilot;
    DTTV_EXT_CARRIER     ext_carrier;
    USHORT               cell_id;
    DTTV_CONST_ROTATION  const_rotation;
    DTTV_PLP_TYPE        plp_type;
    USHORT               plp_id;
} DIGITAL_TUNE_TPS_DVBT2;

typedef struct { 
    DIGITAL_TUNE_MODE mode;
    union {
            DIGITAL_TUNE_TPS_DVBT2 dvbt2;  
          }tps; 
} DIGITAL_TUNE_TPS;

typedef struct {
    USHORT cnr_min;
    USHORT cnr_max;
    ULONG  cnr_delay;
    UBYTE  cnr_scale_factor;
} RF_CNR_CAPS;

typedef struct {
    UBYTE signal_strength_min;
    UBYTE signal_strength_max;
} RF_STRENGTH_CAPS;

typedef enum
{
    TMCC_TYPE_ISDBT_SYSTEM,
    TMCC_TYPE_ISDBT_TP_CURRENT,
    TMCC_TYPE_ISDBT_TP_NEXT
}TMCC_TYPE;

typedef struct
{
    UBYTE   system_id;
    UBYTE   switching;
    UBYTE   eaws;
} TMCC_SYSTEM;

typedef enum 
{
    TMCC_NO_PARTIAL_RECEPTION        = 0,
    TMCC_PARTIAL_RECEPTION_AVAILABLE = 1
} TMCC_PARTIAL_RECEPTION;

typedef struct
{
    DTTV_QAM_MODE   modulation;
    DTTV_CODE_RATE  fec;
    UBYTE           segments;
} TMCC_LAYER;

typedef struct
{
    TMCC_PARTIAL_RECEPTION  partial;
    TMCC_LAYER              layer_a;
    TMCC_LAYER              layer_b;
    TMCC_LAYER              layer_c;
} TMCC_CHANNEL;

typedef struct
{
    union
    {
        TMCC_SYSTEM    system;
        TMCC_CHANNEL   current;
        TMCC_CHANNEL   next;
        UBYTE          reserved[28];	
    }data;
}DIGITAL_TUNE_TMCC;

typedef enum
{
    AC_TYPE_1,
    AC_TYPE_2
}AC_TYPE;

typedef struct
{
    USHORT    ac_data_size;
    BOOLEAN   more_ac_data;
    UBYTE     ac_data[AC_DATA_BUFFER_SIZE];
}AC_DATA;


#define SIGNAL_LIST_FULL               16
#define UNSUPPORTED_MODE               17
#define POLARISATION_CONTROL_DISABLED  18
#define FREQ_SCAN_IN_PROGRESS          19
#define NO_FREQ_SCAN_STARTED           20
#define NO_FREQ_SCAN_IN_PROGRESS       21

extern HDI_STATUS CORESetRfFrontEndsXt (DEVICE_NO satellite_front_end,
                                      DEVICE_NO cable_front_end,
                                      DEVICE_NO terrestrial_front_end,
                                      DEVICE_NO reserved_1,
                                      DEVICE_NO reserved_2);

extern HDI_STATUS CORESetLnbSupportedModesXt (RF_FRONT_ENDS front_end,
                                            DEVICE_NO device_no,
                                            BOOLEAN voltage,
                                            BOOLEAN current,
                                            BOOLEAN pulse);
                                            
extern HDI_STATUS CORETsBufferHighThresholdReachedXt (RF_FRONT_ENDS front_end,
                                                      DEVICE_NO device_no, 
                                                      ULONG buffer_level);

extern HDI_STATUS CORETsBufferLowThresholdReachedXt(RF_FRONT_ENDS front_end,
                                                    DEVICE_NO device_no, 
                                                    ULONG buffer_level);

extern HDI_STATUS HDIGetSatCapabilityXt (DEVICE_NO device_no,
                                         SAT_FRONT_END_CAPS *sat_capability_p);

extern HDI_STATUS CORESetRfRangeXt  (RF_FRONT_ENDS front_end,
                                     DEVICE_NO device_no,
                                     ULONG min_frequency,
                                     ULONG max_frequency);

extern HDI_STATUS HDIActivateRfFrontEndXt(XCONNECTION xconnection,
                                         RF_FRONT_ENDS front_end,
                                         DEVICE_NO device_no);

extern HDI_STATUS HDIDeactivateRfFrontEndXt(XCONNECTION xconnection,
                                            RF_FRONT_ENDS front_end,
                                            DEVICE_NO device_no);


extern HDI_STATUS HDIRequestSatLockXt (DEVICE_NO device_no,
                                       MODULATION_PARAMS *modulation_p,
                                       RATE_PARAMS       *rate_p);

extern HDI_STATUS HDIRequestSatLockXtEx (DEVICE_NO device_no,
                                         MODULATION_PARAMS_EX *modulation_p,
                                         RATE_PARAMS *rate_p);

extern HDI_STATUS HDIRequestSatStatusXt (DEVICE_NO device_no,
                                         SAT_LOCK_STATUS *sat_status_p,
                                        TAG             *locked_rate_p);


extern HDI_STATUS HDIGetRfSignalStrengthXt (RF_FRONT_ENDS front_end,
                                        DEVICE_NO device_no,
                                        UBYTE *signal_strength_p);

extern HDI_STATUS HDIGetSignalBERXt (RF_FRONT_ENDS front_end,
                                   DEVICE_NO device_no,
                                   ULONG *error_count_p,
                                   ULONG *count_window_p);

extern HDI_STATUS HDISelectLnbPolarisationControlXt (RF_FRONT_ENDS front_end,
                                        DEVICE_NO device_no,
                                        POLARISATION_MODES mode);

extern HDI_STATUS HDISetLnbPolarisationXt (RF_FRONT_ENDS front_end,
                                        DEVICE_NO device_no,
                                        POLARISATION signal_polarisation);

extern HDI_STATUS HDIActivateLnb22KHzToneXt (RF_FRONT_ENDS front_end,
                                            DEVICE_NO device_no,
                                            BOOLEAN state);

extern HDI_STATUS HDIAddSatRateParameters (RATE_PARAMS *alternative_rate_p);

extern HDI_STATUS HDISetSatFreqSearchRange (USHORT upper_bound,
                                            USHORT lower_bound);



extern HDI_STATUS HDIRequestDTTVLockXt (DEVICE_NO device_no,
                                        DTTV_MODULATION_PARAMS *modulation_p);

extern HDI_STATUS HDIRequestDTTVStatusXt (DEVICE_NO device_no,
                                          DTTV_LOCK_STATUS *dttv_status_p,
                                          DTTV_MODULATION_PARAMS *dttv_params_p);

extern HDI_STATUS HDIGetDTTVInfoXt (DEVICE_NO device_no,
                                    DTTV_INFO *dttv_info_p);

extern HDI_STATUS HDIGetDTTVAFCOffsetXt (DEVICE_NO device_no,
                                         LONG *dttv_offset_p);

extern HDI_STATUS HDISetDTTVHierarchyStreamXt (DEVICE_NO device_no,
                                               DTTV_HIERARCHY_STREAM selected_stream);


/*
 * These are the extra HDI functions for the DVB_SC box.
 * The front end look up tables need the original satellite
 * frequency, not the L-band frequency.
 */
extern HDI_STATUS HDIQAMRequestSatLock(MODULATION_PARAMS *modulation_p,
                                     RATE_PARAMS *rate_p, ULONG frequency);
extern HDI_STATUS HDIQAMRequestCableLock(CABLE_PARAMSP cableparams_p);
extern HDI_STATUS HDIQAMGetMaxTableEntries(USHORT* entries);
extern HDI_STATUS HDIQAMGetSymbolTableEntries(USHORT* entries);
extern HDI_STATUS HDIQAMTableReset(void);
extern HDI_STATUS HDIQAMSetEntry(USHORT entry, CABLE_PARAMSP cableparams_p,
                          SATELLITE_PARAMSP satelliteparams_p);
extern HDI_STATUS HDIQAMCheckEntry(SATELLITE_PARAMSP satelliteparams_p);
extern HDI_STATUS HDIQAMGetEntry (USHORT entry, CABLE_PARAMSP cableparams_p,
                        SATELLITE_PARAMSP satelliteparams_p);
extern HDI_STATUS HDIQAMGetStepSize(ULONG* stepsize);
extern HDI_STATUS HDIQAMUpdateEntry( SATELLITE_PARAMSP satelliteparams_p);
extern HDI_STATUS HDIQAMAddSymbolRate(USHORT entry, ULONG symbolrate, FEC_RATES code_rate);
extern HDI_STATUS HDIQAMGetSymbolRate(USHORT entry, ULONG* symbolrate_p, FEC_RATES* code_rate_p);

extern HDI_STATUS HDIRequestCableLockXt(DEVICE_NO device_no,
                                        DVB_CABLE_PARAMS *cable_p);

extern HDI_STATUS HDIRequestCableStatusXt(DEVICE_NO device_no,
                                         CABLE_LOCK_STATUS *cable_status_p,
                                          DVB_CABLE_PARAMS *cable_p);

extern HDI_STATUS HDIGetCableCapabilityXt(DEVICE_NO device_no,
                                        CABLE_FRONT_END_CAPS **cable_capability_p);

extern HDI_STATUS HDISetCableBandPlanXt(DEVICE_NO device_no,
                                        CHANNEL_MODE channel_mode);

/*
 * This is for any STB that has an analogue front end
 *  (usually only cable boxes).
 *
 * IPW 5th January 2001
 */
extern HDI_STATUS HDIRequestAnalogueLock(USHORT channel_number);

/* new rf interface for generic tuner  */
extern HDI_STATUS HDIRequestDigitalLockXt(DEVICE_NO device_no, DIGITAL_TUNE_REQUEST *request_p);

extern HDI_STATUS HDIRequestDigitalStatusXt(DIGITAL_TUNE_MODE mode,
                                            DEVICE_NO device_no,
                                            DIGITAL_LOCK_STATUS *digital_status_p,
                                            DIGITAL_TUNE_PARAMS *locked_info_p);

extern HDI_STATUS HDIGetDigitalLockCapability(DIGITAL_FRONTEND_CAPS *digital_capability_p);

extern HDI_STATUS HDIGetDigitalTunePlpListXt(DIGITAL_TUNE_MODE mode,
                                             DEVICE_NO device_no,
                                             DIGITAL_LOCK_STATUS *digital_status_p,
                                             PLP_INFO *plp_info_p);

extern HDI_STATUS HDIGetDigitalTuneTpsXt(DIGITAL_TUNE_MODE mode,
                                         DEVICE_NO device_no,
                                         DIGITAL_TUNE_TPS *tps_info_p);
                                         
extern HDI_STATUS HDIGetDigitalTuneTmccXt(DIGITAL_TUNE_MODE mode,
                                          DEVICE_NO device_no,
                                          TMCC_TYPE tmcc_type,
                                          DIGITAL_LOCK_STATUS *digital_status_p,
                                          DIGITAL_TUNE_TMCC  *tmcc_info_p);
                                          
extern HDI_STATUS HDIGetDigitalTuneAcXt(DIGITAL_TUNE_MODE mode,
                                        DEVICE_NO device_no,
                                        AC_TYPE ac_type,
                                        DIGITAL_LOCK_STATUS *digital_status_p,
                                        AC_DATA *ac_data);

/* diseqc */
extern HDI_STATUS HDISendDiseqcCommandXt( DEVICE_NO device_no, USHORT command_len, const UBYTE *command, TAG tag );

extern HDI_STATUS HDIGetRfCNRXt( RF_FRONT_ENDS front_end, DEVICE_NO device_no, UBYTE* cnr_p);

extern HDI_STATUS HDIGetRfCNRCapabilityXt( RF_FRONT_ENDS front_end,
                                           DEVICE_NO device_no,
                                           RF_CNR_CAPS *cnr_caps_p);

extern HDI_STATUS HDIGetRfCNRXtEx( RF_FRONT_ENDS front_end,
                                   DEVICE_NO device,
                                   USHORT* cnr_p);
                                   
extern HDI_STATUS HDIGetRfSignalStrengthXtEx( RF_FRONT_ENDS front_end,
                                              DEVICE_NO device_no,
                                              UBYTE *signal_strength_p);

extern HDI_STATUS HDIGetRfSignalStrengthCapXt( RF_FRONT_ENDS front_end,
                                               DEVICE_NO device_no,
                                               RF_STRENGTH_CAPS *strength_caps_p);
                                        
/* TS Buffer level API , 18th/Mar/2009*/
extern HDI_STATUS HDISetTsBufferInputThresholdXt (RF_FRONT_ENDS front_end,
                                                  DEVICE_NO device_no, 
                                                  ULONG high_threshold, 
                                                  ULONG low_threshold);

extern HDI_STATUS HDIGetTsBufferLevelXt(RF_FRONT_ENDS front_end,
                                        DEVICE_NO device_no,
                                        ULONG *buffer_level_p);

#endif /* #ifndef _HDIFRONT.H */

