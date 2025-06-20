//[FEATURE_3D_UI_ENGINE_START]//
/* ******************************************************************************
 * Copyright © 2012: NDS Limited                                                *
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
 *  File Name           :  ThreeDAnimation.java      					        *
 *  Author              :  Barathi Raja B                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Animation class for configuring 						*
 *                      :  3D animation instances.                              *
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.daVinci.animation;


/**
 * The class represents a single basic 3D animation.
 * 
 * The animation behavior will be based on the configuration parameters. The
 * application can use the AnimationConfiguration class's specific variants for
 * setting up an animation.
 * <P>
 * The following basic steps needs to be followed for starting an animation -
 * <UL>
 * <LI>Render the base frame on to a canvas (Visible, Offscreen or Dynamic)</LI>
 * <LI>Create an AnimationConfiguration object</LI>
 * <LI>Create an AnimationSource object by passing the source canvas and source
 * area</LI>
 * <LI>Associate AnimationSource object with the configuration object</LI>
 * <LI>Set the configuration parameters for the specific animation type</LI>
 * <LI>Create an Animation object and associate the configuration object</LI>
 * <LI>Start the animation by calling the start() method from the animator</LI>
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
 * The animations will be rendered in a separate plane, which will be composite
 * with the OSD. The animation plane will be of the same dimension as the OSD
 * resolution supported by the STB platform. The animation plane will be always
 * on top of OSD, though controlling APIs will be provided in future versions
 * allowing for z-ordering between OSD and Animation plane.
 * </p>
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 * 
 * <H3>Example Code:</H3>
 * 
 * <PRE>
 * import java.awt.*;
 * import com.nds.core.animation.*;
 * 
 * public class TestApp extends CoreApp implements FileListener,
 * 		AnimationStatusListener {
 * 	private Canvas imageBuffer = null;
 * 
 * 	public void start() {
 * 		createAnimSource();
 * 		showFadeInAnimation();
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
 * 	public void showFadeInAnimation() {
 * 		// Animation instance
 * 		BasicAnimation animObj = new BasicAnimation();
 * 		SurfacePlane planeObj = SurfacePlane(new Point(0, 0), 0, new Dimension(
 * 				720, 576), true, 255);
 * 		AnimationConfiguration animConfig = new AnimationConfiguration();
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
 * 		animConfig.setLoopPlayMode(AnimationConfiguration.NO_LOOP_PLAY);
 * 		animConfig
 * 				.setProgressionType(AnimationConfiguration.PROGRESSION_TYPE_UNIFORM);
 * 		animConfig.setLoopCount(0);
 * 		animConfig.setRetainLastFrameFlag(true); // Show the last frame after
 * 		// completion
 * 		animObj.register(this, AnimationStatusListener.ANIMATION_STATUS_STARTED
 * 				| AnimationStatusListener.ANIMATION_STATUS_STOPPED);
 * 		animConfig.setDestinationWindow(planeObj);
 * 		// Configuring the animation
 * 		animObj.configure(animConfig);
 * 
 * 		Animator animatorObj = AnimationFactory.create(animObj);
 * 
 * 		// Play the animation
 * 		animatorObj.start();
 * 	}
 * 
 * 	public void animationStatusChanged(BasicAnimation animObj, short status) {
 * 		switch (status) {
 * 		case AnimationStatusListener.ANIMATION_STATUS_STARTED:
 * 			break;
 * 
 * 		case AnimationStatusListener.ANIMATION_STATUS_STOPPED:
 * 			// Destroy the animation, to free resources
 * 			// animObj.destroy();
 * 			break;
 * 
 * 		default:
 * 			break;
 * 		}
 * 	}
 * }
 * 
 * </PRE>
 * 
 */
public class ThreeDAnimation extends AbstractAnimation {

	private native int natCreate();

	private native int natConfigure(AbsAnimationCfg animConfig);
	
	private native int natReConfigure(AbsAnimationCfg animReConfig,
			boolean startFromCurrentFrame);

	private native AbsAnimationCfg natGetCurrentConfig();
	
	public ThreeDAnimation() {
		// Default constructor
		natCreate();
	}

	/**
	 * Configures the animation with the supplied parameters.
	 * 
	 * The parameters are part of the configuration object, created from
	 * AnimationConfiguration or its descendant classes. For specific animation,
	 * different configuration type shall be used.
	 * 
	 * @param config
	 *            The configuration object of type Three3DAnimationCfg that contains the parameters for the
	 *            animation.
	 * @throws AnimationException
	 *             on invalid state/not a valid configuration
	 * @throws NullPointerException
	 *             if the input configuration is null
	 */
	public void configure(AbsThreeDAnimationCfg config)
			throws AnimationException{
			
		final int status = natConfigure(config);

		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}

	/**
	 * Reconfigures the running animation on the fly with new cfg supplied to have a seamless transistion.
	 * 
	 * @param config
	 *            The configuration object of type Three3DAnimationCfg that contains the new parameters for
	 *            existing animation.
	 * @param startFromCurrentFrame
	 *            - decides whether to consider the current frame configuration
	 *            as start configuration or not.
	 *            <UL>
	 *            <li>true - Only end configuration will be used from config
	 *            param. For start cfg, Animagik will acquire the current frame
	 *            attributes as start to achieve a seamless transition.</li>
	 *            <li>false - take the configuration from the given/provided
	 *            AnimationConfiguration. </li>
	 *            </UL>
	 * 
	 * @throws AnimationException
	 *             on invalid state/not a valid configuration
	 * @throws NullPointerException
	 *             if the input configuration is null
	 */
	public void reConfigure(AbsThreeDAnimationCfg config,
			boolean startFromCurrentFrame) throws AnimationException {
			
		final int status = -1;
		//int status = natReConfigure(config, startFromCurrentFrame);

		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);		
	}

	/**
	 * To get the current animation configuration
	 * 
	 * @return actual instance of <code>AnimationConfiguration</code>
	 */
	public AbsAnimationCfg getConfig() {
		return natGetCurrentConfig();
	}
}
//[FEATURE_3D_UI_ENGINE_END]//
