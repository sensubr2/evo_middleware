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
 *  File Name               :  TestCase29.java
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
import com.nds.epg.system.SystemManager;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.system.VideoGuardControl;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.droid.framework.testapp.TestHarnessController;
import com.nds.core.epg.system.VideoGuardControlImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.UnableToSetParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.epg.appbase.Locator;
/**
 *
 * CA-OSD-PARENTAL_RATING_EXCEEDED
 *
 **/

public class TestCase29 extends TestCase {

    private TestCaseParam  tcp                  = null;

    ServiceSelector         serviceSelector     = null;

    CAStatusListener        caStatusListener        = null;

    SITableStatListener siListener          = null;

    SIManager               SI_MGR              = SIManager.getInstance();

    public boolean init(String SequenceId, TestCaseParam param) {

    TestLog.debug("Entering TestCase29: init ");

    tcp = param;

    return true;

    }

    public void execute() {

        TestLog.debug("Entering TestCase29: execute ");

        try {
                serviceSelector = new ServiceSelector();

                SI_MGR.monitorSITableStatus(SIManager.ALL_TABLE_ID_MASK, siListener = new SITableStatListener());

                serviceSelector.tuneToChannelByIndex(ParameterExtractor.getIntParamValue(tcp, "1stChannelIndex"));

                TestLog.logResult("Current Channel Index : " + ParameterExtractor.getIntParamValue(tcp, "1stChannelIndex"));

                TestLog.debug("Before calling wait for 30 seconds");

                stall(30000);

                TestLog.debug("After calling wait for 30 seconds");

            } catch (Exception e) {

                TestLog.debug("ERR: General Exception: "+e.getMessage());
                setResult(FAIL);
            }
    }

       private class SITableStatListener implements MonitorSITableStatusListener {

        boolean GOT_NIT = false, GOT_BAT = false, GOT_SDT = false, GOT_EIT_PF = false, GOT_EIT_SCH = false;

        public void siTableAquired(int tableID, Vector object) {

            TestLog.debug("SITableAcquired >>> [Table ID : "+tableID+"]");

            if(tableID == MonitorSITableStatusListener.NIT_TABLE_ID) {
            GOT_NIT = true; TestLog.debug("GOT NIT");
            } else if(tableID == MonitorSITableStatusListener.BAT_TABLE_ID) {
            GOT_BAT = true; TestLog.debug("GOT BAT");
            } else if(tableID == MonitorSITableStatusListener.SDT_TABLE_ID) {
            GOT_SDT = true; TestLog.debug("GOT SDT");
            } else if(tableID == MonitorSITableStatusListener.EIT_SCH_TABLE_ID) {
            GOT_EIT_SCH = true; TestLog.debug("GOT EIT_SCH");
            } else if(tableID == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
            GOT_EIT_PF = true;  TestLog.debug("GOT EIT_PF");
            }

            if(GOT_EIT_PF) {

            TestLog.debug("Current Channel Number : " + serviceSelector.getCurrentChannelNumber());

            try {
                    VideoGuardManager.getInstance().registerCAStatusListener(caStatusListener = new CAStatusParentalListener());

                    serviceSelector.tuneToChannelByIndex(ParameterExtractor.getIntParamValue(tcp, "2ndChannelIndex"));

                    TestLog.logResult("Current Channel Index : " + ParameterExtractor.getIntParamValue(tcp, "2ndChannelIndex"));

                    TestLog.debug("Before calling wait for 30 seconds");

                    stall(30000);

                    TestLog.debug("After calling wait for 30 seconds");

                } catch (InvalidParameterException e) {

                    TestLog.debug("ERR: Invalid Parameter : "+e.getMessage());
                    setResult(FAIL);

                } catch (Exception e) {

                    TestLog.debug("ERR: General Exception: "+e.getMessage());
                    setResult(FAIL);

                }

                SI_MGR.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK, siListener);
                siListener = null;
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

                if(caMsg.getNumber() == caMsg.PARENTAL_RATING_EXCEEDED)
                {
                       TestLog.debug("Got CA Status as PARENTAL_RATING_EXCEEDED");
                    setResult(PASS);
                }
                else
                {
                    TestLog.debug("No CA Status as PARENTAL_RATING_EXCEEDED");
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

        TestLog.debug("Entering TestCase29: unInit");

        if(caStatusListener != null)
        {
            try {

                VideoGuardManager.getInstance().deRegisterCAStatusListener(caStatusListener);

            } catch (InvalidParameterException e) {

                TestLog.debug("ERR: Invalid Parameter : "+e.getMessage());

            }

            caStatusListener = null;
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

