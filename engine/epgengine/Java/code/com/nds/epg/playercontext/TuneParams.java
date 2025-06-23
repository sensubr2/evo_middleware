/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  Switch Over                                          *
 *  Task/Module Name    :  com.nds.epg.playercontext                            *
 *  File Name           :  TuneParams.java                                      *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.epg.playercontext;

/**
 * <code>TuneParams</code> is class to specify the configuration required for
 * tune to specified service.<br>
 * 
 * @see PlayerContext#select(Locator locator, TuneParams tuneParams, AddOnRequest addOnRequest)
 */

public class TuneParams {

	/*
	 * class variable to store tune param 
	 */
	private boolean forceTune;

	/**
	 * Method to set force tune
	 * <p>
	 * If force tune is enable, Then service will be forcefully tuned, even if
	 * current tuned service is same as request  service.<br>
	 * If this property is not set and if previous tuned service is same as 
	 * requested service, tune will be skipped.<br>
	 * </p>
	 */

	public void enableForceTune() {
		this.forceTune = true;
	}

	/**
	 * Method to find the force tune is enable or not.
	 * 
	 * @return forceTune
	 *         true :- service will be forcefully tuned, even if
	 * current tuned service is same as request  service <br>
	 *         false :- Tune will be skipped,if previous tuned service is same as 
	 * requested service             
	 */                                

	public boolean isForceTuneEnabled() {
		return this.forceTune;
	}

}
