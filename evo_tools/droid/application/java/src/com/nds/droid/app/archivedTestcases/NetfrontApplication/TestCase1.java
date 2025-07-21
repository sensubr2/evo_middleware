package com.nds.droid.app.testcases.NetfrontApplication;

import java.awt.Rectangle;
import java.net.MalformedURLException;
import java.net.URL;

import com.nds.core.CoreApp;

import com.nds.core.appmgr.Application;
import com.nds.core.appmgr.Application.ExecutionMode;
import com.nds.core.appmgr.ApplicationConfig;
import com.nds.core.appmgr.ApplicationException;
import com.nds.core.appmgr.ApplicationManager;
import com.nds.core.appmgr.ApplicationMessage;
import com.nds.core.appmgr.ApplicationMessageListener;
import com.nds.core.appmgr.ApplicationState;
import com.nds.core.appmgr.ApplicationStateChangeEvent;
import com.nds.core.appmgr.ApplicationStateChangeListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 *
 * Start the netfront overlay application to trigger thr netfront automated test cases.
 *
 * The flow of events is as follows
 *
 * <li> 1.Create a application
 *      Callbacks <ul>: Application <b> Created </b> for netfront overlay application </ul>
 * </li>
 *
 * <li> 2. Start the overlay application.
 * <li>
 *
 * <li>3. Stop the overlay application
 *		Callbacks <ul>: Application <b> Destroyed
 * </li>
 * State transition of <b> overlay application </b>
 * Undefined  -> Created  -> Start -> Stopped
 *
 */

public class TestCase1 extends TestCase implements
        ApplicationStateChangeListener, ApplicationMessageListener  {

    private Application stateChangedApplication;

	private boolean isApplicationcreatedNotificationRecieved = false;
	private boolean isTestcasepassed = false;
	private boolean isApplicationdestroyNotificationReceived = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		return true;
    }

    public void execute() {

		ApplicationManager.getInstance()
				.addApplicationStateChangeListener(this);
		ApplicationManager.getInstance().addApplicationMessageListener(this);
		ApplicationConfig appConfig = new ApplicationConfig();
		Rectangle Rect = new Rectangle(0, 0, 720, 576);
		Object appData = new Object();
		try {
			URL url=NetfrontApplication.getApplicationURL();
			appConfig.setURL(url);
		} catch (MalformedURLException e1) {
			  TestLog.debug("[TestCase1] [execute] MalformedURLException");
			e1.printStackTrace();
		}
		appConfig.setForceCreate(true);
		appConfig.setGraphicsInputWindow(Rect);
		appConfig.setGraphicsOutputWindow(Rect);
		appConfig.setEngineType(CoreApp.ADVANCED_ENGINE);
		appConfig.setAppData(appData);
		try {
			ApplicationManager.getInstance().createApplication(appConfig);
			stall(NetfrontApplication.END_WAIT);
		} catch (ApplicationException e) {
			TestLog.debug("[TestCase1] [execute] " + e.getMessageId());
			setResult(FAIL);
		}
	}

	public void unInit() {

        if (isApplicationdestroyNotificationReceived && isApplicationcreatedNotificationRecieved && isTestcasepassed){
            setResult(PASS);
        } else {
            TestLog.debug("[TestCase1] [unInit] Failed to Run the Netfront Testcases");
            setResult(FAIL);
        }
		ApplicationManager.getInstance().removeApplicationMessageListener(this);
        ApplicationManager.getInstance().removeApplicationStateChangeListener(this);
    }

	public void messageReceived(ApplicationMessage appMessage) {
        if (appMessage != null) {

            try {
                String message = new String(appMessage.getMessage());
				if (message != null) {
					boolean result_flag = message.equals("PASSED");
					if(result_flag)
					{
							isTestcasepassed = true;
					}
					TestLog.debug("[TestCase1] [messageReceived] Recieved message successfully : "
                                     + message);
                } else {
                    TestLog.debug("[TestCase1] [messageReceived] Message recieved is null");

                }

          	} catch (ApplicationException e) {
                TestLog.debug("Err: ApplicationException" + e.getMessage());
                setResult(FAIL);
            }

        }
    }

	/* This method will receive the application state change notifications, based on proper notification Netfront test Application
	  will be triggered */

    public void applicationStateChanged(
            ApplicationStateChangeEvent appStateEvent) {

        stateChangedApplication = appStateEvent.getApplication();
        TestLog.debug("[TestCase1] [applicationStateChanged] callback recieved"
                + appStateEvent.getState());
        TestLog.debug("[TestCase1] [applicationStateChanged] + Changes application"
                        + stateChangedApplication.getURI());

        switch (appStateEvent.getState()) {

        case ApplicationState.CREATED:
            if (NetfrontApplication
                    .isOverlayApplication(stateChangedApplication)) {
                TestLog.debug("[TestCase1] [applicationStateChanged] Application created"
                                + appStateEvent.getApplication());

                TestLog.debug("[TestCase1] [applicationStateChanged] "
                        + stateChangedApplication.getName());
                TestLog.debug("[TestCase1] [applicationStateChanged] "
                        + stateChangedApplication.getURI());
                isApplicationcreatedNotificationRecieved = true;
				TestLog.debug("overlay NF application started");
                startOverlayApplication();
            } else {

                TestLog.debug("[TestCase1] [applicationStateChanged] Notification recieved for a invalid application ");
            }
            break;

		case ApplicationState.FAILED:
            TestLog.debug("[TestCase1] [applicationStateChanged] Application creation failed");
            setResult(FAIL);
			stall(0);
            break;

		case ApplicationState.STOPPED:
			isApplicationdestroyNotificationReceived = true;
			TestLog.debug("[TestCase1] [applicationStateChanged] Application destroyed");
			stall(NetfrontApplication.END_WAIT);
			break;

        default:
            TestLog.debug("[TestCase3] [applicationStateChanged] Unexpected notification recieved");
			break;

        }
    }

	private void startOverlayApplication() {
        if (stateChangedApplication.getExecutionMode() == ExecutionMode.OVERLAY) {
            try {
                boolean startStatus = stateChangedApplication.start(false);
                TestLog.debug("[TestCase1] [applicationStateChanged] Start application status"
                                 + startStatus);
                stall(NetfrontApplication.DEFAULT_WAIT);
            } catch (ApplicationException e) {
                TestLog.debug("Err: ApplicationException" + e.getMessage());
                setResult(FAIL);
            }
        }
    }
}

