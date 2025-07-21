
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
 *  File Name           	:  TestCase3.java
 * Description			:  Teletext enable/disable check during standby
 *  Author              	:  BabuG
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Teletext;

import com.nds.epg.system.SystemManager;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.system.TeletextStatusListener;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.testapp.TestHarnessController;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.epg.system.TeletextControl;
import com.nds.epg.system.TeletextStatusListener;
import com.nds.epg.system.ControlException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.appbase.InvalidParameterException;
 
public class TestCase3 extends TestCase {

	private TestCaseParam tcp = null;
	
	ServiceSelector serviceSelector = null;
	
	SystemManager teletext =null;

	TeletextStatusCoreListener teletextListener = null;
	
	boolean status = false;

	public boolean init(String SequenceId, TestCaseParam param) {
		
		TestLog.info("Entering TestCase3: init ");
		
		try{
	
			teletext = SystemManager.getInstance();		

			teletext.registerTeletextMagazineStatusListener(teletextListener = new TeletextStatusCoreListener());
				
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

		TestLog.info("Entering TestCase3: execute ");
		if(status == true)
		{
	
		try {

				TestLog.info("Disabling Teletext");
				teletext.getTeletextControl().enableDisplayTeletext(false);
				
				TestLog.info("Setting the box operating mode to standby");
				SystemManager.getInstance().setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
				
				TestLog.info("wait 30 seconds");
				stall(30000);

				status =true;

			}catch(ControlException e) {			
				TestLog.info("ControlException: "+e.getMessage());
				status = false;
			}catch(InvalidParameterException e) {			
				TestLog.info("ControlException: "+e.getMessage());
				status = false;
			}catch(PersistentStoreException e) {			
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

		TestLog.info("Entering TestCase3: unInit");
	
		try{
			
			TestLog.info("Setting the box operating mode to normal");
				SystemManager.getInstance().setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
				
				TestLog.info("wait 30 seconds");
				stall(30000);

				status =true;
				
			}catch(InvalidParameterException e) {			
				TestLog.info("ControlException: "+e.getMessage());
				status = false;
			}catch(PersistentStoreException e) {			
				TestLog.info("ControlException: "+e.getMessage());
				status = false;
			}
		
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
