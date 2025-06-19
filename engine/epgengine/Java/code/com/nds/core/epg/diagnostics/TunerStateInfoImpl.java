//[FEATURE_SWM_SUPPORT_START]//
/* ******************************************************************************
 *           Copyright        : CISCO             								*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in CISCO       						*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.diagnostics								*
 *  File Name           :  TunerStateInfoImpl.java                    			*
 *  Author              :  Basavant		                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  SWM tuner registration information					*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.diagnostics;

import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.TunerStateInfo;
import com.nds.epg.system.transportstream.TransportStreamManager;

public class TunerStateInfoImpl implements TunerStateInfo {

	private int registrationState;
	private int channelFrequency;
	private int tunerId;

	public TunerStateInfoImpl(final int tunerId) {
		this.tunerId = tunerId;
		if (tunerId < TransportStreamManager.TUNER_1
				|| tunerId >= TransportStreamManager.MAX_TUNERS) {
			throw new IllegalArgumentException("Invalid tunerId");
		}
		if (JNI.OK != natGetTunerStateInfo(tunerId, this)) {
			throw new IllegalArgumentException("Invalid tunerId");
		}
	}
	
	public TunerStateInfoImpl(final int tunerId, final int state, final int frequency) {
		this.tunerId = tunerId;
		this.channelFrequency = frequency;
		this.registrationState = state;
	}
	
	public int getTunerRegistrationState() {
		return registrationState;
	}

	public int getChannelFrequency() {
		return channelFrequency;
	}

	public int getTunerId() {
		return tunerId;
	}
	
	private static native int natGetTunerStateInfo(int tunerID, TunerStateInfoImpl obj);
}
//[FEATURE_SWM_SUPPORT_END]//
