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
 *  Task/Module Name    :  com.nds.epg.si									*
 *  File Name           :  SiQueryFilter.java	            						*
 *  Author              :  Amit Goel                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with SI Query Filter	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:    $$Author:     $$Date:    $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si;

import com.nds.core.epg.si.SIQueryFilterImpl;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.event.EventFilter;

/**
 * The <code>SIQueryFilter</code> interface allows an Event Filter to be
 * defined, which can be used to retrive the events from the database.
 */
public abstract class SIQueryFilter {

	/**
	 * <code>OFFER</code> specifies the type of filter application wishes to
	 * apply
	 */
	public static final int QUERY_TYPE_OFFER = 1;

	/**
	 * This query type specifies that SI Query Request of type event list.
	 */
	public static final int QUERY_TYPE_EVENT_LIST = 2;

	/**
	 * This query type specifies that SI Query Request of type single event.
	 */
	public static final int QUERY_TYPE_EVENT = 3;

	/**
	 * This query type specifies that SI Query Request of type GRID.
	 */
	public static final int QUERY_TYPE_GRID = 4;

	/**
	 * This constant will be used to  Navigate the  Event List in Circular(Cyclical) Format 
	 */
	public static final byte EVENT_LIST_CIRCULAR = 0x04;
	
	/**
	 * This constant will be used to Navigate the Event list in the Existing default Format 
	 */
	public static final byte EVENT_LIST_DEFAULT = 0x00;

	/**
	 * This constant will be used to scroll in the downward(next Event) direction
	 */
	public static final byte DIRECTION_SCROLL_DOWN = 0x00;

	/**
	 * This constant will be used to scroll in the upward(Previous Event)  direction
	 */
	public static final byte DIRECTION_SCROLL_UP = 0x08;

	/**
	 * <code>SIQueryFilter</code> being abstract class, this method returns
	 * the instance of <code>SIQueryFilterImpl</code> to be used by
	 * application
	 * 
	 * @param int
	 *            type - type of filter to be applied. For example:
	 *            <code>SIQueryFilter.OFFER</code>
	 * @return SIQueryFilter -object of <code>SIQueryFilterImpl</code>
	 * @throws IllegalArgumentException -
	 *             Exception will be thrown if the query type is not supported.
	 */
	public static SIQueryFilter getSIQueryFilter(int type) {
		switch (type) {
		case QUERY_TYPE_OFFER:
		case QUERY_TYPE_GRID:
			return new SIQueryFilterImpl(type);
		default:
			throw new IllegalArgumentException("Invalid Query Type");
		}
	}

	/**
	 * This method returns the type of the filter set by application
	 * 
	 * @return int type - filter type
	 */
	public abstract int getFilterType();

	/**
	 * This method sets the value of the offer ID in the filter. It should be
	 * called only if the filter type is set as <code>OFFER</code>
	 * 
	 * @param int
	 *            offerId - value to be set as Offer Id
	 * @throws IllegalArgumentException -
	 *             Exception will be thrown if the argument passed is <=0.
	 */
	public abstract void setOfferId(int offerId);

	/**
	 * This method returns the offer Id
	 * 
	 * @return int Offer Id
	 */
	public abstract int getOfferId();

	/**
	 * Method to set the <CODE>ServiceList</CODE> object for GRID related
	 * query. This API is not applicable for PPV Offer related query. For Grid
	 * query, app need to set both ServiceList and EventFilter.
	 * 
	 * @param svcList -
	 *		object of EPGServiceList 
	 * @param windowStartIndex -
	 *            Start index of the new sub list. Range can be from 0 to
	 *            original list size - 1.
	 * @param windowEndIndex -
	 *            End index of the sub list. Range can be from 1 to original
	 *            list size.
	 * 
 	 * @throws IllegalArgumentException -
	 *             Exception will be thrown if
	 */
	public abstract void setGridServiceList(EPGServiceList svcList, int windowStartIndex,
			int windowEndIndex);

	/**
	 * Method to set the <CODE>EventFilter</CODE> object for SI related query.
	 * This API is not applicable for PPV Offer related query. For Grid query,
	 * app need to set both EventFilter and ServiceFilter.
	 * 
	 * @param evtFilter
	 *            For EventFilter
	 * @see EventFilter for more information
	 */
	public abstract void setGridEventFilter(EventFilter evtFilter);

	/**
	 * Method to get the event filter object set by App.
	 * 
	 * @param evtFilter
	 *            For EventFilter
	 * @see EventFilter for more information
	 */
	public abstract EventFilter getGridEventFilter();

	/**
	* Method to set the direction for  the Event List Navigation 
	*
	* This Method is only Applicable for Circular Event list
	*
	*@param direction =DIRECTION_SCROLL_DOWN  for forward  (Scrolling  the Event list in Downward Direction) 
	*
	*              direction =DIRECTION_SCROLL_UP       for Backward(Scrolling  the Event List in upward Direction)
	*
	* @throws IllegalArgumentException -
	*             Exception will be thrown if the argument passed is 
	*             not equal to DIRECTION_SCROLL_DOWN or
	*				   DIRECTION_SCROLL_UP 	
	*/
	public abstract void setScrollDirection(byte direction);

	/**
	 * This method returns the direction either Scrolling up or down
	 * 
	 * @return int direction
	 *
	 */
	public abstract byte getScrollDirection();


	/**
 	* Method to decide   Event list Navigation to be Circular or Default 
 	*
 	* @param  flag=EVENT_LIST_CIRCULAR for Event list Type Circular
 	*
 	*               flag=EVENT_LIST_DEFAULT  for Event list Type Default 
 	*
        * @throws IllegalArgumentException -
	*             Exception will be thrown if the argument passed is 
	*		not equal to EVENT_LIST_CIRCULAR or
	*				    EVENT_LIST_DEFAULT 	
	*/
	public abstract void setEventListNavigation(byte flag);

	/**
	 * This method returns the list Navigation type Circular or Defaultt  
	 * 
	 * @return int flag
	 *
	 */
	public abstract byte getEventListNavigation();

}
