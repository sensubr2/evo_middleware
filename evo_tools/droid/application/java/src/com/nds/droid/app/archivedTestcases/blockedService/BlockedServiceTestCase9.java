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
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name  :  Blocked service
 *  File Name               :  TestCase9.java
 *  Author                  :  ashwinn
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.blockedService;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.videoguard.CAMessage;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.SelfEventPoster;
import com.nds.epg.droid.SelfPostCAEvents;
import com.nds.epg.appbase.Locator;

/* Test Case to send a clear message using self event poster */

public class BlockedServiceTestCase9 extends TestCase implements BlockedServiceParams {

    ServiceSelector serviceSelector = null;

    CAMessage caMsg = null;

    SelfEventPoster selfEventPoster = null;

    CAStatusListener caStatusListener = null;
    
    private boolean passed;

    public boolean init(String SequenceId, TestCaseParam tcp) {

        TestLog.debug("Entering TestCase9: init ");

        try {

            TestLog.debug("serviceSelector = new ServiceSelector()");
            serviceSelector = new ServiceSelector();

            TestLog.debug("Tune to channel 101");
            serviceSelector.tuneToChannel(101);
            /*Wait for 30s after tuning to obtain required parameters*/
            TestLog.debug("Wait for 30s");
            stall(wait_for_tuning);

        } catch (Exception e) {
            TestLog.debug("Caught exception in init() : " + e.getMessage());
        }

        return true;

    }

    public void execute() {

        TestLog.debug("Entering TestCase9: execute ");

        try {
            VideoGuardManager.getInstance().registerCAStatusListener(
                    caStatusListener = new CAStatusBlockedListener());

            selfEventPoster = new SelfEventPoster();

            selfEventPoster.post(SelfPostCAEvents.SELF_POST_CA_CLEAR);
            TestLog.debug("wait for 10 seconds");
            stall(wait_for_tuning);

            

        } catch (Exception e) {
           TestLog.debug("ERR: General Exception: " + e.getMessage());
        }
    }

    public class CAStatusBlockedListener implements CAStatusListener {

        public void caStatusChange(CAStatus caStatus, int purchaseStatus,
                Locator eventLocator, int notificationType) {

            caMsg = caStatus.getCAMessage();

            TestLog.info("caMsg.getNumber()" + caMsg.getNumber());

            if (caMsg.getNumber() == CAMessage.CLEAR)
            {
                TestLog.info("Got CA Status as CLEAR");
                passed=true;
                
            }
        }
    }

    public void unInit() {

        TestLog.debug("Entering TestCase9: unInit");
        
        if(passed==true)
        {
            setResult(PASS);
        }
        else
        {
            setResult(FAIL);
        }

        try {

            VideoGuardManager.getInstance().deRegisterCAStatusListener(
                    caStatusListener);

            } catch (InvalidParameterException e) {
               TestLog.debug("ERR: Invalid Parameter : " + e.getMessage());
            }

            caStatusListener = null;
        
            serviceSelector = null;
        }
    }

