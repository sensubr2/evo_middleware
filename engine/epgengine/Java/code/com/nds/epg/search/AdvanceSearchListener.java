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
 *  Task/Module Name    :  com.nds.epg.search									*
 *  File Name           :  AdvanceSearchListener.java          						*
 *  Author              :  Mohan T				                            *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Listener for advance search status       		   	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */


package com.nds.epg.search;

/**
 * <code>AdvanceSearchListener</code> provides an interface to the application to
 * recieve the notification from the Engine when the searching of the events is
 * complete and the data is ready ro be fetched.
 */
public interface AdvanceSearchListener {

	/**
	 * Can be used to check for search success
	 */
	public static final byte SEARCH_STATUS_SUCCESS = 0;

	/**
	 * Can be used to check for search failure
	 */
	public static final byte SEARCH_STATUS_FAILURE = -1;

	/**
	 * Callback method through which the Engine notifies the application once
	 * the search results are ready.
	 * <p>
	 * NOTE: The notification is sent only when the search is completed
	 * succesfully and the data is ready to be fetched. The application is
	 * responsible for handling unsuccesful search criteria.
	 * </p>
	 * 
	 * @param status
	 *            --- will inform whether search was a success or failure
	 * @param resultcount 
	 *		--- total num of results got from the search
	 */
	public void searchStatus(byte status,int resultcount);

}
