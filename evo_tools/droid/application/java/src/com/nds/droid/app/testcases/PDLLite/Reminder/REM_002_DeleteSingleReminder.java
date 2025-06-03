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
 * 	 Project Name   	:	 PDLLite         
 * 	 Task/Module Name 	:	 Reminder
 * 	 File Name			:	 REM_002_DeleteSingleReminder.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 March 13, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.PDLLite.Reminder;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.testcases.PDLLite.PDLLiteConstantFields;
import com.nds.droid.app.testcases.PDLLite.PDLLiteHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerManager;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerParam.BookingCancellationType;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;

public class REM_002_DeleteSingleReminder extends TestCase implements PlannerEventListener, PlannerRequestListener, GlobalSearchListener {

	private String TN = "REM_002_DeleteSingleReminder, ";
	
	private SearchResultItem gsResults;
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManager;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResultList;
	
	private PlannerManager plannerManager;
	private PDLLiteHelper pDLLiteHelper;
	private Hashtable reqTable;
	private PlannerRequest plannerRequest;
	private PlannerRequestInfo plannerRequestInfo;
	private Event event;
	
	private EventLocator gsEventLocator;
	
	private boolean searchCompleteSuccess;
	private boolean nonZeroResultCountSuccess;
	private boolean retrievePageSuccess;
	private boolean eventDeletedSucess;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;
		TestLog.info(TN + "init, start");
		
		performSearch();
		
		status = true;
		
