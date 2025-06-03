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
 *  Task/Module Name    :  Programinfo TestCase23
 *  File Name           :  TestCase23.java
 *  Author              :  Ravichandranr
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ProgramInfo;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceList;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;

/*
 *  Get the EPG Info bytes 
 * 
 */
public class ProgramInfoTestCase23 extends TestCase {
	private DVBEventList eventList = null;
	private TestCaseParam tcp;
	private int totalNoEvent = 0;
	private int[] eventInfo = null;
	private String eventDVBInfo = null;
	private DVBEventFilter eventFilter;
	private DVBServiceList serviceList;
	private DVBService service;
	private ServiceSelector serviceSelector = new ServiceSelector();
	private boolean status = true;

	public boolean init(String SequenceId, TestCaseParam param) {
		TestLog.debug("ProgramInfoTestCase23: init ");
		this.tcp = param;
		totalNoEvent = ParameterExtractor.getIntParamValue(this.tcp,
				"TOTAL_NO_OF_EVENT");
		TestLog.debug("TotalNoEvent = " + totalNoEvent);
		eventInfo = new int[totalNoEvent];
		eventDVBInfo = new String();
		for (int index = 0; index < totalNoEvent; index++) {
			eventDVBInfo = "EVENT_USER_NIBBLE_INDEX_" + index;
			eventInfo[index] = ParameterExtractor.getIntParamValue(this.tcp,
					eventDVBInfo);
		}

		try {
			TestLog.debug("tunning to channel:");
			serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(
					param, "CHANNEL_NUMBER"));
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
		TestLog.debug("ProgramInfoTestCase23: execute ");

		eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();

		serviceList = (DVBServiceList) serviceSelector.getServiceList();

		TestLog.debug("DVB ServiceList Size = " + serviceList.size());

		if (serviceList.size() > 0) {
			service = (DVBService) serviceList.elementAt(0);
			try {
				eventList = (DVBEventList) service
						.getServiceEventList(eventFilter);

				TestLog.debug("EventList Size for service "
						+ service.getServiceChannelNumber() + " = "
						+ eventList.size());
				if (eventList.size() >= totalNoEvent) {
					result = (compareEPGInfoBits()) ? PASS : FAIL;
				} else {
					TestLog
							.debug("Either event list is empty or number of events less than "
									+ totalNoEvent);
				}
			} catch (InvalidServiceException e) {
				TestLog.debug("InvalidServiceException");
			} catch (InvalidEventFilterException e) {
				TestLog.debug("InvalidEventFilterException");
			}
		}
		setResult(result);
	}

	private boolean compareEPGInfoBits() {
		boolean retValue = false;
		int count = 0;
		DVBEvent event = null;
		for (int i = 0; i < totalNoEvent; i++) {
			event = (DVBEvent) eventList.elementAt(i);
			try {
				byte[] epgInfo = event.getEPGInfoBits(eventInfo[i]);
				if (epgInfo != null) {
					TestLog.debug(" epgInfo.length = " + epgInfo.length);
					if (epgInfo.length == eventInfo[i]) {
						count++;
						TestLog.debug("count : " + count);
					}
				}
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException");
			}
		}
		TestLog.debug("count : " + count);
		TestLog.debug("TotalNoEvent : " + totalNoEvent);
		if (count == totalNoEvent) {
			retValue = true;
			TestLog.debug("count == totalNoEvent");
		}
		return retValue;
	}

	public void unInit() {
		TestLog.debug("ProgramInfoTestCase23: uninit ");
		eventList = null;
		tcp = null;
		eventFilter = null;
		serviceSelector = null;
		serviceList = null;
		service = null;
		eventDVBInfo = null;
	}
}
