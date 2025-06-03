/**
 * **************************************************************************
 * <p/>
 * Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 * <p/>
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 * <p/>
 * The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 * whose prior written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 * ****************************************************************************
 * <p/>
 * Project Name   	:	 EMD
 * Task/Module Name 	:	 PVR
 * File Name			:	 BookDeleteRecordCurrentEvent.java
 * Author				:	 Pratap S
 * Date				:	 July 14, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD.BookRecording;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.app.helper.GSAResultListener;
import com.nds.droid.app.helper.GSASearchHelper;
import com.nds.droid.app.helper.RecordHelper;

import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.globalsearch.*;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.xtvsi.*;
import com.nds.epg.xtvsi.rcm.ConflictException;

/**
 * 1) Get Event list of a Service
 * 2) Get one Future Event To book for Record.
 * 3) Book the Event for record.
 * 4) Get Planner List from GSA.
 * 5) Get the event booked for Record.
 */
public class BookDeleteRecordCurrentEvent extends TestCase {

    private String testcaseName = "BookDeleteRecordCurrentEvent";
    private GSASearchHelper gsaHelper;
    private SortCriteria sortCriteria;

    private Event preEvent;
    private XTVEvent plannerEvent;
    private int initialPlannerList = 0;
    private int plannerListAfterCanecl = 0; 
    
    public boolean init(String sequenceId, TestCaseParam param) {
        log("Enter Init");
        sortCriteria = new SortCriteria();
        sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
        sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

        gsaHelper = new GSASearchHelper();
        retrieveBroadcastEvents();
        stall(50 * 1000);

        log("Exit Init");
        return true;
    }

    private void retrieveBroadcastEvents() {

        int startEventQueryTime = EPGTime.getUTCCurrentTime();
        int endEventQueryTime = EPGTime.getUTCCurrentTime() + (24 * 60 * 60);

        GlobalSearchFilter gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
        int[] origins = new int[]{ContentOriginType.LOCAL};
        ContentOriginFilter[] originFilters = new ContentOriginFilter[]{ContentOriginFilter
                .getContentOriginFilter(SourceType.BROADCAST)};
        originFilters[0].setOrigin(origins);

        gsFilter.setContentOriginFilters(originFilters);
        gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM);
        gsFilter.setResultElementGridItemType(SearchFilter.RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE);
        gsFilter.setStartTime(startEventQueryTime);
        gsFilter.setEndTime(endEventQueryTime);
        gsFilter.setSource(SourceType.BROADCAST);

