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
 *  File Name           	:  FolderList_001_CreateNewFolder.java
 *  Description				:  To create a new folder 
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentCollectionException;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollection;

/**
 * Create new folder. 
 * Steps:
 * 1. Get an instance of ContentCollectionFactory
 * 2. Get an instance of ContentCollectionProperty
 * 3. Then set the property with folderName
 * 4. createContentCollection is used to create the folder with already
 *    set properties.
 */
public class FolderList_001_CreateNewFolder extends TestCase {

	boolean status;
	TestCaseParam tcp;
    ContentCollectionFactory ccFactory;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    String folderName = new String("TestCase1");
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_001_CreateNewFolder Inside init");
		
		tcp = param;
		ccFactory = ContentCollectionFactory.getInstance();
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
	
		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_001_CreateNewFolder Inside execute");
		
		try {
			//Set folder name
			ccProperty.setProperty(ContentCollectionPropertyType.NAME, folderName);
			ccFolder = ccFactory.createContentCollection(
						ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER, ccProperty);
			
			if (ccFolder != null) {
				TestLog.info("folder is been created");
				status = true;
			} else {
				TestLog.info("folder is Null or not created");
			}
		} catch (IllegalArgumentException e){
			FolderListSuite.printErrorMessage(e);
		} catch (ContentCollectionException e){
			FolderListSuite.printErrorMessage(e);
		} 
		
	}

	public void unInit() {
		TestLog.info("FolderList_001_CreateNewFolder Inside uninit");
		
		//Clean up
		ccFactory = null;
		ccProperty = null;
		ccFolder = null;
		
		System.gc();
		
		if(status) {
			TestLog.info("FolderList_001_CreateNewFolder PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_001_CreateNewFolder FAIL");
			setResult(FAIL);
		}
	}
}
