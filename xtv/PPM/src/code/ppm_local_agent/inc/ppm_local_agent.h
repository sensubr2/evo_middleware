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
*  Project Name        : PPM
*  Task/Module Name    : PPM Local Agent interfaces prototypes
*  File Name           : ppm_local_agent.h
*  Author              : ShrinivasK
*  Originated          :
*
*  Description         : PPM LPS agent interface
*
******************************************************************************/
#ifndef _PPM_LOCAL_AGENT_H_
#define _PPM_LOCAL_AGENT_H_

/* @brief : Initialise local agent */
PPM_INT_STATUS PPM_LocalAgent_Initialise(void);

/* @brief : Terminate local agent */
PPM_INT_STATUS PPM_LocalAgent_Terminate(void);

#endif  /* _PPM_LOCAL_AGENT_H_ */
