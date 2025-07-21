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
 *  File Name               :   TestCase7.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ApplicationCoExistence;

import com.nds.core.appmgr.Application;
import com.nds.core.appmgr.ApplicationException;
import com.nds.core.appmgr.ApplicationList;
import com.nds.core.appmgr.ApplicationManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Get the list of running application list without any exceptions. 
 */
public class TestCase7 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
        return true;
    }

    public void execute() {
        try {
            ApplicationList currentRunningApplicationList = ApplicationManager
                    .getInstance().getApplicationList();
            for (int currentApplicationIndex = 0; currentApplicationIndex < currentRunningApplicationList
                    .size(); currentApplicationIndex++) {
                Application currentApplication = (Application) currentRunningApplicationList
                        .get(currentApplicationIndex);
                TestLog.debug("[TestCase7] [execute] "
                        + currentApplication.getURI());
            }
            setResult(PASS);
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            setResult(FAIL);
        }
    }

    public void unInit() {
        TestLog.debug("[TestCase7] [unInit] ");
    }

}
