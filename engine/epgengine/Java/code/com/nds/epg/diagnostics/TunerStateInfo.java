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
 *  File Name           :  TunerStateInfo.java                    				*
 *  Author              :  Basavant		                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  SWM tuner registration information					*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.diagnostics;

public interface TunerStateInfo {

	/**
	 * Tuner uninitialized 
	 */
	public static final int REGISTRATION_IN_PROGRESS = 0;
	
	/**
	 * Tuner registered successfully.
	 */
	public static final int REGISTERED = 1;
	
	/**
	 * Tuner registration failed. Reason can be no HW or driver errors. 
	 */
	public static final int FAILED = 2;
	
	/**
	 * Tuner registration failed. Reason no more tuning frequencies available.
	 */
	public static final int NO_MORE_ADDRESS = 3;
	
	/**
	 * This method will return the tuner ID for which tuner state info was
	 * populated.
	 * 
	 * @return int - It can be equal to or greater then
	 *         {@link com.nds.epg.system.transportstream.TransportStreamManager#TUNER_1}
	 *         and less then
	 *         {@link com.nds.epg.system.transportstream.TransportStreamManager#MAX_TUNERS}
	 */
	public abstract int getTunerId();
	
	/**
	 * Get tuner registration state.
	 * 
	 * @return int - possible values are 
	 * 		{@link #REGISTRATION_IN_PROGRESS}
	 * 		{@link #REGISTERED}
	 * 		{@link #FAILED}
	 * 		{@link #NO_MORE_ADDRESS}
	 */
	public abstract int getTunerRegistrationState();
	
	
	/**
	 * Get channel frequency in MHz of the tuner.
	 * 
	 * @return int - in MHz
	 */
	public abstract int getChannelFrequency();
}
//[FEATURE_SWM_SUPPORT_END]//