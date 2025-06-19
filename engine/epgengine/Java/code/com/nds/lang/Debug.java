

package com.nds.lang;

/**
 * Class to allow simple debugging output.  This allows 
 * integers, strings, and optionally longs, to be displayed without the
 * overhead of the java.io Stream classes.  Although these routines are
 * not required to do anything, they are usually very helpful in debugging.
 */
public 
class Debug 
{
	/**
	 * Print a string value.
	 *
	 * @param    s    string to be printed.
	 */
	public static native void print_str(String s);

	/**
	 * Print an integer value.
	 *
	 * @param    i    integer to be printed.
	 */
	public static native void print_int(int i);


	/**
	 * Print a long value.
	 *
	 * @param    l    long value to be printed.
	 */
	public static native void print_long(long l);

	/**
	 * Exit application.
	 */
	public static 
	void exit(int status) 
	{
		System.exit(status);
	}
}

