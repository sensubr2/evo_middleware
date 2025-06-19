//[FEATURE_ANIMAGIK_V3_START]//
/* *****************************************************************************
 * Copyright © 2008: NDS Limited
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any other
 * associated intellectual property rights are vested in NDS Limited and may not
 * be used except in accordance with the terms of the licence that you have
 * entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *******************************************************************************
 *
 *  Project Name        :  VMEngine
 *  Task/Module Name    :  AnimationEngine
 *  File Name           :  AnimationConfiguration.java
 *  Author              :  Uvarajap
 *  Originated          :
 *
 *  Description         :  Base class representing animation configuration.
 *
 *
 ****************************************************************************** */

package com.nds.core.daVinci.animation;

import java.awt.Rectangle;

/**
 * The <CODE>AnimationConfiguration</CODE> class represents the basic
 * configuration parameters for an Animation.
 *
 * <P>
 * The configuration for a variety of animation will be different, and hence
 * specific configuration type should exist for different animations.
 * </P>
 *
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 *
 */
public class AnimationCfg extends AbsAnimationCfg {
	protected static final int FADE_EFFECT = 0x00000001; /* Bit 1 */
	protected static final int MOVE_EFFECT = 0x00000002; /* Bit 2 */
	protected static final int MULTIFRAME_EFFECT = 0x0000004; /* Bit 3 */
	protected static final int RECTANGLE_EFFECT = 0x00000008; /* Bit 4 */
	protected static final int WINDOW_EFFECT = 0x00000010; /* Bit 5 */
	protected static final int CLIP_EFFECT = 0x00000020; /* Bit 6 */

	/**
	 * In NO_LOOP_PLAY loop play, animation object animates once from src ->
	 * dest regardless of the loopCount.
	 */
	public static final int NO_LOOP_PLAY = 0;
	/**
	 * In LOOP_PLAY_FORWARD loop play, animation object animates from src ->
	 * dest, loopCount decides the no.of times animation has to happen.
	 */
	public static final int LOOP_PLAY_FORWARD = 1;
	/**
	 * In LOOP_PLAY_TO_AND_FRO loop play, animation object animates from src ->
	 * dest -> src in a given duration and loopCount decides the no.of times
	 * animation has to happen. Animation first frame will be shown when the
	 * animation is stopped, since the animation object reaches to start
	 * configuration at end of animation duration
	 */
	public static final int LOOP_PLAY_TO_AND_FRO = 2;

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
	 * When this option is selected, The animation effect would accelerate for
	 * the 1st half and would decelerate for the second half of the animation
	 * duration.
	 */
	public static final int PROGRESSION_TYPE_ACCELERATE_DECELERATE = 3;

	/**
	 * The <CODE>AnimationSource</CODE> class represents the basic source for
	 * Animation.
	 */
	private AbsAnimationSource source = null;

	private AbstractEffect[] effectsList;

	/**
	 * The X coordinate where the animation should be rendered.
	 *
	 * The animations are always rendered on the animation plane, which is
	 * composite with the OSD.
	 */
	private int outputStartX = 0;

	/**
	 * The Y coordinate where the animation should be rendered.
	 *
	 * The animations are always rendered on the animation plane, which is
	 * composite with the OSD.
	 */
	private int outputStartY = 0;

	/**
	 * The actual width of source image on animation plane.
	 *
	 * The animations are always rendered on the animation plane, which is
	 * composite with the OSD.
	 */
	private int outputStartWidth = 0;

	/**
	 * The actual height of source image on animation plane.
	 *
	 * The animations are always rendered on the animation plane, which is
	 * composite with the OSD.
	 */
	private int outputStartheight = 0;

	/**
	 * Duration of the animation in milliseconds.
	 *
	 * <P>
	 * The engine will calculate the number of frames based on the duration.
	 * Defaults to 0.
	 * </P>
	 */
	private int duration = 0;

	/**
	 * Indicates type of loop play.
	 * <P>
	 * Default value is set to NO_LOOP_PLAY.
	 * </P>
	 *
	 * @see #NO_LOOP_PLAY
	 * @see #LOOP_PLAY_FORWARD
	 * @see #LOOP_PLAY_TO_AND_FRO
	 */
	private int loopPlay = NO_LOOP_PLAY;

	/**
	 * Indicates whether to retain the last frame of the animation on the screen
	 * at the end of the animation (both explicit stop and normal end).
	 * <P>
	 * Defaults to true.
	 * </P>
	 */
	private boolean retainLastFrame = true;
	/**
	 * This field indicates the type of acceleration effect applied on
	 * animation.
	 * <P>
	 * Default value is set to PROGRESSION_TYPE_UNIFORM.
	 * </P>
	 *
	 * @see #PROGRESSION_TYPE_UNIFORM
	 * @see #PROGRESSION_TYPE_DECELERATION
	 * @see #PROGRESSION_TYPE_ACCELERATION
	 * @see #PROGRESSION_TYPE_ACCELERATE_DECELERATE
	 */
	private int progressionType = PROGRESSION_TYPE_UNIFORM;
	/**
	 * Indicates the no. of times animation to repeat
	 * <P>
	 * Default value is set to 0. Default value is considered as infinite loop
	 * counter on LOOP_PLAY_FORWARD or LOOP_PLAY_TO_AND_FRO. No effect on
	 * NO_LOOP_PLAY.
	 * </P>
	 */
	private int loopCount = 0;

