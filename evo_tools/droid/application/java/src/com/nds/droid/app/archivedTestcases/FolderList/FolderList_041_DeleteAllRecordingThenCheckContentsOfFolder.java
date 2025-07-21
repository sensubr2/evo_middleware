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
 *  File Name           	:  FolderList_041_DeleteAllRecordingThenCheckContentsOfFolder.java
 *  Description				:  Adding same xtv event to two folders
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.app.helper.RecordHelper;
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
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;

/**
 * [Steps]-
 * 1. Get an iterator of content collection list
 * 2. Get a non empty folder 
 * 3. then delete all xtv events and check if folder is still non empty    
 */
public class FolderList_041_DeleteAllRecordingThenCheckContentsOfFolder extends TestCase{

	private ContentCollectionBrowser ccBrowser;
	private ContentCollectionFilter ccFilter;
	private SortCriteria sortCriteria;
	private ContentIterator cIterator;
	private ContentCollection ccFolder;
	private ContentCollection ccFolder1;
	private ContentCollectionProperty folder1Prop;
	private XTVEvent xtvEvent;
	private boolean status;
	private ContentIterator contentIterator;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_041_DeleteAllRecordingThenCheckContentsOfFolder init() start");
		
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}

	public void execute() {
		TestLog.info("FolderList_041_DeleteAllRecordingThenCheckContentsOfFolder execute() start");
		
		RecordHelper recordHelper = null;
		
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
				break;
			}
		}

		folder1Prop = ccFolder1.getCollectionProperty();

		TestLog.info("Name of the folder : " + folder1Prop.getProperty(ContentCollectionPropertyType.NAME));
		TestLog.info("is folder empty? before deletion: " + ccFolder1.isEmpty());

		/* Delete all recordings */
		recordHelper = new RecordHelper();			
		try {
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			FolderListSuite.printErrorMessage(e);
		} catch (BookingException e) {
			FolderListSuite.printErrorMessage(e);
		}
		
		TestLog.info("is folder empty? after deletion " + ccFolder1.isEmpty());
		status = ccFolder1.isEmpty();
	}

	public void unInit() {
		TestLog.info("FolderList_041_DeleteAllRecordingThenCheckContentsOfFolder unInit() start");
		
		folder1Prop = null;
		ccFolder1 = null;
		xtvEvent = null;
		contentIterator = null;

		if (status) {
			TestLog.info("FolderList_041_DeleteAllRecordingThenCheckContentsOfFolder PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_041_DeleteAllRecordingThenCheckContentsOfFolder FAIL");
			setResult(FAIL);
		}
	}


}
