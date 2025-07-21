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
 *  File Name           :  TestCase3.java
 *  Author              :  basavantak
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.SampleSuite;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.AudioControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

public class TestCase3 extends TestCase {
    private TestCaseParam tcp = null;
    private String SequenceName = null;
    private SystemManager systemManager = SystemManager.getInstance();
    AudioControl audioControl = null;

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#init(java.lang.String,
     * com.nds.droid.testapp.TestCaseParam)
     */
    public boolean init(String SequenceId, TestCaseParam param) {
	TestLog.fwLog("Entering TestCase3: init ");
	tcp = param;
	SequenceName = SequenceId;
	return true;
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#Execute()
     */
    public void execute() {
	boolean isSet = false;

	TestLog.fwLog("Entering TestCase3: execute");

	try {
	    audioControl = systemManager
		    .getAudioControl(AudioControl.AUDIODEVICE_SPDIF);
	} catch (PersistentStoreException e) {
	    e.printStackTrace();
	    TestLog.debug("Exception from getAudioControl");
	} catch (InvalidParameterException e) {
	    TestLog
		    .debug("Exception from InvalidParameterException from getAudioControl");
	    e.printStackTrace();
	}

	isSet = mute();

	if (isSet == true) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}

    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#uninit()
     */
    public void unInit() {
	TestLog.fwLog("Entering TestCase3: unInit");
	audioControl = null;
	systemManager = null;
    }

    private boolean mute() {
	byte muteType = AudioControl.MUTE_TYPE_DIGITAL;
	boolean enabled = false;
	int muteStatus = -1;

	TestLog.fwLog("Entering TestCase3: langsetting");

	audioControl.mute(muteType, true);
	enabled = audioControl.isMuteEnabled(muteType);
	if (enabled) {
	    muteStatus = audioControl.mute(muteType, false);
	}
	if (muteStatus == 0) {
	    return true;
	} else {
	    return false;
	}

    }

}
