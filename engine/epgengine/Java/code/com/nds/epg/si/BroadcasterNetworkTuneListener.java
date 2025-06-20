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
 *  Task/Module Name    :  com.nds.epg.si										*
 *  File Name           :  BroadcasterNetworkTuneListener.java                	*
 *  Author              :  Vaijayanthi Mala                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with broadcaster network tune    	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   vaijayanthimalas  $$Date:   Sep 26 2006 11:52:58  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si;

/**
 * Listener interface to register for tuning back to the broadcaster network channel
 */
public interface BroadcasterNetworkTuneListener {
	/**
	 * Listener to tune back to the broadcaster network service
	 * @return true if handled by the application, false otherwise
	 */
	public boolean tuneToBroadcasterNetwork();
}
