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
 *  File Name           :  S7_T1_SIData.java
 *  Author              :  Generated from SIData_001_PFofOneService and SIData_002_OneDayEventOfTwoService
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
 * Combined Test: S7_T1_SIData - SI Data Combined Test Cases
 * 
 * This test combines four SI data validation scenarios:
 * Test Case 1: Validate 2 events (PF) of 1 service
 * Test Case 2: Validate 24 hours event data for DVB services
 * Test Case 3: Validate 48 hours event data for DVB services
 * Test Case 4: Measure PF time for DVB service
 * 
 * Test Case 1 Steps:
 * 1) Instantiate SI manager and configure the SIQuery
 * 2) Register SIQuery Listener for asynchronous response
 * 3) Configure eventFilter and get epgservice
 * 4) Send SIQuery to retrieve the result (PF Event)
 * 5) Validate the result using current time, event start time and event duration
 * 
 * Test Case 2 Steps:
 * 1) Get the EPG service list and find DVB services
 * 2) Perform SI query with proper service and event filters for 24 hrs duration
 * 3) Validate 24hrs event data is populated without holes in-between events
 * 
 * Test Case 3 Steps:
 * 1) Use the same DVB service found in Test Case 2
 * 2) Perform SI query with proper service and event filters for 48 hrs duration
 * 3) Validate 48hrs event data is populated without holes in-between events
 * 
 * Test Case 4 Steps:
 * 1) Get a DVB service from the service list
 * 2) Configure filter for 2 events (PF) for a single service
 * 3) Measure time before and after sending SI query
 * 4) Validate PF event continuity and time performance
 * 
 * Validation Criteria:
 * Test Case 1: Current time should be between event1 start time and event2 start time,
 *              and event2 start time should equal event1 end time
 * Test Case 2: Service list should contain DVB services with continuous 24hr event data
 * Test Case 3: Service list should contain DVB services with continuous 48hr event data
 * Test Case 4: Time taken to retrieve PF events should be within acceptable limits
 */
public class S7_T1_SIData extends TestCase implements SIQueryListener {

	private String testcaseName = "S7_T1_SIData";
	private SIManager siManager = null;
	private EventList eventList = null;
	private ServiceFilter serviceFilter = null;
	private ServiceListFactory serviceListFactory = null;
	private CompositeServiceFilter compositeServiceFilter = null;
	private SIQueryFilter siQueryFilter = null;
	private EventFilter eventFilter = null;
	private ServiceSelector serviceSelector = null;
	private EPGServiceList epgServiceList = null;
	private SIQueryRequest siQueryRequest = null;
	
	// Test case control variables
	private int testCaseCounter = 0;
	private boolean exceptionCaught = false;
	
	// Test case 1 (PF) variables
	private boolean testCase1Result = false;
	private boolean testCase1Complete = false;
	
	// Test case 2 (24hr) variables
	private boolean testCase2Result = false;
	private boolean testCase2Complete = false;
	private int serviceListSize = 0;
	private boolean dvbServiceFound = false;
	private int dvbServiceIndex = -1;
	private int dvbServiceEventListSize = 0;
	private int dvbServiceEventCount = 1;
	
	// Test case 3 (48hr) variables
	private boolean testCase3Result = false;
	private boolean testCase3Complete = false;
	private int dvbService48hrEventListSize = 0;
	private int dvbService48hrEventCount = 1;
	
	// Test case 4 (PF Time Measurement) variables
	private boolean testCase4Result = false;
	private boolean testCase4Complete = false;
	private long pfStartTime = 0;
	private long pfEndTime = 0;
	private long timeTakenToRetrievePF = 0;
	private boolean dvbServiceGot = false;

	public void notifySIQueryResponseAvailable(SIQueryStatus siQueryStatus) {
		TestLog.debug(testcaseName
				+ ", notifySIQueryResponseAvailable status = "
				+ siQueryStatus.status + ", handle = "
				+ siQueryStatus.queryHandle + ", testCaseCounter = " + testCaseCounter);
		
		if (testCaseCounter == 0) {
			validatePFResult(siQueryStatus);
		} else if (testCaseCounter == 1) {
			verify24HourEventData(siQueryStatus);
		} else if (testCaseCounter == 2) {
			verify48HourEventData(siQueryStatus);
		} else if (testCaseCounter == 3) {
			validatePFTimeResult(siQueryStatus);
		}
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
		 * delay of 40 sec for tune and collect SI event info
		 */
		stall(40000);
		TestLog.debug(testcaseName + " init ends, status = " + status);
		return status;
	}

	public void execute() {
		TestLog.debug(testcaseName + ": execute start");
		
		// Execute Test Case 1: PF Event validation
		if (testCaseCounter == 0) {
			TestLog.debug(testcaseName + ": Executing Test Case 1 - PF Event Validation");
			executeTestCase1_PFValidation();
		}
		
		TestLog.debug(testcaseName + ": execute end");
	}

