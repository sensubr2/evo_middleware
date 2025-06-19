/********************************************************************************
 *           Copyright (c) 2010      : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  GirgitManager                                       	*
 *  Task/Module Name    :  com.nds.core.epg.girgitmanager						*
 *  File Name           :  GirgitUpdateListener.java      						*
 *  Author              :  Venkata G                                          	*
 *  Originated          :									                  	*
 *                                                                             	* 
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     	$$Author:     	$$Date:    								$ 	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.epg.girgitmanager;

/**
 * Application will get notifications on arrival of updates [DU / Theme Update].
 */

public interface GirgitUpdateListener {

	/**
	 * Method to notify application related new update arrival.
	 * 
	 * @param updateInfo
	 *          Update object {@link com.nds.core.epg.girgitmanager.UpdateInfo}
	 */	
	public void notifyUpdate(UpdateInfo updateInfo);
}

