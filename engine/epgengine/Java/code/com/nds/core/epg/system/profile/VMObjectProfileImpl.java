/* ****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.system.profile
 *  File Name           :  VMObjectProfileImpl.java
 *  Author              :  Shivesh Gupta
 *  Originated          :
 *  Description         : Implementation of VM Object profile
 *                        Allows user to call VM object profiling API's.
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
package com.nds.core.epg.system.profile;

import com.nds.epg.system.profile.VMObjectProfile;
import com.nds.epg.system.profile.Profile;

/**
 * <p>
 * <code>VMObjectProfileImpl</code> is an implementation of VMObjectProfile
 * interface.
 * </p>
 */
public class VMObjectProfileImpl implements VMObjectProfile {
	private static VMObjectProfileImpl instance = null;

	protected VMObjectProfileImpl(){
		/* Default constructor */
	}
	public static VMObjectProfileImpl getInstance() {
		if (instance == null) {
			instance = new VMObjectProfileImpl();
		}
		return instance;
	}

	/*
	 * Enable VMObject profiling
	 */
	public void enable() {
		natEnableVMObjectProfiling();
	}

	/*
	 * Disable VMObject profiling
	 */
	public void disable() {
		natDisableVMObjectProfiling();
	}

	/*
	 * Clear the previous VMObject profiling data.
	 */
	public void clear() {
		natClearVMObjectProfilingData();
	}

	/*
	 * Print the VMObject profiling data to the console.
	 */
	public void print() {
		natPrintVMObjectProfilingData();
	}

	public void printAll() {
		natPrintAllVMObjectProfilingData();
	}
	
	public long getMCHAITotalSize() {
		return natGetMCHAITotalSize();
	}
	
	/*
	 * Return VMObject profileID
	 */
	public int getProfileID() {
		return Profile.VM_OBJECT_PROFILE;
	}

	/*
	 * **************** Native functions ****************
	 */

	private static native void natEnableVMObjectProfiling();

	private static native void natDisableVMObjectProfiling();

	private static native void natClearVMObjectProfilingData();

	private static native void natPrintVMObjectProfilingData();
	
	private static native void natPrintAllVMObjectProfilingData();
	
	private static native long natGetMCHAITotalSize();

}