	/**
	 * Indicates the destination where the animation object has to be rendered
	 * <P>
	 * Default value is set to 0.
	 * </P>
	 */
	private AbsAnimationDest destination = null;

	/**
	 * Constructor for configuring the animation properties.
	 *
	 * @param source
	 *            Basic source of the animation.
	 * @param effect
	 *            Array of animation effects.
	 * @param durationInMS
	 *            Duration of the animation in milliseconds.
	 * @param initialDisplay
	 *            Initial display bound for rendering
	 * @param loopPlayMode
	 *            Type of loop play.
	 * @param progressionType
	 *            Type of the progression
	 * @param loopCount
	 *            No of times animation have to repeat.
	 * @param retainLastFrame
	 *            Retain status of the last frame
	 * @param destinationWindow
	 *            Rendering area of the animation
	 *
	 * @throws AnimationCfgException
	 *
	 */

	public AnimationCfg(AbsAnimationSource source,
			AbstractEffect[] effect, int durationInMS,
			Rectangle initialDisplay, int loopPlayMode, int progressionType,
			int loopCount, boolean retainLastFrame,
			AbsAnimationDest destinationWindow)
			throws AnimationCfgException {

		final boolean isValid = true;

		//isValid = validateAnimEffect(effect);

		if (isValid == false) {
			throw new AnimationCfgException(
					AnimationCfgException.INVALID_EFFECT_COMBINATION);
		}

		if (!(loopPlayMode >= AnimationCfg.NO_LOOP_PLAY || loopPlayMode <= AnimationCfg.LOOP_PLAY_TO_AND_FRO)) {
			throw new AnimationCfgException(
					AnimationCfgException.ILLEGAL_ARGUMENT);
		}

		this.source = source;
		this.duration = durationInMS;
		this.outputStartX = initialDisplay.x;
		this.outputStartY = initialDisplay.y;
		this.outputStartWidth = initialDisplay.width;
		this.outputStartheight = initialDisplay.height;

		this.effectsList = effect;

		this.loopPlay = loopPlayMode;
		this.progressionType = progressionType;
		this.retainLastFrame = retainLastFrame;
		this.destination = destinationWindow;
		this.loopCount = loopCount;
	}

	/**
	 * Method to get the initial display bound where the animation has rendered
	 *
	 * @return initial display bounds
	 */

	public Rectangle getInitialDisplayBound() {
		return new Rectangle(outputStartX, outputStartY, outputStartWidth,
				outputStartheight);
	}

	/**
	 * Returns the duration of the animation in milliseconds.
	 *
	 * @return duration, in milliseconds
	 */

	public int getDuration() {
		return duration;
	}

	/**
	 * Method to get the type of loop play mode.
	 *
	 * @return Values can be
	 *         <UL>
	 *         <li>NO_LOOP_PLAY</li>
	 *         <li>LOOP_PLAY_FORWARD</li>
	 *         <li>LOOP_PLAY_TO_AND_FRO</li>
	 *         </UL>
	 */

	public int getLoopPlayMode() {
		return loopPlay;
	}

	/**
	 * Method to get the type of acceleration effect applied on animation.
	 *
	 * @return Values can be
	 *         <UL>
	 *         <li>PROGRESSION_TYPE_UNIFORM</li>
	 *         <li>PROGRESSION_TYPE_DECELERATION</li>
	 *         <li>PROGRESSION_TYPE_ACCELERATION</li>
	 *         <li>PROGRESSION_TYPE_ACCELERATE_DECELERATE</li>
	 *         </UL>
	 */

	public int getProgressionType() {
		return progressionType;
	}

	/**
	 * Returns the number of times the animation has to repeat for
	 * LOOP_PLAY_FORWARD or LOOP_PLAY_TO_AND_FRO.
	 *
	 * @return No of times animation have to repeat.
	 */
	public int getLoopCount() {
		return this.loopCount;
	}

	/**
	 * Method to get whether the last frame of the animation on the screen is
	 * retained at the end of the animation (both explicit stop and normal end).
	 *
	 * @return retain last frame status
	 */

	public boolean getRetainLastFrameFlag() {
		return this.retainLastFrame;
	}

	/**
	 * Method to get the basic animation source for the animation
	 *
	 * @return basic source of the animation
	 */
	public AbsAnimationSource getAnimationSource() {
		return this.source;
	}

	/**
	 * Returns the array of animation effects that are associated with this
	 * configuration.
	 *
	 * @return an array containing all of the effects associated to this
	 *         animation configuration.
	 */
	public AbstractEffect[] getAnimationEffect() {
		return effectsList;

	}

