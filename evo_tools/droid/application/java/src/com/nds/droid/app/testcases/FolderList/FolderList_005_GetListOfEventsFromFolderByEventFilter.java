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
 *  File Name           	:  FolderList_005_GetEventListFromFolderByEventFilter.java
 *  Description				:  Get the list of folders by setting the Filter with folder name
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;

import com.nds.core.content.Content;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.content.management.Folder;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;

/**
 * Get the list of events from folder with filter set
 * Steps:
 * 1. Get an instance of content collection browser and filter
 * 2. Then set the content collection filter
 * 3. Then get the content iterator from browser to navigate, and get one folder which is 
 *    not empty and break
 * 4. Then set xtv event filter with folder to get xtvEventList of the folder
 */
public class FolderList_005_GetListOfEventsFromFolderByEventFilter extends TestCase {

	boolean status;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    SortCriteria sortCriteria;
    ContentCollection ccFolder;
    Content XTVEvent;
    XTVManager xtvMgr = XTVManager.getInstance();
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_005_GetListOfEventsFromFolderByEventFilter Inside init");
		
		tcp = param;
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();
		
		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_005_GetListOfEventsFromFolderByEventFilter Inside execute");
		
		XTVEvent xtvEvent = null;
		DiskEvent dskEvnt = null;
		int index = 0;
				
		/* Get the folder of which event list to be retrieved */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_DEFAULT);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			try {
				ccFolder = (ContentCollection) cIterator.next();
				ccProperty = ccFolder.getCollectionProperty();
				TestLog.info("Folder Name" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			} catch (NoSuchElementException e1) {
				TestLog.info("NoSuchElementException");
				e1.printStackTrace();
			}
			if(!ccFolder.isEmpty()) {
				TestLog.info("Folder to get Event list" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
				break;
			}
		}
		
		if((ccFolder != null) && (!ccFolder.isEmpty())) {
			/* get the xtv event list */
			try {
				TestLog.info("Get event list with folder set in filter");
				
				XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
				xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
				xEventFilter.setFolder((Folder) ccFolder);
				XTVEventList xEventList1 = (XTVEventList) xtvMgr.getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME);
				if((null != xEventList1) && (xEventList1.size() > 0)) {
					TestLog.info("Got xtv Event List size "  + xEventList1.size());
					xtvEvent = (XTVEvent)xEventList1.elementAt(index);
					dskEvnt = (DiskEvent) xtvEvent;
					
					//This is extra validation to pass the TC 
					if(ccFolder.contains(dskEvnt)) {
						TestLog.info("relevant content is part of the folder" );
						status = true;
					}
				}
			} catch (InvalidParameterException e1) {
				TestLog.info("InvalidParameterException");
				e1.printStackTrace();
			} catch (BookingException e1) {
				TestLog.info("BookingException");
				e1.printStackTrace();
			} catch (IllegalArgumentException e1) {
				TestLog.info("IllegalArgumentException");
				e1.printStackTrace();
			} catch (IndexOutOfBoundsException e1) {
				TestLog.info("IndexOutOfBoundsException");
				e1.printStackTrace();
			}
		}
	}

	public void unInit() {
		TestLog.info("FolderList_005_GetListOfEventsFromFolderByEventFilter Inside uninit");
		System.gc();
		
		if(status) {
			TestLog.info("FolderList_005_GetListOfEventsFromFolderByEventFilter PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_005_GetListOfEventsFromFolderByEventFilter FAIL");
			setResult(FAIL);
		}
	}
}
