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
 *  File Name           :  XTVEventList.java              						*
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
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Aug 11 2006 16:28:56  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

import com.nds.epg.si.event.EventList;

/**
 * <p>
 * <code>XTVEventList</code> is the Event list interface for the list of XTV
 * Events retrieved from the PVR database.
 * </p>
 */
public interface XTVEventList extends EventList {

/**
 * Method to the get actual XTV event list size as against set by max number
	 * of elements. Note: It is RECOMMNDED that to use this API only once for
	 * any list and minimize the usage for indirect filters. List of Direct
	 * filters: SHOWN , HIDDEN , BOOKED, RECORDED_ON_DISK, RECORD, REMIND,
	 * VIEWED, REVIEW_BUFFER, IPPV, COPY Rest all filters are indirect filters.
 *
	 * @return int the filtered event list size.
 * @throws BookingException
 */
	public int getActualEventListSize() throws BookingException;

}
