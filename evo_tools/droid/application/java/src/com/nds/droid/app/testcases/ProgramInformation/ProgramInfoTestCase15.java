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
 *  File Name           :  ProgramInfoTestCase15.java
 *  Author              :  anoops
 *
 *****************************************************************************
 */

/* Desc :- Test case for testing Event Filter MAX Event type
 * Please refer the XML file(ProgramInfoTestCase15.xml) at path application\java\bin\asset\config\testcases\ProgramInformation 
 * for more detail. */

package com.nds.droid.app.testcases.ProgramInformation;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;

public class ProgramInfoTestCase15 extends TestCase {

	TestCaseParam tcp = null;

	ServiceList serList = null;

	private Service service = null;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init ProgramInfoTestCase15... ");

		try {
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			service = (Service) serList.elementAt(ParameterExtractor
					.getIntParamValue(tcp, "Service"));
			TestLog.debug(" [ProgramInfoTestCase15][init()] Service name = "
					+ service.getServiceName());

		} catch (InvalidServiceException e) {
			TestLog
					.debug(" [ProgramInfoTestCase15][init()] Exception Caught:InvalidServiceException ");
		}
		return true;
	}

	public void execute() {

		try {

			TestLog.debug(" [ProgramInfoTestCase15][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterMaxEvent(ParameterExtractor
					.getIntParamValue(tcp, "MaxEvent"));
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog
					.debug(" [ProgramInfoTestCase15][execute()] Size of Event List is = "
							+ eventList.size());

			if (eventList.size() <= ParameterExtractor.getIntParamValue(tcp,
					"MaxEvent")) {
				setResult(PASS);
				TestLog
						.debug(" [ProgramInfoTestCase15][execute()] Testcase Passed ");
			} else {
				setResult(FAIL);
				TestLog
						.debug(" [ProgramInfoTestCase15][execute()] Testcase Failed ");
			}

		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [ProgramInfoTestCase15][execute()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog
					.debug(" [ProgramInfoTestCase15][execute()] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [ProgramInfoTestCase15][execute()] Exception Caught:InvalidEventFilterException ");
			setResult(FAIL);
		} catch (Exception e) {
			TestLog
					.debug(" [ProgramInfoTestCase15][execute()] Exception Caught:"
							+ e.getMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {

		TestLog.debug(" Inside uninit ProgramInfoTestCase15... ");
		return;
	}
}
