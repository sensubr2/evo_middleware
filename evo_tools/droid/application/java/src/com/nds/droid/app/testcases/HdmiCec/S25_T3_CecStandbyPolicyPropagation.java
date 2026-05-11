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
 *  File Name           :  S25_T3_CecStandbyPolicyPropagation.java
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
 * S25_T3_CecAndOtpIndependence - HDMI CEC and OTP Field Independence Test.
 *
 * <p>Validates that the {@code cec_enable} and {@code cec_one_touch_play_enable}
 * NVRAM fields are stored independently: writing one field must not corrupt the
 * other (EVOLUTION-53 / EVOLUTION-52, CR832 Stories 8 and 9).
 *
 * <p>T1 and T2 each verify a single field in isolation.  This test cross-verifies:
 * after every write to {@code cec_enable}, the OTP value is read to confirm it was
 * not affected, and vice versa.  This would catch bugs such as both fields aliasing
 * the same NVRAM byte or a write operation accidentally resetting the sibling field.
 *
 * <p>Test steps:
 * <ol>
 *   <li>Obtain the {@code HdmiCec} singleton instance; save both original values.</li>
 *   <li>Set {@code cec_enable=true}; read back {@code otp_enable} — must be unchanged.</li>
 *   <li>Set {@code otp_enable=false}; read back {@code cec_enable} — must still be true.</li>
 *   <li>Set {@code cec_enable=false}; read back {@code otp_enable} — must still be false.</li>
 *   <li>Restore both original values in {@code unInit()}.</li>
 * </ol>
 */
public class S25_T3_CecStandbyPolicyPropagation extends TestCase
{
    private static final String TC_NAME = "S25_T3_CecStandbyPolicyPropagation";

    private HdmiCec hdmiCec = null;
    private boolean originalCecEnable = false;
    private boolean originalOtpEnable = false;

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
            originalOtpEnable = hdmiCec.isOneTouchPlayEnabled();
            TestLog.debug(TC_NAME + " [init()] Original cec_enable=" + originalCecEnable
                    + " otp_enable=" + originalOtpEnable);
        }
        catch (PersistentStoreException exception)
        {
            TestLog.debug(TC_NAME + " [init()] Failed to read original values: "
                    + exception.getMessage());
            exception.printStackTrace();
            return false;
        }

        TestLog.debug(TC_NAME + " [init()] end - success");
        return true;
    }

    public void execute()
    {
        TestLog.debug(TC_NAME + " [execute()] start");

        // ------------------------------------------------------------------
        // Step 1: write cec_enable=true, then read OTP — must be unchanged.
        // Catches bugs where a write to cec_enable also corrupts otp_enable.
        // ------------------------------------------------------------------
        try
        {
            int result = hdmiCec.setEnabled(true);
            if (result != 0)
            {
                TestLog.debug(TC_NAME + " [Step 1] setEnabled(true) returned error: " + result);
                setResult(FAIL);
                return;
            }

            boolean otpAfterCecWrite = hdmiCec.isOneTouchPlayEnabled();
            if (otpAfterCecWrite != originalOtpEnable)
            {
                TestLog.debug(TC_NAME + " [Step 1] FAIL: writing cec_enable corrupted otp_enable;"
                        + " expected=" + originalOtpEnable + " got=" + otpAfterCecWrite);
                setResult(FAIL);
                return;
            }
            TestLog.debug(TC_NAME + " [Step 1] PASS: otp_enable=" + otpAfterCecWrite
                    + " unchanged after writing cec_enable=true");
        }
        catch (PersistentStoreException exception)
        {
            TestLog.debug(TC_NAME + " [Step 1] PersistentStoreException: "
                    + exception.getMessage());
            exception.printStackTrace();
            setResult(FAIL);
            return;
        }

        // ------------------------------------------------------------------
        // Step 2: write otp_enable=false, then read cec_enable — must still
        // be true (set in Step 1).
        // Catches bugs where a write to otp_enable also corrupts cec_enable.
        // ------------------------------------------------------------------
        try
        {
            int result = hdmiCec.setOneTouchPlayEnabled(false);
            if (result != 0)
            {
                TestLog.debug(TC_NAME + " [Step 2] setOneTouchPlayEnabled(false) returned error: "
                        + result);
                setResult(FAIL);
                return;
            }

            boolean cecAfterOtpWrite = hdmiCec.isEnabled();
            if (!cecAfterOtpWrite)
            {
                TestLog.debug(TC_NAME + " [Step 2] FAIL: writing otp_enable corrupted cec_enable;"
                        + " expected=true got=" + cecAfterOtpWrite);
                setResult(FAIL);
                return;
            }
            TestLog.debug(TC_NAME + " [Step 2] PASS: cec_enable=" + cecAfterOtpWrite
                    + " unchanged after writing otp_enable=false");
        }
        catch (PersistentStoreException exception)
        {
            TestLog.debug(TC_NAME + " [Step 2] PersistentStoreException: "
                    + exception.getMessage());
            exception.printStackTrace();
            setResult(FAIL);
            return;
        }

        // ------------------------------------------------------------------
        // Step 3: write cec_enable=false, then read OTP — must still be false
        // (set in Step 2).
        // ------------------------------------------------------------------
        try
        {
            int result = hdmiCec.setEnabled(false);
            if (result != 0)
            {
                TestLog.debug(TC_NAME + " [Step 3] setEnabled(false) returned error: " + result);
                setResult(FAIL);
                return;
            }

            boolean otpAfterSecondCecWrite = hdmiCec.isOneTouchPlayEnabled();
            if (otpAfterSecondCecWrite)
            {
                TestLog.debug(TC_NAME + " [Step 3] FAIL: second write to cec_enable corrupted"
                        + " otp_enable; expected=false got=" + otpAfterSecondCecWrite);
                setResult(FAIL);
                return;
            }
            TestLog.debug(TC_NAME + " [Step 3] PASS: otp_enable=" + otpAfterSecondCecWrite
                    + " unchanged after writing cec_enable=false");
        }
        catch (PersistentStoreException exception)
        {
            TestLog.debug(TC_NAME + " [Step 3] PersistentStoreException: "
                    + exception.getMessage());
            exception.printStackTrace();
            setResult(FAIL);
            return;
        }

        TestLog.debug(TC_NAME + " [execute()] All independence checks PASSED"
                + " — cec_enable and otp_enable do not alias each other");
        setResult(PASS);
    }

    public void unInit()
    {
        TestLog.debug(TC_NAME + " [unInit()] Restoring original cec_enable=" + originalCecEnable
                + " otp_enable=" + originalOtpEnable);

        if (hdmiCec != null)
        {
            try
            {
                int cecResult = hdmiCec.setEnabled(originalCecEnable);
                if (cecResult != 0)
                {
                    TestLog.debug(TC_NAME + " [unInit()] setEnabled returned error: " + cecResult);
                }

                int otpResult = hdmiCec.setOneTouchPlayEnabled(originalOtpEnable);
                if (otpResult != 0)
                {
                    TestLog.debug(TC_NAME + " [unInit()] setOneTouchPlayEnabled returned error: "
                            + otpResult);
                }
            }
            catch (PersistentStoreException exception)
            {
                TestLog.debug(TC_NAME + " [unInit()] Failed to restore values: "
                        + exception.getMessage());
                exception.printStackTrace();
            }
        }

        hdmiCec = null;
        TestLog.debug(TC_NAME + " [unInit()] end");
    }
}
