/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV OtvNatChan
	Module:			
	File:			ODeclare.h
	Author:			Semion Zak
	Date:			04/05/2000

	Description:	O-code functions declarations for use in native code.
	History:
****************************************************************************/
#undef DEF_O_FUNC
#define DEF_O_FUNC(name, mode) 	int name(void* array); 
#include "odefine.h"
