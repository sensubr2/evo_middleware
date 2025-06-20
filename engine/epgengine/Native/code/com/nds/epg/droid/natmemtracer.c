/*****************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        	:  NDS Core EPG Engine
*  Task/Module Name   	:  droid
*  File Name           	:  natmemtracer.c
*  Author              	:  ashwinn
*  Originated          	:  
*
*  Description         	:  Native memtracer file
*
******************************************************************************/

#include "vm_defs.h"
#include "natmemtracer.h"
#include "type.h"
#include "apitype.h"
#include "jni.h"
#include "nat.h"
#include "memtracer.h"



NATEXPORT void NATCALL NATMEMTRACER_natStartTraceMemoryLeak(NatEnv* env, jclass thisClass)
{
	
	ENGAPIMemtracerInit();
}


NATEXPORT jint NATCALL NATMEMTRACER_natGetMemoryLeak(NatEnv* env, jclass thisClass)
{      
        jint retValue = 0;
	
	retValue = ENGAPIMemtracerGetResult();

	return retValue;
}


