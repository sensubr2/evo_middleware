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
 * 	 File Name			:	 UC_002_BookForRecordSetKeepFlagTRUEThenFALSE.java            
 * 	 Author				:	 Asif Kamal                  
 * 	 Date				:	 November 8, 2013    
 *********************************************************************************************/

package com.nds.droid.app.testcases.NPVR.UpdateCancel;

import java.util.Hashtable;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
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
 *Scenario 1:	
 *TC2: Book an future event for record and set Keep flag as TRUE and then set as FALSE.
 *Scenario 2:
 *TC3: Book current event for record and set Keep flag as TRUE and then set as FALSE.
 * 
 *Steps
*::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *get an future/current event
 *get required table for recording
 *create planner request info
 *create planner request
 *send request for recording
 *receive booked notification
 *destroy planner request for record
 *get required table for updating KEEP_OPTION as true
 *send planner request for updating
 *receive PlannerRequestType.UPDATE notification for updating true 
 *destroy planner request for Updating
 *get required table for updating KEEP_OPTION as false
 *send planner request for updating
 *pass the testcase if getting PlannerRequestType.UPDATE notification after sending update request for false
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class UC_002_BookForRecordSetKeepFlagTRUEThenFALSE extends TestCase
	implements PlannerRequestListener{
	
	private String testCaseName = "UC_002_BookForRecordSetKeepFlagTRUEThenFALSE";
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
	private boolean isKeepSetTrue = false;
	private boolean isKeepSetFalse = false;
	private boolean result;

	private static final int CUURENT_EVENT_MASK = 1;
	private static final int FUTURE_EVENT_MASK = 2;
	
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
			
			/*
			 * getting event based upon currentFutureMask
			 * */
			switch (currentFutureMask) {
			case CUURENT_EVENT_MASK:
				dvbEvent = (DVBEvent) new RecordHelper()
					.getCurrentEvent(dvbEventList);
				break;
			case FUTURE_EVENT_MASK:
				dvbEvent = (DVBEvent) ReminderOperartion
					.getFutureEventForBooking(dvbEventList);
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
		if(isKeepSetTrue) {
			/*
			 *setting keep flag as false 
			 */
			try {
				reqTable = npvrUpdateCancelHelper
							.getRequiredTableForUpdateEvent(dvbEvent, PlannerRequestParamType.KEEP_OPTION, false);
				if (reqTable != null) {

					// get planner request info from helper class
					plannerRequestInfo = npvrUpdateCancelHelper
										.getPlannerRequestInfo(PlannerRequestType.UPDATE, reqTable);

					// get planner request from helper class
					plannerRequest = npvrUpdateCancelHelper
									.getPlannerRequestInstance(plannerRequestInfo, this);
					plannerRequest.send();
					isKeepSetFalse = true;
					stall(UpdateCancelContentFields.STALL_WAIT_TIME);
				} else {
					TestLog.info("required is null for keep or lock");
				}
			} catch (PlannerException e) {
				TestLog.info("PlannerException in execute()");
			}
		} else {
			TestLog.info("keep is not set as true");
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
				if(!bookingSucess) {
					TestLog.info("onPlannerResponse Booking is success");
					bookingSucess = true;
					boolean isDestroyed = npvrUpdateCancelHelper
										.destroyPlannerRequest(plannerRequest);
					TestLog.info("onPlannerResponse() is planner request destroyed "
							+ isDestroyed);
					
					/*
					 *setting keep flag as TRUE 
					 */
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
						TestLog.info("PlannerException in execute()");
					}
				}
			} else if ((responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS) 
					&& (responseEvent.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.UPDATE)) {
				/*
				 * isKeepSetTrue flag setting as true on successful updating KEEP_OPTION as true 
				 * */
				if(!isKeepSetTrue) {
					isKeepSetTrue = true;
					boolean isDestroyed = npvrUpdateCancelHelper
										.destroyPlannerRequest(plannerRequest);
					TestLog.info("onPlannerResponse() is planner request destroyed "
							+ isDestroyed);
					stall(UpdateCancelContentFields.ZERO_WAIT_TIME);
				}
				
				/*
				 * making result value as true on successful updating KEEP_OPTION as false   
				 * */
				if(isKeepSetFalse) {
					TestLog.info("testcase is passed");
					result = true;
					boolean isDestroyed = npvrUpdateCancelHelper
										.destroyPlannerRequest(plannerRequest);
					TestLog.info("onPlannerResponse() is planner request destroyed "
							+ isDestroyed);
					stall(UpdateCancelContentFields.ZERO_WAIT_TIME);
				}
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
