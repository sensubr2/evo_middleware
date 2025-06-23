//[FEATURE_IP_SUPPORT_START]//
/* ****************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L 
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name		:  
 *  Task/Module Name	:  com.nds.core.impl.ip
 *  File Name           :  IPManagerImpl.java 
 *  Author              :  SHIV KEDIA
 *  Originated         	:
 *  Description         :  Core implementation of the IPManager class that 
 *                         contains OIG Request/response along with 
 *                         IPDiagnostics and provision information Implementation.
 *                        						
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  
 ******************************************************************************/

package com.nds.core.ip;

import java.util.Vector;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.STBException;
import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.epg.appbase.JNI;
//[FEATURE_IP_SUPPORT_END]//
//[FEATURE_IP_SUPPORT_START]// && //[FEATURE_IP_PDL_START]//
import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
//[FEATURE_IP_SUPPORT_END]// && //[FEATURE_IP_PDL_END]// 
//[FEATURE_IP_SUPPORT_START]//

/**
 * Implementation of IPManager abstract class
 * 
 */
class IPManagerImpl extends IPManager {

    /**
	 * Handler for OCT update event.
	 */
	private IPEventHandler ipHandler = null;

	/**
	 * Handler for OIG server request status event.
	 */
	private OIGRequestStatusEventHandler OIGRequestHandler = null;

	/**
	 * Handler for Recover Network status event.
	 */
	private RecoverNetworkStatusHandler recoverNwhandler = null;

//[FEATURE_IP_SUPPORT_END]//
//[FEATURE_IP_SUPPORT_START]// && //[FEATURE_IP_PDL_START]//
    /**
	 * persistence store manger refernce.
	 */
	private PersistentStoreManagerImpl pStore = null;
//[FEATURE_IP_SUPPORT_END]// && //[FEATURE_IP_PDL_END]//
//[FEATURE_IP_SUPPORT_START]//
    private static final boolean featureSupported = true;

	/**
	 * private internal class for OCT update event.
	 */
	private class IPEventHandler {

		/**
		 * Notification type for OCT update
		 */
		private static final byte NOTIFICATION_TYPE_OCT_UPDATE = 0;

		/**
		 * Notification type for new configuration file acquired
		 */
		private static final byte NOTIFICATION_TYPE_CONFIG_FILE_ACQUIRED = 1;

		/**
		 * Vector for OCT update event listener.
		 */
		private Vector notifyOCTUpdateEventListenerList = null;

		/**
		 * Vector for new config file acquired event listener.
		 */
		private Vector configDocListenerList = null;

		/* call back method for the native layer */
		public void event(int notificationType, int status) {
			switch (notificationType) {
			case NOTIFICATION_TYPE_OCT_UPDATE:
				for (int i = 0; i < this.notifyOCTUpdateEventListenerList.size(); i++) {
					((OCTUpdateListener) this.notifyOCTUpdateEventListenerList
							.elementAt(i)).notifyStatus(status);
				}
				break;
			case NOTIFICATION_TYPE_CONFIG_FILE_ACQUIRED:
				for (int i = 0; i < this.configDocListenerList.size(); i++) {
					((ConfigFileStatusListener) this.configDocListenerList
							.elementAt(i)).notifyStatus(status);
				}
				break;
			default:
				break;
			}
		}

		/**
		 * Default constructor.
		 * 
		 */
		public IPEventHandler() {
			this.notifyOCTUpdateEventListenerList = new Vector(0, 5);
			this.configDocListenerList = new Vector(0, 1);
		}

		/*
		 * Method to register the listener for handling OCT update event.
		 */
		public void addOCTEventListener(OCTUpdateListener listener) {
			if (this.notifyOCTUpdateEventListenerList.contains(listener) == false) {
				if ((this.configDocListenerList.size() == 0)
						&& (this.notifyOCTUpdateEventListenerList.size() == 0)) {
					natSetOCTEventCallback(ipHandler);
				}
				this.notifyOCTUpdateEventListenerList.addElement(listener);
			}
		}

		/*
		 * Method to de-register the listener for handling OCt event .
		 */
		public void removeOCTEventListener(OCTUpdateListener listener) {
			if (this.notifyOCTUpdateEventListenerList.size() > 0) {
				this.notifyOCTUpdateEventListenerList.removeElement(listener);
				if ((this.configDocListenerList.size() == 0)
						&& (this.notifyOCTUpdateEventListenerList.size() == 0)) {
					natSetOCTEventCallback(null);
				}
			}
		}

		public void addConfigFileStatusListener(
				ConfigFileStatusListener listener) {
			if (this.configDocListenerList.contains(listener) == false) {
				if ((this.configDocListenerList.size() == 0)
						&& (this.notifyOCTUpdateEventListenerList.size() == 0)) {
					natSetOCTEventCallback(ipHandler);
				}
				this.configDocListenerList.addElement(listener);
			}
		}

