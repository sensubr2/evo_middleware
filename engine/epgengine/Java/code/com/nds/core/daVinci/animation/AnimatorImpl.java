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
 *  File Name           :  Animator.java
 *  Author              :
 *  Originated          :
 *
 *  Description         :  Controlling the group of animations
 *
 ****************************************************************************** */

package com.nds.core.daVinci.animation;

/**
 * Animator allows to manage/control the animation objects.
 *
 * Animator is basically a animation factor which is used for controlling the
 * animation objects.
 *
 */
public class AnimatorImpl implements Animator {
	private int nativeUserData = 0;

	private native int natCreate(AbstractAnimation animation);

	private native int natStart();

	private native int natStop();

	private native int natHide();

	private native int natShow();

	private native int natPause();

	private native int natResume();

	private native int natDestroy();

	private native int natRestart();
	private native int natReverse();

	private native int natDoTansitionEffect(int duration, int startAlpha, int endAlpha);

	private native int natdisplayIntialFrame();

    private native int natDestroyAnimation(AbstractAnimation animation);

	/**
	 * Constructs an Animator for the given animation.
	 *
	 * @param animation
	 *            the animation to animate
	 * @throws AnimationException
	 */
	public AnimatorImpl(AbstractAnimation animation) throws AnimationException {

		final int status = natCreate(animation);

		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);

	}

	/*
	 * Returns the animator's animation.
	 *
	 * @return the animator's animation
	 */
	public AbstractAnimation getAnimation() {
		return null;
	}

	/**
	 * Starts the animator and in turn start the abstract animation object. As
	 * Animator is a factory for managing the animations, it can contain the
	 * Parallel/Sequential/Delayed/Basic Animations.
	 *
	 * <p>
	 * State of the animations will be changed to ANIMATION_STATUS_STARTED
	 * synchronously and animation will start to play with the configured
	 * transition effect from the next refresh cycle. The application should
	 * listen for the {@link AnimationStatusListener#ANIMATION_STATUS_STARTED}
	 * event for each animation to know when the animation really started to
	 * play.
	 *
	 * Animation can be started only if the state is
	 * ANIMATION_STATUS_CONFIGURED/ANIMATION_STATUS_STOPPED
	 *
	 * Parallel animations are all started at the same time, and run in
	 * parallel. If a parallel animation is started, it finishes when the
	 * longest lasting animation has finished. In sequential animation, The
	 * first animation in the group is started first and when it finishes, the
	 * next animation is started and so on. If a sequential animation is
	 * started, it finishes when the last animation has finished.
	 *
	 * @throws AnimationException
	 *             on invalid states. It could be
	 *             <UL>
	 *             <li>ANIMATION_STATUS_DESTROYED </li> <li>
	 *             ANIMATION_STATUS_STARTED </li> <li>
	 *             ANIMATION_STATUS_NOT_CONFIGURED </li> <li>
	 *             ANIMATION_STATUS_PAUSED </li>
	 *             </UL>
	 *
	 */
	public void start() throws AnimationException {
		final int status = natStart();

		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}

	/**
	 * Restarts the animator and in turn re-start the abstract animation object
	 * from the beginning. If a new configuration has been configured for the
	 * animations, it will be considered for computing/rendering. As Animator is
	 * a factory for managing the animations, it can contain the
	 * Parallel/Sequential/Delayed/Basic Animations.
	 *
	 * <p>
	 * State of the animations will be changed to ANIMATION_STATUS_STARTED
	 * synchronously and animation will start to play with the configured
	 * transition effect from the next refresh cycle. The application should
	 * listen for the {@link AnimationStatusListener#ANIMATION_STATUS_STARTED}
	 * event for each animation to know when the animation really started to
	 * play.
	 *
	 * @throws AnimationException
	 *             on invalid states.
	 *
	 */
	public void restart() throws AnimationException {
		final int status = natRestart();

		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}

	/**
	 * Stops the animator and in turn stops the abstract animation object. As
	 * Animator is a factory for managing the animations, it can contain the
	 * Parallel/Sequential/Delayed/Basic Animations.
	 *
	 * <p>
	 * State of the animations will be changed to ANIMATION_STATUS_STOPPED
	 * synchronously and animation will stop from the next refresh cycle. The
	 * application should listen for the
	 * {@link AnimationStatusListener#ANIMATION_STATUS_STOPPED} event for each
	 * animation to know when the animation really stopped.
	 *
	 * Animation can be stopped only if the state is
	 * ANIMATION_STATUS_STARTED/ANIMATION_STATUS_PAUSED The last frame shall be
	 * retained on animation plane, if retain frame is set to true on
	 * configuration, else no frame will be seen after stop.
	 *
	 * If the animation are composite, it will stop all its descendant
	 * animations.
	 *
	 * @throws AnimationException
	 *             on invalid states. It could be
	 *             <UL>
	 *             <li>ANIMATION_STATUS_NOT_CONFIGURED </li> <li>
	 *             ANIMATION_STATUS_CONFIGURED </li> <li>
	 *             ANIMATION_STATUS_STOPPED </li> <li>ANIMATION_STATUS_DESTROYED
	 *             </li>
	 *             </UL>
	 *
	 */

	public void stop() throws AnimationException {
		final int status = natStop();

		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}

	/**
	 * Hides the animator and in turn hides the abstract animation object from
	 * the next refresh cycle. As Animator is a factory for managing the
	 * animations, it can contain the Parallel/Sequential/Delayed/Basic
	 * Animations.
	 *
	 * Animation can be hidden only if the state is
	 * ANIMATION_STATUS_STARTED/ANIMATION_STATUS_CONFIGURED
	 *
	 * If the animation are composite, it will hide all its descendant
	 * animations.
	 *
	 * @throws AnimationException
	 *             on invalid states. It could be
	 *             <UL>
	 *             <li>ANIMATION_STATUS_NOT_CONFIGURED</li>
	 *             <li>ANIMATION_STATUS_STOPPED</li>
	 *             <li>ANIMATION_STATUS_PAUSED</li>
	 *             <li>ANIMATION_STATUS_DESTROYED</li>
	 *             </UL>
	 *
	 */
	public void hide() throws AnimationException {
		final int status = natHide();

		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}

	/**
	 * Shows the hidden abstract animation object from the next refresh cycle
	 * through the animator. As Animator is a factory for managing the
	 * animations, it can contain the Parallel/Sequential/Delayed/Basic
	 * Animations.
	 *
	 *
	 * If the animation are composite, it will show all its descendant
	 * animations.
	 *
	 * By default all the animations are shown, if the animation has already
	 * been hidden by hide() then this method can be used to show the hidden
	 * animation.
	 *
	 * @throws AnimationException
	 *             on invalid states.
	 *
	 */
	public void show() throws AnimationException {
		final int status = natShow();

		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}

	/**
	 * Pause the animator and in turn pause the abstract animation object. As
	 * Animator is a factory for managing the animations, it can contain the
	 * Parallel/Sequential/Delayed/Basic Animations.
	 *
	 * <p>
	 * State of the animations will be changed to ANIMATION_STATUS_PAUSED
	 * synchronously and animation will paused from the next refresh cycle.
	 *
	 * The application should listen for the
	 * {@link AnimationStatusListener#ANIMATION_STATUS_PAUSED} event for each
	 * animation to know when the animation really paused.
	 *
	 * Animation can be paused only if the state is ANIMATION_STATUS_STARTED
	 *
	 * @throws AnimationException
	 *             on invalid states. It could be
	 *             <UL>
	 *             <li>ANIMATION_STATUS_NOT_CONFIGURED </li> <li>
	 *             ANIMATION_STATUS_CONFIGURED </li> <li>
	 *             ANIMATION_STATUS_STOPPED </li> <li>ANIMATION_STATUS_PAUSED
	 *             </li> <li>ANIMATION_STATUS_DESTROYED </li>
	 *             </UL>
	 *
	 */
	public void pause() throws AnimationException {
		final int status = natPause();

		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}

	/**
	 * Resume the animator and in turn resume the abstract animation object. As
	 * Animator is a factory for managing the animations, it can contain the
	 * Parallel/Sequential/Delayed/Basic Animations.
	 *
	 * <p>
	 * State of the animations will be changed to ANIMATION_STATUS_STARTED
	 * synchronously and animation will started to play from the next refresh
	 * cycle.
	 *
	 * The application should listen for the
	 * {@link AnimationStatusListener#ANIMATION_STATUS_STARTED} event for each
	 * animation to know when the animation really paused.
	 *
	 * Animation can be resumed only if the state is ANIMATION_STATUS_PAUSED
	 *
	 * @throws AnimationException
	 *             on invalid states. It could be
	 *             <UL>
	 *             <li>ANIMATION_STATUS_NOT_CONFIGURED </li> <li>
	 *             ANIMATION_STATUS_CONFIGURED </li> <li>
	 *             ANIMATION_STATUS_STARTED</li> <li>ANIMATION_STATUS_STOPPED
	 *             </li> <li>ANIMATION_STATUS_DESTROYED </li>
	 *             </UL>
	 *
	 */
	public void resume() throws AnimationException {
		final int status = natResume();

		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}

	/**
	 * Destroy the animator and in turn destroys the abstract animation object.
	 * As Animator is a factory for managing the animations, it can contain the
	 * Parallel/Sequential/Delayed/Basic Animations.
	 *
	 * <p>
	 * State of the animations will be changed to ANIMATION_STATUS_DESTROYED and
	 * object resources are destroyed synchronously.
	 *
	 * <p>
	 * Note that the source is not freed.
	 * </p>
	 *
	 * @throws AnimationException
	 *             on invalid state (ANIMATION_STATUS_NOT_CONFIGURED).
	 *
	 */
	public void destroy() throws AnimationException {
		final int status = natDestroy();

		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}


	/**
	 * Reverse all its associated animation object.
	 *
	 * If the animation are composite, it will destroy all its descendant
	 * animations.
	 *
	 * <p>
	 * State of the animations will be ANIMATION_STATUS_STARTED
	 *
	 * @throws AnimationException
	 *             on invalid state.
	 *				It could be
	 *             <UL>
	 *             		<li>ANIMATION_STATUS_NOT_CONFIGURED </li>
	 *					<li>ANIMATION_STATUS_CONFIGURED </li>
	 *					<li>ANIMATION_STATUS_ACTIVATED</li>
	 *					<li>ANIMATION_STATUS_STOPPED</li>
	 *					<li>ANIMATION_STATUS_PAUSED</li>
	 *					<li>ANIMATION_STATUS_DESTROYED </li>
	 *             </UL>.
	 *
	 */
	public void reverse() throws AnimationException{
		final int status = natReverse();

		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}

	/**
	 * Apply the transition effect to all its associated animation object.
	 *
	 * If the animation are composite, it will destroy all its descendant
	 * animations.
	 *
	 * <p>
	 * State of the animations will be ANIMATION_STATUS_STARTED
	 *
	 * @throws AnimationException
	 *             on invalid state.
	 *				It could be
	 *             <UL>
	 *             		<li>ANIMATION_STATUS_NOT_CONFIGURED </li>
	 *					<li>ANIMATION_STATUS_CONFIGURED </li>
	 *					<li>ANIMATION_STATUS_ACTIVATED</li>
	 *					<li>ANIMATION_STATUS_STOPPED</li>
	 *					<li>ANIMATION_STATUS_PAUSED</li>
	 *					<li>ANIMATION_STATUS_DESTROYED </li>
	 *             </UL>.
	 *
	 */
	public void doTransitionEffect(int duration, int startAlpha, int endAlpha) throws AnimationException{
		final int status = natDoTansitionEffect(duration, startAlpha, endAlpha);

		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}


	/**
	 * Displays the initial frame of all its associated animation object.
	 * Animator can contain Parallel/Sequential/Delayed/Basic Animations.
	 *
	 * <p>
	 * State of the animations will be changed to ANIMATION_STATUS_ACTIVATED
	 * synchronously and animation will display the initial frame of the
	 * configured transition effect from the next refresh cycle. The application
	 * should listen for the
	 * {@link AnimationStatusListener#ANIMATION_STATUS_ACTIVATED} event for each
	 * animation to know when the animation really started to display the
	 * initial frame.
	 *
	 * Animation can be displayed only if the state is
	 * ANIMATION_STATUS_CONFIGURED
	 *
	 * If the animation is of type Basic animation, depends on the configured effect the first frame will be displayed.
	 * If the animation is of type Parallel animations, all the animations initial frame will be displayed.
	 * If the animation is of type Sequential animations, the first frame of the first animation will be displayed.
	 * If the animation is of type delayed animation, and if the delay is greater than '0', the animation will not be displayed.
	 *
	 * @throws AnimationException
	 *             on invalid states. It could be
	 *             <UL>
	 *             <li>ANIMATION_STATUS_DESTROYED </li> <li>
	 *             ANIMATION_STATUS_STARTED </li> <li>
	 *             ANIMATION_STATUS_NOT_CONFIGURED </li> <li>
	 *             ANIMATION_STATUS_PAUSED </li>
	 *             </UL>
	 *
	 */
	public void displayIntialFrame() throws AnimationException {
		final int status = natdisplayIntialFrame();

		if (status != 0)
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
	}

    /**
     * Method to destroy the running animation in the Animator(player) instance.
     *
     * <p> <UL>
     * <li>If the animation(objToDel) is of type composite, it will destroy all its descendant
     * animations also.</li>
     * <li>If the objToDel is not a part of the given animator, below exception would be thrown.</li>
     * <li>If the objToDel is the configured object, then its animator instance would not be destroyed.</li>
     * <li>If the objToDel is the part of the Group Animation, 
     *      then it would be removed from the list sync and not the Group Animation.</li></UL>
     *   
     * @throws AnimationException
     *             Exception could be,
     *             <UL>
     *             <li>Already animation has been destroyed.</li> 
     *             <li>Animation is not available in the Animator(Player) Instance</li>     
     *             </UL>
     *
     */

    public void destroyAnimation(AbstractAnimation objToDel) throws AnimationException {
    
        final int status = natDestroyAnimation(objToDel);

        if (status != 0)
        {
            int expId = -1;
            String retMsg = null;

            switch(status)
            {
                case AnimationException.ILLEGAL_ARGUMENT:
                {
                    expId = AnimationException.ILLEGAL_ARGUMENT;
                    retMsg = "Animation not available";
                }
                break;
                
                case AnimationException.INVALID_ANIMATION_STATE:
                default:
                {
                    expId = AnimationException.INVALID_ANIMATION_STATE;
                    retMsg = "Animation Already destroyed";
                }
                break;
            }
            
            throw new AnimationException(expId, retMsg);
        }
    }
}
//[FEATURE_ANIMAGIK_V3_END]//

