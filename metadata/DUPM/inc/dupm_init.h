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
*  Task/Module Name  : DUPM(User Profile Manager)
*  File Name         : dupm_init.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/*Initialises DUPM*/
void DUPM_Init(void);

/*Fetched the Initialisation status of DUPM*/
BOOLEAN DUPM_GetInitStatus(void);

/*Sets the Initialisation status of DUPM*/
void DUPM_SetInitStatus(BOOLEAN init_status);

#ifdef ENABLE_DUPMC
void DUPM_SACStatusNotification(ULONG sac_status);
#endif /* ENABLE_DUPMC */

