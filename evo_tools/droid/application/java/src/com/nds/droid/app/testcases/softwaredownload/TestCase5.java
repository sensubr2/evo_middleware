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
 *  Task/Module Name        :   Card Less
 *  File Name               :   TestCase5.java
 *  Author                  :   Kalyanasundaram G
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.softwaredownload;

import com.nds.droid.app.helper.FavouriteServicesRemover;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.SelfEventPoster;

import com.nds.core.softwaredownload.SoftwareDownloadManager;
import com.nds.core.softwaredownload.SoftwareDownloadListener;
import java.lang.IllegalArgumentException;

import com.nds.epg.system.ControlException;
import com.nds.epg.droid.SelfSoftwaredownloadEvent;

import java.util.Timer;
import java.util.TimerTask;

public class TestCase5 extends TestCase {

    SelfEventPoster selfEventPoster = null;
    SoftwareDownloadManager softdownloadObj = null;
    TestCase5 TestCase5Obj = null;

    /** The timer. */
    private Timer timer = null;

    /** The l t task. */
    private LocalTimerTask localTimerTask = null;

    public boolean init(String SequenceId, TestCaseParam tcp) {
    TestLog.fwLog("Entering software download TestCase5: init ");
    TestCase5Obj = this;
    return true;
    }

    public void execute() {
        boolean flag = false;
        
        softdownloadObj = SoftwareDownloadManager.getInstance();
        selfEventPoster = new SelfEventPoster();

        if(null != selfEventPoster)
        {
            selfEventPoster.post(SelfSoftwaredownloadEvent.SELF_POST_SW_DWLD_FORCED_DOWNLODAD_1);
        }
        stall(20000);
        TestCase5Obj.startTimer(5000);
    }


    public class LocalTimerTask extends TimerTask {
	public void run() {
	    {
            int downloadType;
            boolean flag = false;
            SoftwareDownloadManager softdownloadObj = null;
            softdownloadObj = SoftwareDownloadManager.getInstance();
            
            if(null != softdownloadObj)
            {
                flag = softdownloadObj.isSoftwareDownloadAvailable();

                if (flag == true)
                {
                    downloadType = softdownloadObj.getSoftwareDownloadEventType();     
                    setResult(PASS);
                }
                else
                {
                    setResult(FAIL);
                }
            }
	    }
	}
    }

    protected void startTimer(long timeOutForCallBack) {
	TestLog.fwLog("Asking for timer " + " Time Out:" + timeOutForCallBack);
	try {
	    if (timer != null) {
		timer.cancel();
		timer = null;
	    }

	    timer = new Timer();

	    if (localTimerTask != null) {
		localTimerTask.cancel();
		localTimerTask = null;
	    }

	    localTimerTask = new LocalTimerTask();
	    timer.schedule(localTimerTask, timeOutForCallBack);
	} catch (IllegalStateException e) {
	    e.printStackTrace();
	    TestLog.fwLog("Exception Caught:" + e.getMessage());
	}
    }

	public void unInit() {
        this.selfEventPoster = null;
        this.softdownloadObj = null;
        TestLog.fwLog("Entering software download TestCase5: Uninit ");
	}
}




