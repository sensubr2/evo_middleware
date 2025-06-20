//[FEATURE_ANIMAGIK_V3_START]//
/* *****************************************************************************
 * Copyright © 2011: NDS Limited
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
 *  File Name           :  AnimationFactory.java
 *  Author              :
 *  Originated          :
 *
 *  Description         :  Factory to manage animations
 *
 ****************************************************************************** */

package com.nds.core.daVinci.animation;

/**
 * Defines a factory API that enables applications to obtain a instance of the
 * <code>Animator</code>.
 * 
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 */
public class AnimatorFactory {

	private AnimatorFactory() {

	}

	/**
	 * Creates a new instance of the Animator using the Animation object for
	 * managing the animations.
	 * 
	 * @param animation
	 *            animation object can be Basic/Parallel/Sequential/Delayed
	 *            animations.
	 * @return Animator instance of the animator for managing the animations
	 * @throws AnimationException
	 *             on invalid state (ANIMATION_STATUS_NOT_CONFIGURED)
	 */
	public static final Animator createAnimator(AbstractAnimation animation)
			throws AnimationException {
		return new AnimatorImpl(animation);
	}

}
//[FEATURE_ANIMAGIK_V3_END]//

