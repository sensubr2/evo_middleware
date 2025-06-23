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
 *  File Name           :  GirgitSkinDiagnosticsImpl.java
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

import com.nds.epg.diagnostics.GirgitSkinDiagnostics;
import com.nds.epg.diagnostics.GirgitDiagnostics;

public class GirgitSkinDiagnosticsImpl implements GirgitSkinDiagnostics {

	private int skinStatus;
	private int skinType;
	private int cfgVersion;
	private int girgitAction;
	private int updateMode;
	private int startTime;
	private int endTime;
	private int appliedTime;
	private int resolutionsModified;
	private int resolutionsAcquired;
	private int resolutionsPersisted;

	public GirgitSkinDiagnosticsImpl()
	{
		skinStatus = GirgitDiagnostics.SKIN_STATUS_INVALID;
		skinType = -1;
		cfgVersion = -1;
		girgitAction = -1;
		updateMode = -1;
		startTime = -1;
		endTime = -1;
		appliedTime = -1;
		resolutionsModified = -1;
		resolutionsAcquired = -1;
		resolutionsPersisted = -1;
	}

	/**
	 *
	 */
	public int getSkinStatus() {
		return this.skinStatus;
	}

	/**
	 *
	 */
	public int getSkinType() {
		return this.skinType;
	}

	/**
	 *
	 */
	public int getCfgVersion() {
		return this.cfgVersion;
	}

	/**
	 *
	 */
	public int getGirgitAction() {
		return this.girgitAction;
	}

	/**
	 *
	 */
	public int getUpadteMode() {
		return this.updateMode;
	}

	/**
	 *
	 */
	public int getStartTime() {
		return this.startTime;
	}

	/**
	 *
	 */
	public int getEndTime() {
		return this.endTime;
	}


	/**
	 *
	 */
	public int getAppliedTime() {
		return this.appliedTime;
	}

	/**
	 *
	 */
	public int getResolutionsModified() {
		return this.resolutionsModified;
	}

	/**
	 *
	 */
	public int getResolutionsAcquired() {
		return this.resolutionsAcquired;
	}

	/**
	 *
	 */
	public int getResolutionsPersisted() {
		return this.resolutionsPersisted;
	}
}
//[FEATURE_GIRGIT_MANAGER_END]//

