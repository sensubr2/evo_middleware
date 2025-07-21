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
 * 	 File Name			:	 UC_016_BookForRecordUpdateWthWrongParam.java            
 * 	 Author				:	 Asif Kamal                  
 * 	 Date				:	 November 8, 2013    
 *********************************************************************************************/

package com.nds.droid.app.testcases.NPVR.UpdateCancel;

import java.util.Hashtable;

import com.nds.core.content.ContentOriginType;
import com.nds.core.epg.appbase.LocatorImpl;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerParam;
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
 *Book a current event for record and update property passing wrong params.
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *get a current event
 *get required table for recording
 *create planner request info
 *create planner request
 *send request for booking
 *receive booked notification
 *destroy planner request for booking
 *get required table for KEEP_OPTION/LOCK_OPTION/LAST_VIEWED_POSITION based on updatePropertyMask
 *create planner request info for updating 
 *pass the testcase if getting IllegalArgumentException while creating planner request info.
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class UC_016_BookForRecordUpdateWthWrongParam extends TestCase 
	implements PlannerRequestListener {
	
	private String testCaseName = "UC_016_BookForRecordUpdateWthWrongParam";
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
	
	private final int KEEP_MASK = 1;
	private final int LOCK_MASK = 2;
	private final int LASTVIEWEDPOSITION_MASK = 3;
	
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
			indexOfService = dvbServiceList
							.findService(ParameterExtractor.getIntParamValue(tcp, "channelNumber"));
			dvbService = (DVBService) dvbServiceList
						.get(indexOfService);
			TestLog.info("Service channel no. : "
					+ dvbService.getServiceChannelNumber());
			dvbEventList = npvrUpdateCancelHelper
						.getEventList(dvbService);
			dvbEvent = (DVBEvent) new RecordHelper()
					.getCurrentEvent(dvbEventList);
			
			// get required table for recording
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
			int updatePropertyMask = 0;
			try {
				//creating locatorImpl as dummy locator, will be decided later what it would be?
				LocatorImpl locatorImpl = new LocatorImpl("PEP:dummyuri", Locator.LOCATOR_TYPE_XTV_EVENT , ContentOriginType.REMOTE_NETWORK);
				reqTable = new Hashtable();
				
				updatePropertyMask = ParameterExtractor
									.getIntParamValue(tcp, "updatePropertyMask");
				TestLog.info("updatePropertyMask value is : "+updatePropertyMask);
				
				// need to confirm what is needed to be set instead of locatorImpl for updating ?
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), locatorImpl);
				
				// set the target type
				reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE), new Integer(PlannerParam.TargetType.NETWORK_PVR));
				
				//setting KEEP_OPTION/LOCK_OPTION/LAST_VIEWED_POSITION based upon updatePropertyMask 
				switch (updatePropertyMask) {
				case KEEP_MASK:
					reqTable.put(new Integer(PlannerRequestParamType.KEEP_OPTION), new Integer(1));
					TestLog.info("going to set KEEP_OPTION");
					break;
				case LOCK_MASK:
					reqTable.put(new Integer(PlannerRequestParamType.LOCK_OPTION), new Integer(1));
					TestLog.info("going to set LOCK_OPTION");
					break;
				case LASTVIEWEDPOSITION_MASK:
					reqTable.put(new Integer(PlannerRequestParamType.LAST_VIEWED_POSITION), new String("dummy"));
					TestLog.info("going to set LAST_VIEWED_POSITION");
					break;
				}
				
				if (reqTable != null) {
					TestLog.info("going to set getPlannerRequestInfo");

					// get planner request info from helper class
					plannerRequestInfo = npvrUpdateCancelHelper
										.getPlannerRequestInfo(PlannerRequestType.UPDATE, reqTable);
				} else {
					TestLog.info("required is null for update property");
				}
			} catch (Exception e) {
				UpdateCancelHelper
					.PrintException(e, "execute()");
				if(e instanceof IllegalArgumentException) {
					TestLog.info("testacse is passed");
					result = true;
				}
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
