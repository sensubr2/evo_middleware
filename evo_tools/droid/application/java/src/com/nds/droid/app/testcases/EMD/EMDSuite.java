/**
 * **************************************************************************
 * <p/>
 * Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 * <p/>
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 * <p/>
 * The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 * whose prior written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 * ****************************************************************************
 * <p/>
 * Project Name     :     EMD
 * Task/Module Name     :    PVR
 * File Name            :    EMDSuite.java
 * Author               :    Pratap S
 * Date             :    Jul 14, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD;

import java.io.IOException;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;

/**
 * In this suite file pre-requisites operation are done
 * 1) project specific config params are read from droid.cfg file
 */

public class EMDSuite extends Suite{

    private String SN = "EMD_PVRSuite ";
    public static int SERIES_SERVICE = 0;
    static final int WAIT_TIME_20_SEC = 20000;
    static final int WAIT_TIME_60_SEC = 60000;

    public void init(TestCaseParam param) {
        log("init start");
        DroidConfig droidCfg = new DroidConfig();
        try {
            droidCfg.openDroidCfgFile();

            SERIES_SERVICE = droidCfg.getInteger("SERVICE_NUMBER", "SERIES_SERVICE");
            TestLog.info(SN + "readDroidCfgParam, importBadFileAsset = "
                    + SERIES_SERVICE);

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

        stall(WAIT_TIME_60_SEC);
        log("init end");
    }

    public void unInit() {
        log("unInit start");

        log("unInit end");
    }

    private void log(String msg) {
        TestLog.info(SN + msg);
    }
}

