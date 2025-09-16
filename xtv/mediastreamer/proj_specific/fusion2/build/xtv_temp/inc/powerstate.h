/**********************************************\
* Copyright (C) 2003: NDS Ltd.
*
*P R O P R I E T A R Y C O N F I D E N T I A L
*
* The copyright of this document is vested in NDS .
* without whose prior written permission its contents must
* not be published, adapted, or reproduced in any form or
* disclosed or issued to any third party
**********************************************
*
* PURPOSE: Power State information
*
\**********************************************/
#ifndef POWER_STATE_H
#define POWER_STATE_H

/**********************************************\
DEFINITIONS
\**********************************************/

/* possible power states */
typedef enum xtv_power_state{
	E_XTV_POWER_STATE_TRANSITION = 0,
	E_XTV_POWER_STATE_ON		= 0x01,
	E_XTV_POWER_STATE_OFF		= 0x02,
	E_XTV_POWER_STATE_IDLE		= 0x04,
	E_XTV_POWER_STATE_STAND_BY	= 0x08,
	E_XTV_POWER_STATE_SLEEP		= 0x10
} XTV_POWER_STATE;



#endif /* POWER_STATE_H */

