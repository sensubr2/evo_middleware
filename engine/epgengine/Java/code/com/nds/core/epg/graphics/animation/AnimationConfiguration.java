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
 *  File Name           :  AnimationConfiguration.java      					*
 *  Author              :                                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Base class representing animation configuration.	    *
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
 * The <CODE>AnimationConfiguration</CODE> class represents the basic configuration 
 * parameters for an Animation.  
 * 
 * <P>
 * The configuration for a variety of animation will be different, and hence 
 * specific configuration type should exist for different animations. 
 * </P>
 * <P>
 * The parameters are provided as public field members without any set/get methods for efficiency.
 * </P>
 */
public abstract class AnimationConfiguration
{
	
	public static final int FADE_ANIMATION 		 = 0x00000001; 	/* Bit 1 */
	public static final int ZOOM_ANIMATION 		 = 0x00000002; 	/* Bit 2 */	
	public static final int MOVE_ANIMATION 		 = 0x00000004; 	/* Bit 3 */
	public static final int SLIDE_ANIMATION 	 = 0x00000008; 	/* Bit 4 */
	public static final int MULTIFRAME_ANIMATION = 0x00000010; 	/* Bit 5 */
	public static final int RECTANGLE_ANIMATION  = 0x00000020; 	/* Bit 6 */
	public static final int WINDOW_ANIMATION     = 0x00000040; 	/* Bit 7 */
	public static final int CLIP_ANIMATION     = 0x00000080; 	/* Bit 8 */
	public static final int MIXED_ANIMATION 	 = 0x40000000; 	/* Bit 31 */

	/**
	* In NO_LOOP_PLAY loop play, animation object animates once from src -> dest
	*  regardless of the loopCount.
	*/
	public static final int NO_LOOP_PLAY = 0;
	/**
	* In LOOP_PLAY_FORWARD loop play, animation object animates from src -> dest,
	*  loopCount decides the no.of times animation has to happen.
	*/
	public static final int LOOP_PLAY_FORWARD    = 1;
	/**
	* In LOOP_PLAY_TO_AND_FRO loop play, animation object animates from src -> dest -> src in a given duration
	* and  loopCount decides the no.of times animation has to happen.
	* Animation first frame will be shown when the animation is stopped, since the animation object reaches to start configuration at end of animation duration
	*/
	public static final int LOOP_PLAY_TO_AND_FRO    = 2;

	/**
	 * This animation effect progresses with uniform speed along with time.
	 */
	public static final int PROGRESSION_TYPE_UNIFORM = 0;
	/**
	 * This animation effect progressively decreases the speed with time.
	 */
	public static final int PROGRESSION_TYPE_DECELERATION = 1;
	/**
	 * This animation effect progressively increases the speed with time.
	 */
	public static final int PROGRESSION_TYPE_ACCELERATION = 2;
	/**
	 * When this option is selected, The animation effect would accelerate
	 * for the 1st half and would decelerate for the second half of the animation duration.
	 */
	public static final int PROGRESSION_TYPE_ACCELERATE_DECELERATE = 3;

	/**
	 *  The <CODE>AnimationSource</CODE> class represents the basic source for Animation.  .
	 */
	public AnimationSource source = null;
	
	protected int animationType = 0;
	
	/**
	 * The X coordinate where the animation should be rendered.
	 * 
	 * The animations are always rendered on the animation plane, 
	 * which is composited with the OSD.
	 */
	public int startX = 0;
	
	/**
	 * The Y coordinate where the animation should be rendered.
	 * 
	 * The animations are always rendered on the animation plane, 
	 * which is composited with the OSD.
	 */
	public int startY = 0;


	/**
	 * The actual width of src image on animation plane.
	 * 
	 * The animations are always rendered on the animation plane, 
	 * which is composited with the OSD.
	 */
	public int width = 0;
	
	/**
	 * The actual height of src image on animation plane.
	 * 
	 * The animations are always rendered on the animation plane, 
	 * which is composited with the OSD.
	 */
	public int height = 0;
	

	/**
	 * Duration of the animation in milliseconds.
	 * 
	 * <P>
	 * The engine will calculate the number of frames based on the duration.
	 * Defaults to 0.
	 * </P>
	 */
	public int duration = 0;

	/**
	 * Duration in milliseconds to delay the start of an animation
	 * 
	 * <P>
	 * The engine will calculate the number of frames based on the duration
	 * and delay the animation start for those many frames.
	 * Defaults to 0.
	 * </P>
	 */

	public int startDelay = 0;

	/**
	 * Indicates type of loop play.
	 * <P>
	 * Default value is set to NO_LOOP_PLAY.
	 * </P>
	 * @see #NO_LOOP_PLAY 
	 * @see #LOOP_PLAY_FORWARD
	 * @see #LOOP_PLAY_TO_AND_FRO
	 */
	public int loopPlay = NO_LOOP_PLAY;
	
	/**
	 * Indicates whether to retain the last frame of the animation on the screen 
	 * at the end of the animation (both explicit stop and normal end).
	 * <P>
	 * Defaults to true.
	 * </P>
	 */
	public boolean retainLastFrame = true;
	/**
	 * This  field indicates the type of acceleration effect applied on animation.
	 * <P>
	 * Default value is set to PROGRESSION_TYPE_UNIFORM.
	 * </P>
	 * @see #PROGRESSION_TYPE_UNIFORM
	 * @see #PROGRESSION_TYPE_DECELERATION
	 * @see #PROGRESSION_TYPE_ACCELERATION
	 * @see #PROGRESSION_TYPE_ACCELERATE_DECELERATE
	 */
	public int progressionType = PROGRESSION_TYPE_UNIFORM;
	/**
	* Indicates the no. of times animation to repeat
	* <P>
	* Default value is set to 0. 
	* Default value is considered as infinite loop counter on LOOP_PLAY_FORWARD or LOOP_PLAY_TO_AND_FRO.
	* No effect on NO_LOOP_PLAY.	
	* </P>	
	*/
	public int loopCount = 0;

}
