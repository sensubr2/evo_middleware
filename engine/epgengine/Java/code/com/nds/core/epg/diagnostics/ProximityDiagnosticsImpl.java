//[FEATURE_PROXIMITY_SUPPORT_START]//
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
 *  Task/Module Name    :  com.nds.core.epg.diagnostics
 *  File Name           :  ProximityDiagnosticsImpl.java
 *  Author              :  Abhoy Kumar Goyal
 *  Originated          :  
 *                         
 *  
 ******************************************************************************/
package com.nds.core.epg.diagnostics;

import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.DomainDeviceProximityInfo;
import com.nds.epg.diagnostics.ProximityDiagnostics;

/**
 * The <code>ProximityDiagnostics</code> interface provides methods to get the
 * diagnostics information related to peer house hold devices.
 */
public class ProximityDiagnosticsImpl implements ProximityDiagnostics {

	private DomainDeviceProximityInfo[] domainDeviceProximityInfoList;
	private int proximityState;
	

	public ProximityDiagnosticsImpl() throws DiagnosticsException {
		proximityState = PROXIMITY_STATE_DISABLED;
		domainDeviceProximityInfoList = null;

		final int size = natGetDomainDeviceListSize();

		if (size > 0) {
			// Allocate memory for these many objects.
			domainDeviceProximityInfoList = new DomainDeviceProximityInfo[size];

			for (int count = 0; count < size; count++) {
				domainDeviceProximityInfoList[count] = new DomainDeviceProximityInfoImpl();
			}
		} else if (size == JNI.ERROR) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}

		final int retVal = natGetProximityInfo(this);
		if (retVal == JNI.ERROR) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
	}

	public int getState() {
		return proximityState;
	}

	public DomainDeviceProximityInfo[] getDomainDeviceProximityInfoList() throws DiagnosticsException {
		if (domainDeviceProximityInfoList == null) {
			throw new DiagnosticsException(DiagnosticsException.OPERATION_FAILED);
		} else {
			return domainDeviceProximityInfoList;
		}
	}
	
	public static native int natGetDomainDeviceListSize();
	public static native int natGetProximityInfo(ProximityDiagnostics proxDiagnostics);
}
//[FEATURE_PROXIMITY_SUPPORT_END]//
