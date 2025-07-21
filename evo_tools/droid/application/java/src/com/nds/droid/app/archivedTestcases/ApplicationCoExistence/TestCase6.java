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
 *  File Name               :   TestCase6.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ApplicationCoExistence;

import java.net.MalformedURLException;
import java.net.URL;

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
 * Launch an overlay application without terminating the existing application
 * Different URL as the first
 * Same URL as the first
 * 
 * In both the case exception already running should be thrown
 * 
 */
public class TestCase6 extends TestCase implements
        ApplicationStateChangeListener {

    private Application stateChangedApplication;

    private boolean isInvalidResponseFound = false;

    private boolean isApplicationCreatedNotificationRecieved;

    public boolean init(String sequenceId, TestCaseParam param) {

        ApplicationManager.getInstance()
                .addApplicationStateChangeListener(this);
        try {
            createApplication(ApplicationCoExistenceUtils.getApplicationURL());
            stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
        } catch (MalformedURLException e) {
            TestLog.debug("Err: MalformedURLException" + e.getMessage());
            isInvalidResponseFound = true;
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            isInvalidResponseFound = true;
        }
        return !isInvalidResponseFound;
    }

    public void execute() {

        /*
         * Launch second overlay application using the Different URL
         */
        try {
            URL invalidApplicationUrl = new URL("file:/invalid.htm");
            createApplication(invalidApplicationUrl);
        } catch (MalformedURLException e) {
            TestLog.debug("Err: MalformedURLException" + e.getMessage());
            setResult(FAIL);
        } catch (ApplicationException e) {
            TestLog.debug("[TestCase6] [execute] Application caught"
                    + ApplicationException.getMessage((int) e.getMessageId()));

            if (e.getMessageId() == ApplicationException.APPLICATION_RUNNING) {
                setResult(PASS);
            }
        }

        /*
         * Launch overlay application using the same URL as the first
         */

        try {
            createApplication(ApplicationCoExistenceUtils.getApplicationURL());
        } catch (MalformedURLException e) {
            TestLog.debug("Err: MalformedURLException" + e.getMessage());
            setResult(FAIL);
        } catch (ApplicationException e) {
            TestLog.debug("[TestCase6] [execute] Application caught"
                    + ApplicationException.getMessage((int) e.getMessageId()));

            if (e.getMessageId() == ApplicationException.APPLICATION_RUNNING) {
                setResult(PASS);
            }
        }

    }

    public void unInit() {
        if (isApplicationCreatedNotificationRecieved) {
            ApplicationCoExistenceUtils
                    .terminateApplication(stateChangedApplication);
        } else {
            TestLog
                    .debug("[TestCase6] [unInit] Failed to recieve application creation notification ");
            setResult(FAIL);
        }
        ApplicationManager.getInstance().removeApplicationStateChangeListener(
                this);
    }

    public void applicationStateChanged(
            ApplicationStateChangeEvent appStateEvent) {

        TestLog.debug("[TestCase6] [applicationStateChanged] callback recieved"
                + appStateEvent.getState());
        stateChangedApplication = appStateEvent.getApplication();

        if (appStateEvent.getState() == ApplicationState.CREATED) {
            isApplicationCreatedNotificationRecieved = true;
            TestLog
                    .debug("[TestCase6] [applicationStateChanged] Application created"
                            + appStateEvent.getApplication());

            TestLog.debug("[TestCase6] [applicationStateChanged] "
                    + stateChangedApplication.getName());
            TestLog.debug("[TestCase6] [applicationStateChanged] "
                    + stateChangedApplication.getURI());
        } else if (appStateEvent.getState() == ApplicationState.FAILED) {
            TestLog
                    .debug("[TestCase6] [applicationStateChanged] Application creation failed");
            setResult(FAIL);
        } else {
            TestLog
                    .debug("[TestCase6] [applicationStateChanged] Invalid notification found ");
            setResult(FAIL);
        }
    }

    private void createApplication(URL applicationUrl)
            throws ApplicationException {

        TestLog.debug("[TestCase6] [execute] creating url");
        ApplicationManager.getInstance()
                .addApplicationStateChangeListener(this);
        ApplicationManager.getInstance().createApplication(applicationUrl);
        stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
    }

}
