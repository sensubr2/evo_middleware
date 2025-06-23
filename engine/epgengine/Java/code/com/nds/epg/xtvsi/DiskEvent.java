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
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  DiskEvent.java                  						*
 *  Author              :  Kirti Kitekar                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various XTV SI module	       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   KirtiK  $$Date:   Oct 1 2007 $ 				*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

import com.nds.epg.appbase.DVBString;
import com.nds.epg.si.event.Event;
import com.nds.epg.videoguard.Purchase;
import com.nds.epg.videoguard.PurchaseAuxiliaryData;
import com.nds.epg.videoguard.PurchaseOption;
import com.nds.epg.system.DiskException;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.xtvsi.ContentOffsetInfo;

/**
 * <p>
 * <code>DiskEvent</code> is an interface represents the XTV Disk event.
 * </p>
 *
 * <p>
 * <code>DiskEvent</code> interface provides the XTV Disk event methods for the
 * events stored in Disk.
 * </p>
 *
 * <p>
 * <code>DiskEvent</code> interface is extended by <code> XTVEvent</code>
 * interface and <code> PDLEvent </code> interfaces. <code> XTVEvent</code>
 * contains the events that are part of PVR functionality. and
 * <code> PDLEvent </code> contains the events that are downloaded from OIG
 * server.
 * </p>
 *
 * <p>
 * <code>DiskEvent</code>s are differentiated based on their origin.
 * {@link com.nds.core.content.ContentOriginType} specifies the origin type for
 * each event. For events originating from the local STB, properties will be
 * fetched from Native. For events originating over the network like in the case
 * of HomeNetworking solutions (MRDVR, Companion devices etc) or remote network
 * solutions (nPVR), the properties can be obtained via GSA/RMD. Below is a list
 * of API's that can be used to fetch properties for non-local events.<br>
 * <b>Please note that any API not mentioned in the list below, will throw an
 * exception if used for non-local events.</b> <br>
 * List of API's that are supported for HOME_NETWORK / REMOTE_NETWORK content.
 * <ol>
 * <li> {@link #getEventLocator()}</li>
 * <li> {@link #getEventCategory()}
 * <li> {@link #getEventRating()}
 * <li> {@link #getEventContent()}
 * <li> {@link #getEventUserNibble(byte)}
 * <li> {@link #getEventStartTime()}
 * <li> {@link #getEventDuration()}</li>
 * <li> {@link #getEventName()}</li>
 * <li> {@link #getName()}</li>
 * <li> {@link #isPPVEvent()}
 * <li> {@link #getESTXpushFlag()}
 * <li> {@link #setESTXPushFlag()}<li>
 * <li> {@link #isFECMAvailable()}
 * <li> {@link #getEventBookingType()}</li>
 * <li> {@link #getEventViewedStatus()}</li>
 * <li> {@link #getEventDiskEstimatedSize()}</li>
 * <li> {@link #getEventDiskStoreType()}</li>
 * <li> {@link #isSeriesEvent()}
 * <li> {@link #getContentStatus()}</li>
 * <li> {@link #getEventResolutionType()}</li>
 * <li> {@link #setOfferID()}</li>
 * <li> {@link #getOfferID()}</li>
 * <li> {@link #setFecm()}</li>
 * <li> {@link #getServiceType()}</li>
 * <li> {@link #getStarRating()}</li>
 * <li> {@link #getPrice()}</li>
 * <li> {@link #getThumbnailURL()}</li>
 * <li> {@link #getYearOfRelease()}</li>
 * <li> {@link #getSource()}</li>
 * <li> {@link #getOrigin()}</li>
 * <li> {@link #getEventRecordStartTime()} </li>
 * <li> {@link #getEventRecordDuration()}</li>
 * </ol>
 * </p>
 *
 * <p>
 * For {@link com.nds.epg.xtvsi.XTVEvent}& {@link com.nds.epg.xtvsi.PDLEvent},
 * please check the respective java files for the list of supported API's
 * </p>
 */

