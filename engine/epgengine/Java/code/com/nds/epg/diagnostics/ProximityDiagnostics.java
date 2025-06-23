/* **************************************************************************
 *  Copyright (c) 2014  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  ProximityControl
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  ProximityDiagnostics.java
 *  Author              :  Abhoy Kumar Goyal
 *  Originated          :  
 *                         
 *  
 ******************************************************************************/
package com.nds.epg.diagnostics;

/**
 * The <code>ProximityDiagnostics</code> interface provides methods to get the
 * diagnostics information related to domain devices.
 */
public interface ProximityDiagnostics {

	/**
	 * Constant to indicate that the proximity state is DISABLED.
	 */
	public static final int PROXIMITY_STATE_DISABLED = 0;

	/**
	 * Constant to indicate that the proximity state is ENABLED.
	 */
	public static final int PROXIMITY_STATE_ENABLED = 1;

	/**
	 * This method returns the current state of proximity checks i.e. whether
	 * proximity checks are enabled or disabled.
	 * 
	 * @return proximityState, {@link #PROXIMITY_STATE_DISABLED} or
	 *         {@link #PROXIMITY_STATE_ENABLED}
	 */
	public int getState();

	/**
	 * Get the list of domain devices on which proximity checks are being
	 * performed and corresponding diagnostics information.
	 * 
	 * @return domainDeviceProximityInfoList, Array of
	 *         {@link DomainDeviceProximityInfo}
	 * @throws DiagnosticsException
	 *             when fetching list fails.
	 */
	public DomainDeviceProximityInfo[] getDomainDeviceProximityInfoList()
			throws DiagnosticsException;
}
