/* ***************************************************************************
 *  Copyright (c) 2002-2003  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.appmgr.Application object implementation
 *  File Name           :  Application.java
 *  Author              :  Satish Ambati
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.12  $$Author:   gibsonw  $$Date:   Sep 09 2003 15:16:36  $
 *
 ******************************************************************************/

package com.nds.core.appmgr;

import java.awt.Rectangle;

import com.nds.core.FeatureNotSupportedException;

/**
 * An <code> Application </code> is an abstract class that represents an
 * launched Application.
 */
public class Application {
//[FEATURE_OVERLAY_APP_START]//
    private Object appData;

	private String uri;

	private int applicationID;

	private int providerID;

	private int applicationType;

	private int handleID;

	private int excutionMode;

	private int x;

	private int y;

	private int width;

	private int height;

	private boolean isFullScreen;
//[FEATURE_OVERLAY_APP_END]//

	/* Illegal handle value for application handle */
	protected static final int ILLEGAL_APPLICATION_HANDLE = 0xFFFFFFFF;

	/** Possible execution modes of the application */
	public interface ExecutionMode {
		/**
		 * An Application running in Overlay mode.
		 */
		public static final int OVERLAY = 0;

		/**
		 * An StandAlone default/Master application
		 */
		public static final int STANDALONE_DEFAULT = 1;

		/**
		 * An StandAlone application.
		 * <li> This Application runs in exclusive mode.</li>
		 */
		public static final int STANDALONE = 2;

		/**
		 * An shared osd mode application.
		 * <li> This Application shares the OSD area with other application/s.</li>
		 */
		public static final int SHARED_OSD = 3;
	}

	/** Application negotiable constants */
	/** Application request negotiable */
	public static final byte NEGOTIABLE = 0;

	/** Application request non negotiable */
	public static final byte NON_NEGOTIABLE = 1;

	/* Application constructor */
	protected Application() {
		/* Default Constructor */
	}

	/**
	 * Gets the Application Info by the application handleID.
	 */
	protected Application(int handleID) {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			this.handleID = handleID;
			natGetApplicationObject(this);
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * returns the URI of the application.
	 *
	 * @return The URI of the application.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public String getURI() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return this.uri;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * returns the current state of the application.
	 *
	 * @return Valid return values are from {@link ApplicationState}
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public int getState() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return natGetApplicationState(this.handleID);
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * returns the type of the application.
	 *
	 * @return Valid return values are from {@link ApplicationType}
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public int getType() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return this.applicationType;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * returns the application execution type.
	 *
	 * @return app type - return values are from
	 *         {@link Application.ExecutionMode}
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 *
	 */
	public int getExecutionMode() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return this.excutionMode;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Starts the application in default focussed mode. This function should be
	 * called after app manager notifies application creation via the
	 * {@link ApplicationStateChangeListener}. <br>
	 * Note:
	 * <li>The default application cannot be started</li>
	 *
	 * @return boolean - Returns the status of the call true on Success & false
	 *         on failure
	 * @throws ApplicationException
	 *             if there is no permission throws
	 *             {@link ApplicationException#PERMISSION_DENIED}
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public boolean start() throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return this.start(true);
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}

	}

