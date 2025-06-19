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
 *  File Name           :  SearchList.java                   					*
 *  Author              :  Dipankar Dey	                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  List iterator presentation of searched events	    * 
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  																			*
 ****************************************************************************** */

package com.nds.epg.search;

import java.util.NoSuchElementException;

import com.nds.epg.si.event.EventList;

public interface SearchList extends EventList {

	/**
	 * This API tells whether the list iterator has reached end of the searched
	 * list or not and there are some new events in the Queue, so that app can
	 * perform updation of the list.
	 * 
	 * @return if reaches end of list and has more events in the queue then
	 *         returns true, false otherwise
	 */
	public boolean isUpdatable();

	/**
	 * This API enables Application to get the next set of events and update the
	 * same listiterator.
	 * 
	 * @param numberOfEvents is the number of events to be updated.
	 * @throws SearchException
	 *             if this API fails to create the next set of events.
	 * @throws UnsupportedOperationException when the search type is AZ.
	 */
	public void update(int numberOfEvents) throws SearchException, UnsupportedOperationException;
	/**
	 * Returns the element after moving previous by given number of elements
	 * 
	 * @param elements
	 *            Number of elements to move previous
	 * @return Event after moving previous by the given num of Elements
	 * @throws NoSuchElementException
	 *             when there is no element found
	 * @throws UnsupportedOperationException
	 *             for Box Office.
	 */
	public Object movePrevious(int elements) throws NoSuchElementException,
			UnsupportedOperationException;

	/**
	 * Returns the element after moving next by given number of elements
	 * 
	 * @param elements
	 *            Number of elements to move forward
	 * @return Event after moving forward by the given num of Elements
	 * @throws NoSuchElementException
	 *             when there is no element found
	 * @throws UnsupportedOperationException
	 *             for Box Office.
	 */
	public Object moveNext(int elements) throws NoSuchElementException,
			UnsupportedOperationException;
}
