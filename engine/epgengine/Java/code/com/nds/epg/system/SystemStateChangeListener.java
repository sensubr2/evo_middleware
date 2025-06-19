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
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  SystemStateChangeListener.java                   	*
 *  Author              :  Surendra Singh                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         : Notify Application about all system state changes 	*
 *  					                                    					*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  																			*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system;

/**
 * <p>
 * <code>SystemStateChangeListener</code> Interface provides method to notify
 * Application about system state.
 * </p>
 */

public interface SystemStateChangeListener {

	/**
	 * Method to notify the JEPG about system state change.
	 * 
	 * @param state
	 * @see com.nds.epg.system.SystemState
	 */
	public void notifySystemStateChanged(int state);
}
