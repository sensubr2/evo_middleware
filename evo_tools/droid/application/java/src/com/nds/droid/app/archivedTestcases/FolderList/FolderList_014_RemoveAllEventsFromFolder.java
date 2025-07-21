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
 *  Task/Module Name		:  FolderList Part1
 *  File Name           	:  FolderList_014_RemoveAllEventsFromFolder.java
 *  Description				:  Remove all event from folder
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;

/**
 * Remove all events from folder:
 * Steps:
 * 1. Get an empty folder from the list
 * 2. Get xtv event list
 * 3. add all recorded items to folder then 
 * 4. removeAll from the folder and check if it is empty
 */
public class FolderList_014_RemoveAllEventsFromFolder extends TestCase {

	ContentCollectionProperty ccProperty;
	ContentCollection ccFolder;
	ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    SortCriteria sortCriteria;
	XTVEvent xtvEvent;
	boolean status;
	XTVEventFilter eventFilter;
	XTVEventList eventList;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_014_RemoveAllEventsFromFolder init() start");
		
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}

	public void execute() {
		TestLog.info("FolderList_014_RemoveAllEventsFromFolder execute() start");

		/* Get the list of ContentCollections */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			TestLog.info("Folder Name: " + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			if(ccFolder.isEmpty())
				break;
		}

		TestLog.info("checking content in folder : " + ccFolder.isEmpty());
		
		XTVEventList eventList1 = getXTVEvent();

		TestLog.info("EventList.size() 1: " + eventList1.size());
		while (eventList1.hasNext()) {
			xtvEvent = (XTVEvent) eventList1.next();
			TestLog.info("EventDescription is : "+ xtvEvent.getEventDescription());

			try {
				ccFolder.add(xtvEvent);
			} catch (IllegalArgumentException e) {
				FolderListSuite.printErrorMessage(e);
			}
		}
		
		XTVEventList eventList2 = getXTVEvent();
		TestLog.info("EventList.size() 2: " + eventList2.size());

		if (ccFolder.isEmpty()) {
			TestLog.info("After adding recorded items: Folder is still empty, no items added : ");
		} else {
			TestLog.info("Folder is not empty : now remove all events");
			try {
				status = ccFolder.removeAll();
			} catch (Exception e) {
				FolderListSuite.printErrorMessage(e);
			}

			XTVEventList eventList3 = getXTVEvent();
			TestLog.info("EventList.size() 3: " + eventList3.size());
			if (ccFolder.isEmpty()) {
				TestLog.info("After removing al events : folder is empty");
				status = true;
			} else {
				TestLog.info("After removing al events : folder is not empty");
				status = false;
			}
		}
	}

	public XTVEventList getXTVEvent() {
		TestLog.info("FolderList_014_RemoveAllEventsFromFolder getXTVEvent() start");

		eventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();

		eventFilter.setXTVFilterType(XTVFilterType.RECORDED_ON_DISK);

		try {
			/*
			 * get EventList object with the given event filter & sort type
			 * using getXTVEventList() API
			 */
			eventList = (XTVEventList) XTVManager.getInstance()
					.getXTVEventList(eventFilter, XTVSortType.EVENT_NAME);
		} catch (Exception e) {
			FolderListSuite.printErrorMessage(e);
		}

		return eventList;
	}

	public void unInit() {
		TestLog.info("FolderList_014_RemoveAllEventsFromFolder unInit() start");

		ccProperty = null;
		cIterator= null;
		ccFolder = null;

		System.gc();
		
		if (status) {
			TestLog.info("FolderList_014_RemoveAllEventsFromFolder PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_014_RemoveAllEventsFromFolder FAIl");
			setResult(FAIL);
		}
	}

}
