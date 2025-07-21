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
 *  File Name               :  TestCase18.java
 *  Author                  :  tusharp
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ParentalLock;

import java.util.Vector;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.SIManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.videoguard.CAMessage;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.droid.framework.testapp.TestHarnessController;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.epg.appbase.Locator;
/**
 * Card Removal Test.
 **/

public class TestCase18 extends TestCase {

    private TestCaseParam  tcp              = null;

    ServiceSelector         serviceSelector = null;

    CAStatusListener        listener            = null;

    SITableStatListener siListener      = null;

    SIManager               SI_MGR          = SIManager.getInstance();

    public boolean init(String SequenceId, TestCaseParam param) {

    TestLog.fwLog("Entering TestCase18: init ");

    tcp = param;

    return true;

       }

    public void execute() {

            TestLog.fwLog("Entering TestCase18: execute ");

            try {
                serviceSelector = new ServiceSelector();

                SI_MGR.monitorSITableStatus(SIManager.ALL_TABLE_ID_MASK, siListener = new SITableStatListener());

                VideoGuardManager.getInstance().registerCAStatusListener(listener = new CAStatusParentalListener());

                serviceSelector.tuneToChannelByIndex(ParameterExtractor.getIntParamValue(tcp, "ChannelIndex"));

                TestLog.logResult("Current Channel Index : " + ParameterExtractor.getIntParamValue(tcp, "ChannelIndex"));

                stall(20000);

            } catch (Exception e) {

                TestLog.debug("ERR: General Exception: "+e.getMessage());
                setResult(FAIL);

            }
    }

       private class SITableStatListener implements MonitorSITableStatusListener {

        boolean GOT_NIT = false, GOT_BAT = false, GOT_SDT = false, GOT_EIT_PF = false, GOT_EIT_SCH = false;

        public void siTableAquired(int tableID, Vector object) {

            TestLog.logResult("SITableAcquired >>> [Table ID : "+tableID+"]");

            if(tableID == MonitorSITableStatusListener.NIT_TABLE_ID) {
            GOT_NIT = true; TestLog.logResult("GOT NIT");
            } else if(tableID == MonitorSITableStatusListener.BAT_TABLE_ID) {
            GOT_BAT = true; TestLog.logResult("GOT BAT");
            } else if(tableID == MonitorSITableStatusListener.SDT_TABLE_ID) {
            GOT_SDT = true; TestLog.logResult("GOT SDT");
            } else if(tableID == MonitorSITableStatusListener.EIT_SCH_TABLE_ID) {
            GOT_EIT_SCH = true; TestLog.logResult("GOT EIT_SCH");
            } else if(tableID == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
            GOT_EIT_PF = true;  TestLog.logResult("GOT EIT_PF");
            }

            if(GOT_EIT_PF) {

            TestLog.debug("Got CA Status Change Notification For Current Event: " + serviceSelector.getCurrentChannelNumber());

            try {

                stall(10000);
                SI_MGR.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK, siListener);
                siListener = null;

            } catch (Exception e) {

                TestLog.debug("ERR: General Exception: "+e.getMessage());
                setResult(FAIL);

            }
            }
        }
    }

    public class CAStatusParentalListener implements CAStatusListener {

        public void caStatusChange(CAStatus caStatus, int purchaseStatus,
            Locator eventLocator, int notificationType){

            TestLog.debug("Got caStatusChange Callback" + notificationType);

            if (notificationType == CANotificationType.CURRENT_EVENT)
            {

                TestLog.debug("Got CA Status Change Notification For Current Event");

                TestLog.debug("Current Channel Number : " + serviceSelector.getCurrentChannelNumber());

                CAMessage caMsg = caStatus.getCAMessage();

                TestLog.debug("caMsg.getNumber()" + caMsg.getNumber());

                if(caMsg.getNumber() == caMsg.INSERT_CARD)
                {
                       TestLog.debug("Got CA Message as INSERT_CARD");
                    setResult(PASS);
                }
                else
                {
                    TestLog.debug("No CA Message as INSERT_CARD");
                    setResult(FAIL);
                }
            }
            else if (notificationType == CANotificationType.FUTURE_EVENT)
            {
                TestLog.debug("Got CA Status Change Notification For Future Event");
                setResult(FAIL);
            }
            else
            {
                TestLog.debug("No CA Status Change Notification!");
                setResult(FAIL);
            }
        }
    }

    public void unInit() {

        TestLog.fwLog("Entering TestCase18: unInit");

        if(listener != null)
        {
            try {

                VideoGuardManager.getInstance().deRegisterCAStatusListener(listener);

            } catch (InvalidParameterException e) {

                TestLog.debug("ERR: Invalid Parameter : "+e.getMessage());

            }
            listener = null;
        }

        if(siListener != null)
        {
            SI_MGR.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK, siListener);
            siListener = null;
        }

        if(serviceSelector != null)
        {
            serviceSelector = null;
        }

    }
}

