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
 *  File Name           :  AbstractAnimation.java
 *  Author              :  Uvaraja P
 *  Originated          :
 *
 *  Description         :  Base class for all type of Animations.
 *
 ****************************************************************************** */

package com.nds.core.daVinci.animation;

import java.awt.Rectangle;

/**
 * This class represents the base functionalities for all types of animations.
 * Animations can be created only by the sub classes of this
 * AbstractAnimation.</p>
 *
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 *
 * @see com.nds.core.daVinci.animation.BasicAnimation
 * @see com.nds.core.daVinci.animation.ParallelAnimation
 * @see com.nds.core.daVinci.animation.SequentialAnimation
 * @see com.nds.core.daVinci.animation.DelayedAnimation
 *
 */
public abstract class AbstractAnimation {
	// constants
	protected static final int ANIMATION_TYPE_BASIC = 0;
	protected static final int ANIMATION_TYPE_PARALLEL = 1;
	protected static final int ANIMATION_TYPE_SEQUENTIAL = 2;
	protected static final int ANIMATION_TYPE_OFFSET = 3;
	protected static final int INVALID_TAG = 0xFFFFFFFE;

	private static AnimationStatusEventHandler animationStatusHandler = new AnimationStatusEventHandler();
	protected static int statusEvent = 0;

	// instance variables
	protected AnimationStatusListener perObjListener = null;
	protected int evMsk = 0;
	protected int animType = 0;
	protected int animationTag = 0; // native reference of this object
	protected int currentStatus = 0;
	protected int nativeUserData = 0;

	// native interfaces
	private static native int natSetAnimationStatusLisenter(
			AnimationStatusEventHandler animationStatusHandler);

	private native int natSetZIndex(int index);

	private native int natGetZIndex();

	private native int natSetAnimationBoundary(Rectangle boundaryRect);

	private native int natSendToBack();

	private native int natSetClipArea(Rectangle clipArea);

	private native int natGetClipArea(Rectangle  clipArea);

	private native int natBringToFront();
	private native int natGetStatus();

	// Default constructor
	protected AbstractAnimation() {
		this.animationTag = INVALID_TAG;
		this.currentStatus = AnimationStatusListener.ANIMATION_STATUS_NOT_CONFIGURED;
	}

	// private interfaces
	/**
	 * Animation Event Handler class, where the java callback register to
	 * native.
	 */
	private static class AnimationStatusEventHandler {
		private AnimationStatusListener animationStatusListener = null;
		private boolean isListenerOverridden = false;

		/**
		 * Call back method for the native layer
		 *
		 * @param url
		 */
		public void animationStatusEvent(AbstractAnimation animObj, int event) {
			final AnimationStatusListener perObjListner = animObj.perObjListener;
			final int animationEvent = animObj.evMsk;
			if ((animationStatusListener != null)
					&& ((statusEvent & event) != 0)
					&& (event != AnimationStatusListener.ANIMATION_OUT_OF_BOUND)) {
				animationStatusListener.animationStatusChanged(animObj, event);
			}
			if ((perObjListner != null) && ((animationEvent & event) != 0)) {
				perObjListner.animationStatusChanged(animObj, event);
			}
		}

		public boolean setAnimationStatusListener(
				AnimationStatusListener listnerObj) {
			if (animationStatusListener != null) {
				isListenerOverridden = true;
			}
			animationStatusListener = listnerObj;
			return isListenerOverridden;
		}

		/*
		 * If listener class doesn't have a constructor, default constructor of
		 * class "def name init()" is considered as the 1st method. Hence,
		 * explicitly a default constructor is provided as the last method
		 */
		AnimationStatusEventHandler() {
			/* Default Constructor */
		}
	}

	// public interfaces

	/**
	 * Registers listener that handles animation status change events. Removes
	 * the previously installed listener when installed with null object
	 *
	 * @param listnerObj
	 *            Status listener to register
	 * @param aniStatusMask
	 *            Specifies the interested events to listen.
	 *
	 * @see com.nds.core.daVinci.animation.AnimationStatusListener
	 */
	public void setCallback(AnimationStatusListener listnerObj,
			int aniStatusMask) {
		this.perObjListener = listnerObj;
		this.evMsk = aniStatusMask;
		natSetAnimationStatusLisenter(animationStatusHandler);
	}

