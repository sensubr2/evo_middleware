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
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   SecondaryPinControl
 *  File Name               :   TestCase3.java
 *  Author                  :   Kalyanasundaram G
 *  Description             :   Validate respective secondary pin is enabled/disable.
 *                              This testcase will set the enable status flag as true and 
 *                              againg check with pinControl.isPinControlEnabled(). 
 *                              If it is return true, testcase is passed.
 *****************************************************************************
 */

package com.nds.droid.app.testcases.SecondaryPinControl;

import com.nds.droid.app.helper.FavouriteServicesRemover;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

import java.util.NoSuchElementException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;

import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SecondaryPinControl;

public class TestCase3 extends TestCase {

    SecondaryPinControl pinControl = null;

	public boolean init(String SequenceId, TestCaseParam tcp) {
		
	TestLog.fwLog("Entering Card Less TestCase3: init ");
	
	return true;
    }

	public void execute() {
        boolean verifyStatus = false;
		try {
                this.pinControl = SystemManager.getInstance().getSecondaryPinControl(SecondaryPinControl.STB_PIN);

            if(this.pinControl == null)
                throw new PersistentStoreException(PersistentStoreException.NVRAM_GET_FAILED,
                            "Persistantstore Get failed");
            
                
                this.pinControl.enablePinControl(true);
                
                verifyStatus = this.pinControl.isPinControlEnabled();

                if(verifyStatus == true)
                {
                   
                    this.pinControl.enablePinControl(false);
                    
                    verifyStatus = this.pinControl.isPinControlEnabled();

                    if(verifyStatus == false)
                     {   
                        setResult(PASS);
                     }   
                    else
                    {    
                        setResult(FAIL);
                    }    
                }
                else
                {
                    setResult(FAIL);
                }
		}
        catch (PersistentStoreException e) {
			TestLog.debug("ERR: Persistent Store Error: "+e.getMessage());
            setResult(FAIL);
		} 
	}

	public void unInit() {
		TestLog.fwLog("Entering Card Less TestCase3: unInit");
		this.pinControl = null;
	}
}


