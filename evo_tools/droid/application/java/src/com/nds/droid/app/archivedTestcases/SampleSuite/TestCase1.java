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
 *  File Name           :  TestCase1.java
 *  Author              :  basavantak
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.SampleSuite;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.AudioControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

public class TestCase1 extends TestCase {
    private TestCaseParam tcp = null;
    private SystemManager systemManager = SystemManager.getInstance();
    AudioControl audioControl = null;

    public boolean init(String SequenceId, TestCaseParam tcp) {
	this.tcp = tcp;
	return true;
    }

    public void execute() {
	boolean langsetting = false;

	try {
	    audioControl = systemManager
		    .getAudioControl(AudioControl.AUDIODEVICE_SPDIF);

	    langsetting = langSettings();
	    if (langsetting == true) {
		setResult(PASS);
	    } else {
		setResult(FAIL);
	    }
	} catch (PersistentStoreException e) {
	    e.printStackTrace();
	    TestLog.debug("Exception from getAudioControl");
	    setResult(FAIL);
	} catch (InvalidParameterException e) {
	    TestLog
		    .debug("Exception from InvalidParameterException from getAudioControl");
	    e.printStackTrace();
	}
    }

    public void unInit() {
	audioControl = null;
	systemManager = null;
    }

    private boolean langSettings() {
	String audioLang1 = null;
	String audioLang2 = null;
	String audioLang3 = null;
	String eng = ISO639Lang.English;
	String fra = ISO639Lang.French;
	String kor = ISO639Lang.Korean;

	try {
	    audioControl.setPreferredAudioLanguage(
		    AudioControl.AUDIO_PREF1_LANG, eng);
	    audioControl.setPreferredAudioLanguage(
		    AudioControl.AUDIO_PREF2_LANG, fra);
	    audioControl.setPreferredAudioLanguage(
		    AudioControl.AUDIO_PREF3_LANG, kor);

	} catch (InvalidParameterException e) {
	    TestLog.debug("Invalid paramater passed\n");
	    e.printStackTrace();
	}

	try {
	    audioLang1 = audioControl
		    .getPreferredAudioLanguage(AudioControl.AUDIO_PREF1_LANG);
	    audioLang2 = audioControl
		    .getPreferredAudioLanguage(AudioControl.AUDIO_PREF2_LANG);
	    audioLang3 = audioControl
		    .getPreferredAudioLanguage(AudioControl.AUDIO_PREF3_LANG);
	} catch (InvalidParameterException e) {
	    TestLog.debug("Invalid paramater passed\n");
	    e.printStackTrace();
	}

	if ((audioLang1 == eng) && (audioLang2 == fra) && (audioLang3 == kor)) {
	    return true;
	} else {
	    return false;
	}
    }
}
