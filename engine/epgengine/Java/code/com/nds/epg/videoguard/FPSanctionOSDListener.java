/* ******************************************************************************
 *           Copyright (c) 2026       : NDS - News Digital Systems             	*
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
 *  File Name           :  FPSanctionOSDListener.java   	                    *
 *  Author              :                                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface for FP Sanction OSD notifications         	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   copilot  $$Date:                           $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;


/**
 * Application will get notifications when the FP monitoring timer expires
 * without receiving an FP EMM and a Sanction OSD (OSD-311) must be displayed.
 */

public interface FPSanctionOSDListener {

	/**
	 * Called when the FP monitoring timer expires without receiving an FP EMM.
	 * The application should show the Sanction OSD and auto-tune to the
	 * default channel after the specified timeout.
	 *
	 * @param autoTuneTime
	 *            - auto tune timeout in seconds (0-255, from NIT descriptor)
	 *
	 */
	public void onFPSanctionOSD(int autoTuneTime);
}
