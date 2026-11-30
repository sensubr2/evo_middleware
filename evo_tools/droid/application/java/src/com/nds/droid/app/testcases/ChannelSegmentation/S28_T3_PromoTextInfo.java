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
 *  File Name           :  S28_T3_PromoTextInfo.java
 *  Author              :  Synamedia
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ChannelSegmentation;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.PromoTextInfo;
import com.nds.epg.si.SIManager;

 /*************************************************************************
* S28_T3_PromoTextInfo validates below -
*
* Reads the currently applicable campaign promo text when one is available.
*
*************************************************************************/

public class S28_T3_PromoTextInfo extends TestCase {

    private static final String TEST_NAME = "S28_T3_PromoTextInfo";

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(TEST_NAME + " init()");
        return true;
    }

    public void execute() {

        try {
            PromoTextInfo promoTextInfo = SIManager.getInstance().getPromoTextInfo();

            if (promoTextInfo != null) {
                String promoText = promoTextInfo.getPromoText();

                if (promoText != null && promoText.length() != 0) {
                    String langCode = promoTextInfo.getLangCode();
                    if (langCode == null) {
                        TestLog.debug(TEST_NAME + " failed: promo text language code is null or empty");
                        setResult(FAIL);
                    } else if (langCode.length() != 3) {
                        TestLog.debug(TEST_NAME + " failed: promo text language code length is invalid");
                        setResult(FAIL);
                    } else {
                        TestLog.info(TEST_NAME + " retrieved applicable promo text ("
                                + promoText.length() + " characters, language "
                                + langCode + ")");
                        setResult(PASS);
                    }
            	    }else{
                    TestLog.debug(TEST_NAME + " failed: available promo text is null or empty");
                    setResult(FAIL);
                }
            }else{
                TestLog.debug(TEST_NAME + " failed: getPromoTextInfo() returned null");
                setResult(FAIL);
            }

        } catch (DataNotAvailableException e) {
            TestLog.info(TEST_NAME + " failed: no applicable promo text is available: "
                    + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " failed: while retrieving promo text: "
                    + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        }
    }

    public void unInit() {
        TestLog.debug(TEST_NAME + " unInit()");
    }
}
