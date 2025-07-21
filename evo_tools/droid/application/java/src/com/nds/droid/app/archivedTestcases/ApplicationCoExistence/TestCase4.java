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
 *  File Name               :   TestCase4.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ApplicationCoExistence;

import java.net.MalformedURLException;

import com.nds.core.appmgr.Application;
import com.nds.core.appmgr.ApplicationException;
import com.nds.core.appmgr.ApplicationFilter;
import com.nds.core.appmgr.ApplicationList;
import com.nds.core.appmgr.ApplicationManager;
import com.nds.core.appmgr.ApplicationState;
import com.nds.core.appmgr.ApplicationStateChangeEvent;
import com.nds.core.appmgr.ApplicationStateChangeListener;
import com.nds.core.appmgr.Application.ExecutionMode;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/** 
 * Validate the Application filter
 * 1. ApplicationFilter.APP_EXECUTION_MODE_OVERLAY_MASK
 * 2. ApplicationFilter.APP_EXECUTION_MODE_OVERLAY_MASK
 */

public class TestCase4 extends TestCase implements
        ApplicationStateChangeListener {

    private Application stateChangedApplication;

    private boolean isApplicationCreationNotificationRecieved;

    public boolean init(String sequenceId, TestCaseParam param) {
        try {
            ApplicationCoExistenceUtils.applicationManager
                    .addApplicationStateChangeListener(this);
            ApplicationCoExistenceUtils.applicationManager
                    .createApplication(ApplicationCoExistenceUtils
                            .getApplicationURL());
            stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
        } catch (MalformedURLException e) {
            TestLog.debug("Err: MalformedURLException" + e.getMessage());
            setResult(FAIL);
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            setResult(FAIL);
        }
        return true;
    }

    public void execute() {

        boolean isInvalidApplicationFound = false;
        isInvalidApplicationFound = isApplicationListValid(
                ApplicationFilter.APP_EXECUTION_MODE_STANDALONE_DEFAULT_MASK,
                ExecutionMode.STANDALONE_DEFAULT);

        if (isInvalidApplicationFound) {
            TestLog
                    .debug("[TestCase4] [execute] Failed to filter the applications based on the fiter set");
            setResult(FAIL);
        } else {
            isInvalidApplicationFound = isApplicationListValid(
                    ApplicationFilter.APP_EXECUTION_MODE_OVERLAY_MASK,
                    ExecutionMode.OVERLAY);
        }
        if (isInvalidApplicationFound) {
            setResult(FAIL);
        } else {
            setResult(PASS);
        }
    }

    private boolean isApplicationListValid(int applicationFilter,
            int expectedExecutionMode) {

        boolean isInvalidApplicationFound = false;
        try {
            ApplicationList currentRunningApplicationList = ApplicationCoExistenceUtils.applicationManager
                    .getApplicationList(ApplicationCoExistenceUtils
                            .getApplicationFilter(applicationFilter));
            for (int currentApplicationIndex = 0; currentApplicationIndex < currentRunningApplicationList
                    .size(); currentApplicationIndex++) {
                Application currentApplication = (Application) currentRunningApplicationList
                        .get(currentApplicationIndex);
                if (currentApplication.getExecutionMode() != expectedExecutionMode) {
                    isInvalidApplicationFound = true;
                    break;
                }
            }
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            setResult(FAIL);
        }
        return isInvalidApplicationFound;
    }

    public void applicationStateChanged(
            ApplicationStateChangeEvent appStateEvent) {
        TestLog.debug("[TestCase4.responseHandler] [applicationStateChanged] "
                + appStateEvent.getState() + "Application object"
                + appStateEvent.getApplication());
        stateChangedApplication = appStateEvent.getApplication();

        if (appStateEvent.getState() == ApplicationState.CREATED) {
            TestLog
                    .debug("[TestCase4.responseHandler] [applicationStateChanged] "
                            + "Application creation notification recieved");
            isApplicationCreationNotificationRecieved = true;
        } else if (appStateEvent.getState() == ApplicationState.FAILED) {
            TestLog
                    .debug("[TestCase4.responseHandler] [applicationStateChanged] "
                            + "Application creation failed");
            setResult(FAIL);
        }
    }

    public void unInit() {

        if (isApplicationCreationNotificationRecieved) {
            ApplicationCoExistenceUtils
                    .terminateApplication(stateChangedApplication);
            // De - register the application state change listener
        }
        ApplicationManager.getInstance().removeApplicationStateChangeListener(
                this);
    }
}
