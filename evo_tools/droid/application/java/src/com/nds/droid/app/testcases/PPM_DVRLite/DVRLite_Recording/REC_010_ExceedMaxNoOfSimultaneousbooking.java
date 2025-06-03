/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 MHC_DROID_nPVR         
 * 	 Task/Module Name 	:	 Personal  Planner Management
 * 	 File Name			:	 NPVR_011_ExceedMaxNoOfSimultaneousRecordbooking.java            
 * 	 Author				:	 sunilh                  
 * 	 Date				:	 Sep 10, 2012           
 *****************************************************************************
 */
/*
package com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_Recording;


import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.ppm.BookingCancellationType;
import com.nds.epg.ppm.BookingType;
import com.nds.epg.ppm.ConflictController;
import com.nds.epg.ppm.ConflictEvent;
import com.nds.epg.ppm.ConflictInfo;
import com.nds.epg.ppm.ConflictItem;
import com.nds.epg.ppm.ConflictItemList;
import com.nds.epg.ppm.ConflictListener;
import com.nds.epg.ppm.ConflictResolutionListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.XTVEvent;

 *//**
 * <Strong><h1>Test cases Title:Book an current event of tuned service for
 * record</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * <li>create service selector instance and get service list using API<br>
 * serList = serviceSelector.getServiceList()</li>
 * <li>get service list using API serList = serviceSelector.getServiceList()</li>
 * <li>get an index of required service from service list using API<br>
 * indexOfService = serList.findService(NPVRContantFields.SERVICE_NUMBER_103) by passing service number</li>
 * <li>get an required service by passing index of service using API service =
 * (Service) serList.elementAt(indexOfService);</li>
 * <li>register stream state listener using API <br>
 * StreamManager.getInstance().registerListener(
 * StreamStateListener.STREAM_STATE_LISTENER, this)</li>
 * <li>tune to channel by passing index of service using API <br>
 * serviceSelector.tuneToChannel(indexOfService) wait for notification</li> <br>
 * <strong>-we should get notify in streamStateChanged(int streamType, int
 * newState)call back method as newState is STREAM_STARTED and Stream type LIVE.
 * </strong><br>
 * <li>if tune is success get current event locator using API <br>
 * dvbEventLocator = nPVRHelperClass.getEventLocator(service , false, false)</li>
 * <li>Get subscription status of box using helper class method <br>
 * NPVRHelperClass.getUserSubscriptionStatus( PlannerTargetType.NETWORK_PVR,
 * PlannerManager.PLANNER_SUBSCRIPTION_TYPE_PVR)</li>
 * <strong>- if box is enabled nPVR feature continue test cases or else exit
 * from test cases</strong>
 * <li>create NPVRHelperClass instance by passing required listener</li>
 * <li>
 * create an instance of Request hash table</li>
 * <li>put the event locator into request table reqTable.put(new Integer
 * (PlannerRequestParamType.LOCATOR), dvbEventLocator)</li>
 * <li>put target type into request table reqTable.put(new
 * Integer(PlannerRequestParamType.TARGET_TYPE), new
 * Integer(PlannerTargetType.NETWORK_PVR))</li>
 * <li>put the booking type into request table using API reqTable.put(new
 * Integer(PlannerRequestParamType.BOOKING_TYPE), new
 * Integer(BookingType.EVENT_BASED_RECORD))</li>
 * <li>get PlannerRequestInfo using Helper class API <br>
 * nPVRHelperClass.getPlannerRequestInfo(PlannerRequestType.BOOK, reqTable) by
 * passing Request hash table and PlannerRequestType</li>
 * <li>Get planner request from helper class API <br>
 * plannerRequest = nPVRHelperClass.getPlannerRequestInstance( this,
 * plannerRequestInfo)by passing plannerRequestListener and plannerRequestInfo</li>
 * <li>send a query to the PPM(personal planner manager) for requested planner
 * operation using API <br>
 * plannerRequest.send() wait for notification for record started and
 * PlannerResponse</li>
 * <strong>- if there is no conflict then we should get notify in
 * recordNotification(RecordEvent event) with notification type <br>
 * is RecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED. - we should
 * also get notify in notifyPlannerResponse(PlannerResponseEvent event)with
 * status PlannerRequestStatus.SUCCESS.</strong>
 * 
 * <li>If there is any booking conflict than below sequence will be followed
 * before application get the {@link PlannerRequestStatus#SUCCESS}</li>
 * <li><strong>Once the there is booking conflict than we will be notified via
 * {@link ConflictListener#conflictNotification(ConflictEvent)}</strong></li>
 * 
 * <li>get ConflictInfo instance form API <br>
 * ConflictInfo info = event.getConflictInfo(); get the conflict controller to
 * manage the conflicts. controller = event.getConflictController();</li>
 * 
 * <li>if info.getNotificationType() ==
 * ConflictInfo.CONFLICT_NOTIFICATION_TYPE_OPENED && info.getConflictType() ==
 * ConflictInfo.CONFLICT_TYPE_TUNER_PREDICTED</li>
 * 
 *<li>get Conflict item list using API list = controller.getConflictItemList()</li>
 *<li>Resolve conflict by adding first element to API <br>
 * controller.addConflictItemsToConflictResoultion((ConflictItem) list .get(0))</li>
 *<li>test the conflict items which are added in resolution using <br>
 * ConflictController.testConflictResolution(ConflictResolutionListener) wait
 * for notification from
 * ConflictResolutionListener.notifyConflictResolutionStatus(int) callback
 * method</li>
 * 
 * <li><strong>If ConflictResolutionListener.notifyConflictResolutionStatus(int)
 * status is ConflictResolutionListener.CONFLICT_TEST_STATUS_PASS<br>
 * than application should commit the resolution using
 * ConflictController.commitConflictResolution(int).</strong></li>
 * 
 * - if ConflictResolutionListener.notifyConflictResolutionStatus(int) status is
 * ConflictResolutionListener.CONFLICT_TEST_STATUS_FAIL. <br>
 * add next item to API controller.addConflictItemsToConflictResoultion() and
 * test again till all conflict resolved
 * 
 * <li><strong>On successful commit we will receive the planner response <br>
 * via PlannerRequestListener.notifyPlannerResponse(PlannerResponseEvent)<br>
 * where we shall call PlannerResponseEvent.getRequestStatus() <br>
 * method to get the response status object i.e. PlannerRequestStatus.SUCCESS .<br>
 * and recordNotification(RecordEvent event) stating
 * RecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED.<br>
 * if the status received is PlannerRequestStatus.SUCCESS and
 * RecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED<br>
 * than we can conclude that requested booking is done successfully.</strong></li>
 * 
 *<li>After getting record start notification destroy planner request object
 * API plannerRequest.destroy()</li>
 *<li>get Planner request info instance from Helper class by passing
 * PlannerrequestType as CANCEL_BOOKING</li>
 *<li>Get planner request from helper class by passing PlannerrequestInfo and
 * listener</li>
 *<li>send request using API plannerequest.send() wait for notification</li>
 * 
 * <li><strong>On successful delete we will receive the planner response <br>
 * via PlannerRequestListener.notifyPlannerResponse(PlannerResponseEvent)<br>
 * where we shall call PlannerResponseEvent.getRequestStatus() <br>
 * method to get the response status object i.e. PlannerRequestStatus as
 * PlannerRequestStatus.SUCCESS.<br>
 * </strong></li>
 * 
 *</ol>
 *</p>
 * 
 */
