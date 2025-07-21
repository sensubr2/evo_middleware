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
 *  Task/Module Name  :  Parental Lock
 *  File Name               :  TestCase6.java
 *  Author                  :  tusharp
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ParentalLock;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.Locator;
/**
 * Switch between two high parental event after parental time-out.
 **/

public class TestCase6 extends TestCase {

    private TestCaseParam tcp = null;

    private byte[] password = new byte[4];

    private boolean passwordVerify = false;

    private boolean overrideRestriction = false;

    ServiceSelector serviceSelector = null;

    CAStatusListener listener = null;

    boolean multipleCallback = false;

    public boolean init(String SequenceId, TestCaseParam param) {

        TestLog.debug("Entering TestCase6: init ");

        tcp = param;

        try {
            serviceSelector = new ServiceSelector();

            serviceSelector.tuneToChannelByIndex(ParameterExtractor
                    .getIntParamValue(tcp, "1stChannelIndex"));

            TestLog.debug("Current Channel Index : "
                    + ParameterExtractor.getIntParamValue(tcp,
                            "1stChannelIndex"));

            password[0] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
                    "PASSWORD1"));
            password[1] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
                    "PASSWORD2"));
            password[2] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
                    "PASSWORD3"));
            password[3] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
                    "PASSWORD4"));

            passwordVerify = VideoGuardManager.getInstance().verifyPassword(
                    password);

            TestLog.debug("passwordVerify = " + passwordVerify);

            if (passwordVerify) {
                overrideRestriction = VideoGuardManager.getInstance()
                        .overrideUserRestrictions(
                                UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);
            } else {
                setResult(FAIL);
            }

            TestLog.debug("overrideRestriction = " + overrideRestriction);

            stall(130000);

        } catch (Exception e) {

            TestLog.debug("ERR: General Exception: " + e.getMessage());
            setResult(FAIL);

        }

        return true;
    }

    public void execute() {

        TestLog.debug("Entering TestCase6: execute ");

        TestLog.debug("Current Channel Number : "
                + serviceSelector.getCurrentChannelNumber());

        try {
            VideoGuardManager.getInstance().registerCAStatusListener(
                    listener = new CAStatusParentalListener());

            serviceSelector.tuneToChannelByIndex(ParameterExtractor
                    .getIntParamValue(tcp, "2ndChannelIndex"));

            TestLog.debug("Current Channel Index : "
                    + ParameterExtractor.getIntParamValue(tcp,
                            "2ndChannelIndex"));

            stall(30000);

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

                    TestLog.debug("Current Channel Number : "
                            + serviceSelector.getCurrentChannelNumber());

                    CAMessage caMsg = caStatus.getCAMessage();

                    TestLog.debug("caMsg.getNumber()" + caMsg.getNumber());

                    if (caMsg.getNumber() == caMsg.PARENTAL_RATING_EXCEEDED) {
                        TestLog
                                .debug("Got CA Status as PARENTAL_RATING_EXCEEDED");
                        setResult(FAIL);
                    } else {
                        TestLog
                                .debug("No CA Status as PARENTAL_RATING_EXCEEDED");
                        setResult(PASS);
                        multipleCallback = true;
                        stall(0);
                    }
                } else if (notificationType == CANotificationType.FUTURE_EVENT) {
                    TestLog
                            .debug("Got CA Status Change Notification For Future Event");
                } else {
                    TestLog.debug("No CA Status Change Notification!");
                }
            } else {
                TestLog.debug("ignoring unexpected callback");
            }

        }
    }

    public void unInit() {

        TestLog.debug("Entering TestCase6: unInit");

        try {

            VideoGuardManager.getInstance()
                    .deRegisterCAStatusListener(listener);

        } catch (InvalidParameterException e) {

            TestLog.debug("ERR: Invalid Parameter : " + e.getMessage());

        }

        listener = null;

        serviceSelector = null;

    }
}
