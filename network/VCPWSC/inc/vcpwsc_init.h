/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : VCPWSC(voice command parsing web server client)
*  File Name         : vcpwsc_init.h
*  Author            : vasundhara kamat
*  Originated        :
*
*  Description       :Initialization interfaces of vcpwsc
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _VCPWSC_INIT_H_
#define _VCPWSC_INIT_H_

#include "type.h"

/*Initialises VCPWSC*/
void VCPWSC_Init(void);

/*Fetched the Initialisation status of VCPWSC*/
BOOLEAN VCPWSC_GetInitStatus(void);

/*Sets the Initialisation status of VCPWSC*/
void VCPWSC_SetInitStatus(BOOLEAN init_status);

#endif /* !_VCPWSC_INIT_H_ */

