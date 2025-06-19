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
 *  Project Name        :  NDS Core EPG Engine                                             	*
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi									*
 *  File Name           :  iXTVManager.java                                   	*
 *  Author              :                                        	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  class for managing the event database stored in the PVR database(HDD)		          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0.1.4  $$Author:   dipankard  $$Date:   Jun 04 2007 23:11:16  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi;

//[FEATURE_IXTV_START]//
import com.nds.core.iXTV.xtvsi.internal.IXTVManagerImpl;
import com.nds.core.si.event.IEventFilter;
import com.nds.core.si.event.IEventList;
import com.nds.core.si.event.IEventLocator;
import com.nds.core.si.event.IEventNotFoundException;
import com.nds.core.util.InvalidLocatorException;


/** 
 * <p>
 * <code>IXTVManager</code> is the singleton class for managing the
 *event database stored in the PVR database(HDD).
 * </p>
 *
 * <p>
 * <code>IXTVManager</code> will provide the functionality to access the SI
 * database which consists of XTV SI event information.
 * </p>
 */
public abstract class IXTVManager {

	/**
	 * Private static instance of the SI manager.
	 */
	private static IXTVManager _Instance = null;

	/**
	 * Method returns Singleton IXTVManager handle for the application.
	 * Application can perform SI operation(like PVR Event reterieval) using this.
	 *
	 * @return an Instance of the XTV SI Manager.
	 */
	public static IXTVManager getInstance() {
		if (_Instance == null) {
			_Instance = new IXTVManagerImpl();
		}
		return _Instance;
	}

	/**
	 * Gets Xtv Event list with the given event filter & sort type. Used for the
	 * Content display purpose.
	 *
	 * @param eventFilter
	 *            takes IXTVEventFilter object
	 * @param sortType
	 *            takes the values of {@link com.nds.core.iXTV.xtvsi.ISortType }
	 *
	 * @return XTV EventList corresponding to given event filter & Sort type.
	 *
	 * @throws IBookingException in case of error.
	 *
	 */
	public abstract IEventList getXTVEventList(IEventFilter eventFilter,
			int sortType) throws IBookingException;

	/**
	 * Method can be used to check whether the event has been booked or not. If
	 * this API find any occurrence of this locator in catalog then it will
	 * return the appropriate booking type.
	 * 
	 * @param evtLoc
	 *            Reference the {@link com.nds.core.si.event.IDVBEventLocator}
	 *            which needs to checked for booking status.
	 * 
	 * @return	If the event is not booked then it will return{@link IBookingType.NONE}.
	 * 			If the return value is other than {@IBookingType.NONE},then event is booked.
	 * 
	 * @see IBookingType
	 * 
	 * @throws IllegalArgumentException
	 *             This exception will be thrown if the passed locator is null.
	 * @throws InvalidLocatorException
	 *             If the passed locator is not a reference of
	 *             {@link com.nds.core.si.event.IDVBEventLocator}
	 */
	public abstract int isEventBooked(IEventLocator evtLoc)
			throws InvalidLocatorException;

	/**
	 * Method to book add an event with the XTV database.
	 * 
	 * @param evtLoc
	 *            Locator{@link com.nds.core.si.event.IDVBEventLocator}
	 *            information of the event to be booked.
	 * @param evtBookingoptions
	 *            Reference of {@link IBookingOptions} which defines the booking
	 *            options related to the event.
	 * 
	 * @throws IllegalArgumentException
	 *             if passed locator is not of type
	 *             {@link com.nds.core.si.event.IDVBEventLocator}
	 * 
	 * @throws IBookingException
	 *             If booking failed OR already booked for same booking type OR
	 *             Exceeds maximum bookings OR If event is already expired.<br>
	 *             For Cardless feature BookingException will be thrown if card
	 *             is not inserted OR if card is not paired OR if XTV bit on
	 *             card is not set
	 * @throws InvalidLocatorException 
	 * @throws IEventNotFoundException 
	 */
	public abstract void bookEvent(IEventLocator evtLoc,
			IBookingOptions evtBookingoptions) throws IBookingException,
			InvalidLocatorException, IEventNotFoundException;
}
//[FEATURE_IXTV_END]//
