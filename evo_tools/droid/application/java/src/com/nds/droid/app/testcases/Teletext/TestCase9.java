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
     *  File Name           		:  TestCase9.java
     *  Description			:  Teletext  EV_IR_KEY_TTXT_NEXT_SUB_PAGE keycheck
     *  Author              		:  BabuG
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
import com.nds.core.event.*;
     
    public class TestCase9 extends TestCase {

    	private TestCaseParam tcp = null;
	
	SystemManager teletext = null;
	
	boolean status = false;
		

    	public boolean init(String SequenceId, TestCaseParam param) {
    	
    		TestLog.info("Entering TestCase9: init ");
		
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

    		TestLog.info("Entering TestCase9: execute ");

		if(status == true)
		{
    	
    		try {
    				
    				TestLog.info("sendTeletextKey : EV_IR_KEY_TTXT_NEXT_SUB_PAGE");
    				teletext.getTeletextControl().sendTeletextKey(CoreEventCodes.EV_IR_KEY_TTXT_NEXT_SUB_PAGE);
    				
    				TestLog.info("wait 30 seconds");
    				stall(30000);
    			
    				status = true;

    			}catch(ControlException e) {
    				TestLog.info("ControlException: "+e.getMessage());
    				status = false;
    			}
		}
    	}

    	
    	 
    	public void unInit() {

    		TestLog.info("Entering TestCase9: unInit");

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



