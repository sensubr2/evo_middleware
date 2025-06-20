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
 *  Project Name        :  GPRS Support on STB
 *  Task/Module Name    :  com.nds.core.epg.gprs
 *  File Name           :  GPRSDiagnosticsImpl.java
 *  Author              :  
 *  Originated          :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 ******************************************************************************/
package com.nds.core.epg.gprs;

import com.nds.epg.appbase.JNI;
import com.nds.epg.gprs.GPRSDiagnostics;
import com.nds.epg.gprs.GPRSException;

/**
 * The <code>GPRSDiagnostics</code> interface provides Application to get the
 * GPRS Module diagnostics information.
 */
public class GPRSDiagnosticsImpl implements GPRSDiagnostics {
	private int imeiNumber;

	private int swVersion;

	private int gprsModuleStatus;

	protected GPRSDiagnosticsImpl() throws GPRSException {
		int retVal = JNI.ERROR;
		retVal = natGetGPRSDiagnostics(this);
		GPRSManagerImpl.throwGPRSExceptionFromReturnStatus(retVal);
	}

	public int getIMEINumber() {
		return this.imeiNumber;
	}

	public int getGPRSSWVersion() {
		return this.swVersion;
	}

	public int getGPRSModuleStatus() {
		return this.gprsModuleStatus;
	}

	private static native int natGetGPRSDiagnostics(
			GPRSDiagnosticsImpl gprsDiagnosticsImpl);
}
