/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Java Platform
*  Task/Module Name    :  
*  File Name           :  Runtime.java
*  Author              :  Steve Coul
*  Originated          :  ?
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   mardella  $$Date:   May 11 2005 15:17:18  $
*
******************************************************************************/

package com.nds.lang;

/**
 * The Runtime package is a parallel class to java.lang.Runtime. Application 
 * code should use the java.lang.Runtime package.
 */
public class Runtime 
{
	/** Return approximate amount of free JAVA heap memory */
	public static native int freeMemory();

	/** Return approximate total size of JAVA heap memory */
	public static native int totalMemory();

	/**
	 * Return approximate total size of CMM memory.
	 * @deprecated For Fusion, this API is deprecated.
	*/
	public static native int getTotalFreeCMM();

	/**
	 * Return Approximate size of largest allocatable CMM chunk.
	 * @deprecated For Fusion, this API is deprecated.
	*/
	public static native int getUnfragCMM();

	/** Internal VM Implementation Hook - do not use */
	public static native void markFinalizable(Object o);

	/** Internal VM Implementation Hook - do not use */
	public static native void clearFinalizable(Object o);

	/**
	 * Return approximate total size of CMM Memory and 0 on failure.
	 * @deprecated For Fusion, this API is deprecated.
	 */
	public static native int getTotalCMM();

	/** Return approximate total free core Heap Memory and 0 on failure. For Fusion, this API is currently not implemented. */
	public static native int getTotalFreeCoreHeap();

	/** Return Approximate size of largest allocatable Heap chunk or 0 on failure. For Fusion, this API is currently not implemented.*/
	public static native int getUnfragCoreHeap();

	/** 
	Enable profiling support in the VM. Calling enableProfiling(true) will cause all subsequent method calls to be
	profiled until either the VM Engine terminates or enableProfiling(false) is called. 
	If profiling has been enabled then profiling information is written to a file (VMEngine_profile.log) at the point 
	the VM terminates. Note that any previous file will be destroyed.
	Profiling support is disabled when the VM engine starts up, therefore only an application that calls this method
	will be profiled. 
	The information in the profiling file consists of a text line for each method called in the 
	following format (all times in micro seconds):<BR>
	&lt;method name&gt;,&lt;total number of times executed&gt;,&lt;total time&gt;,&lt;average time&gt;,&lt;minimum time&gt;,&lt;maximum time&gt;
	<P>Note that profiling information will only be generated in the MHDK Core PC product. Calls to this
	method in other environments will have no effect.</P>
	@param enable Turn profiling of subsequent methods on or off
	*/
	public static native void enableProfiling(boolean enable);
}