/*
public class REC_010_ExceedMaxNoOfSimultaneousbooking extends TestCase
	implements PlannerRequestListener, StreamStateListener,GlobalSearchListener {
private String mainClassName = "REC_010_ExceedMaxNoOfSimultaneousbooking ";
private PPMHelper1 pPMHelper1;
private PlannerRequest plannerRequest;
private Hashtable reqTable;
private PlannerRequestInfo plannerRequestInfo;
private EventLocator dvbEventLocator;
private ServiceList serList;
private int indexOfService;
private Service service;
private Service service1;
private int targetType;
private Event event;
private ServiceSelector serviceSelector;

private int bookingFailedCnt;
private int eventDeleteFailedCnt;
private int eventDeletedCnt;
private int bookingSuccessCnt;

private int sourceType;
private int searchField;
private GlobalSearchFilter globalSearchFilter;
private String languageCode;
private GlobalSearchProvider globalSearchProvider;
private boolean retrieveStatus;
private SearchResultItem gsResultsOne;
private GlobalSearchResultList gsResult;
private int sourceOfResults;
DVBEventList eventList;
DVBEventList eventList1;
private Event dvbevent;
private int plannerRequestCount;
private int plannerrequestofSecondService;
 *//**
 * <li>Get service list </li>
 * <li>tune to required service from service list </li>
 * <li>wait for notification</li>
 * */
