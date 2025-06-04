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
 *  File Name               :   TestCase8.java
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
 * Running application count should be properly reflected
 * before and after launch of an overlay application
 * 
 */
public class TestCase8 extends TestCase implements
        ApplicationStateChangeListener {

    private int initialApplicationCount = 0;

    private Application stateChangedApplication;

    boolean terminateStatus = false;

    public boolean init(String sequenceId, TestCaseParam param) {

        return true;
    }

    public void execute() {
        ApplicationManager.getInstance()
                .addApplicationStateChangeListener(this);

        try {
            initialApplicationCount = ApplicationManager.getInstance()
                    .getApplicationList().size();
            TestLog
                    .debug("[TestCase8] [execute] The size of running application before launching overlay application"
                            + initialApplicationCount);
            ApplicationManager.getInstance().createApplication(
                    ApplicationCoExistenceUtils.getApplicationURL());
            stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            setResult(FAIL);
        } catch (MalformedURLException e) {
            e.printStackTrace();
        }
    }

    public void unInit() {

        ApplicationManager.getInstance().removeApplicationStateChangeListener(
                this);
    }

    public void applicationStateChanged(
            ApplicationStateChangeEvent appStateEvent) {

        TestLog.debug("[TestCase8] [applicationStateChanged] response object"
                + appStateEvent);
        TestLog.debug("[TestCase8] [applicationStateChanged] callback recieved"
                + appStateEvent.getState());
        stateChangedApplication = appStateEvent.getApplication();

        if (appStateEvent.getState() == ApplicationState.CREATED) {
            validateAppCountAfterApplicationCreation();
            try {
                terminateStatus = stateChangedApplication.terminate();
            } catch (ApplicationException e) {
                TestLog.debug("Err: ApplicationException" + e.getMessage());
                setResult(FAIL);
            }
        } else if (appStateEvent.getState() == ApplicationState.STOPPED
                && ApplicationCoExistenceUtils
                        .isOverlayApplication(stateChangedApplication)) {
        } else if (appStateEvent.getState() == ApplicationState.FOCUSSED
                && ApplicationCoExistenceUtils
                        .isDefaultApplication(stateChangedApplication)) {
            TestLog
                    .debug("[TestCase8] [applicationStateChanged] Application Termination successful");
            validateAppCountAfterApplicationTermination(stateChangedApplication);
        } else {
            TestLog
                    .debug("[TestCase8] [applicationStateChanged] Invalid notification recieved");
            setResult(FAIL);
        }
    }

    private void validateAppCountAfterApplicationCreation() {
        try {
            if (ApplicationManager.getInstance().getApplicationList().size() == initialApplicationCount + 1) {
                TestLog
                        .debug("[TestCase8] [ApplicationCoExisistance] The size of the application list after application creation"
                                + ApplicationManager.getInstance()
                                        .getApplicationList().size());
            } else {
                TestLog
                        .debug("[TestCase8] [ApplicationCoExisistance] The size of the application list is not incremented by 1"
                                + ApplicationManager.getInstance()
                                        .getApplicationList().size());
                setResult(FAIL);
            }

        } catch (ApplicationException e) {
            TestLog
                    .debug("[TestCase8] [applicationStateChanged] Application exceptio"
                            + e.getMessageId());
        }
    }

    private void validateAppCountAfterApplicationTermination(
            Application stateChangeApplication) {
        try {
            if (ApplicationManager.getInstance().getApplicationList().size() == initialApplicationCount) {
                TestLog
                        .debug("[TestCase8] [ApplicationCoExisistance] The size of the application list after application termination"
                                + ApplicationManager.getInstance()
                                        .getApplicationList().size()
                                + "Terminatestatus" + terminateStatus);
                setResult(PASS);
            } else {
                TestLog
                        .debug("[TestCase8] [ApplicationCoExisistance] The size of the application list after application Termination"
                                + ApplicationManager.getInstance()
                                        .getApplicationList().size()
                                + "Terminate status" + terminateStatus);
                setResult(FAIL);
            }
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            setResult(FAIL);
        }

    }
}
