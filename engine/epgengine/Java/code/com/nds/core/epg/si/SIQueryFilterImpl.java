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
 *  File Name           :  EventFilter.java	            						*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.4  $$Author:   ruchid  $$Date:   May 03 2007 17:06:22  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.si;

import com.nds.core.epg.si.event.DVBEventFilterImpl;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.SIQueryFilter;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.InvalidEventFilterException;

/**
 * The <code>EventFilter</code> interface allows an Event Filter to be
 * defined, which can be used to retrive the events from the database.
 */
public class SIQueryFilterImpl extends SIQueryFilter {

	private EPGServiceList svcList;

	private EventFilter evtFilter;

	private int offerId;

	private int filterType;

	private int windowStartIndex;

	private int windowEndIndex;

	private int  eventListFlag;
	
	private int  scrollDirection;


	public SIQueryFilterImpl(final int type) {
		this.filterType = type;
		this.svcList 	= null;
		this.evtFilter 	= null;
		this.offerId 	= 0;
		this.windowStartIndex = 0;
		this.windowStartIndex = 0;
		this.eventListFlag = 0;
		this.scrollDirection = 0;
	}

	/**
	 * @see SIQueryFilter for more information
	 */
	public int getFilterType() {
		return filterType;
	}

	/**
	 * @see SIQueryFilter for more information
	 */
	public void setOfferId(final int offerId) throws IllegalArgumentException {
		if (offerId < 0) {
			throw new IllegalArgumentException("Invalid offer id");
		}
		this.offerId = offerId;
	}

	/**
	 * @see SIQueryFilter for more information
	 */
	public int getOfferId() {
		return offerId;
	}

	/**
	 * @see SIQueryFilter for more information
	 */
	public void setGridServiceList(final EPGServiceList svcList, final int windowStartIndex,
			final int windowEndIndex){
		if(svcList == null){
			throw new IllegalArgumentException("NULL service list object passed");
		}
		if (svcList.size() <= 0) {
			throw new IllegalArgumentException("Service list size is less than or equal to zero");
		}
		if ( ( windowStartIndex >= 0 ) && ( windowStartIndex < windowEndIndex )
			 && (windowStartIndex <= svcList.size()) ){
			this.svcList 			= svcList;
			this.windowStartIndex 	= windowStartIndex;
			this.windowEndIndex     = windowEndIndex;
		} else {
			throw new IndexOutOfBoundsException();
		}

	}


	/**
	 * @see SIQueryFilter for more information
	 */
	public void setGridEventFilter(final EventFilter evtFilter) {
		try {
			this.evtFilter = new DVBEventFilterImpl(evtFilter);
		} catch (InvalidEventFilterException obj) {
			throw new IllegalArgumentException(obj.getMessage());
		}
	}

	/**
	 * @see SIQueryFilter for more information
	 */
	public EventFilter getGridEventFilter() {
		return this.evtFilter;
	}
	
	/**
	 * @see SIQueryFilter for more information
	 */
	public  void  setScrollDirection(final byte  direction){
	if (direction == DIRECTION_SCROLL_DOWN || direction == DIRECTION_SCROLL_UP) {
		this.scrollDirection=(int)direction;
	}else{
		throw new IllegalArgumentException("Invalid direction provided");
		}
	}
	/**
	* @see SIQueryFilter for more information
	*/
	public byte getScrollDirection(){
		return (byte)this.scrollDirection;
	}
	
	/**
	 * @see SIQueryFilter for more information
	 */
	public void setEventListNavigation(final byte  flag){
	if (flag == EVENT_LIST_CIRCULAR || flag == EVENT_LIST_DEFAULT) {
		this.eventListFlag=(int)flag;
	}else{
		throw new IllegalArgumentException("Invalid flag provided");
		}
	}
	
	/**
	* @see SIQueryFilter for more information
	*/
	public byte getEventListNavigation(){
		return (byte)this.eventListFlag;
	}
}
