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
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 */
public interface Animator {
	/**
	 * Returns the animation instance which is controlled/managed by the
	 * animator.
	 *
	 * @return instance of the animation
	 */
	public AbstractAnimation getAnimation();

	/**
	 * Starts all its associated animation object. Animator can contain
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
	public void start() throws AnimationException;

	/**
	 * Restarts all its associated animation object from the beginning. If a new
	 * configuration has been configured for the animations, it will be
	 * considered for computing/rendering. Animator can contain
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
	public void restart() throws AnimationException;

	/**
	 * Stops all its associated animation object. Animator can contain
	 * Parallel/Sequential/Delayed/Basic Animations.
	 *
	 * <p>
	 * State of the animations will be changed to ANIMATION_STATUS_STOP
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

	public void stop() throws AnimationException;

	/**
	 * Hides all its associated animation object.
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
	public void hide() throws AnimationException;

	/**
	 * Shows the hidden animation object.
	 *
	 * If the animation are of composite, it will show all its descendant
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
	public void show() throws AnimationException;

	/**
	 * Pause all its associated animation object.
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
	 * If the animation are composite, it will pause all its descendant
	 * animations.
	 *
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
	public void pause() throws AnimationException;

	/**
	 * Resume all its associated animation object.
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
	 * If the animation are composite, it will resume all its descendant
	 * animations which are active.
	 *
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
	public void resume() throws AnimationException;

	/**
	 * Destroy all its associated animation object.
	 *
	 * If the animation are composite, it will destroy all its descendant
	 * animations.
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
	public void destroy() throws AnimationException;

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
	public void reverse() throws AnimationException;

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
	public void doTransitionEffect(int duration, int startAlpha, int endAlpha) throws AnimationException;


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
	public void displayIntialFrame() throws AnimationException;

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
    public void destroyAnimation(AbstractAnimation objToDel) throws AnimationException;

}
//[FEATURE_ANIMAGIK_V3_END]//

