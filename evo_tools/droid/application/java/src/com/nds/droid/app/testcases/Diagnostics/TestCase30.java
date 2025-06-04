/* ***************************************************************************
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
 *  Task/Module Name    :  Diagnostics
 *  File Name           :  TestCase30.java
 *  Author              :  Sindhu Raj .G
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Diagnostics;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.DiagnosticsManager;
import com.nds.epg.diagnostics.SIDiagnostics;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;

/*  TestCase to get the Tableversion  with invalid TableType from SI Diagnostics and pass the testcase when its  throws an invalidparameter Exception */

public class TestCase30 extends TestCase {

	DiagnosticsManager diagnosticsManager = null;

	SIDiagnostics siDiagnostics = null;

	ServiceSelector serviceSelector = null;

	int serviceFilter = DVBServiceFilter.SVC_TYPE_ALL_MASK;

	EventFilter eventFilter = null;

	TestCaseParam tcp = null;

	int tableversion = -1;

	byte tableType = -1;

	ServiceList serviceList = null;

	Service service = null;

	EventList eventList = null;

	Event event = null;

	EventLocator eventLocator = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");
		tcp = param;

		serviceSelector = new ServiceSelector();
		eventFilter = DVBEventFilter.getDVBEventFilter();
		try {
			serviceList = serviceSelector.createServiceList(serviceFilter);
			service = (Service) serviceList.getCurrentElement();

			eventList = service.getServiceEventList(eventFilter);
			event = (Event) eventList.getCurrentElement();
			eventLocator = event.getEventLocator();
		} catch (Exception e) {
			TestLog
					.debug("got Exception while getting eventlocator so testcase failed ");
			setResult(FAIL);
		}

		return true;
	}

	public void execute() {

		TestLog.debug("Inside Execute");
		diagnosticsManager = DiagnosticsManager.getInstance();

		try {

			TestLog.debug("Trying to get SIDiagnostics");
			siDiagnostics = diagnosticsManager.getSIDiagnostics();

			if (siDiagnostics != null) {

				TestLog.debug("getting the input value from Xml file:");
				tableType = (byte) ParameterExtractor.getIntParamValue(tcp,
						"tableType");
				tableversion = siDiagnostics.getTableVersion(tableType,
						eventLocator);

				TestLog.debug("did not throw Exception so Testcase Failed ");
				setResult(FAIL);
			} else {
				TestLog.debug("returns null object so testcase Failed");
				setResult(FAIL);
			}

		} catch (DiagnosticsException e) {
			TestLog.info("got DiagnosticsException so Testcase Failed");
			e.printStackTrace();
			setResult(FAIL);

		} catch (InvalidParameterException e) {
			TestLog.debug("got InvalidParameterException so Testcase Passed");
			e.printStackTrace();
			setResult(PASS);

		} catch (Exception e) {
			TestLog.debug("General Exception");
			e.printStackTrace();
			setResult(FAIL);

		}

	}

	public void unInit() {

		TestLog.debug("Inside Uninit");

		diagnosticsManager = null;

		siDiagnostics = null;

		serviceSelector = null;

		eventFilter = null;

		serviceList = null;

		event = null;

		eventLocator = null;

	}

}