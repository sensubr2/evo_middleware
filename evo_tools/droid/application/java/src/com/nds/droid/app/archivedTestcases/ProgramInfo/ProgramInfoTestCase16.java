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
 *  Task/Module Name    :  Programinfo TestCase16
 *  File Name           :  TestCase16.java
 *  Author              :  Ravichandranr
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ProgramInfo;

import com.nds.droid.app.helper.DVBEventInfo;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;

/* 
 * Gets the Service of the event from event list 
 */
public class ProgramInfoTestCase16 extends TestCase {
	private DVBEventInfo dvbEventList = null;
	private DVBEventList eventList = null;
	private TestCaseParam tcp;
	private int channel_num = 0;
	private ServiceSelector serviceSelector = new ServiceSelector();
	private boolean status = true;

	public boolean init(String SequenceId, TestCaseParam param) {
		TestLog.debug("ProgramInfoTestCase16: init ");
		this.tcp = param;
		channel_num = ParameterExtractor.getIntParamValue(this.tcp,
				"CHANNEL_NUMBER");
		try {
			TestLog.debug("tunning to channel:");
			serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(
					this.tcp, "CHANNEL_NUMBER"));
			stall(120000);

		} catch (IllegalArgumentException e) {
			TestLog.debug("Got IllegalArgumentException:");
			status = false;
		} catch (ServiceNotFoundException e) {
			TestLog.debug("Got ServiceNotFoundException:");
			status = false;
		} catch (InvalidLocatorException e) {
			TestLog.debug("Got InvalidLocatorException:");
			status = false;
		} catch (StreamException e) {
			TestLog.debug("Got StreamException:");
			status = false;
		}

		return status;
	}

	public void execute() {
		int result = FAIL;
		TestLog.debug("ProgramInfoTestCase16: execute ");
		dvbEventList = new DVBEventInfo(this.tcp);
		if (dvbEventList != null) {
			eventList = dvbEventList.getDVBEventList();
			TestLog.debug("eventList size = " + eventList.size());
			if (null != eventList) {
				if (!eventList.isEmpty()) {
					result = (compareEventServiceChannelNumber()) ? PASS : FAIL;
					TestLog.debug("result" + result);
				} else {
					TestLog.info("ProgramInfoTestCase16: FAIL ");
					TestLog
							.info("ProgramInfoTestCase16: EventList Size is Zero");
				}
			}
		}
		setResult(result);
	}

	private boolean compareEventServiceChannelNumber() {
		boolean retValue = false;
		TestLog.debug("in compareEventServiceChannelNumber");
		for (int index = 0; index < eventList.size(); index++) {
			DVBEvent event = (DVBEvent) eventList.elementAt(index);
			if (null != event) {
				if (channel_num == ((DVBService) event.getSerivce())
						.getServiceChannelNumber()) {
					retValue = true;
				} else {
					TestLog
							.debug("Channel number doesn't match with the expected Channel number");
					return false;
				}
			}
		}
		TestLog.debug("compareEventServiceChannelNumber exit");
		return retValue;
	}

	public void unInit() {
		dvbEventList = null;
		eventList = null;
	}
}
