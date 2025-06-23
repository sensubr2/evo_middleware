//[FEATURE_DRM_SUPPORT_START]//
/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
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
 *  File Name           :  DRMDiagnosticsImpl.java
 *  Author              :  Bharathi
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.diagnostics;

import com.nds.core.epg.videoguard.SACStatusImpl;
import com.nds.epg.diagnostics.DRMDiagnostics;
import com.nds.epg.videoguard.SACStatus;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.appbase.JNI;

public class DRMDiagnosticsImpl implements DRMDiagnostics {

	private SACStatusImpl sacStatus;

	private static native int natGetDRMDiagnostics(DRMDiagnosticsImpl drmDiag);

	protected DRMDiagnosticsImpl() throws DiagnosticsException {
		sacStatus = new SACStatusImpl();

		if (JNI.ERROR == natGetDRMDiagnostics(this)) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
	}

	public SACStatus getSACStatus() {
		return this.sacStatus;
	}
}

//[FEATURE_DRM_SUPPORT_END]//

