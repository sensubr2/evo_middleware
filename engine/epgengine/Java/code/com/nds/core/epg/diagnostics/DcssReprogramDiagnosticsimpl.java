//[FEATURE_DCSS_REPROGRAMMING_START]//

/* ***************************************************************************
 *  Copyright (c) 2015  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia India Pvt. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  DcssReprogramDiagnosticsimpl.java
 *  Author              :  samainka
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.diagnostics;

import com.nds.epg.diagnostics.DcssReprogramDiagnostics;
import com.nds.epg.diagnostics.DiagnosticsException;

/**
 * The <code>DcssReprogramDiagnosticsimpl</code> class provides methods to get the 
 *  DCSS Reprogramming version information
 */
public class DcssReprogramDiagnosticsimpl implements DcssReprogramDiagnostics {

	/**
	 * This method is used to get DCSS Reprogramming diagnostics information
	 * stored in NVRAM after a successful Reprogramming
	 * 
	 * @return Last successful Reprogramming version
	 * 
	 * @throws DiagnosticsException
	 *             if DCSS Reprogramming version is INVALID
	 */
	public int getDCSSReprogrammingVersion() throws DiagnosticsException {

		final int reprogramVersion = natGetLastSuccessfullStageVersion();

		if (reprogramVersion == INVALID_REPROGRAMMING_VERSION) {
			throw new DiagnosticsException(DiagnosticsException.OPERATION_FAILED);
		}
		
		return reprogramVersion;
	}
	
	private static native int natGetLastSuccessfullStageVersion();

}
//[FEATURE_DCSS_REPROGRAMMING_END]//
