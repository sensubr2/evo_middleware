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
 *  File Name           :  TunerDiagnostic.java
 *  Author              :  Ajith J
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
 * The <code>TunerDiagnostic</code> interface provides methods to get the Tuner
 * diagnostics information.
 */
public interface TunerDiagnostics {
	/**
	 * This method is used to get the Tuner maximum RF capability. Currently the
	 * information is supported for the FrontEndType Cable,
	 * Satellite,TERRESTRIAL. For other front end the RF capability information
	 * cannot be supported.
	 * The maximum signal strength in DB that a tuner will be able to detect.
	 *
	 * @return the maximum value of the RF signal strength capability in DB
	 * @throws DiagnosticsException
	 *             Failed to get the information. Failure cause can be due to
	 *             unsupported FrontEndType/unsupported tuner/ Driver support
	 *             not available
	 */
	public int getMaxSignalStrengthCapability() throws DiagnosticsException;

	/**
	 * This method is used to get the Tuner minimum RF capability. Currently the
	 * information is supported for the FrontEndType Cable,
	 * Satellite,TERRESTRIAL. For other front end the RF capability information
	 * cannot be supported.
	 * The minimum signal strength in DB that a tuner will be able to detect
	 *
	 * @return the minimum value of the RF signal strength capability in DB
	 * @throws DiagnosticsException
	 *             Failed to get the information. Failure cause can be due to
	 *             unsupported FrontEndType/unsupported tuner/ Driver support
	 *             not available
	 */
	public int getMinSignalStrengthCapability() throws DiagnosticsException;

}
