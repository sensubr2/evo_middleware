/*
 (c) Copyright 1999-2000  Hewlett-Packard Company. All rights reserved.

 The contents of this software are proprietary and confidential to
 the Hewlett-Packard Company. Use of this information is to be in
 accordance with the terms of the license agreement you entered
 into with Hewlett-Packard. Individuals having access to this
 software are responsible for maintaining the confidentiality of
 the content and for keeping the software secure when not in use.
 Transfer to any party is strictly forbidden other than as expressly
 permitted in writing by Hewlett-Packard Company.  Unauthorized
 transfer to or possession by any unauthorized party may be a
 criminal offense.

 HEWLETT-PACKARD MAKES NO WARRANTIES EITHER EXPRESS OR IMPLIED,
 INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT. HEWLETT-PACKARD
 SHALL NOT BE LIABLE FOR ANY DAMAGES SUFFERED BY LICENSEE AS A RESULT
 OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.

 HEWLETT-PACKARD COMPANY
 3000 Hanover St.
 Palo Alto, CA  94304
 */

package java.lang;

/**
 * 
 * Class Object is the root of the class hierarchy.
 * 
 */
public class Object {
	/**
	 * Constructs an instance of <code>Object</code>.
	 */
	public Object() {
	}

	/**
	 * Indicates whether some other object is "equal to" this one. The equals
	 * method for class Object implements the most discriminating possible
	 * equivalence relation on objects; that is, for any non-null reference
	 * values x and y, this method returns true if and only if x and y refer to
	 * the same object (x == y has the value true).
	 * <p>
	 * Note that it is generally necessary to override the hashCode method
	 * whenever this method is overridden, so as to maintain the general
	 * contract for the hashCode method, which states that equal objects must
	 * have equal hash codes.
	 * </p>
	 * 
	 * @param obj
	 *            the reference object with which to compare.
	 * @return true if this object is the same as the obj argument; false
	 *         otherwise.
	 * 
	 */
	public boolean equals(Object obj) {
		return obj == this;
	}

	/**
	 * Returns the runtime class of an object. That <tt>Class</tt> object is
	 * the object that is locked by <tt>static synchronized</tt> methods of
	 * the represented class.
	 * 
	 * @return the object of type <code>Class</code> that represents the
	 *         runtime class of the object.
	 */

	public final native Class getClass();

	/**
	 * Returns a hash code value for the object. This method is supported for
	 * the benefit of hashtables such as those provided by
	 * <code>java.util.Hashtable</code>.
	 * <p>
	 * The general contract of <code>hashCode</code> is:
	 * <ul>
	 * <li>Whenever it is invoked on the same object more than once during an
	 * execution of a Java application, the <tt>hashCode</tt> method must
	 * consistently return the same integer, provided no information used in
	 * <tt>equals</tt> comparisons on the object is modified. This integer
	 * need not remain consistent from one execution of an application to
	 * another execution of the same application.
	 * <li>If two objects are equal according to the <tt>equals(Object)</tt>
	 * 
	 * method, then calling the <code>hashCode</code> method on each of the
	 * two objects must produce the same integer result.
	 * <li>It is <em>not</em> required that if two objects are unequal
	 * according to the <A
	 * HREF="../../java/lang/Object.html#equals(java.lang.Object)"><CODE>equals(java.lang.Object)</CODE></A>
	 * method, then calling the <tt>hashCode</tt> method on each of the two
	 * objects must produce distinct integer results. However, the programmer
	 * should be aware that producing distinct integer results for unequal
	 * objects may improve the performance of hashtables.
	 * </ul>
	 * <p>
	 * 
	 * As much as is reasonably practical, the hashCode method defined by class
	 * <tt>Object</tt> does return distinct integers for distinct objects.
	 * (This is typically implemented by converting the internal address of the
	 * object into an integer, but this implementation technique is not required
	 * by the Java<font size="-2"><sup>TM</sup></font> programming
	 * language.)
	 * <P>
	 * 
	 * @return a hash code value for this object.
	 */

	public native int hashCode();

	/**
	 * Returns a string representation of the object. In general, the toString
	 * method returns a string that "textually represents" this object. The
	 * result should be a concise but informative representation that is easy
	 * for a person to read. It is recommended that all subclasses override this
	 * method.
	 * <p>
	 * The toString method for class Object returns a string consisting of the
	 * name of the class of which the object is an instance, the at-sign
	 * character `@', and the unsigned hexadecimal representation of the hash
	 * code of the object. In other words, this method returns a string equal to
	 * the value of:
	 * </p>
	 * <tr> getClass().getName() + '@' + Integer.toHexString(hashCode())</tr>
	 * 
	 * @return a string representation of the object.
	 */
	public String toString() {

		return getClass().getName() + '@' + Integer.toHexString(hashCode());

	}

