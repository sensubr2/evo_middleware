/* ***************************************************************************
 *  Created on Jun 30, 2025
 *  Copyright (c) 2025  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  Programinfo TestCase
 *  File Name           :  S6_T1_ProgramInfo.java
 *  Author              :  Basavant 
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ProgramInfo;

import java.io.IOException;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.SIQueryException;
import com.nds.epg.si.SIQueryFilter;
import com.nds.epg.si.SIQueryListener;
import com.nds.epg.si.SIQueryRequest;
import com.nds.epg.si.SIQueryStatus;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.GridSIData;
import com.nds.epg.si.event.GridSIQueryResponse;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.appbase.InvalidParameterException;

/**
 * Program info test Cases
 * Executes a sequence of EPG event validations.
 */

public class S6_T1_ProgramInfo extends TestCase implements SIQueryListener {
    private static final int EVENT_FILTER_DURATION_MS = 60 * 60 * 1000; // 1 hour
    private static final int STALL_TIME_MS = 30000;
    private static final int CHANNEL_WINDOW_SIZE = 100;

    private DVBEventList eventList = null;
    private int totalNoEvent = 0;
    private String[] eventName = null;
    private int[] eventInfo = null;
    private int[] eventLan = null;
    private int channelNumber = 0;
    private SIManager siManager = null;
    private String testcaseName = "S6_T1_ProgramInfo";
    private EventFilter eventFilter = null;
    private ServiceSelector serviceSelector = null;
    private boolean exceptionCaught = false;
    private EPGServiceList epgServiceList = null;
    private SIQueryRequest siQueryRequest = null;
    private ServiceFilter serviceFilter = null;
    private ServiceListFactory serviceListFactory = null;
    private CompositeServiceFilter compositeServiceFilter = null;
    private SIQueryFilter siQueryFilter = null;

    public void notifySIQueryResponseAvailable(SIQueryStatus siQueryStatus) {
	TestLog.debug("" + testcaseName
			+ ", notifySIQueryResponseAvailable status = "
			+ siQueryStatus.status + ", handle = "
			+ siQueryStatus.queryHandle);
	validateResult(siQueryStatus);
    }
    
    public boolean init(String SequenceId, TestCaseParam param) {
        TestLog.debug("S6_T1_ProgramInfo: init ");
        boolean retValue = true;
        if (!readDroidConfigParams()) {
            TestLog.debug("S6_T1_ProgramInfo: init readDroidConfigParams failed");
            return false;
        }
        retValue = initGridQueryData();
        return retValue;
    }

    public void execute() {
        TestLog.debug(testcaseName + ": execute start");
        try {
            setFilterAndGetPFData(channelNumber);
        } catch (Exception e) {
            TestLog.debug(testcaseName + ": execute exception: " + e.getMessage());
            setResult(FAIL);
        }
        TestLog.debug(testcaseName + ": execute end");
    }

    // TestCase2 logic
    private boolean compareEventName() {
        TestLog.debug("in compareEventName with size: " + eventList.size());
        for (int index = 0; index < eventList.size(); index++) {
            DVBEvent event = (DVBEvent) eventList.elementAt(index);
            if (event == null || event.getEventName() == null) {
                TestLog.debug("EventName at index " + index + " is null");
                return false;
            }
        }
        TestLog.debug("compareEventName exit");
        return true;
    }

    // TestCase3 logic
    private boolean compareEventDescription() {
        TestLog.debug("in compareEventDescription");
        for (int index = 0; index < eventList.size(); index++) {
            DVBEvent event = (DVBEvent) eventList.elementAt(index);
            String desc = (event != null) ? event.getEventDescription() : null;
            if (desc == null || desc.length() == 0) {
                TestLog.debug("EventDescription at index " + index + " is either null or empty");
                return false;
            }
        }
        TestLog.debug("compareEventDescription exit");
        return true;
    }

