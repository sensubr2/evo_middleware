/* ***************************************************************************
 *  Created on May 9, 2009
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
 *  Task/Module Name    :  ProgramInformation
 *  File Name           :  ProgramInfoTestCase14.java
 *  Author              :  anoops
 *
 *****************************************************************************
 */

/* Desc :- Test case for testing Event Filter Start Time and Event Duration type
 * Please refer the XML file(ProgramInfoTestCase14.xml) at path application\java\bin\asset\config\testcases\ProgramInformation 
 * for more detail. */

package com.nds.droid.app.testcases.ProgramInformation;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;

public class ProgramInfoTestCase14 extends TestCase {

	TestCaseParam tcp = null;

	ServiceList serList = null;

	private Service service = null;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init ProgramInfoTestCase14... ");

		try {
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			service = (Service) serList.elementAt(ParameterExtractor
					.getIntParamValue(tcp, "Service"));
			TestLog.debug(" [ProgramInfoTestCase14][init()] Service name = "
					+ service.getServiceName());

		} catch (InvalidServiceException e) {
			TestLog
					.debug(" [ProgramInfoTestCase14][init()] Exception Caught:InvalidServiceException ");
		}
		return true;
	}

	public void execute() {

		Event firstEvent = null;
		Event lastEvent = null;
		int duration = 2 * 60 * 60;
		int currentTime = EPGTime.getUTCCurrentTime();
		int firstEventEndTime = 0;
		boolean testCasePassed = false;

		try {

			TestLog.debug(" [ProgramInfoTestCase14][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterDuration(duration);
			eventFilter.setEventFilterStartTime(currentTime);
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog
					.debug(" [ProgramInfoTestCase14][execute()] Size of Event List is = "
							+ eventList.size());

			if (eventList.size() != 0) {
				firstEvent = (Event) eventList.elementAt(0);
				lastEvent = (Event) eventList.elementAt(eventList.size() - 1);
				firstEventEndTime = firstEvent.getEventStartTime()
						+ ((firstEvent.getEventDuration()) / 1000);

				TestLog
						.debug(" [ProgramInfoTestCase14][execute()] First Event name = "
								+ firstEvent.getEventName());
				TestLog
						.debug(" [ProgramInfoTestCase14][execute()] Last Event name = "
								+ lastEvent.getEventName());
				if (eventList.size() == 1) {
					if ((firstEvent.getEventStartTime() <= currentTime)
							&& (currentTime <= firstEventEndTime)) {
						if (firstEventEndTime < currentTime + duration) {
							testCasePassed = true;
						}
					}
				} else {
					if ((firstEvent.getEventStartTime() <= currentTime)
							&& (currentTime <= firstEventEndTime)) {
						if ((firstEventEndTime < currentTime + duration)
								&& (lastEvent.getEventStartTime() > currentTime)) {
							testCasePassed = true;
						}
					}

				}
			}

		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [ProgramInfoTestCase14][execute()] Exception Caught:InvalidParameterException ");
		} catch (NoSuchElementException e) {
			TestLog
					.debug(" [ProgramInfoTestCase14][execute()] Exception Caught:NoSuchElementException ");
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [ProgramInfoTestCase14][execute()] Exception Caught:InvalidEventFilterException ");
		} catch (Exception e) {
			TestLog
					.debug(" [ProgramInfoTestCase14][execute()] Exception Caught:"
							+ e.getMessage());
		}
		if (testCasePassed == true) {
			setResult(PASS);
			TestLog
					.debug(" [ProgramInfoTestCase14][execute()] Testcase Passed ");
		} else {
			setResult(FAIL);
			TestLog
					.debug(" [ProgramInfoTestCase14][execute()] Testcase Failed ");
		}
	}

	public void unInit() {

		TestLog.debug(" Inside uninit ProgramInfoTestCase14... ");
		return;
	}
}
