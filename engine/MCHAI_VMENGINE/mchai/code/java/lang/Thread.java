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
*  Task/Module Name    :  java.lang.Thread object implementation
*  File Name           :  Thread.java
*  Author              :  Steve Coul
*  Originated          :  uchai source.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   CoulS  $$Date:   Nov 25 2002 09:27:18  $
*
******************************************************************************/

package java.lang;

/**
 * This class represents a running thread on the virtual machine queue. Currently
 * there can only be a single thread ( the application thread ) defined, therefore
 * only queries on the current thread should be called on this object, attempting
 * to register/create new threads will fail.
 */
public class Thread implements Runnable {
	/**
	 * The minimum priority that a thread can have.
	 */
	public static final int MIN_PRIORITY	= 1;
	/**
	 * The default priority that a thread can have.
	 */
	public static final int NORM_PRIORITY	= 5;
	/**
	 * The maximum priority that is assigned to a thread.
	 */
	public static final int MAX_PRIORITY	= 10;

    private static final int _CREATED		= 0x1;
    private static final int _RUNNING		= 0x2;
    private static final int _DEAD			= 0x4; 
 
    private int			_state;
    private int			_priority = 5;
    private Runnable	_runnable;
    private int			_my_id;
    private String		_name;
    private static int	next_thread_id;

    private native static boolean mainActive();
    private native static boolean isThreadMain (Thread t);

	/**
	 * Allocates a new Thread object. This constructor has the same effect as
	 * Thread(null, null, gname), where gname is a newly generated name.
	 * Automatically generated names are of the form "Thread-"+n, where n is an
	 * integer.
	 */
	public Thread() {
		this(null);
	}

	/**
	 * Allocates a new Thread object. This constructor has the same effect as
	 * Thread(null, runnable, gname), where gname is a newly generated name.
	 * Automatically generated names are of the form "Thread-"+n, where n is an
	 * integer.
	 * 
	 * @param runnable
	 *            the object whose run method is called.
	 */
	public Thread(Runnable runnable) {
		this(runnable, "");
	}

	/**
	 * Allocates a new Thread object. This constructor has the same effect as
	 * Thread(null, runnable, name).
	 * 
	 * @param runnable
	 *            the object whose run method is called.
	 * @param name
	 *            the name of the new thread.
	 */
	public Thread(Runnable runnable, String name) {
		_name = name;
		_runnable = runnable;
		_state = _CREATED;

		if (isThreadMain(this)) {
			_my_id = 0;
			next_thread_id = 0; // Mala (NDS:) As it gets incr in the
								// get_next_id()
		} else {
			_my_id = get_next_id();
		}
	}

	/**
	 * Gets the thread name.
	 * 
	 * @return this thread's name.
	 */
	public String getName() {
		return _name;
	}

	/**
	 * Gets the thread ID
	 * 
	 * @return this thread's ID.
	 */
	public int getId() {
		return _my_id;
	}

	private void run_stub() {

		run();

		synchronized (this) {
			_state = _DEAD;

			/* notify threads waiting to join */
			this.notifyAll();
		}

	}

	public void run() {
		if (_runnable != null)
			_runnable.run();
	}

	/**
	 * Returns a reference to the currently executing thread object.
	 * 
	 * @return the currently executing thread.
	 */
	public native static Thread currentThread();

	/**
	 * Returns this thread's priority.
	 * 
	 * @return this thread's priority.
	 */
	public final synchronized int getPriority() {
		return _priority;
	}

	/**
	 * Changes the priority of this thread.
	 * 
	 * First the checkAccess method of this thread is called with no arguments.
	 * This may result in throwing a SecurityException.
	 * 
	 * Otherwise, the priority of this thread is set to the smaller of the
	 * specified newPriority and the maximum permitted priority of the thread's
	 * thread group.
	 * 
	 * @param newPriority
	 *            priority to set this thread to
	 */
	public final synchronized void setPriority(int newPriority) {
		if ((newPriority < MIN_PRIORITY) || (newPriority > MAX_PRIORITY)) {
			throw new IllegalArgumentException();
		}

		_priority = newPriority;
		thread_set_priority(_priority);
	}

	/**
	 * Tests if this thread is alive. A thread is alive if it has been started
	 * and has not yet died.
	 * 
	 * @return <code>true</code> if this thread is alive; <code>false</code>
	 *         otherwise.
	 */
	public final synchronized boolean isAlive() {
		return (_state == _RUNNING);
	}

	/**
	 * Returns the number of active threads in the current thread's thread
	 * group.
	 * 
	 * @return the number of active threads in the current thread's thread
	 *         group.
	 */

	public static native int activeCount();

	/**
	 * Causes this thread to begin execution; the Java Virtual Machine calls the
	 * run method of this thread. The result is that two threads are running
	 * concurrently: the current thread (which returns from the call to the
	 * start method) and the other thread (which executes its run method).
	 * 
	 * @throws IllegalThreadStateException
	 *             if the thread was already started.
	 */
	public void start() {
		synchronized (this) {
			if (_state != _CREATED)
				throw new IllegalThreadStateException();

			_state = _RUNNING;
		}

		if (!thread_start(_priority)) {
			_state = _DEAD;
		}
	}

	/**
	 * Waits at most millis milliseconds for this thread to die. A timeout of 0
	 * means to wait forever.
	 * 
	 * @param millis
	 *            the time to wait in milliseconds.
	 * @throws InterruptedException
	 *             if another thread has interrupted the current thread. The
	 *             interrupted status of the current thread is cleared when this
	 *             exception is thrown.
	 * 
	 */
	public synchronized final void join() throws InterruptedException {

		if (_state == _CREATED)
			return;

		while (_state != _DEAD) {
			// Can't use Object.wait() because this isn't
			// available in certain configurations
			com.nds.lang.Thread.wait(this, 0, 0);
		}

	}

	/**
	 * Causes the currently executing thread object to temporarily pause and
	 * allow other threads to execute.
	 */
	public static native void yield();

	/**
	 * Causes the currently executing thread to sleep (temporarily cease
	 * execution) for the specified number of milliseconds. The thread does not
	 * lose ownership of any monitors.
	 * 
	 * @param millis
	 *            the length of time to sleep in milliseconds.
	 * @throws InterruptedException
	 *             if another thread has interrupted the current thread. The
	 *             interrupted status of the current thread is cleared when this
	 *             exception is thrown.
	 */

	public static native void sleep(long millis) throws InterruptedException;

	/**
	 * Returns the Thread details in <code>String</code> format.
	 * @return the description of this Thread.
	 * 
	 */
	public String toString() {
		return "Thread" + _my_id + "-" + "_priority";
    }

    private native boolean thread_start(int pri);
    private native void thread_set_priority(int pri);

	private synchronized static int get_next_id() {
		return next_thread_id++;
	}
}

