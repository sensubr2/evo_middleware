#include "stdafx.h"

#include "parambagtypes.h"
#include "parambagapi.h"

PARAMBAG_API_STATUS PARAMBAG_API_Create(PARAMBAG_PARAMETER_BAG *param_bag)
{
	//MOCK(1, (OUT(param_bag)));
	return PARAMBAG_STATUS_OK;
}

PARAMBAG_API_STATUS PARAMBAG_API_SetParameter(PARAMBAG_PARAMETER_BAG param_bag,
											  PARAMBAG_BAG_PARAMETER *pParam,
											  PARAMBAG_ULONG num_of_params )

{
	//MOCK(3, (IN(param_bag), IN(pParam), IN(num_of_params)));
	return PARAMBAG_STATUS_OK;
}

PARAMBAG_API_STATUS PARAMBAG_API_ParameterBagDestroy(PARAMBAG_PARAMETER_BAG param_bag)
{
	//MOCK(1, (IN(param_bag)));
	return PARAMBAG_STATUS_OK;
}