    // TestCase4 logic
    private boolean compareEventLongDescription() {
        TestLog.debug("in compareEventLongDescription");
        for (int index = 0; index < eventList.size(); index++) {
            DVBEvent event = (DVBEvent) eventList.elementAt(index);
            String longDesc = (event != null) ? event.getEventLongDescription() : null;
            if (longDesc == null || longDesc.length() == 0) {
                TestLog.debug("EventLongDescription at index " + index + " is either null or empty");
                return false;
            }
        }
        TestLog.debug("compareEventLongDescription exit");
        return true;
    }

    // TestCase12 logic
    private boolean isBlockedEvent() {
        boolean retValue = false;
        int count = 0;
        boolean found = true;
        TestLog.debug("isBlockedEvent totalNoEvent: " + totalNoEvent);
        for (int index = 0; index < totalNoEvent && found; index++) {
            found = false;
            for (int index1 = 0; index1 < eventList.size(); index1++) {
                DVBEvent event = (DVBEvent) eventList.elementAt(index1);
                if (eventName[index] != null && eventName[index].equals(event.getEventName())) {
                    if (eventInfo[index] == convertBoolToInt(event.isBlockedEvent())) {
                        count++;
                        found = true;
                        TestLog.debug("Found: event.isBlockedEvent: " + event.isBlockedEvent());
                        TestLog.debug("count: " + count);
                        break;
                    }
                }
            }
        }
        if (count == totalNoEvent) {
            retValue = true;
            TestLog.debug("count == totalNoEvent");
        }
        TestLog.debug("isBlockedEvent exit");
        return retValue;
    }

    private int convertBoolToInt(boolean val) {
        return val ? 1 : 0;
    }

    // TestCase5: Validate event rating
    private boolean validateEventRating() {
        TestLog.debug("in validateEventRating");
        for (int i = 0; i < eventList.size(); i++) {
            DVBEvent event = (DVBEvent) eventList.elementAt(i);
            if (event == null || event.getEventRating() < 0) {
                TestLog.debug("Event rating at index " + i + " is invalid");
                return false;
            }
        }
        return true;
    }

    // TestCase6: Validate event start time
    private boolean validateEventStartTime() {
        TestLog.debug("in validateEventStartTime");
        for (int i = 0; i < eventList.size(); i++) {
            DVBEvent event = (DVBEvent) eventList.elementAt(i);
            if (event == null || event.getEventStartTime() <= 0) {
                TestLog.debug("EventStartTime at index " + i + " is less than or equal to zero");
                return false;
            }
        }
        return true;
    }

    // TestCase8: Validate event duration
    private boolean validateEventDuration() {
        TestLog.debug("in validateEventDuration");
        for (int i = 0; i < eventList.size(); i++) {
            DVBEvent event = (DVBEvent) eventList.elementAt(i);
            if (event == null || event.getEventDuration() <= 0) {
                TestLog.debug("Event duration at index " + i + " is invalid");
                return false;
            }
        }
        return true;
    }

    // TestCase9: Validate event parental rating
    private boolean validateEventParentalRating() {
        TestLog.debug("in validateEventParentalRating");
        for (int i = 0; i < eventList.size(); i++) {
            DVBEvent event = (DVBEvent) eventList.elementAt(i);
            if (event == null || event.getEventRating() < 0) {
                TestLog.debug("Event parental rating at index " + i + " is invalid");
                return false;
            }
        }
        return true;
    }

