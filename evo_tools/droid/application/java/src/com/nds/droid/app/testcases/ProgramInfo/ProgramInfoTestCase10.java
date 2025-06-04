/* ***************************************************************************
 *  Created on Feb 9, 2009
 *  Copyright (c) 2009  : NDS Ltd..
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
 *  File Name           :  TestCase10.java
 *  Author              :  Ravichandranr
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ProgramInfo;

import com.nds.epg.appbase.DVBString;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.app.helper.DVBEventInfo;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCaseParam;

/* Gets the event language type and validates it*/
public class ProgramInfoTestCase10 extends TestCase {
    private DVBEventInfo dvbEventList = null;
    private DVBEventList eventList = null;
    private TestCaseParam tcp;
    private int totalNoEvent = 0;
    private String[] eventName = null;
    private int[] eventLan = null;
    private String tempEventName = null;
    private String eventLanType = null;

    public boolean init(String SequenceId, TestCaseParam param) {
        TestLog.debug("ProgramInfoTestCase10: init ");
        this.tcp = param;
        totalNoEvent = ParameterExtractor.getIntParamValue(this.tcp,
        "TOTAL_NO_OF_EVENT");
        TestLog.debug("totalNoEvent" + totalNoEvent);
        eventName = new String[totalNoEvent];
        eventLan = new int[totalNoEvent];
        tempEventName = new String();
        eventLanType = new String();
        for (int index = 0; index < totalNoEvent; index++) {
            tempEventName = "EVENT_NAME_OF_INDEX_" + index;
            eventLanType = "EVENT_LANGUAGE_TYPE_DVBSTRING_OF_INDEX_" + index;
            eventName[index] = ParameterExtractor.getStringParamValue(this.tcp, tempEventName);
            eventLan[index] = ParameterExtractor.getIntParamValue(this.tcp, eventLanType);
        }
        return true;
    }

    public void execute() {
        int result = FAIL;
        TestLog.debug("ProgramInfoTestCase10: execute ");
        dvbEventList = new DVBEventInfo(this.tcp);
        if (dvbEventList != null) {
            eventList = dvbEventList.getDVBEventList();
            TestLog.debug("eventList size" + eventList.size());
            if (null != eventList) {
                if (!eventList.isEmpty()) {
                    result = (compareEventLanguageType()) ? PASS : FAIL;
                    TestLog.debug("result" + result);
                } else {
                    
                    TestLog.info("ProgramInfoTestCase10: FAIL ");
                    TestLog.info("ProgramInfoTestCase10: EventList Size is Zero");
                }
            }
        }
        setResult(result);
    }

    private boolean compareEventLanguageType() {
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
        dvbEventList = null;
        eventList = null;
    }
}
