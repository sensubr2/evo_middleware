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
 *  File Name           :  BookingOptions.java							*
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
 *  $Revision:   1.3  $$Author:   satisha  $$Date:   Apr 27 2007 17:36:50  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

import com.nds.core.epg.xtvsi.BookingOptionsImpl;
import com.nds.epg.videoguard.Purchase;
import com.nds.epg.videoguard.PurchaseAuxiliaryData;
import com.nds.epg.videoguard.PurchaseOption;
import com.nds.epg.content.management.Folder;
/**
 * <p>
 * <code>BookingOptions</code> provides an interface for the service event
 * booking options(i.e properties).
 * </p>
 *
 * <p>
 * It provides methods for the application to get/set the event booking
 * properties.
 * </p>
 */
public abstract class BookingOptions {

	/**
	 * Offer type none.
	 */
	public static final int PURCHASED_OFFER_TYPE_NONE = 0x0000;

	/**
	 * Offer type indicates the event should not be deleted by disk until user
	 * initiates for deletion.
	 */
	public static final int PURCHASED_OFFER_TYPE_BUY_TO_OWN = 0x0001;
	
	/**
	 * Offer type indicates the event has been purchased using group offer
	 * Applicable for TVOD assets only.
	 */
	public static final int PURCHASED_OFFER_TYPE_TVOD_GROUP = 0x0002;
	
	/**
	 * Offer type indicates the event is subscribed impulsively by the user.
	 * Applicable for Subscription assets which are purchased using IPPV offer.
	 */
	public static final int PURCHASED_OFFER_TYPE_ISU = 0x0003;

	/**
	 * Maximum duration allowed for Prime Time recording.
	 * This is defined here for temporary usage till we have project configuration
	 * implementation. Time is in milliseconds.
	 */
	public static final int MAX_PRIMETIME_DURATION = 24*60*60*1000;
		
	/**
	 * Method returns the instance of Event BookingOptions with default values.
	 *
	 * @return BookingOptions Object
	 */
	static public BookingOptions getBookingOptions() {
		return new BookingOptionsImpl();
	}

	/**
	 * Method returns the instance of Event BookingOptions with default values.
	 *
	 * @return BookingOptions Object
	 */
	public static BookingOptions getBookingOptions(int bookingType) {
		return new BookingOptionsImpl(bookingType);
	}

	/**
	 * Get the disk storing type
	 *
	 * @return the values of com.nds.epg.xtvsi.DiskStoreType
	 */
	public abstract int getDiskStoringType();

	/**
	 * Set the Event to store permanently on disk. This event cannot be
	 * automatically deleted during the conflicts. This flag has to be removed
	 * to delete the event.
	 *
	 * @param diskStoreType
	 *            takes values of com.nds.epg.xtvsi.DiskStoreType
	 */
	public abstract void setDiskStoringType(int diskStoreType);

	/**
	 * Get the booking typr
	 *
	 * @return the values of com.nds.epg.xtvsi.XTVEventBookingType
	 */
	public abstract int getBookingType();

	/**
	 * Set the type of booking.
	 *
	 * @param bookingType
	 *            takes values of com.nds.epg.xtvsi.XTVEventBookingType
	 */
	public abstract void setBookingType(int bookingType);

	/**
	 * Get the offer type by which the event was purchased.
	 *
	 * @return offerType.
	 */
	public abstract int getOfferType();

	/**
	 * Set the offer by which the event was purchased/booked. At present this is
	 * used for those assets which has infinite validity. Eg: If Application
	 * sets the offer type with {@link PURCHASED_OFFER_TYPE_BUY_TO_OWN}, then
	 * the event will not be deleted by XTV. Only the user will be allowed to
	 * delete those events.
	 * 
	 * If the asset is purchased using group offer, then the offerType will be 
	 * set to {@link PURCHASED_OFFER_TYPE_TVOD_GROUP}. This is used in the context of
	 * HEP purchase, where the boxset rental expiry has to be updated in NVRAM
	 * 
	 * If the asset is purchased impulsively, then the offerType will be 
	 * set to {@link PURCHASED_OFFER_TYPE_ISU}. This is used in the context of
	 * HEP purchase, where for such assets rental expiry should not be triggered 
	 * and the event should not be deleted by XTV. Only the user will be allowed to
	 * delete those events.
	 * 
	 * @param offerType
	 *
	 * @throws IllegalArgumentException
	 *             If the offerType is not PURCHASED_OFFER_TYPE_BUY_TO_OWN or PURCHASED_OFFER_TYPE_NONE.
	 */
	public abstract void setOfferType(int offerType)
			throws IllegalArgumentException;

	/**
	 * Set the partion type
	 *
	 * @return the values of com.nds.epg.system.DiskPartitionType
	 */
	public abstract int getDiskPartionType();

	/**
	 * Set the partionId where the event has to be stored on the disk.
	 *
	 * @param partionId
	 *            takes values of com.nds.epg.system.DiskPartitionType
	 */
	public abstract void setDiskPartionType(int partionId);

