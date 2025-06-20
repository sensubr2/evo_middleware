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
 *  Task/Module Name    :  com.nds.core.epg.videoguard							*
 *  File Name           :  PurchaseAccount.java	   								*
 *  Author              :  Latish Gianchandani                                 	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various CA module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.2  $$Author:   barathirajab  $$Date:   Apr 30 2007 18:35:42  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

/**
 * <code>CASubscriberAccountId</code> interface is used to identify the various
 * broadcasters and the purchase account slot numbers corresponding to them.
 */

public interface CASubscriberAccountId {
	/**
	 * First account is identified by slot number 0
	 */
	public static final int ACCOUNT_1 = 0;

	/**
	 * Second account is identified by slot number 1
	 */
	public static final int ACCOUNT_2 = 1;
}
