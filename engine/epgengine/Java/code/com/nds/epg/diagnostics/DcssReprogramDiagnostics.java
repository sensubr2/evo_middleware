/****************************************************************************
 *  Copyright (c) 2015  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  DcssReprogramDiagnostics.java
 *  Author              :  samainka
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
 * The <code>DcssReprogramDiagnostics</code> interface provides methods to get the 
 *  DCSS Reprogramming version information
 */
public interface DcssReprogramDiagnostics {

	public static final int INVALID_REPROGRAMMING_VERSION = 255;
	/**
	 * This method is used to get DCSS Reprogramming diagnostics information
	 * stored in NVRAM after a successful Reprogramming
	 * 
	 * @return Last successful Reprogramming version
	 * 
	 * @throws DiagnosticsException
	 *             if DCSS Reprogramming version is INVALID
	 */
	public int getDCSSReprogrammingVersion()
			throws DiagnosticsException;

}
