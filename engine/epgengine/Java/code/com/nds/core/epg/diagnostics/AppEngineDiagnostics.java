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
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name    	:  com.nds.epg.core.diagnostics
 *  File Name           	:  AppEngineDiagnosticsImpl.java
 *  Author              		:  Raghu G
 *  Originated          	:
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.diagnostics;

import com.nds.epg.diagnostics.SoftwareDiagnostics;

/**
 * The <code>AppEngineDiagnostics</code> interface provides methods to get all
 * the AppEngine diagnostics information.
 */
public final class AppEngineDiagnostics extends SoftwareDiagnostics {

	/*
	 * Sets the Debug option for the given software component , with the details
	 * as mentioned in the <code>flag</code>
	 * 
	 * @see com.nds.epg.diagnostics.SoftwareDiagnostics#setDebug(byte, byte)
	 */
	public void setDebug(final byte componentID,final byte flag) {

	}
}