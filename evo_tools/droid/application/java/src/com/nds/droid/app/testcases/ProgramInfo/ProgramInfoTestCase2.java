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
 *  File Name           :  TestCase2.java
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

/* 
 * TestCase2-Gets the event name from Event list & validates it
 * */

public class ProgramInfoTestCase2 extends TestCase {
	private DVBEventInfo dvbEventInfo = null;
	private DVBEventList eventList = null;

	public boolean init(String SequenceId, TestCaseParam param) 
	{
		TestLog.debug("ProgramInfoTestCase2: init ");
		dvbEventInfo = new DVBEventInfo();
		return true;
	}

	public void execute() {
		int result = FAIL;
		TestLog.debug("ProgramInfoTestCase2: execute ");
		eventList = dvbEventInfo.getFirstNonEmptyDVBEventList();
		if (null != eventList) 
		{
			result = (compareEventName()) ? PASS : FAIL;
			TestLog.debug("result" + result);
		}
		else
			TestLog.debug("ProgramInfoTestCase2: EventList Size of all services are Zero");
		setResult(result);
	}

	private boolean compareEventName() {
		boolean retValue = false;
		int index = 0;
		TestLog.debug("in compareEventName");			
		for (index = 0; index < eventList.size(); index++) 
		{
			DVBEvent event = (DVBEvent) eventList.elementAt(index);
			if(null != event)	{
				if (null != event.getEventName()) {
					retValue = true;
				}
				else
				{
					TestLog.debug("EventName at index " + index + " is null");
					return false;
				}
			}
		}		
		TestLog.debug("compareEventName exit");
		return retValue;
	}

	public void unInit() {
		dvbEventInfo = null;
		eventList = null;
	}
}
