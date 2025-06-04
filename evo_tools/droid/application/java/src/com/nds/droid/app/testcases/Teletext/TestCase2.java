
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
 *  File Name           	:  TestCase2.java
 *  Description			:  Teletext disable
 *  Author              	:  BabuG
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Teletext;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.ControlException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.TeletextStatusListener;

 
public class TestCase2 extends TestCase {

	private TestCaseParam tcp = null;
	
	SystemManager teletext = null;

	TeletextStatusCoreListener teletextListener = null;
	
	boolean status = false;

	public boolean init(String SequenceId, TestCaseParam param) {
		
		TestLog.info("Entering TestCase2: init ");

		teletext = SystemManager.getInstance();		

		teletext.registerTeletextMagazineStatusListener(teletextListener = new TeletextStatusCoreListener());

		status = true;

		return status;
    }

	public void execute() {

		TestLog.info("Entering TestCase2: execute ");

		if (status == true)
		{
		
		try {
				TestLog.info("Disabling Teletext");
				teletext.getTeletextControl().enableDisplayTeletext(false);	
				
				TestLog.info("wait 30 seconds");
				stall(30000);

			}catch(ControlException e) {			
				TestLog.info("ControlException: "+e.getMessage());
				status = false;
			}
		}
	}

	public class TeletextStatusCoreListener implements TeletextStatusListener {

		public void teletextStatus(int teletextMagazineState) {

			TestLog.info("Got Teletext Magazine State : "+teletextMagazineState);

			if (teletextMagazineState == teletext.TTEXT_MAGAZINE_STOPPED)
			{
				TestLog.info("teletext magazine STOPPED");
				status =true;
			}
			else
			{
				TestLog.info("teletext magazine is not STOPPED");
				status =false;
			}
		}
	}
        
	 
	public void unInit() {

		TestLog.info("Entering TestCase2: unInit");

		SystemManager.getInstance().deRegisterTeletextMagazineStatusListener(teletextListener);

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



