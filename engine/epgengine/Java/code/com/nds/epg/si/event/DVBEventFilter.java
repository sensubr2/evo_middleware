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
 *  File Name           :  DVBEventFilter.java              					*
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
 *  $Revision:   1.3  $$Author:   raghug  $$Date:   Apr 26 2006 18:35:38  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.event;

import com.nds.core.epg.si.event.DVBEventFilterImpl;

/**
 * <code>DVBEventFilter</code> provides an interface for the DVB Event Filter
 * that is to be set while retrieving the DVB Events.
 */
public abstract class DVBEventFilter implements EventFilter {

	/**
	 * No Event Filter Mask
	 */
	public static final int EVT_FILTER_NONE_MASK = 0x0000;

	/**
	 * Event Filter Mask set to Event duration
	 */
	public static final int EVT_FILTER_DURATION_MASK = 0x0001;

	/**
	 * Event Filter Mask set to number of events
	 */
	public static final int EVT_FILTER_NUM_EVENT_MASK = 0x0002;

	/**
	 * Event Filter Mask set to event category
	 */
	public static final int EVT_FILTER_EVT_CATEGORY_MASK = 0x0004;

	/**
	 * Default duration used when the event filter mask is
	 * EVT_FILTER_DURATION_MASK
	 */
	public static final int EVT_DEFAULT_DURATION = 18000;

	/**
	 * Default maximum number of events to retrieve when the mask is
	 * EVT_FILTER_NUM_EVENT_MASK
	 */
	public static final int EVT_DEFAULT_MAX_EVENTS = 10;

	/**
	 * Method returns the instance of DVB Event Filter with default value.
	 * 
	 * @return EventFilter Object
	 */
	static public EventFilter getDVBEventFilter() {
		return new DVBEventFilterImpl();
	}
}