public interface DiskEvent extends Event {

	/**
	 * XTV private catalog BISS config ID.
	 */
	public static final int XTV_PRIVATE_CATALOG_BISS_CONFIG = 0;

	/**
	 * XTV private catalog EPG bits information.
	 */
	public static final int XTV_PRIVATE_CATALOG_EPG_INFO_BIT = 1;

	/**
	 * Invalid value for UTC booking time offset.
	 */
	public static final int INVALID_UTC_BOOKING_TIME_OFFSET = (0x7FFFFFFF);
	
	/**
	 * Constant to set the client bit mask value to purchase required.
	 * <strong>NOTE</strong> Currently this is being used/set after doing the
	 * temporary booking for a purchasable PDL asset through remote action.
	 */
	public static final int CLIENT_BIT_MASK_PURCHASE_REQUIRED = 0x0001;

	/**
	 * Method informs whether the event is of type a PPV (Pay Per View) or not.
	 *
	 * @return true if PPV Event Otherwise False
	 */
	public boolean isPPVEvent();

	/**
	 * Method informs whether the XPush event is of type EST(XPush event whose expiry is set to never) or not.
	 *
	 * @return true if the XPush event is EST type otherwise False
	 */
	public boolean getESTXpushFlag();

	/**
	 * * Method sets the estXPush flag.
	 * <p>
	 * This method should be called to change the estXPush flag to False if the XPush event in the disk 
	 * is not EST type.
	 * <p>
	 *
	 * @param estXPush
	 *            takes the value of estXPush as false.
	 *
	 * @throws DiskException
	 *             If fails to modify the estXPush flag in the disk
	 */
	public void setESTXPushFlag(boolean estXPush) throws DiskException;

	/**
	 * Method informs whether FECM is available or not on this event
	 *
	 * @return boolean value
	 */
	public boolean isFECMAvailable();

	/**
	 * Method returns the event priority set at booking.
	 *
	 * @return the values of com.nds.epg.xtvsi.BookingPriority
	 */
	public long getEventBookingPriority();

	/**
	 * Method returns the event booking type.
	 *
	 * @return gives the values of com.nds.epg.xtvsi.BookingType
	 * @throws BookingException
	 * @see XTVEvent#getBookingInformation()
	 */
	public int getEventBookingType() throws BookingException;

	/**
	 * * Method sets the event booking type.
	 * <p>
	 * This method should be called to change the BookingType REMIND/REMOTE_BOOK_REMIND to
	 * AUTO_TUNE_REMIND booking type only.
	 * </p>
	 *
	 * @param bookingType
	 *            takes the values of com.nds.epg.xtvsi.BookingType
	 * @throws BookingException
	 *             If booking type is not REMIND or AUTO_TUNE_REMIND
	 */
	public void setEventBookingType(int bookingType) throws BookingException;

	/**
	 * Method returns the Event status of the Disk event.
	 *
	 * @return gives the values of com.nds.epg.xtvsi.XTVEventStatus
	 * @throws BookingException
	 *             If invalid booking type
	 */
	public int getEventBookingStatus() throws BookingException;

	/**
	 * Method returns whether event is viewed or not.
	 *
	 * @return True if viewed. False if not viewed.
	 * @throws BookingException
	 *             If booking type is REMIND or AUTO_TUNE_REMIND
	 * @see XTVEvent#getBookingInformation()
	 */
	public boolean getEventViewedStatus() throws BookingException;

	/**
	 * Methods returns an event record size in kilo bytes.
	 *
	 * @return <p>
	 *         It will return the estimated size for scheduled event size.
	 *         </p>
	 * @throws BookingException
	 *             If booking type is REMIND or AUTO_TUNE_REMIND
	 */
	public int getEventDiskEstimatedSize() throws BookingException;

