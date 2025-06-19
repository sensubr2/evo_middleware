/*********************************************************************************
 *             Copyright (c) 2017         Cisco Systems                          *
 *                                                                               *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L                *
 *********************************************************************************
 * The copyright of this document is vested in Cisco Systems Ltd.                *
 * without whose prior written permission its contents must not be published,    *
 * adapted or reproduced in any form or disclosed or issued to any third party.  *
 *********************************************************************************
 *                                                                               *
 *  Project Name        :  EPGEngine                                             *
 *  Task/Module Name    :  com.nds.core.epg.diagnostics                          *
 *  File Name           :  NetflixDiagnostics                                    *
 *  Author              :  Sasikumar                                             *
 *  Originated          :                                                        *
 *                                                                               *
 *  Description         :  This files contains the API's related to Netflix      *
 *                         diagnostics like ESN, Netflix Software Version  etc   *
 *                                                                               *
 *********************************************************************************/
//[FEATURE_NETFLIX_APP_START]//
package com.nds.core.epg.diagnostics;


import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.NetflixDiagnostics;

public class NetflixDiagnosticsImpl implements NetflixDiagnostics {

	private String esnNumber;
	private String netflixSwVersion;

	public NetflixDiagnosticsImpl() throws DiagnosticsException {

		if (JNI.OK != natGetNetflixDiagnostics()) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
	}

	/**
	 * Method to return the Netflix ESN Number specific each STB.
	 * 
	 * @return string value. Netflix ESN Number specific each STB.
	 */
	public String getNetflixESNNumber() {
		return esnNumber;
	}

	/**
	 * Method to return Software Version of Netflix App.
	 * 
	 * @return string value. Software Version of Netflix App.
	 */
	public String getNetflixSoftwareVersion() {
		return netflixSwVersion;
	}

	/* native functions */
	private native int natGetNetflixDiagnostics();

}

//[FEATURE_NETFLIX_APP_END]//