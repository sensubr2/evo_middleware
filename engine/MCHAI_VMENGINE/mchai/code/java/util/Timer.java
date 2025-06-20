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
*  File Name           :  Timer.java
*  Author              :  James Wilson
*  Originated          :  Steven Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   CoulS  $$Date:   Nov 25 2002 09:43:46  $
*
******************************************************************************/

package java.util;

/* internal note : setTimeout takes int (Java int is signed, so 31 bits)...
    limits max duration to about 24 days.. */

/**
 * Class to create one-shot and repeating timer callbacks in Java.
 *
 * <p>Note that unlike "standard" Java implementations, timers on the
 * NDS platform are not created using a background manager thread.</p>
 *
 * <h3>Timer Resolution</h3>
 * <p>Timer values are specified in milliseconds. These values are
 * rounded against the timer granualrity in the native platform. Currently
 * this is 50ms. </P>
 *
 * <h3>Daemon Timers</h3>
 * <p>All timers within the NDS Engine are non-daemon. This means that the
 * application will terminated when the main thread performs an exit operation
 * regardless of what timers exist.</p>
 *
 * <h3>Fixed delay Vs Fixed rate</h3>
 * <p>Allthough both API's are specified within this class, the Vm engine actually
 * implements all timers in the same manner, which is similar to fixed-delay mode.</p>
 */
public class Timer
{

	/*ULive00779490 */
    private static native void natAddListener(TimerListener listener);
    private static native void natSetTimeout(int milliseconds);

	class TimerEntry
	{
		TimerEntry	previous;
		TimerEntry	next;
		TimerTask	task;
		boolean		reload;
		long		reloadValue;
	};

    class TimerListener
	{

        private
		void timerWentOff(long currentTime)
        {
            /* Called "magically" by native code. This method must be
               the first method defined in this class */

		    TimerEntry entry = list;
            TimerEntry next_entry;
            int newTimeoutValue = Integer.MAX_VALUE;

		    while ( entry != null )
		    {

				// take note of the next entry in the list in case this entry
                // is killed.
                next_entry = entry.next;

				/* Kill entry if flagged for cancel */
				if ( entry.task.state == TimerTask.CANCELLED )
				{
					killEntry( entry );
				} else {

					/* Okay, task is active ..... */

					long runAtTime = entry.task.runAt;

					if (runAtTime <= currentTime)
					{
						// fire time has arrived (or passed), so fire timer
						entry.task.run();
						if ( entry.task.state != TimerTask.CANCELLED )
						{
							entry.task.state = TimerTask.USED;	/* Flag as executed */
						}
						if (entry.reload)
						{
							entry.task.runAt = entry.reloadValue + currentTime;
							if (entry.reloadValue < newTimeoutValue)
							{
								newTimeoutValue = (int)entry.reloadValue;
							}
						}
						else
						{
							killEntry(entry);
						}
					}
					else
	 				{
						// fire time has not arrived for this timer yet, just decrement the timeout.
						// runAtTime is therefore currently in the future
						entry.task.runAt = currentTime + (runAtTime - currentTime);
						if ((entry.task.runAt - currentTime) < newTimeoutValue)
						{
							newTimeoutValue = (int)(entry.task.runAt - currentTime);
						}
					}
				}
                entry = next_entry;
		    }
            if (newTimeoutValue != Integer.MAX_VALUE)
            {
                natSetTimeout(newTimeoutValue);
            }
        }

        protected TimerListener()
        {
            // prevent the timerWentOff() method from being pruned
		    if ( this == null )
		    {
			    timerWentOff(0);
		    }
        }
    }

    private static
	TimerListener	tl		=	null;		/* holder for the scheduler object */

	private static
	TimerEntry		list	=	null;		/* Global Task list */

	private
	boolean			timerCancelled	=	false;	/* Set when 'this' Timer() has been cancelled */

