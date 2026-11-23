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
 *  Task/Module Name    :  ChannelSegmentation
 *  File Name           :  ChannelSegmentationSuite.java
 *  Author              :  Synamedia
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ChannelSegmentation;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Suite for validating channel segmentation feature.
 * It validates the profile data for channel segmentation.
 * It validates the switched service information.
 */
public class ChannelSegmentationSuite extends Suite {

    public void init(TestCaseParam param) {
        TestLog.debug("ChannelSegmentationSuite init()");
    }

    public void unInit() {
        TestLog.debug("ChannelSegmentationSuite unInit()");
    }
}

