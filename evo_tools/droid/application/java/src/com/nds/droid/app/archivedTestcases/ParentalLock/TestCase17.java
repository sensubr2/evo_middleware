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
 *  File Name               :  TestCase17.java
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
 * Tune to a high parental event and wait till the event ends with out entering the PIN.
 **/

public class TestCase17 extends TestCase {

    private TestCaseParam  tcp              = null;

    ServiceSelector         serviceSelector = null;

    CAStatusListener        listener            = null;

    public boolean init(String SequenceId, TestCaseParam param) {

    TestLog.fwLog("Entering TestCase17: init ");
    
    tcp = param;

    try {
            serviceSelector = new ServiceSelector();

            serviceSelector.tuneToChannelByIndex(ParameterExtractor.getIntParamValue(tcp, "ChannelIndex"));

            TestLog.logResult("Current Channel Index : " + ParameterExtractor.getIntParamValue(tcp, "ChannelIndex"));

            TestLog.debug("Current Channel Number : " + serviceSelector.getCurrentChannelNumber());
                
            stall(600000);

    } catch (Exception e) {
    
            TestLog.debug("ERR: General Exception: "+e.getMessage());
            setResult(FAIL);
        
    }

    return true;
    
    }

    public void execute() {

        TestLog.fwLog("Entering TestCase17: execute ");
        
        try {
            
            VideoGuardManager.getInstance().registerCAStatusListener(listener = new CAStatusParentalListener());

            TestLog.debug("Current Channel Number : " + serviceSelector.getCurrentChannelNumber());         

            setResult(PASS);
            
        } catch (Exception e) {
    
            TestLog.debug("ERR: General Exception: "+e.getMessage());
            setResult(FAIL);
        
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
                    setResult(FAIL);
                }
                else if(caMsg.getNumber() == caMsg.CLEAR)
                {
                    TestLog.debug("No CA Status as PARENTAL_RATING_EXCEEDED");
                    setResult(PASS);
                }
                else
                {
                    TestLog.debug("No CA Status as PARENTAL_RATING_EXCEEDED");
                    setResult(PASS);
                }

            }
            else if (notificationType == CANotificationType.FUTURE_EVENT)
            {
                TestLog.debug("Got CA Status Change Notification For Future Event");
                setResult(PASS);
            }
            else
            {
                TestLog.debug("No CA Status Change Notification!");
                setResult(PASS);
            }
        }
    }

    public void unInit() {

        TestLog.fwLog("Entering TestCase17: unInit");

        if(listener != null)
        {
            try {
                
                VideoGuardManager.getInstance().deRegisterCAStatusListener(listener);
                
            } catch (InvalidParameterException e) {
            
                TestLog.debug("ERR: Invalid Parameter : "+e.getMessage());
                
            }
            
            listener = null;
        }

        if(serviceSelector != null)
        {
            serviceSelector = null;
        }

    }
    
}

