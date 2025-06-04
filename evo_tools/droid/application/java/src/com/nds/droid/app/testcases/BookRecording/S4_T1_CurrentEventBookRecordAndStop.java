/* ***************************************************************************
 *  Created on May 15, 2025
 *  Copyright (c) 2025  : SYNAMEDIA Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in SYNAMEDIA Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  SYNAMEDIA Core EPG Engine
 *  Task/Module Name    :  Record & Stop the Current Event and validate event information
 *  File Name           :  S4_T1_CurrentEventBookRecordAndStop.java
 *  Author              :  rdhanesh
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.BookRecording;

import java.util.NoSuchElementException;
import java.util.Vector;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;

/* TestCase Description - Book a current event of tuned service for booking type RECORD and stop the recording and also check if the event name matches with the booked event name */

public class S4_T1_CurrentEventBookRecordAndStop extends TestCase implements RecordListener, XTVEventListener, MonitorSITableStatusListener {

    TestCaseParam tcp = null;
    ServiceList serList = null;
    private Service service = null;
    int indexOfService = 0;
    boolean recordNotificationRecieved = false;
    boolean isRecordStarted2 = false;
    boolean isRecordStarted1= false;
    boolean isRecordStopped1 = false;
    XTVEvent xtvEvent2 = null;
    XTVEvent xtvEvent1 = null;
    RecordHelper recordHelper = null;
    int boundaryTime = 0;
    Event event2 = null;
    Event event1 = null;
    private boolean gotEITPF = false;
    boolean eventMatch = false;
    boolean eventTimeMatch = false;
    boolean channelNameCmp = false;

    public boolean init(String id, TestCaseParam param) {

        this.tcp = param;
        TestLog.debug(" Inside init S4_T1_CurrentEventBookRecordAndStop... ");

        try {
            recordHelper = new RecordHelper();
            recordHelper.registerRecordListener(this, this);
            recordHelper.deleteAllRecords();

            ServiceSelector serviceSelector = new ServiceSelector();
            serList = serviceSelector.getServiceList();
            /* read the pseudo number or logical channel number of service from suite file */
            indexOfService = serList.findService(BookRecordingSuite.pseudoNumberService1);
            service = (Service) serList.elementAt(indexOfService);

            SIManager.getInstance().monitorSITableStatus(SIManager.EIT_PF_TABLE_ID_MASK, this);

            serviceSelector.tuneToChannel(BookRecordingSuite.pseudoNumberService1);
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][init()] Service name = " + service.getServiceName());
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][init()] pseudoNumberService1 = " + BookRecordingSuite.pseudoNumberService1);