/*
public boolean init(String sequenceId, TestCaseParam param) {
TestLog.info(mainClassName + " init() entry");
boolean status = false;
plannerRequestCount = 0;
serviceSelector = new ServiceSelector();
serList = serviceSelector.getServiceList();
TestLog.info(mainClassName + " init() serList size "+serList.size());
try {
indexOfService = serList
		.findService(PPMContantFields.SERVICE_NUMBER_104);
service = (Service) serList.elementAt(indexOfService);
indexOfService = serList
.findService(PPMContantFields.SERVICE_NUMBER_103);
   service1 = (Service) serList.elementAt(indexOfService);
TestLog.info(mainClassName + " init()  Service name = "
		+ service.getServiceName());
stall(PPMContantFields.WAIT_TIME_FOR_TUNE);
} catch (Exception e) {
TestLog.info(mainClassName + " init() Exception");
PPMHelper1.PrintException(e,mainClassName);
return false;
} 


TestLog.info(mainClassName + " execute()  : targetType "
	+ targetType);

pPMHelper1 = PPMHelper1
		.getInstance(null, null,
				null, null);

DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
		.getDVBEventFilter();

try {
	eventFilter
			.setEventFilterMaxEvent(PPMContantFields.MAX_NO_BOOKING);
	eventList1 = (DVBEventList) service1
			.getServiceEventList(eventFilter);
	eventList = (DVBEventList) service
			.getServiceEventList(eventFilter);
	TestLog.info(mainClassName + " execute() "
			+ eventList.size());
					

} catch (Exception e1) {
	TestLog.info(mainClassName
			+ " execute() InvalidParameterException ");
	PPMHelper1.PrintException(e1,mainClassName);
	return false;

}
reqTable = new Hashtable();
 Exceed Max bookings 
if((eventList.size() + eventList1.size())>150){
	
		event = (Event) eventList.elementAt(plannerRequestCount++);
		TestLog.info("Event name" + event.getEventName());
		dvbEventLocator = event.getEventLocator();
		TestLog.info("dvbEventLocator" + dvbEventLocator);
		if (dvbEventLocator != null)
			reqTable.put(new Integer(
					PlannerRequestParamType.LOCATOR),
					dvbEventLocator);
		reqTable.put(new Integer(
				PlannerRequestParamType.DVB_EVENT_INFORMATION),
				event);
		TestLog.debug("LOCATOR");
		// set the target type
		reqTable.put(new Integer(
				PlannerRequestParamType.TARGET_TYPE), new Integer(
				(PPMContantFields.LOCAL_PVR)));
		TestLog.debug("TARGET_TYPE");
		// set the booking type
		reqTable.put(new Integer(
				PlannerRequestParamType.BOOKING_TYPE), new Integer(
				BookingType.EVENT_BASED_RECORD));
		TestLog.debug("BOOKING_TYPE");
		// get planner request info from helper class
		plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable);
		TestLog.debug("plannerRequestInfo");
		// get planner request from helper class
		plannerRequest = pPMHelper1.getPlannerRequestInstance(
				this, plannerRequestInfo);
		TestLog.debug("plannerRequest");
		try {
			plannerRequest.send();
			status = true;
			TestLog.debug("Planner Request Sent INIT" + (plannerRequestCount + plannerrequestofSecondService));
			stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
			
		} catch (PlannerException e) {
			TestLog
					.info(mainClassName
							+ " execute() PlannerException while sending request  "
							+ e.getMessageId());
			return false;
		} catch (IllegalArgumentException e) {
			TestLog
			.info(mainClassName
					+ " execute() InvalidParameterException ");
			return false;
		}
	
	
	
}
else{
	TestLog.info(mainClassName + " execute() EventList size is not greater than 150 ");
}


return status;
}


 *//**
 * <li>if tune is success get current locator</li>
 * <li>check user subscription status</li>
 * <li>create Planner Request info object with target Network PVR and request type BOOK</li>
 * <li>create Planner Request  object</li>
 * <li>send a query</li>
 * */