        try {
            gsFilter.setLocators(configureServiceLocator());
        } catch (InvalidLocatorException e) {
            log("InvalidLocatorException ");
        }
        gsaHelper.startGSASearch(gsFilter, sortCriteria, new gsaSearchListener(
                0), false);
    }

    private ServiceLocator[] configureServiceLocator() {

        log("configureServiceLocator start");
        ServiceFilter serviceFilter = EPGServiceListFilter
                .getEPGServiceListFilter();
        ServiceListFactory serviceListFactory = ServiceListFactory
                .getInstance();
        CompositeServiceFilter compositeServiceFilter = CompositeServiceFilter
                .getCompositeServiceFilter();
        ServiceLocator[] locator = new ServiceLocator[1];
        try {
            serviceFilter.setServiceFilterStartChannelNumber(1);
            serviceFilter.setServiceFilterEndChannelNumber(1000);
            compositeServiceFilter.add(serviceFilter);
            EPGServiceList epgServiceList = serviceListFactory
                    .getEPGServiceList(compositeServiceFilter);

            log("configureServiceLocator" + ", EpgServiceList size = "
                    + epgServiceList.size());
;
            Service service = (Service) epgServiceList.get(0);
            log(" Service Name " + service.getServiceName());
            locator[0] = service.getServiceLocator();
            log(service.getServiceName());

            tuneToChannel(service);

        } catch (InvalidParameterException e) {

            log("init" + ", IllegalArgumentException is occured !!!!!"
                    + e.getMessageId());

        } catch (ObjectNotCreatedException e) {

            log("init" + ", ObjectNotCreatedException is occured !!!!!"
                    + e.getMessage());

        } catch (InvalidServiceException e) {

            log("init" + ", InvalidServiceException is occured !!!!!"
                    + e.getMessageId());

        }
        log("configureServiceLocator ends");
        return locator;
    }

    private void tuneToChannel(Service service) {

        try {
            StreamManager.getInstance().tune(
                    service.getServiceLocator(), true);
        } catch (com.nds.epg.appbase.InvalidLocatorException e) {
            e.printStackTrace();
            log("tuneToChannel:: InvalidLocatorException " + e.getMessageId());
        } catch (StreamException e) {
            e.printStackTrace();
            log("tuneToChannel:: Streamexception " + e.getMessageId());
        }
    }

    private class gsaSearchListener implements GSAResultListener {
        private int SEARCH_TYPE_GRID = 0;
        private int searchType;

        public gsaSearchListener(int type) {
            this.searchType = type;
        }

        public void onGSACallback(GlobalSearchResultList list) {

            if (searchType == SEARCH_TYPE_GRID) {
                // SERVICE EVENT LIST GSA SEARCH PROCESSING
                SearchResultGridItem resultItem = null;
                log(" onGSACallback " + list.size());
                if (list.size() > 0) {
                    while (list.hasNext()) {
                        resultItem = (SearchResultGridItem) list.next();
                        if (resultItem != null) {
                            SearchResultGridItem gridItem = resultItem;                            
                            // get the service from grid item
                            Service service = gridItem.getGridItem();
                            try {
                                log("service Name  = " + service.getServiceName()
                                        + " Service type "
                                        + service.getServiceType());

                            } catch (InvalidServiceException e) {
                                log(" onGSACallback :: InvalidServiceException " + e.getMessageId());
                            }
                            
                            log(" onGSACallback :: preServiceTYpe" + service.getServiceType());
                            // get the event list in iterator of the service
                            ContentIterator contentIterator = gridItem
                                    .getGridItemContents();
                            log(" onGSACallback :: contentIterator :: " + contentIterator);
                            Event event = (Event) contentIterator.next();
                            log(" Event Selected " + event.getEventName());
                            preEvent = event;
                            bookRecord(event);
                            break;
                         }
                    }
                }
			} else {
				// PLANNER GSA SEARCH PROCESSING
				SearchResultItem resultItem = null;
				log(" getPDLAssetsList " + list.size());
				if (list.size() > 0) {
					while (list.hasNext()) {
						resultItem = (SearchResultItem) list.next();
						XTVEvent event = (XTVEvent) resultItem.getContent();
						log("GSAListener ::  Event " + event.getName()
								+ " Resolution "
								+ event.getEventResolutionType());
						plannerEvent = event;
					}
				}
				if (initialPlannerList == 0) {
					initialPlannerList = list.size();
				} else if (plannerListAfterCanecl == 0) {
					plannerListAfterCanecl = list.size();
				}
			}
        }
    }

    private void bookRecord(Event event) {
        try {
            RecordHelper recordHelper = new RecordHelper();
            recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
        } catch (InvalidParameterException e) {
            log("bookRecord:: InvalidParameter " + e.getMessageId());
        } catch (BookingException e) {
            log("bookRecord :: BookingException " + e.getMessageId());
        } catch (ConflictException e) {
            log("bookRecord::  Conflict Exc " + e.getMessageId());
        }
        log(" Booking Done :: Calling Planner List");

        searchPlannerEvent();
    }
    private void cancelRecord() {
    	log("Enter cancelRecord");
        try {
            if (plannerEvent != null) {
                XTVManager xtvMgr = XTVManager.getInstance();
                xtvMgr.cancelXTVEvent(plannerEvent.getEventLocator(),
                        			   	CancelOption.DELETE);
                log("cancelRecord :: Cancel requested to XTVManager");
            } else {
                log("cancelRecord: Event to cancel is null");
            }
        } catch (InvalidParameterException e) {
            e.printStackTrace();
        } catch (BookingException e) {
            e.printStackTrace();
        }
        searchPlannerEvent();
    }

    public void execute() {

        log("  execute ");
        if (preEvent != null && plannerEvent != null) {
        	cancelRecord();
        	stall(5 * 1000);  
        } else {
            log("execute:: PreEvent " + preEvent + " plannerEvent " + plannerEvent);
            setResult(FAIL);
        }
    }


    private void searchPlannerEvent() {
        int sourceType = SourceType.RECORDED;
        int searchField = SearchFields.TITLE;
        String languageCode = "eng";

        GlobalSearchFilter globalSearchFilter = getGSPlannerFilter(sourceType,
                searchField, languageCode);
        DVRFilter dvrFilters[] = new DVRFilter[1];
        dvrFilters[0] = DVRFilter.getDVRFilter();
        dvrFilters[0]
                .setBookingType(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

        globalSearchFilter.setDVRFilters(dvrFilters);
        gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
                new gsaSearchListener(1), true);
    }

    public GlobalSearchFilter getGSPlannerFilter(int sourceType,
                                                 int searchField, String languageCode) {

        GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
                .getGlobalSearchFilter();
        globalSearchFilter.setSource(sourceType);
        // globalSearchFilter.setSearchField(searchField);
        globalSearchFilter.setMaxResults(PPMContantFields.MAX_GSA_RESULTS);
        // globalSearchFilter.setSearchLanguage(languageCode);
        globalSearchFilter.setThreshold(PPMContantFields.GSA_THRESHOLD_LIMIT);

        return globalSearchFilter;

    }


    public void unInit() {
      	System.out.println("initialPlannerList " + initialPlannerList);
    	System.out.println("plannerListAfterCanecl " + plannerListAfterCanecl);
    	if((initialPlannerList-plannerListAfterCanecl) == 1 ){
    		setResult(PASS);
    	}else{
    		setResult(FAIL);
    	}
    }

    private void log(String msg) {

        // System.out.println(msg);
        TestLog.info(testcaseName + " ::  " + msg);
    }
}
