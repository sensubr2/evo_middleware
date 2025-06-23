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
 *  File Name           :  Animation.java      					                *
 *  Author              :                                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Animation class for configuring and controlling     	*
 *                      :  animation instances.                                	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:           $$Date:   Sep 20 2008 15:30:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.graphics.animation;

import com.nds.core.daVinci.Canvas;
import java.awt.Rectangle;

/**
 * The class represents an animation. The animation can be controlled and
 * configured using <CODE>Animation</CODE> class.<BR>
 * 
 * The animation behavior will be based on the configuration parameters. The
 * application can use the AnimationConfiguration class's specific variants for
 * setting up an animation.
 * <P>
 * The following basic steps needs to be followed for starting an animation -
 * <UL>
 * <LI>Render the base frame on to a canvas (Visible, Offscreen or Dynamic)</LI>
 * <LI>Create an AnimationConfiguration object (E.g., instance of
 * FadeAnimationConfiguration)</LI>
 * <LI>Create an AnimationSource object by passing the source canvas and source
 * area</LI>
 * <LI>Associate AnimationSource object with the configuration object</LI>
 * <LI>Set the configuration parameters for the specific animation type</LI>
 * <LI>Create an Animation object and associate the configuration object</LI>
 * <LI>Start the animation by calling the start() method of animation object</LI>
 * </UL>
 * </P>
 * <P>
 * Additionally, if the application is interested in receiving animation status
 * events, it can implement AnimationStatusListener and install it with
 * Animation engine.
 * </P>
 * 
 * <H3>Animation Plane:</H3>
 * <p>
 * The animations will be rendered in a separate plane, which will be composited
 * with the OSD. The animation plane will be of the same dimension as the OSD
 * resolution supported by the STB platform. The animation plane will be always
 * on top of OSD, though controlling APIs will be provided in future versions
 * allowing for z-ordering between OSD and Animation plane.
 * </p>
 * 
 * <H3>Example Code:</H3>
 * 
 * <PRE>
 * import java.awt.*;
 * import com.nds.core.epg.graphics.animation.*;
 * 
 * public class MyAnimApp implements AnimationStatusListener {
 * 	private Canvas imageBuffer = null;
 * 
 * 	public MyAnimApp() {
 * 		// Creating an offscreen canvas for drawing animation source
 * 		imageBuffer = new Canvas(&quot;OFFSCREEN_CANVAS&quot;, 100, 100, 100, 100);
 * 		// Drawing a solid color filled rectangle
 * 		imageBuffer.setBrushColor(Color.RED);
 * 		imageBuffer.fillRect(0, 0, 100, 100);
 * 	}
 * 
 * 	public void showFadeInAnimation() {
 * 		// Animation instance
 * 		Animation animObj = new Animation();
 * 
 * 		// Creating a configuration object and configuring the animation type
 * 		// (Fade-in)
 * 		FadeAnimationConfiguration animConf = new FadeAnimationConfiguration();
 * 		// Associating the imageBuffer canvas as the source for animation
 * 		animConf.source = new AnimationSource(imageBuffer, new Rectangle(0, 0,
 * 				100, 100));
 * 		animConf.duration = 3000; // 3 seconds timeline
 * 		animConf.startX = 200; // Position of animation
 * 		animConf.startY = 100;
 * 		animConf.retainLastFrame = true; // Show the last frame after completion
 * 		animConf.startAlpha = 0; // Start as fully transparent
 * 		animConf.endAlpha = 255; // Finish as fully opaque
 * 
 * 		// Configuring the animation
 * 		animObj.configure(animConf);
 * 
 * 		// Install the animation status listener
 * 		Animation.installAnimationStatusListener(this);
 * 
 * 		// Play the animation
 * 		animObj.start();
 * 	}
 * 
 * 	public void animationStatusChanged(Animation animObj, short status) {
 * 		switch (status) {
 * 		case AnimationStatusListener.ANIMATION_STATUS_STARTED:
 * 
 * 			break;
 * 		case AnimationStatusListener.ANIMATION_STATUS_STOPPED:
 * 
 * 			// Destroy the animation, to free resources
 * 			// animObj.destroy();
 * 			break;
 * 		default:
 * 			break;
 * 		}
 * 	}
 * }
 * 
 * </PRE>
 * 
 */
