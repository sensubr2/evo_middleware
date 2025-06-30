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
 *  Project Name        :  EVENT/Droid
 *  Task/Module Name    :  EVENT(PF and GUIDE)
 *  File Name           :  SIData_001_PFofOneService.java
 *  Author              :  Ajayk
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.SIData;


import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.SIQueryException;
import com.nds.epg.si.SIQueryFilter;
import com.nds.epg.si.SIQueryListener;
import com.nds.epg.si.SIQueryRequest;
import com.nds.epg.si.SIQueryStatus;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.GridSIData;
import com.nds.epg.si.event.GridSIQueryResponse;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;

/**
 * Test:- To validate 2 events(pf) of 1 service *
 * 
 * steps:- 1) Instantiate SI manager and configure the SIQuery. 2) Register
 * SIQuery Listener for asynchronous response 3) Configure eventFilter and get
 * epgservice 4) send SIQuery to retrieve the result(pf Event) 5) IF response is
 * sync the result will be available immediately otherwise it will be retrieved
 * using callback method. 6) validate the result using current time, event start
 * time and event duration.
 * 
 * validate the result as following:- a.) current time should be in between the
 * event start time of event1 and event start time of event2 b.) event2
 * startTime should be equal to event1_end_time( = event1 satrtTime + event1
 * duration) If Any Exception occurred then fail the test cases else check for
 * validation 'a' and 'b'. If both validation passed and if no any exception
 * occurred then pass the test case
 */

public class SIData_001_PFofOneService extends TestCase implements SIQueryListener {

	private String testcaseName = " SIData_001_PFofOneService ";
	private SIManager siManager = null;
	private EventList eventList = null;
	private boolean testResult = false;
	private ServiceFilter serviceFilter = null;
	private ServiceListFactory serviceListFactory = null;
	private CompositeServiceFilter compositeServiceFilter = null;
	private SIQueryFilter siQueryFilter = null;
	private EventFilter eventFilter = null;
	private ServiceSelector serviceSelector = null;
	private boolean exceptionCaught = false;
	private EPGServiceList epgServiceList = null;
	private SIQueryRequest siQueryRequest = null;


	public void notifySIQueryResponseAvailable(SIQueryStatus siQueryStatus) {
		TestLog.debug(testcaseName
				+ ", notifySIQueryResponseAvailable status = "
				+ siQueryStatus.status + ", handle = "
				+ siQueryStatus.queryHandle);
		validateResult(siQueryStatus);
	}

