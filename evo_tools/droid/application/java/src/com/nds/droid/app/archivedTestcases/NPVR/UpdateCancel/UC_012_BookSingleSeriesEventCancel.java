/*********************************************************************************************
 *  Copyright (c) 2013  : CISCO Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO Video Technologies Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *********************************************************************************************
 *
 * 	 Project Name   	:	 Engine Droid         
 * 	 Task/Module Name 	:	 NPVR ITR-5
 * 	 File Name			:	 UC_012_BookSingleSeriesEventCancel.java            
 * 	 Author				:	 Asif Kamal                  
 * 	 Date				:	 November 8, 2013    
 *********************************************************************************************/

package com.nds.droid.app.testcases.NPVR.UpdateCancel;

import java.util.Hashtable;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.service.DVBService;

/*
 *Book an future series event for record/remind/auto-tune, then cancel booking.
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *get an future series event
 *get required table for recording/remind/auto-tune based on recordRemindMask
 *create planner request info
 *create planner request
 *send request for booking
 *receive booked notification
 *destroy planner request for booking
 *get required table for CANCEL_BOOKING
 *send planner request for CANCEL_BOOKING 
 *pass the testcase if getting PlannerRequestType.CANCEL_BOOKING notification after sending request for canceling.
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class UC_012_BookSingleSeriesEventCancel extends TestCase
	implements PlannerRequestListener{

	private String testCaseName = "UC_012_BookSingleSeriesEventCancel";
	private TestCaseParam tcp = null;
	private UpdateCancelHelper npvrUpdateCancelHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList  dvbServiceList;
	private DVBService dvbService;
	private DVBEventList dvbEventList = null;
	private DVBEvent dvbEvent = null;
	private Hashtable reqTable;
	private PlannerRequestInfo plannerRequestInfo;
	private PlannerRequest plannerRequest;
	private int indexOfService;
	private boolean bookingSucess;
	private boolean result;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
		.info(testCaseName + " init() entry");
		tcp = param;
		boolean status = false;
		int recordRemindMask = 0;
		try {
			npvrUpdateCancelHelper = UpdateCancelHelper.getInstance();
			serviceListHelper = new ServiceListHelper();
			dvbServiceList = serviceListHelper
							.getServiceListWithAllServices();
			indexOfService = dvbServiceList
							.findService(ParameterExtractor.getIntParamValue(tcp, "seriesChannelNumber"));
			dvbService = (DVBService) dvbServiceList
						.get(indexOfService);
			TestLog.info("Service channel no. : "
					+ dvbService.getServiceChannelNumber());
			dvbEventList = npvrUpdateCancelHelper
						.getEventList(dvbService);
			dvbEvent = (DVBEvent) ReminderOperartion
						.getFutureEventForBooking(dvbEventList);
			
			recordRemindMask = ParameterExtractor
							.getIntParamValue(tcp, "recordRemindMask");
			TestLog.info("recordRemindMask value is : "+recordRemindMask);
			
			if(dvbEvent.isSeriesEvent()) {
				/*
				 * getting required table for record/remind/auto-tune based upon recordRemindMask
				 * */
				switch (recordRemindMask) {
				case UpdateCancelContentFields.RECORD_MASK:
					reqTable = npvrUpdateCancelHelper
							.getRequiredTableForRecording(dvbEvent);
					break;
				case UpdateCancelContentFields.REMIND_MASK:
					reqTable = npvrUpdateCancelHelper
							.getRequiredTableForRemind(dvbEvent, false);
					break;
				case UpdateCancelContentFields.AUTO_TUNE_MASK:
					reqTable = npvrUpdateCancelHelper
							.getRequiredTableForRemind(dvbEvent, true);
					break;
				}
		
				// get planner request info from helper class
				plannerRequestInfo = npvrUpdateCancelHelper
									.getPlannerRequestInfo(PlannerRequestType.BOOK, reqTable);
				// get planner request from helper class
				plannerRequest = npvrUpdateCancelHelper
								.getPlannerRequestInstance(plannerRequestInfo, this);
				plannerRequest.send();
				status = true;
				stall(UpdateCancelContentFields.STALL_WAIT_TIME);
			} else {
				TestLog.info("dvbEvent is not a series event");
			}
			} catch (Exception e) {
				UpdateCancelHelper.PrintException(e, "init()");
			}
			return status;
	}
	
	public void execute() {
		TestLog.info("inside execute");
		if(bookingSucess) {
			try {
				//get required table for canceling the event
				reqTable = npvrUpdateCancelHelper
							.getRequiredTableForCancel(dvbEvent);
				if (reqTable != null) {

					// get planner request info from helper class
					plannerRequestInfo = npvrUpdateCancelHelper
										.getPlannerRequestInfo(PlannerRequestType.CANCEL_BOOKING, reqTable);

					// get planner request from helper class
					plannerRequest = npvrUpdateCancelHelper
									.getPlannerRequestInstance(plannerRequestInfo, this);
					plannerRequest.send();
					stall(UpdateCancelContentFields.STALL_WAIT_TIME);
				} else {
					TestLog.info("required is null for cancel");
				}
			} catch (PlannerException e) {
				TestLog.info("PlannerException in execute()");
			}
		} else {
			TestLog.info("booking failed for recording");
		}
		TestLog.info("leaving execute");
	}

	public void unInit() {
		TestLog.info("inside uninit()");
		if(result) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		if(dvbServiceList != null) {
			dvbServiceList.destroy();
			dvbServiceList = null;
		}
		if(npvrUpdateCancelHelper != null) {
			npvrUpdateCancelHelper.destroyInstance();
			npvrUpdateCancelHelper = null;
		}
		tcp = null;
		testCaseName = null;
		serviceListHelper = null;
		dvbService = null;
		dvbEventList = null;
		dvbEvent = null;
		reqTable = null;
		plannerRequestInfo = null;
		plannerRequest = null;
		System.gc();
		TestLog.info("leaving uninit()");
	}

	public void onPlannerResponse(PlannerResponseEvent responseEvent) {
		TestLog.info("onPlannerResponse() planner response Event status"
				+ responseEvent.getRequestStatus());
		TestLog.info("onPlannerResponse() planner response Event request type"
				+ responseEvent.getPlannerRequest().getRequestInfo().getRequestType());
		try {
			if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
					&& responseEvent.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
				TestLog.info("onPlannerResponse Booking is success");
				bookingSucess = true;
				boolean isDestroyed = npvrUpdateCancelHelper
									.destroyPlannerRequest(plannerRequest);
				TestLog.info("onPlannerResponse() is planner request destroyed "
						+ isDestroyed);
				stall(UpdateCancelContentFields.ZERO_WAIT_TIME);
			} else if ((responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS) 
					&& (responseEvent.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING)) {
				result = true;
				boolean isDestroyed = npvrUpdateCancelHelper
									.destroyPlannerRequest(plannerRequest);
				TestLog.info("onPlannerResponse() is planner request destroyed "
						+ isDestroyed);
				stall(UpdateCancelContentFields.ZERO_WAIT_TIME);
			} else {
				TestLog.info("onPlannerResponse() PLANNER RESPONSE ERROR ");
				if (plannerRequest != null) {
					boolean isDestroyed = npvrUpdateCancelHelper
										.destroyPlannerRequest(plannerRequest);
					TestLog.info("onPlannerResponse() planner request destroyed "
							+ isDestroyed);
					stall(UpdateCancelContentFields.ZERO_WAIT_TIME);
				}
			} 
		} catch(PlannerException e) {
			TestLog.info("PlannerException in onPlannerResponse()");
		}
	}
}
