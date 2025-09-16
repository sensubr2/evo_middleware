/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef MSM_CONTROL_H_
#define MSM_CONTROL_H_


#include "xtvtypes.h"

/**   @brief Returns if a MSM ready.  
      
	  The functions returns whether MSM in ready, i.e. whether MSM is in PVR state and not in transition

  
	  @retval Boolean which return the answer: XTRUE means that MSM is ready, XFALSE the contrary.
     
*/
XBOOL MSM_IsReady(void);


/**   @brief Returns if a MSM is in Active mode.

	  The functions returns whether MSM is in Active state and not in transition

	  @retval Boolean which return the answer: XTRUE means that MSM is in Active mode, XFALSE the contrary.

*/
XBOOL MSM_IsRunLevelActive(void);

/**   @brief Returns if there are opened connections.  
      
	  The functions checks whether there are opened connections and if exist, closes them via MSM_DEVICEMAN interface.
	  Implementation to a force is not implemented currently.

  
	  @retval Boolean which return the answer: XTRUE means that there are opened connections, XFALSE the contrary.
     
*/
XBOOL MSM_IsConnOpen(void);

/**	  @brief Print version string  

*/
void MSM_PrintVersion(void);

#endif