    // TestCase11: Validate event language
    private boolean validateEventLanguage() {
        boolean retValue = false;
        DVBString dvbString = null;
        boolean found = true;
        int count = 0;
        TestLog.debug("compareEventLanguageType" + totalNoEvent);
        for (int index = 0; index < totalNoEvent && found; index++) {
            found = false;
            for (int index1 = 0; index1 < eventList.size(); index1++) {
                DVBEvent event = (DVBEvent) eventList.elementAt(index1);
                if (0 == eventName[index].compareTo(event.getEventName())) {
                    dvbString = event.getEventDescriptionDVBString();
                    if (eventLan[index] == dvbString.getDVBCharacterSet())
                    {
                        count++;
                        found = true;
                        TestLog.debug("Event Found:event.getLanguageType()"+ dvbString.getString());
                        TestLog.debug("count" + count);
                        break;
                    }
                }
            }
        }
        if (count == (totalNoEvent)) {
            retValue = true;
            TestLog.debug("count == totalNoEvent");
        }
        TestLog.debug("compareEventName int");
        return retValue;
    }

    private boolean initGridQueryData() {
    	serviceSelector = new ServiceSelector();
	siManager = SIManager.getInstance();
	siManager.registerSIQueryListener(this);
	eventFilter = DVBEventFilter.getDVBEventFilter();
	boolean retValue = true;

	serviceFilter = EPGServiceListFilter.getEPGServiceListFilter();
	serviceListFactory = ServiceListFactory.getInstance();
	compositeServiceFilter = CompositeServiceFilter
			.getCompositeServiceFilter();

	siQueryFilter = SIQueryFilter
			.getSIQueryFilter(SIQueryFilter.QUERY_TYPE_GRID);
	try {
		TestLog.debug("" + testcaseName + ", init"
				+ ", tuning to channel no: " + channelNumber);
		serviceSelector.tuneToChannel(channelNumber);
	} catch (IllegalArgumentException e) {
		TestLog.debug("" + testcaseName + ", init"
				+ ", IllegalArgumentException is occured !!!!!");
		retValue = false;
	} catch (ServiceNotFoundException e) {
		TestLog.debug("" + testcaseName + ", init"
				+ ", ServiceNotFoundException is occured !!!!!"
				+ e.getMessageId());
		retValue = false;
	} catch (InvalidLocatorException e) {
		TestLog.debug("" + testcaseName + ", init"
				+ ", InvalidParameterException is occured !!!!!"
				+ e.getMessageId());
		retValue = false;
	} catch (StreamException e) {
		TestLog.debug("" + testcaseName + ", init"
				+ ", StreamException is occured !!!!!" + e.getMessageId());
		retValue = false;
	}
	stall(30000);
	return retValue;
    }

    private boolean readDroidConfigParams() {
        boolean retValue = false;
        String tempEventName = "";
        String eventDVBInfo = "";
        String eventLanType = "";
        DroidConfig droidConfig = new DroidConfig();
        try {
            int status = droidConfig.openDroidCfgFile();
            TestLog.debug("openDroidCfgFile opening  status = " + status);

            channelNumber = droidConfig.getInteger("PROGRAMINFO", "CHANNEL_NUMBER");
            TestLog.debug("tunning to channel:" + channelNumber);

            totalNoEvent = droidConfig.getInteger("PROGRAMINFO", "TOTAL_NO_OF_EVENT");

            if (totalNoEvent > 0) {
                TestLog.debug("S6_T1_ProgramInfo: totalNoEvent = "+totalNoEvent);
                eventName = new String[totalNoEvent];
                eventInfo = new int[totalNoEvent];
                eventLan = new int[totalNoEvent];

                for (int index = 0; index < totalNoEvent; index++) {
                    tempEventName = "EVENT_NAME" + index;
                    eventDVBInfo = "EVENT_BLOCKED" + index;
                    eventLanType = "EVENT_LANGUAGE" + index;
                    TestLog.debug("S6_T1_ProgramInfo: tempEventName: "+tempEventName+ " eventDVBInfo: "+eventDVBInfo+ " eventLanType: "+eventLanType);
                    eventInfo[index] = droidConfig.getInteger("PROGRAMINFO", eventDVBInfo);
                    eventLan[index] = droidConfig.getInteger("PROGRAMINFO", eventLanType);
                    eventName[index] = droidConfig.getString("PROGRAMINFO", tempEventName);
                    TestLog.debug("S6_T1_ProgramInfo: index: " + index +" eventName:"+eventName[index] + " eventLang: " + eventLan[index] + " eventInfo: " + eventInfo[index] + " eventInfo: " + eventInfo[index]);
                }
                retValue = true;
            }
        } catch (Exception e) {
            TestLog.debug("init readDroidConfigParams: Exception: " + e.getMessage());
            e.printStackTrace();
            retValue = false;
        }
        return retValue;
    }

