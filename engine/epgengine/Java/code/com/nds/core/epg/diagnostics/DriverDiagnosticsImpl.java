/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.diagnostics
 *  File Name           :  DriverDiagnosticsImpl.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.diagnostics;

import com.nds.epg.diagnostics.DriverDiagnostics;
import com.nds.epg.diagnostics.VersionInfo;

/**
 * The implemenatation of <code>DriverDiagnostics</code> interface provides
 * methods to get all the driver diagnostics information.
 */

public final class DriverDiagnosticsImpl implements DriverDiagnostics {

	/**
	 * Byte Array that represents the rcsId of the driver diagnostics component
	 */
	private byte[] driverVersionString;

	/**
	 * Version of the driver diagnostics component
	 */
	private VersionInfo driverVersion;

	/**
	 * Native method that gets the driver diagnostics related information
	 * 
	 * @param data
	 *            An instance of <code>DriverDiagnostics</code>
	 * @return the attributes of <code>DriverDiagnostics</code> populated
	 */
	private static native int natGetDriverDiagnostics(DriverDiagnosticsImpl data);

	public DriverDiagnosticsImpl() {
		driverVersion = new VersionInfo();
		natGetDriverDiagnostics(this);
	}

	/**
	 * Get the VersionInfo of Driver
	 * 
	 * @return an object <code>VersionInfo</code> denoting the driver
	 *         VersionInfo of STB
	 */
	public VersionInfo getDriverVersion() {
		return driverVersion;
	}

	/**
	 * Get the Version string of Driver
	 * 
	 * @return a string denoting the driver version of STB
	 */
	public byte[] getDriverVersionString() {
		return driverVersionString;
	}
}