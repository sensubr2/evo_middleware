/*****************************************************************************
 *
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *   Project Name       :    PVR
 *   Task/Module Name   :    EMD
 *   File Name          :    EMD_ChangeStrategySuite.java
 *   Author             :    Devendhiran S
 *   Date               :    Nov 10, 2015
 *****************************************************************************/
package com.nds.droid.app.testcases.EMD_ChangeStrategy;

import java.io.IOException;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.epg.xtvsi.BookingException;

/**
 * In this suite file pre-requisites operation are done
 * 1) project specific config params are read from droid.cfg file
 * 2) Read EIT_SERVICE from SERVICE_NUMBER tag
 * 3) Remove all Reminder and Recording stored
 */

public class EMD_ChangeStrategySuite extends Suite  {

    private String SN = "EMD_ChangeStrategySuite ";

    public static int EIT_SERVICE = 0;

    /**
     *
     * Gsa max results
     * */
    public static final int MAX_GSA_RESULTS = 100;

    /**
     * GSA Threshold limit
     * */
    public static final int GSA_THRESHOLD_LIMIT = 5;

    static final int WAIT_TIME_10_SEC = 10000;
    static final int WAIT_TIME_20_SEC = 20000;
    static final int WAIT_TIME_30_SEC = 30000;

    public void init(TestCaseParam param) {
        log("init start");
        DroidConfig droidCfg = new DroidConfig();
        try {
            droidCfg.openDroidCfgFile();

            EIT_SERVICE = droidCfg.getInteger("SERVICE_NUMBER", "EIT_SERVICE");
            TestLog.info(SN + "readDroidCfgParam, importBadFileAsset = "
                    + EIT_SERVICE);

            droidCfg.closeFile();
        } catch (IOException e) {
            TestLog.info(SN
                    + "readDroidCfgParam, IOException while openDroidCfgFile or closeFile call "
                    + e.getMessage());
            e.printStackTrace();
        } catch (InvalidParameterException e1) {
            TestLog.info(SN
                    + "readDroidCfgParam, InvalidParameterException while openDroidCfgFile or closeFile call "
                    + e1.getMessage());
            e1.printStackTrace();
        }

        /* Removing all reminders and recordigs set already */
        try {
            ReminderOperartion.deleteAllReminders();
            RecordHelper recordHelper = new RecordHelper();
            recordHelper.deleteAllRecords();
        } catch (InvalidParameterException e) {
            log("init:: InvalidParameter " + e.getMessageId());
        }  catch (BookingException e) {
            log("init :: BookingException " + e.getMessageId());
        }

        stall(WAIT_TIME_30_SEC);
        log("init end");
    }

    public void unInit() {
        log("unInit start");

        log("unInit end");
    }

    private void log(String msg) {
        TestLog.info(SN+msg);
    }
}

