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
 *  File Name           :  AZEventList.java          							*
 *  Author              :  Ramanan M					                        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with AZ Event			          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_AZ_SEARCH_START]//
package com.nds.epg.search;


/**
 * <p>
 * <code>AZEventList</code>Interface to provide information related to AZ event
 * list and AZ event.
 * </p>
 * This class abstracts all event search related functionality. Using this class
 * application can retrieve event information from AZ list event. Application
 * has to start A-Z search before access these methods
 */
public interface AZEventList extends SearchList {
	/**
	 * Returns the index of the first event start with the string
	 * from the A-Z event list.
	 * If the string is not matched with any event in the AZ list or search type
	 * is not AZ search type, then the return value will be -1.
	 * @param jumpString
	 *            Single or multiple character need to be search in the A-Z list
	 * @return index from the A-Z list, which matches with the string, return -1
	 *			if not found.
	 * @throws IllegalArgumentException
	 *            when the string is null
	 * NOTE: This method is not implemented for MHCore based projects
	 *		 Implemented only for Fusion middleware projects
	 */
	public abstract int getEventIndexFromList(String jumpString)
			throws IllegalArgumentException;

}
//[FEATURE_AZ_SEARCH_END]//


