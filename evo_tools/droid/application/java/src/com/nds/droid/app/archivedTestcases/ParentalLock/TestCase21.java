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
 *  File Name               :  TestCase21.java                                           *
 *  Author                  :  sheenar                                               *
 *                                                                           *
 ****************************************************************************/

package com.nds.droid.app.testcases.ParentalLock;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.SelfEventPoster;
import com.nds.epg.droid.SelfPostCAEvents;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.Locator;
/**
 * 
 * @author sheenar
 * 
 */

/* TestCase Description : self post CLEAR */
public class TestCase21 extends TestCase {

    private TestCaseParam tcp = null;

    CAMessage caMsg;

    boolean status = true;

    boolean multipleCallback = false;

    SelfEventPoster selfEventPoster;

    CAStatusListener caStatusListener;

    int serviceFilter = DVBServiceFilter.SVC_TYPE_ALL_MASK;

    int channelNumber = -1;

    ServiceList serviceList = null;

    private ServiceSelector serviceSelector = null;

    public boolean init(String SequenceId, TestCaseParam tcp) {

        this.tcp = tcp;
        TestLog.debug("Entering TestCase21: init ");
        channelNumber = ParameterExtractor.getIntParamValue(tcp,
                "CHANNELNUMBER");
        TestLog.debug("channel number to tune :" + channelNumber);
        serviceSelector = new ServiceSelector();
        try {
            serviceList = serviceSelector.createServiceList(serviceFilter);
            if (!serviceList.isEmpty()) {
                serviceSelector.tuneToChannel(channelNumber);
            } else {
                TestLog.debug("servicelist is Empty");
                status = false;
            }
        } catch (Exception e) {
            TestLog.debug("general Exception");
            status = false;
        }

        return status;

    }

    public void execute() {

        TestLog.debug("Entering TestCase21: execute ");

        try {
            VideoGuardManager.getInstance().registerCAStatusListener(
                    caStatusListener = new CAStatusParentalListener());

            selfEventPoster = new SelfEventPoster();

            selfEventPoster.post(SelfPostCAEvents.SELF_POST_CA_CLEAR);

            TestLog.debug("Before calling wait for 10 second");

            stall(10000);

            TestLog.debug("After calling wait for 10 second");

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

                    if (caMsg.getNumber() == caMsg.CLEAR) {
                        TestLog.debug("Got CA Status as CLEAR");
                        setResult(PASS);
                        multipleCallback = true;
                        stall(0);
                    } else {
                        TestLog.debug("No CA Status as CLEAR");
                        setResult(FAIL);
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

        TestLog.debug("Entering TestCase21: unInit");

        try {

            VideoGuardManager.getInstance().deRegisterCAStatusListener(
                    caStatusListener);

        } catch (InvalidParameterException e) {

            TestLog.debug("ERR: Invalid Parameter : " + e.getMessage());
            setResult(FAIL);
        }

        caStatusListener = null;

        selfEventPoster = null;

        caMsg = null;
    }
}
