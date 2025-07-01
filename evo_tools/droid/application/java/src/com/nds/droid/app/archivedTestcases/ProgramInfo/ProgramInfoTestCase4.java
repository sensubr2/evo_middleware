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
 *  File Name           :  TestCase4.java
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

/* TestCase4:Gets the event long description from Event list */
public class ProgramInfoTestCase4 extends TestCase {
	private DVBEventInfo dvbEventInfo = null;
	private DVBEventList eventList = null;

	public boolean init(String SequenceId, TestCaseParam param) 
	{
		TestLog.debug("ProgramInfoTestCase4: init ");
		dvbEventInfo = new DVBEventInfo();
		return true;
	}

	public void execute() {
		int result = FAIL;
		TestLog.debug("ProgramInfoTestCase4: execute ");
		eventList = dvbEventInfo.getFirstNonEmptyDVBEventList();
		if (null != eventList) 
		{
			result = (compareEventLongDescription()) ? PASS : FAIL;
			TestLog.debug("result" + result);
		}
		else
			TestLog.debug("ProgramInfoTestCase4: EventList Size of all services are Zero");
		setResult(result);
	}

	private boolean compareEventLongDescription() {
		boolean retValue = false;
		TestLog.debug("in compareEventLongDescription");

		for (int index = 0; index < eventList.size(); index++) {
			DVBEvent event = (DVBEvent) eventList.elementAt(index);
			if (null != event) {
				if ((null != event.getEventLongDescription()) && (event.getEventLongDescription().length()!= 0)) {
					retValue = true;
				}
				else
				{
					TestLog.debug("EventLongDescription at index " + index + " is either null or empty");
					return false;
				}
			}
		}
		TestLog.debug("compareEventLongDescription exit");
		return retValue;
	}

	public void unInit() {
		dvbEventInfo = null;
		eventList = null;
	}
}
