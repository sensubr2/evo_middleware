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
 *  Task/Module Name    	:  com.nds.epg.diagnostics
 *  File Name           	:  VMEngineDiagnostics.java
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
 * The <code>VMEngineDiagnostics</code> interface provides methods to get all
 * the VM Engine software diagnostics related information
 */

public final class VMEngineDiagnostics extends SoftwareDiagnostics {

	/**
	 * This method is used to set the debug options for the
	 * <code>VMEngineDiagnostics</code> software component.
	 * 
	 * @see com.nds.epg.diagnostics.SoftwareDiagnostics#setDebug(byte, byte)
	 */
	public void setDebug(final byte componentID, final byte flag) {

	}
}