public class Animation {
	private AnimationConfiguration animConfig = null;
	private AnimationStatusListener perObjListener = null;
	private int evMsk = 0;
	private int animationTag = 0;
	private int currentStatus = 0;

	private static AnimationStatusEventHandler animationStatusHandler = new AnimationStatusEventHandler();

	private static int statusEvent = 0;

	private static int INVALID_TAG = 0xFFFFFFFE;

	private native int natCreateAnimation(Animation animation);

	private native int natReConfigureAnimation(Animation animation,
			boolean startFromCurrentFrame);

	private native int natStartAnimation(int animationTag);

	private native int natStopAnimation(int animationTag);

	private native int natPauseAnimation(int animationTag);

	private native int natResumeAnimation(int animationTag);

	private native int natDestroyAnimation(int animationTag,
			Canvas lastFrameCache);

	private static native int natDestroyAllAnimation();

	private static native int natSetAnimationStatusLisenter(
			AnimationStatusEventHandler animationStatusHandler);

	private native int natSetAnimationZIndex(Animation animation, int index);

	private native int natGetAnimationZIndex(Animation animation);

	private static native int natSetAnimationStatus(int aniStatusMask);

	private static native int natSetAnimationBoundary(int animationTag,
			Rectangle boundaryRect);

	private native int natGetAnimationCurrentBounds(int animationTag,
			Rectangle rect);

	private native int natSendToBack(Animation animation);

	private native int natBringToFront(Animation animation);

	private native int natHideAnimation(int animationTag);

	private native int natShowAnimation(int animationTag);

	public Animation() {
		// Default constructor
		this.animationTag = INVALID_TAG;
		this.currentStatus = AnimationStatusListener.ANIMATION_STATUS_NOT_CONFIGURED;
	}

	/**
	 *
	 */
	private static class AnimationStatusEventHandler {
		private AnimationStatusListener animationStatusListener = null;
		private boolean isListenerOverridden = false;

