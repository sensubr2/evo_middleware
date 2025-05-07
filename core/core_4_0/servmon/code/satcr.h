/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  SATCR
*  File Name           :  satcr.h
*  Author              :
*  Originated          :  26/03/2010
*
*  Description         :  Header file for all the events that enter the
*                      :  SATCR Task from other CORE tasks
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:    $
*
*****************************************************************************/
#ifndef SATCR_H_INCLUDED
#define SATCR_H_INCLUDED

/* Reference base for SATCR events */
#define SATCR_OFFSET                             (0x41000000UL)

/* Event used to retry SATCR request */
#define SATCR_EV_TIMER_RETRY_POWER_OFF           (SATCR_OFFSET + 0x100)

#define SATCR_EV_TIMER_RETRY_TUNE_REQUEST        (SATCR_OFFSET + 0x101)

#define SATCR_EV_SDT_RETRY_TUNE_REQUEST          (SATCR_OFFSET + 0x102)

#define SATCR_EV_NEW_TS_THIRD_PARTY_TUNE_REQUEST (SATCR_OFFSET + 0x103)

#define SATCR_EV_SYNC_RETURN                     (SATCR_OFFSET + 0x104)

#define SATCR_EV_NEW_HOME_TS_TUNE_REQUEST        (SATCR_OFFSET + 0x105)

#define SATCR_EV_STEP_SCAN_STATE_CHANGED         (SATCR_OFFSET + 0x106)

#define SATCR_EV_XCONNECTION_DESTROYED           (SATCR_OFFSET + 0x107)

#define SATCR_EV_SET_USER_BAND_INFO              (SATCR_OFFSET + 0x108)

#define SATCR_EV_SET_DISEQC_MODE                 (SATCR_OFFSET + 0x109)

#define SATCR_EV_UB_CONFIG_SET         (SATCR_OFFSET + 0x10A)

/*
 temporarily added the structure because we are not clear where to add this in HDI4
 Need to analyse and to be removed from Core
 */
/* Structure defining the parameters for SATCR LNB */
typedef struct satrc_lnb_params
{
    UBYTE  LNB_band; /*LNB_LOW_BAND, LNB_HIGH_BAND*/
    UBYTE  Polarization; /*HORIZONTAL, VERTICAL*/
    UBYTE  satcr_no;
    USHORT Satellite_position;
}SATCR_LNB_PARAMS;

/* Structure defining the parameters for SATCR LNB re - tune request */
typedef struct satcr_pl_tune_status
{
    DEVICE_NO               device_no; /* Device/tuner number */
    SATCR_LNB_PARAMS        lnb_params;
    MODULATION_PARAMS_EX    modulation_ex;
    RATE_PARAMS             rate;
    XCONNECTION             xconn;
    ULONG                   frontend_caps; /* Front end capability - DVBS / DVBS2 */
}SATCR_PL_TUNE_REQUEST;

typedef struct satcr_pl_step_scan_changed
{
    BOOLEAN     step_scan_running;
} SATCR_PL_STEP_SCAN_STATE_CHANGED;

typedef struct satcr_pl_sync_return
{
    STATUS status;
} SATCR_PL_SYNC_RETURN;

typedef struct satcr_pl_sdt_retry_tune_request
{
    XCONNECTION xconnection;
} SATCR_PL_SDT_RETRY_TUNE_REQUEST;

typedef struct satcr_pl_user_band_info
{
    DEVICE_NO tuner_device_id;
    USHORT user_band;
    UBYTE  satcr_no;
    ULONG user_band_freq;
}SATCR_PL_USER_BAND_INFO ;

typedef struct satcr_pl_xconnection_destroyed
{
    XCONNECTION xconnection;
}SATCR_PL_XCONNECTION_DESTROYED;

typedef struct satcr_pl_ub_set_config
{
    ULONG     ub_set_used;
} SATCR_PL_UB_CONFIG_SET;

#endif /* SATCR_H_INCLUDED */

