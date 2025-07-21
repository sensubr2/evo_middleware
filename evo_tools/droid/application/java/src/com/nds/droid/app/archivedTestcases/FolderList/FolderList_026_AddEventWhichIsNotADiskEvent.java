/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  Folder List
 *  File Name           	:  FolderList_026_AddEventWhichIsNotADiskEvent.java
 *  Description				:  Try to add an event to folder which is nt a disk event.
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.core.content.Content;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;

/**
 * Create new folder. 
 * Steps:
 * 1. Get the service and event list associated to service
 * 2. then get an event from the event list
 * 5. Fetch a folder from the list of content collections
 * 4. try to add an event to the selected folder
 */
public class FolderList_026_AddEventWhichIsNotADiskEvent extends TestCase {

	boolean status;
	boolean initStatus;
	TestCaseParam tcp;
    ContentCollectionFactory ccFactory;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    SortCriteria sortCriteria;
    Content XTVEvent;
    RecordHelper recordHelper;
    ServiceSelector serviceSelector;
    ServiceList serList;
    Service service1;
    DVBEventList eventList1;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_026_AddEventWhichIsNotADiskEvent Inside init");
		tcp = param;
		
		ccFactory = ContentCollectionFactory.getInstance();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
		recordHelper = new RecordHelper();
		try {
			//Get service list
			serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			if((serList != null) && (!serList.isEmpty())) {
				service1 = (Service) serList.elementAt(0);
				initStatus = true;
			} else {
				TestLog.info("Invalid service list");
			}
		} catch (NoSuchElementException e) {
			FolderListSuite.printErrorMessage(e);
		
		}
	
		return initStatus;
	}
	
	public void execute() {
		int maxEvent = 20;
		Event eventToBeAdded = null;
		
		TestLog.info("FolderList_026_AddEventWhichIsNotADiskEvent Inside execute");
		
		/* Get event list of the service */
		DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
		try {
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			TestLog.info("Evet filter start time is set ");
		} catch (InvalidParameterException e1) {
			FolderListSuite.printErrorMessage(e1);
		}			
		try {
			eventFilter.setEventFilterMaxEvent(maxEvent);
			TestLog.info("event filter max event is set ");
		} catch (InvalidParameterException e1) {
			FolderListSuite.printErrorMessage(e1);
		}
		try {
			eventList1 = (DVBEventList) service1.getServiceEventList(eventFilter);
			TestLog.info("getServiceEventList ");
		} catch (InvalidServiceException e1) {
			FolderListSuite.printErrorMessage(e1);
		} catch (InvalidEventFilterException e1) {
			FolderListSuite.printErrorMessage(e1);
		}
		
		//Get an evnt to be added to folder
		if(!eventList1.isEmpty()) {
			TestLog.info("eventList is not empty ");
			try {
				eventToBeAdded = (Event) eventList1.elementAt(0);
				TestLog.info("event.name " + eventToBeAdded.getEventName());
			} catch (NoSuchElementException e) {
				FolderListSuite.printErrorMessage(e);
			}
		}
		
		/* Reset the filter to get again list of folders */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_NAME);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_DESCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			TestLog.info("Folder Name :" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			break;
		}
		
		if (ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER == ccFolder.getType()) {
			TestLog.info("Got the folder");
			try {
				ccFolder.add(eventToBeAdded);
				TestLog.info("Return status of add: "+ status);
			} catch (UnsupportedOperationException e) {
				FolderListSuite.printErrorMessage(e);
				
			} catch (IllegalArgumentException e){
				FolderListSuite.printErrorMessage(e);
				status = true;
			}
		}
	}
	
	public void unInit() {
		TestLog.info("FolderList_026_AddEventWhichIsNotADiskEvent Inside uninit");
		
		if(status) {
			TestLog.info("FolderList_026_AddEventWhichIsNotADiskEvent PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_026_AddEventWhichIsNotADiskEvent FAIL");
			setResult(FAIL);
		}	
	}
}
