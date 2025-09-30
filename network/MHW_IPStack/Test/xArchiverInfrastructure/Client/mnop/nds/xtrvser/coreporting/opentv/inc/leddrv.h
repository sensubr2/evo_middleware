/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: LED driver XTV.

    CODE STANDARDS - for developer to do:
    1. Add "purpose" above
    2. Fill in function headers
    3. Write comments for lines with "????"

  ===========================================================================
  VSS file:    $Workfile: Leddrv.h $    $Revision: 10 $
  VSS last change:    $Author: Ninbari $    $Date: 2/26/04 4:43p $    $Modtime: 2/26/04 11:42a $
  
\*****************************************************************************/

#ifndef _LEDDRV_H_
#define _LEDDRV_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define _XLEDDRV_MODULE    47

/* PSC led modes */
#define XLED_OFF_MODE        SPIN_LED_DISABLE
#define XLED_STANDARD_MODE   SPIN_LED_ENABLE
#define XLED_DEMO_MODE       SPIN_LED_DEMO_MODE

/* led states */

#define XLED_FORWARD_DIR     SPIN_LED_FORWARD_DIR
#define XLED_REVERSE_DIR     SPIN_LED_REVERSE_DIR

#define XLED_SPEED_PAUSED     SPIN_LED_PAUSE
#define XLED_SPEED_SLOW      SPIN_LED_SLOW
#define XLED_SPEED_NORMAL    SPIN_LED_NORMAL
#define XLED_SPEED_FAST      SPIN_LED_FAST


/* module error types */
#define  XSTATUS_GET_LED_FAIL       1
#define  XSTATUS_SET_LED_FAIL       2

#define  XSTATUS_GET_SPINMOD_FAIL   3
#define  XSTATUS_SET_SPINMOD_FAIL   4

#define  XSTATUS_GET_SPINLED_FAIL   5
#define  XSTATUS_SET_SPINLED_FAIL   6

#define  XSTATUS_GET_LEDINFO_FAIL   7

/* module error codes */
#define E_XSTATUS_GET_LED_FAIL      X_ERR_CREATE(_XLEDDRV_MODULE, XSTATUS_GET_LED_FAIL     ,"fail get panel state led")
#define E_XSTATUS_SET_LED_FAIL      X_ERR_CREATE(_XLEDDRV_MODULE, XSTATUS_SET_LED_FAIL     ,"fail set panel state led")

#define E_XSTATUS_GET_SPINMOD_FAIL  X_ERR_CREATE(_XLEDDRV_MODULE, XSTATUS_GET_SPINMOD_FAIL ,"fail set spin mod led")
#define E_XSTATUS_SET_SPINMOD_FAIL  X_ERR_CREATE(_XLEDDRV_MODULE, XSTATUS_SET_SPINMOD_FAIL ,"fail set spin mod led")

#define E_XSTATUS_GET_SPINLED_FAIL  X_ERR_CREATE(_XLEDDRV_MODULE, XSTATUS_GET_SPINLED_FAIL ,"fail get spin state led")
#define E_XSTATUS_SET_SPINLED_FAIL  X_ERR_CREATE(_XLEDDRV_MODULE, XSTATUS_SET_SPINLED_FAIL ,"fail set spin state led")

#define E_XSTATUS_GET_LEDINFO_FAIL  X_ERR_CREATE(_XLEDDRV_MODULE, XSTATUS_GET_LEDINFO_FAIL ,"fail get led blink mask")

/* led source message */
#define E_LEDDRV_PSCDEMO_LED_NOTIFY_DEMO_NEXT_STAGE 417
#define E_LEDDRV_PSC_LED_NOTITY_OPER_MESSAGE        416

/* led code message */
#define E_LEDDRV_PSC_LED_MODE_MESSAGE                   1
#define E_LEDDRV_PSC_LED_PLAY_MESSAGE                   2
#define E_LEDDRV_PSC_LED_SPIN_MESSAGE                   3
#define E_LEDDRV_PSC_LED_RECOED_MESSAGE                 4
#define E_LEDDRV_DEMO_LED_NEXT_STAGE_MESSAGE            5
#define E_LEDDRV_PSCLED_DEMO_START_DEMO_MSG             6
#define E_LEDDRV_PSC_DISP_SEM_STAT                      7


typedef struct _PSC_LED_DB_STR {
    XULONG      setup_mode;
    XUCHAR      RecLedState;
    XUCHAR      PlayLedState;
	XUCHAR		SpinLedState;
    XULONG      PlayLedSpeed;
    XULONG      PlayLedDirection;
} PSC_LED_DB_STR;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CORE_leddrvInit (void);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
void  CORE_LeddrvRunTasks (void);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PSC_setledmod (_in_ XULONG  setupmod);
/*!<
  \Description: 
  \Parameters: 
      \- setupmod : 
  \Returns: 
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PSC_getledmod (_out_ XULONG  *pSetupmod);
/*!<
  \Description: 
  \Parameters: 
      \- pSetupmod : 
  \Returns: 
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LED_SetRecord(_in_ XLED_OP_MODE LedMode);
/*!<
  \Description: Handles the record led.
  \Parameters:
 		XLED_OP_MODE.
  \Returns:
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LED_SetPlay(_in_ XLED_OP_MODE LedMode);
/*!<
  \Description: Handles the play led.
  \Parameters:
 		XLED_OP_MODE.
  \Returns:
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LED_SetSpin(_in_ XLED_OP_MODE LedMode,
							_in_ XLONG speed);
/*!<
  \Description: Handles the spin led.
  \Parameters:
 		XLED_OP_MODE.
  \Returns:
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LED_SetDemo(_in_ XLED_OP_MODE LedMode);
/*!<
  \Description: Handles the demo mode.
  \Parameters:
 		XLED_OP_MODE.
  \Returns:
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LED_Spinner(_in_ XUCHAR SpinLedState);
/*!<
  \Description: Manipulate the spin led.
  \Parameters:
 		SpinLedState - on or off.
  \Returns:
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC void Leddrvtasks_Wait_For_Fire_Up(void);
/*!<
  \Description: 
  \Parameters: 
      \- void : 
  \Returns: 
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LED_SetBooleanState(_in_	XLED_OP_MODE LedMode,
									_out_	XUCHAR* Led);
/*!<
  \Description: Turn on/off a boolean led.
  \Parameters:
 		LedMode
		*Led.
  \Returns:
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC void LED_SetSpinState(_in_ XLONG speed);
/*!<
  \Description: set speed and direction of the spin led.
  \Parameters:
 		speed
  \Returns:
\*----------------------------------------------------------------------------*/


#endif /* #ifndef _LEDDRV_H_ */