	/**
	 * Wakes up a single thread that is waiting on this object's monitor. If any
	 * threads are waiting on this object, one of them is chosen to be awakened.
	 * The choice is arbitrary and occurs at the discretion of the
	 * implementation. A thread waits on an object's monitor by calling one of
	 * the <code>wait</code> methods.
	 * <p>
	 * The awakened thread will not be able to proceed until the current thread
	 * relinquishes the lock on this object. The awakened thread will compete in
	 * the usual manner with any other threads that might be actively competing
	 * to synchronize on this object; for example, the awakened thread enjoys no
	 * reliable privilege or disadvantage in being the next thread to lock this
	 * object.
	 * <p>
	 * This method should only be called by a thread that is the owner of this
	 * object's monitor. A thread becomes the owner of the object's monitor in
	 * one of three ways:
	 * <ul>
	 * <li>By executing a synchronized instance method of that object.
	 * <li>By executing the body of a <code>synchronized</code> statement
	 * that synchronizes on the object.
	 * <li>For objects of type <code>Class,</code> by executing a
	 * synchronized static method of that class.
	 * </ul>
	 * 
	 * <p>
	 * Only one thread at a time can own an object's monitor.
	 * <P>
	 * 
	 * @throws IllegalMonitorStateException
	 *             if the current thread is not the owner of this object's
	 *             monitor.
	 */
	public final native void notify();

	/**
	 * Wakes up all threads that are waiting on this object's monitor. A thread
	 * waits on an object's monitor by calling one of the <code>wait</code>
	 * methods.
	 * <p>
	 * 
	 * The awakened threads will not be able to proceed until the current thread
	 * relinquishes the lock on this object. The awakened threads will compete
	 * in the usual manner with any other threads that might be actively
	 * competing to synchronize on this object; for example, the awakened
	 * threads enjoy no reliable privilege or disadvantage in being the next
	 * thread to lock this object.
	 * <p>
	 * This method should only be called by a thread that is the owner of this
	 * object's monitor. See the <code>notify</code> method for a description
	 * of the ways in which a thread can become the owner of a monitor.
	 * <P>
	 * 
	 * @throws IllegalMonitorStateException
	 *             if the current thread is not the owner of this object's
	 *             monitor.
	 * 
	 */
	public final native void notifyAll();

	/**
	 * Causes current thread to wait until another thread invokes the <A
	 * HREF="../../java/lang/Object.html#notify()"><CODE>notify()</CODE></A>
	 * method or the <A HREF="../../java/lang/Object.html#notifyAll()"><CODE>notifyAll()</CODE></A>
	 * method for this object. In other words, this method behaves exactly as if
	 * it simply performs the call <tt>wait(0)</tt>.
	 * <p>
	 * 
	 * The current thread must own this object's monitor. The thread releases
	 * ownership of this monitor and waits until another thread notifies threads
	 * waiting on this object's monitor to wake up either through a call to the
	 * <code>notify</code> method or the <code>notifyAll</code> method. The
	 * thread then waits until it can re-obtain ownership of the monitor and
	 * resumes execution.
	 * <p>
	 * This method should only be called by a thread that is the owner of this
	 * object's monitor. See the <code>notify</code> method for a description
	 * of the ways in which a thread can become the owner of a monitor.
	 * <P>
	 * 
	 * @throws IllegalMonitorStateException
	 *             if the current thread is not the owner of the object's
	 *             monitor.
	 * @throws InterruptedException
	 *             if another thread has interrupted the current thread. The
	 *             interrupted status of the current thread is cleared when this
	 *             exception is thrown.
	 */

	public final native void wait() throws InterruptedException;

	/**
	 * Causes current thread to wait until either another thread invokes the <A
	 * HREF="../../java/lang/Object.html#notify()"><CODE>notify()</CODE></A>
	 * method or the <A HREF="../../java/lang/Object.html#notifyAll()"><CODE>notifyAll()</CODE></A>
	 * method for this object, or a specified amount of time has elapsed.
	 * <p>
	 * The current thread must own this object's monitor.
	 * <p>
	 * 
	 * @param millis
	 *            the maximum time to wait in milliseconds.
	 * @throws IllegalArgumentException
	 *             if the value of timeout is negative.
	 * @throws IllegalMonitorStateException
	 *             if the current thread is not the owner of the object's
	 *             monitor.
	 * @throws InterruptedException
	 *             if another thread has interrupted the current thread. The
	 *             interrupted status of the current thread is cleared when this
	 *             exception is thrown.
	 */
	public final native void wait(long millis) throws InterruptedException;

	/**
	 * Causes current thread to wait until another thread invokes the <A
	 * HREF="../../java/lang/Object.html#notify()"><CODE>notify()</CODE></A>
	 * method or the <A HREF="../../java/lang/Object.html#notifyAll()"><CODE>notifyAll()</CODE></A>
	 * method for this object, or some other thread interrupts the current
	 * thread, or a certain amount of real time has elapsed.
	 * <p>
	 * This method is similar to the <code>wait</code> method of one argument,
	 * but it allows finer control over the amount of time to wait for a
	 * notification before giving up. The amount of real time, measured in
	 * nanoseconds, is given by: <blockquote>
	 * 
	 * <pre>
	 * 
	 * 1000000 * timeout + nanos
	 * </pre>
	 * 
	 * </blockquote>
	 * <p>
	 * In all other respects, this method does the same thing as the method <A
	 * HREF="../../java/lang/Object.html#wait(long)"><CODE>wait(long)</CODE></A>
	 * of one argument. In particular, <tt>wait(0, 0)</tt> means the same
	 * thing as <tt>wait(0)</tt>.
	 * <p>
	 * 
	 * @param millis
	 *            the maximum time to wait in milliseconds.
	 * @param nanos
	 *            additional time, in nanoseconds range 0-999999.
	 * 
	 */
	public final native void wait(long millis, int nanos)
			throws InterruptedException;

}
