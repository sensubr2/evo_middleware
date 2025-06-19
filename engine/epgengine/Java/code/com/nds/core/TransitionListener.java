

package com.nds.core;

/**
 * Generic interface used to monitor the transition effect.
 */

public
interface TransitionListener
{
	/**
	* This flag indicates that the transition has started.
	*/
	public static final int TRANSITION_STARTED 		= 0;
	/**
	*This flag indicates that the transition has completed successfully.
	*/
	public static final int TRANSITION_COMPLETED 	= 1;
	/**
	*This flag indicates that the transition has ended due to an error.
	*/
	public static final int TRANSITION_ERROR 		=-1;

	/**
	 * Method will be triggered when the transition gets started, stopped or when any error occurs.
	 *
	 * @param status
	 * 		This status may be one of the following:
	 *			{@link com.nds.core.TransitionListener#TRANSITION_STARTED},
	 *			{@link com.nds.core.TransitionListener#TRANSITION_COMPLETED},
	 *			{@link com.nds.core.TransitionListener#TRANSITION_ERROR}
	 */
	public void transitionState(int status);
}


