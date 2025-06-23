/* ******************************************************************************
 * Copyright © 2008: NDS Limited                                                *
 *                                                                              *
 * P R O P R I E T A R Y & C O N F I D E N T I A L                              *
 *                                                                              *
 * The copyright of this code and related documentation together with any other *
 * associated intellectual property rights are vested in NDS Limited and may not*
 * be used except in accordance with the terms of the licence that you have     *
 * entered into with NDS Limited. Use of this material without an express       *
 * licence from NDS Limited shall be an infringement of copyright and any other *
 * intellectual property rights that may be incorporated with this material.    *
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  AnimationEngine										*
 *  File Name           :  MoveAnimationConfiguration.java    					*
 *  Author              :                                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Configuration for Move animation.            	    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:           $$Date:   Sep 20 2008 15:30:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */

//TODO
package com.nds.core.epg.graphics.animation;

/**
 * The configuration class for Move animations.
 * 
 * <P>
 * The specified pixel coordinate is used to calculate the end point and the 
 * path for moving the source object(pixel area). The source will be moved 
 * from the specified start point to the end point with a smooth animation 
 * effect based on the specified duration.
 * The direction of the movement will be calculated by the engine based on the 
 * start and end points, and it could be support diagonal movement.
 * </P>
 */
public class MoveAnimationConfiguration extends AnimationConfiguration 
{
	/**
	 * The X coordinate of the point to which source should be moved.
	 */
	public int endX = 0;
	
	/**
	 * The Y coordinate of the point to which source should be moved.
	 */
	public int endY = 0;
	
	public MoveAnimationConfiguration()
	{
		//Default constructor
		this.animationType = AnimationConfiguration.MOVE_ANIMATION;;
	}
}
