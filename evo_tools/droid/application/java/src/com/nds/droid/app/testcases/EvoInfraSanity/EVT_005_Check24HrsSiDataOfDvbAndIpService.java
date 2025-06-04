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
 * 	 Task/Module Name 	:	 Event list
 * 	 File Name			:	 EVT_005_Check24HrsSiDataOfAService.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Mar 20, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.EvoInfraSanity;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.droid.app.testcases.PDLLite.PDLLiteConstantFields;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.ResultItem;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultGridItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;

/*
 * HE Config: HE should have both DVB and IP service(CMDC server to have events for IP service)
 * 
 * Title: 
 * Check 24 hrs event data for one DVB and one IP service
 * 
 * Steps:
 * 1) Get the epg service list and get one DVB service and one IP service
 * 2) Perform global search for both DVB and IP service with filters start and end time for 24 hrs
 *    
 * Validation:
 * 1) Service list size > 0 and should have one DVB service and one IP service
 * 2) global search should retrieve events of both DVB and IP service
 * 3) 24hrs event data is populated without holes in-between events for both DVB and IP service
 */

public class EVT_005_Check24HrsSiDataOfDvbAndIpService
		extends TestCase implements GlobalSearchListener {

	private String TN = "EVT_005_Check24HrsSiDataOfDvbAndIpService, ";
	
	private ServiceFilter serviceFilter = null;
	private ServiceListFactory serviceListFactory = null;
	private CompositeServiceFilter compositeServiceFilter = null;
	private EPGServiceList epgServiceList = null;
	private ServiceLocator[] serLocator = new ServiceLocator[2];
	
	private SearchResultGridItem gsResults;
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManager;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResultList;

	private int serviceListSize = 0;
	private boolean dvbServiceFound = false;
	private boolean ipServiceFound = false;
	private int dvbServiceIndex = -1;
	private int ipServiceIndex = -1;
	private int dvbServiceEventCount = 0;
	private int ipServiceEventCount = 0;
	private boolean searchCompleteSuccess;
	private int gsResultCount;
	private boolean nonZeroResultCountSuccess;
	private boolean retrieveResultSuccess;
	private boolean searchStopSuccess;
	private boolean searchDisposeSuccess;
	private boolean missMatchOfEventsStartTime = false;


	public boolean init(String sequenceId, TestCaseParam param) {
	
		TestLog.info(TN + "init, start");
		
		int startChannelNumber = 1;
		int endChannelNumber = 1000;		
		
		serviceFilter = EPGServiceListFilter.getEPGServiceListFilter();
		serviceListFactory = ServiceListFactory.getInstance();
		compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		
		try {
			serviceFilter.setServiceFilterStartChannelNumber(startChannelNumber);
			serviceFilter.setServiceFilterEndChannelNumber(endChannelNumber);
			compositeServiceFilter.add(serviceFilter);

			epgServiceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);
			TestLog.info(TN + "setFilterAndGetEventData"
					+ ", epgServiceList size = " + epgServiceList.size());
			serviceListSize = epgServiceList.size();			
			
			// get one DVB service and one IP service from epgServiceList,
			getDvbAndIpServiceIndexes();
			
		} catch (InvalidParameterException e) {
			TestLog.info(TN + "init, InvalidParameterException is occured !!!!! "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {			
			TestLog.info(TN
					+ "init, ObjectNotCreatedException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		} 
		
		// waiting for 3 sec for services list
		stall(EvoInfraConstantFields.WAIT_TIME_3_SEC);		
		
		TestLog.info(TN + "init, end");
		return true;
	}

	public void execute() {
		TestLog.info(TN + "execute, start");
		
		// perfrom search to get 24hrs SI data for both DVB and IP services
		if((dvbServiceFound == true) && (ipServiceFound == true)){
			performSearch();			
		}		
		
		// wait for 10 sec to get all search callbacks
		stall(EvoInfraConstantFields.WAIT_TIME_10_SEC);		
		TestLog.info(TN + "execute, end");
	}
	
	public void unInit() {
		TestLog.info(TN + "unInit, start");
		validation();
		cleanUp();			
		TestLog.info(TN + "unInit, end");
	}

	private void getDvbAndIpServiceIndexes(){
		TestLog.info(TN + "getDvbAndIpServiceIndexes, start");
		TestLog.info(TN + "getDvbAndIpServiceIndexes, epgServiceList.size = " + epgServiceList.size());
		
		byte i = 0;
		for(int serviceIndex = 0; serviceIndex < epgServiceList.size(); serviceIndex++){
			
			Service service = (Service) epgServiceList.get(serviceIndex);
			try {
				TestLog.info(TN + "getDvbAndIpServiceIndexes, service name[" + serviceIndex + "] = " + service.getServiceName() + ", DeliveryType = " + service.getAssociatedDeliveryType());
				
				if(dvbServiceFound == false){
					if(service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE){								
						dvbServiceIndex = serviceIndex;
						dvbServiceFound = true;
						TestLog.info(TN + "getDvbAndIpServiceIndexes, <<< DVB service Found >>>, service name[" + serviceIndex + "] = " + service.getServiceName() + ", dvbServiceIndex = " + dvbServiceIndex);
						
						serLocator[i] = service.getServiceLocator();
						TestLog.info(TN + "getDvbAndIpServiceIndexes, DVB serLocator[" + i + "] = " + serLocator[i]);
						i++;
					}					
				}
			
				if(ipServiceFound == false){
					if(service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_IP){										
						ipServiceIndex = serviceIndex;
						ipServiceFound = true;
						TestLog.info(TN + "getDvbAndIpServiceIndexes, <<< IP service Found >>>, service name[" + serviceIndex + "] = " + service.getServiceName() + ", ipServiceIndex = " + ipServiceIndex);
						
						serLocator[i] = service.getServiceLocator();
						TestLog.info(TN + "getDvbAndIpServiceIndexes, IP serLocator[" + i + "] = " + serLocator[i]);
						i++;						
					}					
				}
			} catch (InvalidServiceException e) {
				TestLog.info(TN + "getDvbAndIpServiceIndexes, InvalidServiceException is occured for DVB service !!!!!"
						+ e.getMessageId());
				e.printStackTrace();
			}
			
			// break the loop if both dvb and ip service found 
			if((dvbServiceFound == true) && (ipServiceFound == true)){
				break;
			}
		}

		TestLog.info(TN + "getDvbAndIpServiceIndexes, end");
	}
	
	private void performSearch() {
		TestLog.info(TN + "performSearch, start");
		int duration = (24 * 60 * 60); // 24 hrs
		
		try {
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();

			ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
			int[] origins = new int[1];

			originFilters[0] = ContentOriginFilter
					.getContentOriginFilter(SourceType.BROADCAST);
			origins[0] = ContentOriginType.LOCAL;
			originFilters[0].setOrigin(origins);

			gsFilter.setContentOriginFilters(originFilters);
			gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM);
			gsFilter.setResultElementGridItemType(SearchFilter.RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE);
			
			TestLog.info(TN + "performSearch, start time = " + EPGTime.getUTCCurrentTime());
			gsFilter.setStartTime(EPGTime.getUTCCurrentTime());
			
			TestLog.info(TN + "performSearch, end time = " + (EPGTime.getUTCCurrentTime() +  duration));
			gsFilter.setEndTime(EPGTime.getUTCCurrentTime() + duration);
			
			gsFilter.setLocators(serLocator);			
			gsFilter.setSource(SourceType.BROADCAST);
			gsFilter.setSearchLanguage("eng");
			gsFilter.setTimeLimit(PDLLiteConstantFields.WAIT_TIME_3_SEC);

			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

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
		} catch (com.nds.core.util.InvalidLocatorException e) {
			TestLog.info(TN + "performSearch, InvalidLocatorException: "
					+ e.getMessage());
			e.printStackTrace();
		}

		TestLog.info(TN + "performSearch, end");
	}


	private void cleanUp(){
		TestLog.info(TN + "cleanUp, start");

		try {
			if(gsProvider != null){
			gsProvider.dispose();
			TestLog.info(TN + "cleanUp, gsProvider.dispose");
			}
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "cleanUp, GlobalSearchException for gsProvider.dispose: "
					+ e.getMessage());
			e.printStackTrace();
		}
		
		if(epgServiceList != null){
			epgServiceList.destroy();
			TestLog.info(TN + "cleanUp, epgServiceList.destroy");
		}

		serviceFilter = null;
		serviceListFactory = null;
		compositeServiceFilter = null;
		epgServiceList = null;
		serLocator = null;
		
		gsResults = null;
		gsFilter = null;
		sortCriteria = null;
		gsManager = null;
		gsProvider = null;
		gsResultList = null;
	
		System.gc();
		
		TestLog.info(TN + "cleanUp, end");
	}

	private void validation(){
		TestLog.info(TN + "validation, start");
		
		TestLog.info(TN + "validation, serviceListSize = " + serviceListSize);
		TestLog.info(TN + "validation, dvbServiceFound = " + dvbServiceFound);
		TestLog.info(TN + "validation, ipServiceFound  = " + ipServiceFound);
		TestLog.info(TN + "validation, searchCompleteSuccess = " + searchCompleteSuccess);
		TestLog.info(TN + "validation, nonZeroResultCountSuccess = " + nonZeroResultCountSuccess);
		TestLog.info(TN + "validation, retrieveResultSuccess = " + retrieveResultSuccess);
		TestLog.info(TN + "validation, searchStopSuccess = " + searchStopSuccess);
		TestLog.info(TN + "validation, searchDisposeSuccess = " + searchDisposeSuccess);
		TestLog.info(TN + "validation, dvbServiceEventCount = " + dvbServiceEventCount);
		TestLog.info(TN + "validation, ipServiceEventCount = " + ipServiceEventCount);
		TestLog.info(TN + "validation, missMatchOfEventsStartTime = " + missMatchOfEventsStartTime);
		
		if((serviceListSize > 0) &&
				(dvbServiceFound == true) &&
				(ipServiceFound == true)  &&
				(searchCompleteSuccess == true) &&
				(nonZeroResultCountSuccess == true) &&
				(retrieveResultSuccess == true) &&
				(searchStopSuccess == true) &&
				(searchDisposeSuccess == true) &&
				(dvbServiceEventCount > 0) &&
				(ipServiceEventCount > 0) &&
				(missMatchOfEventsStartTime == false)){
			TestLog.info(TN + "validation, Test case PASS");
			setResult(PASS);
		}else{
			TestLog.info(TN + "validation, Test case FAIL");
			setResult(FAIL);
		}
		
		TestLog.info(TN + "validation, end");		
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchClose, start status: " + status);
		
		if(status == SearchStatus.DISPOSE_SUCCESS) {
			TestLog.info(TN + "onGlobalSearchClose: Search DISPOSE_SUCCESS");
			searchDisposeSuccess = true;
		}
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchError, start status: " + status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchExpand, start status: " + status);
	}
	
	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(TN + "onGlobalSearchStop, start status: " + status);
		
		if(status == SearchStatus.STOP_SUCCESS) {
			TestLog.info(TN + "onGlobalSearchStop: Search STOP_SUCCESS");
			searchStopSuccess = true;
		}
		
		if(status == SearchStatus.STOP_FAILED) {
			TestLog.info(TN + "onGlobalSearchStop: Search STOP_FAILED");
		}
		
		try {
			TestLog.info(TN + "onGlobalSearchStop, gsProvider.dispose called");
			gsProvider.dispose();					
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "onGlobalSearchStop, GlobalSearchException for gsProvider.dispose = "
					+ e.getMessage());
			e.printStackTrace();
		}
		
		TestLog.info(TN + "onGlobalSearchStop, end");
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchStart start status: " + status);

		if(status == SearchStatus.INITIATED) {
			TestLog.info(TN + "onGlobalSearchStart: Search INITIATED");
		}
		
		if(status == SearchStatus.IN_PROGRESS) {
			TestLog.info(TN + "onGlobalSearchStart: Search IN_PROGRESS");
		}

		if (status == SearchStatus.COMPLETED) {
			TestLog.info(TN + "onGlobalSearchStart: Search COMPLETED");
			searchCompleteSuccess = true;

			try {
				gsResultCount = globalSearchProvider.getResultCount();
				TestLog
						.info(TN
								+ "onGlobalSearchStart: globalSearchProvider, gsResuntCount: "
								+ gsResultCount);

				if (gsResultCount > 0) {
					nonZeroResultCountSuccess = true;

					try {
						gsResultList = globalSearchProvider.getSearchResultList();
					} catch (GlobalSearchException e) {
						TestLog
								.info(TN
										+ "onGlobalSearchStart, GlobalSearchException while getSearchResultList : "
										+ e.getMessageId());
					}
					TestLog.info(TN + "onGlobalSearchStart, gsResultList.size: "
							+ gsResultList.size());
					if ((gsResultList != null) && (gsResultList.size() > 0)) {
						retrieveResultSuccess = true;

						for (int i = 0; i < gsResultList.size(); i++) {
							gsResults = (SearchResultGridItem) gsResultList.elementAt(i);

							verifySiData(gsResults);
						}
					}				
				} else {
					TestLog
							.info(TN
									+ "onGlobalSearchStart: globalSearchProvider, ZERO result count = "
									+ gsResultCount);
					
				}
				
				try {
					TestLog.info(TN + "onGlobalSearchStart, gsProvider.stopSearch called");
					gsProvider.stopSearch();					
				} catch (GlobalSearchException e) {
					TestLog.info(TN
							+ "onGlobalSearchStart, GlobalSearchException for gsProvider.stopSearch = "
							+ e.getMessage());
					e.printStackTrace();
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
	
	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info(TN + "onGlobalSearchRetrieval start, status: " + status);	
	}
	
	private void verifySiData(SearchResultGridItem gsResult) {

		TestLog.info(TN + "verifySiData, start");
		Service service = null;
		Event evtCurr = null;
		Event evtNext = null;
						
		if (gsResult != null) {

			TestLog.info(TN + "verifySiData, result Item type = "  + gsResult.getType());
			if(gsResult.getType() == ResultItem.TYPE_GRID_ITEM){
				service = gsResult.getGridItem();
				
				try {
					TestLog.info(TN + "verifySiData, service name = "  + service.getServiceName() + ", delivery type = " + service.getAssociatedDeliveryType());
					if(service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE){
						TestLog.info(TN + "verifySiData, Events of DVB service ========= ");
						
						ContentIterator contentIterator =  gsResult.getGridItemContents();	
						while(contentIterator.hasNext()){
							evtCurr = (Event) contentIterator.next();					
							
							if(contentIterator.hasNext()){
								evtNext = (Event) contentIterator.next();
								//enable below logs on failure case to debug
	/*							
								TestLog.info(" ");							
								TestLog.info(TN + "verifySiData, evtCurr name = " + evtCurr.getEventName() + ", start time = " + evtCurr.getEventStartTime() + ", duration = " + evtCurr.getEventDuration()/1000 + " sec");
								TestLog.info(TN + "verifySiData, evtCurr start time + duration = " + (evtCurr.getEventStartTime() + evtCurr.getEventDuration() / 1000));
								TestLog.info(TN + "verifySiData, evtNext name = " + evtNext.getEventName() + ", start time = " + evtNext.getEventStartTime());
	*/
								TestLog.info(TN + "verifySiData, evtCurr start time + duration = " + (evtCurr.getEventStartTime() + evtCurr.getEventDuration() / 1000) + ", evtNext start time = " + evtNext.getEventStartTime());

								if ((evtCurr.getEventStartTime() + evtCurr
										.getEventDuration() / 1000) == evtNext
										.getEventStartTime()) {
									
									TestLog.info(TN + "verifySiData, matched evtCurr end time to evtNext start time, dvbServiceEventCount = " + dvbServiceEventCount);
									dvbServiceEventCount++;
								}else{
									TestLog.info(TN + "verifySiData, miss matched evtCurr end time to evtNext start time !!!!! dvbServiceEventCount = " + dvbServiceEventCount);
									missMatchOfEventsStartTime = true;								
								}
							}
						}
						TestLog.info(TN + "verifySiData, dvbServiceEventCount = " + dvbServiceEventCount);
						
					}
					if(service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_IP){
						TestLog.info(TN + "verifySiData, Events of IP service ========= ");
						
						ContentIterator contentIterator =  gsResult.getGridItemContents();	
						while(contentIterator.hasNext()){
							evtCurr = (Event) contentIterator.next();					
							
							if(contentIterator.hasNext()){
								evtNext = (Event) contentIterator.next();
								//enable below logs on failure case to debug
	/*							
								TestLog.info(" ");							
								TestLog.info(TN + "verifySiData, evtCurr name = " + evtCurr.getEventName() + ", start time = " + evtCurr.getEventStartTime() + ", duration = " + evtCurr.getEventDuration()/1000 + " sec");
								TestLog.info(TN + "verifySiData, evtCurr start time + duration = " + (evtCurr.getEventStartTime() + evtCurr.getEventDuration() / 1000));
								TestLog.info(TN + "verifySiData, evtNext name = " + evtNext.getEventName() + ", start time = " + evtNext.getEventStartTime());
	*/
								TestLog.info(TN + "verifySiData, evtCurr start time + duration = " + (evtCurr.getEventStartTime() + evtCurr.getEventDuration() / 1000) + ", evtNext start time = " + evtNext.getEventStartTime());

								if ((evtCurr.getEventStartTime() + evtCurr
										.getEventDuration() / 1000) == evtNext
										.getEventStartTime()) {
									
									TestLog.info(TN + "verifySiData, matched evtCurr end time to evtNext start time, ipServiceEventCount = " + ipServiceEventCount);
									ipServiceEventCount++;
								}else{
									TestLog.info(TN + "verifySiData, miss matched evtCurr end time to evtNext start time !!!!! ipServiceEventCount = " + ipServiceEventCount);
									missMatchOfEventsStartTime = true;								
								}
							}
						}
						TestLog.info(TN + "verifySiData, ipServiceEventCount = " + ipServiceEventCount);
					}				
					
				} catch (InvalidServiceException e) {
					TestLog
					.info(TN
							+ "verifySiData, InvalidServiceException while getServiceName"
							+ e.getMessageId());
					e.printStackTrace();
				}				
			}
		} else {
			TestLog.info(TN + "verifySiData, " + "gsResult is null");
		}
		TestLog.info(TN + "verifySiData, end");
	}

}
