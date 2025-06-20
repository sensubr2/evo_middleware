/* ******************************************************************************
 * Copyright ? 2008: NDS Limited                                                *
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
 *  File Name           :  AnimationGroup.java      					                *
 *  Author              :                                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  AnimationGroup class for managing the animation     	*
 *                      :  Objects in a group and there Z odering.             	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:           $$Date:   Sep 20 2008 15:30:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//TODO
package com.nds.core.epg.graphics.animation;

/**
 * The <CODE>AnimationGroup</CODE> class represents a group of Animations.
 * 
 * <P>
 * The AnimationGroup provides interfaces for adding and removing animation
 * objects to a specific group. It also provides controlling interfaces for
 * synchronized operation on a group of animation objects. The controlling
 * interfaces include – Start Stop, Pause, Resume and Destroy.
 * </P>
 * 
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
 * 	public static void DoMultiFrameAnimation() {
 * 		Animation fadeAnimObj = new Animation();
 * 		Animation moveAnimObj = new Animation();
 * 		Animation zoomAnimObj = new Animation();
 * 
 * 		// Create fade cfg
 * 		FadeAnimationConfiguration fadeAnimConf = new FadeAnimationConfiguration();
 * 
 * 		// Assigning general properties
 * 		fadeAnimConf.source = new AnimationSource(imageBuffer, new Rectangle(0,
 * 				0, imageBuffer.getAbsoluteWidth(),
 * 				imageBuffer.getAbsoluteHeight()));
 * 
 * 		fadeAnimConf.duration = 300;
 * 		fadeAnimConf.startX = 100;
 * 		fadeAnimConf.startY = 100;
 * 		fadeAnimConf.width = imageBuffer.getAbsoluteWidth();
 * 		fadeAnimConf.height = imageBuffer.getAbsoluteHeight();
 * 		fadeAnimConf.retainLastFrame = true;
 * 		fadeAnimConf.loopPlay = true;
 * 		fadeAnimConf.startAlpha = 50;
 * 		fadeAnimConf.endAlpha = 255;
 * 
 * 		fadeAnimObj.configure(fadeAnimConf);
 * 
 * 		// Create move cfg
 * 		MoveAnimationConfiguration moveAnimConf = new MoveAnimationConfiguration();
 * 
 * 		// Assigning general properties
 * 		moveAnimConf.source = new AnimationSource(imageBuffer, new Rectangle(0,
 * 				0, imageBuffer.getAbsoluteWidth(),
 * 				imageBuffer.getAbsoluteHeight()));
 * 
 * 		moveAnimConf.duration = 300;
 * 		moveAnimConf.startX = 200;
 * 		moveAnimConf.startY = 200;
 * 		moveAnimConf.width = imageBuffer.getAbsoluteWidth();
 * 		moveAnimConf.height = imageBuffer.getAbsoluteHeight();
 * 		moveAnimConf.retainLastFrame = true;
 * 		moveAnimConf.loopPlay = true;
 * 		moveAnimConf.endX = 300;
 * 		moveAnimConf.endY = 300;
 * 
 * 		moveAnimObj.configure(moveAnimConf);
 * 
 * 		// Create Zoom cfg
 * 		ZoomAnimationConfiguration zoomAnimConf = new ZoomAnimationConfiguration();
 * 		moveAnimConf.duration = 300;
 * 		moveAnimConf.startX = 300;
 * 		moveAnimConf.startY = 300;
 * 		moveAnimConf.width = imageBuffer.getAbsoluteWidth();
 * 		moveAnimConf.height = imageBuffer.getAbsoluteHeight();
 * 		moveAnimConf.retainLastFrame = true;
 * 		moveAnimConf.loopPlay = true;
 * 
 * 		zoomAnimConf.anchorPoint = ZoomAnimationConfiguration.ANCHOR_POINT_CENTER;
 * 		zoomAnimConf.targetWidth = moveAnimConf.width + 100;
 * 		zoomAnimConf.targetHeight = moveAnimConf.height + 100;
 * 
 * 		// Assigning general properties
 * 		zoomAnimConf.source = new AnimationSource(imageBuffer, new Rectangle(0,
 * 				0, imageBuffer.getAbsoluteWidth(),
 * 				imageBuffer.getAbsoluteHeight()));
 * 		zoomAnimObj.configure(moveAnimConf);
 * 
 * 		AnimationGroup aniGroup = new AnimationGroup();
 * 
 * 		aniGroup.add(fadeAnimObj);
 * 		aniGroup.add(moveAnimObj);
 * 		aniGroup.add(zoomAnimObj);
 * 
 * 		// Do a synchronized start
 * 		aniGroup.start();
 * 
 * 		// Install the animation status listener
 * 		Animation.installAnimationStatusListener(this,
 * 				AnimationStatusListener.ANIMATION_STATUS_STOPPED
 * 						| AnimationStatusListener.ANIMATION_STATUS_DESTROYED);
 * 
 * 	}
 * 
 * 	public void animationStatusChanged(Animation animObj, short status) {
 * 		switch (status) {
 * 		case AnimationStatusListener.ANIMATION_STATUS_STOPPED:
 * 
 * 			// Destroy the animation, to free resources
 * 			animObj.destroy();
 * 			break;
 * 		default:
 * 			break;
 * 		}
 * 	}
 * }
 * 
 * </PRE>
 */
