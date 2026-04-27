/* ***************************************************************************
 *  Copyright (c) 2026  : Synamedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  HdmiCec
 *  File Name           :  HdmiCecSuite.java
 *  Author              :  Synamedia
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.HdmiCec;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * HdmiCec Suite.
 *
 * <p>This suite covers L3 integration tests for the HDMI CEC feature,
 * validating the persistent-store put/get operations exposed through the
 * {@link com.nds.epg.hdmicec.HdmiCec} interface.</p>
 */
public class HdmiCecSuite extends Suite
{
    private static final String SUITE_NAME = "HdmiCecSuite";

    public void init(TestCaseParam param)
    {
        TestLog.debug(SUITE_NAME + " init");
    }

    public void unInit()
    {
        TestLog.debug(SUITE_NAME + " unInit");
    }
}
