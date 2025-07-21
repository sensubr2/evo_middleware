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
 *  File Name           :  ProgramInfoTestCase1.java
 *  Author              :  anoops
 *
 *****************************************************************************
 */

/* Desc :- Test case for testing Event Filter of main category 'CATEGORY_MOVIE_DRAM' and sub category (1-15) type
 * Please refer the XML file(ProgramInfoTestCase1.xml) at path application\java\bin\asset\config\testcases\ProgramInformation 
 * for more detail. */

package com.nds.droid.app.testcases.ProgramInformation;

import java.util.NoSuchElementException;

import com.nds.core.epg.si.event.DVBEventCategoryImpl;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventCategory;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;

public class ProgramInfoTestCase1 extends TestCase {

	TestCaseParam testCaseParam = null;

	ServiceList serList = null;

	Service service = null;

	int mainCategory = 0;

	int subCategory = 0;

	public boolean init(String id, TestCaseParam param) {

		this.testCaseParam = param;
		TestLog.debug(" Inside init ProgramInfoTestCase1... ");

		try {

			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			service = (Service) serList.elementAt(ParameterExtractor
					.getIntParamValue(testCaseParam, "Service"));
			TestLog.debug(" [ProgramInfoTestCase1][init()] Service name = "
					+ service.getServiceName());
			mainCategory = ParameterExtractor.getIntParamValue(testCaseParam,
					"Main Category");
			subCategory = ParameterExtractor.getIntParamValue(testCaseParam,
					"Sub Category");

		} catch (InvalidServiceException e) {
			TestLog
					.debug(" [ProgramInfoTestCase1][init()] Exception Caught:InvalidServiceException ");
		}
		return true;
	}

	public void execute() {
		int i = 0;
		int mainCategoryOfEvent = 0;
		int subCategoryOfEvent = 0;
		boolean testcasepassed = false;

		try {

			TestLog.debug(" [ProgramInfoTestCase1][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			EventCategory evCategory = new DVBEventCategoryImpl(mainCategory,
					subCategory);
			eventFilter.setEventFilterCategory(evCategory);
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog.debug(" [ProgramInfoTestCase1][init()] mainCategory = "
					+ mainCategory);
			TestLog.debug(" [ProgramInfoTestCase1][init()] subCategory = "
					+ subCategory);

			TestLog
					.debug(" [ProgramInfoTestCase1][execute()] main Category of Event = "
							+ ((DVBEventCategory) evCategory).getMainCategory());
			TestLog
					.debug(" [ProgramInfoTestCase1][execute()] sub Category of Event = "
							+ ((DVBEventCategoryImpl) evCategory)
									.getSubCategory());

			TestLog
					.debug(" [ProgramInfoTestCase1][execute()] Size of Event List is = "
							+ eventList.size());
			if (eventList.size() != 0) {
				testcasepassed = true;

				for (i = 0; i < eventList.size(); i++) {
					Event event = (Event) eventList.elementAt(i);
					evCategory = event.getEventCategory();
					DVBEventCategory dvbEventCategory = (DVBEventCategory) event
							.getEventCategory();
					mainCategoryOfEvent = dvbEventCategory.getMainCategory();
					subCategoryOfEvent = dvbEventCategory.getSubCategory();
					TestLog
							.debug(" [ProgramInfoTestCase1][execute()] main Category of Event = "
									+ mainCategoryOfEvent);
					TestLog
							.debug(" [ProgramInfoTestCase1][execute()] sub Category of Event = "
									+ subCategoryOfEvent);
					if (((mainCategoryOfEvent != mainCategory) || (subCategoryOfEvent != subCategory))) {
						testcasepassed = false;
						break;
					}
				}
			} else {
				TestLog
						.debug(" [ProgramInfoTestCase1][execute()] There is no event in the service of requested category ");
			}

		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [ProgramInfoTestCase1][execute()] Exception Caught:InvalidParameterException ");
		} catch (NoSuchElementException e) {
			TestLog
					.debug(" [ProgramInfoTestCase1][execute()] Exception Caught:NoSuchElementException ");
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [ProgramInfoTestCase1][execute()] Exception Caught:InvalidEventFilterException ");
		} catch (Exception e) {
			TestLog
					.debug(" [ProgramInfoTestCase1][execute()] Exception Caught:"
							+ e.getMessage());
		}

		if (testcasepassed == true) {
			setResult(PASS);
			TestLog
					.debug(" [ProgramInfoTestCase1][execute()] Testcase Passed ");
		} else {
			setResult(FAIL);
			TestLog
					.debug(" [ProgramInfoTestCase1][execute()] Testcase Failed ");
		}

	}

	public void unInit() {

		TestLog.debug(" Inside uninit ProgramInfoTestCase1... ");
		return;
	}
}