	/**
	 * Method returns the an event disk partion type.
	 *
	 * @return the values of com.nds.epg.xtv.settings.DiskPartionType
	 * @throws BookingException
	 *             If booking type is REMIND or AUTO_TUNE_REMIND
	 */
	public int getEventDiskPartionType() throws BookingException;

	/**
	 * Sets the disk partion type
	 *
	 * @param partionType
	 *            takes the values of com.nds.epg.xtv.settings.DiskPartionType
	 */
	public void setEventDiskPartionType(int partionType);

	/**
	 * Method returns whether event is stored permanent or not.
	 *
	 * @return the values of com.nds.epg.xtvsi.DiskStoreType
	 * @throws BookingException
	 *             If booking type is REMIND or AUTO_TUNE_REMIND
	 */
	public int getEventDiskStoreType() throws BookingException;

	/**
	 * Method returns whether event is stored permanent or not.
	 *
	 * @param diskStoreType
	 *            takes values of com.nds.epg.xtvsi.DiskStoreType
	 */
	public void setEventDiskStoreType(int diskStoreType);

	/**
	 * Get the purchase information for this event.
	 *
	 * @return Purchase purchase related data.
	 * @throws BookingException
	 *             if Non Ppv Type Booking
	 */
	public Purchase getPurchaseInfo() throws BookingException;

	/**
	 * Sets the Purchase related (PPV) data for this event.
	 *
	 * @param purchaseType
	 *            defines purchase type.
	 * @param purchaseOption
	 *            purchaseOption defines purchase related.
	 * @throws BookingException
	 *             if Non Ppv Type Booking
	 */
	public void setPurchaseInfo(int purchaseType, PurchaseOption purchaseOption)
			throws BookingException;

	/**
	 * Sets the Purchase related (PPV) data for this event.
	 *
	 * @param purchaseInfo
	 *            purchase related data.
	 * @throws BookingException
	 *             if Non Ppv Type Booking
	 */
	public void setPurchaseInfo(Purchase purchaseInfo) throws BookingException;

	/**
	 * Gets the event copy flag.
	 *
	 * @return the copy flag.
	 *         <p>
	 *         TRUE - Event is marked as copied to external device. FALSE -
	 *         Event is not marked as copy to external device.
	 *         </P>
	 * @throws BookingException
	 *             If booking type is REMIND or AUTO_TUNE_REMIND
	 */
	public boolean getEventCopyFlag() throws BookingException;

	/**
	 * Sets the event copy property to external devices(like VCR)
	 *
	 * @param copyToVcr
	 *            <p>
	 *            TRUE - To mark it as to copy to external device. FALSE - To
	 *            mark as not copiable to external device.
	 *            </P>
	 */
	public void setEventCopyFlag(boolean copyToDevice);

	/**
	 * Gets the event copy status.
	 *
	 * @return the copy status.
	 *         <p>
	 *         TRUE - Event is copied to external device. FALSE - Event is
	 *         marked to copy to external device.
	 *         </P>
	 * @throws BookingException
	 *             If booking type is REMIND or AUTO_TUNE_REMIND
	 */
	public boolean getEventCopyStatus() throws BookingException;

	/**
	 * Gets the last played postion of the recorded event.
	 *
	 * @return the position in which last play stopped (in miili-seconds).
	 * @throws BookingException
	 *             If booking type is REMIND or AUTO_TUNE_REMIND
	 */
	public int getEventLastPlayedPosition() throws BookingException;

	/**
	 * Method returns viewing status of the recorded event whether the event is
	 * fully viewed or not.This api should be used in conjuction with
	 * getEventViewedStatus() method
	 *
	 * @return - boolean value of fully viewed status
	 *         <p>
	 *         True - If fully viewed at this instance . False - If not fully
	 *         viewed at this instance.
	 *         </p>
	 */
	public boolean isFullyViewed();

	/**
	 * Returns the status of extent of content stored on disk i.e. none, partial
	 * or complete.
	 *
	 * @return int indicating the status of content stored on disk.
	 * @see ContentStatus
	 */
	public int getContentStatus() throws BookingException;