/*

public void execute() {
TestLog.info(mainClassName + " execute() entry :");

sourceType = SourceType.RECORDED; //ParameterExtractor.getIntParamValue(tcp, "sourceType");
searchField = 1; //ParameterExtractor.getIntParamValue(tcp,"searchField");
languageCode = "eng"; //ParameterExtractor.getStringParamValue(tcp,"languageCode");

globalSearchFilter = pPMHelper1.getGSFilter(sourceType,
	searchField, languageCode);

 *//**
 * DVR Filter to get Record in progress event
 * */
/*
DVRFilter dvrFilters[] = new DVRFilter[1];
dvrFilters[0]=DVRFilter.getDVRFilter();
dvrFilters[0]
.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
dvrFilters[0].setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);dvrFilters[0]
.setEventStatus(ContentFilterConstants.CONTENT_FILTER_UNDEF);

globalSearchFilter.setDVRFilters(dvrFilters);

globalSearchProvider = pPMHelper1.getGSProvider(
globalSearchFilter, this);

try {
globalSearchProvider.startSearch();
TestLog.info(mainClassName
	+ " execute() start search : wait for notification");
stall(PPMContantFields.GSA_WIATING_TIME);
} catch (GlobalSearchException e) {
TestLog
	.info(mainClassName
			+ " streamStateChanged() GlobalSearchException while starting search "
			+ e.getMessageId());
e.printStackTrace();
}

}
 *//**
 * <li>destroy all instance which is used in test case</li>
 * <li>set the result </li>
 * <li>initialize all object which is used in test cases to NULL</li>
 * <li>create Planner Request  object</li>
 * 
 * */
/*

public void unInit() {
TestLog.info(mainClassName + " unInit() Entry");
TestLog.info(mainClassName + " unInit() Event Booking Sucess Count"+ bookingSuccessCnt);
TestLog.info(mainClassName + " unInit() Event Booking Failed Count"+ bookingFailedCnt);
TestLog.info(mainClassName + " unInit() Event Delete Sucess Count"+ eventDeletedCnt);
TestLog.info(mainClassName + " unInit() Event Delete Failed Count"+ eventDeleteFailedCnt);

boolean status=pPMHelper1.destroyInstances(null, null,
	null, null);
try {
globalSearchProvider.dispose();
} catch (GlobalSearchException e) {
TestLog.info(mainClassName + "notifyPlannerRespons(): GlobalSearchException  ");
}
stall(PPMContantFields.GSA_WIATING_TIME);
try {
StreamManager.getInstance().deRegisterListener(StreamStateListener.STREAM_STATE_LISTENER, this);
} catch (InvalidParameterException e) {
// TODO Auto-generated catch block
TestLog.info(" StreamManagerdeRegisterListener  InvalidParameterException");
}
TestLog.info(mainClassName + " unInit() status "+status);
if ((plannerRequestCount + plannerrequestofSecondService - bookingFailedCnt)<=150) {
TestLog.info(mainClassName + " unInit() Test case PASS");
setResult(PASS);
} else {
TestLog.info(mainClassName + " unInit() Test case FAIL");
setResult(FAIL);
}

eventList1 = null;
eventList = null;
globalSearchFilter = null;
plannerRequestInfo = null;
gsResultsOne = null;
reqTable = null;
serList = null;
service = null;
pPMHelper1=null;
globalSearchProvider = null;
dvbEventLocator = null;
serviceSelector = null;
gsResult = null;
System.gc();
TestLog.info(mainClassName + " unInit() Exit");
}



 *//**
 * Call-back method that notifies application with the planner request
 * status.
 * 
 * @param responseEvent
 *            response event object i.e. {@link PlannerResponseEvent}
 *
 *  On receiving the call-back, application need to get the status object via
 * {@link PlannerResponseEvent#getRequestStatus()}. <br>
 * If the request status returned by
 * {@link PlannerResponseEvent#getRequestStatus()} method is
 * {@link PlannerRequestStatus#SUCCESS}, it indicate the request sent
 * previously for the planner operation is completed and the expected out
 * data is available. <br>
 * @see PlannerResponseEvent
 */
