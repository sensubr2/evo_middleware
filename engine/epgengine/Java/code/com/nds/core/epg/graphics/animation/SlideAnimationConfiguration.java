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
 *  File Name           :  SlideAnimationConfiguration.java    					*
 *  Author              :                                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Configuration for Slide animation.            	    *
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

import java.awt.Rectangle;

/**
 * The configuration class for Slide animations.
 * 
 * <P>
 * The slide animation works within a defined bounds called viewport.  
 * Based on the configuration the sliding animation could be an entry 
 * of the source pixels into the viewport (slide-in), or it could be an exit from the viewport (slide-out).
 * 
 * </P>
 */
public class SlideAnimationConfiguration extends AnimationConfiguration 
{
	/**
	 * The viewport to be used for slide animation.
	 * 
	 * It is the area where the animated sliding object (pixel area) entry and exit will be done.
	 * The dimension of the viewport will normally be the same as the source dimension.
	 * But it could be smaller or larger than the source dimension.
	 * If the viewport is smaller, it animation engine will crop the source to fit within the bounds.  
	 * In case if the viewport is larger, the source will be slided in or out till its top or bottom vertex hits the bounds respectively.   
	 */
	public Rectangle viewport = null;
	
	/**
	 * The slide action to be taken.
	 * The action could be slide-in or slide-out.  
	 * The following constants could be used for configuration - 
	 * <UL>
	 * 	<LI>{@link SlideAnimationConfiguration#SLIDE_IN_ACTION}</LI>
	 *  <LI>{@link SlideAnimationConfiguration#SLIDE_OUT_ACTION}</LI>
	 * </UL>
	 */
	public int slideAction = 0;
	
	/**
	 * The slide direction.
	 * The direction could be horizontal (left, right) and vertical (up, down).
	 * The following constants could be used for configuration -  
	 * <UL>
	 * 	<LI>{@link SlideAnimationConfiguration#SLIDE_DIRECTION_UP}</LI>
	 *  <LI>{@link SlideAnimationConfiguration#SLIDE_DIRECTION_DOWN}</LI>
	 * 	<LI>{@link SlideAnimationConfiguration#SLIDE_DIRECTION_LEFT}</LI>
	 *  <LI>{@link SlideAnimationConfiguration#SLIDE_DIRECTION_RIGHT}</LI>
	 * </UL>
	 */
	public int slideDirection = 0;
	
	/**
	 * Represents Slide-in action.
	 */
	public static final int SLIDE_IN_ACTION  = 0;
	
	/**
	 * Represents Slide-out action.
	 */
	public static final int SLIDE_OUT_ACTION = 1;
	
	/**
	 * Represents slide up direction.
	 */
	public static final int SLIDE_DIRECTION_UP = 2;
	
	/**
	 * Represents slide down direction.
	 */
	public static final int SLIDE_DIRECTION_DOWN = 3;
	
	/**
	 * Represents slide left direction.
	 */
	public static final int SLIDE_DIRECTION_LEFT = 4;	
	
	/**
	 * Represents slide right direction.
	 */
	public static final int SLIDE_DIRECTION_RIGHT = 5;
	
	public SlideAnimationConfiguration()
	{
		//Default constructor
		this.animationType = AnimationConfiguration.SLIDE_ANIMATION; 
	}


}
