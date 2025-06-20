/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in Synamedia.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.dcss										*
 *  File Name           :  DCSSReprogramStatusListener.java    					*
 *  Author              :  Sandesh Mainkar										*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Listener for DCSS Reprogram status.					*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   samainka  $$Date:   Oct 21 2020 15:47:14  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_DCSS_REPROGRAMMING_START]//
package com.nds.epg.dcss;

/**
 * Listener for DCSSReprogramStatus status. Notified whenever dCSS reprogram gets completed 
 * and on Start reprogram: Reprogram in progress notification will be updated.
 * 
 */
public interface DCSSReprogramStatusListener {

	/**
	 * Gets invoked when a new dCSS status event is available.
	 * 
	 * @param message
	 *            <code>DCSSReprogramStatusEvent</code>
	 */
	public void notifyDCSSReprogramStatus(DCSSReprogramStatusEvent status);
}
//[FEATURE_DCSS_REPROGRAMMING_END]//