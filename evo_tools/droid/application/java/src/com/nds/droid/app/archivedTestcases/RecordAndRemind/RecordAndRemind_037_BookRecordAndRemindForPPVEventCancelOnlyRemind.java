/****************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ****************************************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemind_037_BookRecordAndRemindForPPVEventCancelOnlyRemind.java
 *  Author                  :  Asif Kamal
 *
 *****************************************************************************************************/


package com.nds.droid.app.testcases.RecordAndRemind;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.Locator;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.Purchase;
import com.nds.epg.videoguard.PurchaseMode;
import com.nds.epg.videoguard.PurchaseOption;
import com.nds.epg.videoguard.PurchaseOptionList;
import com.nds.epg.videoguard.PurchaseStatus;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.BookingTypes;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;

/*
 *Book an future event for recording first and then book for reminder also, after both booking cancel only remind
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *get an IPPV event
 *purchase the event 
 *book the same event for record
 *verify event is booked for record type
 *book the same event for remind also
 *verify event is booked for remind type 
 *create list for booked event
 *cancel the booked event for only remind type
 *receive the canceled notification 
 *pass the testcase if event is canceled for only remind type
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class RecordAndRemind_037_BookRecordAndRemindForPPVEventCancelOnlyRemind extends TestCase 
	implements CAStatusListener, XTVEventListener {

	private String testCaseName = "RecordAndRemind_037_BookRecordAndRemindForPPVEventCancelOnlyRemind";
	private TestCaseParam tcp = null;
	private RecordHelper recordHelper = null;
	private RecordAndRemindHelper recRemindHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRemindAndRecordBooking = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForRemindAndRecordBooking = null;
	private boolean result;
	
	public Purchase purchase;
	public PurchaseOption purchaseOption;
	private PurchaseOptionList purchaseOptionList;
	public boolean purchaseSuccessfull = false;
	public boolean isPurchasable = false;
	public boolean override;
	public byte[] password = new byte[4];
	public boolean passwordVerification;
	private boolean isCancelled = false;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
		.debug(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = true;
		int index = 0;
		try {
			recordHelper = new RecordHelper();
			recRemindHelper = new RecordAndRemindHelper();
			serviceListHelper = new ServiceListHelper();
			dvbEpgServiceList = serviceListHelper
								.getServiceListWithAllServices();
			if ((dvbEpgServiceList != null)
					&& (dvbEpgServiceList.size() > RecordAndRemindSuite.ZERO_VALUE_MASK)) {
				TestLog
				.debug("dvbEpgServiceList size is : "+dvbEpgServiceList.size());
				
				index = dvbEpgServiceList
						.findService(ParameterExtractor.getIntParamValue(tcp, "serviceChannelForPPV"));
				TestLog
				.info("index value is : "+index);
				
				dvbServiceForRemindAndRecordBooking = (DVBService) dvbEpgServiceList
														.get(index);
				TestLog
				.info("dvbServiceForRemindBooking channel no  : "+dvbServiceForRemindAndRecordBooking.getServiceChannelNumber());
				
				dvbEventList = recRemindHelper
								.getEventList(dvbServiceForRemindAndRecordBooking);
				if ((dvbEventList != null) 
						&& (dvbEventList.size() > RecordAndRemindSuite.ONE_VALUE_MASK)) {
					TestLog
					.debug("Event list size is  : "+ dvbEventList.size());
					
			    	eventForRemindAndRecordBooking = (DVBEvent) ReminderOperartion
											.getFutureEventForBooking(dvbEventList);
				
					TestLog
					.info("eventForRemindAndRecordBooking name is : "
							+eventForRemindAndRecordBooking.getEventName());
					TestLog
					.info("event  is PPV ? " + eventForRemindAndRecordBooking.isPPVEvent());
					
					VideoGuardManager.getInstance()
						.registerCAStatusListener(this);
					VideoGuardManager.getInstance()
						.requestPurchaseOption(eventForRemindAndRecordBooking.getEventLocator());
					stall(RecordAndRemindSuite.STALL_WAIT_TIME);
				} else {
					/*FAIL THE TEST CASE */
					TestLog
					.info("dvbEventList is null or size less than one");
					status = false;
				}
			} else {
				/*FAIL THE TEST CASE */
				TestLog
				.info("dvbEpgServiceList is null or size less than one");
				status = false;
			}
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
			status = false;
		} 
		TestLog
		.debug(testCaseName + "  init() : end ");
		return status;
	}
	
	public void execute() {
		TestLog
		.debug(testCaseName + "  execute() : start ");
		int bookingType = BookingTypes.BOOKING_TYPE_UNKNOWN_MASK;
		boolean bookedForRemind = false;
		XTVEventList xtvEventList = null;
		XTVEvent xtvEvent = null;
		if(isPurchasable) {
			try {
				/*
				 * getting booking type BOOKING_TYPE_SCHEDULER_RECORD as booked for record
				 * */
				bookingType = RecordAndRemindHelper
						.getBookingType(eventForRemindAndRecordBooking, BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD);
				if(bookingType == BookingTypes.BOOKING_TYPE_SCHEDULER_RECORD) {
					ReminderOperartion
						.deleteAllReminders();
					
					/*
					 * going to book for REMIND
					 * */
					recRemindHelper
						.bookForUpdateRemind(eventForRemindAndRecordBooking,
								BookingType.REMIND, true);
					recRemindHelper
						.commitRemind();
					
					/*
					 * getting booking type BOOKING_TYPE_REMIND as booked for remind
					 * */
					bookingType = RecordAndRemindHelper
							.getBookingType(eventForRemindAndRecordBooking, BookingTypes.BOOKING_TYPE_REMIND);
					if(bookingType == BookingTypes.BOOKING_TYPE_REMIND) {
						bookedForRemind = true;
					}
				} else {
					TestLog
					.info("not booked for recording");
				}
			
				if(bookedForRemind) {
					TestLog
					.info("booked for remind");
					
					/*
					 * getting xtvEventList for BOOKED and validating
					 * */
					xtvEventList = recRemindHelper
							.getXTVEventListForType(XTVFilterType.BOOKED);
					if((xtvEventList != null)
							&& (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
						xtvEvent = (XTVEvent) xtvEventList
								.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
						
						if(xtvEvent.getName().equals(eventForRemindAndRecordBooking.getEventName())) {
							TestLog
							.debug("xtvEvent is matched with eventForRemindAndRecordBooking");
							XTVManager.getInstance()
								.registerXTVListener(XTVManager.XTV_NOTIFY_CANCELED_MASK, this);

							/*
							 * canceling event for BOOKING_TYPE_REMIND
							 * */
							RecordAndRemindHelper
				 				.cancelBookingForType(xtvEvent, BookingTypes.BOOKING_TYPE_REMIND);
							TestLog
							.info("remind event is canceled");
							isCancelled = true;
							stall(RecordAndRemindSuite.STALL_WAIT_TIME);
						} else {
							TestLog
							.info("event not matching");
						}
					} else {
						TestLog
						.info("xtvEventList is null or greater than one");
					}
				}
			} catch (Exception e) {
				RecordAndRemindSuite.printException(e);
			} 
		} else {
			TestLog
			.info("event not purchasable in execute()");
		}
		TestLog
		.debug(testCaseName + "  execute() : end ");
	}
	
	public void unInit() {
		TestLog
		.debug(testCaseName + "  unInit() : start ");
        if(result) {
            setResult(PASS);
        } else {
            setResult(FAIL);
        }
        if(dvbEpgServiceList != null) {
        	dvbEpgServiceList.destroy();
        	dvbEpgServiceList = null;
        }
        try {
        	VideoGuardManager.getInstance()
    			.deRegisterCAStatusListener(this);
        	XTVManager.getInstance()
        		.deRegisterXTVListener(XTVManager.XTV_NOTIFY_CANCELED_MASK, this);
        	recordHelper
        		.deleteAllRecords();
        	ReminderOperartion
        		.deleteAllReminders();
		} catch (Exception e) {
			RecordAndRemindSuite.printException(e);
		} 
		tcp = null;
		recordHelper = null;
		recRemindHelper = null;
		serviceListHelper = null;
		dvbServiceForRemindAndRecordBooking = null;
		dvbEventList = null;
		eventForRemindAndRecordBooking = null;
		TestLog
		.debug(testCaseName + "  unInit() : end ");
	}

	public void caStatusChange(CAStatus caStatus, int purchaseStatus,
			Locator locator, int notificationType) {
		TestLog
		.info("inside caStatusChange()");
		if(notificationType == CANotificationType.FUTURE_EVENT) {
			TestLog
			.debug("Notification type as future event");
			if (purchaseStatus == PurchaseStatus.PURCHASE_INFO_AVAILABLE) {
				TestLog
				.debug("Purchase info available");
				if (!isPurchasable) {
					try {
						purchaseOptionList = RecordAndRemindHelper
											.getPuchaseOptionList(locator);
						if ((purchaseOptionList != null)
								&& (purchaseOptionList.size() > 0)) {
							purchaseOption = (PurchaseOption) purchaseOptionList
											.next();
							TestLog
							.info("got purchase option");
							
							if (purchaseOption.isPurchasable()) {
								isPurchasable = true;
									purchase = VideoGuardManager.getInstance()
												.purchase(PurchaseMode.PURCHASE_FROM_SUBSCRIBER_ACCOUNT, purchaseOption);
									if (purchase != null) {
										TestLog
										.info("event purchased");
										recordHelper
											.deleteAllRecords();
										
										/*
										 * going to book for SCHEDULER_RECORD
										 * */
										recRemindHelper
											.bookForUpdateRecording(eventForRemindAndRecordBooking,
													BookingType.SCHEDULER_RECORD, false);
										recRemindHelper
											.commitRecord();
										stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
										TestLog
										.info("event is booked for SCHEDULER_RECORD");
									} else {
										TestLog
										.info("event purchase failed");
										stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
									}						
								} else {
									TestLog
									.info("event not purchasable");
									stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
								}
						} else {
							TestLog
							.info("purchaseOptionList is null or less than zero");
							stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
						}
					} catch (Exception e) {
						RecordAndRemindSuite.printException(e);
					} 				
				}
			} else {
				TestLog
				.info("purchase info not available");	
			}
		} else {
			TestLog
			.info("notificationType is current event");
		}
		TestLog
		.info("leaving caStatusChange()");
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		if(isCancelled) {
			TestLog
			.info("inside xtvEventNotification");
			XTVEventList xtvEventList = null;
			XTVEvent xtvEvent = null;
			if(type == XTVEventNotificationType.CANCELED) {
				try {
					/*
					 * getting xtvEventList for REMIND and validating
					 * */
					 xtvEventList = recRemindHelper
									.getXTVEventListForType(XTVFilterType.REMIND);
					 if((xtvEventList != null)
							 && (xtvEventList.size() == RecordAndRemindSuite.ZERO_VALUE_MASK)) {
						 TestLog
						 .info("xtvEventList for reminder size is zero, after deletion : "+xtvEventList.size());
						 
						 /*
						  * getting xtvEventList for RECORD and validating
						  * */
						 xtvEventList = recRemindHelper
						 				.getXTVEventListForType(XTVFilterType.RECORD);
						 if((xtvEventList != null)
								 && (xtvEventList.size() == RecordAndRemindSuite.ONE_VALUE_MASK)) {
							 TestLog
							 .info("xtvEventList for record size is, after remind deletion : "+xtvEventList.size());
							 
							 xtvEvent = (XTVEvent) xtvEventList
							 		.elementAt(RecordAndRemindSuite.ZERO_INDEX_MASK);
							 if(xtvEvent.getName().equals(eventForRemindAndRecordBooking.getEventName())) {
								 TestLog
								 .info("xtvEvent is matching with eventForRemindAndRecordBooking for record");
								 result = true;
								 stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
							 } else {
								 TestLog
								 .info("xtvEvent is not matching with eventForRemindAndRecordBooking");
								 stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
							 }	
						 } else {
							 TestLog
							 .info("xtvEventList for record is not equal to one");
							 stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
						 }
					 } else {
						 TestLog
						 .info("xtvEventList for remind is greater than zero");
						 stall(RecordAndRemindSuite.ZERO_WAIT_TIME);
					 }
				} catch (Exception e) {
					RecordAndRemindSuite.printException(e);
				} 
			}
			TestLog
			.info("leaving xtvEventNotification");
		}
	}
}