	private
	void addEntry( TimerEntry entry )
	{

		/* Generic parameter and state verification
		   You cannot add a task to a cancelled timer, you cannot add the same task
		   more than once, negative execution times are not-valid, and any timer
		   reload period must be > 0 */

		if ( ( entry.task.state != TimerTask.VIRGINAL ) || ( timerCancelled ) )
		{
			throw new IllegalStateException("TimerTask already scheduled or cancelled");
		}

		if ( entry.task.runAt < 0 )
		{
			throw new IllegalArgumentException("TimerTask Illegal Execution time");
		}

		if ( ( entry.reload == true ) && ( entry.reloadValue <= 0 ) )
		{
			throw new IllegalArgumentException("TimerTask reload period is not +ve");
		}

        /* --- add entry to head of linked list --- */


		/* Create and register the scheduler object if required */

        if (tl == null)
        {
            tl = new TimerListener();
            natAddListener(tl);
        }

		/* Fill in the task entry information, owner, list pointers and state */

		entry.task.owner = this;
		entry.next = list;
		entry.previous = null;
		entry.task.state		=	TimerTask.READY;

		/* Drop new entry onto global list head */
		if ( list != null )
        {
            list.previous = entry;
        }
        else
        {
            // first timer
            natSetTimeout((int)(entry.task.runAt - System.currentTimeMillis()));
        }
        com.nds.lang.Persistent.clearPersistent(list);
		list = entry;
        com.nds.lang.Persistent.setPersistent(list);
	}

	private
	void killEntry( TimerEntry entry )
	{
		if ( entry != null )
		{
			if ( entry.previous != null ) entry.previous.next = entry.next;
			if ( entry.next != null ) entry.next.previous = entry.previous;
			if ( entry == list )
            {
                // removing 1st item in list, so move list head
		        com.nds.lang.Persistent.clearPersistent(list);	/* :-) */
                list = entry.next;
		        com.nds.lang.Persistent.setPersistent(list);
            }
			entry.previous = null;
			entry.next = null;
		}
	}

	/* *********************************************** */

	/**
	 * Creates a new timer. The associated thread does not run as a
	 * daemon. (The isDaemon flag is ignored in this implementation).
	 */
	public
	Timer( boolean isDaemon )
	{
		timerCancelled	=	false;
	}

	/**
	 * Creates a new timer. The associated thread does not run as a daemon.
	 */
	public
	Timer()
	{
		timerCancelled	=	false;
	}

	/**
	 * Kill this timer, discard any currently scheduled tasks.
	 * Note that this will not affect the current (if any) callback.
	 * <p>Once a timer has been terminated, no more tasks may be scheduled on it,
	 * and the timer object itself becomes subject to garbage collection, and
	 * will remove any references to <code>TimerTask</code> objects.
	 * <p>Note that calling this method from within the run method of a timer
	 * task that was invoked by this timer absolutely guarantees that the ongoing
	 * task execution is the last task execution that will ever be performed by this timer.
	 * <p>This method may be called repeatedly, repeated calls have no effect.
	 */
	public
	void cancel()
	{
		timerCancelled	=	true;

		/* Walk global list, immediately remove (kill) any entry which is owned by
		   'this' Timer. */

		TimerEntry t = list;
		TimerEntry n = null;
		while ( t != null )
		{
			n = t.next;
			if ( t.task.owner == this ) killEntry( t );
			t = n;
		}
	}

	/**
	 * Cancels all the registered timers
	 */
	public
	static void cancelAllTimers()
	{
		TimerEntry t = list;
		TimerEntry n = null;
		while ( t != null )
		{
			n = t.next;
			t.task.owner.killEntry( t );
			t = n;
		}

		list = null;
		tl = null;
		natAddListener(null);
	}


	/**
	 * Schedules the specified task for execution, once, at the specified time.
	 * If the time is in the past, the task is scheduled for immediate execution.
	 *
	 * @param	task		Task to schedule.
	 * @param	time		Time to run at.
	 *
	 * @throws	IllegalArgumentException if the delay is negative, or the calculated
	 *									 Ms execution time is negative.
	 * @throws	IllegalStateException if the task has already been scheduled, has been
	 *								  cancelled, or the timer itself is being cancelled.
	 */
	public
	void schedule( TimerTask task, Date time )
	{
		TimerEntry timer = new TimerEntry();
		timer.task = task;
		timer.task.runAt = time.getTime();
		timer.reload = false;
		addEntry( timer );
	}