	/**
	 * Internal API which would be called from Animation.java
	 *
	 * @param listnerObj
	 *            Status listener to register
	 * @param aniStatusMask
	 *            Specifies the interested events to listen
	 * @param boundaryRect
	 *            Needs to be specified, if listener registered for
	 *            ANIMATION_OUT_OF_BOUND
	 */
	protected void setOOBListenerCallback(AnimationStatusListener listnerObj,
			int aniStatusMask, Rectangle boundary) {
		boolean status = true;
		if ((aniStatusMask & AnimationStatusListener.ANIMATION_OUT_OF_BOUND) == AnimationStatusListener.ANIMATION_OUT_OF_BOUND) {
			status = isValidArea(boundary);
		}
		if (status == true) {
			natSetAnimationBoundary(boundary);
		}
		this.perObjListener = listnerObj;
		this.evMsk = aniStatusMask;
		natSetAnimationStatusLisenter(animationStatusHandler);
	}

	/**
	 * Checks whether the specified rectangle is valid or not
	 */
	private boolean isValidArea(Rectangle rect) {
		boolean status = true;

		if ((rect == null) || (rect.width == 0) || (rect.height == 0))
			status = false;
		return status;
	}

	/**
	 * Returns the current status of the animation state.
	 *
	 * @return The status could be
	 *         <UL>
	 *         <li>ANIMATION_STATUS_NOT_CONFIGURED</li>
	 *         <li>ANIMATION_STATUS_CONFIGURED</li>
	 *         <li>ANIMATION_STATUS_STARTED</li>
	 *         <li>ANIMATION_STATUS_STOPPED</li>
	 *         <li>ANIMATION_STATUS_PAUSED</li>
	 *         <li>ANIMATION_STATUS_DESTROYED</li>
	 *         </UL>
	 */
	public int getStatus() {
		return natGetStatus();
	}

	/**
	 * Sets the Z-index of an animation and application can determine the stack
	 * level of the animation.
	 *
	 * Using z-index application can re-arrange the z-order of the animations.
	 *
	 * If the animation is of composite type, then all its descendants will be
	 * moved wrt parent z order. If the animation are of same z-index then it
	 * will follow how the animations are added. Higher Z-Index value means
	 * animation will be on the top. It can also be in Negative, if negative it
	 * will be on the bottom.
	 *
	 * @param index
	 *            The Z-index for the animation object.
	 *
	 * @throws AnimationException
	 *             on invalid state (ANIMATION_STATUS_DESTROYED).
	 */
	public void setZindex(int index) throws AnimationException {
		final int status = natSetZIndex(index);
		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}

	/**
	 * Returns the stack level of the animation wrt parent animation
	 *
	 * @return Zindex stack level of the animation.
	 *
	 * @throws AnimationException
	 *             on invalid state (ANIMATION_STATUS_DESTROYED).
	 */
	public int getZindex() throws AnimationException {
		return natGetZIndex();
	}

	/**
	 * Send the animation towards the back in rendering order w.r.t all other
	 * animations.
	 *
	 * If the animation is of composite type, then all its descendants will be
	 * moved towards the back in rendering order.
	 *
	 * @throws AnimationException
	 *             on invalid state (ANIMATION_STATUS_DESTROYED).
	 */
	public void sendToBack() throws AnimationException {
		final int status = natSendToBack();
		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}

	/**
	 * Brings the animation towards the Front in rendering order w.r.t all other
	 * animations.
	 *
	 * If the animation is of composite type, then all its descendants will be
	 * moved Front in rendering order.
	 *
	 * @throws AnimationException
	 *             on invalid state (ANIMATION_STATUS_DESTROYED).
	 */
	public void bringToFront() throws AnimationException {
		final int status = natBringToFront();
		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}

	/**
	 * Sets the clip area.
	 *
	 * When a composite animation has a clip area, its descendants will obey the
	 * clip. If the parent animation clip is not intersecting the descendant
	 * animation clip then it will not be rendered.
	 *
	 * @param clipArea
	 *            Clip area for the animations.
	 *
	 * @throws AnimationException
	 *             on invalid state (ANIMATION_STATUS_DESTROYED).
	 */
	public void setClipArea(Rectangle clipArea) throws AnimationException {
		final int status = natSetClipArea(clipArea);
		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}

	/**
	 * Returns clip bounds for the animation.
	 *
	 * @return Clip area for the animations
	 *
	 */
	public Rectangle getClipArea() {
		final Rectangle clip = new Rectangle();

		natGetClipArea(clip);

		return clip;
	}
}
//[FEATURE_ANIMAGIK_V3_END]//

