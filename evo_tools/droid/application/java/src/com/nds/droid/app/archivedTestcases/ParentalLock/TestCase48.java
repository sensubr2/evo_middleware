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
 *  Project Name            :  NDS Core EPG Engine                                       *
 *  Task/Module Name  :  Parental Lock                                           *
 *  File Name               :  TestCase48.java                                           *
 *  Author                  :  tusharp                                               *
 *                                                                           *
 ****************************************************************************/

package com.nds.droid.app.testcases.ParentalLock;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.SelfEventPoster;
import com.nds.epg.droid.SelfPostCAEvents;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.Locator;
/**
 * 
 * @author tusharp
 * 
 */

public class TestCase48 extends TestCase {

    private TestCaseParam tcp = null;

    CAMessage caMsg;

    SelfEventPoster selfEventPoster;

    CAStatusListener caStatusListener;

    boolean multipleCallback = false;

    public boolean init(String SequenceId, TestCaseParam tcp) {

        TestLog.debug("Entering TestCase48: init ");

        this.tcp = tcp;

        return true;

    }

    public void execute() {

        TestLog.debug("Entering TestCase48: execute ");

        try {
            VideoGuardManager.getInstance().registerCAStatusListener(
                    caStatusListener = new CAStatusParentalListener());

            selfEventPoster = new SelfEventPoster();

            selfEventPoster
                    .post(SelfPostCAEvents.SELF_POST_CA_INVALID_VIEWING_CA_PACKET);

            TestLog.debug("Before calling wait for 10 seconds");

            stall(10000);

            TestLog.debug("After calling wait for 10 seconds");

        } catch (Exception e) {

            TestLog.debug("ERR: General Exception: " + e.getMessage());
            setResult(FAIL);
        }
    }

    public class CAStatusParentalListener implements CAStatusListener {

        public void caStatusChange(CAStatus caStatus, int purchaseStatus,
                Locator eventLocator, int notificationType) {

            if (multipleCallback != true) {
                TestLog.debug("Got caStatusChange Callback" + notificationType);

                if (notificationType == CANotificationType.CURRENT_EVENT) {
                    TestLog
                            .debug("Got CA Status Change Notification For Current Event");

                    caMsg = caStatus.getCAMessage();

                    TestLog.debug("caMsg.getNumber()" + caMsg.getNumber());

                    if (caMsg.getNumber() == caMsg.INVALID_VIEWING_CA_PACKET) {
                        TestLog
                                .debug("Got CA Status as INVALID_VIEWING_CA_PACKET");
                        setResult(PASS);
                        multipleCallback = true;
                        stall(0);
                    } else if (caMsg.getNumber() == caMsg.CLEAR) {
                        TestLog.debug("Got CA Status as CLEAR");
                        setResult(FAIL);
                    } else {
                        TestLog
                                .debug("No CA Status as INVALID_VIEWING_CA_PACKET");
                    }
                } else if (notificationType == CANotificationType.FUTURE_EVENT) {
                    TestLog
                            .debug("Got CA Status Change Notification For Future Event");
                } else {
                    TestLog.debug("No CA Status Change Notification!");
                }
            } else {
                TestLog.debug("ignoring unexpected callBack");
            }
        }
    }

    public void unInit() {

        TestLog.debug("Entering TestCase48: unInit");

        try {

            VideoGuardManager.getInstance().deRegisterCAStatusListener(
                    caStatusListener);

        } catch (InvalidParameterException e) {

            TestLog.debug("ERR: Invalid Parameter : " + e.getMessage());

        }

        caStatusListener = null;

        selfEventPoster = null;

        caMsg = null;
    }
}
