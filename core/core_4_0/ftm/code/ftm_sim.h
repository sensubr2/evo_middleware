/****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  Frequency Translation Module (FTM)
*  File Name           :  ftm_sim.h
*  Author              :  Daniel Celano
*  Originated          :  27/01/2006
*
*  Description         :  FTM simulator include file
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   yint  $$Date:   May 09 2006 16:09:36  $
*
*****************************************************************************/


#ifndef _FTM_HDI_SIM_H_
#define _FTM_HDI_SIM_H_

/*
    Indices into remote command package.
*/
#define FTM_SIM_CMD_BYTE          (0)
#define FTM_SIM_SRC_ADD_BYTE      (1)
#define FTM_SIM_DES_ADD_BYTE      (2)
#define FTM_SIM_OPT_SIZE_BYTE     (3)
#define FTM_SIM_HDR_CRC_BYTE      (4)
#define FTM_SIM_HDR_OPT_DATA_BYTE (5)
/*
    Masks and flags for remote command.
*/
#define FTM_SIM_ADD_MASK ((UBYTE)0x0F)
#define FTM_SIM_BROAD_ADD ((UBYTE)0x0F)
#define FTM_SIM_RSP_FLAG ((UBYTE)0x40)
#define FTM_SIM_CMD_MASK (0x3F)

/*
    Maximum size for a command.
*/
#define FTM_SIM_CMD_SIZE (128)

/*
    Size of remote command header.
*/
#define FTM_SIM_HDR_SIZE_NOCRC (4)
#define FTM_SIM_HDR_SIZE       (FTM_SIM_HDR_SIZE_NOCRC+1)

/*
    Various bit masks.
*/
#define FTM_SIM_HDI_LOCAL_FLAG  ((UBYTE)0x80)
#define FTM_SIM_NET_ACT_BIT     (0x00000080UL)
#define FTM_SIM_HDI_CMD_FLAG    ((UBYTE)0x80)
#define FTM_SIM_LCL_LEN_MASK    ((UBYTE)0x7F)

/*
    Indices into local HDI package.
*/
#define FTM_SIM_HDI_CMD_BYTE    (0)
#define FTM_SIM_HDI_MSG         (1)
#define FTM_SIM_HDI_HDR_SIZE    (1)

/*
    Indices into local command package.
*/
#define FTM_SIM_LCL_LEN_BYTE    (0)
#define FTM_SIM_LCL_CMD_BYTE    (1)
#define FTM_SIM_LCL_DATA        (2)

/*
    Remote FTM commands
*/
typedef enum {
    FTM_SIM_RMT_NOP =        0x00,
    FTM_SIM_RMT_REG =        0x01,
    FTM_SIM_RMT_AGC =        0x02,
    FTM_SIM_RMT_EXT_TUN =    0x05,
    FTM_SIM_RMT_HEART =      0x06,
    FTM_SIM_RMT_SOFT_RESET = 0x07,
    FTM_SIM_RMT_FTM_UP =     0x08,
    FTM_SIM_RMT_POWER_SAVE = 0x09,
    FTM_SIM_RMT_VERSION =    0x0A,
    FTM_SIM_RMT_DIAG =       0x0B,
    FTM_SIM_RMT_LOCK =       0x0E,
    FTM_SIM_RMT_UNLOCK =     0x0F,
    FTM_SIM_RMT_WRITE =      0x10,
    FTM_SIM_RMT_READ =       0x11,
    FTM_SIM_RMT_ERASE =      0x12,
    FTM_SIM_RMT_OFFER =      0x14,

    FTM_SIM_RMT_FAILURE =    0x3F,
    FTM_SIM_RMT_UNSUPP  =    0x37,
    FTM_SIM_RMT_BUSY =       0x34
} FTM_RMT_CMD_T;

/*
    Local FTM commands
*/
typedef enum {
    FTM_SIM_LCL_SETRXMASK = 0x02,
    FTM_SIM_LCL_GETRXMASK = 0x03,
    FTM_SIM_LCL_SETOPTION = 0x04,
    FTM_SIM_LCL_GETOPTION = 0x05
} FTM_LCL_CMD_T;

/*
    Error types which can be injected.
*/
typedef enum {
    FTM_SIM_RMT_ERR_NONE = 0,
    FTM_SIM_RMT_ERR_CRC = 1,
    FTM_SIM_RMT_ERR_LOST_MESSAGE = 2,
    FTM_SIM_RMT_ERR_BAD_REPLY = 3,
    FTM_SIM_RMT_ERR_JUNK_BACK = 4,
    FTM_SIM_RMT_ERR_UNSUPP_MSG = 5,
    FTM_SIM_RMT_ERR_BUSY = 6
} FTM_ERROR_T;

/*
    FTM sim states.
*/
typedef enum {
    FTM_SIM_STARTING = 0,
    FTM_SIM_INACTIVE,
    FTM_SIM_PROCESSING,
    FTM_SIM_ERROR
} FTM_SIM_STATE_T;

/*
    FTM sim data.
*/
typedef struct {
    /*
        Current state of simulator - busy, inactive etc.
    */
      FTM_SIM_STATE_T state;
    /*
        Error to be injected on next message.
    */
      FTM_ERROR_T error;
    /*
        Used to produce ramdon numbers.
    */
      ULONG magiccount;
    /*
        Arbitary used for error creative.
    */
      UBYTE errordata;
    /*
        Delay used for next message response.
    */
      ULONG delay;
    /*
        Used to store FTM data.
    */
      ULONG options;
      ULONG locked;
      ULONG rxoptions;

      ULONG f_ftm_sim_timer_id;
    /*
        Used to repeat error.
    */
      UBYTE repeat;
      UBYTE count;

      BOOLEAN ftm_detected; /* TRUE - detected.. FALSE - Not Detected */
} FTM_SIM_DATA_T;

#endif /* _FTM_HDI_SIM_H_ */


