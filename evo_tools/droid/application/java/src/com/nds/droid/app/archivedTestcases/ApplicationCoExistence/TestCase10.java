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
 *  File Name               :   TestCase10.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ApplicationCoExistence;

import java.net.MalformedURLException;

import com.nds.core.appmgr.Application;
import com.nds.core.appmgr.ApplicationException;
import com.nds.core.appmgr.ApplicationList;
import com.nds.core.appmgr.ApplicationManager;
import com.nds.core.appmgr.ApplicationState;
import com.nds.core.appmgr.ApplicationStateChangeEvent;
import com.nds.core.appmgr.ApplicationStateChangeListener;
import com.nds.core.appmgr.Application.ExecutionMode;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * The running application count should be always less than 
 * Maximum application running count read from the XML 
 * 
 */
public class TestCase10 extends TestCase implements
        ApplicationStateChangeListener {

    private Application stateChangedApplication;

    private boolean isExceptionCaught = false;

    private int maximumApplicationCount;

    private boolean isApplicationNotificationRecieved = false;

    public boolean init(String sequenceId, TestCaseParam param) {
        ApplicationManager.getInstance()
                .addApplicationStateChangeListener(this);
        maximumApplicationCount = ParameterExtractor.getIntParamValue(param,
                "max_application_count");
        try {
            ApplicationManager.getInstance().createApplication(
                    ApplicationCoExistenceUtils.getApplicationURL());
            stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
        } catch (ApplicationException e) {
            TestLog.debug("[TestCase10] [execute] " + e.getMessageId());
            isExceptionCaught = true;
        } catch (MalformedURLException e) {
            isExceptionCaught = true;
        }
        return !isExceptionCaught;
    }

    public void execute() {
        try {
            ApplicationList currentRunningApplicationList = ApplicationManager
                    .getInstance().getApplicationList();
            if (currentRunningApplicationList.size() > maximumApplicationCount) {
                TestLog
                        .debug("[TestCase10] [execute] The number of running application "
                                + "is greater than maximum application count");
                setResult(FAIL);
            } else {
                TestLog.debug("[TestCase10] [execute] Application count is "
                        + currentRunningApplicationList.size());
                setResult(PASS);
            }
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            setResult(FAIL);

        }
    }

    public void unInit() {
        if (isApplicationNotificationRecieved) {
            ApplicationCoExistenceUtils
                    .terminateApplication(stateChangedApplication);
        } else {
            TestLog
                    .info("[TestCase10] [unInit] Failed to get application creation notification ");
            setResult(FAIL);
        }
        ApplicationManager.getInstance().removeApplicationStateChangeListener(
                this);
    }

    public void applicationStateChanged(
            ApplicationStateChangeEvent appStateEvent) {

        stateChangedApplication = appStateEvent.getApplication();

        TestLog
                .debug("[TestCase10] [applicationStateChanged] callback recieved"
                        + appStateEvent.getState());

        if (appStateEvent.getState() == ApplicationState.CREATED) {
            TestLog
                    .debug("[ApplicationCoExisistance] [applicationStateChanged] Application created"
                            + appStateEvent.getApplication());
            isApplicationNotificationRecieved = true;
        } else if (appStateEvent.getState() == ApplicationState.FOCUSSED
                && stateChangedApplication.getExecutionMode() == ExecutionMode.OVERLAY) {
            TestLog.debug("[TestCase10] [applicationStateChanged] ");
        } else if (appStateEvent.getState() == ApplicationState.FAILED) {
            TestLog
                    .debug("[TestCase10] [applicationStateChanged] Application creation failed");
        }
    }

}
