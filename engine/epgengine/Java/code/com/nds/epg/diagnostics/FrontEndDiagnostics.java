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

package com.nds.epg.diagnostics;

/**
 * The <code>FrontEndDiagnostics</code> interface provides methods to get the Front End
 * diagnostics information.
 */
public interface FrontEndDiagnostics {

	public static final int SOURCE_CONNECTION_TYPE_HYBRID_SERVICE    = 0;
	
	public static final int SOURCE_CONNECTION_TYPE_SI  = 1;

	/**
	 * This method is used to get Front End diagnostics information depending
	 * upon the SOURCE_CONNECTION_TYPE passed by application
	 * 
	 * Valid values :- SOURCE_CONNECTION_TYPE_HYBRID_SERVICE = 0
	 * SOURCE_CONNECTION_TYPE_SI = 1
	 * 
	 * @return FrontEndType - IP/SAT
	 * 
	 * @throws DiagnosticsException
	 *             if frontEndConnType is invalid
	 */
	public int getFrontEndSource(int sourceConnType)
			throws DiagnosticsException;

}