		public void removeConfigFileStatusListener(
				ConfigFileStatusListener listener) {
			if (this.configDocListenerList.size() > 0) {
				this.configDocListenerList.removeElement(listener);
				if ((this.configDocListenerList.size() == 0)
						&& (this.notifyOCTUpdateEventListenerList.size() == 0)) {
					natSetOCTEventCallback(null);
				}
			}
		}
	}

	/**
	 * private internal class for OIG Request status event.
	 */
	private class OIGRequestStatusEventHandler {

		/**
		 * Vector for OIG Request status event listener.
		 */
		private Vector notifyOIGRequestEventListenerList = null;

		/* call back method for the native layer */
		public void event(int status, int requestTag) {

			try {
				final IPResponse response = new IPResponseImpl(requestTag);
				for (int i = 0; i < notifyOIGRequestEventListenerList.size(); i++) {
					((IPResponseListener) notifyOIGRequestEventListenerList
							.elementAt(i)).notifyResponse(status, response);
				}
			} catch (IPException e) {
				e.printStackTrace();
			}

		}

		/**
		 * Default constructor.
		 * 
		 */
		public OIGRequestStatusEventHandler() {
			notifyOIGRequestEventListenerList = new Vector(0, 5);
		}

		/*
		 * Method to register the listener for handling OIG Request Status
		 * event.
		 */
		public void addOIGRequestStatusEventListener(
				IPResponseListener responseListener) {
			if (notifyOIGRequestEventListenerList.contains(responseListener) == false) {
				if (notifyOIGRequestEventListenerList.size() == 0) {
					natSetOIGRequestStatusEventCallback(OIGRequestHandler);
				}
				notifyOIGRequestEventListenerList.addElement(responseListener);
			}
		}

		/*
		 * Method to de-register the listener for handling OIG Request Status
		 * event .
		 */
		public void removeOIGRequestStatusEventListener(
				IPResponseListener responseListener) {
			if (notifyOIGRequestEventListenerList.size() > 0) {
				notifyOIGRequestEventListenerList
						.removeElement(responseListener);
				if (notifyOIGRequestEventListenerList.size() == 0) {
					natSetOIGRequestStatusEventCallback(null);
				}
			}
		}
	}

	/*
	 * IP Manager Constructore
	 */

	protected IPManagerImpl() {
		this.ipHandler = new IPEventHandler();
		this.OIGRequestHandler = new OIGRequestStatusEventHandler();
		this.recoverNwhandler = new RecoverNetworkStatusHandler();
//[FEATURE_IP_SUPPORT_END]//
//[FEATURE_IP_SUPPORT_START]// && //[FEATURE_IP_PDL_START]//
        pStore = (PersistentStoreManagerImpl) (PersistentStoreManager
				.getInstance());
//[FEATURE_IP_SUPPORT_END]// && //[FEATURE_IP_PDL_END]//
//[FEATURE_IP_SUPPORT_START]//
	}

	/**
	 * Gets the IP diagnostics information through the
	 * <code>IPDiagnostics</code> interface
	 * 
	 * @see com.nds.epg.ip.IPManager#getDiagInformation()
	 */

	public IPDiagnostics getIPDiagnostics() throws IPException {
		return new IPDiagnosticsImpl();
	}
	
	/*
	 * Gets the IP diagnostics information through the
	 * <code>IPDiagnostics</code> interface
	 * 
	 * @see com.nds.epg.ip.IPManager#getIPDiagnostics(int)
	 */

	public IPDiagnostics getIPDiagnostics(int deviceType) throws IPException {
		if ((deviceType != IPManager.NW_DEV_TYPE_ETHERNET)
				&& (deviceType != IPManager.NW_DEV_TYPE_WIFI)
				&& (deviceType != IPManager.NW_DEV_TYPE_MOCA)
				&& (deviceType != IPManager.NW_DEV_TYPE_BRIDGE)) {
			throw new IllegalArgumentException("Invalid device Type");
		} else {
			return new IPDiagnosticsImpl(deviceType);
		}
	}

