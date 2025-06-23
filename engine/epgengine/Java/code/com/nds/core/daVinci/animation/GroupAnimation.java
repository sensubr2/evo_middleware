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
 *  File Name           :  GroupAnimation.java
 *  Author              :
 *  Originated          :
 *
 *  Description         :  Abstract for group animations
 *
 ****************************************************************************** */

package com.nds.core.daVinci.animation;

/**
 * <P>
 * The class represents base functionalities of all types of group animations
 * such as parallel/sequential.
 * </P>
 * 
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 * 
 * @see com.nds.core.daVinci.animation.ParallelAnimation
 * @see com.nds.core.daVinci.animation.SequentialAnimation
 */

public abstract class GroupAnimation extends AbstractAnimation {
	
	/**
	 * Adds animation to this container group. The animation can be
	 * sub-groups/animations. It appends the animation at the end of this group.
	 * 
	 * @param animation
	 *            Adds the animation to this group.
	 * @throws AnimationException
	 *             on invalid states.
	 */
	public abstract void add(AbstractAnimation animation) throws AnimationException;

	/**
	 * Adds animation to this container group wrt z-index. The animation can be
	 * sub-groups/animations. It appends the animation at the end of this group.
	 * 
	 * @param animation
	 *            Adds the animation to this group.
	 * @param zIndex
	 *            Z-Index where the animation has to be added.
	 * @throws AnimationException
	 *             on invalid states.
	 */
	public abstract void add(AbstractAnimation animation, int zIndex)
			throws AnimationException;

	/**
	 * Removes the animations from this container group. The animation can be
	 * sub-groups/animations.
	 * 
	 * @param animation
	 *            Removes the animation from this group.
	 * @throws AnimationException
	 *             on invalid states.
	 */
	public abstract void remove(AbstractAnimation animation)
			throws AnimationException;

//	/**
//	 * Returns the array of animation object that are associated with this
//	 * group.
//	 * 
//	 * @return an array containing all of the animations in this group.
//	 */
//	public abstract AbstractAnimation[] getAnimations();
//
//	/**
//	 * Returns the number of animations managed by this group.
//	 * 
//	 * @return Number of the animations
//	 */
//	public abstract int count();
}
//[FEATURE_ANIMAGIK_V3_END]//

