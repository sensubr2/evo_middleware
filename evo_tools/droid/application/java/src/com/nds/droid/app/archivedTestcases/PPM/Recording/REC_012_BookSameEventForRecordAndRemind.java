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
 * 	 Project Name   	:	 PPM         
 * 	 Task/Module Name 	:	 Personal  Planner Management
 * 	 File Name			:	 REC_012_BookSameEventForRecordAndRemind.java            
 * 	 Author				:	 silambarsanm                  
 * 	 Date				:	 June 3,2013           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM.Recording;

import java.util.Hashtable;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerParam.BookingCancellationType;
import com.nds.epg.ppm.PlannerParam.BookingStrategy;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerReminderEvent;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerResponseExtraData;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book a future event for both record and remind. The response will be update
 * to latest booked type.
 * 
 */
public class REC_012_BookSameEventForRecordAndRemind extends TestCase implements
		PlannerRequestListener, PlannerEventListener {
	private String mainClassName = "REC_012_BookSameEventForRecordAndRemind ";
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private Hashtable reqTable;
	private PlannerRequestInfo plannerRequestInfo;
	private EventLocator dvbEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private boolean bookingSucess;
	private int targetType;
	private boolean eventDeletedSucess;
	private boolean bookingForRecordIntiated;
	private EventLocator XTVEventLocator;
	private Event event;

	/**
	 * <li>Get service list</li> <li>tune to required service from service list</li>
	 * <li>wait for notification</li>
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init() entry");
		boolean status = false;
		RecordHelper recordHelper = null;
		recordHelper = new RecordHelper();
		try {
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Record Invalid Parameter exception"
					+ e1.getMessage());
		} catch (BookingException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Record Booking exception"
					+ e1.getMessage());
		}
		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		TestLog.info(mainClassName + " init() serList size " + serList.size());
		try {
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_101);
			service = (Service) serList.elementAt(indexOfService);
			TestLog.info(mainClassName + " init()  Service name = "
					+ service.getServiceName());
			boolean isSeriesEvent = false;
			boolean isFutureEvent = true;

			pPMHelper1 = PPMHelper1.getInstance(this);

			event = pPMHelper1.getEvent(service, isFutureEvent, isSeriesEvent);
			event.getEventName();
			dvbEventLocator = event.getEventLocator();

			TestLog.info(mainClassName + " init()  : targetType " + targetType);

			reqTable = new Hashtable();
			if (dvbEventLocator != null) {
				TestLog.info(mainClassName + " dvbEventLocator is not null ");
				// set the Locator
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						dvbEventLocator);
				// set the Event
				reqTable.put(new Integer(
						PlannerRequestParamType.DVB_EVENT_INFORMATION),
						(DVBEvent) event);
				// set the target type
				reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
						new Integer((PlannerParam.TargetType.LOCAL_PVR)));

				// set the booking strategy
				reqTable.put(new Integer(
						PlannerRequestParamType.BOOKING_STRATEGY), new Integer(
						BookingStrategy.SCHEDULE));
				// set the booking type
				reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
						new Integer(BookingType.REMIND));
				reqTable.put(new Integer(
						PlannerRequestParamType.AUTO_TUNE_OPTION), new Boolean(
						false));

				// get planner request info from helper class
				plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
						PlannerRequestType.BOOK, reqTable);

				// get planner request from helper class
				plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
						plannerRequestInfo);
				plannerRequest.send();
				TestLog.info(mainClassName
						+ " Planner request for booking an eent sent");
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);

			} else {
				TestLog.info(mainClassName + " init() : event locator is null ");
			}

			status = true;
		} catch (Exception e) {
			PPMHelper1.PrintException(e, mainClassName);
		}
		return status;
	}

	/**
	 * <li>if tune is success get current locator</li> <li>check user
	 * subscription status</li> <li>create Planner Request info object with
	 * target Network PVR and request type BOOK</li> <li>create Planner Request
	 * object</li> <li>send a query</li>
	 * */

	public void execute() {
		TestLog.info(mainClassName + " execute() entry : iS bookingSucess ?? "
				+ bookingSucess);
		if (bookingSucess) {
			try {

				reqTable.clear();
				// set the Locator

				if (XTVEventLocator != null) {

					reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
							XTVEventLocator);
					// set the target type
					reqTable.put(new Integer(
							PlannerRequestParamType.TARGET_TYPE), new Integer(
							PlannerParam.TargetType.LOCAL_PVR));
					// set the booking type
					reqTable.put(new Integer(
							PlannerRequestParamType.CANCELLATION_TYPE),
							new Integer(BookingCancellationType.DELETE_ITEM));

					plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
							PlannerRequestType.CANCEL_BOOKING, reqTable);
					plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
							plannerRequestInfo);
					TestLog.info(mainClassName
							+ " execute sending delete request:");
					plannerRequest.send();
					TestLog.info(mainClassName
							+ " execute delete  request sent:");
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
				} else {
					TestLog.info(mainClassName
							+ "Cannot send delete request since XTV locator is NULL");
				}
			} catch (Exception e) {
				TestLog.info(mainClassName
						+ " execute(): Exception raised while Deting an Item:");
				PPMHelper1.PrintException(e, mainClassName);
			}

		} else {
			TestLog.info(mainClassName
					+ "onPlannerResponse Booking is fail : Test cases fail");
		}
		TestLog.info(mainClassName + " execute() exit:");

	}

	/**
	 * <li>destroy all instance which is used in test case</li> <li>set the
	 * result</li> <li>initialize all object which is used in test cases to NULL
	 * </li> <li>create Planner Request object</li>
	 * 
	 * */

	public void unInit() {
		TestLog.info(mainClassName + " unInit() Entry");
		TestLog.info(mainClassName + " unInit() bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " unInit() eventDeletedSucess "
				+ eventDeletedSucess);
		boolean status = pPMHelper1.destroyInstances(this);

		TestLog.info(mainClassName + " unInit() status " + status);
		if (eventDeletedSucess) {
			TestLog.info(mainClassName + " unInit() Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " unInit() Test case FAIL");
			setResult(FAIL);
		}

		plannerRequestInfo = null;
		reqTable = null;
		serList = null;
		service = null;
		pPMHelper1 = null;
		System.gc();
		TestLog.info(mainClassName + " unInit() Exit");
	}

	/**
	 * Call-back method that notifies application with the planner request
	 * status.
	 * 
	 * @param responseEvent
	 *            response event object i.e. {@link PlannerResponseEvent}
	 * 
	 *            On receiving the call-back, application need to get the status
	 *            object via {@link PlannerResponseEvent#getRequestStatus()}. <br>
	 *            If the request status returned by
	 *            {@link PlannerResponseEvent#getRequestStatus()} method is
	 *            {@link PlannerRequestStatus#SUCCESS}, it indicate the request
	 *            sent previously for the planner operation is completed and the
	 *            expected out data is available. <br>
	 * @see PlannerResponseEvent
	 */
	public void onPlannerResponse(PlannerResponseEvent event) {

		TestLog.info(mainClassName
				+ " onPlannerResponse() planner response Event "
				+ event.getRequestStatus());
		TestLog.info(mainClassName + " notifyPlannerResponse() Event locator: "
				+ event.getExtraData().getValue(PlannerResponseExtraData.DESTINATION_LOCATOR));

		TestLog.info(mainClassName
				+ " onPlannerResponse() planner response Type "
				+ event.getPlannerRequest().getRequestInfo().getRequestType());
		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "onPlannerResponse() Booking is sucess :  ");
			bookingSucess = true;
			try {

				if (!bookingForRecordIntiated) {
					boolean isDestroyed = pPMHelper1
							.destroyPlannerRequest(event.getPlannerRequest());
					TestLog.info(mainClassName
							+ "onPlannerResponse() is planner request destroyed "
							+ isDestroyed);

					reqTable.clear();
					// set the Locator
					reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
							dvbEventLocator);
					reqTable.put(new Integer(
							PlannerRequestParamType.DVB_EVENT_INFORMATION),
							(DVBEvent) this.event);
					// set the target type
					reqTable.put(new Integer(
							PlannerRequestParamType.TARGET_TYPE), new Integer(
							(PlannerParam.TargetType.LOCAL_PVR)));

					// set the booking strategy
					reqTable.put(new Integer(
							PlannerRequestParamType.BOOKING_STRATEGY),
							new Integer(BookingStrategy.SCHEDULE));
					// set the booking type
					reqTable.put(new Integer(
							PlannerRequestParamType.BOOKING_TYPE), new Integer(
							BookingType.RECORD));

					plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
							PlannerRequestType.BOOK, reqTable);
					plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
							plannerRequestInfo);
					plannerRequest.send();
					TestLog.info(mainClassName
							+ " onPlannerResponse(): book for receord  request sent:");
					bookingForRecordIntiated = true;
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
				} else {
					TestLog.info(mainClassName
							+ " onPlannerResponse(): book for receord  request is sucess");
					boolean isDestroyed = pPMHelper1
							.destroyPlannerRequest(event.getPlannerRequest());
					TestLog.info(mainClassName
							+ "onPlannerResponse() is planner request destroyed "
							+ isDestroyed);
					stall(PPMContantFields.CLEAR_WAITING_TIME);
				}

			} catch (Exception e) {
				TestLog.info(mainClassName + " onPlannerResponse(): exception");
				PPMHelper1.PrintException(e, mainClassName);
			}

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			boolean isDestroyed = pPMHelper1.destroyPlannerRequest(event
					.getPlannerRequest());
			TestLog.info(mainClassName
					+ "onPlannerResponse() is planner request destroyed "
					+ isDestroyed);

			TestLog.info(mainClassName
					+ "onPlannerResponse() deleteing an event is sucess ");
			eventDeletedSucess = true;
		} else {
			TestLog.info(mainClassName + "onPlannerResponse Booking is fail :");
		}
	}

	public void onPlannerEvent(PlannerEvent plannerEvent) {

		TestLog.info(mainClassName + "onPlannerEvent() Entry");
		TestLog.info(mainClassName + "[onPlannerEvent] Event Locator "
				+ plannerEvent.getLocator());

		try {
			if (dvbEventLocator.compareLocator(((XTVEventLocator) plannerEvent
					.getLocator()).getEventLocator())) {
				TestLog.info(mainClassName
						+ "[onPlannerEvent] Same event locator");

			} else {

				TestLog.info(mainClassName
						+ "[onPlannerEvent] NOT Same event locator");
				return;
			}
		} catch (InvalidLocatorException e1) {
			TestLog.info(mainClassName
					+ "[onPlannerEvent] InvalidLocatorException"
					+ e1.getMessage());
			return;
		}

		PlannerUpdateEvent plannerUpdateEvent = (PlannerUpdateEvent) plannerEvent;

		TestLog.info(mainClassName + " onPlannerEvent() getBookingType()"
				+ plannerUpdateEvent.getBookingType());

		TestLog.info(mainClassName + " onPlannerEvent() getEventType "
				+ plannerUpdateEvent.getEventType());

		TestLog.info(mainClassName + " onPlannerEvent() getLocator "
				+ plannerUpdateEvent.getLocator());

		XTVEventLocator = (EventLocator) plannerUpdateEvent.getLocator();

	}

}
