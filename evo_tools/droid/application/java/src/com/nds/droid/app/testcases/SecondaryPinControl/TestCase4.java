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
 *  File Name               :   TestCase4.java
 *  Author                  :   Kalyanasundaram G
 *  Description             :   Validate verify passed and secondary item
 *                              reset interface.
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
import com.nds.epg.system.persistentstore.NvramItemType;
import com.nds.epg.system.persistentstore.PersistentStoreManager;


import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SecondaryPinControl;

public class TestCase4 extends TestCase {

    SecondaryPinControl pinControl = null;
    byte[] userPin = new byte[4];

	public boolean init(String SequenceId, TestCaseParam tcp) {
		
	TestLog.fwLog("Entering Card Less TestCase4: init ");
	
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
                    PersistentStoreManager.getInstance().resetSettings(
                            new int[] { NvramItemType.NV_ALL_ITEM });

                    verifyStatus = this.pinControl.isDefaultPassword();

                    if(verifyStatus == false)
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
        catch(InvalidParameterException e)
        {
    		TestLog.debug("ERR: Persistent Store Error: "+e.getMessage());
            setResult(FAIL);            
        }
	}

	public void unInit() {
		TestLog.fwLog("Entering Card Less TestCase4: unInit");
		this.pinControl = null;
	}
}




