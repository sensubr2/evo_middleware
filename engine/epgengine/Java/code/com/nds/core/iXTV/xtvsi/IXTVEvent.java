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
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi									*
 *  File Name           :  iXTVEvent.java                   						*
 *  Author              :                                         	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface which represents XTV service event.	       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.9  $$Author:   barathirajab  $$Date:   Jun 12 2007 22:07:08  *
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi;

//[FEATURE_IXTV_START]//
/**
 * <p>
 * <code>IXTVEvent</code> is an interface represents the XTV Service event.
 * </p>
 *
 * <p>
 * <code>IXTVEvent</code> interface provides the XTV Service event methods for
 * the events stored in xtv pvr database.
 * </p>
 */
public interface IXTVEvent extends IDiskEvent {

	/**
	 * Method returns events scheduler channel number.
	 *
	 * @return XTV Event Channel Number
	 */
	public int getEventChannelNumber();


	/**
	 * Method returns the event channel name as a String .
	 *
	 * @return Event Channel Name as a String.
	  */
	public String getChannelName();

	/**
	 * Method informs whether event has multiple language support or not.
	 *
	 * @return True if Event supports Multiple Languages otherwise False.
	 */
	public boolean isEventSupportsMultiLang();

	/**
	 * Method returns the event status like recording, recorded, etc.
	 *
	 * @return the values of {@link com.nds.core.iXTV.xtvsi.IRecordStatus}
	 * @see  com.nds.core.iXTV.xtvsi.IXTVEvent#getEventRecordReasonCode	 
	 * @throws IBookingException in case of error
	 *
	 */
	public int getEventRecordStatus() throws IBookingException;

	/**
	 * Method returns the various event record status reason. if
	 * getEventRecordStatus() returns partial recording then getRecordReasonCode()
	 * will return a reason like no disk, tuner not released from middleware.
	 *
	 * @return the values of {@link com.nds.core.iXTV.xtvsi.IRecordReasonCode}
	 * @see  com.nds.core.iXTV.xtvsi.IXTVEvent#getEventRecordStatus
	 * @throws IBookingException in case of error
	 */
	public int getEventRecordReasonCode() throws IBookingException;

	/**
	 * Method returns the event record start time in the UTC time format(number
	 * of seconds since from 01-JAN-1970).
	 *
	 * @return the event record start time.
  	 * @throws IBookingException in case of error.
	 */
	public int getEventRecordStartTime() throws IBookingException;

	/**
	 * Method returns the event record duration in milli seconds
	 *
	 * @return the event duration in milli second.
	 * @throws IBookingException in case of error.
	 */
	public int getEventRecordDuration() throws IBookingException;

	/**
	 * Methods returns an event record size in kilo bytes.
	 *
	 * @return <p>
	 *         It will return the actual disk size occupied for the event
	 *         already recorded/recording.
	 *         </p>
	 * @throws IBookingException in case of error.
	 */
	public int getEventDiskRecordSize() throws IBookingException;


	/**
	 * Method returns the Event Chapter Number (Episode Number) of the event
	 *
	 * @return Chapter Number in TV Language as a string, if available <br>
	 *         Else returns null if not available.
	 *
	 */
	public String getChapterNumber();

	/**
	 * Method to Get the OPPV ID from the Event.
	 *
	 * @return the OPPV id string
	 * @throws IBookingException in case of error.
	 */
	public String getOPPVEventIdentifier() throws IBookingException;

}
//[FEATURE_IXTV_END]//
