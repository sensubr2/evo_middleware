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
 * 	 File Name			:	 UC_001_BookForRecordSetKeepFlagTRUE.java            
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
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.service.DVBService;

/*
 *Book an future event for record and set Keep flag as TRUE.
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *get an future event
 *get required table for recording
 *create planner request info
 *create planner request
 *send request for recording
 *receive booked notification
 *destroy planner request for record
 *get required table for updating KEEP_OPTION
 *send planner request for updating 
 *pass the testcase if getting PlannerRequestType.UPDATE notification after sending update request
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class UC_001_BookForRecordSetKeepFlagTRUE extends TestCase 
	implements PlannerRequestListener {
	
	private String testCaseName = "UC_001_BookForRecordSetKeepFlagTRUE";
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
		try {
			npvrUpdateCancelHelper = UpdateCancelHelper.getInstance();
			
			serviceListHelper = new ServiceListHelper();
			dvbServiceList = serviceListHelper
							.getServiceListWithAllServices();
			TestLog.info("dvbServiceList is : "+dvbServiceList.size());
			indexOfService = dvbServiceList
							.findService(ParameterExtractor.getIntParamValue(tcp, "channelNumber"));
			TestLog.info("indexOfService is : "+indexOfService);
			dvbService = (DVBService) dvbServiceList
						.get(indexOfService);
			TestLog.info("Service channel no. : "
					+ dvbService.getServiceChannelNumber());
			dvbEventList = npvrUpdateCancelHelper
						.getEventList(dvbService);
			dvbEvent = (DVBEvent) ReminderOperartion
						.getFutureEventForBooking(dvbEventList);
			
			//get required table for recording
			reqTable = npvrUpdateCancelHelper
					.getRequiredTableForRecording(dvbEvent);
		
			// get planner request info from helper class
			plannerRequestInfo = npvrUpdateCancelHelper
								.getPlannerRequestInfo(PlannerRequestType.BOOK, reqTable);
			// get planner request from helper class
			if(plannerRequestInfo != null) {
			plannerRequest = npvrUpdateCancelHelper
							.getPlannerRequestInstance(plannerRequestInfo, this);
			plannerRequest.send();
			status = true;
			stall(UpdateCancelContentFields.STALL_WAIT_TIME);
			} else {
				TestLog.info("plannerRequestInfo is null");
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
				reqTable = npvrUpdateCancelHelper
							.getRequiredTableForUpdateEvent(dvbEvent, PlannerRequestParamType.KEEP_OPTION, true);
				if (reqTable != null) {

					// get planner request info from helper class
					plannerRequestInfo = npvrUpdateCancelHelper
										.getPlannerRequestInfo(PlannerRequestType.UPDATE, reqTable);

					// get planner request from helper class
					plannerRequest = npvrUpdateCancelHelper
									.getPlannerRequestInstance(plannerRequestInfo, this);
					plannerRequest.send();
					stall(UpdateCancelContentFields.STALL_WAIT_TIME);
				} else {
					TestLog.info("required is null for keep or lock");
				}
			} catch (PlannerException e) {
				TestLog.info("PlannerException in execute() and idddddddddd : "+e.getMessageId());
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
		dvbServiceList = null;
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
		TestLog.info("inside onPlannerResponse()");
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
					&& (responseEvent.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.UPDATE)) {
				TestLog.info("testcase is passeddddddddddddddddddddd");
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
		} catch(Exception e) {
			TestLog.info("PlannerException in onPlannerResponse()");
		}
	}
}
