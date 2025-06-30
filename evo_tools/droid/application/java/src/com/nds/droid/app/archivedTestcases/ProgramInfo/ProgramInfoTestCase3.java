/* ***************************************************************************
 *  Created on Feb 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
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
 *  File Name           :  TestCase3.java
 *  Author              :  Ravichandranr
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ProgramInfo;

import com.nds.droid.app.helper.DVBEventInfo;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;

/* TestCase3: Gets the event Description from Event list and validate it */
public class ProgramInfoTestCase3 extends TestCase {

	private DVBEventInfo dvbEventInfo = null;
	private DVBEventList eventList = null;

	public boolean init(String SequenceId, TestCaseParam param) 
	{
		TestLog.debug("ProgramInfoTestCase3: init ");
		dvbEventInfo = new DVBEventInfo();
		return true;
	}

	public void execute() {
		int result = FAIL;
		TestLog.debug("ProgramInfoTestCase3: execute ");
		eventList = dvbEventInfo.getFirstNonEmptyDVBEventList();
		if (null != eventList) 
		{
			result = (compareEventDescription()) ? PASS : FAIL;
			TestLog.debug("result" + result);
		}
		else
			TestLog.debug("ProgramInfoTestCase3: EventList Size of all services are Zero");
		setResult(result);
	}

	private boolean compareEventDescription() {
		boolean retValue = false;
		TestLog.debug("in compareEventDescription");

		for (int index = 0; index < eventList.size(); index++) {
			DVBEvent event = (DVBEvent) eventList.elementAt(index);
			if (null != event) {
				if ((null != event.getEventDescription()) && (event.getEventDescription().length()!= 0))	{
					retValue = true;
				}
				else
				{
					TestLog.debug("EventDescription at index " + index + " is either null or empty");
					return false;
				}
			}
		}
		TestLog.debug("compareEventDescription exit");
		return retValue;
	}

	public void unInit() {
		dvbEventInfo = null;
		eventList = null;
	}
}
