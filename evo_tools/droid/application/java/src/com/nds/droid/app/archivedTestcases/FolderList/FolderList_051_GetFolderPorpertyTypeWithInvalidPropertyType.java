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
 *  File Name           	:  FolderList_051_GetFolderPorpertyTypeWithInvalidPropertyType.java
 *  Description				:  Set creation time folder property with value boolean
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionProperty;

/**
 * [Steps]-
 * 1. Get an instance of content collection property
 * 2. then try to get property with invalid property type    
 */
public class FolderList_051_GetFolderPorpertyTypeWithInvalidPropertyType extends TestCase {
	boolean status;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    int invalidPropType = 5;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_051_GetFolderPorpertyTypeWithInvalidPropertyType Inside init");
		tcp = param;
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
	
		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_051_GetFolderPorpertyTypeWithInvalidPropertyType Inside execute");
		try {
			/* Passing Invalid property type */
			ccProperty.getProperty(invalidPropType);
			
		} catch (IllegalArgumentException e){
			FolderListSuite.printErrorMessage(e);
			status = true;
		}
		
	}

	public void unInit() {
		TestLog.info("FolderList_051_GetFolderPorpertyTypeWithInvalidPropertyType Inside uninit");
		if(status) {
			TestLog.info("FolderList_051_GetFolderPorpertyTypeWithInvalidPropertyType PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_051_GetFolderPorpertyTypeWithInvalidPropertyType FAIL");
			setResult(FAIL);
		}
		
	}

}