            stall(EventListHelper.WAIT_FOR_CHANGE);

        } catch (InvalidLocatorException e) {
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][init()] Exception Caught:InvalidLocatorException"
                    + e.getMessage());
        } catch (StreamException e) {
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][init()] Exception Caught:StreamException"
                    + e.getMessage());
        } catch (IllegalArgumentException e) {
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][init()] Exception Caught:IllegalArgumentException"
                    + e.getMessage());
        } catch (ServiceNotFoundException e) {
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][init()] Exception Caught:ServiceNotFoundException"
                    + e.getMessage());
        } catch (InvalidServiceException e) {
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][init()] Exception Caught:InvalidServiceException"
                    + e.getMessage());
        } catch (InvalidParameterException e) {
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][init()] Exception Caught:InvalidParameterException"
                    + e.getMessage());
        } catch (BookingException e) {
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][init()] Exception Caught:BookingException "
                    + e.getMessage());
        }
        return true;
    }

    public void execute() {
        TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()] called ");

        DVBEventFilter eventFilter = null;
        DVBEventList eventList = null;

        TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()] isRecordStarted1 : " + isRecordStarted1);
        if ( isRecordStarted1 == true) {
		try {
			TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop]Stopping the recording of EVENT 1");
			XTVManager.getInstance().cancelXTVEvent(xtvEvent1.getEventLocator(), CancelOption.USER_RECORD_SUSPEND);
	        } catch (InvalidParameterException e) {
			TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()] Exception Caught:InvalidParameterException " + e.getMessage());
	        } catch (BookingException e) {
			TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()] Exception Caught: BookingException " + e.getMessage());
	        }
		stall(EventListHelper.WAIT_FOR_NOTIFICATION_60_SECONDS);    /* wait for notification */
        }

        try {
            /* set the event filter */
            eventFilter = (DVBEventFilter) DVBEventFilter
                    .getDVBEventFilter();
            /* set event filter to get max 5 events from current time */
            eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
            eventFilter.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);

            /* get the event list of the selected service */
            eventList = (DVBEventList) service.getServiceEventList(eventFilter);
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()] Size of Event List is = " + eventList.size());

            /* get the current event from the event list */
            event2 = (Event) recordHelper.getCurrentEvent(eventList);
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()] Event name = " + event2.getEventName());

            /* Book the Second event for recording */
            recordHelper.addXTVBooking(event2, BookingType.SCHEDULER_RECORD);
            xtvEvent2 = (XTVEvent) XTVManager.getInstance().getXTVEvent(recordHelper.currLoc);

            if (null != xtvEvent2){
                TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()] XTV Event for booked program" +xtvEvent2);
            }
            stall(EventListHelper.WAIT_FOR_NOTIFICATION);
        } catch (InvalidParameterException e) {
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()] Exception Caught:InvalidParameterException " + e.getMessage());
        } catch (NoSuchElementException e) {
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()] Exception Caught:NoSuchElementException "  + e.getMessage());
        } catch (InvalidEventFilterException e) {
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()] Exception Caught:InvalidEventFilterException " + e.getMessage());
        } catch (BookingException e) {
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()] Exception Caught: BookingException "  + e.getMessage());
        } catch (Exception e) {
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()] Exception Caught: " + e.getMessage());
        }
    }

    public void xtvEventNotification(EventLocator eventLocator, int type, int eventPropertyType) {

        /* This notification happens when an event is booked for recording either current or future*/

        TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][xtvEventNotification] Received notification type " + type);

        /* Need not consider this callback in this testcase scenario*/
    }

    public void recordNotification(EventLocator eventLocator, int type, int reason) {

        int cmpResult = 0;
        XTVEventList xtvEventList = null;
        String eventName = null;
        String xtvEventName = null;
        XTVEvent xtvEvent = null;
        int xtvEventStartTime = 0;
        int eventStartTime = 0;
        String eventChName = null;
        String xtvEventChName = null;

        /* This notification happens when a current event is booked for recording */
        TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][recordNotification] Received notification type " + type);

        recordNotificationRecieved = true;

        if (type == RecordNotificationType.RECORD_STARTED) {
		try {
	            /* check if same first booked event is getting recorded or not */
			if ( (xtvEvent1 != null) && (xtvEvent1.getEventLocator().compareLocator(eventLocator)) && (xtvEvent1.getEventName()== event1.getEventName()) ) {
	                    TestLog.debug("RECORD_STARTED for FIRST Booked Event >> xtvEvent1.getEventName() = " + xtvEvent1.getEventName());
	                    TestLog.debug("event1.getEventName() = " + event1.getEventName());
	                    isRecordStarted1= true;
			} else {
				TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][xtvEventNotification] xtvEvent1 >> xtvEvent1 >> Event locator are NOT SAME ");
			}

	            if ( (xtvEvent2 != null) && (xtvEvent2.getEventLocator().compareLocator(eventLocator)) && (xtvEvent2.getEventName()== event2.getEventName()) ) {
				TestLog.debug("RECORD_STARTED for SECOND Booked Event >> xtvEvent2.getEventName() = " + xtvEvent2.getEventName());
				TestLog.debug("event2.getEventName() = " + event2.getEventName());

				isRecordStarted2 = true;
				eventName = event2.getEventName();
				eventStartTime = event2.getEventStartTime();

			try {
				TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop]getServiceName");
				eventChName = service.getServiceName();

				TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop]getXTVEventListForType");
				xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);

				if (null == xtvEventList) {
					TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()] Getting xtv Event List returned NULL ");
				} else {
					TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()] Got xtv Event List size " + xtvEventList.size());
				}

				/* Assuming list was empty and now only one element with our First Booked Event */
				xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
				xtvEventName = xtvEvent.getEventName();
				xtvEventStartTime = xtvEvent.getEventStartTime();
				xtvEventChName = xtvEvent.getEventChannelName();

				/* EVENT NAME : Checking Event name matches with Booked Event Name */
				cmpResult = eventName.compareTo(xtvEventName);
				if (cmpResult == 0) {
					TestLog.debug("Event Name are SAME");
					eventMatch = true;
				} else {
					TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()]Mismatch of names Event Name " + eventName + " xtvEventName " + xtvEventName);
				}

				/* EVENT START TIME : Checking Event start time matches with Booked Event start time */
				if (xtvEventStartTime == eventStartTime) {
					/* check if same booked event is getting recorded or not */
					TestLog.debug("xtvEvent2.getEventName() = " + xtvEvent2.getEventName());
					TestLog.debug("event2.getEventName() = " + event2.getEventName());
					if(xtvEvent2.getEventName()== event2.getEventName()){
						TestLog.debug("Event Time are SAME");
						eventTimeMatch = true;
					}
				}
				else {
					TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()]Mismatch of Start Time Event " + eventStartTime+ " xtv Time " + xtvEventStartTime);
				}

				/* EVENT CHANNEL NAME : Checking Event Channel Name matches with Booked Event Channel Name */
				cmpResult = eventChName.compareTo(xtvEventChName);
				if (cmpResult == 0) {
					TestLog.debug("Channel Name are SAME");
					channelNameCmp = true;
				}
				else {
					TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()]Mismatch of Ch names Event Ch Name " + eventChName + " xtvEventChName " + xtvEventChName);
				}

				TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop]deleteAllRecords");
				recordHelper.deleteAllRecords();

			} catch (InvalidParameterException e) {
				TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][init()] Exception Caught:InvalidParameterException " + e.getMessage());
			} catch (BookingException e) {
				TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][execute()] Exception Caught: BookingException " + e.getMessage());
			} catch (InvalidServiceException e) {
				TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][init()] Exception Caught:InvalidServiceException " + e.getMessage());
			}
			} else {
				TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][xtvEventNotification] xtvEvent1 >> xtvEvent2 >> Event locator are NOT SAME ");
			}

		} catch (com.nds.epg.appbase.InvalidLocatorException e) {
			TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][xtvEventNotification] InvalidLocatorException " + e.getMessageId());
		}
        }
	else if (type == RecordNotificationType.RECORD_STOPED) {
            /* check if the correct recording event is getting stopped */
            if ( isRecordStarted1==true) {
                TestLog.debug("RECORD_STOPED for FIRST Booked Event>> xtvEvent1.getEventName() = " + xtvEvent1.getEventName());
                TestLog.debug("event1.getEventName() = " + event1.getEventName());
                isRecordStopped1 = true;
            }
        }
    }

    public void unInit() {
        TestLog.debug(" Inside uninit S4_T1_CurrentEventBookRecordAndStop... ");

        try {
            /* de-register record listener */
            recordHelper.deRegisterRecordListener(this, this);
        } catch (InvalidParameterException e) {
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][unInit()] Exception Caught:InvalidParameterException " + e.getMessage());
        }

	TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][unInit()] recordNotificationRecieved " + recordNotificationRecieved + " isRecordStarted1 " + isRecordStarted1+ " isRecordStopped1 " + isRecordStopped1 + " isRecordStarted2 " + isRecordStarted2
												+ " eventMatch " + eventMatch + " eventTimeMatch " + eventTimeMatch + " channelNameCmp " + channelNameCmp );

        /* Set result PASS or FAIL */
        if ((recordNotificationRecieved == true) && (isRecordStarted2 == true) && (isRecordStarted1== true) && (isRecordStopped1 == true) && (eventMatch == true) && (eventTimeMatch == true) && (channelNameCmp == true) ) {
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][unInit()] record Notification Recieved, record started and stopped and event name, event time and channel name are matched. Testcase PASS ");
            setResult(PASS);
        } else {
            TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][unInit()] record Notification not Recieved or record not started or stopped or event name, event time and channel name are NOT matched. Testcase FAIL ");
            setResult(FAIL);
        }

        /* objects are initialised back to null */
        tcp = null;
        serList = null;
        xtvEvent2 = null;
        xtvEvent1 = null;
        recordHelper = null;
        event2 = null;
        event1 = null;
    }

    public void siTableAquired(int tableId, Vector obj) {
        if (tableId == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
            gotEITPF = true;
            TestLog.debug("[S4_T1_CurrentEventBookRecordAndStop][siTableAquired] GOT EIT_PF");
        }

        if (gotEITPF) {
            SIManager.getInstance().clearSITableStatusMonitor(EIT_PF_TABLE_ID, this);
            DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
            try {
                eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
                eventFilter.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);

                DVBEventList eventList = (DVBEventList) service.getServiceEventList(eventFilter);
                TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][siTableAquired] Size of Event List is = " + eventList.size());

                event1 = (Event) recordHelper.getCurrentEvent(eventList);
                TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][siTableAquired] Event 1 name = " + event1.getEventName());

                /* Book the First event for recording */
                recordHelper.addXTVBooking(event1, BookingType.SCHEDULER_RECORD);
                xtvEvent1 = (XTVEvent) XTVManager.getInstance().getXTVEvent(recordHelper.currLoc);

                if (null != xtvEvent1) {
                    TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][siTableAquired] XTV Event 1 for booked program" + xtvEvent1);
                }

                stall(EventListHelper.WAIT_FOR_NOTIFICATION);

            } catch (InvalidParameterException e) {
                TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][siTableAquired] Exception Caught:InvalidParameterException " + e.getMessage());
            } catch (NoSuchElementException e) {
                TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][siTableAquired] Exception Caught:NoSuchElementException " + e.getMessage());
            } catch (InvalidEventFilterException e) {
                TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][siTableAquired] Exception Caught:InvalidEventFilterException " + e.getMessage());
            } catch (BookingException e) {
                TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][siTableAquired] Exception Caught: BookingException " + e.getMessage());
            } catch (Exception e) {
                TestLog.debug(" [S4_T1_CurrentEventBookRecordAndStop][siTableAquired] Exception Caught: " + e.getMessage());
            }
        } else {
            TestLog.debug("Failed to get EITPF");
        }
    }
}
