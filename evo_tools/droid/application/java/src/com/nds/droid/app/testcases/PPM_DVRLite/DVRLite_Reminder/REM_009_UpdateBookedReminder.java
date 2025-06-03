/*****************************************************************************
 *  Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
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
 * 	 File Name			:	 REM_009_UpdateBookedReminder.java            
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 Sep 10, 2012           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_Reminder;

import java.util.Hashtable;

import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerParam.BookingCancellationType;
import com.nds.epg.ppm.PlannerParam.BookingStrategy;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;

/**
 * Book an event for reminder and update to it auto tune. Should get update
 * response notification from the planner
 * 
 */
public class REM_009_UpdateBookedReminder extends TestCase implements
		PlannerRequestListener, PlannerEventListener {
	private String mainClassName = "REM_009_UpdateBookedReminder ";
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
	private GlobalSearchProvider globalSearchProvider;
	private boolean updateRequestDone;
	private EventLocator XTVEventLocator;
	private boolean isAlreadyBooked;

	/**
	 * <li>Get service list</li> <li>get required service</li> <li>get an future
	 * event locator</li>
	 * 
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init() entry");
		boolean status = false;
		try {
			ReminderOperartion.deleteAllReminders();
		} catch (InvalidParameterException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Reminder Invalid Parameter exception"
					+ e1.getMessage());
		} catch (BookingException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Reminder Booking exception"
					+ e1.getMessage());
		}
		Event event = null;
		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		try {
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_102);
			service = (Service) serList.elementAt(indexOfService);
			TestLog.info(mainClassName + " init()  Service name = "
					+ service.getServiceName());
			boolean isFutureEvent = true;
			boolean isSeriesEvent = false;

			pPMHelper1 = PPMHelper1.getInstance(this);
			event = pPMHelper1.getEvent(service, isFutureEvent, isSeriesEvent);
			event.getEventName();
			dvbEventLocator = event.getEventLocator();
			TestLog.info(mainClassName + " init() dvbEventLocator "
					+ dvbEventLocator);
			status = true;
		} catch (Exception e) {
			TestLog.info(mainClassName + " init() Exception");
			PPMHelper1.PrintException(e, mainClassName);
		}

		// targetType = ParameterExtractor.getIntParamValue(tcp, "targetType");
		TestLog.info(mainClassName + " execute()  : targetType " + targetType);

		reqTable = new Hashtable();
		if (dvbEventLocator != null)
			// set the Locator
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					dvbEventLocator);

		// set the Locator
		reqTable.put(
				new Integer(PlannerRequestParamType.DVB_EVENT_INFORMATION),
				event);

		// set the target type
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		// set the booking strategy
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));

		// set the booking strategy
		reqTable.put(new Integer(PlannerRequestParamType.AUTO_TUNE_OPTION),
				new Boolean(false));

		// set the booking type
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.REMIND));

		// get planner request info from helper class
		plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable);
		// get planner request from helper class
		plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
				plannerRequestInfo);
		try {
			plannerRequest.send();
			stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
		} catch (PlannerException e) {
			TestLog.info(mainClassName
					+ " execute() PlannerException while sending request  "
					+ e.getMessageId());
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
		TestLog.info(mainClassName + " execute() entry ");

		if (isAlreadyBooked) {
			try {

				reqTable.clear();
				reqTable = new Hashtable();
				if (XTVEventLocator != null) {
					// set the Locator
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

					// get planner request info from helper class
					plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
							PlannerRequestType.CANCEL_BOOKING, reqTable);

					// get planner request from helper class
					plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
							plannerRequestInfo);
					plannerRequest.send();
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);

				} else {
					TestLog.info(mainClassName
							+ "execute() : event locator is null ");
				}

			} catch (Exception e) {
				TestLog.info(mainClassName + "execute() : Exception ");
				PPMHelper1.PrintException(e, mainClassName + " :"
						+ mainClassName);

			}
		}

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
		TestLog.info(mainClassName + " unInit() updateRequestDone "
				+ updateRequestDone);
		TestLog.info(mainClassName + " unInit() eventDeletedSucess "
				+ eventDeletedSucess);
		boolean status = pPMHelper1.destroyInstances(this);
		TestLog.info(mainClassName + " unInit() status " + status);
		if (isAlreadyBooked && eventDeletedSucess) {
			TestLog.info(mainClassName + " unInit() Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " unInit() Test case FAIL");
			setResult(FAIL);
		}

		globalSearchProvider = null;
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
				+ "onPlannerResponse() planner response Event status"
				+ event.getRequestStatus());
		TestLog.info(mainClassName
				+ "onPlannerResponse() planner response Event request type"
				+ event.getPlannerRequest().getRequestInfo().getRequestType());

		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName + "onPlannerResponse Booking is success");
			if (bookingSucess == true) {
				this.updateRequestDone = true;
			}

			else
				bookingSucess = true;

			boolean isDestroyed = pPMHelper1
					.destroyPlannerRequest(plannerRequest);
			TestLog.info(mainClassName
					+ "onPlannerResponse() is planner request destroyed "
					+ isDestroyed);

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			stall(2000);
			this.eventDeletedSucess = true;

			TestLog.info(mainClassName
					+ "onPlannerResponse deleteing an event is sucess "
					+ this.eventDeletedSucess);

			boolean isDestroyed = pPMHelper1
					.destroyPlannerRequest(plannerRequest);
			TestLog.info(mainClassName
					+ "onPlannerResponse() is planner request destroyed "
					+ isDestroyed);

			try {
				globalSearchProvider.dispose();
				stall(PPMContantFields.GSA_WIATING_TIME);
			} catch (GlobalSearchException e) {
				TestLog.info(mainClassName
						+ "onPlannerResponse():GlobalSearchException "
						+ e.getMessageId());
			}

		} else if ((event.getRequestStatus() == PlannerRequestStatus.SUCCESS && event
				.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.UPDATE)) {

		} else if ((event.getRequestStatus() == PlannerRequestStatus.ALREADY_BOOKED && event
				.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK)) {
			isAlreadyBooked = true;

		} else {

			TestLog.info(mainClassName
					+ "onPlannerResponse() PLANNER RESPONSE ERROR ");
			if (plannerRequest != null) {
				boolean isDestroyed = pPMHelper1
						.destroyPlannerRequest(plannerRequest);
				TestLog.info(mainClassName
						+ "onPlannerResponse() planner request destroyed "
						+ isDestroyed);
			}
		}

	}

	public void onPlannerEvent(PlannerEvent plannerEvent) {

		TestLog.info(mainClassName + "onPlannerEvent");
		TestLog.info(mainClassName + "getLocator" + plannerEvent.getLocator());

		if ((plannerEvent instanceof PlannerUpdateEvent)
				&& (plannerEvent.getLocator() != null)) {

			XTVEventLocator = (EventLocator) plannerEvent.getLocator();
			reqTable.clear();
			// set the Locator
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					dvbEventLocator);
			// set the target type
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.LOCAL_PVR));

			// set the booking strategy
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
					new Integer(BookingStrategy.SCHEDULE));

			// set the booking type
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.REMIND));
			// set the booking strategy
			reqTable.put(new Integer(PlannerRequestParamType.AUTO_TUNE_OPTION),
					new Boolean(true));

			// get planner request info from helper class
			plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
					PlannerRequestType.BOOK, reqTable);

			// get planner request from helper class
			plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
					plannerRequestInfo);
			try {
				plannerRequest.send();
			} catch (PlannerException e) {
				TestLog.info(mainClassName + "PlannerException"
						+ e.getMessage());
			}
			stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
		}

	}

	// }
}