	/**
	 * Get the Event Name with DVB Encoding of that string. This API will return
	 * full broadcast Series event title if for all {@link BookingType
	 * BookingTypes}, and will not extract the event name by default.
	 *
	 * @return The DVBString object that has language type and String passed.
	 * @see {@link #getEventNameDVBString(boolean parsingRequired)}
	 */
	public DVBString getEventNameWithDVBEncoding();

	/**
	 * Get the Event Name with DVB Encoding of that string.
	 *
	 * @param parsingRequired
	 *            <p>
	 *            True - if query is to get event name extracted from the
	 *            broadcast Series event title for booking type is
	 *            {@link BookingType#XPUSH XPUSH} or
	 *            {@link BookingType#SERIES_RECORD SERIES_RECORD} <br>
	 *            False - if query is to get full broadcast Series event title
	 *            for booking type is push or series. <br>
	 *            For all other {@link BookingType BookingTypes} the event name
	 *            returned as it is irrespective of the parameter
	 *            </p>
	 * @return The DVBString object that has language type and String passed.
	 * @see {@link #getEventNameWithDVBEncoding()}
	 * @see {@link #getName()}
	 */
	public DVBString getEventNameDVBString(boolean parsingRequired);

	/**
	 * Get the event resolution type of the Event from XTV.
	 *
	 * @return the event resolution Type [ i.e. VideoFormatType.TYPE_SD
	 *         /VideoFormatTypee.TYPE_HD/VideoFormatType.TYPE_3D_HD_FC
	 *         /VideoFormatType.TYPE_UHD_4K/VideoFormatType.TYPE_UHD_HDR10
	 *         /VideoFormatType.TYPE_UHD_HDR10_PLUS/VideoFormatType.TYPE_UHD_HLG].
	 */
	public int getEventResolutionType();

	/**
	 * Method to modify the offerID of the event stored in the disk which
	 * is already purchased.
	 * 
	 * @param offerID
	 *	      - offerID retrieved from offer query.
	 *
	 * @throws DiskException
	 *             If fails to modify the offerID stored in disk
	 */
	public void setOfferID(long offerID) throws DiskException;

	/**
	 * Retrieve the offerID from the disk for any event stored on the disk but
	 * still not purchased.
	 *
	 * @return int - offerID 
	 * 
	 */
	public long getOfferID();

	/**
	 * Method to modify the fecm data for the XPush event stored in the disk which 
	 * is purchased.
	 * 
	 * @param fecm
	 *            - fecm byte array containing scrambled bytes retrieved from offer query.
	 *
	 * @throws DiskException
	 *             If fails to modify the fecm data in disk
	 */
	public void setFecm(byte[] fecm) throws DiskException;

	/**
	 * Retrieve the fecm from the disk for any event stored on the disk but
	 * still not purchased.
	 *
	 * @return byte[] - fecm byte array containing scrambled bytes
	 *
	 */
	public byte[] getFecm();

	/**
	 * @deprecated replaced by {@link #getName()}
	 *             <p>
	 *             Method returns the Event Name of the event in the TV(DVB)
	 *             Language which was configured currently for SI database.
	 *             </p>
	 *
	 * @return String of the Event Name in TV Language.
	 * @throws InvalidEventException
	 */
	public String getEventName();

	/**
	 * Method returns the Event Name of the event in the TV(DVB) Language which
	 * was configured currently for SI database. This API will return full
	 * broadcast Series event title if booking type is push or series event.
	 *
	 * @return String of the Event Name in TV Language.
	 * @throws InvalidEventException
	 * @see {@link #getEventNameDVBString(boolean parsingRequired)}
	 * @see {@link #getEventNameWithDVBEncoding()}
	 */
	public String getName();

	/**
	 * Method to modify the event name
	 *
	 * @param eventName
	 *            - new event name given by the user
	 *
	 * @throws DiskException
	 *             If fails to modify the event name in disk
	 */
	public void setName(String eventName) throws DiskException;

