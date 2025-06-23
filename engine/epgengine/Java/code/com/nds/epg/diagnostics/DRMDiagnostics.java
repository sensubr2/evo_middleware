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
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  DRMDiagnostics.java
 *  Author              :  Bharathi S
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.diagnostics;

import com.nds.epg.videoguard.SACStatus;

/**
 * <code>DRMDiagnostics</code> provides an interface to get the DRM (Digital
 * Rights Management) diagnostic information. This diagnostics information
 * currently gives the SAC status of the STB.
 * 
 */
public interface DRMDiagnostics {

	/**
	 * Gets the current SAC status of the STB.
	 * 
	 * @return SAC status Object<br> 
	 * {@link com.nds.epg.diagnostics.SACStatus}
	 */
	public SACStatus getSACStatus();

}
