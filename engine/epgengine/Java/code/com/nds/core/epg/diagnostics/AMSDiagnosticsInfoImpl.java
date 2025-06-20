/* ******************************************************************************
 *           Copyright (c) 2014       :    Cisco                               	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	* 
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.epg.diagnostics                 				*
 *  File Name           :  AMSDiagnosticsInfoImpl.java  	   		    		*
 *  Author              :  Goutam Hegde                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  AMSDiagnosticsInfoImpl class					        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_AMS_START]//
package com.nds.core.epg.diagnostics;

import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.AMSDiagnosticsInfo;
import com.nds.epg.diagnostics.DiagnosticsException;

/**
 * The implementation of <code>AMSDiagnosticsInfo</code> abstract class.
 */

public class AMSDiagnosticsInfoImpl implements AMSDiagnosticsInfo {

	private long lastForwardedTime;
	private boolean enableStatus;
	private boolean lastForwardedStatus;

	public AMSDiagnosticsInfoImpl() throws DiagnosticsException {
		this.lastForwardedTime = 0;
		this.enableStatus = false;
		this.lastForwardedStatus = false;

		if (natGetAMSDiagnosticsInfo() == JNI.ERROR) {
			throw new DiagnosticsException(0);
		}
	}

	public boolean isEnableStatus() {

		return this.enableStatus;
	}

	public long getLastForwardedTime() {

		return this.lastForwardedTime;
	}

	public boolean isLastForwardedStatusSuccess() {

		return this.lastForwardedStatus;
	}

	private native int natGetAMSDiagnosticsInfo();
}
//[FEATURE_AMS_END]//
