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
 *  File Name           :  CAMInfo.java      									*
 *  Author              :  Latish Gianchandani									*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Information about each CAM available.				*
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
 * Interface for the CAM Info. Used to get the information required for each CAM
 * avaialable.
 * 
 * @see com.nds.epg.videoguard.cam.CAMStatusListener#notifyCAMStatus(CAMInfo camInfo)
 */
public interface CAMInfo {

	/**
	 * CAM status denoting insertion of CAM.
	 */
	public static final int CAM_INSERTED = 0;

	/**
	 * CAM status denoting removal of CAM.
	 */
	public static final int CAM_REMOVED = 1;

	/**
	 * CAM status denoting initialisation of CAM.
	 */
	public static final int CAM_INITIALISING = 2;
	
	/**
	 * Get the identifier for this CAM.
	 * 
	 * @return the slot number of the CAM.
	 */
	public int getID();

	/**
	 * Get the current CAM status.
	 * 
	 * @return CAM_INSERTED, CAM_REMOVED or CAM_INITIALISING
	 */
	public int getStatus();

	/**
	 * Determine whether this CAM is enabled or disabled.
	 * 
	 * @return true if enabled, false otherwise.
	 */
	public boolean isEnabled();

	/**
	 * Determine whether this CAM is NDS CAM or not.
	 * 
	 * @return true if NDS CAM, false otherwise.
	 */
	public boolean isNDSCAM();

	/**
	 * Get the description for this CAM.
	 * 
	 * @return A string giving the description of the type of CAM.
	 */
	public String getDescription();
}