//[FEATURE_ANIMAGIK_V3_START]//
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
 *  File Name           :  AnimationStatusListener.java      					*
 *  Author              :                                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to receive animation status notifications.	*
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
package com.nds.core.daVinci.animation;

/**
 * Listener interface for handling changes in the status of an animation.
 *
 */
public interface AnimationStatusListener {

	/**
	 * The animation has not been configured.
	 */
	public static final short ANIMATION_STATUS_NOT_CONFIGURED = 0x0000;

	/**
	 * The animation has been configured.
	 */
	public static final short ANIMATION_STATUS_CONFIGURED = 0x0001;

	/**
	 * The animation has been configured and can be used to display the initial frame.
	 */
	public static final short ANIMATION_STATUS_ACTIVATED = 0x0002;

	/**
	 * The animation has been started.
	 */
	public static final short ANIMATION_STATUS_STARTED = 0x0004;

	/**
	 * The animation has been stopped (explicit stop or reached end of
	 * animation).
	 */
	public static final short ANIMATION_STATUS_STOPPED = 0x0008;

	/**
	 * The animation has been paused (explicit).
	 */
	public static final short ANIMATION_STATUS_PAUSED = 0x0010;

	/**
	 * The animation has been destroyed.
	 */
	public static final short ANIMATION_STATUS_DESTROYED = 0x0020;
	/**
	 * The animation has been moved completely out of boundary area specified by
	 * Application.
	 */
	public static final short ANIMATION_OUT_OF_BOUND = 0x0040;

	/**
	 * Invoked to notify a change in animation status.
	 * <p>
	 * The animation engine notifies only the following states -
	 * <UL>
	 * <LI>{@link AnimationStatusListener#ANIMATION_STATUS_STARTED}</LI>
	 * <LI>{@link AnimationStatusListener#ANIMATION_STATUS_STOPPED}</LI>
	 * <LI>{@link AnimationStatusListener#ANIMATION_STATUS_PAUSED}</LI>
	 * </UL>
	 * </p>
	 *
	 * @param animObj
	 *            The animation instance whose status has changed
	 * @param status
	 *            The status of animation
	 */
	public void animationStatusChanged(AbstractAnimation animObj, int status);
}

//[FEATURE_ANIMAGIK_V3_END]//

