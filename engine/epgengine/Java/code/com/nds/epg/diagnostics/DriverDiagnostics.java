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
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  DriverDiagnostics.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.diagnostics;

/**
 * The <code>DriverDiagnostics</code> interface provides methods to get the
 * diagnostics information related to the drivers that are in use by the box.
 */

public interface DriverDiagnostics {
	/**
	 * Get the Version of Driver
	 * 
	 * @return an object <code>VersionInfo</code> denoting the driver version of
	 *         STB
	 */
	public VersionInfo getDriverVersion();

	/**
	 * Get the Version string of Driver. This method gives an unparsed string.
	 * 
	 * @return a byte[] denoting the driver version of STB
	 */
	public byte[] getDriverVersionString();
}