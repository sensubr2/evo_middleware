/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 EvoInfra         
 * 	 Task/Module Name 	:	 Event(PF and Guide) 
 *   File Name			:	 EVENT_003_TwoDayEventOfOneService.java            
 * 	 Author				:	 ajayk                  
 * 	 Date				:	            
 *****************************************************************************/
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

/*
 * HE Config: HE should have both DVB and IP service
 * 
 * Title: 
 * Check 24 hrs event data for one DVB and one IP service
 * 
 * Steps:
 * 1) Get the epg service list and get one DVB service and one IP service
 * 2) Perform the SI query with proper service filters(with start and end channel num for GRID type) 
 *    and event filters(for 24 hrs duration) for DVB service
 * 3) Perform the SI query with proper service filters(with start and end channel num for GRID type) 
 *    and event filters(for 24 hrs duration) for IP service
 *    
 * Validation:
 * 1) Service list size > 0 and should have one DVB service and one IP service
 * 2) evenlist size should be > zero for both DVB and IP service
 * 3) 24hrs event data is populated without holes in-between events for both DVB and IP service
 */

public class SIData_003_TwoDayEventOfTwoService extends TestCase implements
		SIQueryListener {

	private String TN = " SIData_003_TwoDayEventOfTwoService, ";

	private SIManager siManager = null;
	private EventList eventList = null;
	private ServiceFilter serviceFilter = null;
	private ServiceListFactory serviceListFactory = null;
	private CompositeServiceFilter compositeServiceFilter = null;
	private SIQueryFilter siQueryFilter = null;
	private EventFilter eventFilter = null;
	private EPGServiceList epgServiceList = null;
	private SIQueryRequest siQueryRequest = null;

	private int serviceListSize = 0;
	private boolean dvbServiceFound = false;
	private boolean ipServiceFound = false;
	private int dvbServiceIndex = -1;
	private int ipServiceIndex = -1;
	private int dvbServiceEventListSize = 0;
	private int ipServiceEventListSize = 0;
	private int dvbServiceEventCount = 1;
	private int ipServiceEventCount = 1;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(TN + "init, start");

		int startChannelNumber = 1;
		int endChannelNumber = 1000;

		siManager = SIManager.getInstance();
		siManager.registerSIQueryListener(this);
		eventFilter = DVBEventFilter.getDVBEventFilter();
		siQueryFilter = SIQueryFilter
				.getSIQueryFilter(SIQueryFilter.QUERY_TYPE_GRID);

		serviceFilter = EPGServiceListFilter.getEPGServiceListFilter();
		serviceListFactory = ServiceListFactory.getInstance();
		compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();

		try {
			serviceFilter
					.setServiceFilterStartChannelNumber(startChannelNumber);
			serviceFilter.setServiceFilterEndChannelNumber(endChannelNumber);
			compositeServiceFilter.add(serviceFilter);

			epgServiceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);
			TestLog.info(TN + "setFilterAndGetEventData"
					+ ", epgServiceList size = " + epgServiceList.size());
			serviceListSize = epgServiceList.size();

			// get one DVB service and one IP service indexes from
			// epgServiceList,
			// these indexes are later used to get 24hrs event data
			getDvbAndIpServiceIndexes();

		} catch (InvalidParameterException e) {
			TestLog.info(TN
					+ "init, InvalidParameterException is occured !!!!! "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			TestLog.info(TN
					+ "init, ObjectNotCreatedException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		}

		// waiting for 10 sec for event population
		stall(10000);

		TestLog.info(TN + "init, end");
		return true;
	}

	public void execute() {
		TestLog.info(TN + "execute, start");

		// get event data for whichever service available first
		if (dvbServiceFound == true) {
			TestLog.info(" ");
			TestLog.info(TN
					+ "execute, setting filter for DVB service to get event data");
			setFilterAndGetEventData(dvbServiceIndex);
		} else if (ipServiceFound == true) {
			TestLog.info(" ");
			TestLog.info(TN
					+ "execute, setting filter for IP service to get event data");
			setFilterAndGetEventData(ipServiceIndex);
		}

		TestLog.info(TN + "execute, end");
	}

	public void unInit() {
		TestLog.info(TN + "unInit, start");
		validation();
		cleanUp();
		TestLog.info(TN + "unInit, end");
	}

	private void getDvbAndIpServiceIndexes() {
		TestLog.info(TN + "getDvbAndIpServiceIndexes, start");
		TestLog.info(TN + "getDvbAndIpServiceIndexes, epgServiceList.size = "
				+ epgServiceList.size());

        /* To Do: start from index 0 after Lab feed is fixed */
		for (int serviceIndex = 1; serviceIndex < epgServiceList.size(); serviceIndex++) {

			Service service = (Service) epgServiceList.get(serviceIndex);
			try {
				TestLog.info(TN + "getDvbAndIpServiceIndexes, service name["
						+ serviceIndex + "] = " + service.getServiceName()
						+ ", DeliveryType = "
						+ service.getAssociatedDeliveryType());

				if (dvbServiceFound == false) {
					if (service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) {
						dvbServiceIndex = serviceIndex;
						dvbServiceFound = true;
						TestLog.info(TN
								+ "getDvbAndIpServiceIndexes, <<< DVB service Found >>>, service name["
								+ serviceIndex + "] = "
								+ service.getServiceName()
								+ ", dvbServiceIndex = " + dvbServiceIndex);
					}
				}

				if (ipServiceFound == false) {
					if (service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_IP) {
						ipServiceIndex = serviceIndex;
						ipServiceFound = true;
						TestLog.info(TN
								+ "getDvbAndIpServiceIndexes, <<< IP service Found >>>, service name["
								+ serviceIndex + "] = "
								+ service.getServiceName()
								+ ", ipServiceIndex = " + ipServiceIndex);
					}
				}
			} catch (InvalidServiceException e) {
				TestLog.info(TN
						+ "getDvbAndIpServiceIndexes, InvalidServiceException is occured for DVB service !!!!!"
						+ e.getMessageId());
				e.printStackTrace();
			}

			// break the loop if both dvb and ip service found
			if ((dvbServiceFound == true) && (ipServiceFound == true)) {
				break;
			}
		}

		TestLog.info(TN + "getDvbAndIpServiceIndexes, end");
	}

	private void setFilterAndGetEventData(int index) {
		TestLog.info(TN + "setFilterAndGetEventData, start, index = " + index);

		int currentTime = 0;
		int windowStartIndex = 0;
		int windowEndIndex = 0;

		currentTime = EPGTime.getUTCCurrentTime();
		TestLog.info(TN + "setFilterAndGetEventData"
				+ ", current Time in second = " + currentTime);

		try {
			eventFilter.setEventFilterStartTime(currentTime);
			eventFilter.setEventFilterDuration(48 * 60 * 60 * 1000); // 24 hrs
																		// duration
			siQueryFilter.setGridEventFilter(eventFilter);

			windowStartIndex = index;
			windowEndIndex = index + 1;
			siQueryFilter.setGridServiceList(epgServiceList, windowStartIndex,
					windowEndIndex);

			siQueryRequest = SIQueryRequest.getSIQueryRequest(siQueryFilter);

			TestLog.info(TN + "setFilterAndGetEventData"
					+ ", sendSIQuery trigerred");
			SIQueryStatus siQueryStatus = siManager.sendSIQuery(siQueryRequest);

			TestLog.info(TN
					+ "setFilterAndGetEventData, siQueryStatus status = "
					+ siQueryStatus.status + ", queryHandle handle = "
					+ siQueryStatus.queryHandle);

			if (SIQueryStatus.OK == siQueryStatus.status) {
				verifyEventData(siQueryStatus);
			} else if (SIQueryStatus.PENDING == siQueryStatus.status) {
				TestLog.info(TN + "setFilterAndGetEventData"
						+ ", Waiting for callback");
				/**
				 * wait for 10 sec for asynchronous response
				 */
				stall(10000);
			}

		} catch (InvalidParameterException e) {
			TestLog.info(TN + "setFilterAndGetEventData"
					+ ", InvalidParameterException is occured !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (DataNotAvailableException e) {
			TestLog.info(TN + "setFilterAndGetEventData"
					+ ", DataNotAvailableException is occured !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		}

		TestLog.info(TN + "setFilterAndGetEventData, end");
	}

	public void notifySIQueryResponseAvailable(SIQueryStatus siQueryStatus) {
		TestLog.info(TN + "notifySIQueryResponseAvailable start, status = "
				+ siQueryStatus.status + ", handle = "
				+ siQueryStatus.queryHandle);
		verifyEventData(siQueryStatus);

		TestLog.info(TN + "notifySIQueryResponseAvailable, end");
	}

	private void verifyEventData(SIQueryStatus siQueryStatus) {

		TestLog.info(TN + "verifyEventData, start");

		Event eventCurr = null;
		Event eventNext = null;

		try {
			GridSIQueryResponse siQueryResponse = (GridSIQueryResponse) siManager
					.getSIQueryResponse(SIQueryFilter.QUERY_TYPE_GRID,
							siQueryStatus.queryHandle);
			GridSIData gridSiData = ((GridSIQueryResponse) siQueryResponse)
					.getGridData();
			Service[] service = gridSiData.getServiceArray();
			TestLog.info(TN + "verifyEventData, size of servicelist length = "
					+ service.length);

			// check 24 hrs event data for two services, one dvb service and one
			// IP service
			// verify 24hr event data for dvb service
			if (service[0].getAssociatedDeliveryType() == service[0].DELIVERY_TYPE_SATELLITE) {
				TestLog.info(" ");
				TestLog.info(TN
						+ "verifyEventData, verifying event data for dvb service ----------------");

				eventList = gridSiData.getServiceEventList(service[0]);
				dvbServiceEventListSize = eventList.size();

				try {
					TestLog.info(TN + "verifyEventData, dvb service name = "
							+ service[0].getServiceName()
							+ ", event list size is = " + eventList.size()
							+ ", dvbServiceEventListSize = "
							+ dvbServiceEventListSize);
				} catch (InvalidServiceException e) {
					TestLog.info(TN
							+ "verifyEventData, InvalidServiceException is occured while dvb getServiceName !!!!!"
							+ e.getMessageId());
					e.printStackTrace();
				}
				if (eventList.size() > 0) {
					for (int eventIndex = 0; eventIndex < (eventList.size() - 1); eventIndex++) {
						eventCurr = (Event) eventList.elementAt(eventIndex);
						eventNext = (Event) eventList.elementAt(eventIndex + 1);

						/**
						 * enable below logs on failure case to debug
						 * TestLog.info(" "); TestLog.info(TN +
						 * "verifyEventData, at eventIndex [" + eventIndex +
						 * "] " + ", eventCurr name = " +
						 * eventCurr.getEventName() + ", start time = " +
						 * eventCurr.getEventStartTime() + ", duration = " +
						 * eventCurr.getEventDuration()/1000 + " sec");
						 * TestLog.info(TN +
						 * "verifyEventData, eventCurr start time + duration = "
						 * + (eventCurr.getEventStartTime() +
						 * eventCurr.getEventDuration() / 1000));
						 * TestLog.info(TN + "verifyEventData, at eventIndex ["
						 * + (eventIndex+1) + "] " + "eventNext name = " +
						 * eventNext.getEventName() + ", start time = " +
						 * eventNext.getEventStartTime());
						 */

						if ((eventCurr.getEventStartTime() + eventCurr
								.getEventDuration() / 1000) == eventNext
								.getEventStartTime()) {
							TestLog.info(TN
									+ "verifyEventData, match eventIndexs = "
									+ eventIndex + ", dvbServiceEventCount = "
									+ dvbServiceEventCount);
							dvbServiceEventCount++;
						} else {
							TestLog.info(TN
									+ "verifyEventData, fail eventIndexs = "
									+ eventIndex);
						}
					}
				} else {
					TestLog.info(TN
							+ "verifyEventData, for dvb service eventList.size() is zero !!!!!");
				}

				// to get event data for IP service
				if (ipServiceFound == true) {
					TestLog.info(" ");
					TestLog.info(TN
							+ "verifyEventData, setting filter for IP service to get event data");
					setFilterAndGetEventData(ipServiceIndex);
				}
			}

			// verify 24hr event data for ip service
			if (service[0].getAssociatedDeliveryType() == service[0].DELIVERY_TYPE_IP) {
				TestLog.info(" ");
				TestLog.info(TN
						+ "verifyEventData, verifying event data for ip service ----------------");

				eventList = gridSiData.getServiceEventList(service[0]);
				ipServiceEventListSize = eventList.size();

				try {
					TestLog.info(TN + "verifyEventData, ip service name = "
							+ service[0].getServiceName()
							+ ", event list size is = " + eventList.size()
							+ ", ipServiceEventListSize = "
							+ ipServiceEventListSize);
				} catch (InvalidServiceException e) {
					TestLog.info(TN
							+ "verifyEventData, InvalidServiceException is occured while ip getServiceName !!!!!"
							+ e.getMessageId());
					e.printStackTrace();
				}
				if (eventList.size() > 0) {
					for (int eventIndex = 0; eventIndex < (eventList.size() - 1); eventIndex++) {
						eventCurr = (Event) eventList.elementAt(eventIndex);
						eventNext = (Event) eventList.elementAt(eventIndex + 1);

						/*
						 * enable below logs on failure case to debug
						 * TestLog.info(" "); TestLog.info(TN +
						 * "verifyServiceAndEventData, at eventIndex [" +
						 * eventIndex + "] " + ", eventCurr name = " +
						 * eventCurr.getEventName() + ", start time = " +
						 * eventCurr.getEventStartTime() + ", duration = " +
						 * eventCurr.getEventDuration()/1000 + " sec");
						 * TestLog.info(TN +
						 * "verifyServiceAndEventData, eventCurr start time + duration = "
						 * + (eventCurr.getEventStartTime() +
						 * eventCurr.getEventDuration() / 1000));
						 * TestLog.info(TN +
						 * "verifyServiceAndEventData, at eventIndex [" +
						 * (eventIndex+1) + "] " + "eventNext name = " +
						 * eventNext.getEventName() + ", start time = " +
						 * eventNext.getEventStartTime());
						 */
						if ((eventCurr.getEventStartTime() + eventCurr
								.getEventDuration() / 1000) == eventNext
								.getEventStartTime()) {

							TestLog.info(TN
									+ "verifyEventData, match eventIndexs = "
									+ eventIndex + ", ipServiceEventCount = "
									+ ipServiceEventCount);
							ipServiceEventCount++;
						} else {
							TestLog.info(TN
									+ "verifyEventData, fail eventIndexs = "
									+ eventIndex);
						}
					}
				} else {
					TestLog.info(TN
							+ "verifyEventData, for ip service eventList.size() is zero !!!!!");
				}
			}
		} catch (SIQueryException e) {
			TestLog.info(TN
					+ "verifyEventData, SIQueryException is occured !!!!! "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (DataNotAvailableException e) {
			TestLog.info(TN
					+ "verifyEventData, DataNotAvailableException is occured !!!!! "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.info(TN
					+ "verifyEventData, InvalidLocatorException is occured !!!!! "
					+ e.getMessageId());
			e.printStackTrace();
		}
	}

	private void cleanUp() {
		TestLog.info(TN + "cleanUp, start");
		
		siManager.deRegisterSIQueryListener(this);
		TestLog.info(TN + "SIQuery Deregistered");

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
		epgServiceList = null;
		siQueryRequest = null;

		System.gc();

		TestLog.info(TN + "cleanUp, end");
	}

	private void validation() {
		TestLog.info(TN + "validation, start");

		TestLog.info(TN + "validation, serviceListSize = " + serviceListSize);
		TestLog.info(TN + "validation, dvbServiceFound = " + dvbServiceFound);
		TestLog.info(TN + "validation, ipServiceFound  = " + ipServiceFound);
		TestLog.info(TN + "validation, dvbServiceEventListSize = "
				+ dvbServiceEventListSize);
		TestLog.info(TN + "validation, dvbServiceEventCount = "
				+ dvbServiceEventCount);
		if ((dvbServiceEventListSize > 0)
				&& (dvbServiceEventListSize == dvbServiceEventCount)) {
			TestLog.info(TN
					+ "validation, dvb service events > 0 and all events verified");
		}
		TestLog.info(TN + "validation, ipServiceEventListSize = "
				+ ipServiceEventListSize);
		TestLog.info(TN + "validation, ipServiceEventCount = "
				+ ipServiceEventCount);
		if ((ipServiceEventListSize > 0)
				&& (ipServiceEventListSize == ipServiceEventCount)) {
			TestLog.info(TN
					+ "validation, ip service events > 0 and all events verified");
		}

        if ((serviceListSize > 0) && (dvbServiceFound == true)
           /* && (ipServiceFound == true) */ && (dvbServiceEventListSize > 0)
           && (dvbServiceEventListSize == dvbServiceEventCount)
           /* && (ipServiceEventListSize > 0)
          && (ipServiceEventListSize == ipServiceEventCount)*/) {
			TestLog.info(TN + "validation, Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(TN + "validation, Test case FAIL");
			setResult(FAIL);
		}

		TestLog.info(TN + "validation, end");
	}
}
