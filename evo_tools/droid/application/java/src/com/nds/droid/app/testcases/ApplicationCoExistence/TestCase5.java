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
 *  Task/Module Name        :   ApplicationCoExistence
 *  File Name               :   TestCase5.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ApplicationCoExistence;

import com.nds.core.appmgr.Application;
import com.nds.core.appmgr.ApplicationException;
import com.nds.core.appmgr.ApplicationFilter;
import com.nds.core.appmgr.ApplicationList;
import com.nds.core.appmgr.ApplicationManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Case to check the full screen mode of default application
 */
public class TestCase5 extends TestCase {

    private boolean isInvalidResponseFound = true;

    public boolean init(String sequenceId, TestCaseParam param) {

        return true;
    }

    public void execute() {
        try {
            ApplicationList currentRunningApplicationList = ApplicationManager
                    .getInstance()
                    .getApplicationList(
                            ApplicationCoExistenceUtils
                                    .getApplicationFilter(ApplicationFilter.APP_EXECUTION_MODE_STANDALONE_DEFAULT_MASK));

            for (int currentApplicationIndex = 0; currentApplicationIndex < currentRunningApplicationList
                    .size(); currentApplicationIndex++) {
                Application currentApplication = (Application) currentRunningApplicationList
                        .get(currentApplicationIndex);
                if (ApplicationCoExistenceUtils
                        .isDefaultApplication(currentApplication)
                        && currentApplication.isFullScreen()) {
                    TestLog
                            .debug("[TestCase5] [execute] Default application is in full screen mode");
                    isInvalidResponseFound = false;
                } else {
                    TestLog
                            .debug("[TestCase5] [execute] the default application is not in full screen mode");
                }
            }
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            setResult(FAIL);
        }

        if (isInvalidResponseFound) {
            TestLog
                    .debug("[TestCase5] [execute] Default application not in full screen mode ");
            setResult(FAIL);
        } else {
            TestLog
                    .debug("[TestCase5] [execute] Default application in full screen mode");
            setResult(PASS);
        }

    }

    public void unInit() {
        TestLog.debug("[TestCase5] [unInit] ");
    }

}
