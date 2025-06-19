//[FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST_START]//

/* ***************************************************************************
 *  Copyright (c) 2015  : NDS Ltd.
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
 *  File Name           :  FrontEndDiagnostics.java
 *  Author              :  Chandrimaa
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
import com.nds.epg.diagnostics.FrontEndDiagnostics;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.transportstream.FrontEndType;

/**
 * The <code>FrontEndDiagnosticsImpl</code> interface provides methods to get
 * the Front End Diagnostics information.
 */
public class FrontEndDiagnosticsImpl implements FrontEndDiagnostics {

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.diagnostics.FrontEndDiagnostics#getFrontEndSource(int)
	 */
	public int getFrontEndSource(final int sourceConnType)
			throws DiagnosticsException {

		if (sourceConnType < SystemManager.SOURCE_CONNECTION_TYPE_HYBRID_SERVICE) {
			throw new IllegalArgumentException();
		}
		final int frontEndTypeVal = natGetFrontEndSourceType(sourceConnType);
		if (frontEndTypeVal < FrontEndType.SATELLITE) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}

		return frontEndTypeVal;
	}

	private static native int natGetFrontEndSourceType(
			final int frontEndConnType);

}
//[FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST_END]//
