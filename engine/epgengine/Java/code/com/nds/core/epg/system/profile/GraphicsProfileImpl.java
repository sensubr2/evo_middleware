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
 *  File Name           :  GraphicsProfileImpl.java
 *  Author              :  Shruthi H.M
 *  Originated          :
 *  Description         : Core implementation of Graphics profile
 *                        Allows user to call graphics profiling API's.
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
package com.nds.core.epg.system.profile;

import com.nds.epg.system.profile.GraphicsProfile;
import com.nds.epg.system.profile.Profile;

/**
 * <p>
 * <code>GraphicsProfileImpl</code> is an implementation of GraphicsProfile
 * interface.
 * </p>
 */
public class GraphicsProfileImpl implements GraphicsProfile {
	private static GraphicsProfileImpl instance = null;

	public static GraphicsProfileImpl getInstance() {
		if (instance == null) {
			instance = new GraphicsProfileImpl();
		}
		return instance;
	}

	/*
	 * Enable graphics profiling
	 */
	public void enable() {
		natEnableGraphicsProfiling();

	}

	/*
	 * Disable graphics profiling
	 */
	public void disable() {
		natDisableGraphicsProfiling();
	}

	/*
	 * Clear the previous graphics profiling data.
	 */
	public void clear() {
		natClearGraphicsProfilingData();
	}

	/*
	 * Print the graphics profiling data to the console.
	 */
	public void print() {
		natPrintGraphicsProfilingData();
	}

	/*
	 * Return graphics profileID
	 */
	public int getProfileID() {
		return Profile.GRAPHICS_PROFILE;
	}

	/*
	 * **************** Native functions ****************
	 */

	private static native void natEnableGraphicsProfiling();

	private static native void natDisableGraphicsProfiling();

	private static native void natClearGraphicsProfilingData();

	private static native void natPrintGraphicsProfilingData();

}