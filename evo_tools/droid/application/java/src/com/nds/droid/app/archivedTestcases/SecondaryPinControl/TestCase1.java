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
 *  File Name               :   TestCase1.java
 *  Author                  :   Kalyanasundaram G
 *
 *  Description             : Validate the SecondaryPinControl.verifyPassword() interface.
 *                            First set the secondary pin as 1234 with nvram and then call
 *                            "SecondaryPinControl.verifyPassword()" interface with pin 1234 as param.
 *                            If that interface result is false, testcase is failed.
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

public class TestCase1 extends TestCase {

    SecondaryPinControl pinControl = null;
    byte[] userPin = new byte[4];

	public boolean init(String SequenceId, TestCaseParam tcp) {
		
	TestLog.fwLog("Entering Card Less TestCase1: init ");
	
	return true;
    }

	public void execute() {
        boolean verifyStatus = false;
		try {
                this.pinControl = SystemManager.getInstance().getSecondaryPinControl(SecondaryPinControl.STB_PIN);

            if(this.pinControl == null)
                throw new PersistentStoreException(PersistentStoreException.NVRAM_GET_FAILED,
                            "Persistantstore Get failed");
            
                this.userPin[0] = '1';
                this.userPin[1] = '2';
                this.userPin[2] = '3';
                this.userPin[3] = '4';
                

                this.pinControl.setPassword(this.userPin);
                
                verifyStatus = this.pinControl.verifyPassword(this.userPin);


                if(verifyStatus == false)
                {
                    setResult(FAIL);
                }    
                else
                {    
                    this.userPin[0] = '0';
                    this.userPin[1] = '0';
                    this.userPin[2] = '0';
                    this.userPin[3] = '0';
                    
                    verifyStatus = this.pinControl.verifyPassword(this.userPin);

                    if(verifyStatus == true)
                    {
                        setResult(FAIL);
                    }
                    else
                    {
                        setResult(PASS);
                    }
                }    
		}
        catch (PersistentStoreException e) {
			TestLog.debug("ERR: Persistent Store Error: "+e.getMessage());
            setResult(FAIL);
		} 
	}

	public void unInit() {

		TestLog.fwLog("Entering Card Less TestCase1: unInit");
        
		this.pinControl = null;
        this.userPin = null;
	}
}