/*
public void notifyPlannerResponse(PlannerResponseEvent event) {

TestLog.info(mainClassName
		+ " notifyPlannerResponse() Get Request Status "
		+ event.getRequestStatus());
TestLog.info(mainClassName
		+ " notifyPlannerResponse() Get Request Type "
		+ event.getPlannerRequest().getRequestInfo().getRequestType());
TestLog.info(mainClassName
		+ " notifyPlannerResponse()plannerRequestCount,plannerrequestofSecondService" + plannerRequestCount +"," + plannerrequestofSecondService);
		
if((plannerrequestofSecondService + plannerRequestCount) > 150){
}
boolean isDestroyed = pPMHelper1.destroyPlannerRequest(event.getPlannerRequest());
TestLog.info(mainClassName + "notifyPlannerResponse isDestroyed "
		+ isDestroyed);
if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
		&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
	TestLog.info(mainClassName
			+ "notifyPlannerResponse Booking is sucess :  ");
	
	bookingSuccessCnt++;
	
	if((plannerRequestCount + plannerrequestofSecondService - bookingFailedCnt) < 170){
	if((plannerRequestCount+4) <= eventList.size()){
		dvbevent = (Event) eventList.elementAt(plannerRequestCount++);
	}
	else{
		dvbevent = (Event) eventList1.elementAt(plannerrequestofSecondService++);
	}
	TestLog.info("Event name" + dvbevent.getEventName());
	dvbEventLocator = dvbevent.getEventLocator();
	TestLog.info("dvbEventLocator" + dvbEventLocator);
	if (dvbEventLocator != null)
		reqTable.put(new Integer(
				PlannerRequestParamType.LOCATOR),
				dvbEventLocator);
	reqTable.put(new Integer(
			PlannerRequestParamType.DVB_EVENT_INFORMATION),
			dvbevent);
	TestLog.debug("LOCATOR");
	// set the target type
	reqTable.put(new Integer(
			PlannerRequestParamType.TARGET_TYPE), new Integer(
			(PPMContantFields.LOCAL_PVR)));
	TestLog.debug("TARGET_TYPE");
	// set the booking type
	reqTable.put(new Integer(
			PlannerRequestParamType.BOOKING_TYPE), new Integer(
			BookingType.EVENT_BASED_RECORD));
	TestLog.debug("BOOKING_TYPE");
	// get planner request info from helper class
	plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
			PlannerRequestType.BOOK, reqTable);
	TestLog.debug("plannerRequestInfo");
	// get planner request from helper class
	plannerRequest = pPMHelper1.getPlannerRequestInstance(
			this, plannerRequestInfo);
	TestLog.debug("plannerRequest");
	try {
		plannerRequest.send();
		TestLog.debug("Planner Request Sent BOOK SUCCESS PART" + (plannerRequestCount + plannerrequestofSecondService));
		stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
		
	} catch (PlannerException e) {
		TestLog
				.info(mainClassName
						+ " execute() PlannerException while sending request  "
						+ e.getMessageId());
		
	} catch (IllegalArgumentException e) {
		TestLog
		.info(mainClassName
				+ " execute() InvalidParameterException ");
		
	}}
} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
		&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
	TestLog.info(mainClassName
			+ "notifyPlannerResponse deleteing an event is sucess ");
	
	eventDeletedCnt++;
	
} else if (event.getRequestStatus() == 1
		&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK){
	TestLog
			.info(mainClassName
					+ "notifyPlannerResponse Booking is fail : Test cases fail");
	bookingFailedCnt++;
				
	if((plannerRequestCount + plannerrequestofSecondService - bookingFailedCnt) < 170){
		if((plannerRequestCount+4) <= eventList.size()){
			dvbevent = (Event) eventList.elementAt(plannerRequestCount++);
		}
		else{
			dvbevent = (Event) eventList1.elementAt(plannerrequestofSecondService++);
		}
	TestLog.info("Event name" + dvbevent.getEventName());
	dvbEventLocator = dvbevent.getEventLocator();
	TestLog.info("dvbEventLocator" + dvbEventLocator);
	if (dvbEventLocator != null)
		reqTable.put(new Integer(
				PlannerRequestParamType.LOCATOR),
				dvbEventLocator);
	TestLog.debug("LOCATOR");
	reqTable.put(new Integer(
			PlannerRequestParamType.DVB_EVENT_INFORMATION),
			dvbevent);
	// set the target type
	reqTable.put(new Integer(
			PlannerRequestParamType.TARGET_TYPE), new Integer(
			(PPMContantFields.LOCAL_PVR)));
	TestLog.debug("TARGET_TYPE");
	// set the booking type
	reqTable.put(new Integer(
			PlannerRequestParamType.BOOKING_TYPE), new Integer(
			BookingType.EVENT_BASED_RECORD));
	TestLog.debug("BOOKING_TYPE");
	// get planner request info from helper class
	plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
			PlannerRequestType.BOOK, reqTable);
	TestLog.debug("plannerRequestInfo");
	// get planner request from helper class
	plannerRequest = pPMHelper1.getPlannerRequestInstance(
			this, plannerRequestInfo);
	TestLog.debug("plannerRequest");
	try {
		plannerRequest.send();
		TestLog.debug("Planner Request Sent BOOK FAIL PART" + (plannerRequestCount + plannerrequestofSecondService));
		stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
		
	} catch (PlannerException e) {
		TestLog
				.info(mainClassName
						+ " execute() PlannerException while sending request  "
						+ e.getMessageId());
		
	} catch (IllegalArgumentException e) {
		TestLog
		.info(mainClassName
				+ " execute() InvalidParameterException ");
		
	}
	}
}else if (event.getRequestStatus() == 1
		&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING){

		eventDeleteFailedCnt++;
}
else{
	
	TestLog
	.info(mainClassName
			+ "notifyPlannerResponse WEIRD RESPONSE. CHECK FOR ERROR");
}


}

 *//**
 * Notification whenever there is a change in the stream state. For e.g, a
 * new stream has just been started or stopped. NOTE: The application MUST
 * get a new instance of the stream from the StreamManager upon receiving
 * STREAM_STARTED notification.
 * 
 * STREAM_STARTED notification is sent, when: - LIVE StreamType is started
 * as a result of the successful call to StreamManager.tune - PLAYBACK
 * StreamType is started as a result of the successful call to
 * StreamManager.tune or StreamManager.playback - RB_PLAYBACK StreamType is
 * started as a result of a successful call to StreamManager.tune or
 * Stream.setSpeed
 * 
 * 
 * @param streamType
 *            type of the stream (LIVE or PLAYBACK or RB_PLAYBACK)
 * @see com.nds.epg.stream.StreamType
 * @param newState
 *            the new state of the stream (STARTED or STOPPED or
 *            START_FAILED or PAUSED)
 * 
 */
