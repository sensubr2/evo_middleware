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
 *  File Name           :  S25_T4_CecRuntimePolicyChange.java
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
 * S25_T4_CecAndOtpConcurrentState - HDMI CEC and OTP Concurrent State Validation Test.
 *
 * <p>Validates that {@code cec_enable} and {@code cec_one_touch_play_enable} can hold
 * distinct values simultaneously and that reading one field does not return the other
 * field's value (EVOLUTION-53 / EVOLUTION-52, CR832 Stories 8 and 9).
 *
 * <p>T1 and T2 set and read a single field.  This test sets both fields to deliberately
 * different values and then reads both back in a single session to confirm:
 * <ul>
 *   <li>The NVRAM layout physically separates the two boolean fields (no overlap).</li>
 *   <li>The read-side accessor for each field returns its own value, not the sibling's.</li>
 * </ul>
 * This catches bugs such as both fields mapping to the same NVRAM offset, or a getter
 * returning the wrong struct member.
 *
 * <p>Test steps:
 * <ol>
 *   <li>Obtain the {@code HdmiCec} singleton instance; save both original values.</li>
 *   <li>Set {@code cec_enable=true} and {@code otp_enable=false}; read both back and
 *       verify cec=true AND otp=false.</li>
 *   <li>Set {@code cec_enable=false} and {@code otp_enable=true}; read both back and
 *       verify cec=false AND otp=true (confirming inverted roles work too).</li>
 *   <li>Restore both original values in {@code unInit()}.</li>
 * </ol>
 */
public class S25_T4_CecRuntimePolicyChange extends TestCase
{
    private static final String TC_NAME = "S25_T4_CecRuntimePolicyChange";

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
        // Scenario A: cec_enable=true, otp_enable=false
        // Read both back and verify each returns its own value (not the
        // sibling's).  If cec and otp shared the same NVRAM byte, reading
        // cec would incorrectly return false or reading otp would return true.
        // ------------------------------------------------------------------
        TestLog.debug(TC_NAME + " [execute()] Scenario A: set cec=true, otp=false;"
                + " verify both are independently readable");

        if (!setAndVerifyBothFields(true, false, "Scenario A"))
        {
            setResult(FAIL);
            return;
        }

        // ------------------------------------------------------------------
        // Scenario B: cec_enable=false, otp_enable=true (inverted roles).
        // Ensures the independence holds in both polarity combinations,
        // ruling out coincidental match from value aliasing.
        // ------------------------------------------------------------------
        TestLog.debug(TC_NAME + " [execute()] Scenario B: set cec=false, otp=true;"
                + " verify both are independently readable");

        if (!setAndVerifyBothFields(false, true, "Scenario B"))
        {
            setResult(FAIL);
            return;
        }

        TestLog.debug(TC_NAME + " [execute()] All concurrent-state checks PASSED"
                + " — cec_enable and otp_enable can hold distinct values simultaneously");
        setResult(PASS);
    }

    /**
     * Sets {@code cec_enable} to {@code cecValue} and {@code otp_enable} to
     * {@code otpValue}, then reads both back and verifies each returns the
     * expected value.
     *
     * @param cecValue the value to write for CEC enable
     * @param otpValue the value to write for OTP enable
     * @param scenario a label used in log messages
     * @return {@code true} if both fields are read back with the correct values
     */
    private boolean setAndVerifyBothFields(boolean cecValue, boolean otpValue, String scenario)
    {
        try
        {
            int cecResult = hdmiCec.setEnabled(cecValue);
            if (cecResult != 0)
            {
                TestLog.debug(TC_NAME + " [" + scenario + "] setEnabled(" + cecValue
                        + ") returned error: " + cecResult);
                return false;
            }

            int otpResult = hdmiCec.setOneTouchPlayEnabled(otpValue);
            if (otpResult != 0)
            {
                TestLog.debug(TC_NAME + " [" + scenario + "] setOneTouchPlayEnabled("
                        + otpValue + ") returned error: " + otpResult);
                return false;
            }

            boolean cecReadback = hdmiCec.isEnabled();
            boolean otpReadback = hdmiCec.isOneTouchPlayEnabled();

            if (cecReadback != cecValue)
            {
                TestLog.debug(TC_NAME + " [" + scenario + "] FAIL: cec_enable expected="
                        + cecValue + " got=" + cecReadback);
                return false;
            }

            if (otpReadback != otpValue)
            {
                TestLog.debug(TC_NAME + " [" + scenario + "] FAIL: otp_enable expected="
                        + otpValue + " got=" + otpReadback);
                return false;
            }

            TestLog.debug(TC_NAME + " [" + scenario + "] PASS: cec_enable=" + cecReadback
                    + " otp_enable=" + otpReadback + " both read back correctly");
            return true;
        }
        catch (PersistentStoreException exception)
        {
            TestLog.debug(TC_NAME + " [" + scenario + "] PersistentStoreException: "
                    + exception.getMessage());
            exception.printStackTrace();
            return false;
        }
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
