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
 *  File Name           :  SWMDiagnosticsImpl.java                    			*
 *  Author              :  Basavant		                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Impl class for SWM(Single Wire Multiswitch)  		*
 *                      :  diagnostics parameters                               *
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.diagnostics;

import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.SWMDiagnostics;
import com.nds.epg.diagnostics.TunerStateInfo;

public class SWMDiagnosticsImpl implements SWMDiagnostics {

	private int detectionStatus;
	
	private int firmwareVersion;

	public SWMDiagnosticsImpl() throws DiagnosticsException {
		if (JNI.OK != natGetSwmDiagnostics(this)){
			throw new DiagnosticsException(0);
		}
	}
	public int getDetectionStatus() {
		return detectionStatus;
	}

	public int getFirmwareVersion() {
		return firmwareVersion;
	}
	
	public TunerStateInfo getTunerStateInfo(final int tunerId)
			throws IllegalArgumentException {
		return new TunerStateInfoImpl(tunerId);
	}
	
	private static native int natGetSwmDiagnostics(SWMDiagnosticsImpl object);
}
//[FEATURE_SWM_SUPPORT_END]//