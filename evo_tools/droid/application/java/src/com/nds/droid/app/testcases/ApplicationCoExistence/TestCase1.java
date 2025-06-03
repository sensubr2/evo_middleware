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
 *  File Name               :   TestCase1.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ApplicationCoExistence;

import java.net.MalformedURLException;

import com.nds.core.appmgr.Application;
import com.nds.core.appmgr.ApplicationException;
import com.nds.core.appmgr.ApplicationManager;
import com.nds.core.appmgr.ApplicationState;
import com.nds.core.appmgr.ApplicationStateChangeEvent;
import com.nds.core.appmgr.ApplicationStateChangeListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Create a Overlay application
 * 
 * The flow of events is as follows 
 * 
 * <li> 1.Create a application
 *      Callbacks <ul>: Application <b> Created </b> for overlay application </ul>
 * </li>
 *
 * State transition of <b> overlay application </b>
 *   
 * Undefined  -> Created
 * 
 */

public class TestCase1 extends TestCase implements
        ApplicationStateChangeListener {

    private Application stateChangedApplication;

    private boolean isApplicationcreatedNotificationReceieved = false;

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
            TestLog.debug("[TestCase1] [execute] " + e.getMessageId());
            setResult(FAIL);
        } catch (MalformedURLException e) {
            e.printStackTrace();
        }

    }

    public void unInit() {

        if (isApplicationcreatedNotificationReceieved) {
            setResult(PASS);
        } else {
            TestLog
                    .info("[TestCase1] [unInit] Failed to get application creation notification");
            setResult(FAIL);
        }
        ApplicationCoExistenceUtils
                .terminateApplication(stateChangedApplication);

        ApplicationManager.getInstance().removeApplicationStateChangeListener(
                this);
    }

    public void applicationStateChanged(
            ApplicationStateChangeEvent appStateEvent) {

        stateChangedApplication = appStateEvent.getApplication();
        TestLog.debug("[TestCase1] [applicationStateChanged] callback recieved"
                + appStateEvent.getState());
        TestLog
                .debug("[TestCase1] [applicationStateChanged] + Changes application"
                        + stateChangedApplication.getURI());

        if (appStateEvent.getState() == ApplicationState.CREATED) {
            if (ApplicationCoExistenceUtils
                    .isOverlayApplication(stateChangedApplication)) {
                TestLog
                        .debug("[TestCase1] [applicationStateChanged] Application created"
                                + appStateEvent.getApplication());

                TestLog.debug("[TestCase1] [applicationStateChanged] "
                        + stateChangedApplication.getName());
                TestLog.debug("[TestCase1] [applicationStateChanged] "
                        + stateChangedApplication.getURI());
                isApplicationcreatedNotificationReceieved = true;
            }
        } else if (appStateEvent.getState() == ApplicationState.FAILED) {
            TestLog
                    .debug("[TestCase1] [applicationStateChanged] Application creation failed");
            setResult(FAIL);
        } else {
            TestLog
                    .debug("[TestCase1] [applicationStateChanged] Unexpected notification recieved");
            setResult(FAIL);
        }
    }

}
