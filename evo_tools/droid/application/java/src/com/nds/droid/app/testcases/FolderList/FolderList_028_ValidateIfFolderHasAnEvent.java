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
 *  File Name           	:  FolderList_028_ValidateIfFolderHasAnEvent.java
 *  Description				:  Validate if folder has an event
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;

import com.nds.core.content.Content;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;

/* TestCase Description - 
 * [Steps]-
 * 1. Get an empty folder from the list
 * 2. get an event from the recorded list 
 * 3. check contains method with the Diskevent as input which is not part of folder 
 */
public class FolderList_028_ValidateIfFolderHasAnEvent extends TestCase {

	private ContentCollectionBrowser ccBrowser;
	private ContentCollectionFilter ccFilter;
	private SortCriteria sortCriteria;
	private ContentIterator cIterator;
	private ContentCollection ccFolder;
	private ContentCollectionProperty ccProperty;
	private Content content;
	private boolean status;
	private DVBEventList eventList = null;
	private EventLocator eventLocator = null;
	private ServiceSelector serviceSelector = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_028_ValidateIfFolderHasAnEvent init() start");

		serviceSelector = new ServiceSelector();
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}

	public void execute() {
		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;
		RecordHelper recordHelper = new RecordHelper();
		
		TestLog.info("FolderList_028_ValidateIfFolderHasAnEvent execute() start");

		/* get the xtv event list */
		try {
			xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);
		} catch (Exception e1) {
			FolderListSuite.printErrorMessage(e1);
		}

		if (null == xtvEventList){
			TestLog.info("[CreateFolderAddAnEvent][execute()] Getting xtv Event List returned NULL ");
		} else {
			TestLog.info("[CreateFolderAddAnEvent][execute()] Got xtv Event List size " + xtvEventList.size());
			try {
				/* Get first element in the list */
				xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
			} catch(NoSuchElementException e) {
				FolderListSuite.printErrorMessage(e);
			}
			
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
				TestLog.info("Folder Name" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
				if(ccFolder.isEmpty())
					break;
			}

			if (ccFolder.contains(xtvEvent)) {
				TestLog.info("Folder Name" + ccProperty.getProperty(ContentCollectionPropertyType.NAME) + "contains the event");
			} else {
				status = true;
				TestLog.info("Folder Doesn't have the specified event");
			}
		}						
	}

	public void unInit() {
		TestLog.info("FolderList_028_ValidateIfFolderHasAnEvent unInit() start");

		ccProperty = null;
		eventList = null;
		eventLocator = null;
		serviceSelector = null;

		if (status) {
			TestLog.info("FolderList_028_ValidateIfFolderHasAnEvent PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_028_ValidateIfFolderHasAnEvent FAIL");
			setResult(FAIL);
		}
	}

}
