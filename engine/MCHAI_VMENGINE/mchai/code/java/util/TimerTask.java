/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Krakatoa 2
 *  Task/Module Name    :  java.util
 *  File Name           :  TimerTask.java
 *  Author              :  James Wilson
 *  Originated          :  Steven Coul
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.9  $$Author:   kings  $$Date:   Feb 13 2003 09:27:58  $
 *
 ******************************************************************************/

package java.util;

/**
 * <code>TimerTask</code> objects describe task actions which can be scheduled
 * for either single or repeated delayed execution via the
 * <code>java.util.Timer</code> class.
 */
public abstract class TimerTask implements Runnable {
	/**
	 * Who owns this task?
	 */
	Timer owner;

	/**
	 * When should it run?
	 */
	long runAt;

	/**
	 * What state is it in?
	 */
	int state = VIRGINAL;

	/**
	 * This 'state' value, indicates the task has not yet been scheduled for
	 * execution.
	 */
	static final int VIRGINAL = 0;

	/**
	 * This 'state' value, indicates the task has been scheduled, but not yet
	 * executed.
	 */
	static final int READY = 1;

	/**
	 * This 'state' value, indicates the task has been executed at least once.
	 */
	static final int USED = 2;

	/**
	 * This 'state' value, indicates the task has been cancel()'d.
	 */
	static final int CANCELLED = 3;

	/**
	 * Create a new task object.
	 */
	public TimerTask() {
	}

	/**
	 * Flag this task as "cancelled". The task will never run again.
	 * 
	 * @return The return code will be <code>true</code> if the cancel
	 *         operation, stops a task from executing.
	 */
	public boolean cancel() {
		boolean result = ((state == READY) || (state == USED));
		state = CANCELLED;
		return result;
	}

	/**
	 * Runtime action of task. Must be overloaded by user derived class.
	 */
	public abstract void run();

	/**
	 * Return the millisecond-time of when the timer "should" have been
	 * executed. This may be different to the actual time, with the difference
	 * being the "drift" of this timer.
	 * 
	 * @return MS time value.
	 */
	public long scheduledExecutionTime() {
		return runAt;
	}
}
