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
 *  File Name           	:  FolderList_036_ScenarioToAddMaxNumberOfContentsToFolder.java
 *  Description				:  Scenario to add max number of contents to folder
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;

import com.nds.core.content.Content;
import com.nds.droid.app.helper.RecordHelper;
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
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;

/** 
 * [Steps]-
 * 1. Get xtv event list
 * 2. get one folder from the list
 * 3. then add all xtv events to the folder and check the behavior 
 */
public class FolderList_036_ScenarioToAddMaxNumberOfContentsToFolder extends TestCase {
	boolean status;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    ContentIterator ccIterator;
    SortCriteria sortCriteria;
    Content XTVEvent;
    int event_cnt = 0;
    int loop_cnt = 0;
    int positionOffset = 0;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_036_ScenarioToAddMaxNumberOfContentsToFolder Inside init");
		tcp = param;

		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();
	
		return true;
	}
	
	public void execute() {
		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;
		RecordHelper recordHelper = new RecordHelper();
		
		TestLog.info("FolderList_036_ScenarioToAddMaxNumberOfContentsToFolder Inside execute");
		/* get the xtv event list */
		try {
			xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);
		} catch (InvalidParameterException e1) {
			TestLog.info("InvalidParameterException");
			e1.printStackTrace();
		} catch (BookingException e1) {
			TestLog.info("BookingException");
			e1.printStackTrace();
		}	

		if (null == xtvEventList){
			TestLog.info("[CreateFolderAddAnEvent][execute()] Getting xtv Event List returned NULL ");
		} else {
			TestLog.info("[CreateFolderAddAnEvent][execute()] Got xtv Event List size " + xtvEventList.size());
		}				

		/* Get the list of ContentCollections */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_NAME);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			/* This is to get 3rd element from the list */
			ccFolder = (ContentCollection) cIterator.next();
			ccFolder = (ContentCollection) cIterator.next();
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			TestLog.info("Folder Name: " + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			break;
		}
		
		if (ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER == ccFolder.getType()) {
			TestLog.info("Got the folder now add events to it");
			event_cnt = xtvEventList.size();
			
			TestLog.info("event_cnt: " + event_cnt);

			while(loop_cnt < event_cnt) {
				try {
					/* get an event to be added */
					xtvEvent = (XTVEvent) xtvEventList.elementAt(loop_cnt);
					TestLog.info("Name of event: " + xtvEvent.getName());
					status = ccFolder.add(xtvEvent);
					if(status) {
						loop_cnt++;
						TestLog.info("Added event: new child cnt: " + ccFolder.getChildCount());
						continue;
					} else {
						TestLog.info("Adding an event Failed: loop_cnt: " + loop_cnt);
						break;
					}
					
				} catch(Exception e) {
					FolderListSuite.printErrorMessage(e);
				}
			}
			
			TestLog.info("loop_cnt: " + loop_cnt + "event_cnt: " + event_cnt + "ccFolder.getChildCount(): " + ccFolder.getChildCount());
			
			if((loop_cnt == event_cnt) && (ccFolder.getChildCount() == event_cnt)) {
				TestLog.info("All events are added to folder");
				status = true;
			} else {
				status = false;
			}
		}
	}
	
	public void unInit() {
		TestLog.info("FolderList_036_ScenarioToAddMaxNumberOfContentsToFolder Inside uninit");
		if(status) {
			TestLog.info("FolderList_036_ScenarioToAddMaxNumberOfContentsToFolder PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_036_ScenarioToAddMaxNumberOfContentsToFolder FAIL");
			setResult(FAIL);
		}
		
	}

}