		TestLog.info(TN + "init, end");
		return status;
	}
	
	public void execute() {
		TestLog.info(TN + "execute, start");
		
		performPlannerRequestCancle();
		
		TestLog.info(TN + "execute, end");
	}

	public void unInit() {
		TestLog.info(TN + "unInit, start");
		
		cleanUp();
		
		validation();
		
		TestLog.info(TN + "unInit, end");		
	}
	
	private void performSearch() {
		TestLog.info(TN + "performSearch, start");
		try {
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();

			ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
			int[] origins = new int[1];
			DVRFilter[] dvrFilterArray = new DVRFilter[1];

			originFilters[0] = ContentOriginFilter
					.getContentOriginFilter(SourceType.RECORDED);
			origins[0] = ContentOriginType.LOCAL;
			originFilters[0].setOrigin(origins);

			dvrFilterArray[0] = DVRFilter.getDVRFilter();
			dvrFilterArray[0]
					.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_REMINDER);
			dvrFilterArray[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_REMINDED_MASK
							| ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_REMINDER_MASK);

			gsFilter.setContentOriginFilters(originFilters);
			gsFilter.setDVRFilters(dvrFilterArray);
			gsFilter
					.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);
			gsFilter.setSource(SourceType.ALL);
			gsFilter.setSearchLanguage("eng");
			gsFilter.setTimeLimit(PDLLiteConstantFields.WAIT_TIME_3_SEC);
			gsFilter.setMaxResults(10);
			gsFilter.setThreshold(5);

			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);

			TestLog.info(TN + "performSearch, startSearch called");
			gsProvider.startSearch();

			stall(PDLLiteConstantFields.WAIT_TIME_20_SEC);
		} catch (GlobalSearchException e) {
			TestLog
					.info(TN
							+ "performSearch, GlobalSearchException while starting search: "
							+ e.getMessage());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.info(TN + "performSearch, IllegalArgumentException: "
					+ e.getMessage());
			e.printStackTrace();
		}

		TestLog.info(TN + "performSearch, end");
	}


	public void onPlannerEvent(PlannerEvent event) {
		TestLog.info(TN + "onPlannerEvent, start");

		TestLog.info(TN + "onPlannerEvent, end");
	}

	
	public void onPlannerResponse(PlannerResponseEvent event) {
		TestLog.info(TN + "onPlannerResponse, start");

		TestLog.info(TN + "onPlannerResponse, getRequestStatus: "
				+ event.getRequestStatus());
		TestLog.info(TN + "onPlannerResponse, getRequestType: "
				+ event.getPlannerRequest().getRequestInfo().getRequestType());

		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(TN + "onPlannerResponse, Booking is success");			

			TestLog.info(TN + "onPlannerResponse, performSearch called");
			performSearch();
			
			 boolean isDestroyed = pDLLiteHelper.destroyPlannerRequest(event
			  .getPlannerRequest()); 
			 TestLog.info(TN +
			  "onPlannerResponse, is planner request destroyed: " +
			  isDestroyed);
			 
		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			TestLog.info(TN + "onPlannerResponse, cancle booking is success");
			eventDeletedSucess = true;
			boolean isDestroyed = pDLLiteHelper.destroyPlannerRequest(event
					.getPlannerRequest());
			TestLog.info(TN
					+ "onPlannerResponse, is planner request destroyed: "
					+ isDestroyed);
			
			//resting the wait time to zero
			stall(PDLLiteConstantFields.WAIT_TIME_0_SEC);

		} else if (event.getRequestStatus() == PlannerRequestStatus.FAILED
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {

			TestLog.info(TN + "onPlannerResponse, Booking Failed");

			boolean isDestroyed = pDLLiteHelper.destroyPlannerRequest(event
					.getPlannerRequest());
			TestLog.info(TN
					+ "onPlannerResponse, is planner request destroyed: "
					+ isDestroyed);
		} else {
			TestLog.info(TN + "onPlannerResponse, Booking is failed");
		}

		TestLog.info(TN + "onPlannerResponse, end");
	}

	
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(TN + "onGlobalSearchClose, start status: " + status);

	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(TN + "onGlobalSearchError, start status: " + status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(TN + "onGlobalSearchExpand, start status: " + status);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info(TN + "onGlobalSearchRetrieval start, status: " + status);
		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog
					.info(TN
							+ "onGlobalSearchRetrieval, GlobalSearchException while getSearchResultList : "
							+ e.getMessageId());
		}
		TestLog.info(TN + "onGlobalSearchRetrieval, gsResultList.size: "
				+ gsResultList.size());
		if ((gsResultList != null) && (gsResultList.size() > 0)) {
			retrievePageSuccess = true;

			for (int i = 0; i < gsResultList.size(); i++) {
				gsResults = (SearchResultItem) gsResultList.elementAt(i);

				printSearchResult(gsResults);					
			}
			
			// reseting wait time to zero
			stall(PDLLiteConstantFields.WAIT_TIME_0_SEC);
		}
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchStart start status: " + status);

		if (status == SearchStatus.COMPLETED) {
			TestLog.info(TN + "onGlobalSearchStart: Search COMPLETED");
			searchCompleteSuccess = true;

			try {
				int totalResultCount = 0;
				totalResultCount = globalSearchProvider.getResultCount();
				TestLog
						.info(TN
								+ "onGlobalSearchStart: globalSearchProvider, totalResultCount: "
								+ totalResultCount);

				if (totalResultCount > 0) {
					nonZeroResultCountSuccess = true;

					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(PDLLiteConstantFields.PAGE_SIZE_5);
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					globalSearchProvider.retrievePage(retrievalConfig);
					
				} else {
					TestLog
							.info(TN
									+ "onGlobalSearchStart: globalSearchProvider, ZERO result count: "
									+ totalResultCount);
					
				}
			} catch (GlobalSearchException e) {
				TestLog
						.info(TN
								+ "onGlobalSearchStart: GlobalSearchException : while getResultCount/retrievePage: "
								+ e.getMessageId() + " message "
								+ e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				TestLog
						.info(TN
								+ "onGlobalSearchStart: IllegalArgumentException : while retrievePage "
								+ e.getMessage());
			}
		}
		TestLog.info(TN + "onGlobalSearchStart end");
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(TN + "onGlobalSearchStop, start status: " + status);
	}
	
	private void printSearchResult(SearchResultItem gsResult) {

		TestLog.info(TN + "printSearchResult, start");

		if (gsResult != null) {

			Content content = gsResult.getContent();
			if (content != null) {
				TestLog.info(TN + "printSearchResult, content.getSource: "
						+ content.getSource());

				switch (content.getSource()) {

				case ContentSourceType.TYPE_RECORDED:
					event = (Event) content;
					
					gsEventLocator = (EventLocator) event.getEventLocator();

					TestLog.info(TN + "printSearchResult, event name: "
							+ event.getEventName());
					TestLog.info(TN + "printSearchResult, event starttime: "
							+ event.getEventStartTime());
					TestLog.info(TN + "printSearchResult, event duration: "
							+ event.getEventDuration());
					TestLog.info(TN + "printSearchResult, gsEventLocator: "
							+ gsEventLocator);

					break;

				default:
					TestLog.info(TN + "printSearchResult, "
							+ "Invalid ContentSourceType");
					break;
				}
			}
		} else {
			TestLog.info(TN + "printSearchResult, " + "gsResult is null");
		}
		TestLog.info(TN + "printSearchResult, end");
	}

	private void performPlannerRequestCancle(){
		reqTable = new Hashtable();

		TestLog.info(TN + "performPlannerRequestCancle, start");
		
		if (gsEventLocator != null) {
			
			// set the Locator
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					gsEventLocator);
			
			reqTable.put(new Integer(
					PlannerRequestParamType.DVB_EVENT_INFORMATION),
					(DVBEvent) event);
			
			// set the target type
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer((PlannerParam.TargetType.LOCAL_PVR)));
			
			// set the booking type
			reqTable.put(new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
					new Integer(BookingCancellationType.DELETE_ITEM));
			
			plannerRequestInfo = plannerManager
					.createPlannerRequestInfo(PlannerRequestType.CANCEL_BOOKING);
			TestLog.info(TN + "performPlannerRequestCancle, created PlannerRequestInfo");

			plannerRequestInfo.setRequestParams(reqTable);
			
			try {
				plannerRequest = plannerManager
						.createPlannerRequest(plannerRequestInfo);
				TestLog.info(TN + "performPlannerRequestCancle, created PlannerRequest");

				plannerRequest.registerPlannerRequestListener(this);

				TestLog.info(TN + "performPlannerRequestCancle, plannerRequest.send called");

				plannerRequest.send();
				stall(PDLLiteConstantFields.WAIT_TIME_20_SEC);

			} catch (PlannerException e1) {
				TestLog
						.info(TN
								+ "performPlannerRequestCancle, PlannerException for createPlannerRequest/plannerRequest.send: "
								+ e1.getMessage());
				e1.printStackTrace();
			} catch (Exception e){
				TestLog
				.info(TN
						+ "performPlannerRequestCancle, Exception : "
						+ e.getMessage());
				e.printStackTrace();
			}
			
		} else {
			TestLog.info(TN + "performPlannerRequestCancle, event locator is null ");
		}
		
		TestLog.info(TN + "performPlannerRequestCancle, end");
	}

	private void cleanUp(){
		TestLog.info(TN + "cleanUp, start");

		try {
			gsProvider.dispose();
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "cleanUp, GlobalSearchException for gsProvider.dispose: "
					+ e.getMessage());
			e.printStackTrace();
		}

		plannerRequestInfo = null;
		reqTable = null;
		pDLLiteHelper = null;

		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;

		System.gc();
		
		TestLog.info(TN + "cleanUp, end");
	}
	
	private void validation(){
		TestLog.info(TN + "validation, start");
		
		TestLog.info(TN + "validation, searchCompleteSuccess: "
				+ searchCompleteSuccess);
		TestLog.info(TN + "validation, nonZeroResultCountSuccess: "
				+ nonZeroResultCountSuccess);
		TestLog
				.info(TN + "validation, retrievePageSuccess: "
						+ retrievePageSuccess);
		TestLog.info(TN + "validation, eventDeletedSucess: "
				+ eventDeletedSucess);
		
		if (searchCompleteSuccess && nonZeroResultCountSuccess
				&& retrievePageSuccess && eventDeletedSucess) {
			TestLog.info(TN + "validation, Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(TN + "validation, Test case FAIL");
			setResult(FAIL);
		}
		
		TestLog.info(TN + "validation, end");
	}

}