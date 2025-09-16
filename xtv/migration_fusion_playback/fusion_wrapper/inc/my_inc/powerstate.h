/**********************************************\
* Copyright (C) 2003-2008: NDS Ltd.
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

/*! @addtogroup PowerStateControl 

*/
/* @{ */


/*! @brief Possible power states
 @note Power state values are defined as flags, which means that each value has one bit set. @n Thus several power states can be represented in a single 
   OR masked variable.
  
*/
typedef enum xtv_power_state{
	E_XTV_POWER_STATE_TRANSITION = 0,	/*!< @brief   Change of power state in progress */
	E_XTV_POWER_STATE_ON		= 0x01,	/*!< @brief   The HDD is fully functional */
	E_XTV_POWER_STATE_OFF		= 0x02,	/*!< @brief   The HDD is powered off. Any IO operation (read, write) will fail; equivalent to SLEEP state */
	E_XTV_POWER_STATE_IDLE		= 0x04,	/*!< @brief   Power state is IDLE as defined in ATA standard  */
	E_XTV_POWER_STATE_STAND_BY	= 0x08,	/*!< @brief   Power state is STAND BY as defined in ATA standard  */
	E_XTV_POWER_STATE_SLEEP		= 0x10,	/*!< @brief   Power state is SLEEP as defined in ATA standard  */
	E_XTV_POWER_STATE_ERROR     = 0x20	/*!< @brief   There was an error in the process of the power state 
										change (such as error from the disk or the file system driver has timed out) 
*/
} XTV_POWER_STATE;

/* @} */
/* end of PowerStateControl group */



#endif /* POWER_STATE_H */

