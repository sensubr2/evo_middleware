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
 *  Task/Module Name    :  com.nds.core.appmgr.ApplicationManager object implementation
 *  File Name           :  ApplicationManager.java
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
import java.net.MalformedURLException;
import java.net.URL;
import java.util.Vector;

import com.nds.core.CoreApp;
import com.nds.core.FeatureNotSupportedException;
import com.nds.core.appstore.appinfo.AppTransportInfo;
import com.nds.core.appstore.appinfo.ApplicationInfo;
import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;

/**
 * The <code>ApplicationManager</code> is a singleton class that represents
 * the Application management and communication. This class is the entry point to the Application
 * manager interface.
 */
public class ApplicationManager {
	/** Private fields */
//[FEATURE_OVERLAY_APP_START]//
	private ApplicationStateHandler appStateHandler = null;

	private ApplicationMessageHandler appMessageHandler = null;
	private ApplicationPropertyHandler appPropertyHandler = null;
//[FEATURE_OVERLAY_APP_END]//

	/**
	 * Instance of ApplicationManagerImpl class
	 */
	private static ApplicationManager _instance;

	/** Application constructor */
	protected ApplicationManager() {
		/* Default Constructor */
}

	/**
	 * This is used to retrieve the only ApplicationManager implementation.
	 *
	 * @return the instance of the ApplicationManager.
	 *         <p>
	 *         Note: subsequent calls to this method will return the same
	 *         instance
	 *         </p>
	 */
	public static ApplicationManager getInstance() {
		if (_instance == null) {
			_instance = new ApplicationManager();
		}
		return _instance;
	}

