/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.system.pmm							*
 *  File Name           :  PassiveStandbyControlImpl.java                   	*
 *  Author              :  Anoop Samar                                          *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with passive standby control 		*
 *  						settings	    									*
 *  					  					                                	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:   $ 									*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_PASSIVE_STANDBY_START]//
package com.nds.core.epg.system.pmm;

import com.nds.epg.appbase.JNI;
import com.nds.epg.system.pmm.PassiveStandbyControl;

/*
 * PassiveStandbyControlImpl is the implementation of the
 * PassiveStandbyControl abstract class.
 * 
 */
public class PassiveStandbyControlImpl implements PassiveStandbyControl {

	/*
	 * Passive standby mode enable/disable.
	 */
	private boolean passiveStandbyEnabled;

	/*
	 * active to passive standby duration
	 */
	private int duration;	
	
	/*
	 * Constructs an <code>PassiveStandbyControlImpl</code> object
	 */
	public PassiveStandbyControlImpl() {
		/* Initialize attributes to default values */
		this.passiveStandbyEnabled = true;
		this.duration = JNI.ERROR;
	}

	public void disablePassiveStandby() {
		this.passiveStandbyEnabled = false;

	}

	public void enablePassiveStandby() {
		this.passiveStandbyEnabled = true;

	}

	public boolean isPassiveStandbyEnabled() {
		return this.passiveStandbyEnabled;

	}

	public int getActiveToPassiveStandbyDuration() {
		return this.duration;
	}	

	public void setActiveToPassiveStandbyDuration(final int durationInSeconds)
			throws IllegalArgumentException {
		if (duration <= 0) {
			throw new IllegalArgumentException("Invalid duration value");
		}
		this.duration = durationInSeconds;
	}
}
//[FEATURE_PASSIVE_STANDBY_END]//