	/**
	 * Register to listen for OCT event status notification .this listener will
	 * notify the arrival of OCT Event to application. <br>
	 * As soon as application will receive an new OCT event they should update
	 * their diagnostics and provision information.
	 * 
	 * @param listener
	 *            Object of OCTUpdateListener -{@link com.nds.core.ip.OCTUpdateListener}
	 */
	public void registerOCTUpdateListener(OCTUpdateListener listener)
			throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		this.ipHandler.addOCTEventListener(listener);
	}

	/**
	 * De-Register the listener for OCT event status
	 * 
	 * @param listener
	 *            Object of OCTUpdateListener -
	 *            {@link com.nds.core.ip.OCTUpdateListener}
	 */
	public void deRegisterOCTUpdateListener(OCTUpdateListener listener)
			throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		this.ipHandler.removeOCTEventListener(listener);

	}

	public void registerConfigFileStatusListener(
			ConfigFileStatusListener listener)
			throws IllegalArgumentException {
		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		this.ipHandler.addConfigFileStatusListener(listener);
	}

	public void deRegisterConfigFileStatusListener(
			ConfigFileStatusListener listener)
			throws IllegalArgumentException {
		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		this.ipHandler.removeConfigFileStatusListener(listener);
	}

	/**
	 * Register to listen for response to IP requests sent. <p/> User will be
	 * notified in the following two cases: <br>
	 * 1. If the response is been received from server <br>
	 * 2. If the system failed to get the response
	 * 
	 * @param listener
	 *            The IPResponseListener object is registered to get the
	 *            notification about the data that is requested.
	 * 
	 */
	public void registerIPResponseListener(IPResponseListener listener)
			throws IllegalArgumentException {
		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		this.OIGRequestHandler.addOIGRequestStatusEventListener(listener);
	}

	/**
	 * De-register the listener for IP responses.
	 * 
	 * @param listener
	 *            The IPResponseListener object.
	 * 
	 */
	public void deregisterIPResponseListener(IPResponseListener listener)
			throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		this.OIGRequestHandler.removeOIGRequestStatusEventListener(listener);
	}

	/* METHODS FOR OIG REQUEST & RESPONSE */
	/**
	 * Create a default IPRequest object of the type specified. Currently, only
	 * OIG requests are supported. <p/> The default values of the IPRequest
	 * object could be as follows <br>
	 * reqString null <br>
	 * timeOut <br>
	 * numOfRetry <br>
	 * url null
	 * 
	 * @param requestType
	 *            Type of the protocol, like
	 *            {@link com.nds.core.ip.IPManager#REQUEST_TYPE_OIG}
	 * @return IPRequest object of the specified type.
	 */
	public IPRequest createIPRequest(int requestType)
			throws IllegalArgumentException {

		IPRequest requestObj = null;
		if (requestType == REQUEST_TYPE_OQTP) {

			requestObj = new OQTPRequestImpl();
		} else {

			throw new IllegalArgumentException("Protocol Type Not Supported");
		}
		return requestObj;
	}

	/**
	 * Create an IPRequest object of the specified type and parameters like URL,
	 * number of retries, timeout and request string. <br>
	 * Currently, only OIG requests are supported.
	 * 
	 * @param requestType
	 *            The protocol type, like
	 *            {@link com.nds.core.ip.IPManager#REQUEST_TYPE_OIG}
	 * @param reqString
	 *            The file name needed by the server to look into.
	 * @param timeOut
	 *            How long system will wait for the response.
	 * @param numOfRetry
	 *            The maximum number of times the request should be sent if the
	 *            previous request fails.
	 * @param url
	 *            URL of the server to be communicated
	 * @return IPRequest object of the specified type and parameters.
	 */
	public IPRequest createIPRequest(int requestType, String reqString,
			long timeOut, int numOfRetry, String url)
			throws IllegalArgumentException {

		IPRequest requestObj = null;

		if (requestType == REQUEST_TYPE_OQTP) {

			requestObj = new OQTPRequestImpl(reqString, timeOut, numOfRetry,
					url);
		} else {

			throw new IllegalArgumentException("Protocol Type Not Supported");
		}
		return requestObj;
	}

	/**
	 * @deprecated
	 * @see IPManager for more information
	 */
	public ServerInfoList getServerInfoList(ServerInfoFilter filter)
			throws IPException {
		if (filter == null) {
			throw new IllegalArgumentException("NULL_FILTER_OBJECT");
		}
		return new ServerInfoListImpl(filter);
	}
	
	public IPProvisionInfo getIPProvisionInfo() throws IPException {
		return new IPProvisionInfoImpl();
	}

    public OCTServerInfo getOCTServerInfo(int serverType)
	        throws STBException, IPException {
//[FEATURE_IP_SUPPORT_END]//
//[FEATURE_IP_SUPPORT_START]// && //[FEATURE_IP_PDL_START]//
        if(featureSupported){
            if (serverType < OCTServerInfo.SERVER_TYPE_OIG && serverType >= OCTServerInfo.SERVER_TYPE_INVALID){
                throw new STBException(STBException.ILLEGAL_ARGUMENT,"Server Type Not Supported");
            }
        
            try {
    	    return pStore.getOCTServerInfo(serverType);
    	    }catch (PersistentStoreException e) {
    	        throw new IPException(IPException.SERVER_INFO_NOT_AVAILABLE);
    	    }
         }else
//[FEATURE_IP_SUPPORT_END]// && //[FEATURE_IP_PDL_END]//
//[FEATURE_IP_SUPPORT_START]//
         {
             throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_IP_PDL);
         }
     }

	public PingRequest createPingRequest(String address, int timeOut,
			int numOfRetry) throws IllegalArgumentException,
			NullPointerException {
		if (address == null) {
			throw new NullPointerException();
		}
		if ((timeOut <= 0) || numOfRetry <= 0) {
			throw new IllegalArgumentException();
		}
		return new PingRequestImpl(address, timeOut, numOfRetry);
	}
	
	
	public PingRequest createPingRequest(String address, int timeOut,
			int numOfRetry,int deviceType){
		if (address == null) {
			throw new NullPointerException();
		}
		if ((timeOut <= 0) || numOfRetry <= 0) {
			throw new IllegalArgumentException();
		}
		if ((deviceType != IPManager.NW_DEV_TYPE_ETHERNET)
				&& (deviceType != IPManager.NW_DEV_TYPE_WIFI)) {
			throw new IllegalArgumentException();
		}
		return new PingRequestImpl(address, timeOut, numOfRetry,deviceType);
	}

	public NameResolutionRequest createNameResolutionRequest(String name,
			int requestType, boolean lookInCache)
			throws IllegalArgumentException, NullPointerException {
		if (name == null) {
			throw new NullPointerException();
		}
		if ((requestType < IPManager.NAME_RESOLUTION_REQUEST_TYPE_SYNCHRONOUS)
				|| (requestType > IPManager.NAME_RESOLUTION_REQUEST_TYPE_ASYNCHRONOUS)) {
			throw new IllegalArgumentException();
		}
		return new NameResolutionRequestImpl(name, requestType, lookInCache);
	}

	public void recoverNetwork(RecoverNetworkStatusListener listener) throws IPException {
		recoverNwhandler.addRecoverNetworkStatusListener(listener);

		final int status = natRecoverNetwork(recoverNwhandler);
		if (status == JNI.ERROR) {
			throw new IPException(IPException.ERROR_UNKNOWN);
		}
	}

	private class RecoverNetworkStatusHandler {
		private Vector recoverNwStatusListenerList = null;
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		public void notifyRecoverNetworkStatus(int status) {
			handlerState = AbstractListenerUtil.STATE_ACTIVE;
			for (int i = 0; i < recoverNwStatusListenerList.size(); i++) {
				// Notify the EPG only if the listener state is STATE_ALIVE
				if (((AbstractListener) (recoverNwStatusListenerList.elementAt(i)))
						.getState() == AbstractListener.STATE_ALIVE) {
					// Notification to state that the recover network status is
					// received
					(((RecoverNetworkStatusListener) ((AbstractListener) (recoverNwStatusListenerList.elementAt(i)))
							.getListener())).notifyRecoverNetworkStatus(status);

					// Removing listener from the vectorList after notification
					// is sent because add/remove listener not exposed to epg
					removeRecoverNetworkStatusListener(
							((RecoverNetworkStatusListener) ((AbstractListener) (recoverNwStatusListenerList
									.elementAt(i))).getListener()));
				}
			}

			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(recoverNwStatusListenerList);
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		public RecoverNetworkStatusHandler() {
			recoverNwStatusListenerList = new Vector(0, 5);
		}

		public void addRecoverNetworkStatusListener(final RecoverNetworkStatusListener listener) {
			AbstractListener abstractListenerObj = null;
			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				// If a listener is added in same notification callback contest
				// mark the state as STATE_TO_ADD
				abstractListenerObj = new AbstractListener(listener, AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener, AbstractListener.STATE_ALIVE);
			}

			// add abstract listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(recoverNwStatusListenerList, listener))) {
				recoverNwStatusListenerList.addElement(abstractListenerObj);
			}
		}

		public void removeRecoverNetworkStatusListener(final RecoverNetworkStatusListener listener) {
			if (recoverNwStatusListenerList.size() > 0) {
				final AbstractListener obj = AbstractListenerUtil.getAbstractListener(recoverNwStatusListenerList,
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
						// remove listener object from the list of listeners
						// registered
						recoverNwStatusListenerList.removeElement(obj);
					}
				}
			}
		}
	}

    /* Native Method */

	private static native void natSetOCTEventCallback(IPEventHandler handler);

    private static native void natSetOIGRequestStatusEventCallback(
			OIGRequestStatusEventHandler handler);

    private static native int natRecoverNetwork(RecoverNetworkStatusHandler handler);

}
//[FEATURE_IP_SUPPORT_END]//
