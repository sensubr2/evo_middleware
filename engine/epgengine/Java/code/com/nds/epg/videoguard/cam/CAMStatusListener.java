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
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.cam										*
 *  File Name           :  CAMStatusListener.java    							*
 *  Author              :  Latish Gianchandani									*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Listener for CAM Status.								*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   barathirajab  $$Date:   Apr 30 2007 18:36:32  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard.cam;

/**
 * Listener for CAM Status. Notified whenever the status of CAM changes, like
 * CAM is inserted, removed and initializing.
 * 
 */
public interface CAMStatusListener {

	/**
	 * Gets invoked when the CAM Status changes.
	 * 
	 * @param message
	 *            <code>CAMInfo</code> The info of CAM for which the status
	 *            has changed.
	 */
	public void notifyCAMStatus(CAMInfo camInfo);
}