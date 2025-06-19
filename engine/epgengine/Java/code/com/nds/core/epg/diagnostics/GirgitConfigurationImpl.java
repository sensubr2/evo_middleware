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
 *  File Name           :  GirgitConfigurationImpl.java
 *  Author              :  Venkatag
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

//[FEATURE_GIRGIT_MANAGER_START]//
package com.nds.core.epg.diagnostics;

import com.nds.epg.diagnostics.GirgitConfiguration;

public class GirgitConfigurationImpl implements GirgitConfiguration {

	private String appliedLanguage;
	private int projectId;
	private int projectVersion;
	private int supportedResoluiotns;
	private int appliedResolution;


	public GirgitConfigurationImpl()
	{
		projectId = -1;
		projectVersion = -1;
		supportedResoluiotns = -1;
		appliedResolution = -1;
		appliedLanguage = null;
	}

	/**
	 *
	 */
	public int getGirgitProjectID() {
		return this.projectId;
	}

	/**
	 *
	 */
	public int getGirgitProjectVersion() {
		return this.projectVersion;
	}


	/**
	 *
	 */
	public int getSupportedResolutions() {
		return this.supportedResoluiotns;
	}


	/**
	 *
	 */
	public int getAppliedResolution() {
		return this.appliedResolution;
	}


	/**
	 *
	 */
	public String getAppliedLanguage() {
		return this.appliedLanguage;
	}
}
//[FEATURE_GIRGIT_MANAGER_END]//

