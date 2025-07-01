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
 *  File Name           :  TestCase1.java
 *  Author              :  Ravichandranr
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ProgramInfo;

import com.nds.droid.app.helper.DVBEventInfo;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.event.DVBEventList;

/* Test Case Description: Gets the list of event from currently tuned service */
public class ProgramInfoTestCase1 extends TestCase {

	private DVBEventInfo dvbEventList = null;
	private DVBEventList eventList = null;
	private TestCaseParam tcp = null;

	public boolean init(String SequenceId, TestCaseParam param) {
		TestLog.debug("ProgramInfoTestCase1: init ");
		this.tcp = param;

		return true;
	}

	public void execute() {
		int result = FAIL;
		TestLog.debug("ProgramInfoTestCase1: execute ");
		dvbEventList = new DVBEventInfo(this.tcp);
		if (dvbEventList != null) {
			eventList = dvbEventList.getDVBEventList();
			TestLog.debug("DVBeventList size" + eventList.size());

			if (null != eventList) {
				if (eventList.isEmpty()) {
					TestLog.debug("ProgramInfoTestCase1: FAIL ");
					TestLog
							.debug("ProgramInfoTestCase1: EventList Size is Zero");
				} else {
					TestLog.debug("ProgramInfoTestCase1: PASS ");
					result = PASS;
				}

			}
		}
		setResult(result);
	}

	public void unInit() {
		dvbEventList = null;
		TestLog.debug("ProgramInfoTestCase1: unInit ");
	}
}