    private void setFilterAndGetPFData(int chNumber) {
        TestLog.debug(testcaseName + ", setFilterAndGetPFData start, chNumber = " + chNumber);
        int currentTime = EPGTime.getUTCCurrentTime();
        byte windowStartIndex = 0;
        int endChannlNumber = chNumber + CHANNEL_WINDOW_SIZE;
        TestLog.debug(testcaseName + ", setFilterAndGetPFData, current Time in second = " + currentTime);
        try {
            eventFilter.setEventFilterStartTime(currentTime);
            eventFilter.setEventFilterDuration(EVENT_FILTER_DURATION_MS);
            siQueryFilter.setGridEventFilter(eventFilter);
            TestLog.debug(testcaseName + ", setFilterAndGetPFData, service list factory is got");
            serviceFilter.setServiceFilterStartChannelNumber(chNumber);
            serviceFilter.setServiceFilterEndChannelNumber(endChannlNumber);
            compositeServiceFilter.add(serviceFilter);
            epgServiceList = serviceListFactory.getEPGServiceList(compositeServiceFilter);
            TestLog.debug(testcaseName + ", setFilterAndGetPFData, EpgServiceList size = " + epgServiceList.size());
            siQueryFilter.setGridServiceList(epgServiceList, windowStartIndex, 5);
            siQueryRequest = SIQueryRequest.getSIQueryRequest(siQueryFilter);
            TestLog.debug(testcaseName + ", setFilterAndGetPFData, sendSIQuery trigerred");
            SIQueryStatus siQueryStatus = siManager.sendSIQuery(siQueryRequest);
            TestLog.debug("siQueryStatus status = " + siQueryStatus.status + " queryHandle handle = " + siQueryStatus.queryHandle);
            if (SIQueryStatus.OK == siQueryStatus.status) {
                validateResult(siQueryStatus);
            } else if (SIQueryStatus.PENDING == siQueryStatus.status) {
                TestLog.debug(testcaseName + ", setFilterAndGetPFData, Waiting for callback");
                stall(STALL_TIME_MS);
            }
        } catch (Exception e) {
            exceptionCaught = true;
            TestLog.debug(testcaseName + ", setFilterAndGetPFData Exception: " + e.getMessage());
            e.printStackTrace();
        }
        TestLog.debug(testcaseName + ", setFilterAndGetPFData exit and exceptionCaught = " + exceptionCaught);
    }
    
