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
 *  File Name               :   TestCase3.java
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
 * 
 * Start the overlay application in un focus state and set the focus to 
 * overlay application, validate the callbacks
 * 
 * The flow of events is as follows 
 * 
 * <li> 1.Create a application
 *      Callbacks <ul>: Application <b> Created </b> for overlay application </ul>
 * </li>
 * 
 * <li> 2. Start the overlay application in unfocus state
 *      Callbacks <ul>: Application <b> Unfocus </b> notification for overlay application </ul>
 * </li>
 * 
 * <li> 3. Set Focus to overlay application
 *      Callbacks <ul>: Application <b> Focus </b> notification for overlay application </ul>
 * </li>
 *
 * State transition of <b> overlay application </b> 
 * Undefined  -> Created  -> Start(Unfocus) -> Focus  -> Stopped
 *
 */

public class TestCase3 extends TestCase implements
        ApplicationStateChangeListener {

    private Application stateChangedApplication;

    private boolean isApplicationcreatedNotificationRecieved = false;

    private boolean focusStatus = false;

    private boolean isFocusNotificationRecieved = false;

    private boolean isUnfocusNotificationRecieved = false;

    public boolean init(String sequenceId, TestCaseParam param) {
        return true;
    }

    public void execute() {
        ApplicationManager.getInstance()
                .addApplicationStateChangeListener(this);

        try {
            ApplicationManager.getInstance().createApplication(
                    ApplicationCoExistenceUtils.getApplicationURL());
            stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
        } catch (ApplicationException e) {
            TestLog.debug("[TestCase3] [execute] " + e.getMessageId());
            setResult(FAIL);
        } catch (MalformedURLException e) {
            e.printStackTrace();
        }

    }

    public void unInit() {

        if (ApplicationCoExistenceUtils
                .terminateApplication(stateChangedApplication)
                && isApplicationcreatedNotificationRecieved
                && focusStatus
                && isUnfocusNotificationRecieved
                && isFocusNotificationRecieved) {
            setResult(PASS);
        } else {
            TestLog
                    .debug("[TestCase3] [unInit] Failed to reveieve required callbacks");
            setResult(FAIL);
        }

        ApplicationManager.getInstance().removeApplicationStateChangeListener(
                this);
    }

    public void applicationStateChanged(
            ApplicationStateChangeEvent appStateEvent) {

        stateChangedApplication = appStateEvent.getApplication();
        TestLog.debug("[TestCase3] [applicationStateChanged] callback recieved"
                + appStateEvent.getState());
        TestLog
                .debug("[TestCase3] [applicationStateChanged] + Changes application"
                        + stateChangedApplication.getURI());

        switch (appStateEvent.getState()) {

        case ApplicationState.CREATED:
            if (ApplicationCoExistenceUtils
                    .isOverlayApplication(stateChangedApplication)) {
                TestLog
                        .debug("[TestCase3] [applicationStateChanged] Application created"
                                + appStateEvent.getApplication());

                TestLog.debug("[TestCase3] [applicationStateChanged] "
                        + stateChangedApplication.getName());
                TestLog.debug("[TestCase3] [applicationStateChanged] "
                        + stateChangedApplication.getURI());
                isApplicationcreatedNotificationRecieved = true;
                startOverlayApplication();
            } else {
                TestLog
                        .debug("[TestCase3] [applicationStateChanged] Notification recieved for a invalid application ");
            }
            break;

        case ApplicationState.FOCUSSED:
            if (!isFocusNotificationRecieved
                    && ApplicationCoExistenceUtils
                            .isOverlayApplication(stateChangedApplication)) {
                TestLog
                        .debug("[TestCase3] [applicationStateChanged] Focus call back recieved for overlay application");
                isFocusNotificationRecieved = true;
            } else {
                TestLog
                        .debug("[TestCase3] [applicationStateChanged] Invalid focus notification recieved");
                setResult(FAIL);
            }
            break;

        case ApplicationState.UNFOCUSSED:
            if (ApplicationCoExistenceUtils
                    .isOverlayApplication(stateChangedApplication)) {
                TestLog
                        .debug("[TestCase3] [applicationStateChanged] Unfocus notification recieved for overlay application");
                isUnfocusNotificationRecieved = true;
                setFocusToOverlayApplication();
            } else if (isUnfocusNotificationRecieved
                    && ApplicationCoExistenceUtils
                            .isDefaultApplication(stateChangedApplication)) {
                TestLog
                        .debug("[TestCase3] [applicationStateChanged] Unfocus notification recieved for "
                                + "epg after setting the focus for overlay application");
                isUnfocusNotificationRecieved = true;
            } else {
                TestLog
                        .debug("[TestCase3] [applicationStateChanged] Invalid unfocus notification recieved");
                setResult(FAIL);
            }
            break;

        case ApplicationState.FAILED:
            TestLog
                    .debug("[TestCase3] [applicationStateChanged] Application creation failed");
            setResult(FAIL);
            break;

        default:
            TestLog
                    .debug("[TestCase3] [applicationStateChanged] Unexpected notification recieved");
            setResult(FAIL);
            break;

        }
    }

    private void setFocusToOverlayApplication() {
        try {
            ApplicationList runningApplicationList = ApplicationManager
                    .getInstance()
                    .getApplicationList(
                            ApplicationCoExistenceUtils
                                    .getApplicationFilter(ApplicationFilter.APP_EXECUTION_MODE_OVERLAY_MASK));

            Application overlayApplication = (Application) runningApplicationList
                    .get(ApplicationCoExistenceUtils.DEFAULT_APPLICATION_INDEX);

            focusStatus = overlayApplication.setFocus();
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            setResult(FAIL);
        }
    }

    private void startOverlayApplication() {
        if (stateChangedApplication.getExecutionMode() == ExecutionMode.OVERLAY) {
            try {
                boolean startStatus = stateChangedApplication.start(false);
                TestLog
                        .debug("[TestCase3] [applicationStateChanged] Start applicatio status"
                                + startStatus);
                stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
            } catch (ApplicationException e) {
                TestLog.debug("Err: ApplicationException" + e.getMessage());
                setResult(FAIL);
            }
        }
    }
}