	/**
	 * Allows to add an state change listener which notifies any change in
	 * application state. This listener is used by all applications and is
	 * called whenever an application changes state.
	 * <li> A new application launch is notifed as state change notfication with
	 * state {@link ApplicationState#CREATED} </li>
	 * <li> A new application launch is notified as state change notfication
	 * with state {@link ApplicationState#CREATED} only if the application has
	 * not registered the listener (@link
	 * com.nds.core.CoreApp#installDefaultStartTriggerHandler(NewStartTriggerListener))</li>
	 *
	 * @param listener
	 *            the application state listener object which need to added.
	 *
	 * @see Application
	 * @see ApplicationState
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public void addApplicationStateChangeListener(
			ApplicationStateChangeListener listener) {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if (listener == null) {
				throw new IllegalArgumentException("Invalid listener object");
			}
			if (appStateHandler == null) {
				appStateHandler = new ApplicationStateHandler();
			}
			appStateHandler.addApplicationStateChangeListener(listener);
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Removes the application state listener
	 *
	 * @param listener
	 *            the application state listener object which needs to removed
	 *            from listner list.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 *
	 */
	public void removeApplicationStateChangeListener(
			ApplicationStateChangeListener listener) {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if (listener == null) {
				throw new IllegalArgumentException("Invalid listener object");
			}
			if (appStateHandler != null) {
				appStateHandler.removeApplicationStateChangeListener(listener);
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
	 * Allows to add an listener to receive messages from other applications.
	 * This listener is called whenever any other application sends the message
	 * to this application.
	 *
	 * @param listener
	 *            the application message listener to be added to receive the
	 *            message notification.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 *
	 */
	public void addApplicationMessageListener(
			ApplicationMessageListener listener) {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if (listener == null) {
				throw new IllegalArgumentException("Invalid listener object");
			}
			if (appMessageHandler == null) {
				appMessageHandler = new ApplicationMessageHandler();
			}
			appMessageHandler.addApplicationMessageListener(listener);
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Remove the application message listener.
	 *
	 * @param listener
	 *            the listener to be removed.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 *
	 */
	public void removeApplicationMessageListener(
			ApplicationMessageListener listener) {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if (listener == null) {
				throw new IllegalArgumentException("Invalid listener object");
			}
			if (appMessageHandler != null) {
				appMessageHandler.removeApplicationMessageListener(listener);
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
	 * Allows to add an property upadte listener which notifies any change in
	 * application property. This listener is used by all applications and is
	 * called whenever an application changes bounds.
	 * <li> A new application launch is notifed as property change notfication with
	 * bounds {@link ApplicationProperty#BOUNDS} </li>
	 *
	 * @param listener
	 *            the application property listener object which need to added.
	 *
	 * @see Application
	 * @see ApplicationProperty
	 * @see ApplicationPropertyUpdateListener
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public void addApplicationPropertyUpdateListener(
			ApplicationPropertyUpdateListener listener) {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if (listener == null) {
				throw new NullPointerException("Null listener object");
			}
			if (appPropertyHandler == null) {
				appPropertyHandler = new ApplicationPropertyHandler();
			}
			appPropertyHandler.addApplicationPropertyUpdateListener(listener);
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}
	/**
	 * Removes the application property listener
	 *
	 * @param listener
	 *            the application property listener object which needs to removed
	 *            from listner list.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 *
	 */
	public void removeApplicationPropertyUpdateListener(
			ApplicationPropertyUpdateListener listener) {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if (listener == null) {
				throw new NullPointerException("Null listener object");
			}
			if (appPropertyHandler != null) {
				appPropertyHandler.removeApplicationPropertyUpdateListener(listener);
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
	 * Gets the all running applications list.Sending an empty application
	 * filter filters all applications.
	 *
	 * @return ApplicationList
	 *         <li> the list of all applications maintained by Application
	 *         manager </li>
	 * @throws ApplicationException
	 *             If fails to get the list then throws
	 *             {@link ApplicationException#GET_FAILED}
	 * @see Application
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public ApplicationList getApplicationList() throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			ApplicationList appList = null;
			final ApplicationFilter appFilter = new ApplicationFilter();
			appList = new ApplicationListImpl(appFilter);
			return appList;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Get the applications list based on the given filter.
	 *
	 * @param filter
	 *            the application filter object.
	 * @return ApplicationList
	 *         <li> List of application corresponding to the given application
	 *         filter </li>
	 * @throws ApplicationException
	 *             If fails to get the list then throws
	 *             {@link ApplicationException#GET_FAILED}
	 *
	 * @see Application
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public ApplicationList getApplicationList(ApplicationFilter filter)
			throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			ApplicationList appList = null;
			if (filter != null) {
				appList = new ApplicationListImpl(filter);
			}
			return appList;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Method to create the resident applciations with Application
	 * information.Creates the application from the given configuration URL.
	 * <li> The creation of application is Asynchronous. </li>
	 * <li>So an Application state change notifcation is given with
	 * {@link ApplicationState#CREATED} on sucessful loading of application
	 * file.</li>
	 * <li> An application state change notification with
	 * {@link ApplicationState#FAILED} is notfied On failing to load the
	 * configuration file or application file</li>
	 * <li> Note:This method is not intended for trigrred applications from
	 * DSMCC carousel</li>
	 * @deprecated please use new method {@link #createApplication(ApplicationConfig appConfig)}
	 *
	 * @param url
	 *            <p>
	 *            the url of the configuration file from which the applicaion
	 *            has to launched Eg: "file:/overlayapp.xml" or
	 *            "http:/10.201.72.242/overlayapp.xml"
	 *            </p>
	 *            (OR)
	 *            <p>
	 *            the url of the applicaion. In this case the default values are
	 *            taken as overlay configuration parameters <br>
	 *            Eg: "file:/index.htm"
	 *            </p>
	 *
	 * @throws ApplicationException
	 *             If fails to create the application because already another
	 *             application is running
	 * @throws ApplicationException with reason {@link ApplicationException#ADVANCED_HTMLENGINE_DISABLED}
        *              on attempting to launch an html application when only advanced engine is configured for the project
        *              but the advanced engine is not enabled for the user.
	 * @see ApplicationStateChangeListener
	 * @see Application
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public void createApplication(URL url) throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			this.createApplication(url, false);
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OVERLAY_APP);
		}
	}

	/**
	 * Method to create the resident applciations with Application
	 * information.Creates the application from the given configuration URL and
	 * specified force option.
	 * <li>Tells the application manager whether to create the application by
	 * force termination of existing overlay application or not.</li>
	 * <li> The creation of application is Asynchronous. </li>
	 * <li>So an Application state change notifcation is given with
	 * {@link ApplicationState#CREATED} on sucessful loading of application
	 * file.</li>
	 * <li> An application state change notification with
	 * {@link ApplicationState#FAILED} is notfied On failing to load the
	 * configuration file or application file</li>
	 * <li> Note:This method is not intended for trigrred applications from
	 * DSMCC carousel</li>
	 * @deprecated please use new method {@link #createApplication(ApplicationConfig appConfig)}
	 *
	 * @param url
	 *            <p>
	 *            the url of the configuration file from which the applicaion
	 *            has to launched Eg: "file:/overlayapp.xml" or
	 *            "http:/10.201.72.242/overlayapp.xml"
	 *            </p>
	 *            (OR)
	 *            <p>
	 *            the url of the applicaion. In this case the default values are
	 *            taken as overlay configuration parameters <br>
	 *            Eg: "file:/index.htm"
	 *            </p>
	 * @param forceCreate
	 *            <p>
	 *            whether to launch forcefully or not,If it is forcefully
	 *            independent of existing overlay application state, process the
	 *            launch request
	 *            </p>
	 *
	 * @throws ApplicationException
	 *             If fails to create the application because already another
	 *             application is running/same application is running when
	 *             forceCreate is false.
	 * @throws ApplicationException with reason {@link ApplicationException#ADVANCED_HTMLENGINE_DISABLED}
        *              on attempting to launch an html application when only advanced engine is configured for the project
        *              but the advanced engine is not enabled for the user.
	 * @see ApplicationStateChangeListener
	 * @see Application
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public void createApplication(URL url, boolean forceCreate)
			throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if (url == null) {
				throw new IllegalArgumentException("Invalid url object");
			}

			if(natIsAppLaunchAllowed(url.toString(), 0) != true)
			{
				throw new ApplicationException(ApplicationException.ADVANCED_HTMLENGINE_DISABLED);
			}

			if (natCreateApplication(url.toString(), null, null, forceCreate, null, CoreApp.LEGACY_ENGINE) != true) {
				throw new ApplicationException(
						ApplicationException.APPLICATION_RUNNING);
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
	 * Method to create the resident applciations with Application
	 * information.Creates the application from the given configuration URL and
	 * specified force option.
	 * <li>Tells the application manager whether to create the application by
	 * force termination of existing overlay application or not.</li>
	 * <li> The creation of application is Asynchronous. </li>
	 * <li>So an Application state change notifcation is given with
	 * {@link ApplicationState#CREATED} on sucessful loading of application
	 * file.</li>
	 * <li> An application state change notification with
	 * {@link ApplicationState#FAILED} is notfied On failing to load the
	 * configuration file or application file</li>
	 * <li> Note:This method is not intended for trigrred applications from
	 * DSMCC carousel</li>
	 *
	 * @param appConfig
	 *            <p>
	 *            appConfig object will have all configuration required to
	 *            launch the application. Either of url or ApplicationInfo is a
	 *            must while creating application. If url is not set, url from
	 *            ApplicationInfo will be considered. Engine type should be
	 *            mentioned, in which application will be launched,if not set
	 *            then default will be Legacy engine.
	 *            </p>
	 *
	 * @throws ApplicationException
	 *             If fails to create the application because already another
	 *             application is running/same application is running when
	 *             forceCreate is false or <br>
	 *             If fails to show application bcoz of the selected iTV Engine
	 *             type is not supported for the project or Wrong Engine type is
	 *             used. {@link ApplicationException#SHOW_FAILED} or <br>
	 * @throws ApplicationException with reason {@link ApplicationException#ADVANCED_HTMLENGINE_DISABLED}
	 *             if iTV engine selected for launching application is
	 *             {@link com.nds.core.CoreApp#ADVANCED_ENGINE},
        *              but the advanced engine is not enabled for the user.
        *
	 * @see ApplicationStateChangeListener
	 * @see Application
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available or FEATUTE_APPSTORE is not supported.
	 */
	public void createApplication(ApplicationConfig appConfig)
			throws ApplicationException {
			boolean feature_overlay = false;
			boolean feature_appstore = false;
			String urlString = null;
//[FEATURE_OVERLAY_APP_START]//
            feature_overlay = true;
			if ( (appConfig == null)
				 /* Either URL or URL Data should be available to launch Overlay Application  */
				 ||((appConfig.getURL() == null) && (appConfig.getUrlData() == null) && (appConfig.getAppInfo()== null))
				 ||(appConfig.getEngineType() < CoreApp.LEGACY_ENGINE)
				 ||(appConfig.getEngineType() > CoreApp.NETFLIX_ENGINE)
			   )
			{
				throw new IllegalArgumentException();
			}

			if (appConfig.getURL() == null)
			{
				urlString = appConfig.getUrlData();
			}
			else
			{
				urlString = appConfig.getURL().toString();
			}

			if (natIsAppLaunchAllowed(urlString, appConfig.getEngineType()) != true)
			{
				if(appConfig.getEngineType() == CoreApp.NETFLIX_ENGINE)
				{
					throw new ApplicationException(ApplicationException.NETFLIXENGINE_DISABLED);
				}
				else if(appConfig.getEngineType() == CoreApp.ADVANCED_ENGINE)
				{
					throw new ApplicationException(ApplicationException.ADVANCED_HTMLENGINE_DISABLED);
				}
			}

			if (natIsEngineAvailableForURL(urlString, appConfig.getEngineType()) != true)
			{
				throw new ApplicationException(ApplicationException.SHOW_FAILED);
			}
			if (appConfig.getAppInfo() == null)
			{
    			if (natCreateApplication(urlString, appConfig.getGraphicsInputWindow(), appConfig.getGraphicsOutputWindow(), appConfig.getForceCreate(), appConfig.getAppData(), appConfig.getEngineType()) != true)
				{
					throw new ApplicationException(
							ApplicationException.APPLICATION_RUNNING);
				}
			}
			else
			{
//[FEATURE_OVERLAY_APP_END]//
//TODO : Right now, there is no requirement for NETFLIX with APP Store. Need to adopt when the requirement arrives.
//[FEATURE_OVERLAY_APP_START]// && //[FEATURE_APPSTORE_START]//
                feature_appstore = true;
				if (FeatureNotSupportedException.featureEnabled)
				{
					URL url = null;
				String currentserviceurl = null;
					if(appConfig.getURL() == null)
					{
						final AppTransportInfo transportInfo = appConfig.getAppInfo().getAppSignallingInfo().getAppTransportInfo();
						final String appUrl = transportInfo.getRootDirectory()
										+ "/" + transportInfo.getStartObject();
						try
						{
							url = new URL(appUrl);
						}
						catch(MalformedURLException Ex)
						{
							url = null;
						}
					}
					else
					{
						url = appConfig.getURL();
					}
					if(url == null)
					{
						throw new IllegalArgumentException("Invalid url object");
					}
                if(appConfig.getCurrentServiceURL() != null)
				{
					currentserviceurl = appConfig.getCurrentServiceURL().toString();
				}
				if (natCreateApplicationFromAppInfo(appConfig.getURL().toString(), currentserviceurl,  appConfig.getGraphicsInputWindow(), appConfig.getGraphicsOutputWindow(), appConfig.getForceCreate(), appConfig.getAppData(), appConfig.getAppInfo(), true, appConfig.getEngineType()) != true) {
						throw new ApplicationException(
								ApplicationException.APPLICATION_RUNNING);
					}
				}
				else
//[FEATURE_OVERLAY_APP_END]// && //[FEATURE_APPSTORE_END]//
//TODO : raise featurenotsupported exception properly
				{
				    if(feature_overlay == false)
				    {
					    throw new FeatureNotSupportedException(
							    FeatureNotSupportedException.FEATURE_OVERLAY_APP);
					}
					else if(feature_appstore == false)
					{
					    throw new FeatureNotSupportedException(
							    FeatureNotSupportedException.FEATURE_APPSTORE);
					}
				}
//[FEATURE_OVERLAY_APP_START]//
			}
//[FEATURE_OVERLAY_APP_END]//
	}

	/**
	 * <p>Allows for an offline message to be sent. The message can be read using
	 * {@link #readOfflineMessages}.</p>
	 * The message will be in RAM till the message is explicitly deleted using {@link OfflineApplicationMessage#destroy}.
	 * Messages with {@link com.nds.core.appmgr.OfflineApplicationMessageHeader.MessagePriority#LOW} and
	 * {@link com.nds.core.appmgr.OfflineApplicationMessageHeader.MessagePriority#MEDIUM} priority sent for
	 * {@link com.nds.core.appmgr.OfflineApplicationMessageHeader.ApplicationID#ITV} apps could be deleted while trying to make space for new message.
     * Maximum number of messages that can reside in RAM at a time and maximum memory that is used for offline messages is project configurable.
     * Default values are 10 and 2048 bytes.
	 *
	 * @param header
	 *            Header information for the message encapsulated in {@link OfflineApplicationMessageHeader} object.
	 * @param messageContent
	 *            The actual Message i.e. message content.
	 * @throws ApplicationException
	 *             If fails to send the message to the Queue throws
	 * @throws IllegalArgumentException
	 *             If {@link OfflineApplicationMessageHeader} object passed is null.
	 */
	public void sendOfflineMessage(OfflineApplicationMessageHeader header, byte[] messageContent) throws ApplicationException
	{
	    int ret_status = 0;
	    if(header != null)
	    {
    	    ret_status = natSendOffllineMessage(header, messageContent);
    	    if(ret_status != 0)
    	    {
    	        switch (ret_status)
    	        {
                case ApplicationException.ERR_LIST_FULL:
                	throw new ApplicationException(ApplicationException.ERR_LIST_FULL);

                case ApplicationException.ERR_MEMORY_ALLOCATION_FAILURE:
                	throw new ApplicationException(ApplicationException.ERR_MEMORY_ALLOCATION_FAILURE);

                case ApplicationException.ERR_MEMORY_OPERATION_FAILURE:
                	throw new ApplicationException(ApplicationException.ERR_MEMORY_OPERATION_FAILURE);

                case ApplicationException.ERR_MSG_LIST_INITIALIZATION_FAILURE:
                	throw new ApplicationException(ApplicationException.ERR_MSG_LIST_INITIALIZATION_FAILURE);

                case ApplicationException.ERR_NO_MEMORY:
                	throw new ApplicationException(ApplicationException.ERR_NO_MEMORY);

                default:
                	throw new ApplicationException(ApplicationException.SEND_MESSAGE_FAILED);
    	        }
    	    }
    	}
    	else
    	{
    	    throw new IllegalArgumentException("Null OfflineApplicationMessageHeader Object");
    	}
	}

	/**
	 * Allows reading offline messages. The message will be read as per the filter type and value
	 * specified in messageFilter.
	 *
	 * @param messageFilter
	 *            Filter type and value encapsulated in {@link ApplicationMessageFilter} object.
	 * @throws ApplicationException
	 *             If fails to read the message.
	 * @throws IllegalArgumentException
	 *             If {@link ApplicationMessageFilter} object passed is null.
	 * @return Array of {@link OfflineApplicationMessage} according to {@link ApplicationMessageFilter} object.
	 */
	public OfflineApplicationMessage[] readOfflineMessages(ApplicationMessageFilter messageFilter) throws ApplicationException
	{
	    int status = -1;
	    OfflineApplicationMessage[] appMsgList = null;
	    if(messageFilter != null)
	    {
	    	final int ret[] = natReadFilteredOfflineApplications(messageFilter);
    	    if (null != ret && ret.length > 0)
    	    {
    	        appMsgList = new OfflineApplicationMessage[ret.length];
    	        for (int i = 0; i < appMsgList.length; i++)
    	        {
    	            appMsgList[i] = new OfflineApplicationMessage(ret[i]);
    	        }
    	        status = natFillOfflineApplicationMessages(appMsgList);
    	    }
    	    if(status != 0)
    	    {
    	        switch (status)
    	        {
                case ApplicationException.ERR_MEMORY_OPERATION_FAILURE:
                	throw new ApplicationException(ApplicationException.ERR_MEMORY_OPERATION_FAILURE);

                case ApplicationException.ERR_MSG_NOT_FOUND:
                	throw new ApplicationException(ApplicationException.ERR_MSG_NOT_FOUND);

                case ApplicationException.ERR_INVALID_MSG_ID:
                	throw new ApplicationException(ApplicationException.ERR_INVALID_MSG_ID);

                case ApplicationException.ERR_INVALID_ARGUMENTS:
                	throw new ApplicationException(ApplicationException.ERR_INVALID_ARGUMENTS);

                case ApplicationException.ERR_MSG_LIST_INITIALIZATION_FAILURE:
                	throw new ApplicationException(ApplicationException.ERR_MSG_LIST_INITIALIZATION_FAILURE);

                case ApplicationException.ERR_MSG_LIST_EMPTY:
                	throw new ApplicationException(ApplicationException.ERR_MSG_LIST_EMPTY);


                default:
                	throw new ApplicationException(ApplicationException.GET_FAILED);
    	        }
    	    }
    	}
    	else
    	{
    	    throw new IllegalArgumentException("Null ApplicationMessageFilter Object");
    	}
	    return appMsgList;
	}


	/**
	 * This method returns the list of application engines supported for an interactive application.
	 * The list is returned as an array of {@link ApplicationEngine} objects where each
	 * {@link ApplicationEngine} object represents an application engine supported.
	 *
	 * @return List of supported engines in an array of {@link ApplicationEngine}
	 */
	public ApplicationEngine[] getSupportedApplicationEngines()
	{
		ApplicationEngine[] appEngineList = null;
		int size = 0;

		// get the list size
		size = natGetApplicationEngineListSize();
		if(size != 0)
		{
			appEngineList = new ApplicationEngine[size];

			for (int i = 0; i < size; i++) {
				appEngineList[i] = new ApplicationEngine();
			}

			if (appEngineList != null) {
				// get the native data.
				natGetApplicationEngineList(appEngineList);
			}
		}

		return appEngineList;
	}



//[FEATURE_OVERLAY_APP_START]//
	/*
	 * Application State Handler
	 */
	private class ApplicationStateHandler {
		/**
		 * Vector that maintains the notifications for state change events
		 */
		private Vector notifyStateChangeHandlerList = null;

		void notifyAppStateChange(int handleID, int previousState,
				int currentState) {
			final ApplicationStateChangeEvent appStateChangeInfo = new ApplicationStateChangeEvent(
					handleID, previousState, currentState);
			for (int i = 0; i < notifyStateChangeHandlerList.size(); i++) {
				((ApplicationStateChangeListener) notifyStateChangeHandlerList
						.elementAt(i))
						.applicationStateChanged(appStateChangeInfo);
			}
		}

		/**
		 * Constructor that constructs a stream speed handle object
		 */
		public ApplicationStateHandler() {
			notifyStateChangeHandlerList = new Vector(0, 5);
		}

		/**
		 * Method to register the listener for handling state changes.
		 */
		void addApplicationStateChangeListener(
				ApplicationStateChangeListener listener) {
			if (notifyStateChangeHandlerList.size() == 0) {
				natSetApplicationStateChangeHandlerCallback(this);
			}
			// add listener object to the list of listeners registered
			if (!notifyStateChangeHandlerList.contains(listener)) {
				notifyStateChangeHandlerList.addElement(listener);
			}
		}

		/**
		 * Method to deregister the listener for handling state changes.
		 *
		 */
		void removeApplicationStateChangeListener(
				ApplicationStateChangeListener listener) {
			if (notifyStateChangeHandlerList.size() > 0) {
				// remove listener object from the list of listeners registered
				if (notifyStateChangeHandlerList.contains(listener)) {
					notifyStateChangeHandlerList.removeElement(listener);
				}
				if (notifyStateChangeHandlerList.size() == 0) {
					natSetApplicationStateChangeHandlerCallback(null);
				}
			}
		}
	}

	/**
	 * Application Message Handler
	 */
	private class ApplicationMessageHandler {
		/**
		 * Vector that maintains the notifications for Application message
		 * listener
		 */
		private Vector notifyMessageHandlerList = null;

		void notifyAppMessage(int messageType, int messageID, String messagePayload, int messageSize,
				int senderApplicationID, int senderProviderID) {

			ApplicationMessage message = null;
			if (messageType == ApplicationMessage.APPLICATION_MESSAGE_TYPE_NORMAL) {
				message = new ApplicationMessage(messageID, messagePayload, messageSize, senderApplicationID,
						senderProviderID);
			} else {
				if (messageType == ApplicationMessage.APPLICATION_MESSAGE_TYPE_WEBINTENT_REQUEST) {
					message = new ApplicationMessage(messageType, messagePayload);
				} else {
					message = new ApplicationMessage(messageType, messageID, messagePayload);
				}
			}
			for (int i = 0; i < notifyMessageHandlerList.size(); i++) {
				((ApplicationMessageListener) notifyMessageHandlerList.elementAt(i)).messageReceived(message);
			}
		}

		/**
		 * Constructor that constructs a messages object
		 */
		public ApplicationMessageHandler() {
			notifyMessageHandlerList = new Vector(0, 5);
		}

		/**
		 * Method to register the listener for handling message events.
		 */
		void addApplicationMessageListener(ApplicationMessageListener listener) {

			if (notifyMessageHandlerList.size() == 0) {
				natSetApplicationMessageHandlerCallback(this);
			}
			/** add listener object to the list of listeners registered */
			if (!notifyMessageHandlerList.contains(listener)) {
				notifyMessageHandlerList.addElement(listener);
			}
		}

		/**
		 * Method to deregister the listener for handling message events .
		 *
		 */
		void removeApplicationMessageListener(
				ApplicationMessageListener listener) {

			if (notifyMessageHandlerList.size() > 0) {
				// remove listener object from the list of listeners registered
				if (notifyMessageHandlerList.contains(listener)) {
					notifyMessageHandlerList.removeElement(listener);
				}
				if (notifyMessageHandlerList.size() == 0) {
					natSetApplicationMessageHandlerCallback(null);
				}
			}
		}
	}
	/*
	 * Application Property Handler
	 */
	private class ApplicationPropertyHandler {
		/**
		 * Variable that maintains the Property type of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;
		/**
		 * Vector that maintains the notifications for property update events
		 */
		private Vector notifyPropertyUpdateHandlerList = null;
		void notifyAppPropertyUpdate(int handleID, int propertyType) {
			handlerState = AbstractListenerUtil.STATE_ACTIVE;
			final ApplicationPropertyUpdateEvent appPropEvent = new ApplicationPropertyUpdateEvent(
					handleID, propertyType);
			for (int i = 0; i < notifyPropertyUpdateHandlerList.size(); i++) {
				// Notify the EPG only if the listener state is STATE_ALIVE
				if (((AbstractListener) (notifyPropertyUpdateHandlerList
						.elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
					// Notification to state that the property has been updated
					(((ApplicationPropertyUpdateListener) ((AbstractListener) (notifyPropertyUpdateHandlerList
							.elementAt(i))).getListener())).applicationPropertyUpdated(appPropEvent);
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(notifyPropertyUpdateHandlerList );

				if (notifyPropertyUpdateHandlerList .size() == 0) {
					natSetApplicationPropertyUpdateHandlerCallback(null);
				}
			}

			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}
		/**
		 * Constructor that constructs a stream speed handle object
		 */
		public ApplicationPropertyHandler() {
			notifyPropertyUpdateHandlerList = new Vector(0, 5);
		}
		/**
		 * Method to register the listener for handling property changes.
		 */
		void addApplicationPropertyUpdateListener(
				ApplicationPropertyUpdateListener listener) {
			AbstractListener abstractListenerObj = null;
			if (notifyPropertyUpdateHandlerList.size() == 0) {
				natSetApplicationPropertyUpdateHandlerCallback(this);
			}
			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				// If a listener is added in same notification callback contest
				// mark the sate as STATE_TO_ADD
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}
			//	add abstract listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					notifyPropertyUpdateHandlerList, listener))) {
			// add listener object to the list of listeners registered
					notifyPropertyUpdateHandlerList.addElement(abstractListenerObj);
			}
		}
		/**
		 * Method to deregister the listener for handling property update events .
		 *
		 */
		void removeApplicationPropertyUpdateListener(
				ApplicationPropertyUpdateListener listener) {
			if (notifyPropertyUpdateHandlerList.size() > 0) {
				final AbstractListener obj = AbstractListenerUtil
				.getAbstractListener(notifyPropertyUpdateHandlerList,
						listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						// If a should not be removed in same notification
						// callback contest. It will be removed only after the
						// notification is over
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						// remove listener object from the list of listeners registered
							notifyPropertyUpdateHandlerList.removeElement(obj);
					}
				}
				if (notifyPropertyUpdateHandlerList.size() == 0) {
					natSetApplicationPropertyUpdateHandlerCallback(null);
				}
			}
		}
	}
//[FEATURE_OVERLAY_APP_END]//

	/**
	 * **************** Native functions ****************
	 */
//[FEATURE_OVERLAY_APP_START]//
	/**
	 * Sets the application state change handler callback
	 */
	private static native void natSetApplicationStateChangeHandlerCallback(
			ApplicationStateHandler listener);
	/**
	 * Sets the application property update handler callback
	 */
	private static native void natSetApplicationPropertyUpdateHandlerCallback(
			ApplicationPropertyHandler listener);

	/**
	 * Creates the application from the URL
	 */
	private static native boolean natCreateApplication(String url,  Rectangle inputWindow, Rectangle outputWindow,
			boolean forceCreate, Object jAppData, int engineType);
//[FEATURE_OVERLAY_APP_END]//

	/**
	 * Creates the application from the URL
	 */
//[FEATURE_OVERLAY_APP_START]// && //[FEATURE_APPSTORE_START]//
	private static native boolean natCreateApplicationFromAppInfo(String url, String currentServiceUrl,  Rectangle inputWindow, Rectangle outputWindow,
			boolean forceCreate, Object jAppData, ApplicationInfo appInfo, boolean considerAppInfo, int engineType);
//[FEATURE_OVERLAY_APP_END]// && //[FEATURE_APPSTORE_END]//

//[FEATURE_OVERLAY_APP_START]//
	/**
	 * Registers message handler callback
	 */
	private static native void natSetApplicationMessageHandlerCallback(
			ApplicationMessageHandler listener);
	private static native boolean natIsEngineAvailableForURL (String url, int engineType);
//[FEATURE_OVERLAY_APP_END]//
	private static native int natSendOffllineMessage(OfflineApplicationMessageHeader header, byte[] message);
	private static native int[] natReadFilteredOfflineApplications(ApplicationMessageFilter messageFilter);
	private static native int natFillOfflineApplicationMessages(OfflineApplicationMessage[] appMsgList);

	private static native int natGetApplicationEngineListSize();
	private static native boolean natGetApplicationEngineList(ApplicationEngine engineList[]);

	private static native boolean natIsAppLaunchAllowed(String url, int EngineType);
}

