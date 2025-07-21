/* ***************************************************************************
 *  Created on August 8, 2013
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  SampleSuite
 *  File Name           :  RebootTestCase.java
 *  Author              :  Gururaj Kheni
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.SampleSuite;

import com.nds.droid.framework.testapp.TestCaseEx;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.AudioControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/*
 * This is just a sample test case to demonstrate 
 * how a reboot scenario needs to be implemented with
 * newly added abstract method resume
 */
public class RebootTestCase extends TestCaseEx {
    private String tcName = "RebootTestCase";
	private boolean isTcPass = false;

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#init(java.lang.String,
     * com.nds.droid.testapp.TestCaseParam)
     */
    public boolean init(String sequenceId, TestCaseParam param) {
    	TestLog.fwLog(tcName + "[Init] ");
		/* This call actually sets reboot flag, which will be checked in
		 * test case controller in order to do reboot
		 */
    	setReboot();
        return true;
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#Execute()
     */
    public void execute() {
    	TestLog.fwLog(tcName + "[execute] ");
    	
        XTVEventFilter eventFilter = (XTVEventFilter) XTVEventFilter
                .getXTVEventFilter();
        eventFilter.setXTVFilterType(XTVFilterType.XPUSH_VIEWED);

        XTVEventList xtvEventList;
        try {
            xtvEventList = (XTVEventList) XTVManager.getInstance()
                    .getXTVEventList(eventFilter,
                            SortType.EVENT_START_TIME_REVERSE);
            if (xtvEventList != null && xtvEventList.size() > 0) {
                int currentPushElementIndex = 0;
                for (currentPushElementIndex = 0; currentPushElementIndex < xtvEventList
                        .size(); currentPushElementIndex++) {
                    XTVEvent currentPushEvent = (XTVEvent) xtvEventList
                            .elementAt(currentPushElementIndex);
                    if (!currentPushEvent.getEventViewedStatus()) {
                        TestLog.fwLog("[execute] Event not viewed is shown in the list of Viewed events");
                        break;
                    }
                }
                if (currentPushElementIndex == xtvEventList.size()) {
                	TestLog.fwLog("All events are viewed events");
                    isTcPass = true;
                }
            } else {
                TestLog.fwLog("[execute] No events found with the specified filter");
                isTcPass = true;
            }
        } catch (InvalidParameterException e) {
            TestLog.fwLog("Err: InvalidParameterException" + e.getMessage());
        } catch (BookingException e) {
            TestLog.fwLog("Err: BookingException" + e.getMessage());
        }
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCaseEx#resume()
     */
    public void resume(String sequenceId, TestCaseParam param) {
		/* After reboot this method will be triggered first
		 * if any initialization or listener registrations
		 * required needs to be done here
		 */
		 TestLog.fwLog("tcName: " + tcName + "Resume");
	}
	
    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#uninit()
     */
    public void unInit() {
    	TestLog.fwLog(tcName + "[unInit] ");
        if( isTcPass ) {
        	TestLog.fwLog(tcName + "[PASS]");
        	setResult(PASS);
        } else {
        	TestLog.fwLog(tcName + "[FAIL]");
        	setResult(FAIL);
        }
    }

}

