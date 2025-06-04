package com.nds.droid.app.testcases.MediaShare;

/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   MediaShare
 *  File Name               :   TestCase26.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

import com.nds.core.dlna.DLNABrowseHandler;
import com.nds.core.dlna.DLNAManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* TestCase to get DLNABrowseHandler from DLNAManager */

public class TestCase26 extends TestCase{
	
	private DLNAManager dlnaManager = null;
	
	private DLNABrowseHandler dlnaBrowserHandler = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		TestLog.debug("Inside init");
		
		dlnaManager = DLNAManager.getInstance();
		
		return true;
	}
	
	public void execute() {
		
		TestLog.debug("inside Execute");
		
		TestLog.debug("try to get dlnaBrowserHandler:");
		dlnaBrowserHandler = dlnaManager.getDLNABrowseHandler();
		
		if(dlnaBrowserHandler != null){
			TestLog.debug("TestCase Passed:");
			setResult(PASS);
		}else{
			TestLog.debug("TestCase Failed:");
			setResult(FAIL);
		}
	}

	public void unInit() {
		
		TestLog.debug("inside unInit");
		
		dlnaBrowserHandler = null;
		
		dlnaManager = null;
	}

}