/*
public void streamStateChanged(int streamType, int newState) {

TestLog.info(mainClassName + " streamStateChanged() streamtype "
		+ streamType + " newState " + newState);

if (streamType == StreamType.LIVE
		&& newState == StreamState.STREAM_STATE_STARTED) {
}

}



 *//**
 * <p>
 * <code>ConflictListener</code> is an interface which notifies all the
 * immediate and resolved Conflicts.
 * </p>
 * <P>
 * <code>ConflictResolutionListener</code> interface is used to handle the
 * conflict resolution status.
 * </P>
 * Application will get notified with the given listener via
 * {@link ConflictController#testConflictResolution(ConflictResolutionListener)}
 * <P>
 *<code> ConflictListenerImpl</code> class get notified in callback method  
 *        conflictNotification(ConflictEvent event) for any  conflict notification
 *        and 
 *        notifyConflictResolutionStatus(int testStatus) for conflict resolution  
 *</P>     
 *
 *
 * 
 */
/*

class ConflictListenerImpl implements ConflictListener,
	ConflictResolutionListener {

ConflictController controller;
private String curentClassName = "ConflictListenerImpl";
private int index;
ConflictItemList list = null;

 *//**
 * Method to post the conflict notification to application.
 * 
 * @param event
 *            : {@link #ConflictEvent}
 */
