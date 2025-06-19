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
 *  Task/Module Name    :  com.nds.core.epg.si.event							*
 *  File Name           :  EventBookingPropertiesImpl.java						*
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
 *  $Revision:   1.3  $$Author:   ramarajb  $$Date:   27 Sep 2006 23:10:04  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.xtvsi;

import com.nds.core.epg.videoguard.PurchaseAuxiliaryDataImpl;
import com.nds.core.epg.videoguard.PurchaseImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.content.management.Folder;
import com.nds.epg.system.DiskPartitionType;
import com.nds.epg.videoguard.Purchase;
import com.nds.epg.videoguard.PurchaseAuxiliaryData;
import com.nds.epg.videoguard.PurchaseOption;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingPriority;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.DiskStoreType;
import com.nds.epg.xtvsi.ManualRecordFrequency;
import com.nds.epg.xtvsi.XTVManager;

/**
 * <p>
 * <code>BookingOptionsImpl</code> provides an implmentation for the
 * BookingOptions interface.
 * </p>
 *
 * <p>
 * It provides methods for the application to get/set the event booking
 * properties.
 * </p>
 */
public class BookingOptionsImpl extends BookingOptions {

	private PurchaseImpl ppvData = null;
	
	private PurchaseAuxiliaryDataImpl auxPpvData = null;

	private Folder folder = null;

	private String manualRecordTitle = null;

	private long bookingPriority = BookingPriority.EXPLICIT_EVENT;

	private long finalExpirationDate = 0;

	private int recordStartTime = 0;

	private int recordDuration = 0;

	private int diskStoreType = DiskStoreType.NON_RESIDENT;

	private int bookingType = BookingType.SCHEDULER_RECORD;

	private int diskPartionType = DiskPartitionType.USER;

	private int copyToDevice = JNI.FALSE;

	private int isPlaybackAllowed = JNI.FALSE;

	private int manualRecordFrequency = ManualRecordFrequency.ONCE;

	private int manualRecordEndTime = 0;

	private int numberOfRecordingsOnDisk = 0;

	private int autoDeleteAllowed = JNI.FALSE;

	// private int startExtensionDuration = 0;
	//
	// private int endExtensionDuration = 0;

	private int manualRecordSelectDays = 0;

	private int offerType = BookingOptions.PURCHASED_OFFER_TYPE_NONE;

	private int targetType = XTVManager.TARGET_TYPE_LOCAL_PVR;

	public BookingOptionsImpl() {
		this.bookingPriority = BookingPriority.EXPLICIT_EVENT;
		this.diskStoreType = DiskStoreType.NON_RESIDENT;
		this.bookingType = BookingType.SCHEDULER_RECORD;
		this.diskPartionType = DiskPartitionType.USER;
		this.copyToDevice = JNI.FALSE;
		this.manualRecordFrequency = ManualRecordFrequency.ONCE;
		this.recordStartTime = 0;
		this.recordDuration = 0;
		this.manualRecordEndTime = 0;
		this.numberOfRecordingsOnDisk = 0;
		this.manualRecordTitle = null;
		this.autoDeleteAllowed = JNI.FALSE;
		this.manualRecordSelectDays = 0;
		this.offerType = BookingOptions.PURCHASED_OFFER_TYPE_NONE;
		this.auxPpvData = null;
		this.targetType = XTVManager.TARGET_TYPE_LOCAL_PVR;
	}

	public BookingOptionsImpl(final int bookingType) {
		this.bookingPriority = BookingPriority.EXPLICIT_EVENT;
		this.diskStoreType = DiskStoreType.NON_RESIDENT;
		this.bookingType = bookingType;
		this.diskPartionType = DiskPartitionType.USER;
		this.copyToDevice = JNI.FALSE;
		this.manualRecordFrequency = ManualRecordFrequency.ONCE;
		this.recordStartTime = 0;
		this.recordDuration = 0;
		this.manualRecordEndTime = 0;
		this.numberOfRecordingsOnDisk = 0;
		this.manualRecordTitle = null;
		this.autoDeleteAllowed = JNI.FALSE;
		this.manualRecordSelectDays = 0;
		this.offerType = BookingOptions.PURCHASED_OFFER_TYPE_NONE;
		this.auxPpvData = null;
		this.targetType = XTVManager.TARGET_TYPE_LOCAL_PVR;
	}

	public int getDiskStoringType() {
		return this.diskStoreType;
	}

	public void setDiskStoringType(final int diskStoreType) {
		this.diskStoreType = diskStoreType;
	}

	public int getBookingType() {
		return this.bookingType;
	}

	public void setBookingType(final int bookingType) {
		this.bookingType = bookingType;
	}

	public int getOfferType() {
		return this.offerType;
	}

	public void setOfferType(int offerType) throws IllegalArgumentException {
		if ((offerType < BookingOptions.PURCHASED_OFFER_TYPE_NONE) || (offerType > BookingOptions.PURCHASED_OFFER_TYPE_ISU)) {
			throw new IllegalArgumentException();
		}
		this.offerType = offerType;
	}

	public int getDiskPartionType() {
		return this.diskPartionType;
	}

	public void setDiskPartionType(final int partionId) {
		this.diskPartionType = partionId;
	}

