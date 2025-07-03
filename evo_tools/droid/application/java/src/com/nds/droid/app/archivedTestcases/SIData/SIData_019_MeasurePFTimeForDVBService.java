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
 *  File Name           :  SIData_019_MeasurePFTimeForDVBService.java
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
public class SIData_019_MeasurePFTimeForDVBService extends TestCase implements
		SIQueryListener {

	private String testcaseName = " SIData_019_MeasurePFTimeForDVBService ";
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

	long pfStartTime = 0;
	long pfEndTime = 0;
	long timeTakenToRetrievePF = 0;
	private boolean dvbServiceGot;

	/**
	 * Initialize referance and tune to service
	 */
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug(testcaseName + ": init start");
		siManager = SIManager.getInstance();
		siManager.registerSIQueryListener(this);
		eventFilter = DVBEventFilter.getDVBEventFilter();

		serviceFilter = EPGServiceListFilter.getEPGServiceListFilter();
		serviceListFactory = ServiceListFactory.getInstance();
		compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		siQueryFilter = SIQueryFilter
				.getSIQueryFilter(SIQueryFilter.QUERY_TYPE_GRID);
		return true;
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

		TestLog.debug(testcaseName + ", setFilterAndGetPFData start ");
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
			Service dvbService = null;
			for (int index = 0; index < epgServiceList.size(); index++) {
				if (epgServiceList.get(index) != null) {
					dvbService = (Service) epgServiceList.get(index);
					if (dvbService.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) {
						break;
					} else {
						dvbService = null;
					}
				}
			}

			if (dvbService != null) {
				siQueryFilter.setGridServiceList(epgServiceList,
						windowStartIndex, 1);

				siQueryRequest = SIQueryRequest
						.getSIQueryRequest(siQueryFilter);

				pfStartTime = EPGTime.getOSTicks();
				TestLog.debug(testcaseName + " pfStartTime = " + pfStartTime);

				SIQueryStatus siQueryStatus = siManager
						.sendSIQuery(siQueryRequest);

				TestLog.debug(testcaseName + ", setFilterAndGetPFData"
						+ ", sendSIQuery trigerred successful");

				TestLog.debug(testcaseName + "siQueryStatus status = "
						+ siQueryStatus.status + " queryHandle handle = "
						+ siQueryStatus.queryHandle);

				if (SIQueryStatus.OK == siQueryStatus.status) {
					validateResult(siQueryStatus);
				} else if (SIQueryStatus.PENDING == siQueryStatus.status) {
					TestLog.debug(testcaseName + ", setFilterAndGetPFData"
							+ ", Waiting for callback");
					/**
					 * wait for 20 sec for asynchronous response
					 */
					stall(20000);
				}
			} else {
				TestLog.debug(testcaseName + " DVB service not found");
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
			if(service[0].getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE){
				dvbServiceGot = true;
			}
			if (service.length == 1) {
				eventList = gridSiData.getServiceEventList(service[0]);
				//service[0].getAssociatedDeliveryType() == 
				pfEndTime = EPGTime.getOSTicks();

				TestLog.debug(testcaseName + " pfEndTime = " + pfEndTime);
				timeTakenToRetrievePF = pfEndTime - pfStartTime;
				TestLog.debug(testcaseName + " timeTakenToRetrievePF = " + timeTakenToRetrievePF);

				try {
					TestLog.debug("size of eventlist at "
							+ service[0].getServiceName() + " is  = "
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
				if (((event1.getEventStartTime() + event1.getEventDuration() / 1000) == event2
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

	public void notifySIQueryResponseAvailable(SIQueryStatus siQueryStatus) {
		TestLog.debug(testcaseName
				+ ", notifySIQueryResponseAvailable status = "
				+ siQueryStatus.status + ", handle = "
				+ siQueryStatus.queryHandle);
		validateResult(siQueryStatus);
	}

	public void unInit() {
		TestLog.debug(testcaseName + ": unInit start exceptionCaught = "
				+ exceptionCaught + " testResult = " + testResult
				+ " timeTakenToRetrievePF = " + timeTakenToRetrievePF+ " dvbServiceGot "+dvbServiceGot);

		siManager.deRegisterSIQueryListener(this);
		TestLog.debug(testcaseName + "SIQuery Deregistered");
		/*
		 * If exceptionCaught = false and testResult = true time taken should be
		 * less than 100 millisecond Pass the test case else fail the test case
		 */
		TestLog.debug(testcaseName + " uninit max_PF_RETRIVAL_TIME = "
				+ SIDataSuite.max_PF_RETRIVAL_TIME);
		if ((testResult == true) && (exceptionCaught == false)
				&& (timeTakenToRetrievePF < SIDataSuite.max_PF_RETRIVAL_TIME)&&(dvbServiceGot == true)) {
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