		/**
		 * Call back method for the native layer
		 * 
		 * @param url
		 */
		public void animationStatusEvent(final Animation animObj, final int event) {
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
				final AnimationStatusListener listnerObj) {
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

	/**
	 * Installs the listener that handles animation status change events.
	 * Removes the previously installed lisenter when installed with null object
	 * 
	 * @param listnerObj
	 *            Status listener to register
	 * @param aniStatusMask
	 * @return true if this listener replaces a previously installed listener.
	 */
	public static boolean installAnimationStatusListener(
			final AnimationStatusListener listnerObj, final int aniStatusMask) {
		/* to install a new listener */
		if (listnerObj == null) {
			statusEvent = 0;
			return (animationStatusHandler.setAnimationStatusListener(null));
		}
		statusEvent = aniStatusMask
				& ~(AnimationStatusListener.ANIMATION_OUT_OF_BOUND);
		natSetAnimationStatus(aniStatusMask);
		natSetAnimationStatusLisenter(animationStatusHandler);
		return (animationStatusHandler.setAnimationStatusListener(listnerObj));
	}

	/**
	 * Registers listener that handles animation status change events. Removes
	 * the previously installed lisenter when installed with null object
	 * 
	 * @param listnerObj
	 *            Status listener to register
	 * @param aniStatusMask
	 *            Specifies the interested events to listen
	 * @param boundaryRect
	 *            Needs to be specified, if listener registered for
	 *            ANIMATION_OUT_OF_BOUND
	 */
	public void registerAnimationStatusListener(
			final AnimationStatusListener listnerObj, final int aniStatusMask,
			final Rectangle boundary) {
		boolean status = true;
		if ((aniStatusMask & AnimationStatusListener.ANIMATION_OUT_OF_BOUND) == AnimationStatusListener.ANIMATION_OUT_OF_BOUND) {
			status = isValidArea(boundary);
		}
		if (status == true) {
			natSetAnimationBoundary(animationTag, boundary);
		}
		this.perObjListener = listnerObj;
		this.evMsk = aniStatusMask;
		natSetAnimationStatusLisenter(animationStatusHandler);
	}

	/**
	 * Checks whether the specified rectangle is valid or not
	 */
	private boolean isValidArea(final Rectangle rect) {
		boolean status = true;

		if ((rect == null) || (rect.width == 0) || (rect.height == 0)) {
			status = false;
		}
		return status;
	}

	/**
	 * De-registers listener
	 */
	public void deRegisterAnimationStatusListener() {
		this.perObjListener = null;
		this.evMsk = 0;
	}

	/**
	 * Method to validate the animation sub-configuration
	 */
	private boolean isValidSubConfiguration(final AnimationConfiguration config) {
		boolean isValid = true;
		if (config != null) {
			switch (config.animationType) {
			case AnimationConfiguration.FADE_ANIMATION:
				final FadeAnimationConfiguration fadeAnimConf = (FadeAnimationConfiguration) config;
				if (fadeAnimConf.startAlpha < 0
						|| fadeAnimConf.startAlpha > 255
						|| fadeAnimConf.endAlpha < 0
						|| fadeAnimConf.endAlpha > 255) {
					isValid = false;
				}
				break;

			case AnimationConfiguration.ZOOM_ANIMATION:
				final ZoomAnimationConfiguration zoomAnimConf = (ZoomAnimationConfiguration) config;
				if (zoomAnimConf.targetWidth <= 0
						|| zoomAnimConf.targetHeight <= 0
						|| zoomAnimConf.anchorPoint < ZoomAnimationConfiguration.ANCHOR_POINT_TOP_LEFT
						|| zoomAnimConf.anchorPoint > ZoomAnimationConfiguration.ANCHOR_POINT_BOTTOM_RIGHT) {
					isValid = false;
				}
				break;
			case AnimationConfiguration.MOVE_ANIMATION:
				isValid = true;
				break;
			case AnimationConfiguration.SLIDE_ANIMATION:
				final SlideAnimationConfiguration slideAnimConf = (SlideAnimationConfiguration) config;
				if (slideAnimConf.slideAction < SlideAnimationConfiguration.SLIDE_IN_ACTION
						|| slideAnimConf.slideAction > SlideAnimationConfiguration.SLIDE_OUT_ACTION
						|| slideAnimConf.slideDirection < SlideAnimationConfiguration.SLIDE_DIRECTION_UP
						|| slideAnimConf.slideDirection > SlideAnimationConfiguration.SLIDE_DIRECTION_RIGHT) {
					isValid = false;
				}
				break;

			case AnimationConfiguration.MULTIFRAME_ANIMATION:
				final MultiFrameAnimationConfiguration multiFrameAnimConf = (MultiFrameAnimationConfiguration) config;
				if (multiFrameAnimConf.sourceList == null) {
					isValid = false;
				}
				break;
			case AnimationConfiguration.WINDOW_ANIMATION:
				final WindowAnimationConfiguration windowAnimConf = (WindowAnimationConfiguration) config;
				if (windowAnimConf.startDestWindow.width < 0
						|| windowAnimConf.startDestWindow.height < 0
						|| windowAnimConf.endDestWindow.width < 0
						|| windowAnimConf.endDestWindow.height < 0
						|| windowAnimConf.startSourceWindow.width < 0
						|| windowAnimConf.startSourceWindow.height < 0
						|| windowAnimConf.endSourceWindow.width < 0
						|| windowAnimConf.endSourceWindow.height < 0) {

					isValid = false;
				}
				break;
			case AnimationConfiguration.RECTANGLE_ANIMATION:
				final RectangleAnimationConfiguration rectangleAnimConf = (RectangleAnimationConfiguration) config;
				if (rectangleAnimConf.startDestRect.width < 0
						|| rectangleAnimConf.startDestRect.height < 0
						|| rectangleAnimConf.endDestRect.width < 0
						|| rectangleAnimConf.endDestRect.height < 0) {
					isValid = false;
				}
				break;
			case AnimationConfiguration.CLIP_ANIMATION:
				final ClipAnimationConfiguration clipAnimConf = (ClipAnimationConfiguration) config;
				if (clipAnimConf.startCliptArea.width < 0
						|| clipAnimConf.startCliptArea.height < 0
						|| clipAnimConf.endClipArea.width < 0
						|| clipAnimConf.endClipArea.height < 0) {
					isValid = false;
				}
				break;
			default:
				isValid = false;
				break;
			}
		} else {
			isValid = false;
		}

		return isValid;
	}

	/**
	 * Method to validate the animation configuration
	 */
	private boolean isValidAnimationConfiguration(final AnimationConfiguration config) {
		boolean isValid = false;

		/* Validate general configuration */
		if (config != null
				&& (config.loopPlay >= AnimationConfiguration.NO_LOOP_PLAY || config.loopPlay <= AnimationConfiguration.LOOP_PLAY_TO_AND_FRO)
				&& config.duration > 0) {
			/* Validate animation sub-configuration */
			if (config.animationType == AnimationConfiguration.MIXED_ANIMATION) {
				final MixedAnimationConfiguration mixedAnimConf = (MixedAnimationConfiguration) config;
				if (mixedAnimConf.aniConfigList != null) {
					for (int i = 0; i < mixedAnimConf.aniConfigList.length; i++) {
						if (mixedAnimConf.aniConfigList[i] != null) {
							isValid = isValidSubConfiguration(mixedAnimConf.aniConfigList[i]);
							if (isValid == false) {
								break;
							}
						}
					}
				}
			} else {
				boolean validateSrc = true;
				/*
				 * Base cfg animation src is not required for the animation
				 * types Multiframe & Rectangle
				 */
				if ((config.animationType == AnimationConfiguration.MULTIFRAME_ANIMATION)
						|| (config.animationType == AnimationConfiguration.RECTANGLE_ANIMATION)
						|| (config.animationType == AnimationConfiguration.CLIP_ANIMATION)) {
					validateSrc = false;
				}

				if ((validateSrc == false) || (config.source != null)) {
					isValid = isValidSubConfiguration(config);
				}
			}
		}
		return isValid;
	}

	/**
	 * Configures the animation with the supplied parameters.
	 * 
	 * The parameters are part of the configuration object, created from
	 * AnimationConfiguration or its descendant classes. For specific animation,
	 * different configuration type shall be used.
	 * 
	 * @param config
	 *            The configuration object that contains the parameters for the
	 *            animation.
	 */
	public void configure(final AnimationConfiguration config)
			throws AnimationException {
		if (this.currentStatus == AnimationStatusListener.ANIMATION_STATUS_DESTROYED) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation destroyed");
		}
		if (this.currentStatus != AnimationStatusListener.ANIMATION_STATUS_NOT_CONFIGURED) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation already configured");
		}
		if (isValidAnimationConfiguration(config) == true) {
			this.animConfig = config;
			final int status = natCreateAnimation(this);
			if (status != 0) {
				throw new AnimationException(
						AnimationException.INVALID_ANIMATION_STATE);
			}
		} else {
			throw new AnimationException(AnimationException.ILLEGAL_ARGUMENT,
					"Invalid Animation Configuration");
		}
	}

