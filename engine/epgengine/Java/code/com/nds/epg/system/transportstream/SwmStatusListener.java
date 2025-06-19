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
 *  Task/Module Name    :  com.nds.epg.system.TransportStream					*
 *  File Name           :  SwmDetectionStatusListener.java                    	*
 *  Author              :  Basavant		                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Listener Interface for SWM(Single Wire Multiswitch   *
 *                      :  status                                               *
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.transportstream;

import com.nds.epg.diagnostics.TunerStateInfo;

public interface SwmStatusListener {
	
	/**
	 * This method is invoked as a response to {@link TransportStreamManager#startSwmDetection()}
	 * This will provide SWM detection status
	 * 
	 * @param status
	 * 		{@link com.nds.epg.diagnostics.SWMDiagnostics#SWM_DETECTED}
	 * 		{@link com.nds.epg.diagnostics.SWMDiagnostics#SWM_NOT_DETECTED}
	 */
	public void notifySwmDetectionStatus(int status);
	
	/**
	 * This method is invoked as a response to {@link TransportStreamManager#startSwmDetection()}
	 * This method will give tuner registration status and channel frequency allocated to tuner.
	 * For each tuner a separate notification will be given. Irrespective of SWM detection status
	 * tuner registration status will be provided.
	 * 
	 * @param info - TunerStateInfo object
	 */
	public void notifyTunerRegistrationStatus(TunerStateInfo info);
}
//[FEATURE_SWM_SUPPORT_END]//