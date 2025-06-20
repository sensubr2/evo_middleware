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
 *  File Name           :  GirgitConfiguration.java
 *  Author              :  Venkatag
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
 * The <code>GirgitConfiguration</code> interface provides methods to get the
 * diagnostics information related to the girgit Configuaration
 */
public interface GirgitConfiguration {
	/**
	 *	Get Girgit Project ID
	 */
	public int getGirgitProjectID();

	/**
	 *	Get Girgit Project Version
	 */
	public int getGirgitProjectVersion();


	/**
	 *	Get (Assets)Resolutions Supported by the STB
	 */
	public int getSupportedResolutions();


	/**
	 *	Get Currently applied assets Resolutions
	 */
	public int getAppliedResolution();


	/**
	 *	Get Currently applied assets language
	 */
	public String getAppliedLanguage();

}