	/**
	 * Method to get the event private data which is stored in private catalog.
	 *
	 * @param item_id
	 *            : to specify which data (biss/epg info bits)
	 *            {@link com.nds.epg.xtvsi.DiskEvent#XTV_PRIVATE_CATALOG_BISS_CONFIG}
	 *            - To get the biss config data from private catalog data.
	 *            {@link com.nds.epg.xtvsi.DiskEvent#XTV_PRIVATE_CATALOG_EPG_INFO_BIT}
	 *            - To get the EPG INFO bits from private catalog data.
	 *
	 * @throws DataNotAvailableException
	 *             If event private data is not available in disk.
	 */
	public byte[] getEventPrivateData(int privateCatalogDataType)
			throws DataNotAvailableException, IllegalArgumentException;

	/**
	 * @deprecated Use new method
	 *             {@link com.nds.epg.xtvsi.XTVEvent#getServiceType()}<br>
	 *             Method to get the event service type. Currently this method
	 *             will return the service type only for TV/RADIO. It will not
	 *             return the reset of the service type like SVC_TYPE_TELE_TEXT,
	 *             etc...
	 *
	 * @return It will return event service type.
	 *         {@link com.nds.epg.si.service.DVBService#SVC_TYPE_DIGITAL_TV},
	 *         {@link com.nds.epg.si.service.DVBService#SVC_TYPE_DIGITAL_RADIO}
	 */
	public int getServiceType();

	/**
	 * Method to get the event final expiration date.
	 *
	 * @return long final expiration date of the event.
	 */
	public long getFinalExpirationDate();

	/**
	 * Method to get the event expiration date which is calculated from final expiration date
	 * and Maximum expiration date.
	 *
	 * @return long expiration date of the event.
	 */
	public long getExpirationDate();

	/**
	 * Method returns the event booking time (seconds in UTC) .
	 *
	 * @return Integer value that indicated time in UTC.
	 */
	public int getEventBookingTime();

	/**
	 * Method returns the event booking time offset in seconds. The MSB bit will
	 * indicate the polarity of offset [i.e. negative or positive] as api return
	 * signed integer. <br> This offset can be used to add in UTC time [i.e.
	 * event start time , booking time etc] to get the local time. This api will
	 * return the proper value only if booking type is manual event booking (Once or Recurring)
	 * (i.e. {@link BookingType#MANUAL_RECORD}) else it will be default value
	 * (i.e. {@link #INVALID_UTC_BOOKING_TIME_OFFSET}).
	 *
	 * @return Integer value that indicate booking time offset.
	 */
	public int getBookingTimeOffset();

	/**
	 * Method informs that event which is recorded by user is CA compatible or
	 * not with the present smart card.
	 *
	 * @return True if event is CA compatible, else false.
	 */
	public boolean isCACompatible();

	/**
	 * Method returns the various event record(/download) status reasons i.e. it
	 * returns the reasons for an event being successfully or partially
	 * recorded/downloaded or even failed. This is a generic method which can be
	 * used for both XTV & PDL events.
	 *
	 *
	 * @return The values of {@link com.nds.epg.xtvsi.RecordReasonCode}
	 *
	 * @throws BookingException
	 *             If booking type is REMIND or AUTO_TUNE_REMIND or
	 *             REMOTE_BOOK_REMIND.
	 * @see XTVEvent#getBookingInformation()
	 */
	public int getEventRecordReasonCode() throws BookingException;

	/**
	 * Method returns the event record(/download) start time in the UTC time
	 * format(number of seconds since from 01-JAN-1970). This is a generic
	 * method which can be used for both XTV & PDL events.
	 *
	 * @return The event record/download start time.
	 *
	 * @throws BookingException
	 *             If booking type is REMIND or AUTO_TUNE_REMIND or
	 *             REMOTE_BOOK_REMIND.
	 */
	public int getEventRecordStartTime() throws BookingException;

