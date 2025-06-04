/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.                                                   *
 *                                                                           *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L                                     *
 *                                                                           *
 *  The copyright of this document is vested in NDS Ltd. without                         *
 *  whose prior written permission its contents must not be published,adapted                *
 *  or reproduced in any form or disclosed or issued to any third party.                     *
 *****************************************************************************
 *                                                                           *
 *  Project Name                 :  NDS Core EPG Engine                                       *
 *  Task/Module Name        :  XTV_BitTest                                           *
 *  File Name                      :  TestCase2.java                                            *
 *  Author                          :  akilr                                                 *
 *                                                                           *
 ****************************************************************************/

package com.nds.droid.app.testcases.XTVBit;

import java.util.Vector;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.videoguard.CASystemListener;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.UnableToSetParameterException;
import com.nds.epg.droid.SelfEventPoster;
import com.nds.epg.droid.SelfPostCAEvents;

public class TestCase2 extends TestCase {
    
    private TestCaseParam tcp = null;
    
    SelfEventPoster selfEventPoster;
    
    CASystemListener caSystemListener;

    public boolean init(String SequenceId, TestCaseParam tcp) {
        TestLog.debug("Entering TestCase2: init ");
        this.tcp = tcp;
        return true;
    }

    public void execute() {
        TestLog.debug("Entering TestCase2: execute ");
        
        try {
            VideoGuardManager.getInstance().registerCASystemListener(
                    caSystemListener = new CASystemXTVBitListener());
            selfEventPoster = new SelfEventPoster();
            selfEventPoster
                    .post(SelfPostCAEvents.SELF_POST_CA_PERSONAL_BIT_MODIFIED);
            TestLog.debug("Before calling wait for 15 seconds to get the callback for XTV Personal bit modified");
            stall(15000);
        } catch (Exception e) {
            TestLog.debug("ERR: General Exception: " + e.getMessage());
            setResult(FAIL);
        }
    }

    public class CASystemXTVBitListener implements CASystemListener {
        
        public void caSystemChanged(int notificationType) {
            TestLog.info("Got CASystemChange Callback-->" + notificationType);
            
            if (notificationType == CASystemListener.CA_PERSONAL_BIT_MODIFIED) {
                TestLog.info("CA System Change Notification for CA_PERSONAL_BIT_MODIFIED!!");
                setResult(PASS);
            } else {
                TestLog
                        .info("CA System Change Notification not for CA_PERSONAL_BIT_MODIFIED : failing test case");
                setResult(FAIL);
            }
        }
    }

    public void unInit() {
        TestLog.debug("Exiting TestCase2: unInit");
        
        try {
            VideoGuardManager.getInstance().deRegisterCASystemListener(
                    caSystemListener);
        } catch (InvalidParameterException e) {
            TestLog.debug("ERR: Invalid Parameter : " + e.getMessage());
        }
        caSystemListener = null;
    }
}