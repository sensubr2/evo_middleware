/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   xpush
 *  File Name               :   XpushTestCase11.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.xpush;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVCollectionInfo;
import com.nds.epg.xtvsi.XTVCollectionInfoList;
import com.nds.epg.xtvsi.XTVManager;

/**
 * Test case to Validate Maximum Xpush singups
 */
public class XpushTestCase11 extends TestCase {

    private int max_signup;

    public boolean init(String sequenceId, TestCaseParam param) {

        max_signup = ParameterExtractor.getIntParamValue(param,
                "max_epg_signup");
        return XpushUtils.isXpushGroupInformationPresent();
    }

    public void execute() {
        XTVCollectionInfoList xtvCollectionInfoList;
        try {
            xtvCollectionInfoList = XTVManager.getInstance()
                    .getXTVCollectionInfoList(
                            XTVCollectionInfo.COLLECTION_TYPE_XPUSH);
            if (xtvCollectionInfoList != null) {

                if (xtvCollectionInfoList.size() < max_signup) {
                    setResult(PASS);
                } else {
                    TestLog
                            .debug("[XpushTestCase11] [execute] No of signups is greater than Specified by the epg");
                }
            } else {
                TestLog
                        .debug("[XpushTestCase1] [execute] Xpush Signup list is empty");
                setResult(FAIL);
            }
        } catch (BookingException e) {
            TestLog.debug("Err: BookingException" + e.getMessage());
            setResult(FAIL);
        }
    }

    public void unInit() {
        TestLog.debug("[XpushTestCase1] [unInit] ");
    }

}