	/**
	 * Method to get the destination window where the animation is rendered.
	 *
	 * @return AbsAnimationDest destination window
	 */
	public AbsAnimationDest getDestinationWindow() {
		return this.destination;
	}

	private boolean validateAnimEffect(AbstractEffect effect[]) {
		final int size = effect.length;
		boolean isConflit = true, isValid = false;

		isConflit = validateForConflict(effect);

		if (isConflit == false) {
			for (int loop = 0; loop < size; loop++) {
				isValid = effect[loop].validate();
				if (isValid != true) {
					break;
				}
			}
			return isValid;
		} else {
			return false;
		}
	}

	private boolean validateForConflict(AbstractEffect effect[]) {
		// TODO use a 6 dimensional array to check the conflict instead of if
		// condition

		// int size = effect.length;
		//
		// if (size > 1) {
		// int loop = 0, internalLoop = 0;
		//
		// for (loop = 0; loop < size; loop++) {
		// /* Clip effect */
		// if (effect[loop].getType() == AnimationConfiguration.CLIP_EFFECT) {
		// for (internalLoop = 0; internalLoop < size; internalLoop++) {
		// if (internalLoop == loop) {
		// continue;
		// }
		// switch (effect[internalLoop].getType()) {
		// case AnimationConfiguration.CLIP_EFFECT:
		// return true;
		//
		// default:
		// break;
		//
		// }
		//
		// if (effect[internalLoop].getType() ==
		// AnimationConfiguration.CLIP_EFFECT) {
		// return true;
		// }
		// }
		// } else if (effect[loop].getType() ==
		// AnimationConfiguration.FADE_EFFECT) {
		// for (internalLoop = 0; internalLoop < size; internalLoop++) {
		// if (internalLoop == loop) {
		// continue;
		// }
		//
		// if (effect[internalLoop].getType() ==
		// AnimationConfiguration.FADE_EFFECT) {
		// return true;
		// } else if (effect[internalLoop].getType() ==
		// AnimationConfiguration.RECTANGLE_EFFECT) {
		// return true;
		// }
		// }
		// } else if (effect[loop].getType() ==
		// AnimationConfiguration.MULTIFRAME_EFFECT) {
		// for (internalLoop = 0; internalLoop < size; internalLoop++) {
		// if (internalLoop == loop) {
		// continue;
		// }
		//
		// if (effect[internalLoop].getType() ==
		// AnimationConfiguration.MULTIFRAME_EFFECT) {
		// return true;
		// } else if (effect[internalLoop].getType() ==
		// AnimationConfiguration.RECTANGLE_EFFECT) {
		// return true;
		// }
		// }
		// } else if (effect[loop].getType() ==
		// AnimationConfiguration.MOVE_EFFECT) {
		// for (internalLoop = 0; internalLoop < size; internalLoop++) {
		// if (internalLoop == loop) {
		// continue;
		// }
		//
		// if (effect[internalLoop].getType() ==
		// AnimationConfiguration.MOVE_EFFECT) {
		// return true;
		// } else if (effect[internalLoop].getType() ==
		// AnimationConfiguration.WINDOW_EFFECT) {
		// return true;
		// } else if (effect[internalLoop].getType() ==
		// AnimationConfiguration.RECTANGLE_EFFECT) {
		// return true;
		// }
		// }
		// }
		// }
		//
		// for (loop = 0; loop < size; loop++) {
		// if (effect[loop] instanceof RectangleEffect) {
		// for (intLoopCnt = 0; intLoopCnt < size; intLoopCnt++) {
		// if (effect[intLoopCnt] instanceof WindowEffect) {
		// return true;
		// } else if (effect[intLoopCnt] instanceof MoveEffect) {
		// return true;
		// } else if (effect[intLoopCnt] instanceof RectangleEffect) {
		// return true;
		// } else if (effect[intLoopCnt] instanceof MultiFrameEffect) {
		// return true;
		// }
		// }
		// } else if (effect[loop] instanceof WindowEffect) {
		// for (intLoopCnt = 0; intLoopCnt < size; intLoopCnt++) {
		// if (effect[intLoopCnt] instanceof WindowEffect) {
		// return true;
		// } else if (effect[intLoopCnt] instanceof MoveEffect) {
		// return true;
		// } else if (effect[intLoopCnt] instanceof RectangleEffect) {
		// return true;
		// }
		// }
		// } else if (effect[loop] instanceof MoveEffect) {
		// for (intLoopCnt = 0; intLoopCnt < size; intLoopCnt++) {
		// if (effect[intLoopCnt] instanceof WindowEffect) {
		// return true;
		// } else if (effect[intLoopCnt] instanceof MoveEffect) {
		// return true;
		// } else if (effect[intLoopCnt] instanceof RectangleEffect) {
		// return true;
		// }
		// }
		// }
		// }
		// }
		return false;
	}

	public int getType() {
		return CONFIG_2D;
	}

}
//[FEATURE_ANIMAGIK_V3_END]//

