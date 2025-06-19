/* ******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  SecondaryPinControl.java                  				*
 *  Author              :  Kalyanasundaram G                                          			*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interact with secondary Pin control data             *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system;

/**
 * This class <code>SecondaryPinControl</code> provides an interface to access
 * the secondary pin control data with persistent memory.
 */
public interface SecondaryPinControl {

	/**
	 * STB PIN identifier.
	 */
	public static final int STB_PIN = 0;

	/**
	 * Explicit PIN identifier.
	 */
	public static final int EXPLICIT_PIN = 1;

	/**
	 * verify the password against with user entered password.
	 * 
	 * @Param byte[]
	 *            password user entered password
	 * @return TRUE if password is matched. Otherwise return FALSE.
	 */
	public boolean verifyPassword(byte[] password);

	/**
	 * Store the user entered secondary password in STB persistent memory.
	 * 
	 * @Param byte[]
	 *            password user entered password
	 * @return void
	 */
	public void setPassword(byte[] password);

	/**
	 * To check whether the NVRAM stored the factory default/used modified 
	 * password.
	 * 
	 * @Param void
	 * 
	 * @return TRUE if NVRAM persistent with default password. FALSE if nvram
	 *         persistent with user entered password
	 */
	public boolean isDefaultPassword();

	/**
	 * To enable/disable secondary pin control. The application can use this
	 * interface to disable and resume the secondary pin control action.
	 * 
	 * @Param boolean
	 * 			<p>	
	 *            TRUE - Enable pin control. 
	 *          </p>
	 *          <p>
	 *            FALSE - Disable pin control.
	 *          </p>
	 * 
	 * @return void
	 */
	public void enablePinControl(boolean enable);

	/**
	 * Get the secondary pin control state from NVRAM persistent memory.
	 * 
	 * @Param void
	 * 
	 * @return TRUE if secondary pin control is enable . FALSE if secondary pin
	 *         control is disable
	 */
	public boolean isPinControlEnabled();
}
