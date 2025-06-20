package com.nds.epg.appbase;

/**
 * Contains Constants such as return codes of native functions which must match
 * those defined in jni.h
 */
public interface JNI {

	/**
	 * Return code of native functions. native function returned true.
	 */
	public static final int TRUE = 1;

	/**
	 * Return code of native functions. native function returned false.
	 */
	public static final int FALSE = 0;

	/**
	 * Return code of native functions. native function returned with successful
	 * operation.
	 */
	public static final int OK = 0;

	/**
	 * Return code of native functions. native function returned with an error.
	 */
	public static final int ERROR = -1;

	/**
	 * Return code of native functions. native function returned with an Invalid parameter.
	 */
	public static final int PARAM_ERROR = -2;
}