public class AnimationGroup {
	/**
	 * <P>
	 * The groupId which can will help to manage the groups more efficiently
	 * </P>
	 */
	private int groupID = 0;

	private native int natCreateAnimationGroup(AnimationGroup animationGrp);

	private native int natAddAnimation(int groupID, Animation animationObj);

	private native int natgetCount(int groupID, Integer animationCount);

	private native int natRemoveAllAnimation(int groupID);

	private native int natRemoveAnimation(int groupID, Animation animationObj);

	private native int natSetGroupZIndex(int groupID, int index);

	private native int natSendToBack(int groupID);

	private native int natBringToFront(int groupID);

	private native int natStartAnimation(int groupID);

	private native int natStopAnimation(int groupID);

	private native int natPauseAnimation(int groupID);

	private native int natResumeAnimation(int groupID);

	private native int natDestroyAnimation(int groupID);

	private native int natDisposeGroup(AnimationGroup animationGrp);

	private native int natHideAnimation(int groupID);

	private native int natShowAnimation(int groupID);

	/**
	 * Adds the animation object at the end of the group. The z-order of the
	 * animation will follow the order in which the animation is added to the
	 * group. The application can override the default z-ordering by explicitly
	 * setting a z-index using {@link AnimationGroup#setZindex}
	 * 
	 * @param animationObj
	 *            The animation object which will be added to the group.
	 * 
	 * @return true if the add is successful, otherwise returns false.
	 */
	public void add(final Animation animationObj) throws AnimationException {
		int status = 0;
		if (animationObj != null) {
			status = natAddAnimation(this.groupID, animationObj);
		} else {
			throw new AnimationException(AnimationException.ILLEGAL_ARGUMENT,
					"Invalid Animation Object");
		}

		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * To get the number of animations in the group.
	 * 
	 * @return count of animations in the group.
	 */
	public int getCount() throws AnimationException {
		final Integer animationCount = new Integer(0);
		final int status = natgetCount(this.groupID, animationCount);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}

		return animationCount.intValue();
	}

	/**
	 * Removes all the animations in the group.
	 * 
	 */
	public void removeAll() throws AnimationException {
		final int status = natRemoveAllAnimation(this.groupID);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Removes the specified animation from the group.
	 * 
	 * @param animationObj
	 *            The animation object which needs to be removed from the group.
	 * 
	 */
	public void remove(final Animation animationObj) throws AnimationException {
		final int status = natRemoveAnimation(this.groupID, animationObj);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Sets the Z-Index of the group, i.e the order where the Group will be
	 * placed in while rendering, relative to other groups.
	 * 
	 * @param index
	 *            The Z-index for the group to be set
	 * 
	 */
	public void setZindex(final int index) throws AnimationException {
		final int status = natSetGroupZIndex(this.groupID, index);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Send the Group towards the back in rendering order w.r.t all other
	 * groups.
	 */
	public void sendToBack() throws AnimationException {
		final int status = natSendToBack(this.groupID);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Brings the Group towards the Front in rendering order w.r.t. all other
	 * groups.
	 */
	public void bringToFront() throws AnimationException {
		final int status = natBringToFront(this.groupID);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Starts all the animations in the group.
	 * 
	 * @return
	 */
	public void start() throws AnimationException {
		final int status = natStartAnimation(this.groupID);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Stops all the animations in the group.
	 * 
	 * <p>
	 * The behavior of the animation after stopping depends on the individual
	 * animation configuration. The animation may retain the last frame on
	 * screen by specifying the {@link AnimationConfiguration#retainLastFrame}
	 * flag.
	 * </p>
	 * 
	 * @return
	 */
	public void stop() throws AnimationException {
		final int status = natStopAnimation(this.groupID);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Pause all the animations in the group.
	 * 
	 * <p>
	 * The {@link AnimationGroup#resume()} method can be called to resume all
	 * the animation in the group.
	 * </p>
	 * 
	 * @return
	 */
	public void pause() throws AnimationException {
		final int status = natPauseAnimation(this.groupID);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Resumes all the animations in the group if they are in Pause state.
	 * 
	 * @return
	 */
	public void resume() throws AnimationException {
		final int status = natResumeAnimation(this.groupID);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Destroys all the animations in the group.
	 * 
	 * The animations are removed from the group, and destroyed.
	 * 
	 * @return
	 */
	public void destroy() throws AnimationException {
		final int status = natDestroyAnimation(this.groupID);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * All the animations associated with this group are removed. Note that
	 * animations are not destroyed, they will exist as ungrouped animation.
	 * 
	 * The group is destroyed, and it is not available for further operations.
	 * 
	 * @return
	 */
	public void disposeGroup() throws AnimationException {
		final int status = natDisposeGroup(this);
		if (status == 0) {
			groupID = 0xFFFFFFFF;
		} else {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Hides all the animations in the group.
	 * 
	 * @return
	 */
	public void hide() throws AnimationException {
		final int status = natHideAnimation(this.groupID);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	/**
	 * Shows all the animations in the group.
	 * 
	 * @return
	 */
	public void show() throws AnimationException {
		final int status = natShowAnimation(this.groupID);
		if (status != 0) {
			throw new AnimationException(
					AnimationException.INVALID_ANIMATION_STATE);
		}
	}

	public AnimationGroup() {
		// Default constructor
		natCreateAnimationGroup(this);
	}

}
