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
 *  Task/Module Name    :  com.nds.epg.si.event									*
 *  File Name           :  AZEventSearchListener.java                   		*
 *  Author              :  Raghu G		                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface for callback of the A-Z Feature Listing	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  
 ****************************************************************************** */

package com.nds.epg.si;

/**
 * <code>ExtendedEventSearchListener</code> provides an interface to the
 * application to recieve the notification from the Engine when the searching of
 * the events is complete and the data is ready ro be fetched.
 */
public interface ExtendedEventSearchListener {

	/**
	 * Callback method through which the Engine notifies the application once
	 * the search results are ready.
	 * <p>
	 * NOTE: The notification is sent only when the search is completed
	 * succesfully and the data is ready to be fetched. The application is
	 * responsible for handling unsuccesful search criteria.
	 * </p>
	 */
	public void eventSearchSuccess();

}
