/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV OtvNatChan
	Module:
	File:			NDeclare.h
	Author:			Semion Zak
	Date:			04/05/2000

	Description:	Total (service + user) Native code functions declarations
	History:
****************************************************************************/
/*#define DEF_N_FUNC(name, mode) 	int name(void* array, int mod); */
#undef DEF_N_FUNC
#define DEF_N_FUNC(name) 	XOTVCH_STATUS name(void* array);
#include "totndef.h"
#ifdef BRIDGE_DEBUG
#define BRIDGE_DBG(X) o_printf##X
#else
#define BRIDGE_DBG(X)
#endif
#define BRIDGE_SHW(X) o_printf##X
