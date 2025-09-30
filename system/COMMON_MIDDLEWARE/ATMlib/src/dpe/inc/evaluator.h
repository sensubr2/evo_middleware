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

#ifndef EVALUATOR_H
#define EVALUATOR_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "dpe_common.h"
#include "ev_stack.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Class
\*****************************************************************************/

class Evaluator
{
public:
	static Evaluator* GetInstance();
	SYSTEM_STATUS EvaluateRule(int		length,
							   uint8_t	*data,
							   bool		*is_fulfilled);
private:
	EvStack	Stack;
	uint8_t *Rule;
	int		RuleLength;

	Evaluator(void):Rule(NULL), RuleLength(0) {};	/* Evaluator is a singleton */
	SYSTEM_STATUS ReadAndHandleToken(int *pos);
	SYSTEM_STATUS HandleAttributeToken(uint16_t attribute_id);
	SYSTEM_STATUS ExecuteOperator(int oper);
	SYSTEM_STATUS CalcOperatorOnNumbers(bool *res, int oper, uint32_t num2, uint32_t num1);
	SYSTEM_STATUS CalcOperatorOnCaServiceId(bool *res, int oper, DPE_ATTRIBUTE_TYPE type2, uint32_t num2,
																 DPE_ATTRIBUTE_TYPE type1, uint32_t num1);
};

#endif /* EVALUATOR_H */

