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
 *  File Name           :  OffsetAnimation.java
 *  Author              :
 *  Originated          :
 *
 *  Description         :  Delayed animations
 *
 ****************************************************************************** */

package com.nds.core.daVinci.animation;

/**
 * <P>
 * Delayed animation will be started after the start delay. This animation would
 * be useful, when required to introduce a subtle delay between animation
 * container sequences.
 *
 * DelayedAnimation is a subclasses of AbstractAnimation.
 *
 * To start this animation group, use the start() function from Animator. Also
 * similar methods from Animator can be used.
 *
 * Animation states can be tracked by registering the liseners to it.</BR>
 *
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 *
 * <H3>Example Code:</H3>
 *
 * <PRE>
 * import com.nds.core.CoreApp;
 * import com.nds.core.CoreFile;
 * import com.nds.core.FileListener;
 *
 * import com.nds.core.daVinci.Canvas;
 * import com.nds.core.daVinci.*;
 * import com.nds.core.animation.*;
 *
 * import java.io.IOException;
 *
 * public class TestApp extends CoreApp implements FileListener,
 * 		AnimationStatusListener {
 * 	private Canvas imageBuffer = null;
 * 	private DelayedAnimation delayAnimObj = null;
 *
 * 	public void start() {
 * 		createAnimSource();
 * 		createAnimationConfig();
 * 	}
 *
 * 	public void createAnimationConfig() {
 * 		// Animation instance
 * 		Animation animObj = new Animation();
 * 		SurfacePlane planeObj = SurfacePlane(new Point(0, 0), 0, new Dimension(
 * 				720, 576), true, 255);
 * 		AnimationCfg animConfig = new AnimationCfg();
 *
 * 		// Associating the imageBuffer canvas as the source for animation
 * 		AnimationSource source = new AnimationSource(imageBuffer,
 * 				new Rectangle(0, 0, 100, 100));
 * 		FadeEffect fadeObj = new FadeEffect(0, 255); // Start and End alpha
 *
 * 		animConfig.addAnimationEffect(fadeObj);
 * 		animConfig.setAnimationSource(source);
 * 		animConfig.setDisplayCoordinate(new Rectangle(200, 100, 100, 100)); // Position
 * 		// of
 * 		// animation
 * 		animConfig.setDuration(3000);
 * 		animConfig.setLoopPlayMode(AnimationCfg.NO_LOOP_PLAY);
 * 		animConfig
 * 				.setProgressionType(AnimationCfg.PROGRESSION_TYPE_UNIFORM);
 * 		animConfig.setLoopCount(0);
 * 		animConfig.setRetainLastFrameFlag(true); // Show the last frame after
 * 		// completion
 * 		animObj.register(this, AnimationStatusListener.ANIMATION_STATUS_STARTED
 * 				| AnimationStatusListener.ANIMATION_STATUS_STOPPED);
 * 		animConfig.setDestinationWindow(planeObj);
 * 		// Configuring the animation
 * 		animObj.configure(animConfig, planeObj);
 *
 * 		delayAnimObj = new DelayedAnimation();
 * 		delayAnimObj.configure(animObj, 2000);
 *
 * 		Animator animatorObj = AnimationFactory.create(delayAnimObj);
 *
 * 		// Play the animation
 * 		animatorObj.start();
 * 	}
 *
 * 	public void stop() {
 *
 * 	}
 *
 * 	private void createAnimSource() {
 * 		// Creating an offscreen canvas for drawing animation source
 * 		imageBuffer = new Canvas(&quot;OFFSCREEN_CANVAS&quot;, 100, 100, 100, 100);
 * 		// Drawing a solid color filled rectangle
 * 		imageBuffer.setBrushColor(Color.RED);
 * 		imageBuffer.fillRect(0, 0, 100, 100);
 *
 * 	}
 *
 * 	public void animationStatusChanged(AbstractAnimation animObj, short status) {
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
 * @see com.nds.core.daVinci.animation.AbstractAnimation
 */

public class DelayedAnimation extends AbstractAnimation {
	private native int natCreate();

	private native int natConfigure(AbstractAnimation animObj,
			int startDelayInMS);

//	private native AbstractAnimation natGetAnimation();

	public DelayedAnimation() {
		natCreate();
	}

	/**
	 * Configure the AbstractAnimation with the start delay AbstractAnimation
	 * can be BasicAnimation/parallel animation/Sequencial Animation
	 *
	 * @param animObj
	 *            - Abstract Animation.
	 * @param startDelayInMS
	 *            - start delay in milli seconds
	 *
	 * @throws AnimationException
	 *             on invalid states.
	 */
	public void configure(AbstractAnimation animObj, int startDelayInMS)
			throws AnimationException {
		final int status = natConfigure(animObj, startDelayInMS);

		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}
//
//	/**
//	 * Returns the animation object that is associated with this container.
//	 *
//	 * @return the animation which is associated, null if it is not configured.
//	 */
//	public AbstractAnimation getAnimation() {
//		return natGetAnimation();
//	}

}
//[FEATURE_ANIMAGIK_V3_END]//

