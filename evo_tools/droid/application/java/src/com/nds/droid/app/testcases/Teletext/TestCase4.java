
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
 *  Task/Module Name	:  Teletext
 *  File Name           	:  TestCase4.java
 *  Description			:  Teletext  transparency (Opaque) check 
 *  Author              	:  BabuG
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Teletext;

import com.nds.epg.system.SystemManager;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.testapp.TestHarnessController;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.epg.system.TeletextControl;
import com.nds.epg.system.ControlException;
import com.nds.epg.appbase.InvalidParameterException;

 
public class TestCase4 extends TestCase {

	private TestCaseParam tcp = null;
	
	SystemManager teletext = null;
	
	boolean status = false;
	
	static final int transparencylevel = 0xff;

	public boolean init(String SequenceId, TestCaseParam param) {

		TestLog.info("Entering TestCase4: init ");
	
			try {
				teletext = SystemManager.getInstance();
				
				TestLog.info("Enabling Teletext");
				teletext.getTeletextControl().enableDisplayTeletext(true);	
				status = true;
			
			}catch(ControlException e) {
				TestLog.info("ControlException: "+e.getMessage());
				status = false;
			}
				
		return status;
    }

	public void execute() {

		TestLog.info("Entering TestCase4: execute ");

		if(status == true)
		{
	
		try {
				TestLog.info("Transparency : Opaque");
				teletext.getTeletextControl().setTeletextTransparencyLevel(transparencylevel);
				
				TestLog.info("wait 30 seconds");
				stall(30000);
			
				status = true;

			}catch(ControlException e) {
				TestLog.info("ControlException: "+e.getMessage());
				status = false;
			}catch(InvalidParameterException e) {
				TestLog.info("ControlException: "+e.getMessage());
				status = false;
			}
		}
	}

	
	 
	public void unInit() {

		TestLog.info("Entering TestCase4: unInit");

		if(status == true)
		{
			setResult(PASS);
		}
		else
		{
			setResult(FAIL);
		}
	}
}