	/**
	 * Sets the event booking priority
	 *
	 * @param priority
	 *            takes values of com.nds.epg.system.BookingPriority
	 */
	public abstract void setpriority(long priority);

	/**
	 * Get the event booking priority
	 *
	 * @return the values of com.nds.epg.system.BookingPriority
	 */
	public abstract long getpriority();

	/**
	 * It is used to set the PPV Data e.g. getSlotNUmber
	 *
	 * @param ppvData
	 */
	public abstract void setPPVData(Purchase ppvData);

	/**
	 * It is used to set the PPV Data
	 *
	 * @param purchaseType
	 * @param purchaseOption
	 */
	public abstract void setPPVData(int purchaseType,
			PurchaseOption purchaseOption);

	/**
	 * Gets the PPV Data
	 *
	 * @return
	 */
	public abstract Purchase getPPVData();

	/**
	 * Gets the event copy flag
	 *
	 * @return True if copy Flag is Set, Otherwise False
	 */
	public abstract boolean getCopyFlag();

	/**
	 * Sets the event copy flag. which will enable copy content to external
	 * devices(like VCR)
	 *
	 * @param copyToDevice
	 *            <p>
	 *            TRUE - To mark it as to copy to external device. FALSE - To
	 *            mark as not copiable to external device.
	 *            </P>
	 */
	public abstract void setCopyFlag(boolean copyToDevice);

	/**
	 * Method returns true/false to specify whether the progressive playback is
	 * allowed or not.
	 *
	 * @return boolean which shows progressive playback is allowed or not.
	 */
	public abstract boolean getProgressivePlaybackOption();

	/**
	 * Method set the booking option of a PDL event. It can be normal playback
	 * or progressive playback.
	 *
	 * @param boolean
	 *            progressive playback is allowed or not.
	 */
	public abstract void setProgressivePlaybackOption(boolean allowed);

	/**
	 * Set the Manual Record frequency for Manual Recording. This is applicable
	 * only for BookingType.MANUAL_RECORD
	 *
	 * @param frequency
	 *            takes values of com.nds.epg.xtvsi.ManualRecordFrequency
	 */
	public abstract void setManualRecordFrequency(int frequency);

	/**
	 * Set the Manual Record Start Time in mjd format for Manual Recording. This
	 * is applicable only for booking type BookingType.MANUAL_RECORD
	 *
	 * @param startTime
	 *            Start Time in mjd format for Manual Recording.
	 *
	 */
	public abstract void setManualRecordStartTime(int startTime);

	/**
	 * Set the Manual Record duration in Millisecond for Manual Recording. This
	 * is applicable only for booking type BookingType.MANUAL_RECORD
	 *
	 * @param duration
	 *            Duration of Manual Record booking in Millisecond.
	 *
	 */
	public abstract void setManualRecordDuration(int duration);

	/**
	 * Set the Manual Record booking Title for Manual Recording. This is
	 * applicable only for booking type BookingType.MANUAL_RECORD
	 *
	 * @param title
	 *
	 */
	public abstract void setManualRecordTitle(String title);

	/**
	 * Set the Manual Record Expiration Time in mjd for Manual Recording. This
	 * is applicable only for booking type BookingType.MANUAL_RECORD after the
	 * EndTime No Recording will happen on Disk for Manual Recording.
	 *
	 * @param endTime
	 *
	 */
	public abstract void setManualRecordEndTime(int endTime);

	/**
	 * Set the number of active recordings on Disk allowed for the reccurrance
	 * manual record .
	 *
	 * This is applicable only for booking type BookingType.MANUAL_RECORD And
	 * frequency is other than ManualRecordFrequency.ONCE
	 *
	 * Example: if Application sets the setManualRecordFrequency as WEEKDAY, and
	 * setManualRecordStartTime as some future time of MONDAY and
	 * SetNumberOfRecordingsOnDisk as 3 then MONDAY to WEDNESSDAY recording will
	 * happen and on THURSDAY MONDAY's recording will be deleted from disk and
	 * THURSDAY's recording will happen in Disk
	 *
	 * @param numberOfRecordings
	 *
	 */
	public abstract void setNumberOfActiveRecordingsOnDisk(
			int numberOfRecordings);

	// /**
	// * Set the event start time extension in milliSeconds
	// *
	// * @param duration
	// */
	// public abstract void setStartTimeExtension(int duration);
	//
	// /**
	// * Set the event end time extension in milliSeconds
	// *
	// * @param duration
	// */
	// public abstract void setEndTimeExtension(int duration);
	//
	// /**
	// *
	// * @param duration
	// * @return
	// */
	// public abstract int getStartTimeExtension(int duration);
	// /**
	// *
	// * @param duration
	// * @return
	// */
	// public abstract int getEndTimeExtension(int duration);

