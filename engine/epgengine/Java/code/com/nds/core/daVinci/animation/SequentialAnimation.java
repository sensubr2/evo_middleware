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
 *  File Name           :  SequentialAnimation.java
 *  Author              :
 *  Originated          :
 *
 *  Description         :  Sequential group of animations

 *
 ****************************************************************************** */

package com.nds.core.daVinci.animation;

/**
 * <P>
 * SequentialAnimation is a container for other animations. Since
 * SequentialAnimation inherits from AbstractAnimation, you can combine another
 * container animations/ basic animations, and construct a complex animation
 * tree.
 *
 * The first animation in the container is started first and when it finishes,
 * the next animation is started and so on. The container finishes when the last
 * animation has finished.
 *
 * To start this container, use the start() function from Animator. Also similar
 * function from Animator can be used.</BR>
 *
 * SequentialAnimation provides methods for adding and removing animations.
 * Animation states can be tracked by registering the liseners to it.</BR>
 *
 * When a SequentialAnimation is deleted all the sub groups/animations are
 * removed.
 * </P>
 *
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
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
 * 	private SequentialAnimation animObj = null;
 *
 * 	public void stop() {
 *
 * 	}
 *
 * 	public void start() {
 * 		createAnimSource();
 * 		createAnimationConfig();
 * 	}
 *
 * 	public void createAnimationConfig() {
 * 		// Animation instance
 * 		Animation animObjFade = new Animation();
 * 		Animation animObjMove = new Animation();
 * 		SurfacePlane planeObj = SurfacePlane(new Point(0, 0), 0, new Dimension(
 * 				720, 576), true, 255);
 * 		AnimationCfg animConfigFade = new AnimationCfg();
 * 		AnimationCfg animConfigMove = new AnimationCfg();
 *
 * 		// Associating the imageBuffer canvas as the source for animation
 * 		AnimationSource source = new AnimationSource(imageBuffer,
 * 				new Rectangle(0, 0, 100, 100));
 * 		FadeEffect fadeObj = new FadeEffect(0, 255); // Start and End alpha
 * 		MoveEffect moveObj = new MoveEffect(200, 300);
 *
 * 		animConfigFade.addAnimationEffect(fadeObj);
 * 		animConfigFade.setAnimationSource(source);
 * 		animConfigFade.setDisplayCoordinate(new Rectangle(200, 100, 100, 100)); // Position
 * 																				// of
 * 																				// animation
 * 		animConfigFade.setDuration(3000);
 * 		animConfigFade.setLoopPlayMode(AnimationCfg.NO_LOOP_PLAY);
 * 		animConfigFade
 * 				.setProgressionType(AnimationCfg.PROGRESSION_TYPE_UNIFORM);
 * 		animConfigFade.setLoopCount(0);
 * 		animConfigFade.setRetainLastFrameFlag(true); // Show the last frame
 * 														// after completion
 * 		animObjFade.register(this,
 * 				AnimationStatusListener.ANIMATION_STATUS_STARTED
 * 						| AnimationStatusListener.ANIMATION_STATUS_STOPPED);
 * 		animConfigFade.setDestinationWindow(planeObj);
 * 		// Configuring the animation
 * 		animObjFade.configure(animConfigFade);
 *
 * 		animConfigMove.addAnimationEffect(moveObj);
 * 		animConfigMove.setAnimationSource(source);
 * 		animConfigMove.setDisplayCoordinate(new Rectangle(200, 100, 100, 100)); // Position
 * 																				// of
 * 																				// animation
 * 		animConfigMove.setDuration(3000);
 * 		animConfigMove.setLoopPlayMode(AnimationCfg.NO_LOOP_PLAY);
 * 		animConfigMove
 * 				.setProgressionType(AnimationCfg.PROGRESSION_TYPE_UNIFORM);
 * 		animConfigMove.setLoopCount(0);
 * 		animConfigMove.setRetainLastFrameFlag(true); // Show the last frame
 * 														// after completion
 * 		animObjMove.register(this,
 * 				AnimationStatusListener.ANIMATION_STATUS_STARTED
 * 						| AnimationStatusListener.ANIMATION_STATUS_STOPPED);
 * 		animConfigMove.setDestinationWindow(planeObj);
 * 		// Configuring the animation
 * 		animObjMove.configure(animConfigMove);
 *
 * 		animObj = new SequentialAnimation();
 * 		animObj.add(animObjMove);
 * 		animObj.add(animObjFade);
 *
 * 		Animator animatorObj = AnimationFactory.create(animObj);
 *
 * 		// Play the animation
 * 		animatorObj.start();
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
 *
 * @see com.nds.core.daVinci.animation.AbstractAnimation
 * @see com.nds.core.daVinci.animation.GroupAnimation
 */

public class SequentialAnimation extends GroupAnimation {
	private native int natCreate();

	private native int natAdd(AbstractAnimation animation);

	private native int natRemove(AbstractAnimation animation);

	private native int natAddWithZIndex(AbstractAnimation animation, int zIndex);

//	private native AbstractAnimation[] natGetAnimations();
//
//	private native int natGetNumberOfAnimations();

	/**
	 * Creates a container for other animations.
	 */
	public SequentialAnimation() {
		natCreate();
	}

    /**
     * Adds animation to this container group. The animation can be
     * sub-groups/animations. It appends the animation at the end of this group.
     *
     * <p>'add' method is effective only on animator.restart() call.</p>
     *
     * @param animation
     *            Adds the animation to this group.
     * @throws AnimationException
     *             on invalid states.
     */
    public void add(AbstractAnimation animation) throws AnimationException {
        final int status = natAdd(animation);

        if (status != 0)
            throw new AnimationException(
                    AnimationException.INVALID_ANIMATION_STATE);
    }

    /**
     * Removes the animations from this container group. The animation can be
     * sub-groups/animations.
     *
     * <p>'remove' method is effective only on animator.restart() call.</p>
     *
     * <p>Note: It is not possible to add the removed animation to another group 
     * immediately after remove call, as remove will be effective only on animator.restart() call.</p>
     *
     *@param animation
     *            Removes the animation from this group.
     * @throws AnimationException
     *             on invalid states.
     */
    public void remove(AbstractAnimation animation) throws AnimationException {
        final int status = natRemove(animation);

        if (status != 0)
            throw new AnimationException(
                    AnimationException.INVALID_ANIMATION_STATE);
    }

    /**
     * Adds animation to this container group wrt z-index. The animation can be
     * sub-groups/animations. It appends the animation at the end of this group.
     *
     * <p>'add' method is effective only on animator.restart() call.</p>
     *
     * @param animation
     *            Adds the animation to this group.
     * @param zIndex
     *            Z-Index where the animation has to be added.
     * @throws AnimationException
     *             on invalid states.
     */
    public void add(AbstractAnimation animation, int zIndex)
            throws AnimationException {
        final int status = natAddWithZIndex(animation, zIndex);

        if (status != 0)
            throw new AnimationException(
                    AnimationException.INVALID_ANIMATION_STATE);
    }

//	/**
//	 * Returns the array of animation object that are associated with this
//	 * group.
//	 *
//	 * @return an array containing all of the animations in this group.
//	 */
//	public AbstractAnimation[] getAnimations() {
//		return natGetAnimations();
//	}
//
//	/**
//	 * Returns the number of animations managed by this group.
//	 *
//	 * @return Number of the animations
//	 */
//	public int count() {
//		return natGetNumberOfAnimations();
//	}
}
//[FEATURE_ANIMAGIK_V3_END]//