	/**
	 * Test Case 1: Execute PF validation test
	 */
	private void executeTestCase1_PFValidation() {
		TestLog.debug(testcaseName + ", executeTestCase1_PFValidation start");

		int currentTime = 0;
		byte windowStartIndex = 0;
		currentTime = EPGTime.getUTCCurrentTime();
		TestLog.debug(testcaseName + ", executeTestCase1_PFValidation"
				+ ", current Time in second = " + currentTime);
		int  startChannel = SIDataSuite.dvbService;
		int endChannel = startChannel + 50;

		try {
			// Set up service list for Test Case 1
			serviceFilter.setServiceFilterStartChannelNumber(startChannel);
			serviceFilter.setServiceFilterEndChannelNumber(endChannel);
			compositeServiceFilter.add(serviceFilter);

			epgServiceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);
			TestLog.debug(testcaseName + ", executeTestCase1_PFValidation"
					+ ", EpgServiceList size = " + epgServiceList.size());
			serviceListSize = epgServiceList.size();

			// Setting filter for 2 events (PF)
			eventFilter.setEventFilterStartTime(currentTime);
			//eventFilter.setEventFilterMaxEvent(2);
			eventFilter.setEventFilterDuration(24 * 60 * 60 * 1000); // 24 hrs duration
			siQueryFilter.setGridEventFilter(eventFilter);

			siQueryFilter.setGridServiceList(epgServiceList, windowStartIndex, 1);

			siQueryRequest = SIQueryRequest.getSIQueryRequest(siQueryFilter);
			TestLog.debug(testcaseName + ", executeTestCase1_PFValidation"
					+ ", trigger sendSIQuery ");

			SIQueryStatus siQueryStatus = siManager.sendSIQuery(siQueryRequest);

			TestLog.debug("siQueryStatus status = " + siQueryStatus.status
					+ " queryHandle handle = " + siQueryStatus.queryHandle);

			if (SIQueryStatus.OK == siQueryStatus.status) {
				validatePFResult(siQueryStatus);
			} else if (SIQueryStatus.PENDING == siQueryStatus.status) {
				TestLog.debug(testcaseName + ", executeTestCase1_PFValidation"
						+ ", Waiting for callback");
				/**
				 * wait for 30 sec for asynchronous response
				 */
				stall(30000);
			}

		} catch (InvalidParameterException e) {
			TestLog.debug(testcaseName + ", executeTestCase1_PFValidation"
					+ ", InvalidParameterException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", executeTestCase1_PFValidation"
					+ ", ObjectNotCreatedException is occured !!!!! message Id = "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (DataNotAvailableException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", executeTestCase1_PFValidation"
					+ ", DataNotAvailableException is occured !!!!! message Id = "
					+ e.getMessageId());
			e.printStackTrace();
		}

		TestLog.debug(testcaseName + ", executeTestCase1_PFValidation exit");
	}

