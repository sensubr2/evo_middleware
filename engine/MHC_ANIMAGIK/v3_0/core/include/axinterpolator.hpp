/* *************************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**************************************************************************************
*
*  Task/Module Name	:	Animagik
*  File Name        :	axinterpolator.hpp  
*  Description		:	Interface to define interpolator class for interpolation
*  Author		    :	Isha Dave
*
***************************************************************************************
*
*  Last Modification
*  -------------------------------------------------------
*  $Revision: 03   $$Author:ishab     $$Date: 2012 Jan 11    $
*
***************************************************************************************/
#ifndef __AXINTERPOLATOR_HPP__
#define __AXINTERPOLATOR_HPP__

class AXInterpolator : public AXBase
{
	public:	
		AXInterpolator(void);
		AX_UINT32 interpolate(AX_UINT32 duration, AX_UINT8 type, AX_INT32 time);
		AX_UINT32 updateDistanceCoverd( AX_INT32 time,
												AX_INT32 distTravelled,
												AX_INT32 currentAcceleratiomType,
												AX_INT32 currentAccelerationTime,
												AX_INT32 max_velocity);
		void resetInterpolatorParameters();
    private:
		AX_INT32 distCovered;
		AX_INT32 prevDistEffect;
		AX_INT32 previousAcceleratiomType;
		AX_INT32 previousAccelarationTime;
		AX_BOOL reset;
};

#endif  //__AXINTERPOLATOR_HPP__
