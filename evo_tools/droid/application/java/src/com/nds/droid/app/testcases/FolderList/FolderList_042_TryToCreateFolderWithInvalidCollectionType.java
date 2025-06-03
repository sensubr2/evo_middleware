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
 *  File Name           	:  FolderList_042_TryToCreateFolderWithInvalidCollectionType.java
 *  Description				:  Create folder with invalid collection type
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentCollectionException;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;

/**
 * [Steps]-
 * 1. Get an instance of content collection factory
 * 2. Get an instance of content collection property
 * 3. then try to create content collection with invalid collection type - 5    
 */

public class FolderList_042_TryToCreateFolderWithInvalidCollectionType extends TestCase{

	boolean status;
	TestCaseParam tcp;
    ContentCollectionFactory ccFactory;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    String folderName = new String("Tc42");
    int invalidCollectionType = 5;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_042_TryToCreateFolderWithInvalidCollectionType Inside init");
		tcp = param;
		ccFactory = ContentCollectionFactory.getInstance();
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
	
		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_042_TryToCreateFolderWithInvalidCollectionType Inside execute");
		try {
			ccProperty.setProperty(ContentCollectionPropertyType.NAME, folderName);
			/* Try to create folder with invalid collection type */
			ccFolder = ccFactory.createContentCollection(invalidCollectionType, ccProperty);
			
			if ((ccFolder != null) && (ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER == ccFolder.getType())) {
				TestLog.info("Tc42 folder is been created");
				
			}
			
		} catch (IllegalArgumentException e){
			FolderListSuite.printErrorMessage(e);
			status = true;
		} catch (ContentCollectionException e){
			FolderListSuite.printErrorMessage(e);
		} 
		
	}

	public void unInit() {
		TestLog.info("FolderList_042_TryToCreateFolderWithInvalidCollectionType Inside uninit");
		if(status) {
			TestLog.info("FolderList_042_TryToCreateFolderWithInvalidCollectionType PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_042_TryToCreateFolderWithInvalidCollectionType FAIL");
			setResult(FAIL);
		}
		
	}
}
