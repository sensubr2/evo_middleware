/* ***************************************************************************
 *  Created on Feb 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  SampleSuite
 *  File Name           :  TestCase2.java
 *  Author              :  basavantak
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.SampleSuite;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.AudioControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * @author basavantak
 * 
 *         TODO To change the template for this generated type comment go to
 *         Window - Preferences - Java - Code Style - Code Templates
 */
public class TestCase2 extends TestCase {
    private TestCaseParam tcp = null;
    private SystemManager systemManager = SystemManager.getInstance();
    AudioControl audioControl = null;

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#init(java.lang.String,
     * com.nds.droid.testapp.TestCaseParam)
     */
    public boolean init(String SequenceId, TestCaseParam param) {
	TestLog.debug("Entering TestCase2: init ");
	tcp = param;
	return true;
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#Execute()
     */
    public void execute() {
	boolean outputsetting = false;

	TestLog.debug("Entering TestCase2: execute");

	try {
	    audioControl = systemManager
		    .getAudioControl(AudioControl.AUDIODEVICE_SPDIF);
	    outputsetting = audioOutputSettings();
	} catch (PersistentStoreException e) {
	    e.printStackTrace();
	    TestLog.debug("Exception from getAudioControl");
	} catch (InvalidParameterException e) {
	    TestLog
		    .debug("Exception from InvalidParameterException from getAudioControl");
	    e.printStackTrace();
	}

	if (outputsetting == true) {
	    TestLog.debug("TestCase Passed");
	    setResult(PASS);
	} else {
	    TestLog.debug("TestCase Failed");
	    setResult(FAIL);
	}
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#uninit()
     */
    public void unInit() {
	TestLog.debug("Entering TestCase2: uninit");
	audioControl = null;
	systemManager = null;
    }

    private boolean audioOutputSettings() {
	int level = -1;
	boolean result = false;
	TestLog.debug("Entering TestCase2: audioOutputSettings");

	try {
	    level = ParameterExtractor.getIntParamValue(tcp, "LEVEL");
	    audioControl.setAudioOutputLevel(level);
	    if (audioControl.getAudioOutputLevel() == level) {
		result = true;
	    }
	} catch (InvalidParameterException e) {
	    TestLog.debug("Invalid paramater passed to setAudioOutputLevel\n");
	    e.printStackTrace();

	} catch (IllegalArgumentException e) {
	    e.printStackTrace();
	    TestLog.debug("paramater not found\n");
	}

	return result;

    }

}
