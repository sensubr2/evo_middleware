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
 *  File Name           :  TunerDiagnosticImpl.java
 *  Author              :  Ajith J
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.diagnostics;

import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.TunerDiagnostics;

/**
 * The <code>TunerDiagnostic</code> interface provides methods to get the Tuner
 * diagnostics information.
 */
public class TunerDiagnosticsImpl implements TunerDiagnostics {

	private int maxSignalStrengthCapability;

	private int minSignalStrengthCapability;

	private byte frontEndType;

	private byte tunerID;

	public TunerDiagnosticsImpl(final byte frontEndType, final byte tunerID) {
		this.tunerID = tunerID;
		this.frontEndType = frontEndType;
		this.maxSignalStrengthCapability = -1;
		this.minSignalStrengthCapability = -1;
		natGetTunerDiagnostics(this);
	}

	/**
	 * This method is used to get the Tuner maximum RF capability. Currently the
	 * information is supported for the FrontEndType Cable,
	 * Satellite,TERRESTRIAL. For other front end the RF capability information
	 * cannot be supported.
	 * 
	 * @return the minimum value of the RF signal strength capability
	 * @throws DiagnosticsException
	 *             Failed to get the information. Failure cause can be
	 *             unsupported FrontEndType/unsupported tuner/ Driver support
	 *             not available
	 */
	public int getMaxSignalStrengthCapability() throws DiagnosticsException {
		if (maxSignalStrengthCapability < 0) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
		return maxSignalStrengthCapability;
	}

	/**
	 * This method is used to get the Tuner minimum RF capability. Currently the
	 * information is supported for the FrontEndType Cable,
	 * Satellite,TERRESTRIAL. For other front end the RF capability information
	 * cannot be supported.
	 * 
	 * @return the minimum value of the RF signal strength capability
	 * @throws DiagnosticsException
	 *             Failed to get the information. Failure cause can be
	 *             unsupported FrontEndType/unsupported tuner/ Driver support
	 *             not available
	 */
	public int getMinSignalStrengthCapability() throws DiagnosticsException {
		if (minSignalStrengthCapability < 0) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
		return minSignalStrengthCapability;
	}

	private static native int natGetTunerDiagnostics(
			TunerDiagnosticsImpl thisObject);
}