	/**
	 * Starts the application. This function should be called after app manager
	 * notifies application creation via the
	 * {@link ApplicationStateChangeListener}. <br>
	 * Note:
	 * <li>The default application cannot be started</li>
	 *</ul>
	 *
	 * @param isFocus
	 *            Specifies if the initial state in which the application is starting
	 * <br> TRUE - Application starts in {@link ApplicationState#FOCUSSED} state &
	 * FALSE - Application starts in {@link ApplicationState#UNFOCUSSED} state.
	 * @return boolean - Returns the status of the call true on Success & false
	 *         on failure
	 * @throws ApplicationException
	 *             if there is no permission throws
	 *             {@link ApplicationException#PERMISSION_DENIED}
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public boolean start(boolean isFocus) throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{

			if (this.excutionMode == ExecutionMode.STANDALONE_DEFAULT
					|| (getState() != ApplicationState.CREATED)) {
				throw new ApplicationException(
						ApplicationException.PERMISSION_DENIED);
			}

			return natStartApplication(this.handleID, isFocus);
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Terminates the application. The request to terminate the application is
	 * passed to the application engine which is hosting it. The application
	 * engine used to execute the specified application may be terminated, if no
	 * other application instances are using it. If the calling application does
	 * not have permission to terminate other applications, an error will occur.
	 * The application manager maintains a list of applications and the
	 * application engine used to host it. Once an application has been
	 * terminated successfully, the app manager shall remove the application
	 * from this list. Once the application has been terminated, the application
	 * should no longer call methods on the {@link Application} object
	 * reference. <br>
	 * Note:
	 * <ul>
	 * <li>The default application cannot be terminated.</li>
	 * <li>An application is permitted to terminate itself.</li>
	 * </ul>
	 *
	 * @return boolean - Returns the status of the call true on Success & false
	 *         on failure
	 *
	 * @throws ApplicationException
	 *             if there is no permission throws
	 *             {@link ApplicationException#PERMISSION_DENIED}
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public boolean terminate() throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			boolean retValue = false;
			if (this.excutionMode == ExecutionMode.STANDALONE_DEFAULT) {
				throw new ApplicationException(
						ApplicationException.PERMISSION_DENIED);
			}
			retValue = natTerminateApplication(this.handleID);

			return retValue;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}
	
      /**
	 * Terminates the application process. The request to terminate the application is
	 * passed to the application engine which is hosting it. The application
	 * engine used to execute the specified application may be terminated, if no
	 * other application instances are using it. If the calling application does
	 * not have permission to terminate other applications, an error will occur.
	 * The application manager maintains a list of applications and the
	 * application engine used to host it. Once an application has been
	 * terminated successfully, the app manager shall remove the application
	 * from this list. Once the application has been terminated, the application
	 * should no longer call methods on the {@link Application} object
	 * reference. <br>
	 * Note:
	 * <ul>
	 * <li>The default application cannot be terminated.</li>
	 * <li>An application is permitted to terminate itself.</li>
	 * </ul>
	 *
	 * @return boolean - Returns the status of the call true on Success & false
	 *         on failure
	 *
	 * @throws ApplicationException
	 *             if there is no permission throws
	 *             {@link ApplicationException#PERMISSION_DENIED}
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public boolean terminateAppProcess() throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			boolean retValue = false;
			if (this.excutionMode == ExecutionMode.STANDALONE_DEFAULT) {
				throw new ApplicationException(
						ApplicationException.PERMISSION_DENIED);
			}
			retValue = natTerminateApplicationProcess(this.handleID,true);

			return retValue;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Hides the application. The application engine used to execute the
	 * application will receive a message informing it to hide the application.
	 * The application engine is then responsible for informing the application
	 * that is going to be hidden. This permits the application to perform
	 * whatever application-specific actions it needs to do to go into a hidden
	 * state.<br>
	 * A hidden application remains loaded in memory, continues to execute,
	 * receive no events and not displayed on the screen. The request to hide an
	 * application can be either negotiable or non-negotiable. An application
	 * may refuse a negotiable hide request, however a non-negotiable hide
	 * request cannot be refused. An application which is already hidden cannot
	 * be hidden. <br>
	 *
	 * Note:
	 * <ul>
	 * <li>It shall not be possible to hide the default application.</li>
	 * <li>If the current calling application does not have permission to hide
	 * other applications, an {@link ApplicationException#PERMISSION_DENIED}
	 * will be thrown.</li>
	 * </ul>
	 *
	 * @param flags
	 *            Specifies if the pause is negotiable or non-negotiable. Valid
	 *            values are from {@link Application#NEGOTIABLE}
	 * @return boolean - Returns the status of the call true on Success & false
	 *         on failure
	 * @throws ApplicationException
	 *             if there is no permission throws {@link ApplicationException#PERMISSION_DENIED}.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public boolean hide(int flags) throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			final int currentState = getState();
			if ((currentState != ApplicationState.FOCUSSED)
					&& (currentState != ApplicationState.UNFOCUSSED)) {
				throw new ApplicationException(
						ApplicationException.PERMISSION_DENIED);
			}
			return natHideApplication(this.handleID, flags);
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Shows/Restores the application from hidden state. The application engine
	 * used to execute the application will receive the notification to show the
	 * application. It then informs the application to show itself. This allows
	 * the application to perform whatever application-specific actions it needs
	 * to take to show itself. If the application is not hidden this call will
	 * have no impact.
	 *
	 * @param focus
	 *            <li> true - to set the focus of the application after it is
	 *            visible </li>
	 *            <li> false - to show the application but not to be focussed
	 *            </li>
	 * @return boolean - Returns the status of the call true on Success & false
	 *         on failure
	 * @throws ApplicationException
	 *             if there is no permission throws {@link ApplicationException#PERMISSION_DENIED}.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public boolean show(boolean focus) throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if (getState() != ApplicationState.HIDDEN) {
				throw new ApplicationException(
						ApplicationException.PERMISSION_DENIED);
			}
			return natShowApplication(this.handleID, focus);
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Sets the application focus state. This sets the application focus
	 * information with app manager. The correspoding application engine will
	 * receive this inforamtion.
	 *
	 * @return boolean - Returns the status of the call true on Success & false
	 *         on failure
	 * @throws ApplicationException
	 *             if there is no permission throws
	 *             {@link ApplicationException#PERMISSION_DENIED}
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public boolean setFocus() throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			final int currentState = getState();
			if (currentState != ApplicationState.UNFOCUSSED) {
				throw new ApplicationException(
						ApplicationException.PERMISSION_DENIED);
			}
			return natSetApplicationFocus(this.handleID);
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Pauses the application. The application engine used to execute the
	 * application will receive a message informing it to pause the application.
	 * The application engine is then responsible for informing the application
	 * that is going to be paused. This permits the application to perform
	 * whatever application-specific actions it needs to do to go into a paused
	 * state.<br>
	 * The request to pause an application can be either negotiable or
	 * non-negotiable. An application may refuse a negotiable pause request,
	 * however a non-negotiable pause request cannot be refused.<br>
	 * Note:
	 * <ul>
	 * <li>A paused application remains loaded in memory.</li>
	 * <li>It shall not be possible to pause the default application.</li>
	 * <li>If the current calling application does not have permission to pause
	 * other applications, an {@link  ApplicationException#PERMISSION_DENIED}
	 * shall be thrown.</li>
	 * </ul>
	 *
	 * @param flags
	 *            Specifies if the pause is negotiable or non-negotiable. Valid
	 *            values are from {@link Application}
	 * @return boolean - Returns the status of the call true on Success & false
	 *         on failure
	 * @throws ApplicationException
	 *             If the application cannot be paused due to a restriction of
	 *             the application engine hosting the application.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public boolean pause(int flags) throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			throw new ApplicationException(ApplicationException.PERMISSION_DENIED);
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Resumes the application from Paused state. The application engine used to
	 * execute the application will receive the notification to resume the
	 * specified application. It then informs the application to resume itself.
	 * This allows the application to perform whatever application-specific
	 * actions it needs to take to resume itself. If the current application
	 * does not have permission to resume other applications an
	 * {@link  ApplicationException#PERMISSION_DENIED} will be thrown. If the
	 * application engine is not paused (i.e. already resuming or running) there
	 * will be no effect of this call.
	 *
	 * @param focus
	 *            <li>true - to set the focus of the application.</li>
	 *            <li>false - to show the application but not to be focussed
	 *            </li>
	 * @return boolean - Returns the status of the call true on Success & false
	 *         on failure
	 * @throws ApplicationException
	 *             If the application cannot be resumed due to a restriction of
	 *             the application engine hosting the application.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public boolean resume(boolean focus) throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			throw new ApplicationException(ApplicationException.PERMISSION_DENIED);
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Allows for a message to be sent to this application. A message is defined
	 * as a number of bytes. Sending a message is a synchronous operation, which
	 * means the method only returns once the message has been delivered
	 * successfully to the application Queue, or has failed. The message is not
	 * guaranteed to be received by the application. <br>
	 * Note:
	 * <ul>
	 * <li> The Applications callback/listener method will be called
	 * asynchronously to notify this message. </li>
	 * </ul>
	 *
	 * @param messagePayload
	 *            An array of bytes that contains the message to be sent.
	 * @throws ApplicationException
	 *             If fails to deliver the message to the Queue throws
	 *             {@link ApplicationException#SEND_MESSAGE_FAILED}
	 * @see com.nds.core.appmgr.ApplicationManager#addApplicationMessageListener(
	 *      ApplicationMessageListener)
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 *
	 */
	public void sendMessage(byte[] messagePayload) throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if (natSendApplicationMessage(this.handleID, messagePayload) != true) {
				throw new ApplicationException(
						ApplicationException.SEND_MESSAGE_FAILED);
			}
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Allows for a message to be sent to this application.The message is
	 * abstracted using the class ApplicationMessage.This interface is added to
	 * support webIntent feature.But can also be used to send normal messages as
	 * in the earlier case. Note:
	 * <ul>
	 * <li>The Applications callback/listener method will be called
	 * asynchronously to notify this message.</li>
	 * </ul>
	 *
	 * @param msg
	 *            An object of {@link ApplicationMessage}
	 * @throws ApplicationException
	 *             If fails to deliver the message to the Queue throws
	 *             {@link ApplicationException#SEND_MESSAGE_FAILED}
	 * @see com.nds.core.appmgr.ApplicationManager#addApplicationMessageListener(
	 *      ApplicationMessageListener)
	 * @throws com.nds.core.FeatureNotSupportedException
	 *             if FEATURE_OVERLAY_APP is not available.
	 *
	 */
	public void sendMessage(ApplicationMessage msg) throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if (msg.getType() == ApplicationMessage.APPLICATION_MESSAGE_TYPE_NORMAL) {
				if (natSendApplicationMessage(this.handleID, msg.getMessage()) != true) {
					throw new ApplicationException(ApplicationException.SEND_MESSAGE_FAILED);
				}
			} else {
				if (natSendMessage(msg) != true) {
					throw new ApplicationException(ApplicationException.SEND_MESSAGE_FAILED);
				}
			}
		} else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Gets the OSD Bounds(x coordinate, y coordinate, Height, Width) of the
	 * application. <li>The OSD bounds values are dependent on the
	 * ResolutionType#TYPE_SD Or ResolutionType#TYPE_HD at application loading
	 * time.</li> <li>Any change in current display resolution has no effect on
	 * the OSD bound values. Application should be re started to match the
	 * current display resolution</li>
	 *
	 * @return the rectangle object
	 * @see com.nds.core.appmgr.Application#isFullScreen()
	 * @throws com.nds.core.FeatureNotSupportedException
	 *             if FEATURE_OVERLAY_APP is not available.
	 */
	public Rectangle getBounds() {
		//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return new Rectangle(x, y, width, height);
		} else
		//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Gets the name of this application
	 *
	 * @return application name
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public String getName() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return null;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Gets reference of the application that launched this application or null
	 * if this is the default application.
	 *
	 * @return reference of the parent application or NULL if this is the
	 *         default application.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public Application getParent() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return null;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Gets the application provider id.
	 *
	 * @return Valid provider id
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public int getProviderId() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return this.providerID;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Gets the application identifier.
	 *
	 * @return Valid application id
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public int getApplicationId() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return this.applicationID;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Tells whether the application uses the full screen OSD or not.
	 * This data is read from the application configuration file.
	 *
	 * @return TRUE - if the application uses full screen OSD and
	 * FALSE - application is not full screen OSD.
	 *
	 * @see com.nds.core.appmgr.Application#getBounds()
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public boolean isFullScreen() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return this.isFullScreen;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Gets the appData Object, set while creating application using ApplicationConfig.setAppData().
	 * @link com.nds.core.appmgr.ApplicationConfig#setAppData(Object) .
	 *
	 *@return Object which was set while creating application.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public Object getAppData() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return this.appData;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * **************** Native functions ****************
	 */

//[FEATURE_OVERLAY_APP_START]//
	/**
	 * Gets the Application information
	 */
	private static native boolean natGetApplicationObject(Application appImpl);

	/**
	 * Set application focus
	 */
	private static native boolean natSetApplicationFocus(int handleID);

	/**
	 * starts the application
	 */
	private static native boolean natStartApplication(int handleID,
			boolean isFocus);

	/**
	 * terminates the application
	 */
	private static native boolean natTerminateApplication(int handleID);

	/**
     * terminates the application process
     */
	private static native boolean natTerminateApplicationProcess(int handleID, boolean exitFlag);

	/**
	 * hides the application
	 */
	private static native boolean natHideApplication(int handleID, int flags);

	/**
	 * shows the application
	 */
	private static native boolean natShowApplication(int handleID, boolean focus);

	/**
	 * gets the application state
	 */
	private static native int natGetApplicationState(int handleID);

	/**
	 * Sends the message to the application
	 */
	private static native boolean natSendApplicationMessage(int handleID,
			byte[] messagePayload);

	/**
	 * Send application message.
	 *
	 * @param msg
	 *            message
	 * @return
	 */
	private static native boolean natSendMessage(ApplicationMessage msg);
//[FEATURE_OVERLAY_APP_END]//

}