	/**
	 * Method returns the event record(/download) duration in milliseconds. This
	 * is a generic method which can be used for both XTV & PDL events.
	 *
	 * @return The event duration in milliseconds.
	 *
	 * @throws BookingException
	 *             If booking type is REMIND or AUTO_TUNE_REMIND or
	 *             REMOTE_BOOK_REMIND.
	 */
	public int getEventRecordDuration() throws BookingException;

	/**
	 * Method returns an event record(/download) size in kilobytes. This is a
	 * generic method which can be used for both XTV & PDL events.
	 *
	 * @return It will return the actual disk size occupied for the event
	 *         already recorded/recording or downloading/downloaded.
	 *
	 * @throws BookingException
	 *             If booking type is REMIND or AUTO_TUNE_REMIND or
	 *             REMOTE_BOOK_REMIND.
	 */
	public int getEventDiskRecordSize() throws BookingException;

//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]// || //[FEATURE_MR_DVR_SERVER_START]//

	/**
	 * Method used to identify whether the event is being remotely
	 * played by some UPNP device.
	 *
	 * @return true if event is remotely played, else false.
	 *
	 */
	public boolean isPlayingRemotely();
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]// || //[FEATURE_MR_DVR_SERVER_END]//
	/**
	 * This method returns the storage location of the event
	 *  application should ensure this is called for an event recorded on external
	 *  disk only if it is connected, else this API will return internal by default
	 * @return The values of {@link com.nds.epg.xtvsi.EventStorageLocation}
	 */
	public int getEventStorageLocation();

	/**
	 * Method used to identify whether the content for this Event is available in the connected disk or not.
	 *
	 * @return true if Event is available in disk, else false.
	 */
	public boolean isContentAvailable();
	
	/**
	 * Method returns client bit value from XCatalog
	 * (E_XCATALOG_PROP_CLIENT_BITS).
	 * 
	 * @throws DataNotAvailableException
	 *             If data is not available.
	 * 
	 * @return clientBitMask - The value of client bits.
	 */
	public int getEventClientBits() throws DataNotAvailableException;

	/**
	 * Method used to update (set/reset) client bit property value in XCatalog.<br>
	 * Currently only 1 bit is being used for remote action update out of 16
	 * bits. Other bits can be used later as per the requirement remote action. <br>
	 * Ex - When a PDL booking request RemoteActionType.PDL_EVENT_BOOKING_EX
	 * comes from CD and if asset is purchasable then application does temporary
	 * booking XTVManager.addEventBooking(com.nds.core.content.Content,
	 * com.nds.epg.xtvsi.BookingOptions)and set the client bits value
	 * CLIENT_BIT_MASK_PURCHASE_REQUIRED. And then application sends the
	 * response to CD with temporary booking ID. Later UMS client reads this
	 * property and understands that temporary booking is been made because the
	 * asset is purchasable and it has to be purchase before download. So it
	 * propagate the same to CD and CD App takes the appropriate action.NOTE:
	 * Application has to reset purchase required client bit
	 * CLIENT_BIT_MASK_PURCHASE_REQUIRED once the temporary booking is no more
	 * exists i.e. when they committees
	 * XTVManager.commitEventBooking(com.nds.epg.si.event.EventLocator, int) the
	 * booking. To reset the particular client bit application has to just call
	 * the same API with second param (set) with FALSE. <br>
	 * To reset the particular client bit application has to just call the same
	 * API with second param (set) with FALSE.
	 * 
	 * 
	 * @param clientBitMask
	 *            bit values
	 * @param set
	 *            This is a boolean value which defines whether the
	 *            clientBitMask values needs to be set or reset in Xcatlog. If
	 *            the value is true then clientBitMask values will be set, and
	 *            if it is false then it will be reset.
	 * 
	 * @throws DiskException
	 *             If fails to modify the value.
	 * 
	 * @throws IllegalArgumentException
	 *             If invalid clientBitMask is passed.
	 */
	public void updateEventClientBits(int clientBitMask, boolean set)
			throws DiskException;

	/**
	 * Method used to know whether current Event is booked temporary in XCatalog
	 * or not. <br>
	 * If application does a booking {@link XTVManager#addEventBooking()}, and
	 * doesn't commit {@link XTVManager#commitEventBooking()} then this API
	 * returns TRUE else FALSE.
	 * 
	 * @return Ture if the event is booked temporary else FASLE.
	 */
	public boolean isTempEvent();

	/**
	 * Get the auxiliary data associated with head end purchase for this event.
	 * 
	 * @return PurchaseAuxiliaryData Auxiliary data related to head end
	 *         purchase. {@link com.nds.epg.videoguard.PurchaseAuxiliaryData}
	 * @throws BookingException
	 *             for remote events.
	 */
	public PurchaseAuxiliaryData getPurchaseAuxiliaryInfo()
			throws BookingException;

	/**
	 * Set the auxiliary data associated with head end purchase for this event.
	 * 
	 * @param ppvAuxData
	 *            Auxiliary data related to head end purchase.
	 *           {@link com.nds.epg.videoguard.PurchaseAuxiliaryData}
	 * @throws BookingException
	 *             for non-HEP events or remote events.
	 */
	public void setPurchaseAuxiliaryInfo(PurchaseAuxiliaryData ppvAuxData)
			throws BookingException;

	/**
	 * Get the offer type by which the event was purchased/booked. Application
	 * can set the offer type during the booking by
	 * {@link com.nds.epg.xtvsi.BookingOptions#setOfferType()}
	 * 
	 * @return offerType
	 */
	public int getOfferType();