	/**
	 * Test Case 1: Validate PF result
	 */
	private void validatePFResult(SIQueryStatus siQueryStatus) {

		int currTime = 0;
		Event event1 = null;
		Event event2 = null;
		TestLog.debug(testcaseName + ", validatePFResult called, testCaseCounter = " + testCaseCounter);

		try {
			GridSIQueryResponse siQueryResponse = (GridSIQueryResponse) siManager
					.getSIQueryResponse(SIQueryFilter.QUERY_TYPE_GRID,
							siQueryStatus.queryHandle);
			GridSIData gridSiData = ((GridSIQueryResponse) siQueryResponse)
					.getGridData();
			Service[] service = gridSiData.getServiceArray();
			TestLog.debug("Test Case 1: size of servicelist = " + service.length);

			for (int i = 0; i < service.length; i++) {
				eventList = gridSiData.getServiceEventList(service[i]);
				try {
					TestLog.debug("Test Case 1: size of eventlist at "
							+ service[i].getServiceName() + " is = "
							+ eventList.size());
				} catch (InvalidServiceException e) {
					TestLog.debug(testcaseName + ", validatePFResult"
							+ ", InvalidServiceException is occured !!!!!"
							+ e.getMessageId());
					e.printStackTrace();
				}
				
				if (eventList.size() >= 2) {
					event1 = (Event) eventList.elementAt(0);
					event2 = (Event) eventList.elementAt(1);
					currTime = EPGTime.getUTCCurrentTime();
					TestLog.debug(testcaseName + ", validatePFResult"
							+ ", comparing two events");
					TestLog.debug(testcaseName + ", validatePFResult"
							+ ", currTime = " + currTime + ", event1 start time = "
							+ event1.getEventStartTime() + " duration = "
							+ event1.getEventDuration() + " event 2 start time = "
							+ event2.getEventStartTime());
					
					if (((currTime >= event1.getEventStartTime()) && (currTime <= event2
							.getEventStartTime()))
							&& ((event1.getEventStartTime() + event1
									.getEventDuration() / 1000) == event2
									.getEventStartTime())) {
						TestLog.debug(testcaseName + ", validatePFResult"
								+ ", Test Case 1 validation PASSED");
						testCase1Result = true;
						break;
					} else {
						TestLog.debug(testcaseName + ", validatePFResult"
								+ ", Test Case 1 validation FAILED !!!!!");
						testCase1Result = false;
					}
				} else {
					TestLog.debug(testcaseName + ", validatePFResult"
							+ ", Test Case 1 FAILED - insufficient events");
					testCase1Result = false;
				}
			}

		} catch (SIQueryException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", validatePFResult"
					+ ", SIQueryException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		} catch (DataNotAvailableException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", validatePFResult"
					+ ", DataNotAvailableException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", validatePFResult"
					+ ", InvalidLocatorException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		}
		
		testCase1Complete = true;
		TestLog.debug(testcaseName + ", Test Case 1 complete, result = " + testCase1Result);
		
		// Move to Test Case 2
		testCaseCounter++;
		executeTestCase2_24HourValidation();
	}

	/**
	 * Test Case 2: Execute 24-hour event validation test
	 */
	private void executeTestCase2_24HourValidation() {
		TestLog.debug(testcaseName + ": Executing Test Case 2 - 24 Hour Event Validation");

		// Find DVB service indexes first
		findDvbServiceIndexes();

		// Get event data for DVB service if found
		if (dvbServiceFound == true) {
			TestLog.debug(testcaseName + ", executeTestCase2_24HourValidation"
					+ ", setting filter for DVB service to get 24hr event data");
			setFilterAndGet24HourEventData(dvbServiceIndex);
		} else {
			TestLog.debug(testcaseName + ", executeTestCase2_24HourValidation"
					+ ", No DVB service found - Test Case 2 and 3 FAILED");
			testCase2Result = false;
			testCase2Complete = true;
			testCase3Result = false;
			testCase3Complete = true;
		}
	}

	/**
	 * Find DVB service indexes from the service list
	 */
	private void findDvbServiceIndexes() {
		TestLog.debug(testcaseName + ", findDvbServiceIndexes start");
		TestLog.debug(testcaseName + ", findDvbServiceIndexes, epgServiceList.size = "
				+ epgServiceList.size());

		for (int serviceIndex = 0; serviceIndex < epgServiceList.size(); serviceIndex++) {
			Service service = (Service) epgServiceList.get(serviceIndex);
			try {
				TestLog.debug(testcaseName + ", findDvbServiceIndexes, service name["
						+ serviceIndex + "] = " + service.getServiceName()
						+ ", DeliveryType = "
						+ service.getAssociatedDeliveryType());

				if (dvbServiceFound == false) {
					if (service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) {
						dvbServiceIndex = serviceIndex;
						dvbServiceFound = true;
						TestLog.debug(testcaseName
								+ ", findDvbServiceIndexes, DVB service Found, service name["
								+ serviceIndex + "] = "
								+ service.getServiceName()
								+ ", dvbServiceIndex = " + dvbServiceIndex);
						break;
					}
				}

			} catch (InvalidServiceException e) {
				TestLog.debug(testcaseName
						+ ", findDvbServiceIndexes, InvalidServiceException is occured !!!!!"
						+ e.getMessageId());
				e.printStackTrace();
			}
		}

		TestLog.debug(testcaseName + ", findDvbServiceIndexes end");
	}

	/**
	 * Set filter and get 24-hour event data
	 */
	private void setFilterAndGet24HourEventData(int index) {
		TestLog.debug(testcaseName + ", setFilterAndGet24HourEventData start, index = " + index);

		int currentTime = 0;
		int windowStartIndex = 0;
		int windowEndIndex = 0;

		currentTime = EPGTime.getUTCCurrentTime();
		TestLog.debug(testcaseName + ", setFilterAndGet24HourEventData"
				+ ", current Time in second = " + currentTime);

		try {
			// Create new filter for 24-hour test
			eventFilter = DVBEventFilter.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(currentTime);
			eventFilter.setEventFilterDuration(24 * 60 * 60 * 1000); // 24 hrs duration
			siQueryFilter.setGridEventFilter(eventFilter);

			windowStartIndex = index;
			windowEndIndex = index + 1;
			siQueryFilter.setGridServiceList(epgServiceList, windowStartIndex, windowEndIndex);

			siQueryRequest = SIQueryRequest.getSIQueryRequest(siQueryFilter);

			TestLog.debug(testcaseName + ", setFilterAndGet24HourEventData"
					+ ", sendSIQuery triggered");
			SIQueryStatus siQueryStatus = siManager.sendSIQuery(siQueryRequest);

			TestLog.debug(testcaseName
					+ ", setFilterAndGet24HourEventData, siQueryStatus status = "
					+ siQueryStatus.status + ", queryHandle handle = "
					+ siQueryStatus.queryHandle);

			if (SIQueryStatus.OK == siQueryStatus.status) {
				verify24HourEventData(siQueryStatus);
			} else if (SIQueryStatus.PENDING == siQueryStatus.status) {
				TestLog.debug(testcaseName + ", setFilterAndGet24HourEventData"
						+ ", Waiting for callback");
				/**
				 * wait for 10 sec for asynchronous response
				 */
				stall(10000);
			}

		} catch (InvalidParameterException e) {
			TestLog.debug(testcaseName + ", setFilterAndGet24HourEventData"
					+ ", InvalidParameterException is occured !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (DataNotAvailableException e) {
			TestLog.debug(testcaseName + ", setFilterAndGet24HourEventData"
					+ ", DataNotAvailableException is occured !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		}

		TestLog.debug(testcaseName + ", setFilterAndGet24HourEventData end");
	}

	/**
	 * Test Case 2: Verify 24-hour event data
	 */
	private void verify24HourEventData(SIQueryStatus siQueryStatus) {

		TestLog.debug(testcaseName + ", verify24HourEventData start");

		Event eventCurr = null;
		Event eventNext = null;

		try {
			GridSIQueryResponse siQueryResponse = (GridSIQueryResponse) siManager
					.getSIQueryResponse(SIQueryFilter.QUERY_TYPE_GRID,
							siQueryStatus.queryHandle);
			GridSIData gridSiData = ((GridSIQueryResponse) siQueryResponse)
					.getGridData();
			Service[] service = gridSiData.getServiceArray();
			TestLog.debug(testcaseName + ", verify24HourEventData, size of servicelist length = "
					+ service.length);

			// Verify 24hr event data for DVB service
			if (service.length > 0 && service[0].getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) {
				TestLog.debug(testcaseName
						+ ", verify24HourEventData, verifying event data for DVB service");

				eventList = gridSiData.getServiceEventList(service[0]);
				dvbServiceEventListSize = eventList.size();

				try {
					TestLog.debug(testcaseName + ", verify24HourEventData, DVB service name = "
							+ service[0].getServiceName()
							+ ", event list size = " + eventList.size()
							+ ", dvbServiceEventListSize = "
							+ dvbServiceEventListSize);
				} catch (InvalidServiceException e) {
					TestLog.debug(testcaseName
							+ ", verify24HourEventData, InvalidServiceException while getting service name !!!!!"
							+ e.getMessageId());
					e.printStackTrace();
				}
				
				if (eventList.size() >= 2) {
					int configMaxEvents = (SIDataSuite.maxEventsToValidate > 0) ? SIDataSuite.maxEventsToValidate : eventList.size() - 1;
					int maxEventsToValidate = Math.min(configMaxEvents, eventList.size() - 1);
					for (int eventIndex = 0; eventIndex < maxEventsToValidate; eventIndex++) {
						eventCurr = (Event) eventList.elementAt(eventIndex);
						eventNext = (Event) eventList.elementAt(eventIndex + 1);

						if ((eventCurr.getEventStartTime() + eventCurr
								.getEventDuration() / 1000) == eventNext
								.getEventStartTime()) {
							TestLog.debug(testcaseName
									+ ", verify24HourEventData, match eventIndex = "
									+ eventIndex + ", dvbServiceEventCount = "
									+ dvbServiceEventCount);
							dvbServiceEventCount++;
						} else {
							TestLog.debug(testcaseName
									+ ", verify24HourEventData, fail eventIndex = "
									+ eventIndex);
						}
					}
					
					// Validate Test Case 2 results
					if ((dvbServiceEventListSize > 0)
							&& (maxEventsToValidate == dvbServiceEventCount)) {
						TestLog.debug(testcaseName
								+ ", verify24HourEventData, Test Case 2 validation PASSED");
						testCase2Result = true;
					} else {
						TestLog.debug(testcaseName
								+ ", verify24HourEventData, Test Case 2 validation FAILED");
						testCase2Result = false;
					}
				} else {
					TestLog.debug(testcaseName
							+ ", verify24HourEventData, for DVB service eventList.size() is zero !!!!!");
					testCase2Result = false;
				}
			} else {
				TestLog.debug(testcaseName
						+ ", verify24HourEventData, No DVB service found in result");
				testCase2Result = false;
			}

		} catch (SIQueryException e) {
			TestLog.debug(testcaseName
					+ ", verify24HourEventData, SIQueryException is occured !!!!! "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (DataNotAvailableException e) {
			TestLog.debug(testcaseName
					+ ", verify24HourEventData, DataNotAvailableException is occured !!!!! "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug(testcaseName
					+ ", verify24HourEventData, InvalidLocatorException is occured !!!!! "
					+ e.getMessageId());
			e.printStackTrace();
		}
		
		testCase2Complete = true;
		TestLog.debug(testcaseName + ", Test Case 2 complete, result = " + testCase2Result);
		
		// Move to Test Case 3
		testCaseCounter++;
		executeTestCase3_48HourValidation();
	}

	/**
	 * Test Case 3: Execute 48-hour event validation test
	 */
	private void executeTestCase3_48HourValidation() {
		TestLog.debug(testcaseName + ": Executing Test Case 3 - 48 Hour Event Validation");

		// Use the same DVB service found in Test Case 2
		if (dvbServiceFound == true) {
			TestLog.debug(testcaseName + ", executeTestCase3_48HourValidation"
					+ ", setting filter for DVB service to get 48hr event data");
			setFilterAndGet48HourEventData(dvbServiceIndex);
		} else {
			TestLog.debug(testcaseName + ", executeTestCase3_48HourValidation"
					+ ", No DVB service found - Test Case 3 and 4 FAILED");
			testCase3Result = false;
			testCase3Complete = true;
			testCase4Result = false;
			testCase4Complete = true;
		}
	}

	/**
	 * Set filter and get 48-hour event data
	 */
	private void setFilterAndGet48HourEventData(int index) {
		TestLog.debug(testcaseName + ", setFilterAndGet48HourEventData start, index = " + index);

		int currentTime = 0;
		int windowStartIndex = 0;
		int windowEndIndex = 0;

		currentTime = EPGTime.getUTCCurrentTime();
		TestLog.debug(testcaseName + ", setFilterAndGet48HourEventData"
				+ ", current Time in second = " + currentTime);

		try {
			// Create new filter for 48-hour test
			eventFilter = DVBEventFilter.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(currentTime);
			eventFilter.setEventFilterDuration(48 * 60 * 60 * 1000); // 48 hrs duration (2 days)
			siQueryFilter.setGridEventFilter(eventFilter);

			windowStartIndex = index;
			windowEndIndex = index + 1;
			siQueryFilter.setGridServiceList(epgServiceList, windowStartIndex, windowEndIndex);

			siQueryRequest = SIQueryRequest.getSIQueryRequest(siQueryFilter);

			TestLog.debug(testcaseName + ", setFilterAndGet48HourEventData"
					+ ", sendSIQuery triggered");
			SIQueryStatus siQueryStatus = siManager.sendSIQuery(siQueryRequest);

			TestLog.debug(testcaseName
					+ ", setFilterAndGet48HourEventData, siQueryStatus status = "
					+ siQueryStatus.status + ", queryHandle handle = "
					+ siQueryStatus.queryHandle);

			if (SIQueryStatus.OK == siQueryStatus.status) {
				verify48HourEventData(siQueryStatus);
			} else if (SIQueryStatus.PENDING == siQueryStatus.status) {
				TestLog.debug(testcaseName + ", setFilterAndGet48HourEventData"
						+ ", Waiting for callback");
				/**
				 * wait for 10 sec for asynchronous response
				 */
				stall(10000);
			}

		} catch (InvalidParameterException e) {
			TestLog.debug(testcaseName + ", setFilterAndGet48HourEventData"
					+ ", InvalidParameterException is occured !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (DataNotAvailableException e) {
			TestLog.debug(testcaseName + ", setFilterAndGet48HourEventData"
					+ ", DataNotAvailableException is occured !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		}

		TestLog.debug(testcaseName + ", setFilterAndGet48HourEventData end");
	}

	/**
	 * Test Case 3: Verify 48-hour event data
	 */
	private void verify48HourEventData(SIQueryStatus siQueryStatus) {

		TestLog.debug(testcaseName + ", verify48HourEventData start");

		Event eventCurr = null;
		Event eventNext = null;

		try {
			GridSIQueryResponse siQueryResponse = (GridSIQueryResponse) siManager
					.getSIQueryResponse(SIQueryFilter.QUERY_TYPE_GRID,
							siQueryStatus.queryHandle);
			GridSIData gridSiData = ((GridSIQueryResponse) siQueryResponse)
					.getGridData();
			Service[] service = gridSiData.getServiceArray();
			TestLog.debug(testcaseName + ", verify48HourEventData, size of servicelist length = "
					+ service.length);

			// Verify 48hr event data for DVB service
			if (service.length > 0 && service[0].getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) {
				TestLog.debug(testcaseName
						+ ", verify48HourEventData, verifying event data for DVB service");

				eventList = gridSiData.getServiceEventList(service[0]);
				dvbService48hrEventListSize = eventList.size();

				try {
					TestLog.debug(testcaseName + ", verify48HourEventData, DVB service name = "
							+ service[0].getServiceName()
							+ ", event list size = " + eventList.size()
							+ ", dvbService48hrEventListSize = "
							+ dvbService48hrEventListSize);
				} catch (InvalidServiceException e) {
					TestLog.debug(testcaseName
							+ ", verify48HourEventData, InvalidServiceException while getting service name !!!!!"
							+ e.getMessageId());
					e.printStackTrace();
				}
				
				if (eventList.size() >= 2) {
					int configMaxEvents = (SIDataSuite.maxEventsToValidate > 0) ? SIDataSuite.maxEventsToValidate : eventList.size() - 1;
					int maxEventsToValidate = Math.min(configMaxEvents, eventList.size() - 1);
					for (int eventIndex = 0; eventIndex < maxEventsToValidate; eventIndex++) {
						eventCurr = (Event) eventList.elementAt(eventIndex);
						eventNext = (Event) eventList.elementAt(eventIndex + 1);

						if ((eventCurr.getEventStartTime() + eventCurr
								.getEventDuration() / 1000) == eventNext
								.getEventStartTime()) {
							TestLog.debug(testcaseName
									+ ", verify48HourEventData, match eventIndex = "
									+ eventIndex + ", dvbService48hrEventCount = "
									+ dvbService48hrEventCount);
							dvbService48hrEventCount++;
						} else {
							TestLog.debug(testcaseName
									+ ", verify48HourEventData, fail eventIndex = "
									+ eventIndex);
						}
					}
					
					// Validate Test Case 3 results
					if ((dvbService48hrEventListSize > 0)
							&& (maxEventsToValidate == dvbService48hrEventCount)) {
						TestLog.debug(testcaseName
								+ ", verify48HourEventData, Test Case 3 validation PASSED");
						testCase3Result = true;
					} else {
						TestLog.debug(testcaseName
								+ ", verify48HourEventData, Test Case 3 validation FAILED");
						testCase3Result = false;
					}
				} else {
					TestLog.debug(testcaseName
							+ ", verify48HourEventData, for DVB service eventList.size() is zero !!!!!");
					testCase3Result = false;
				}
			} else {
				TestLog.debug(testcaseName
						+ ", verify48HourEventData, No DVB service found in result");
				testCase3Result = false;
			}

		} catch (SIQueryException e) {
			TestLog.debug(testcaseName
					+ ", verify48HourEventData, SIQueryException is occured !!!!! "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (DataNotAvailableException e) {
			TestLog.debug(testcaseName
					+ ", verify48HourEventData, DataNotAvailableException is occured !!!!! "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug(testcaseName
					+ ", verify48HourEventData, InvalidLocatorException is occured !!!!! "
					+ e.getMessageId());
			e.printStackTrace();
		}
		
		testCase3Complete = true;
		TestLog.debug(testcaseName + ", Test Case 3 complete, result = " + testCase3Result);
		
		// Move to Test Case 4 only if Test Case 3 passed
		if (testCase3Result == true) {
			testCaseCounter++;
			executeTestCase4_MeasurePFTimeForDVBService();
		} else {
			TestLog.debug(testcaseName + ", Test Case 3 failed, skipping Test Case 4");
			testCase4Result = false;
			testCase4Complete = true;
		}
	}

	/**
	 * Test Case 4: Execute PF time measurement test for DVB service
	 */
	private void executeTestCase4_MeasurePFTimeForDVBService() {
		TestLog.debug(testcaseName + ": Executing Test Case 4 - Measure PF Time for DVB Service");

		// Test Case 4 does its own DVB service discovery as per SIData_019 logic
		TestLog.debug(testcaseName + ", executeTestCase4_MeasurePFTimeForDVBService"
				+ ", setting filter and discovering DVB service to measure PF time");
		setFilterAndMeasurePFTime(); // DVB service discovery is done internally
	}

	/**
	 * Set filter and measure PF time for DVB service - following SIData_019 logic
	 */
	private void setFilterAndMeasurePFTime() {
		TestLog.debug(testcaseName + ", setFilterAndMeasurePFTime start");

		int currentTime = 0;
		byte windowStartIndex = 0;
		int  startChannel = SIDataSuite.dvbService;
		int endChannel = startChannel + 50;

		currentTime = EPGTime.getUTCCurrentTime();
		TestLog.debug(testcaseName + ", setFilterAndMeasurePFTime"
				+ ", current Time in second = " + currentTime);

		try {
			// Create fresh filters for PF time measurement test - similar to SIData_019
			eventFilter = DVBEventFilter.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(currentTime);
			//eventFilter.setEventFilterMaxEvent(2); // setting filter for 2 events (PF)
			eventFilter.setEventFilterDuration(24 * 60 * 60 * 1000); // 24 hrs duration
			siQueryFilter.setGridEventFilter(eventFilter);

			TestLog.debug(testcaseName + ", setFilterAndMeasurePFTime"
					+ ", service list factory is got");

			// Create new service filter for DVB service discovery
			serviceFilter = EPGServiceListFilter.getEPGServiceListFilter();
			serviceFilter.setServiceFilterStartChannelNumber(startChannel);
			serviceFilter.setServiceFilterEndChannelNumber(endChannel);
			compositeServiceFilter = CompositeServiceFilter.getCompositeServiceFilter();
			compositeServiceFilter.add(serviceFilter);

			// Get fresh service list for DVB service discovery
			EPGServiceList pfTestServiceList = serviceListFactory.getEPGServiceList(compositeServiceFilter);
			TestLog.debug(testcaseName + ", setFilterAndMeasurePFTime"
					+ ", EpgServiceList size = " + pfTestServiceList.size());

			// Find DVB service - replicate exact logic from SIData_019
			Service dvbService = null;
			for (int serviceIndex = 0; serviceIndex < pfTestServiceList.size(); serviceIndex++) {
				if (pfTestServiceList.get(serviceIndex) != null) {
					dvbService = (Service) pfTestServiceList.get(serviceIndex);
					if (dvbService.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) {
						break;
					} else {
						dvbService = null;
					}
				}
			}

			if (dvbService != null) {
				// Use the found DVB service for PF time measurement
				siQueryFilter.setGridServiceList(pfTestServiceList, windowStartIndex, 1);

				siQueryRequest = SIQueryRequest.getSIQueryRequest(siQueryFilter);

				// Start time measurement - exact logic from SIData_019
				pfStartTime = EPGTime.getOSTicks();
				TestLog.debug(testcaseName + " pfStartTime = " + pfStartTime);

				SIQueryStatus siQueryStatus = siManager.sendSIQuery(siQueryRequest);

				TestLog.debug(testcaseName + ", setFilterAndMeasurePFTime"
						+ ", sendSIQuery trigerred successful");

				TestLog.debug(testcaseName + "siQueryStatus status = "
						+ siQueryStatus.status + " queryHandle handle = "
						+ siQueryStatus.queryHandle);

				if (SIQueryStatus.OK == siQueryStatus.status) {
					validatePFTimeResult(siQueryStatus);
				} else if (SIQueryStatus.PENDING == siQueryStatus.status) {
					TestLog.debug(testcaseName + ", setFilterAndMeasurePFTime"
							+ ", Waiting for callback");
					/**
					 * wait for 20 sec for asynchronous response
					 */
					stall(20000);
				}

				// Cleanup the temporary service list
				if (pfTestServiceList != null) {
					pfTestServiceList.destroy();
				}
			} else {
				TestLog.debug(testcaseName + " DVB service not found");
				testCase4Result = false;
				testCase4Complete = true;
			}

		} catch (InvalidParameterException e) {
			TestLog.debug(testcaseName + ", setFilterAndMeasurePFTime"
					+ ", InvalidParameterException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
			testCase4Result = false;
			testCase4Complete = true;
		} catch (ObjectNotCreatedException e) {
			TestLog.debug(""
					+ testcaseName
					+ ", setFilterAndMeasurePFTime"
					+ ", ObjectNotCreatedException is occured !!!!! message Id = "
					+ e.getExceptionID());
			e.printStackTrace();
			testCase4Result = false;
			testCase4Complete = true;
		} catch (DataNotAvailableException e) {
			TestLog.debug(""
					+ testcaseName
					+ ", setFilterAndMeasurePFTime"
					+ ", DataNotAvailableException is occured !!!!! message Id = "
					+ e.getMessageId());
			e.printStackTrace();
			testCase4Result = false;
			testCase4Complete = true;
		}

		TestLog.debug(testcaseName
				+ ", setFilterAndMeasurePFTime exit");
	}

	/**
	 * Test Case 4: Validate PF time measurement result - following SIData_019 logic
	 */
	private void validatePFTimeResult(SIQueryStatus siQueryStatus) {

		int currTime = 0;
		Event event1 = null;
		Event event2 = null;
		TestLog.debug(testcaseName
				+ ", validatePFTimeResult called");

		try {
			GridSIQueryResponse siQueryResponse = (GridSIQueryResponse) siManager
					.getSIQueryResponse(SIQueryFilter.QUERY_TYPE_GRID,
							siQueryStatus.queryHandle);
			GridSIData gridSiData = ((GridSIQueryResponse) siQueryResponse)
					.getGridData();
			Service[] service = gridSiData.getServiceArray();
			TestLog.debug("size of servicelist  is  = " + service.length);
			
			// Verify DVB service was found - exact logic from SIData_019
			if(service[0].getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE){
				dvbServiceGot = true;
			}
			
			if (service.length == 1) {
				eventList = gridSiData.getServiceEventList(service[0]);
				
				// End time measurement - exact logic from SIData_019
				pfEndTime = EPGTime.getOSTicks();
				TestLog.debug(testcaseName + " pfEndTime = " + pfEndTime);
				timeTakenToRetrievePF = pfEndTime - pfStartTime;
				TestLog.debug(testcaseName + " timeTakenToRetrievePF = " + timeTakenToRetrievePF);

				try {
					TestLog.debug("size of eventlist at "
							+ service[0].getServiceName() + " is  = "
							+ eventList.size());
				} catch (InvalidServiceException e) {
					TestLog.debug(testcaseName + ", validatePFTimeResult"
							+ ", InvalidServiceException is occured !!!!!"
							+ e.getMessageId());
					e.printStackTrace();
				}
				
				// Check if eventList has sufficient events before validation
				if (eventList.size() >= 2) {
					// Validate events - exact logic from SIData_019
					event1 = (Event) eventList.elementAt(0);
					event2 = (Event) eventList.elementAt(1);
					currTime = EPGTime.getUTCCurrentTime();
					TestLog.debug(testcaseName + ", validatePFTimeResult"
							+ ", comparing two events");
					TestLog.debug(testcaseName + ", validatePFTimeResult"
							+ ", currTime = " + currTime + ", event1 start time = "
							+ event1.getEventStartTime() + " duartion = "
							+ event1.getEventDuration() + "event 2 start time = "
							+ event2.getEventStartTime());

					// Exact validation logic from SIData_019
					if (((event1.getEventStartTime() + event1.getEventDuration() / 1000) == event2
							.getEventStartTime())) {
						TestLog.debug(testcaseName + ", validatePFTimeResult"
								+ ", validation success !!!!!");
						testCase4Result = true;
					} else {
						TestLog.debug(testcaseName + ", validatePFTimeResult"
								+ ", validation failed !!!!!");
						testCase4Result = false;
					}
				} else {
					TestLog.debug(testcaseName + ", validatePFTimeResult"
							+ ", eventList has " + eventList.size() + " event(s) - marking test case as FAILED");
					testCase4Result = false;
				}
			}

			TestLog.debug(testcaseName + ", validatePFTimeResult result is  = "
					+ testCase4Result);
		} catch (SIQueryException e) {
			TestLog.debug(testcaseName + ", validatePFTimeResult"
					+ ", SIQueryException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
			testCase4Result = false;
		} catch (DataNotAvailableException e) {
			TestLog.debug(testcaseName + ", validatePFTimeResult"
					+ ", test cases failed because event is not found !!!!!");
			TestLog.debug(testcaseName + ", validatePFTimeResult"
					+ ", DataNotAvailableException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
			testCase4Result = false;
		} catch (InvalidLocatorException e) {
			TestLog.debug(testcaseName + ", validatePFTimeResult"
					+ ", InvalidLocatorException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
			testCase4Result = false;
		}
		
		// Mark test case as complete
		testCase4Complete = true;
		TestLog.debug(testcaseName + ", Test Case 4 complete, result = " + testCase4Result);
	}

	public void unInit() {
		TestLog.debug(testcaseName + ": unInit start");

		siManager.deRegisterSIQueryListener(this);
		TestLog.debug(testcaseName + " SIQuery Deregistered");

		TestLog.debug(testcaseName + " validation starts");
		TestLog.debug(testcaseName + " exceptionCaught = " + exceptionCaught);
		TestLog.debug(testcaseName + " testCase1Result = " + testCase1Result);
		TestLog.debug(testcaseName + " testCase1Complete = " + testCase1Complete);
		TestLog.debug(testcaseName + " testCase2Result = " + testCase2Result);
		TestLog.debug(testcaseName + " testCase2Complete = " + testCase2Complete);
		TestLog.debug(testcaseName + " testCase3Result = " + testCase3Result);
		TestLog.debug(testcaseName + " testCase3Complete = " + testCase3Complete);
		TestLog.debug(testcaseName + " testCase4Result = " + testCase4Result);
		TestLog.debug(testcaseName + " testCase4Complete = " + testCase4Complete);
		TestLog.debug(testcaseName + " serviceListSize = " + serviceListSize);
		TestLog.debug(testcaseName + " dvbServiceFound = " + dvbServiceFound);
		TestLog.debug(testcaseName + " dvbServiceEventListSize = " + dvbServiceEventListSize);
		TestLog.debug(testcaseName + " dvbServiceEventCount = " + dvbServiceEventCount);
		TestLog.debug(testcaseName + " dvbService48hrEventListSize = " + dvbService48hrEventListSize);
		TestLog.debug(testcaseName + " dvbService48hrEventCount = " + dvbService48hrEventCount);
		TestLog.debug(testcaseName + " timeTakenToRetrievePF = " + timeTakenToRetrievePF);
		TestLog.debug(testcaseName + " dvbServiceGot = " + dvbServiceGot);
		TestLog.debug(testcaseName + " uninit max_PF_RETRIVAL_TIME = " + SIDataSuite.max_PF_RETRIVAL_TIME);
		TestLog.debug(testcaseName + " validation ends");

		/*
		 * Combined test passes if:
		 * - No exceptions caught
		 * - All four test cases completed successfully
		 * - Test Case 1: PF validation passed
		 * - Test Case 2: 24-hour event validation passed
		 * - Test Case 3: 48-hour event validation passed
		 * - Test Case 4: PF time measurement passed (matches SIData_019 requirements)
		 */
		boolean testCase4TimingMet = (testCase4Result == true) && (dvbServiceGot == true) && 
									 (timeTakenToRetrievePF < SIDataSuite.max_PF_RETRIVAL_TIME);
		
		if ((exceptionCaught == false) && (testCase1Complete == true) && (testCase1Result == true)
				&& (testCase2Complete == true) && (testCase2Result == true)
				&& (testCase3Complete == true) && (testCase3Result == true)
				&& (testCase4Complete == true) && (testCase4TimingMet == true) && (serviceListSize > 0)
				&& (dvbServiceFound == true)) {
			TestLog.debug(testcaseName + ", unInit: PASS - All test cases passed with timing requirements met");
			setResult(PASS);
		} else {
			TestLog.debug(testcaseName + ", unInit: FAIL");
			if (!testCase4TimingMet) {
				TestLog.debug(testcaseName + ", Test Case 4 timing requirements not met");
			}
			setResult(FAIL);
		}

		// Cleanup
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
        System.gc();
	}
}


