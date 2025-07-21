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
 *  File Name           	:  FolderList_045_TryToSetFolderPorpertyWithInvalidPropType.java
 *  Description				:  Set folder property with invalid property type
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
 * 2. then try to set property with invalid property type -5    
 */

public class FolderList_045_TryToSetFolderPorpertyWithInvalidPropType extends TestCase {

	boolean status;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    int invalidPropertyType = 5;
    ContentCollection ccFolder;
    String folderName = new String("NotRequired");
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_045_TryToSetFolderPorpertyWithInvalidPropType Inside init");
		tcp = param;
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
	
		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_045_TryToSetFolderPorpertyWithInvalidPropType Inside execute");
		try {
			ccProperty.setProperty(invalidPropertyType, folderName);
			
		} catch (IllegalArgumentException e){
			FolderListSuite.printErrorMessage(e);
			status = true;
		}
		
	}

	public void unInit() {
		TestLog.info("FolderList_045_TryToSetFolderPorpertyWithInvalidPropType Inside uninit");
		if(status) {
			TestLog.info("FolderList_045_TryToSetFolderPorpertyWithInvalidPropType PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_045_TryToSetFolderPorpertyWithInvalidPropType FAIL");
			setResult(FAIL);
		}
		
	}

}
