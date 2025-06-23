/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  com.nds.core.daVinci.MathTools object implementation
*  File Name           :  MathTools.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   Couls  $$Date:   11 Apr 2002 15:21:32  $
*
******************************************************************************/

package com.nds.core.daVinci;

/**
 * This class provides math based helper functionality from daVinci.
 */
public
class MathTools
{
	/**
	 * Get the scaling factor applied to trig values as used by daVinci.
	 * All return values from operations such as get-sine etc will have
	 * their results multiplied by this value to allow integer representation
	 * with a reasonable degree of accuracy.
	 *
	 * @return	scaling factor.
	 */
	public static native int getTrigMathScale();

	/**
	 * Get the (scaled) sine of an angle.
	 *
	 * @param	angle		Angle (specified in degrees).
	 * @return	a scaled sin(angle).
	 */
	public static native int getSine( int angle );

	/**
	 * Get the (scaled) cosine of an angle.
	 *
	 * @param	angle		Angle (specified in degrees).
	 * @return	a scaled cos(angle).
	 */
	public static native int getCosine( int angle );

	/**
	 * Get an integer approximation of the square root of a number.
	 * @param	number		Original number.
	 * @return	An approx. square root.
	 */
	public static native int getApproxSQRT( int number );
}
