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
 *  Project Name            :  Core-Droid Audio testsuite
 *  Task/Module Name        :  Audio
 *  File Name               :  AudioSuite.java
 *  Description             :  AudioSuite to tune to the required service
 *
 *  Author                  :  Manjunath
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Audio;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;

public class AudioSuite extends Suite {

    ServiceSelector serviceSelector = new ServiceSelector();

    public void init(TestCaseParam param) {

        TestLog.debug("Inside AudioSuite\n");
        try {
            TestLog.debug("TUNING PART");
            serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(
                    param, "CHANNEL_NUMBER"));
            TestLog.debug("waiting:");
            stall(10000);
        } catch (IllegalArgumentException e) {
            TestLog.debug("Got IllegalArgumentException:");
        } catch (ServiceNotFoundException e) {
            TestLog.debug("Got ServiceNotFoundException:");
        } catch (InvalidLocatorException e) {
            TestLog.debug("Got InvalidLocatorException:");
        } catch (StreamException e) {
            TestLog.debug("Got StreamException:");
        }
    }

    public void unInit() {
        TestLog.debug("inside suite unInit()");

    }
}