    private void validateResult(SIQueryStatus siQueryStatus) {

	int result = FAIL;
	TestLog.debug("" + testcaseName
			+ ", validateResult called and exceptionCaught = "
			+ exceptionCaught);

	try {
		GridSIQueryResponse siQueryResponse = (GridSIQueryResponse) siManager
				.getSIQueryResponse(SIQueryFilter.QUERY_TYPE_GRID,
						siQueryStatus.queryHandle);
		GridSIData gridSiData = ((GridSIQueryResponse) siQueryResponse)
				.getGridData();
		Service[] service = gridSiData.getServiceArray();
		TestLog.debug("size of servicelist  is  = " + service.length);

		for (int i = 0; i < service.length; i++) {
			eventList = (DVBEventList) gridSiData.getServiceEventList(service[i]);
			try {
				TestLog.debug("size of eventlist at "
						+ service[i].getServiceName() + " is  = "
						+ eventList.size());
			} catch (InvalidServiceException e) {
				TestLog.debug("" + testcaseName + ", validateResult"
						+ ", InvalidServiceException is occured !!!!!"
						+ e.getMessageId());
				e.printStackTrace();
			}
			if (eventList != null) break;
		}

            if (eventList != null) {
                TestLog.debug("DVBeventList size: " + eventList.size());
                if (eventList.isEmpty()) {
                    TestLog.debug("S6_T1_ProgramInfo: FAIL - EventList Size is Zero");
                } else {
                    // 2. Validate event names (TestCase2)
                    if (!compareEventName()) {
                        TestLog.debug("S6_T1_ProgramInfo: FAIL - Event name validation failed");
                    } else
                    // 3. Validate event descriptions (TestCase3)
                    if (!compareEventDescription()) {
                        TestLog.debug("S6_T1_ProgramInfo: FAIL - Event description validation failed");
                    } else
                    // 4. Validate event long descriptions (TestCase4)
                    if (!compareEventLongDescription()) {
                        TestLog.debug("S6_T1_ProgramInfo: FAIL - Event long description validation failed");
                    } else
                    // 5. Validate blocked event info (TestCase12)
                    /*
                     * if (totalNoEvent > 0 && !isBlockedEvent()) {
                     * TestLog.debug("S5_T1_ProgramInfo: FAIL - Blocked event validation failed"); }
                     * else
                     */
                    // 6. Validate event rating (TestCase5)
                    if (!validateEventRating()) {
                        TestLog.debug("S6_T1_ProgramInfo: FAIL - Event rating validation failed");
                    } else
                    // 7. Validate event start time (TestCase6)
                    if (!validateEventStartTime()) {
                        TestLog.debug("S6_T1_ProgramInfo: FAIL - Event start time validation failed");
                    } else
                    // 9. Validate event duration (TestCase8)
                    if (!validateEventDuration()) {
                        TestLog.debug("S6_T1_ProgramInfo: FAIL - Event duration validation failed");
                    } else
                    // 10. Validate event parental rating (TestCase9)
                    if (!validateEventParentalRating()) {
                        TestLog.debug("S6_T1_ProgramInfo: FAIL - Event parental rating validation failed");
                    } else
                    // 12. Validate event language (TestCase11)
                    /*
                     * if (!validateEventLanguage()) {
                     * TestLog.debug("S6_T1_ProgramInfo: FAIL - Event language validation failed");
                     * } else
                     */ {
                        TestLog.debug("S6_T1_ProgramInfo: PASS");
                        result = PASS;
                    }
                }
            }
        setResult(result);
		TestLog.debug("" + testcaseName + ", validateResult result is  = "
				+ result + " exceptionCaught = " + exceptionCaught);
	} catch (SIQueryException e) {
		exceptionCaught = true;
		TestLog.debug("" + testcaseName + ", validateResult"
				+ ", SIQueryException is occured !!!!!" + e.getMessageId());
		e.printStackTrace();
	} catch (DataNotAvailableException e) {
		exceptionCaught = true;
		TestLog.debug("" + testcaseName + ", validateResult"
				+ ", test cases failed because event is not found !!!!!");
		TestLog.debug("" + testcaseName + ", validateResult"
				+ ", DataNotAvailableException is occured !!!!!"
				+ e.getMessageId());
		e.printStackTrace();
	} catch (InvalidLocatorException e) {
		exceptionCaught = true;
		TestLog.debug("" + testcaseName + ", validateResult"
				+ ", InvalidLocatorException is occured !!!!!"
				+ e.getMessageId());
		e.printStackTrace();
	}
    }

    public void unInit() {
        eventList = null;
        eventName = null;
        eventInfo = null;
        eventLan = null;
        siManager = null;
        eventFilter = null;
        serviceSelector = null;
        epgServiceList = null;
        siQueryRequest = null;
        serviceFilter = null;
        serviceListFactory = null;
        compositeServiceFilter = null;
        siQueryFilter = null;
        TestLog.debug("S6_T1_ProgramInfo: unInit ");
    }
}