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
 *  File Name           	:  FolderList_035_RemoveAnEventFromFolderThenValidate.java
 *  Description				:  Remove an event from folder then validate
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.xtvsi.XTVEvent;

/** 
 * [Steps]-
 * 1. Get one of the non empty folder 
 * 2. then remove an event from the folder 
 * 3. and validate with contains() method
 */
public class FolderList_035_RemoveAnEventFromFolderThenValidate extends TestCase {

	private ContentCollectionBrowser ccBrowser;
	private ContentCollectionFilter ccFilter;
	private SortCriteria sortCriteria;
	private ContentIterator cIterator;
	private ContentCollection ccFolder;
	private ContentCollection ccFolder1;
	private ContentCollectionProperty folder1Prop;
	private XTVEvent xtvEvent;
	private boolean status;
	private boolean delStatus;
	private ContentIterator contentIterator;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_035_RemoveAnEventFromFolderThenValidate init() start");
		
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}

	public void execute() {
		TestLog.info("FolderList_035_RemoveAnEventFromFolderThenValidate execute() start");
		
		/* Get the list of available folders */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_NAME);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_NONE);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			if(!ccFolder.isEmpty()) {
				ccFolder1 = ccFolder;
				TestLog.info("Got the folder");
				break;
			}
		}

		folder1Prop = ccFolder1.getCollectionProperty();
		TestLog.info("Name of the folder : " + folder1Prop.getProperty(ContentCollectionPropertyType.NAME));

		contentIterator = ccFolder1.getIterator();

		if (contentIterator.hasNext()) {
			xtvEvent = (XTVEvent) contentIterator.next();
			try {
				delStatus = ccFolder1.remove(xtvEvent);
				TestLog.info("remove status: " + delStatus);
			} catch (Exception e) {
				FolderListSuite.printErrorMessage(e);
			}
		}
		if ((ccFolder1.contains(xtvEvent) == false)) {
			status = true;
		} else {
			status = false;
		}
	}

	public void unInit() {
		TestLog.info("FolderList_035_RemoveAnEventFromFolderThenValidate unInit() start");
		
		folder1Prop = null;
		ccFolder1 = null;
		xtvEvent = null;
		contentIterator = null;

		if (status) {
			TestLog.info("FolderList_035_RemoveAnEventFromFolderThenValidate PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_035_RemoveAnEventFromFolderThenValidate FAIL");
			setResult(FAIL);
		}
	}


}
