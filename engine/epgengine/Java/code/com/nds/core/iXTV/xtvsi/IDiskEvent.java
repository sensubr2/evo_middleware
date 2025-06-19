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
 *  File Name           :  IDiskEvent.java                  						*
 *  Author              :
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with disk events	       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   KirtiK  $$Date:   Oct 1 2007 $ 				*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi;

//[FEATURE_IXTV_START]//
import com.nds.core.si.event.IEvent;

/**
 * <p>
 * <code>IDiskEvent</code> is an interface represents the XTV Disk event and provides methods for accessing 
 * these events which are stored on the Disk.
 * </p>
 *
 *
 */

public interface IDiskEvent extends IEvent {

	/**
	 * Method returns the event booking type.
	 *
	 * @return gives the values of {@link com.nds.core.iXTV.xtvsi.IBookingType}
	 * @throws IBookingException
	 */
	public int getEventBookingType() throws IBookingException;


	/**
	 * Method returns whether event was viewed from the disk or not.
	 *
	 * @return True if viewed. False if not viewed.
	 * @throws IBookingException in case of error
	 */
	public boolean getEventViewedStatus() throws IBookingException;



	/**
	 * Method returns the an event disk partion type.
	 *
	 * @return the values of {@link com.nds.core.iXTV.xtvsi.IDiskPartitionType}
	 * @throws IBookingException in case of error.
	 */
	public int getEventDiskPartionType() throws IBookingException;



	/**
	 * Method returns whether event is stored permanent or not.
	 *
	 * @return the values of {@link com.nds.core.iXTV.xtvsi.IDiskStoreType}
	 * @throws IBookingException in case of error
	 */
	public int getEventDiskStoreType() throws IBookingException;



	/**
	 * Gets the last played postion of the recorded event.
	 *
	 * @return the position in which last play stopped (in miili-seconds).
  	 * @throws IBookingException in case of error.
	 */
	public int getEventLastPlayedPosition() throws IBookingException;


	/**
	 * Get the Event Name as a string.
	 *
	 * @param parsingRequired
	 *            <p>
	 *            True - if query is to get event name extracted from the
	 *            broadcast Series event title
	 *            False - if query is to get full broadcast Series event title
	 *
	 *  </p>
	 * @return The Event name as  a string
	 */
	public String getEventName(boolean parsingRequired);

	/**
	 * Get the event resolution type of the Event from XTV.
	 *
	 * @return the event resolution type {@link com.nds.core.iXTV.xtvsi.IResolutionType}
	 */
	public int getEventResolutionType();

	/**
	 * Method to get the event final expiration date.
	 *
	 * @return long final expiration date in UTC of the event in seconds.
	 */
	public long getFinalExpirationDate();

	/**
	 * Method to get the event expiration date which is calculated from final expiration date
	 * and Maximum expiration date.
	 *
	 * @return long expiration date in UTC of the event in seconds.
	 */
	public long getExpirationDate();

	/**
	 * Method used to identify whether the contents for this Event is available in disk or not.
	 *
	 * @return true if Event is available in disk, else false.
	 */
	public boolean isContentAvailable();	
	
}
//[FEATURE_IXTV_END]//
