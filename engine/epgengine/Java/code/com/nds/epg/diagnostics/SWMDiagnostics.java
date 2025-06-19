//[FEATURE_SWM_SUPPORT_START]//
/* ******************************************************************************
 *           Copyright        : CISCO             								*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in CISCO       						*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.diagnostics								*
 *  File Name           :  SWMDiagnostics.java                    				*
 *  Author              :  Basavant		                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface for SWM(Single Wire Multiswitch)           *
 *                      :  diagnostics parameters                               *
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.diagnostics;

public interface SWMDiagnostics {

	/**
	 * SWM detected successfully.
	 */
	static final int SWM_DETECTED = 0;

	/**
	 * SWM detection failed.
	 */
	static final int SWM_NOT_DETECTED = 1;

	/**
	 * Get SWM detection status.
	 * 
	 * @return int - possible values are {@link #SWM_DETECTED}
	 *         {@link #SWM_NOT_DETECTED}
	 */
	public abstract int getDetectionStatus();

	/**
	 * Get SWM firmware version.
	 * 
	 * @return int
	 */
	public abstract int getFirmwareVersion();

	/**
	 * Get SWM tuner registration state information.
	 * 
	 * @param tunerId
	 * @return Object of TunerStateInfo
	 * @throws IllegalArgumentException
	 *             If wrong tuner ID is passed.
	 */
	public abstract TunerStateInfo getTunerStateInfo(final int tunerId)
			throws IllegalArgumentException;
}
//[FEATURE_SWM_SUPPORT_END]//