/*
public void conflictNotification(ConflictEvent event) {
// get the conflict info
ConflictInfo info = event.getConflictInfo();
// get the conflict controller to manage the conflicts.
controller = event.getConflictController();
TestLog.info(curentClassName + " notification type "
		+ info.getNotificationType() + " conflict type "
		+ info.getConflictType());

if (info.getNotificationType() == ConflictInfo.CONFLICT_NOTIFICATION_TYPE_OPENED) {

	try {
		// / Get the list of conflict items and display it to user.
		list = controller.getConflictItemList();
		if (list != null) {
			TestLog.info(curentClassName
					+ " Conflict Item List  size " + list.size());

			// Add the conflict items which are selected by user to
			// resolution.
			if (list.size() > 0) {
				
			    ConflictItem [] cl= new ConflictItem[1];
			    cl[0]=(ConflictItem)list.get(0);
				controller
						.addConflictItemsToConflictResoultion(cl);
				index++;
			} else {
				TestLog.info(curentClassName
						+ " Conflict Item List  is zero");
			}
		} else {
			TestLog.info(curentClassName
					+ " Conflict Item List  is null");

		}
		// Test the resolution before committing. This test is
		// required to
		// check whether items added in resolution list are enough
		// to resolved the
		// conflict or not.
		controller.testConflictResolution(this);
		stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
	} catch (IndexOutOfBoundsException e) {
		TestLog
				.info(curentClassName
						+ "conflictNotification() IndexOutOfBoundsException "
						+ e.getMessage());
		e.printStackTrace();
	} catch (PlannerException e) {
		TestLog.info(curentClassName
				+ "conflictNotification() PlannerException "
				+ e.getMessageId());
		e.printStackTrace();
	}

}
// This is the case where conflict is resolved & no more
// open conflicts.
else if (info.getNotificationType() == ConflictInfo.CONFLICT_NOTIFICATION_TYPE_RESOLVED) {
	// wait for Planner request call back as conflicts are
	// resolved.
	TestLog.info(curentClassName + " conflictNotification() conflict resolved ");
	stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
}

}
 *//**
 * Method to notify the conflict resolution test status.
 * 
 * @param testStatus
 *            Conflict resolution test status.
 */
