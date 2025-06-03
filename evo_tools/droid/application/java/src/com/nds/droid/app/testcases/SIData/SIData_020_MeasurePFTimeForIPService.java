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
 *  Project Name        :  Event/Droid
 *  Task/Module Name    :  Event(PF)
 *  File Name           :  SIData_020_MeasurePFTimeForIPService.java
 *  Author              :  Ajayk
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.SIData;

import com.nds.core.ObjectNotCreatedException;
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

/**
 * 
 * Test: - Test to measure time to launch pf for DVB service
 * 
 * steps:- 1)get a DVB service. 2)Register SI Query Listener 3)configure the
 * filter for 2 events for a single service 4)Send the request with above
 * configuration 5)In notification check the event current time and event
 * duration 6) First Event start time + event1 duration = event2 start time
 * 7)time taken to retrieve the pf events should be less than 100ms.
 * 
 */
public class SIData_020_MeasurePFTimeForIPService extends TestCase implements
		SIQueryListener {

	private String testcaseName = " SIData_020_MeasurePFTimeForIPService ";
	private SIManager siManager = null;
	private EventList eventList = null;
	private boolean testResult = false;
	private ServiceFilter serviceFilter = null;
	private ServiceListFactory serviceListFactory = null;
	private CompositeServiceFilter compositeServiceFilter = null;
	private SIQueryFilter siQueryFilter = null;
	private EventFilter eventFilter = null;

	private boolean exceptionCaught = false;
	private EPGServiceList epgServiceList = null;
	private SIQueryRequest siQueryRequest = null;
	private Service ipService;

	private boolean ipServiceFound;
	private int timeTakenToRetrievePF;
	private long pfStartTime = 0;
	private long pfEndTime = 0;
	private boolean ipServiceGot;

	public void notifySIQueryResponseAvailable(SIQueryStatus siQueryStatus) {
		TestLog.debug(testcaseName
				+ ", notifySIQueryResponseAvailable status = "
				+ siQueryStatus.status + ", handle = "
				+ siQueryStatus.queryHandle);
		validateResult(siQueryStatus);
	}

	/**
	 * Initialize referance and tune to service
	 */
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug(testcaseName + ": init start");
		boolean status = false;

		try {

			siManager = SIManager.getInstance();
			siManager.registerSIQueryListener(this);
			eventFilter = DVBEventFilter.getDVBEventFilter();
			serviceFilter = EPGServiceListFilter.getEPGServiceListFilter();
			serviceListFactory = ServiceListFactory.getInstance();
			compositeServiceFilter = CompositeServiceFilter
					.getCompositeServiceFilter();

			siQueryFilter = SIQueryFilter
					.getSIQueryFilter(SIQueryFilter.QUERY_TYPE_GRID);

			status = true;
		} catch (IllegalArgumentException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init"
					+ ", IllegalArgumentException is occured !!!!!");
			e.printStackTrace();
		}
		/**
		 * delay of 10 sec for tunning to happen
		 */
		stall(10000);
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
		TestLog.debug(testcaseName + ", setFilterAndGetPFData start, ");

		int currentTime = 0;
		int windowStartIndex = 0;
		int windowEndIndex = 0;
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

			serviceFilter.setServiceFilterStartChannelNumber(10);
			serviceFilter.setServiceFilterEndChannelNumber(1000);
			compositeServiceFilter.add(serviceFilter);

			epgServiceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);
			TestLog.debug(testcaseName + ", setFilterAndGetPFData"
					+ ", EpgServiceList size = " + epgServiceList.size());

			for (int index = 0; index < epgServiceList.size(); index++) {
				ipService = (Service) epgServiceList.get(index);

				if (ipService.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_IP) {
					TestLog.debug("index at ip service = " + index);
					windowStartIndex = index;
					ipServiceFound = true;
					break;
				}
			}

			TestLog.debug(testcaseName + " window start index= "
					+ windowStartIndex);
			windowEndIndex = windowStartIndex + 1;

			if (ipServiceFound == true) {
				siQueryFilter.setGridServiceList(epgServiceList,
						windowStartIndex, windowEndIndex);

				siQueryRequest = SIQueryRequest
						.getSIQueryRequest(siQueryFilter);
				TestLog.debug(testcaseName + ", setFilterAndGetPFData"
						+ ", triger sendSIQuery ");

				pfStartTime = EPGTime.getOSTicks();
				SIQueryStatus siQueryStatus = siManager
						.sendSIQuery(siQueryRequest);

				TestLog.debug("siQueryStatus status = " + siQueryStatus.status
						+ " queryHandle handle = " + siQueryStatus.queryHandle);

				if (SIQueryStatus.OK == siQueryStatus.status) {
					TestLog.debug(testcaseName
							+ ", setFilterAndGetPFData it is  synchronous call");
					validateResult(siQueryStatus);
				} else if (SIQueryStatus.PENDING == siQueryStatus.status) {
					TestLog.debug(testcaseName + ", setFilterAndGetPFData"
							+ ", Waiting for callback");
					/**
					 * wait for 20 sec for asynchronous response
					 */
					stall(20000);
				}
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
			if(service[0].getAssociatedDeliveryType() == Service.DELIVERY_TYPE_IP){
				ipServiceGot = true;
			}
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
							+ ", validation success !!!!!");
					testResult = true;
				} else {
					TestLog.debug(testcaseName + ", validateResult"
							+ ", validation failed !!!!!");
					testResult = false;
				}
			}
			pfEndTime = EPGTime.getOSTicks();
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
		TestLog.debug(testcaseName + ": unInit start exceptionCaught = "
				+ exceptionCaught + " testResult = " + testResult
				+ " ipServiceFound = " + ipServiceFound+" ipServiceGot = "+ipServiceGot);

		siManager.deRegisterSIQueryListener(this);
		TestLog.debug(testcaseName + "SIQuery Deregistered");
		/*
		 * If exceptionCaught = false and testResult = true time taken should be
		 * less than 100 millisecond,Ipservice should be acquired Pass the test
		 * case else fail the test case
		 */
		timeTakenToRetrievePF = (int) (pfEndTime - pfStartTime);
		TestLog.debug(testcaseName + " pfStartTime = " + pfStartTime
				+ " pf end time = " + pfEndTime + " timeTakenToRetrievePF = " + timeTakenToRetrievePF);

		TestLog.debug(testcaseName + " uninit max_PF_RETRIVAL_TIME = "
				+ SIDataSuite.max_PF_RETRIVAL_TIME);
		if ((testResult == true) && (exceptionCaught == false)
				&& (ipServiceFound == true)
				&& (timeTakenToRetrievePF < SIDataSuite.max_PF_RETRIVAL_TIME)&&(ipServiceGot == true)) {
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
		siQueryRequest = null;

	}

}
