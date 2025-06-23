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
 * Every VM application has a single instance of class Runtime that allows the
 * application to interface with the environment in which the application is
 * running.
 *
 */

public class Runtime {
	/**
	 * Cause an immediate shutdown of the application. The calling method will
	 * not return.
	 *
	 * @param status
	 *            The value that gets returned to the runtime system. This value
	 *            can be used to control the application stack. If the value 0
	 *            is passed then this application is terminated and control
	 *            passed to the previous application in the application stack
	 *            (or the EPG if this is the only application). Passing any
	 *            other value will cause all applications to be terminated, the
	 *            application stack to be cleared and control returned to the
	 *            EPG.
	 * @see java.lang.System#exit(int)
	 * @see com.nds.core.CoreApp#showDocument(java.net.URL)
	 */
	public native void exit(int status);

	/**
	 * Returns the amount of free memory in the Virtual Machine. Calling the
	 * <code>gc</code> method may result in increasing the value returned by
	 * <code>freeMemory.</code>
	 *
	 * @return an approximation to the total amount of memory currently
	 *         available for future allocated objects, measured in bytes.
	 */
	public native long freeMemory();

	/**
	 * Returns the total amount of memory in the virtual machine. The value
	 * returned by this method may vary over time, depending on the host
	 * environment.
	 *
	 * @return the total amount of memory currently available for current and
	 *         future objects, measured in bytes.
	 */
	public native long totalMemory();

	/**
	 * Return approximate total size of CMM memory
	 * @deprecated For Fusion, this API is deprecated.
	 *
	 * @return    approximate total size of CMM memory
	 */
	public native long getTotalFreeCMM();

	/**
	 * Return Approximate size of largest allocatable CMM chunk
	 * @deprecated For Fusion, this API is deprecated.
	 *
	 * @return    approximate size of largest allocatable CMM chunk
	 */
	public native long getUnfragCMM();

	/**
	 * Return approximate total size of CMM Memory and 0 on failure
	 * @deprecated For Fusion, this API is deprecated.
	 *
	 * @return    approximate total size of CMM memory
	 *            0 on failure
	 */
	public native long getTotalCMM();

	/**
	 * Return approximate total free core Heap Memory and 0 on failure.
	 * For Fusion, this API is currently not implemented.
	 *
	 * @return    approximate total free core Heap CMM memory
	 *            0 on failure
	 */
	public native long getTotalFreeCoreHeap();

	/**
	 * Return Approximate size of largest allocatable Heap chunk or 0 on failure.
	 * For Fusion, this API is currently not implemented.
	 *
	 * @return    approximate size of largest allocatable Heap chunk
	 *            0 on failure
	 */
	public native long getUnfragCoreHeap();
    private static native long natGetTotalFreeGraphicsMemory();
    private static native long natGetTotalGraphicsMemory();
    private static native long natGetUnfragGraphicsMemory();

	/**
	 * Return approximate total size of free  memory that is available for Graphics.
	 * Not applicable for Fusion.
	 *
	 * @return    approximate total size of free memory that is available for Graphics
	 */
	public static long getTotalFreeGraphicsMemory()
	{
		return natGetTotalFreeGraphicsMemory() ;
	}

	/**
	 * Return approximate total size of  Memory that is available for Graphics and 0 on failure.
	 * Not applicable for Fusion.
	 *
	 * @return    approximate total size of memory available for Graphics
	 *            0 on failure
	 */
	public static long getTotalGraphicsMemory()
	{
		return natGetTotalGraphicsMemory();
	}

	/**
	 * Return Approximate size of largest allocatable memory chunk for Graphics.
	 * Not applicable for Fusion.
	 *
	 * @return    approximate size of largest allocatable memory chunk for Graphics
	 */
	public static long getUnfragGraphicsMemory()
	{
		return natGetUnfragGraphicsMemory();
	}

	/**
	 * Runs the garbage collector. Calling this method suggests that the virtual
	 * machine expend effort toward recycling unused objects in order to make
	 * the memory they currently occupy available for quick reuse. When control
	 * returns from the method call, the virtual machine has made its best
	 * effort to recycle all discarded objects.
	 * <p>
	 * The name <code>gc</code> stands for "garbage collector". The virtual
	 * machine performs this recycling process automatically as needed, in a
	 * separate thread, even if the <code>gc</code> method is not invoked
	 * explicitly.
	 * <p>
	 * The method <A HREF="../../java/lang/System.html#gc()"><CODE>System.gc()</CODE></A>
	 * is the conventional and convenient means of invoking this method.
	 *
	 */
	public native void gc();

	/**
	 * <P>
	 * Every VM application has a single instance of class <code>Runtime</code>
	 * that allows the application to interface with the environment in which
	 * the application is running. The current runtime can be obtained from the
	 * <code>getRuntime</code> method.
	 * <p>
	 * An application cannot create its own instance of this class.
	 * <P>
	 */
	public static synchronized Runtime getRuntime() {
		if (theRuntime == null) {
			theRuntime = new Runtime();
		}
		return theRuntime;
	}

	private Runtime() {
	}

	private static Runtime theRuntime = null;

	/**
	 * Enable logging of method calls. Use method call logging to trace the
	 * execution of an application. The destination of the log output is
	 * platform specific. On the Windows platform the output is sent to a file
	 * (VMEngine.log)
	 *
	 * @param on
	 *            Flag to indicate if logging should be enabled
	 */
	public static native void traceMethodCalls(boolean on);
}