	public long getpriority() {
		return this.bookingPriority;
	}

	public void setpriority(final long priority) {
		this.bookingPriority = priority;
	}

	public void setPPVData(final Purchase ppvData) {
		this.ppvData = (PurchaseImpl) ppvData;
	}

	public void setPPVData(final int purchaseType, final PurchaseOption purchaseOption) {
		final PurchaseImpl purchase = new PurchaseImpl();
		purchase.setPPVInfoFromPurchaseOption(purchaseType, purchaseOption);
		setPPVData(purchase);
	}

	public Purchase getPPVData() {
		return this.ppvData;
	}

	public boolean getCopyFlag() {
		boolean ret = false;
		if (this.copyToDevice == JNI.TRUE) {
			ret = true;
		} else {
			ret = false;
		}
		return ret;
	}

	public void setCopyFlag(final boolean copyToDevice) {
		if (copyToDevice == true) {
			this.copyToDevice = JNI.TRUE;
		} else {
			this.copyToDevice = JNI.FALSE;
		}
	}

	/**
	 * Method returns true/false to specify whether the progressive playback is
	 * allowed or not.
	 *
	 * @return boolean which shows progressive playback is allowed or not.
	 */
	public boolean getProgressivePlaybackOption() {
		return (this.isPlaybackAllowed != JNI.FALSE);
	}

	/**
	 * Method set the booking option of an event. It can be normal playback or
	 * progressive playback.
	 *
	 * @param boolean
	 *            progressive playback is allowed or not.
	 */
	public void setProgressivePlaybackOption(final boolean isAllowed) {
		if (isAllowed == true) {
			this.isPlaybackAllowed = JNI.TRUE;
		} else {
			this.isPlaybackAllowed = JNI.FALSE;
		}
	}

	public void setManualRecordFrequency(final int frequency) {
		this.manualRecordFrequency = frequency;
	}

	public int getManualRecordFrequency() {
		return this.manualRecordFrequency;
	}

	public void setManualRecordStartTime(final int startTime) {
		this.recordStartTime = startTime;
	}

	public void setManualRecordDuration(final int duration) {
		this.recordDuration = duration;
	}

	public void setManualRecordTitle(final String title) {
		if (title != null) {
			this.manualRecordTitle = title;
		}
	}

	public void setManualRecordEndTime(final int endTime) {
		this.manualRecordEndTime = endTime;
	}

	public void setNumberOfActiveRecordingsOnDisk(final int numberOfRecordings) {
		this.numberOfRecordingsOnDisk = numberOfRecordings;
	}

	public void setAutoDeleteOption(final boolean deleteAllowed) {
		if (deleteAllowed == true) {
			this.autoDeleteAllowed = JNI.TRUE;
		} else {
			this.autoDeleteAllowed = JNI.FALSE;
		}
	}

	public void setFinalExpirationDate (final long fed){
		this.finalExpirationDate = fed;
	}

	// public int getStartTimeExtension(int duration) {
	// return this.startExtensionDuration;
	// }
	//
	// public void setStartTimeExtension(int duration) {
	// this.startExtensionDuration = duration;
	// }
	//
	// public int getEndTimeExtension(int duration) {
	// return this.endExtensionDuration;
	// }
	//
	// public void setEndTimeExtension(int duration) {
	// this.endExtensionDuration = duration;
	// }
	public void setManualRecordSelectDays(int selectDays) throws IllegalArgumentException {
		selectDays = (selectDays & 0xFF);
		if ((selectDays & 0x80) == 0x80 || selectDays == 0x00) {
			throw new IllegalArgumentException();
		}
		this.manualRecordSelectDays = selectDays;
	}

	public int getManualRecordSelectDays() {
		return this.manualRecordSelectDays;
	}

	public void setFolder(final Folder folder) {
		if (folder == null){
			throw new IllegalArgumentException();
		}
		this.folder  = folder;
	}

	public Folder getFolder() {
		return this.folder;
	}

	public void setPPVAuxData(PurchaseAuxiliaryData ppvAuxData) {
		this.auxPpvData = (PurchaseAuxiliaryDataImpl) ppvAuxData;
	}

	public PurchaseAuxiliaryData getPPVAuxData() {
		return this.auxPpvData;
	}

	public void setPrimeTimeRecordStartTime(final int startTime) throws IllegalArgumentException {
		/* Start time can't be negative. */
		if (startTime < 0) {
			throw new IllegalArgumentException();
		}
		this.recordStartTime = startTime;
	}

	public void setPrimeTimeRecordDuration(final int duration) throws IllegalArgumentException {
		/* ToDo: Read project config for maximum allowed duration. */
		if ((duration <= 0) || (duration > BookingOptions.MAX_PRIMETIME_DURATION)) {
			throw new IllegalArgumentException();
		}
		this.recordDuration = duration;
	}

	public int getTargetType() {
		return this.targetType;
	}

	public void setTargetType(int targetType) {
		if ((targetType < XTVManager.TARGET_TYPE_LOCAL_PVR) || (targetType > XTVManager.TARGET_TYPE_HOME_NETWORK_PVR)) {
			throw new IllegalArgumentException();
		}
		this.targetType = targetType;
	}
}
