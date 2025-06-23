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
 *  Task/Module Name    :  com.nds.epg.videoguard								*
 *  File Name           :  ProximityEnforcementListener.java 	     			*
 *  Author              :  Ruchi D                                      		*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various ProximityEnforcement  * 
 *  						notification									  	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   ruchid  $$Date:   June 30 2010 18:35:34  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

/**
 * The <code>ProximityEnforcementListener</code> provides information on status
 * of the Proximity Enforcement problem. The proximity OSD needs to changes
 * based on the status.
 * 
 * @see com.nds.epg.videoguard.VideoGuardManager#addProximityEnforcementListener(ProximityEnforcementListener)
 */
public interface ProximityEnforcementListener {

	/**
	 * This notification method needs to be implemented by the application if it
	 * has to receive the STB Proximity Enforcement notification from Engine.The
	 * Verifier should support the proximity enforcement feature else the
	 * callback will not be received.
	 * 
	 * @param {@link com.nds.epg.videoguard.ProximityEnforcementEvent} object.
	 *        The object representing the current Proximity Enforcement event.
	 * 
	 */
	public void eventReceived(ProximityEnforcementEvent event);

}