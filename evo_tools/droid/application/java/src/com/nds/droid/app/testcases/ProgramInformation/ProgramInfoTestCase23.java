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
 *  File Name           :  ProgramInfoTestCase23.java
 *  Author              :  anoops
 *
 *****************************************************************************
 */

/* Desc :- Test case for testing Event Filter with configured value
 * Please refer the XML file(ProgramInfoTestCase23.xml) at path application\java\bin\asset\config\testcases\ProgramInformation 
 * for configured values detail. */

package com.nds.droid.app.testcases.ProgramInformation;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventCategory;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;

public class ProgramInfoTestCase23 extends TestCase {

	TestCaseParam testCaseParam = null;

	ServiceList serList = null;

	Service service = null;

	public boolean init(String id, TestCaseParam param) {

		this.testCaseParam = param;
		TestLog.debug(" Inside init ProgramInfoTestCase23... ");

		try {

			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			service = (Service) serList.elementAt(ParameterExtractor
					.getIntParamValue(testCaseParam, "Service"));
			TestLog.debug(" [ProgramInfoTestCase23][init()] Service name = "
					+ service.getServiceName());
		} catch (InvalidServiceException e) {
			TestLog
					.debug(" [ProgramInfoTestCase23][init()] Exception Caught:InvalidServiceException ");
		}
		return true;
	}

	public void execute() {

		int mainCategoryOfEvent = 0;
		int subCategoryOfEvent = 0;
		int eventIndex = 0;

		try {
			TestLog.debug(" [ProgramInfoTestCase23][execute()] called ");

			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterDuration(24 * 60 * 60);
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog.debug(" [ProgramInfoTestCase23][execute()] eventList :"
					+ eventList.size());

			for (eventIndex = 0; eventIndex < eventList.size(); eventIndex++) {

				Event event = (Event) eventList.elementAt(eventIndex);

				if (EPGTime.getHour(event.getEventStartTime()) == ParameterExtractor
						.getIntParamValue(testCaseParam, "Hours")
						&& (EPGTime.getMinute(event.getEventStartTime()) == ParameterExtractor
								.getIntParamValue(testCaseParam, "Minutes"))) {

					DVBEventCategory dvbEventCategory = (DVBEventCategory) event
							.getEventCategory();
					mainCategoryOfEvent = dvbEventCategory.getMainCategory();
					subCategoryOfEvent = dvbEventCategory.getSubCategory();
					TestLog
							.debug(" [ProgramInfoTestCase23][execute()] mainCategoryOfEvent:"
									+ mainCategoryOfEvent);
					TestLog
							.debug(" [ProgramInfoTestCase23][execute()] subCategoryOfEvent:"
									+ subCategoryOfEvent);

					if ((mainCategoryOfEvent == ParameterExtractor
							.getIntParamValue(testCaseParam, "Main Category"))
							&& (subCategoryOfEvent == ParameterExtractor
									.getIntParamValue(testCaseParam,
											"Sub Category"))) {
						setResult(PASS);
						TestLog
								.debug(" [ProgramInfoTestCase23][execute()] Testcase Passed ");
					} else {
						setResult(FAIL);
						TestLog
								.debug(" [ProgramInfoTestCase23][execute()] Testcase Failed ");
					}
					break;
				}
			}
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [ProgramInfoTestCase23][execute()] Exception Caught: InvalidEventFilterException");
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [ProgramInfoTestCase23][execute()] Exception Caught: InvalidParameterException");
		} catch (InvalidServiceException e) {
			TestLog
					.debug(" [ProgramInfoTestCase23][execute()] Exception Caught: InvalidServiceException");
		} catch (Exception e) {
			TestLog
					.debug(" [ProgramInfoTestCase23][execute()] Exception Caught: "
							+ e.getMessage());
		}
	}

	public void unInit() {

		TestLog.debug(" Inside uninit ProgramInfoTestCase23... ");
		return;
	}
}