//[FEATURE_SYNC_AND_GO_START]//
	/**
	 * This method will return the array of sideload info for the specified
	 * program
	 * 
	 * @return Array of sideload info - {@link SideloadInfo}
	 * 
	 * @throws BookingException
	 *             If there are no transcoding entries or if XTV call fails
	 */
	public SideloadInfo[] getSideloadInfo() throws BookingException;
//[FEATURE_SYNC_AND_GO_END]//

	/**
	 * Method to set the offset information such as introduction, summary, credit, etc.
	 *
	 * @param offset
	 *          Contains the offset duration
	 *
	 * @throws IllegalArgumentException
	 *             If null passed or other than ContentOffsetInfo passed.
	 */
	public void setOffsetInfo(ContentOffsetInfo[] offsetInfo) throws BookingException;

	/**
	 * Method to get the offset information such as introduction, summary, credit, etc.
	 *
	 * @return Array of offset info - {@link ContentOffsetInfo}
	 *
	 * <strong>NOTE:</strong> Application shall register StreamOffsetListener
	 *          via StreamManager.registerListener() to get the offset reached notification.
	 *
	 * @throws BookingException
	 *             If there are no offset info present or if XTV call fails
	 */
	public ContentOffsetInfo[] getOffsetInfo() throws BookingException;

	/**
	 * Gets the event archived status.
	 *
	 * @return the archive status.
	 *         <p>
	 *         TRUE - Event is archived. FALSE - Event is not archived.
	 *         </P>
	 * @throws BookingException
	 *             If booking type is REMIND or AUTO_TUNE_REMIND
	 */
	public boolean getEventArchiveStatus() throws BookingException;

	/**
	 * Sets the event Archive state
	 *  @param archiveState
	 *         <p>
	 *         TRUE - Event is archived. FALSE - Event is not archived.
	 *         </P>
	 */
	public void setEventArchiveStatus(boolean archiveState);

	/**
	 * This method gets the event episode number.
	 *
	 * @return It will return the event episode number.
	 */
	public int getEpisodeNumber();

	/**
	 * This method gets the event season number.
	 *
	 * @return It will return the event season number.
	 */
	public int getSeasonNumber();
}
