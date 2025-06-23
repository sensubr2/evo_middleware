/* ********************************************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
***********************************************************************************************************
*
*  Task/Module Name    :  Animagik
*  File Name                  :  axinterpolator.cpp
*  Description                :  It contains interpolator class that support interpolation in animagik
*  Author                      :  Isha Dave
*
***********************************************************************************************************/
#include "axtype.h"
#include "axbase.hpp"
#include "axinterpolator.hpp"
#include "axlogger.hpp"

#define SCALE_FACTOR 10

AXInterpolator::AXInterpolator(void)
{
	this->distCovered = 0;
	this->prevDistEffect = 0;
	DBG((CVR_API, MOD_EFFECT, "Constructor Exit\n"));
}

void AXInterpolator::resetInterpolatorParameters()
{
	reset = AX_TRUE;
}

AX_UINT32 AXInterpolator::interpolate(AX_UINT32 duration, AX_UINT8 type, AX_INT32 currentTime)
{
	AX_INT32 total_time = duration;
	AX_INT32 uniform_time    = 0;
	AX_INT32 acceleration_time = 0;
	AX_INT32 deceleration_time = 0;
	AX_INT32 non_uniform_time = 0;
	AX_INT32 max_velocity  = 0;
	AX_ERROR_CODE er_code = AX_OK;
	AX_INT32 currentAcceleratiomType = 0;
	AX_INT32 distTravelled = 0;/* distance travelled for every refresh cycle */
	AX_INT32 time = 0;

	if( type == AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR)
	{
		uniform_time = total_time; // linear
	}
	else if(type == AX_ANIMATION_SPEED_CONTROL_TYPE_DECELERATE)
	{
		deceleration_time = total_time; // decelerate
	}
	else if(type == AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE)
	{
		acceleration_time = total_time; // accelerate
	}
	else if(type == AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE_LINEAR_DECELERATE) // acc_linear_dec
	{
		uniform_time = duration / 3;
		non_uniform_time = total_time - uniform_time;
		if(non_uniform_time % 2)
		{
			acceleration_time = (total_time - uniform_time)/2;
			deceleration_time = acceleration_time + 1;
		}
		else
		{
			acceleration_time = deceleration_time = (total_time - uniform_time)/2;
		}
	}
	if((acceleration_time) && (currentTime <= acceleration_time))
	{
		currentAcceleratiomType = AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE;
	}
	else if((uniform_time) && (currentTime >= acceleration_time) && (currentTime <= (acceleration_time + uniform_time)))
	{
		currentAcceleratiomType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR ;
	}
	else if((deceleration_time) && (currentTime >= (acceleration_time + uniform_time)) && (currentTime <= total_time))
	{
		currentAcceleratiomType = AX_ANIMATION_SPEED_CONTROL_TYPE_DECELERATE; 
	}
	if(reset  == AX_TRUE) /*at start and end of Animation configuration*/
	{
		distCovered = 0;
		prevDistEffect = 0;
		previousAcceleratiomType = currentAcceleratiomType;
		previousAccelarationTime = 0;
		reset = AX_FALSE;
	}
	/* max_velocity (v) = distance/((0.5 * acceleration_time) + uniform_time + (0.5 * decelaration_time)) */
	max_velocity = (duration * SCALE_FACTOR * 2)/((acceleration_time + (uniform_time * 2) + deceleration_time));
	/* For Acceleration effect */
	if(currentAcceleratiomType == AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE)
	{
		time = currentTime;
		/* distance (s) = ut + 1/2*a*sqare(t) where a = (v-u)/t, v = max_velocity, u = 0 */
		distTravelled = (max_velocity * time * time)/(2*acceleration_time);
		updateDistanceCoverd(time, distTravelled, currentAcceleratiomType, acceleration_time, max_velocity);
	}
	/* For Linear movement */
	else if(currentAcceleratiomType == AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR)
	{
		time =  currentTime - acceleration_time;
		/* distance (s) = ut */
		distTravelled = time * max_velocity;
		updateDistanceCoverd(time, distTravelled, currentAcceleratiomType, uniform_time, max_velocity);
	}

	/* For Deceleration effect */
	else if(currentAcceleratiomType == AX_ANIMATION_SPEED_CONTROL_TYPE_DECELERATE)
	{
		time = currentTime - (acceleration_time + uniform_time);
		/* distance (s) = ut + 1/2*a*square(t) where a = (v - u)/t , v = 0 , u = max_velocity*/
		distTravelled = ((2 * deceleration_time * max_velocity * time) -  (max_velocity * time * time))/(2 * deceleration_time); /* optimized form of s = ut + 1/2 a * sqare(t) */
		updateDistanceCoverd(time, distTravelled, currentAcceleratiomType, deceleration_time, max_velocity);	
	}
	DBG((CVR_FRQ, MOD_EFFECT, "For type[%d] and time[%d] interpolated time is[%d]\n", type, currentTime, distCovered / SCALE_FACTOR ));
	DBG((CVR_API, MOD_EFFECT, "interpolate Exit\n"));
	return (AX_UINT32)distCovered / SCALE_FACTOR;
}


AX_UINT32 AXInterpolator::updateDistanceCoverd( AX_INT32 time,
												AX_INT32 distTravelled,
												AX_INT32 currentAcceleratiomType,
												AX_INT32 currentAccelerationTime,
												AX_INT32 max_velocity)
{

	if( previousAcceleratiomType != currentAcceleratiomType)
	{
		AX_INT32 distance = 0;
		/*preserving total distance coverd in till the previous transistion */
		switch(previousAcceleratiomType)
		{
			case AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR :        /* distance (s) = ut */
				distance = previousAccelarationTime * max_velocity;				
				break;
			case AX_ANIMATION_SPEED_CONTROL_TYPE_DECELERATE:	/* distance (s) = ut + 1/2*a*square(t) where a = (v - u)/t , v = 0 , u = max_velocity*/
			case AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE:	/* distance (s) = ut + 1/2*a*sqare(t) where a = (v-u)/t, v = max_velocity, u = 0 */
				distance = (max_velocity * previousAccelarationTime ) /(2);
				break;
		}
		prevDistEffect = prevDistEffect + distance;
	}
	distCovered = prevDistEffect + distTravelled;
	previousAcceleratiomType = currentAcceleratiomType;
	previousAccelarationTime = currentAccelerationTime;
	return AX_OK;
}

