/* ******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  BookingInformation.java       						*
 *  Author              :  Ravi Sarda                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with XTV Event Composite data		*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.9  $$Author:   ravisa  $$Date:   July 26, 2010  				*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

/**
 * <p>
 * <code>BookingInformation</code> is an interface represents the XTV event
 * data as a composite data which EPG uses in planner launch & to improve the
 * performance.
 * </p>
 * 
 * <p>
 * <code>BookingInformation</code> interface provides the XTV Service event
 * methods for the events stored in xtv pvr database.
 * </p>
 */
public interface BookingInformation {

	/**
	 * Method returns the event status like recording, recorded, etc.
	 * 
	 * @return the values of {@link com.nds.epg.xtvsi.RecordStatus RecordStatus}
	 */
	public int getEventRecordStatus();

	/**
	 * Method returns the event booking type.
	 * 
	 * @return gives the values of {@link com.nds.epg.xtvsi.BookingType
	 *         BookingType}
	 */
	public int getEventBookingType();

	/**
	 * Method returns whether event is viewed or not.
	 * 
	 * @return True if viewed. False if not viewed.
	 */
	public boolean getEventViewedStatus();

	/**
	 * Method returns the various event record status reason. <br>
	 * If getRecordStatus() returns partial recording then getRecordReasonCode()
	 * will return a reason like no disk, tuner not released from middleware.
	 * 
	 * @return the values of {@link com.nds.epg.xtvsi.RecordReasonCode
	 *         RecordReasonCode}
	 * 
	 */
	public int getEventRecordReasonCode();

}