	/**
	 * Initialize reference and tune to service
	 */
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug(testcaseName + ": init start");
		boolean status = false;
		try {
			serviceSelector = new ServiceSelector();
			siManager = SIManager.getInstance();
			siManager.registerSIQueryListener(this);
			eventFilter = DVBEventFilter.getDVBEventFilter();
			serviceFilter = EPGServiceListFilter.getEPGServiceListFilter();
			serviceListFactory = ServiceListFactory.getInstance();
			compositeServiceFilter = CompositeServiceFilter
					.getCompositeServiceFilter();

			siQueryFilter = SIQueryFilter
					.getSIQueryFilter(SIQueryFilter.QUERY_TYPE_GRID);

			TestLog.debug(testcaseName + ", init"
					+ ", tuning to channel no: " + SIDataSuite.dvbService);
			serviceSelector.tuneToChannel(SIDataSuite.dvbService);
			status = true;
		} catch (IllegalArgumentException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init"
					+ ", IllegalArgumentException is occured !!!!!");
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init"
					+ ", ServiceNotFoundException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init"
					+ ", InvalidLocatorException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		} catch (StreamException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init"
					+ ", StreamException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		} 
		/**
		 * delay of 20 sec for tunning to happen
		 */
		stall(20000);
		TestLog.debug(testcaseName + "init ends , status = " + status);
		return status;
	}

	public void execute() {
		TestLog.debug(testcaseName + ": execute start");
		setFilterAndGetPFData();
		TestLog.debug(testcaseName + ": execute end");
	}

	/**
	 * set the required filters and get PF data for the channel
	 */
	private void setFilterAndGetPFData() {
		TestLog.debug(testcaseName
				+ ", setFilterAndGetPFData start " );

		int currentTime = 0;
		byte windowStartIndex = 0;
		currentTime = EPGTime.getUTCCurrentTime();
		TestLog.debug(testcaseName + ", setFilterAndGetPFData"
				+ ", current Time in second = " + currentTime);

		try {
			// setting filter for 2 events
			eventFilter.setEventFilterStartTime(currentTime);
			eventFilter.setEventFilterMaxEvent(2);
			siQueryFilter.setGridEventFilter(eventFilter);

			TestLog.debug(testcaseName + ", setFilterAndGetPFData"
					+ ", service list factory is got");

			serviceFilter.setServiceFilterStartChannelNumber(1);
			serviceFilter.setServiceFilterEndChannelNumber(1000);
			compositeServiceFilter.add(serviceFilter);

			epgServiceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);
			TestLog.debug(testcaseName + ", setFilterAndGetPFData"
					+ ", EpgServiceList size = " + epgServiceList.size());

			siQueryFilter.setGridServiceList(epgServiceList, windowStartIndex,
					1);

			siQueryRequest = SIQueryRequest.getSIQueryRequest(siQueryFilter);
			TestLog.debug(testcaseName + ", setFilterAndGetPFData"
					+ ", triger sendSIQuery ");

			SIQueryStatus siQueryStatus = siManager.sendSIQuery(siQueryRequest);

			TestLog.debug("siQueryStatus status = " + siQueryStatus.status
					+ " queryHandle handle = " + siQueryStatus.queryHandle);

			if (SIQueryStatus.OK == siQueryStatus.status) {
				validateResult(siQueryStatus);
			} else if (SIQueryStatus.PENDING == siQueryStatus.status) {
				TestLog.debug(testcaseName + ", setFilterAndGetPFData"
						+ ", Waiting for callback");
				/**
				 * wait for 30 sec for asynchronous response
				 */
				stall(30000);
			}

		} catch (InvalidParameterException e) {
			TestLog.debug(testcaseName + ", setFilterAndGetPFData"
					+ ", InvalidParameterException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			exceptionCaught = true;
			TestLog.debug(""
					+ testcaseName
					+ ", setFilterAndGetPFData"
					+ ", ObjectNotCreatedException is occured !!!!! message Id = "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (DataNotAvailableException e) {
			exceptionCaught = true;
			TestLog.debug(""
					+ testcaseName
					+ ", setFilterAndGetPFData"
					+ ", DataNotAvailableException is occured !!!!! message Id = "
					+ e.getMessageId());
			e.printStackTrace();
		}

		TestLog.debug(testcaseName
				+ ", setFilterAndGetPFData exit and exceptionCaught = "
				+ exceptionCaught);
	}

	private void validateResult(SIQueryStatus siQueryStatus) {

		int currTime = 0;
		Event event1 = null;
		Event event2 = null;
		TestLog.debug(testcaseName
				+ ", validateResult called and exceptionCaught = "
				+ exceptionCaught);

		try {
			GridSIQueryResponse siQueryResponse = (GridSIQueryResponse) siManager
					.getSIQueryResponse(SIQueryFilter.QUERY_TYPE_GRID,
							siQueryStatus.queryHandle);
			GridSIData gridSiData = ((GridSIQueryResponse) siQueryResponse)
					.getGridData();
			Service[] service = gridSiData.getServiceArray();
			TestLog.debug("size of servicelist  is  = " + service.length);

			for (int i = 0; i < service.length; i++) {
				eventList = gridSiData.getServiceEventList(service[i]);
				try {
					TestLog.debug("size of eventlist at "
							+ service[i].getServiceName() + " is  = "
							+ eventList.size());
				} catch (InvalidServiceException e) {
					TestLog.debug(testcaseName + ", validateResult"
							+ ", InvalidServiceException is occured !!!!!"
							+ e.getMessageId());
					e.printStackTrace();
				}
				event1 = (Event) eventList.elementAt(0);
				event2 = (Event) eventList.elementAt(1);
				currTime = EPGTime.getUTCCurrentTime();
				TestLog.debug(testcaseName + ", validateResult"
						+ ", comparing two events");
				TestLog.debug(testcaseName + ", validateResult"
						+ ", currTime = " + currTime + ", event1 start time = "
						+ event1.getEventStartTime() + " duartion = "
						+ event1.getEventDuration() + "event 2 start time = "
						+ event2.getEventStartTime());
				if (((currTime >= event1.getEventStartTime()) && (currTime <= event2
						.getEventStartTime()))
						&& ((event1.getEventStartTime() + event1
								.getEventDuration() / 1000) == event2
								.getEventStartTime())) {
					TestLog.debug(testcaseName + ", validateResult"
							+ ", test cases will pass now");
					testResult = true;
				} else {
					TestLog.debug(testcaseName + ", validateResult"
							+ ", validation failed !!!!!");
					testResult = false;
				}
			}

			TestLog.debug(testcaseName + ", validateResult result is  = "
					+ testResult + " exceptionCaught = " + exceptionCaught);
		} catch (SIQueryException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", validateResult"
					+ ", SIQueryException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		} catch (DataNotAvailableException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", validateResult"
					+ ", test cases failed because event is not found !!!!!");
			TestLog.debug(testcaseName + ", validateResult"
					+ ", DataNotAvailableException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", validateResult"
					+ ", InvalidLocatorException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		}
	}

	public void unInit() {
		TestLog.debug(testcaseName + ": unInit start ");

		siManager.deRegisterSIQueryListener(this);
		TestLog.debug(testcaseName + "SIQuery Deregistered");

		TestLog.debug(testcaseName + " validation starts");
		TestLog.debug(testcaseName + " exceptionCaught = " + exceptionCaught);
		TestLog.debug(testcaseName + " testResult = " + testResult);
		TestLog.debug(testcaseName + " validation ends");
		/*
		 * If exceptionCaught = false and testResult = true Pass the test case
		 * else fail the test case
		 */
		if ((testResult == true) && (exceptionCaught == false)) {
			TestLog.debug(testcaseName + ", unInit: " + "PASS");
			setResult(PASS);
		} else {
			TestLog.debug(testcaseName + ", unInit: " + "FAIL");
			setResult(FAIL);
		}
		if (epgServiceList != null) {
			epgServiceList.destroy();
		}

		siManager = null;
		eventList = null;
		serviceFilter = null;
		serviceListFactory = null;
		compositeServiceFilter = null;
		siQueryFilter = null;
		eventFilter = null;
		serviceSelector = null;
		siQueryRequest = null;

	}

}
