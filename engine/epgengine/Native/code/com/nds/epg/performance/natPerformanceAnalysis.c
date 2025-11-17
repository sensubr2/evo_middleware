/************************************************************************
*Copyright (c) 2010    : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name        : Performance
*  Task/Module Name    : Native part of performance analysis
*  File Name           : natPerformanceAnalysis.c
*  Author              : Ajay
**
*  Description         : This file contains the functions of MW to support performance
*                        measurment.
*
**************************************************************************/



#include "type.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "locator.h"

#include "natdata.h"
#include "jni.h"
#include "nat.h"
#include "natPerformanceAnalysis.h"
#include "natlocator.h"


NATEXPORT jint NATCALL NATPERFORMANCEANALYSIS_natGetBootUpTime(
                                                        NatEnv   *env,
                                                        jclass     thisClass)
{
    jint bootUpTime = 0;
    
    bootUpTime = PA_GetBootUpTime();
    
    return (bootUpTime);
}


NATEXPORT void NATCALL NATPERFORMANCEANALYSIS_natSetChannelChangeRequest( 
                                                        NatEnv     *env, 
                                                        jclass     thisClass,
                                                        jobject  jServiceLocator)
{      
    LOCATOR locator = {0};

    if((NULL != env) && (jServiceLocator != 0))
    {
        if (OK == NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,jServiceLocator,&locator))
        {
            PA_ChannelChangeRequested(&locator.loc.srv_ref);
        }
    }
}

NATEXPORT jint NATCALL NATPERFORMANCEANALYSIS_natGetChannelChangeTime( 
                                         NatEnv     *env, 
                                         jclass     thisClass,
                                         jobject    jServiceLocator)
{
    LOCATOR locator = {0};
    
    if((NULL != env) && (jServiceLocator != 0))
    {
        if (OK == NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jServiceLocator, &locator))
        {
            return PA_GetChannelChangeTime(&locator.loc.srv_ref);
        }
    }
    
    /* Return 0 if parameters are invalid or deserialization fails */
    return 0;
}

