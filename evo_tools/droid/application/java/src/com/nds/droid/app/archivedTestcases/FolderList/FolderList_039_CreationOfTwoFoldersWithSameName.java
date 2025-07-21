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
 *  File Name           	:  FolderList_039_CreationOfTwoFoldersWithSameName.java
 *  Description				:  Creation of two folders with the same name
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
 * 1. Get an instance of content collection factory and property
 * 2. Create two folders with the same name 
 * 3. Check the behavior, second time creation should nt be allowed   
 */
public class FolderList_039_CreationOfTwoFoldersWithSameName extends TestCase {

	boolean status;
	TestCaseParam tcp;
    ContentCollectionFactory ccFactory;
    ContentCollectionProperty ccProperty;
    ContentCollectionProperty ccProperty1;
    ContentCollection ccFolder;
    ContentCollection ccFolder1;
    private ContentCollectionProperty folder1Prop;
    private ContentCollectionProperty folder2Prop;
    String folderName = new String("SameFolderName");
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_039_CreationOfTwoFoldersWithSameName Inside init");
		tcp = param;
		ccFactory = ContentCollectionFactory.getInstance();
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
		ccProperty1 = ContentCollectionProperty.getContentCollectionProperty();
	
		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_039_CreationOfTwoFoldersWithSameName Inside execute");
		try {
			ccProperty.setProperty(ContentCollectionPropertyType.NAME, folderName);
			ccFolder = ccFactory.createContentCollection(
						ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER, ccProperty);
			
			if (ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER == ccFolder.getType()) {
				folder1Prop = ccFolder.getCollectionProperty();
				TestLog.info("folder is been created with name " + 
								folder1Prop.getProperty(ContentCollectionPropertyType.NAME));
				status = true;
			}
			
		} catch (IllegalArgumentException e){
			FolderListSuite.printErrorMessage(e);
		} catch (ContentCollectionException e){
			FolderListSuite.printErrorMessage(e);
		}
		
		try {
			ccProperty1.setProperty(ContentCollectionPropertyType.NAME, folderName);
			ccFolder1 = ccFactory.createContentCollection(
						ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER, ccProperty1);
			
			if (ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER == ccFolder1.getType()) {
				folder2Prop = ccFolder1.getCollectionProperty();
				TestLog.info("folder is been created with name " + 
								folder2Prop.getProperty(ContentCollectionPropertyType.NAME));
				status = false;
			}
			
		} catch (IllegalArgumentException e){
			FolderListSuite.printErrorMessage(e);
			status = true;
		} catch (ContentCollectionException e){
			FolderListSuite.printErrorMessage(e);
			status = true;
		}
		
	}

	public void unInit() {
		TestLog.info("FolderList_039_CreationOfTwoFoldersWithSameName Inside uninit");
		if(status) {
			TestLog.info("FolderList_039_CreationOfTwoFoldersWithSameName PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_039_CreationOfTwoFoldersWithSameName FAIL");
			setResult(FAIL);
		}
		
	}

}
