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
 *  Project Name        :  NDS Core EPG Engine                                            	*
 *  Task/Module Name    :  com.nds.core.si.event									*
 *  File Name           :  iEventFilter.java	            						*
 *  Author              :                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface for an event filter          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.4  $$Author:   ruchid  $$Date:   May 03 2007 17:06:22  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.si.event;

//[FEATURE_IXTV_START]//
/**
 * The <code>iEventFilter</code> interface allows an Event Filter to be
 * defined, which can be used to retrive the events from the database.
 */
public interface IEventFilter {

	/**
	 * Method returns the max events to retrieve, that is set in the filter.
	 *
	 * @return max events to retrieve
	 */
	public int getEventFilterMaxEvent();

	/**
	 * Method sets the maximum number of events to retrieve
	 * <p>
	 * Note: This should not be used along with set duration. As duration & max
	 * events are mutual exclusive properties.
	 * </p>
	 *
	 * @param maxEventNumber
	 * 				The Max event number to be set
	 */
	public void setEventFilterMaxEvent(int maxEventNumber);

	/**
	 * Method returns the event category on which the events are searched for,
	 * set in the filter.
	 *
	 * @return the event category
	 */
	public IEventCategory getEventFilterCategory();

	/**
	 * Method sets the filter to retrieve events with the given event category
	 *
	 * @param evtCategory
	 * 			the event category
	 */
	public void setEventFilterCategory(IEventCategory evtCategory);


}
//[FEATURE_IXTV_END]//