	/**
	 * ReConfigures the animation with the supplied parameters.
	 * 
	 * The parameters are part of the configuration object, created from
	 * AnimationConfiguration or its descendant classes. For specific animation,
	 * different configuration type shall be used.
	 * 
	 * @param config
	 *            The configuration object that contains the parameters for the
	 *            animation.
	 */
	public void reConfigure(final AnimationConfiguration config)
			throws AnimationException {
		if (this.currentStatus == AnimationStatusListener.ANIMATION_STATUS_DESTROYED) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation destroyed");
		}
		if (this.currentStatus == AnimationStatusListener.ANIMATION_STATUS_NOT_CONFIGURED) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation not configured");
		}
		if (isValidAnimationConfiguration(config) == true) {
			this.animConfig = config;
			final int status = natReConfigureAnimation(this, false);
			if (status != 0) {
				throw new AnimationException(
						AnimationException.INVALID_ANIMATION_STATE);
			}
		} else {
			throw new AnimationException(AnimationException.ILLEGAL_ARGUMENT,
					"Invalid Animation Configuration");
		}
	}

	/**
	 * Reconfigures the running animation on the fly with an option of acquiring
	 * the current frame as start cfg to have a seamless transistion.
	 * 
	 * @param config
	 *            The configuration object that contains the new parameters for
	 *            existing animation.
	 * @param startFromCurrentFrame
	 *            - decides whether to consider the current frame configuration
	 *            as start configuration or not.
	 *            <UL>
	 *            <li>true - Only end configuration will be used from config
	 *            param. For start cfg, Animagik will acquire the current frame
	 *            attributes as start to achieve a seamless transition(concept:
	 *            Dynamic reconfiguration).</li>
	 *            <li>false - take the configuration from the given/provided
	 *            AnimationConfiguration. This is same as
	 *            reConfigure(AnimationConfiguration config)</li>
	 *            </UL>
	 * 
	 *            Disclaimer: reConfigure with param startFromCurrentFrame as
	 *            TRUE will not work for SLIDE Animation and the behaviour is
	 *            undefined.
	 */
	public void reConfigure(final AnimationConfiguration config,
			final boolean startFromCurrentFrame) throws AnimationException {
		if (this.currentStatus == AnimationStatusListener.ANIMATION_STATUS_DESTROYED) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation destroyed");
		}
		if (this.currentStatus == AnimationStatusListener.ANIMATION_STATUS_NOT_CONFIGURED) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation not configured");
		}
		if (isValidAnimationConfiguration(config) == true) {
			this.animConfig = config;
			final int status = natReConfigureAnimation(this,
					startFromCurrentFrame);
			if (status != 0) {
				throw new AnimationException(
						AnimationException.INVALID_ANIMATION_STATE);
			}
		} else {
			throw new AnimationException(AnimationException.ILLEGAL_ARGUMENT,
					"Invalid Animation Configuration");
		}
	}

	/**
	 * To get the current animation configuration
	 * 
	 * @return actual instance of <code>AnimationConfiguration</code>
	 */
	public AnimationConfiguration getConfig() {
		return this.animConfig;
	}

	/**
	 * Starts the configured animation.
	 * 
	 * The animation will start to play at the next OSD refresh cycle. The
	 * application should listen for
	 * {@link AnimationStatusListener#ANIMATION_STATUS_STARTED} event to know
	 * when the animation really started to play.
	 * 
	 * @return
	 */
	public void start() throws AnimationException {
		if (this.animationTag == INVALID_TAG) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation not configured");
		}
		final int status = natStartAnimation(this.animationTag);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Stops the animation.
	 * 
	 * The animation will be stopped during the next OSD refresh cycle. The
	 * application should listen for
	 * {@link AnimationStatusListener#ANIMATION_STATUS_STOPPED} event to know
	 * when the animation really stopped to play.
	 * <p>
	 * The behavior of the animation after stopping depends on the animation
	 * configuration. The animation may retain the last frame on screen or may
	 * remove the animation.
	 * 
	 * @return
	 */
	public void stop() throws AnimationException {
		if (this.animationTag == INVALID_TAG) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation not configured");
		}
		final int status = natStopAnimation(this.animationTag);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Pause the animation.
	 * 
	 * The animation is paused during the next OSD refresh cycle. The
	 * application should listen for
	 * {@link AnimationStatusListener#ANIMATION_STATUS_PAUSED} event to know
	 * when the animation really paused.
	 * <p>
	 * The resume() method can be called to resume the animation.
	 * 
	 * @return
	 */
	public void pause() throws AnimationException {
		if (this.animationTag == INVALID_TAG) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation not configured");
		}
		final int status = natPauseAnimation(this.animationTag);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Resume the animation.
	 * 
	 * If the animation is in paused state, it is resumed during the next OSD
	 * refresh cycle. The application should listen for
	 * {@link AnimationStatusListener#ANIMATION_STATUS_STARTED} event to know
	 * when the animation really resumed.
	 * 
	 * @return
	 */
	public void resume() throws AnimationException {
		if (this.animationTag == INVALID_TAG) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation not configured");
		}
		final int status = natResumeAnimation(this.animationTag);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Destroys the animation instance. The resources associated with the
	 * animation instance are freed immediately.
	 * 
	 * @param config
	 *            The configuration object that contains the parameters for the
	 *            animation.
	 * 
	 *            Note that the source is not freed.
	 * 
	 * @return
	 */
	public void destroy() throws AnimationException {
		if (this.animationTag == INVALID_TAG) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation not configured");
		}
		final int status = natDestroyAnimation(this.animationTag, null);
		if (status == 0) {
			this.animationTag = INVALID_TAG;
		} else {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Destroys the animation instance and copies the last animation frame to
	 * the given canvas. The resources associated with the animation instance
	 * are freed immediately
	 * 
	 * @param lastFrameCache
	 *            The canvas, where the last frame of animation has to be
	 *            cached. This canvas should be created by Application with the
	 *            required dimension(dimension of the expected last frame)
	 * 
	 * @return
	 */
	public void destroy(final Canvas lastFrameCache) throws AnimationException {
		if (lastFrameCache == null) {
			throw new AnimationException(AnimationException.ILLEGAL_ARGUMENT,
					"Canvas passed by application is null");
		}

		if (this.animationTag == INVALID_TAG) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation not configured");
		}

		final int status = natDestroyAnimation(this.animationTag,
				lastFrameCache);
		if (status == 0) {
			this.animationTag = INVALID_TAG;
		} else {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Destroys all animations.
	 * 
	 * The resources associated with the animation instance are freed
	 * immediately. Note that the source is not freed.
	 * 
	 * @return
	 */
	public static void destroyAllAnimation() throws AnimationException {
		final int status = natDestroyAllAnimation();
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Returns the current status of the animation.
	 * 
	 * @return currentStatus The current status.
	 */
	public int getStatus() {
		return this.currentStatus;
	}

	/**
	 * Returns the current type of the animation.
	 * 
	 * @return animationType The current animationType.
	 */
	public int getAnimationType() {
		return this.animConfig.animationType;
	}

	/**
	 * sets the Z-index of an animation.
	 * 
	 * Using z-index application can re-arrange the z-order of the animations.
	 * 
	 * @param index
	 *            The Z-index for the animation object.
	 * 
	 * @return
	 */
	public void setZindex(final int index) throws AnimationException {
		if (this.animationTag == INVALID_TAG) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation not configured");
		}
		final int status = natSetAnimationZIndex(this, index);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * returns the Z-index of this animation.
	 * 
	 * @return Zindex
	 */
	public int getZindex() throws AnimationException {
		if (this.animationTag == INVALID_TAG) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation not configured");
		}
		return natGetAnimationZIndex(this);
	}

	/**
	 * Send the animation towards the back in rendering order w.r.t all other
	 * animations.
	 * 
	 * @return
	 */
	public void sendToBack() throws AnimationException {
		if (this.animationTag == INVALID_TAG) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation not configured");
		}
		final int status = natSendToBack(this);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Brings the animation towards the Front in rendering order w.r.t. all
	 * other animations.
	 * 
	 * @return
	 */
	public void bringToFront() throws AnimationException {
		if (this.animationTag == INVALID_TAG) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation not configured");
		}
		final int status = natBringToFront(this);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Hides the animation.
	 * 
	 * The animation will be hidden from the next OSD refresh cycle if it has
	 * already been started or will be hidden when it is started if it has been
	 * configured.
	 * 
	 * @return
	 */
	public void hide() throws AnimationException {
		if (this.animationTag == INVALID_TAG) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation not configured");
		}
		final int status = natHideAnimation(animationTag);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Shows the animation.
	 * 
	 * The animation will be shown from the next OSD refresh cycle if it has
	 * already been started and hidden. By default, animations will be shown
	 * when started unless the application calls hide() before starting the
	 * animation.
	 * 
	 * @return
	 */
	public void show() throws AnimationException {
		if (this.animationTag == INVALID_TAG) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation not configured");
		}
		final int status = natShowAnimation(animationTag);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Method to get the animationframe bounds
	 * 
	 * Animagik will provide current frame bounds of animation on Application
	 * request, only if the animation state is in started or paused or stopped.
	 * This is not acuurate since animations happen in refres task context. This
	 * method is introduced to handle one scenario in DUIF and it will be
	 * depricated one Animagik provides proper way to handle the scenario.
	 * 
	 * @return
	 */

	public Rectangle getCurrentFrameBounds() throws AnimationException {
		if (this.animationTag == INVALID_TAG) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE,
					"Animation not configured");
		}
		final Rectangle rect = new Rectangle();
		final int status = natGetAnimationCurrentBounds(this.animationTag, rect);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
		return new Rectangle(rect);
	}
}