	/**
	 * <p>
	 * Below method can be used to set the delete on boot up property. If
	 * application wants to delete this specific booking on boot up from disk
	 * then they need to set the same at the time of booking itself.
	 * </p>
	 * <p>
	 * If application set this property as true while booking of event then this
	 * event will be deleted automatically from disk during next boot up. This
	 * propertie will help to delete the unused content from disk like trailers
	 * etc.
	 * </p>
	 *
	 * @param deleteAllowed -
	 *            Boolean need to set true/false based on delete is allowed or
	 *            not on next boot up. [true:- delete on boot up, false:-don’t
	 *            delete on boot up]
	 *
	 */
	public abstract void setAutoDeleteOption(boolean deleteAllowed);

   	/**
	 * Set the final expiration date for the asset.
	 *
	 * @param long
	 *         Final Expiration Date
	 */
	public abstract void setFinalExpirationDate(long fed);

	/**
	 * Set the selected days when Manual Record frequency is SELECT_DAYS for
	 * Manual Recording. This is applicable only for BookingType.MANUAL_RECORD
	 *
	 * @param selectDays
	 *            bit field mapping to store the recurring days of the week. The
	 *            values are defined in ManualRecordSelectDays interface.
	 *            Application has to do logical ORing of the constants if more than a day is selected.
	 *
	 * {@link com.nds.epg.xtvsi.ManualRecordSelectDay#SUNDAY}
	 *
	 * @throws IllegalArgumentException
	 *             If the parameter MSB is 1 or parameter is zero
	 */
	public abstract void setManualRecordSelectDays(int selectDays)
			throws IllegalArgumentException;

	/**
	 * Get the selected days when Manual Record frequency is SELECT_DAYS for
	 * Manual Recording. This is applicable only for BookingType.MANUAL_RECORD
	 *
	 * @return mask of the constants defined in ManualRecordSelectDay interface
	 *         as set by application using setManualRecordSelectDays
	 *
	 * {@link com.nds.epg.xtvsi.ManualRecordSelectDay#SUNDAY}
	 */
	public abstract int getManualRecordSelectDays();

		/**
	 * Set the folder under which the events will be presented. 
	 * @param Folder
	 *            Folder to be associated with the booking
	 *
	 * {@link com.nds.epg.content.management.Folder}
	 *
	 * @throws IllegalArgumentException
	 *             If the Folder is null.
	 */
	public abstract void setFolder(Folder folder);
			
	/**
	 * Get the Folder that is currently set. 
	 *
	 * @return Folder 
	 * 			If there is no Folder explicitly set, by default this will be null.
	 *
	 * {@link com.nds.epg.content.management.Folder}
	 */
	public abstract Folder getFolder();

	/**
	 * Sets the auxiliary data like purchase type (DOMAIN or DEVICE), offer id
	 * etc.
	 * 
	 * @param ppvAuxData
	 *            Auxiliary data associated with head end purchase.
	 */
	public abstract void setPPVAuxData(PurchaseAuxiliaryData ppvAuxData);

	/**
	 * Gets the auxiliary purchase data.
	 * 
	 * @return PurchaseAuxiliaryData associated with the asset.
	 */
	public abstract PurchaseAuxiliaryData getPPVAuxData();

	/**
	 * Set the Prime Time Record Start Time in seconds 
	 * This is in the timestamp format and EPG shall pass it in UTC time.
	 * 
	 * @see com.nds.epg.appbase.EPGTime#convertLocalTimeToUTCTime() 
	 *
	 * This is applicable only for booking type BookingType.PRIME_TIME.
	 *
	 * @param startTime
	 *            Start Time for Prime Time Recording in seconds.
	 * @throws IllegalArgumentException
	 *             If the startTime is less than 0.
	 */
	public abstract void setPrimeTimeRecordStartTime(int startTime)
			throws IllegalArgumentException;

	/**
	 * Set the the Prime Time Record duration in milliseconds. This is
	 * applicable only for booking type BookingType.PRIME_TIME
	 *
	 * @param duration
	 *            Duration of Prime Time Record booking in milliseconds.
	 *
	 * @throws IllegalArgumentException
	 *             If the duration is greater than maximum allowed duration
	 *             which is project configurable.
	 */
	public abstract void setPrimeTimeRecordDuration(int duration) throws IllegalArgumentException;

	/**
	 * Get the target type set for booking
	 *
	 * @return the values of {@link XTVManager#TARGET_TYPE_LOCAL_PVR} or
	 *         {@link XTVManager#TARGET_TYPE_HOME_NETWORK_PVR}
	 */
	public abstract int getTargetType();
	
	/**
	 * Set the target type where the booking has to be made.
	 * 
	 * @param targetType
	 *            can be either {@link XTVManager#TARGET_TYPE_LOCAL_PVR} or
	 *            {@link XTVManager#TARGET_TYPE_HOME_NETWORK_PVR}
	 *
	 * @throws IllegalArgumentException
	 *             if targetType other than
	 *             {@link XTVManager#TARGET_TYPE_LOCAL_PVR} or
	 *             {@link XTVManager#TARGET_TYPE_HOME_NETWORK_PVR}
	 */
	public abstract void setTargetType(int targetType);
}

