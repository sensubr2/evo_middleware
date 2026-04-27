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
 *  File Name           :  S25_T1_CecEnable.java
 *  Author              :  Synamedia
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.HdmiCec;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.hdmicec.HdmiCec;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * S25_T1_CecEnable - HDMI CEC Enable Put/Get Validation Test.
 *
 * <p>This test case validates the {@code setEnabled} (put) and
 * {@code isEnabled} (get) functions of the
 * {@link com.nds.epg.hdmicec.HdmiCec} class.
 *
 * <p>Test steps:
 * <ol>
 *   <li>Obtain the {@code HdmiCec} singleton instance.</li>
 *   <li>Read and save the current CEC enable state.</li>
 *   <li>Set CEC enable to {@code true} and verify the value is stored correctly.</li>
 *   <li>Set CEC enable to {@code false} and verify the value is stored correctly.</li>
 *   <li>Restore the original CEC enable state.</li>
 * </ol>
 */
public class S25_T1_CecEnable extends TestCase
{
    private static final String TC_NAME = "S25_T1_CecEnable";

    private HdmiCec hdmiCec = null;
    private boolean originalCecEnable = false;

    public boolean init(String sequenceId, TestCaseParam param)
    {
        TestLog.debug(TC_NAME + " [init()] start");

        hdmiCec = HdmiCec.getInstance();

        if (hdmiCec == null)
        {
            TestLog.debug(TC_NAME + " [init()] HdmiCec instance is null");
            return false;
        }

        try
        {
            originalCecEnable = hdmiCec.isEnabled();
            TestLog.debug(TC_NAME + " [init()] Original cec_enable = " + originalCecEnable);
        }
        catch (PersistentStoreException exception)
        {
            TestLog.debug(TC_NAME + " [init()] Failed to read original cec_enable: " + exception.getMessage());
            exception.printStackTrace();
            return false;
        }

        TestLog.debug(TC_NAME + " [init()] end - success");
        return true;
    }

    public void execute()
    {
        TestLog.debug(TC_NAME + " [execute()] start");

        if (!testSetAndGetCecEnable(true))
        {
            setResult(FAIL);
            return;
        }

        if (!testSetAndGetCecEnable(false))
        {
            setResult(FAIL);
            return;
        }

        TestLog.debug(TC_NAME + " [execute()] All cec_enable put/get validations PASSED");
        setResult(PASS);
    }

    /**
     * Sets the CEC enable flag to the given value via {@code setEnabled}, then
     * reads it back via {@code isEnabled} and verifies the returned value
     * matches what was written.
     *
     * @param enable the value to write
     * @return {@code true} if the set call succeeds and the read-back value matches
     */
    private boolean testSetAndGetCecEnable(boolean enable)
    {
        TestLog.debug(TC_NAME + " [testSetAndGetCecEnable()] Setting cec_enable = " + enable);

        int result;
        boolean readback;

        try
        {
            result = hdmiCec.setEnabled(enable);
            if (result != 0)
            {
                TestLog.debug(TC_NAME + " [testSetAndGetCecEnable()] setEnabled(" + enable + ") returned error: " + result);
                return false;
            }

            readback = hdmiCec.isEnabled();
        }
        catch (PersistentStoreException exception)
        {
            TestLog.debug(TC_NAME + " [testSetAndGetCecEnable()] Persistent store access failed: " + exception.getMessage());
            exception.printStackTrace();
            return false;
        }

        if (readback != enable)
        {
            TestLog.debug(TC_NAME + " [testSetAndGetCecEnable()] MISMATCH: expected cec_enable=" + enable + " but got " + readback);
            return false;
        }

        TestLog.debug(TC_NAME + " [testSetAndGetCecEnable()] PASS: cec_enable=" + enable + " written and read back correctly");
        return true;
    }

    public void unInit()
    {
        TestLog.debug(TC_NAME + " [unInit()] Restoring original cec_enable = " + originalCecEnable);

        if (hdmiCec != null)
        {
            try
            {
                int result = hdmiCec.setEnabled(originalCecEnable);
                if (result != 0)
                {
                    TestLog.debug(TC_NAME + " [unInit()] setEnabled returned error while restoring: " + result);
                }
            }
            catch (PersistentStoreException exception)
            {
                TestLog.debug(TC_NAME + " [unInit()] Failed to restore cec_enable: " + exception.getMessage());
                exception.printStackTrace();
            }
        }

        hdmiCec = null;
        TestLog.debug(TC_NAME + " [unInit()] end");
    }
}
