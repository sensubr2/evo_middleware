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
 *  Task/Module Name    :  com.nds.epg.system.pmm								*
 *  File Name           :  PassiveStandbyControl.java                   		*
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
package com.nds.epg.system.pmm;

/**
 * The PassiveStandbyControl provides an interface to enable and disable the
 * passive standby mode, and to configure the passive standby settings.
 */
public interface PassiveStandbyControl {

	/**
	 * Method informs whether the passive standby enabled or not.
	 * 
	 * @return true if passive standby mode is enabled otherwise false.
	 * 
	 */
	public abstract boolean isPassiveStandbyEnabled();

	/**
	 * Enable the passive standby.
	 */
	public abstract void enablePassiveStandby();

	/**
	 * Disable the passive standby.
	 */
	public abstract void disablePassiveStandby();

	/**
	 * Gets the active to passive standby duration. Minimum time duration in
	 * active standby before entering into the passive standby mode.
	 * 
	 * @return active to passive standby duration in seconds.
	 * 
	 */
	public abstract int getActiveToPassiveStandbyDuration();

	/**
	 * Sets the active to passive standby duration. Minimum time duration in
	 * active standby before entering into the passive standby mode.
	 * 
	 * @param durationInSeconds
	 *            active to passive standby duration in seconds.
	 * 
	 * @throws IllegalArgumentException
	 *             if the duration is other than non-zero positive value.
	 */
	public abstract void setActiveToPassiveStandbyDuration(int durationInSeconds)
			throws IllegalArgumentException;
}