/*
 * public void notifyConflictResolutionStatus(int testStatus) {
 * 
 * TestLog.info(curentClassName +
 * " notifyConflictResolutionStatus() testStatus " + testStatus); if (testStatus
 * == ConflictResolutionListener.CONFLICT_TEST_STATUS_PASS) { // Commit the
 * conflict resolution. try {
 * 
 * controller
 * .commitConflictResolution(ConflictController.CONFLICT_RESOLUTION_TYPE_ACCEPT
 * ); // After this step application can wait for again conflict // call // back
 * // with CONFLICT_NOTIFICATION_TYPE_RESOLVED followed by // planner //
 * response callback. stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK); } catch
 * (PlannerException e) { TestLog .info(curentClassName +
 * " notifyConflictResolutionStatus() PlannerException " + e.getMessageId());
 * e.printStackTrace(); }
 * 
 * } else {
 * 
 * // continue resolving conflict as current conflict resolution is // not //
 * enough to fix the existing system conflicts. // Add the conflict items which
 * are selected by user to // resolution. if (list.size() > 0) { try {
 * ConflictItem[] cl = new ConflictItem[1]; cl[0] = (ConflictItem) list.get(0);
 * controller.addConflictItemsToConflictResoultion(cl);
 * stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK); } catch
 * (IndexOutOfBoundsException e) { TestLog .info(curentClassName +
 * " notifyConflictResolutionStatus() IndexOutOfBoundsException " +
 * e.getMessage()); e.printStackTrace(); } catch (PlannerException e) { TestLog
 * .info(curentClassName + "notifyConflictResolutionStatus() PlannerException "
 * + e.getMessageId()); e.printStackTrace(); }
 * 
 * } else { TestLog.info(curentClassName + " Conflict Item List  is zero"); } }
 * 
 * }
 * 
 * }
 * 
 * 
 * 
 * 
 * 
 * 
 * 
 * 
 * public void onGlobalSearchClose( GlobalSearchProvider globalSearchProvider,
 * int status) { PPMHelper1.printGlobalSearchStatus(status,
 * "onGlobalSearchClose"); TestLog.info(mainClassName + "onGlobalSearchClose ");
 * 
 * }
 * 
 * public void onGlobalSearchError( GlobalSearchProvider globalSearchProvider,
 * int status) { PPMHelper1.printGlobalSearchStatus(status,
 * "onGlobalSearchError"); TestLog.info(mainClassName + " " +
 * "onGlobalSearchError "); }
 * 
 * public void onGlobalSearchExpand( GlobalSearchProvider globalSearchProvider,
 * int status) { PPMHelper1.printGlobalSearchStatus(status,
 * "onGlobalSearchExpand"); TestLog.info(mainClassName + " " ); }
 * 
 * public void onGlobalSearchRetrieval( GlobalSearchProvider
 * globalSearchProvider, int status) {
 * PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchRetrieval");
 * TestLog.info(mainClassName + " " + "onGlobalSearchRetrieval "); try {
 * gsResult = globalSearchProvider.getSearchResultList(); } catch
 * (GlobalSearchException e) { TestLog.info(mainClassName + " " +
 * "GlobalSearchException : while getting results" + e.getMessageId()); } if
 * (gsResult != null && gsResult.size() > 0) {
 * 
 * TestLog.info(mainClassName + " " + " Global search result " +
 * gsResult.size()); for (int i = 0; i < gsResult.size(); i++) { gsResultsOne =
 * (SearchResultItem) gsResult.elementAt(i); TestLog.info(mainClassName + " " +
 * "CurrentIndex: " + gsResult.getCurrentIndex());
 * pPMHelper1.printGlobalSearchResult(gsResultsOne); sourceOfResults =
 * gsResultsOne.getContent().getSource(); TestLog.info(mainClassName + " " +
 * "sourceOfResults: " + sourceOfResults); try { gsResultsOne =
 * (SearchResultItem) gsResult.elementAt(i); Content content = (Content)
 * gsResultsOne.getContent(); TestLog.info(mainClassName + " " +
 * ":onGlobalSearchRetrieval (): Content Source: " + content.getSource()); Event
 * event = (Event) content; EventLocator eventLocator = (EventLocator) event
 * .getEventLocator();
 * 
 * if (event instanceof XTVEvent) { TestLog.info(mainClassName + " " +
 * ":onGlobalSearchRetrieval (): event is XTV event "); } else {
 * TestLog.info(mainClassName + " " +
 * ":onGlobalSearchRetrieval (): event is not XTV event "); continue; }
 * reqTable.clear(); if (eventLocator != null) { // set the Locator
 * reqTable.put(new Integer( PlannerRequestParamType.LOCATOR), eventLocator); //
 * set the target type reqTable.put(new Integer(
 * PlannerRequestParamType.TARGET_TYPE), new
 * Integer(PPMContantFields.LOCAL_PVR));
 * 
 * // set the booking type reqTable.put(new Integer(
 * PlannerRequestParamType.CANCELLATION_TYPE), new Integer(
 * BookingCancellationType.DELETE_ITEM));
 * 
 * // get planner request info from helper class plannerRequestInfo = pPMHelper1
 * .getPlannerRequestInfo( PlannerRequestType.CANCEL_BOOKING, reqTable);
 * 
 * // get planner request from helper class plannerRequest = pPMHelper1
 * .getPlannerRequestInstance( this, plannerRequestInfo); plannerRequest.send();
 * stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK); } else { TestLog
 * .info(mainClassName + " " +
 * " onGlobalSearchRetrieval() : event locator is null "); } } catch (Exception
 * e) { TestLog.info(mainClassName + " " +
 * " onGlobalSearchRetrieval() : Exception ");
 * PPMHelper1.PrintException(e,mainClassName);
 * 
 * }
 * 
 * 
 * 
 * } }
 * 
 * }
 * 
 * public void onGlobalSearchStart( GlobalSearchProvider globalSearchProvider,
 * int status) { PPMHelper1.printGlobalSearchStatus(status,
 * "onGlobalSearchStart"); TestLog.info(mainClassName + " " +
 * "onGlobalSearchStart ");
 * 
 * if (status == SearchStatus.COMPLETED) { Retrieve first page. retrieveStatus =
 * pPMHelper1.getPage( PPMContantFields.PAGE_SIZE,
 * RetrievalDirection.FIRST_PAGE, globalSearchProvider);
 * TestLog.info(" :onGlobalSearchStart() retrievalSucess " + retrieveStatus); if
 * (retrieveStatus) { stall(PPMContantFields.GSA_WIATING_TIME); } else {
 * stall(PPMContantFields.CLEAR_WAITING_TIME); } } }
 * 
 * public void onGlobalSearchStop( GlobalSearchProvider globalSearchProvider,
 * int status) { PPMHelper1.printGlobalSearchStatus(status,
 * "onGlobalSearchStop"); TestLog.info(mainClassName + " " +
 * "onGlobalSearchStop "); }
 * 
 * }
 */