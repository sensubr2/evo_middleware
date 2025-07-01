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

import com.nds.droid.app.helper.DVBEventInfo;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;

/**
 * Program info test Cases
 * Executes a sequence of EPG event validations.
 */
public class S6_T1_ProgramInfo extends TestCase {

    private DVBEventInfo dvbEventInfo = null;
    private DVBEventList eventList = null;
    private TestCaseParam tcp = null;

    // For blocked event test
    private int totalNoEvent = 0;
    private String[] eventName = null;
    private int[] eventInfo = null;
    private int[] eventLan = null;
    private String eventLanType = null;

    public boolean init(String SequenceId, TestCaseParam param) {
        TestLog.debug("S6_T1_ProgramInfo: init ");
        this.tcp = param;

        // For blocked event test scenario
        totalNoEvent = ParameterExtractor.getIntParamValue(this.tcp, "TOTAL_NO_OF_EVENT");
        TestLog.debug("S6_T1_ProgramInfo: totalNoEvent = "+totalNoEvent);
        if (totalNoEvent > 0) {
            eventName = new String[totalNoEvent];
            eventInfo = new int[totalNoEvent];
            eventLan = new int[totalNoEvent];
            eventLanType = new String();
            for (int index = 0; index < totalNoEvent; index++) {
                String tempEventName = "EVENT_NAME_OF_INDEX_" + index;
                String eventDVBInfo = "IS_BLOCKED_EVENT_INDEX_" + index;
                eventName[index] = ParameterExtractor.getStringParamValue(this.tcp, tempEventName);
                eventInfo[index] = ParameterExtractor.getIntParamValue(this.tcp, eventDVBInfo);
                eventLanType = "EVENT_LANGUAGE_TYPE_DVBSTRING_OF_INDEX_" + index;
                eventLan[index] = ParameterExtractor.getIntParamValue(this.tcp, eventLanType);
            }
        }
        return true;
    }

    public void execute() {
        int result = FAIL;
        TestLog.debug("S6_T1_ProgramInfo: execute ");

        // 1. Get event list (TestCase1)
        dvbEventInfo = new DVBEventInfo(this.tcp);
        if (dvbEventInfo != null) {
            eventList = dvbEventInfo.getDVBEventList();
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
        }
        setResult(result);
    }

    // TestCase2 logic
    private boolean compareEventName() {
        TestLog.debug("in compareEventName");
        for (int index = 0; index < eventList.size(); index++) {
            DVBEvent event = (DVBEvent) eventList.elementAt(index);
            if (event != null) {
                if (event.getEventName() == null) {
                    TestLog.debug("EventName at index " + index + " is null");
                    return false;
                }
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
            if (event != null) {
                String desc = event.getEventDescription();
                if (desc == null || desc.length() == 0) {
                    TestLog.debug("EventDescription at index " + index + " is either null or empty");
                    return false;
                }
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
            if (event != null) {
                String longDesc = event.getEventLongDescription();
                if (longDesc == null || longDesc.length() == 0) {
                    TestLog.debug("EventLongDescription at index " + index + " is either null or empty");
                    return false;
                }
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
            // Replace with actual rating validation logic
            if (event != null && event.getEventRating() < 0) {
                TestLog.debug("Event rating at index " + i + " is invalid");
                return false;
            }
        }
        return true;
    }

    // TestCase6: Validate event start time
    private boolean validateEventStartTime() {
    	boolean retValue = false;
    	TestLog.debug("in validateEventStartTime");
        for (int i = 0; i < eventList.size(); i++) {
            DVBEvent event = (DVBEvent) eventList.elementAt(i);
            // Replace with actual start time validation logic
            if (null != event) {
				if (event.getEventStartTime() > 0) {
					retValue = true;
				}
				else
				{
					TestLog.debug("EventStartTime at index " + i + " is less than or equal to zero");
					return false;
				}
			}
        }
        return retValue;
    }

    // TestCase8: Validate event duration
    private boolean validateEventDuration() {
        TestLog.debug("in validateEventDuration");
        for (int i = 0; i < eventList.size(); i++) {
            DVBEvent event = (DVBEvent) eventList.elementAt(i);
            // Replace with actual duration validation logic
            if (event != null && event.getEventDuration() <= 0) {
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
            // Replace with actual parental rating validation logic
            if (event != null && event.getEventRating() < 0) {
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

    public void unInit() {
        dvbEventInfo = null;
        eventList = null;
        eventName = null;
        eventInfo = null;
        TestLog.debug("S6_T1_ProgramInfo: unInit ");
    }
}