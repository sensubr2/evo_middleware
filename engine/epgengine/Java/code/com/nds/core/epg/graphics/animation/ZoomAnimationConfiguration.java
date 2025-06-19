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
 *  File Name           :  ZoomAnimationConfiguration.java    					*
 *  Author              :                                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Configuration for Zoom animation.            	    *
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
 * The configuration class for Zoom animations.
 * 
 * <P>
 * The specified target dimension is used as the factor for zooming.
 * If the target dimension is lesser than the source dimension, then the animation is ZOOM OUT.
 * If the target dimension is greater than the source dimension, then the animation is ZOOM IN.
 * </P>
 */
public class ZoomAnimationConfiguration extends AnimationConfiguration 
{
	/**
	 * The fixed point with respect to which zoom
	 * will happen. In this case Top Left position will be considered as the origin.
	 */
	public static final int ANCHOR_POINT_TOP_LEFT = 1;

	/**
	 * The fixed point with respect to which zoom
	 * will happen. In this case Top Right position will be considered as the origin.
	 */
	public static final int ANCHOR_POINT_TOP_RIGHT = 2;

	/**
	 * The fixed point with respect to which zoom
	 * will happen. In this case Center position will be considered as the origin.
	 */
	public static final int ANCHOR_POINT_CENTER = 3;

	/**
	 * The fixed point with respect to which zoom
	 * will happen. In this case Bottom Left position will be considered as the origin.
	 */
	public static final int ANCHOR_POINT_BOTTOM_LEFT = 4;

	/**
	 * The fixed point with respect to which zoom
	 * will happen. In this case Bottom Right position will be considered as the origin.
	 */
	public static final int ANCHOR_POINT_BOTTOM_RIGHT = 5;
	
	/**
	 * The target width for zooming.
	 * The zoom level or factor depends on the specified target dimension. 
	 */
	public int targetWidth = 0;
	
	/**
	 * The target height for zooming.
	 * The zoom level or factor depends on the specified target dimension. 
	 */
	public int targetHeight = 0;

	/**
	 * The target height for zooming.
	 * The zoom level or factor depends on the specified target dimension. 
	 */
	public int anchorPoint = 0;
	public ZoomAnimationConfiguration()
	{
		//Default constructor
		this.animationType = AnimationConfiguration.ZOOM_ANIMATION; 
	}

}
