/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef EV_STACK_H
#define EV_STACK_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "dpe_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MAX_STACK_SIZE	256

class EvStack
{
public:
	EvStack():Pos(0U){};
	void Reset(void);
	bool IsEmpty(void);
	SYSTEM_STATUS Push(void);	/*if attribute_id not found*/
	SYSTEM_STATUS Push(uint8_t  val);
	SYSTEM_STATUS Push(uint16_t val);
	SYSTEM_STATUS Push(uint32_t	val);
	SYSTEM_STATUS PushCA(void); /*For ca attributes*/
	SYSTEM_STATUS Pop(uint32_t *num);
	SYSTEM_STATUS Pop(DPE_ATTRIBUTE_TYPE *type, uint32_t *val);
private:
	char Data[MAX_STACK_SIZE];
	uint32_t Pos;
};

#endif /* EV_STACK_H */