	/**
	 * Schedules the specified task for repeated execution after a given time.
	 * If the time is in the past, the task is scheduled for immediate execution.
	 *
	 * @param	task		Task to schedule.
	 * @param	firstTime	Time to start execution timer task.
	 * @param	period		Ms delay between executions.
	 *
	 * @throws	IllegalArgumentException if the delay is negative, or the calculated
	 *									 Ms execution time is negative.
	 * @throws	IllegalStateException if the task has already been scheduled, has been
	 *								  cancelled, or the timer itself is being cancelled.
	 */
	public
	void schedule( TimerTask task, Date firstTime, long period )
	{
		TimerEntry timer = new TimerEntry();
		timer.task = task;
		timer.task.runAt = firstTime.getTime();
		timer.reload = true;
		timer.reloadValue = period;
		addEntry( timer );
	}

	/**
	 * Schedules the specified task for execution, once, after a given delay from
	 * the current time.
	 *
	 * @param	task		Task to schedule.
	 * @param	delay		Ms from "now" when the timer task should be run.
	 *
	 * @throws	IllegalArgumentException if the delay is negative, or the calculated
	 *									 Ms execution time is negative.
	 * @throws	IllegalStateException if the task has already been scheduled, has been
	 *								  cancelled, or the timer itself is being cancelled.
	 */
	public
	void schedule( TimerTask task, long delay )
	{
		if ( delay < 0 )	/* No negative delays */
		{
			throw new IllegalArgumentException("TimerTask -ve delay in schedule");
		}

		TimerEntry timer = new TimerEntry();
		timer.task = task;
		timer.task.runAt = System.currentTimeMillis() + delay;
		timer.reload = false;
		addEntry( timer );
	}

	/**
	 * Schedules the specified task for repeated execution after Ms delay from "now".
	 *
	 * @param	task		Task to schedule.
	 * @param	delay		Ms from "now" when the timer task should be first executed.
	 * @param	period		Ms delay between executions.
	 *
	 * @throws	IllegalArgumentException if the delay is negative, or the calculated
	 *									 Ms execution time is negative.
	 * @throws	IllegalStateException if the task has already been scheduled, has been
	 *								  cancelled, or the timer itself is being cancelled.
	 */
	public
	void schedule( TimerTask task, long delay, long period )
	{
		if ( delay < 0 )	/* No negative delays */
		{
			throw new IllegalArgumentException("TimerTask -ve delay in schedule");
		}

		TimerEntry timer = new TimerEntry();
		timer.task = task;
		timer.task.runAt = System.currentTimeMillis() + delay;
		timer.reload = true;
		timer.reloadValue = period;
		addEntry( timer );
	}

	/**
	 * Maps to <code>schedule()</code> method with the same signature. There are
	 * no differences in this platform between fixed-rate and fixed-delay.
	 */
	public
	void scheduleAtFixedRate( TimerTask task, Date firstTime, long period )
	{
		TimerEntry timer = new TimerEntry();
		timer.task = task;
		timer.task.runAt = firstTime.getTime();
		timer.reload = true;
		timer.reloadValue = period;
		addEntry( timer );
	}

	/**
	 * Maps to <code>schedule()</code> method with the same signature. There are
	 * no differences in this platform between fixed-rate and fixed-delay.
	 */
	public
	void scheduleAtFixedRate( TimerTask task, long delay, long period )
	{
		if ( delay < 0 )	/* No negative delays */
		{
			throw new IllegalArgumentException("TimerTask -ve delay in schedule");
		}

		TimerEntry timer = new TimerEntry();
		timer.task = task;
		timer.task.runAt = System.currentTimeMillis() + delay;
		timer.reload = true;
		timer.reloadValue = period;
		addEntry( timer );
	}

}

