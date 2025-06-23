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
 *  File Name           :  GirgitDiagnosticsImpl.java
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

import com.nds.epg.diagnostics.GirgitDiagnostics;
import com.nds.epg.diagnostics.GirgitConfiguration;
import com.nds.epg.diagnostics.GirgitSkinDiagnostics;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.appbase.JNI;


public class GirgitDiagnosticsImpl implements GirgitDiagnostics {

	private GirgitConfiguration girgitConfig;

	private GirgitSkinDiagnostics[] girgitSkinDiag;

	public GirgitDiagnosticsImpl() throws DiagnosticsException {

		girgitConfig = new GirgitConfigurationImpl();

		final int num_skins = natGetNumOfGirgitSkins();

		if(num_skins == 0) {
			throw new DiagnosticsException(0,"Getting Girgit Diagnostics Failed");
		}
		else
		{
			girgitSkinDiag = new GirgitSkinDiagnosticsImpl[num_skins];
		}

		for (int i = 0; i < num_skins; i++) {
			this.girgitSkinDiag[i] = new GirgitSkinDiagnosticsImpl();
		}
		if(natGetGirgitDiagnostics(this) != JNI.OK) {
				throw new DiagnosticsException(0,"Getting Girgit Diagnostics Failed");
		}
	}
	/**
	 *
	 */
	public GirgitConfiguration getGirgitConfiguartion() {
		return this.girgitConfig;
	}

	/**
	 *
	 */
	public GirgitSkinDiagnostics[] getSkinDiagnostics() {
		return this.girgitSkinDiag;
	}

	private static native int natGetNumOfGirgitSkins();
	private static native int natGetGirgitDiagnostics(GirgitDiagnosticsImpl girgit_diags);
}

//[FEATURE_GIRGIT_MANAGER_END]//


