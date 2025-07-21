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
 * 	 File Name			:	 UC_009_BookForRecordSetLastViewedPosition.java            
 * 	 Author				:	 Asif Kamal                  
 * 	 Date				:	 November 8, 2013    
 *********************************************************************************************/

package com.nds.droid.app.testcases.NPVR.UpdateCancel;

import java.util.Hashtable;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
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
 *Book current event for record and then set last viewed position.
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *get a current event
 *get required table for recording
 *create planner request info
 *create planner request
 *send request for recording
 *receive booked notification
 *destroy planner request for record
 *get required table for updating LAST_VIEWED_POSITION
 *send planner request for updating 
 *pass the testcase if getting PlannerRequestType.UPDATE notification after sending update request
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class UC_009_BookForRecordSetLastViewedPosition extends TestCase 
	implements PlannerRequestListener {

	private String testCaseName = "UC_009_BookForRecordSetLastViewedPosition";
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

	private static final int CUURENT_EVENT_MASK = 1;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
		.info(testCaseName + " init() entry");
		tcp = param;
		boolean status = false; 
		int currentFutureMask = 0;
		try {
			npvrUpdateCancelHelper = UpdateCancelHelper.getInstance();
			serviceListHelper = new ServiceListHelper();
			dvbServiceList = serviceListHelper
							.getServiceListWithAllServices();
			indexOfService = dvbServiceList
							.findService(ParameterExtractor.getIntParamValue(tcp, "channelNumber"));
			dvbService = (DVBService) dvbServiceList
						.get(indexOfService);
			TestLog.info("Service channel no. : "
					+ dvbService.getServiceChannelNumber());
			dvbEventList = npvrUpdateCancelHelper
						.getEventList(dvbService);
			currentFutureMask = ParameterExtractor
								.getIntParamValue(tcp, "currentFutureMask");
			TestLog.info("currentFutureMask value is : "+currentFutureMask);
			switch (currentFutureMask) {
			case CUURENT_EVENT_MASK:
				dvbEvent = (DVBEvent) new RecordHelper()
						.getCurrentEvent(dvbEventList);
				break;
			}
			
			//get required table for recording
			reqTable = npvrUpdateCancelHelper
					.getRequiredTableForRecording(dvbEvent);
		
			// get planner request info from helper class
			plannerRequestInfo = npvrUpdateCancelHelper
								.getPlannerRequestInfo(PlannerRequestType.BOOK, reqTable);
			// get planner request from helper class
			plannerRequest = npvrUpdateCancelHelper
							.getPlannerRequestInstance(plannerRequestInfo, this);
			plannerRequest.send();
			status = true;
			stall(UpdateCancelContentFields.STALL_WAIT_TIME);
			} catch (Exception e) {
				UpdateCancelHelper.PrintException(e, "init()");
			}
			return status;
	}
	
	public void execute() {
		TestLog.info("inside execute");
		if(bookingSucess) {
			try {
				int eventDuration = dvbEvent.getEventDuration(); 
				int lastViewedPosition = 1;
				if(lastViewedPosition <= eventDuration) {
					TestLog.info("going to set last viewed position");
					
					/*
					 * get required table for LAST_VIEWED_POSITION updating
					 * */
					reqTable = npvrUpdateCancelHelper
								.getRequiredTableForLastViewedPosition(dvbEvent,
										PlannerRequestParamType.LAST_VIEWED_POSITION, lastViewedPosition);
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
						TestLog.info("required table is null for last viewed position");
					}
				} else {
					TestLog.info("lastViewedPosition is out of boundry");
				}
			} catch (Exception e) {
				UpdateCancelHelper.PrintException(e, "execute()");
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
				TestLog.info("testcase is passed");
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
