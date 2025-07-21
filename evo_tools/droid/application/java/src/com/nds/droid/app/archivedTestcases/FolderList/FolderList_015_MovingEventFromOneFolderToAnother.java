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
 *  File Name           	:  FolderList_015_MovingEventFromOneFolderToAnother.java
 *  Description				:  Moving an event from one folder to another
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionException;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.content.management.Folder;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;

/**
 * Moving an event from one folder to another
 * Steps:
 * 1. Get two folders, 
 * 2. Get an event list and an event to be added to folder
 * 3. Add an event to folder, then move it to second folder
 */
public class FolderList_015_MovingEventFromOneFolderToAnother extends TestCase {

	ContentCollectionProperty ccProperty1;
	ContentCollectionProperty ccProperty2;
	ContentCollectionBrowser ccBrowser;
	ContentCollectionFilter ccFilter;
	ContentCollection ccFolder1;
	ContentCollection ccFolder2;
	ContentIterator cIterator;
    SortCriteria sortCriteria;
	XTVEvent xtvEvent;
	boolean status;
	XTVEventFilter eventFilter;
	XTVEventList eventList;
	ContentIterator contentIterator;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_015_MovingEventFromOneFolderToAnother init() start");

		ccProperty1 = ContentCollectionProperty.getContentCollectionProperty();
		ccProperty2 = ContentCollectionProperty.getContentCollectionProperty();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}

	public void execute() {
		boolean addStatus = false;
		boolean remStatus = false;
		boolean folderStatus = false;
		
		TestLog.info("FolderList_015_MovingEventFromOneFolderToAnother execute() start");

		/* Get the list of ContentCollections */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			if(!folderStatus) {
				folderStatus = true;
				ccFolder1 = (ContentCollection) cIterator.next();
				ccProperty1 = ccFolder1.getCollectionProperty();
				TestLog.info("Folder1 Name: " + ccProperty1.getProperty(ContentCollectionPropertyType.NAME));
			} else {
				ccFolder2 = (ContentCollection) cIterator.next();
				ccProperty2 = ccFolder2.getCollectionProperty();
				TestLog.info("Folder2 Name: " + ccProperty2.getProperty(ContentCollectionPropertyType.NAME));
				break;
			}
		}
		
		if((ccFolder1 != null) && (ccFolder2 != null)) {
			TestLog.info("checking content in folder1 : " + ccFolder1.isEmpty());
			TestLog.info("checking content in folder1 : " + ccFolder2.isEmpty());
			
			XTVEventList eventList1 = getXTVEvent();

			while (eventList1.hasNext()) {
				xtvEvent = (XTVEvent) eventList1.next();
				TestLog.info("EventName is : " + xtvEvent.getName());

				try {
					addStatus = ccFolder1.add(xtvEvent);
					TestLog.info("Adding an event to folder1");
					break;
				} catch (IllegalArgumentException e) {
					TestLog.info("IllegalArgumentException in add() : "+ e.getMessage());
				}
			}
			if (addStatus) {
				contentIterator = ccFolder1.getIterator();

				while (contentIterator.hasNext()) {
					try {
						xtvEvent = (XTVEvent) contentIterator.next();
						TestLog.info("removing an event from folder1");
						remStatus = ccFolder1.remove(xtvEvent);
					} catch (Exception e) {
						FolderListSuite.printErrorMessage(e);
					}

					try {
						TestLog.info("Adding an event to folder2");
						addStatus = ccFolder2.add(xtvEvent);
					} catch (IllegalArgumentException e) {
						FolderListSuite.printErrorMessage(e);
					}
				}
				if ((ccFolder2.isEmpty() == false) && (remStatus) && addStatus) {
					status = true;
				} else {
					TestLog.info("folder1 empty " + ccFolder1.isEmpty());
					TestLog.info("folder2 empty " + ccFolder2.isEmpty());
					TestLog.info("remStatus " + remStatus);
					TestLog.info("addStatus " + addStatus);
					status = false;
				}
			}
		}
	}

	public XTVEventList getXTVEvent() {
		TestLog.info("FolderList_015_MovingEventFromOneFolderToAnother getXTVEvent() start");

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
		TestLog.info("FolderList_015_MovingEventFromOneFolderToAnother unInit() start");

		ccProperty1 = null;
		ccProperty2 = null;
		ccFolder1 = null;
		ccFolder2 = null;
		xtvEvent = null;
		eventFilter = null;
		eventList = null;
		contentIterator = null;

		if (status) {
			TestLog.info("FolderList_015_MovingEventFromOneFolderToAnother PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_015_MovingEventFromOneFolderToAnother FAIL");
			setResult(FAIL);
		}
	}

}
