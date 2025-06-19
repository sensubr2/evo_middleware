/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VmEngine
 *  Task/Module Name    :  com.nds.core.net.ReturnPathConnection
 *  File Name           :  ReturnPathConnection.java
 *  Author              :  Steve Coul
 *  Originated          :  Steve Coul
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   mardella  $$Date:   Jun 14 2005 13:58:50  $
 *
 ******************************************************************************/

package com.nds.core.net;

import java.util.Vector;
import com.nds.core.FeatureNotSupportedException;

/**
 * This static class provides configuration management for a network return
 * path connection.
 */
public final class ReturnPathConnection {
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/* ******************************************************************** */
	/**
	 *  Return path type RS232.
	 */
	public final static int RETURNPATH_RS232 = 0;

	/**
	 * Return path type CABLE.
	 */
	public final static int RETURNPATH_CABLE = 1;

	/**
	 * Set PSTN as ReturnPath.
	 */
	public final static int RETURNPATH_PSTN = 3;

	/**
	 * Device type eth1
	 */
	public final static int DEVICE_TYPE_ETH_1 = 1;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
	/**
	 * Set Ethernet as ReturnPath.
	 */
	public final static int RETURNPATH_ETHERNET = 4;

	/**
	 * Any available ReturnPath.
	 */

	public final static int RETURNPATH_ANY = 0XFF;

	/**
	 * Device type eth0
	 */
	public final static int DEVICE_TYPE_ETH_0 = 0;
	
	/**
	 * Device type br0(Bridge Device) 
	 */
	public final static int DEVICE_TYPE_BR_0 = 2;

	/**
	 * Below constants will used to identify the communication link status.
	 */
	/**
	 * Link is not connected.
	 */
	public final static int LINK_STATE_NOT_CONNECTED = 0;

	/**
	 * Link is connected.
	 */
	public final static int LINK_STATE_CONNECTED = 1;

	/**
	 * Error in Link state 
	 */
	public final static int LINK_STATE_ERROR = 2;

	private final static boolean FEATURE_SUPPORTED = true;
//[FEATURE_RETURN_PATH_SUPPORTED_START]//
	/*
	 * For backward compatibility, this will store the information of the previously registered listener
	 * register using registerStatusListener().
	 */
	private final static int RETURNPATH_BOTH_UNAVAILABLE = -1;

	private final static int ERROR = -1;
	
	/* These values have to be insync with core */

	private final static int OFS_IF_IN_USE = 0X0002;

	private final static int OFS_IF_NOT_CONFIGURED = 0X0004;

	private final static int OFS_IF_NOT_CONNECTED = 0X0008;

	private final static int ERROR_MISSING_HARDWARE = 15;

	private final static int OFS_IF_CONFIG_PROGRESS = 1021;

	private static ReturnPathStatusListener listener = null;

	private static ListenerWrapper listenerWrapper = null;

//[FEATURE_RETURN_PATH_SUPPORTED_END]//
/**
   * Checks the return path availability for the specified return path type.
   *
   * @param	returnpathType
   *            an integer constant which defines return path type.
   *            {@link com.nds.core.net.ReturnPathConnection#RETURNPATH_RS232 }
   *            or
   *            {@link com.nds.core.net.ReturnPathConnection#RETURNPATH_CABLE }
   *            or
   *            {@link com.nds.core.net.ReturnPathConnection#RETURNPATH_PSTN }
   *            or
   *            {@link com.nds.core.net.ReturnPathConnection#RETURNPATH_ETHERNET }
   *			or
   *			{@link com.nds.core.net.ReturnPathConnection#RETURNPATH_ANY }
   *			Note: Currently only RETURNPATH_ANY is supported.
   * @return <code>true</code> if return path is available for the returnpathType.
   * 	     <code>false</code> if return path is not available for the returnpathType.
   * @throws com.nds.core.FeatureNotSupportedException if neither FEATURE_IP_SUPPORT
   *			nor FEATURE_PSTN_CALLBACK is used.
   */
	public static boolean isReturnPathAvailable(int returnpathType)
		{
//[FEATURE_RETURN_PATH_SUPPORTED_START]//
			if(FEATURE_SUPPORTED)
			{
		 		 boolean rc=false;
		 		 rc = natisReturnPathAvailable(returnpathType);
		 		 return rc;
			}
			else
//[FEATURE_RETURN_PATH_SUPPORTED_END]//
			{
				throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_IP_SUPPORT);
			}
		}
	/* ******************************************************************** */

//[FEATURE_RETURN_PATH_SUPPORTED_START]//
	private static native void registerCallbackObject(Object o);

	/* return 0 on OK, +ve on Error, -1 if connection is active */
	private static native int setDialNumber(String phone);

	/* return 0 on OK, +ve on Error, -1 if connection is active */
	private static native int setPPP(String name, String password);

	/* return 0 on OK, +ve on Error, -1 if connection is active */
	private static native int setProxy(String name, short nonsecure,
			short secure);

	/* return 0 on OK, +ve on Error, -1 if connection is active */
	private static native int startConnection();

	/* return 0 on OK, +ve on Error */
	private static native int dropConnection();

	/* return true if OfsSetSecurityMode is successful, false on Error */
	private static native boolean setSecMode(String mode);

	/* return true if natConnectIPReturnPath is successful, false on Error */
	private static native int natConnectIPReturnPath();

	/* return true if natConnectPSTNReturnPath is successful, false on Error */
	private static native int natConnectPSTNReturnPath();

	/*return true if successful, false on Error */
	private static native int natGetAvailableReturnPath();

	/*return LINK_STATE_NOT_CONNECTED or LINK_STATE_CONNECTED if successful, LINK_STATE_ERROR on Error */
	private static native int natgetCommLinkState(int interfaceType, int deviceType);
	private static native boolean natisReturnPathAvailable(int returnpathType);


	/* ******************************************************************** */
//[FEATURE_RETURN_PATH_SUPPORTED_END]//

	/* You cannot instantiate this object */
	private ReturnPathConnection() {
//[FEATURE_RETURN_PATH_SUPPORTED_START]//
		listenerWrapper = new ListenerWrapper();
//[FEATURE_RETURN_PATH_SUPPORTED_END]//
	}

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * @deprecated replaced by {@link #addStatusListener(ReturnPathStatusListener), #removeStatusListener(ReturnPathStatusListener)}
	 *             <p>
	 *              Register a listener object to be used when communication link status
	 *              changes.
	 *             </p>
	 *
	 * @param	statusListener		listener object to register.
	 * @return	<code>true</code> if registering this listener has overwritten
	 *			a previous one, <code>false</code> if this is the first
	 *			registered callback.
        * @throws com.nds.core.FeatureNotSupportedException if neither FEATURE_IP_SUPPORT
        *			nor FEATURE_PSTN_CALLBACK is used.
	 */
	public static boolean registerStatusListener(
			ReturnPathStatusListener statusListener) {
//[FEATURE_RETURN_PATH_SUPPORTED_START]//
		if(FEATURE_SUPPORTED)
		{
			boolean rc = false;

			if(listenerWrapper == null)
			{
				listenerWrapper = new ListenerWrapper();
			}

			/* Need to update the already registered listener with the passed one. */
			if (listener != null) {
				rc = true;
				/* remove the previous listener. */
				if (listenerWrapper != null)
				{
					listenerWrapper.deRegisterStatusListener(listener);
				}
			}

			listener = statusListener;
			
			if ((listenerWrapper != null) && (statusListener != null))
			{
				listenerWrapper.registerStatusListener(statusListener);
			}

			return rc;
		}
		else
//[FEATURE_RETURN_PATH_SUPPORTED_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_IP_SUPPORT);
		}
	}
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/**
	 * Add a listener object to the existing listener list, used when communication link status
	 * changes.
	 *
	 * @param	statusListener		listener object to register.
	 * @return	
	 * @throws     IllegalArgumentException  if passed listener object is null.
        * @throws com.nds.core.FeatureNotSupportedException if neither FEATURE_IP_SUPPORT
        *			nor FEATURE_PSTN_CALLBACK is used.
	 */
	public static void addStatusListener(
			ReturnPathStatusListener statusListener) throws IllegalArgumentException {
//[FEATURE_RETURN_PATH_SUPPORTED_START]//
		if(FEATURE_SUPPORTED)
		{

			if (statusListener == null) {
				throw new IllegalArgumentException("Null listener Object");
			}

			if (listenerWrapper == null)
			{
				listenerWrapper = new ListenerWrapper();
			}
			
			listenerWrapper.registerStatusListener(statusListener);
		}
		else
//[FEATURE_RETURN_PATH_SUPPORTED_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_IP_SUPPORT);
		}
	}
		
	/**
	 * Removes a listener object from the existing listener list, used to update the communication link status
	 * changes.
	 *
	 * @param	statusListener		listener object to be de-registered.
	 * @return	
	 * @throws     IllegalArgumentException  if passed listener object is null.
        * @throws com.nds.core.FeatureNotSupportedException if neither FEATURE_IP_SUPPORT
        *			nor FEATURE_PSTN_CALLBACK is used.
	 */
	public static void removeStatusListener(
			ReturnPathStatusListener statusListener) throws IllegalArgumentException {
//[FEATURE_RETURN_PATH_SUPPORTED_START]//
		if(FEATURE_SUPPORTED)
		{
	
			if (statusListener == null) {
				throw new IllegalArgumentException("Null listener Object");
			}

			if (listenerWrapper != null) {
				listenerWrapper.deRegisterStatusListener(statusListener);
			}
		}
		else
//[FEATURE_RETURN_PATH_SUPPORTED_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_IP_SUPPORT);
		}
	}

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * Attempt to configure the phone number used for PSTN dial out operations.
	 *
	 * @param	phonenumber		Dial up number string.
	 * @return	<code>true</code> if the configuration request has been honoured,
	 *			<code>false</code> if the request fails (bad number, device doesn't do dialout).
	 * @throws ReturnPathActiveException if configuration requires the network to be inactive,
	 *									 and it is currently live, this exception is raised.
        * @throws com.nds.core.FeatureNotSupportedException if neither FEATURE_IP_SUPPORT
        *			nor FEATURE_PSTN_CALLBACK is used.
	 */
	public static boolean configureDialUpNumber(String phonenumber)
			throws ReturnPathActiveException {
//[FEATURE_RETURN_PATH_SUPPORTED_START]//
		if(FEATURE_SUPPORTED)
		{
			boolean rc;
			switch (setDialNumber(phonenumber)) {
			case -1:
				throw new ReturnPathActiveException();
			case 0:
				rc = true;
				break;
			default:
				rc = false;
				break;
			}
			return rc;
		}
		else
//[FEATURE_RETURN_PATH_SUPPORTED_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_IP_SUPPORT);
		}
	}

	/**
	 * Attempt to configure the PPP login details used return path connections.
	 *
	 * @param	username		PPP username string.
	 * @param	password		PPP password string.
	 * @return	<code>true</code> if the configuration request has been honoured,
	 *			<code>false</code> if the request fails.
	 * @throws ReturnPathActiveException if configuration requires the network to be inactive,
	 *									 and it is currently live, this exception is raised.
        * @throws com.nds.core.FeatureNotSupportedException if neither FEATURE_IP_SUPPORT
        *			nor FEATURE_PSTN_CALLBACK is used.
	 */
	public static boolean configurePPPLoginDetails(String username,
			String password) throws ReturnPathActiveException {
//[FEATURE_RETURN_PATH_SUPPORTED_START]//
		if(FEATURE_SUPPORTED)
		{
			boolean rc;
			switch (setPPP(username, password)) {
			case -1:
				throw new ReturnPathActiveException();
			case 0:
				rc = true;
				break;
			default:
				rc = false;
				break;
			}
			return rc;
			}
		else
//[FEATURE_RETURN_PATH_SUPPORTED_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_IP_SUPPORT);
		}
	}

	/**
	 * Attempt to configure the Proxy Server details used return path connections.
	 *
	 * @param	proxyname		Domain name of the IP Server.
	 * @param	nonSecurePort	Port address for non-secure transactions.
	 * @param	securePort		Port address for secure transactions.
	 * @return	<code>true</code> if the configuration request has been honoured,
	 *			<code>false</code> if the request fails.
	 * @throws ReturnPathActiveException if configuration requires the network to be inactive,
	 *									 and it is currently live, this exception is raised.
        * @throws com.nds.core.FeatureNotSupportedException if neither FEATURE_IP_SUPPORT
        *			nor FEATURE_PSTN_CALLBACK is used.
	 */
	public static boolean configureProxy(String proxyname, short nonSecurePort,
			short securePort) throws ReturnPathActiveException {
//[FEATURE_RETURN_PATH_SUPPORTED_START]//
		if(FEATURE_SUPPORTED)
		{
			boolean rc;
			switch (setProxy(proxyname, nonSecurePort, securePort)) {
			case -1:
				throw new ReturnPathActiveException();
			case 0:
				rc = true;
				break;
			default:
				rc = false;
				break;
			}
			return rc;
		}
		else
//[FEATURE_RETURN_PATH_SUPPORTED_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_IP_SUPPORT);
		}
	}

	/**
	 * Attempt to connect a configured, inactive return path.
	 * The choice of selecting a Returnpath is left to the system.
	 * If the connect starts, the final result will be reflected via any listener registered with <code>registerStatusListener</code>.
	 *
	 * @return	<code>true</code> if the connection request has been honoured,
	 *			<code>false</code> if the request fails.
	 * @throws ReturnPathActiveException - If the Returnpath is already in use/not configured/not connected(hardware)/other unknown reasons.
        * @throws com.nds.core.FeatureNotSupportedException if neither FEATURE_IP_SUPPORT
        *			nor FEATURE_PSTN_CALLBACK is used.
	 */
	public static boolean connect() throws ReturnPathActiveException {
//[FEATURE_RETURN_PATH_SUPPORTED_START]//
		if(FEATURE_SUPPORTED)
		{
			boolean rc = false;
			int pathTypeAvailable = 0;

			/* Check which connection is available */
			pathTypeAvailable = natGetAvailableReturnPath();

			rc = connect(pathTypeAvailable);

			return rc;
		}
		else
//[FEATURE_RETURN_PATH_SUPPORTED_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_IP_SUPPORT);
		}
	}

	/**
	 * Attempt to connect a Specific return path. If the connect starts, the
	 * final result will be reflected via any listener registered with <code>registerStatusListener</code>.
	 *
	 * @param    ReturnPathType     The preferred return path type.
	 *    ReturnPathType can be
	 *
	 * {@link ReturnPathConnection#RETURNPATH_PSTN},
	 * {@link ReturnPathConnection#RETURNPATH_ETHERNET},
	 *
	 * @return    <code>true</code> if the connection request has been honoured,
	 *            <code>false</code> if the request fails.
	 * @throws ReturnPathActiveException - If the Returnpath is already in use/not configured/not connected(hardware)/other unknown reasons.
	 * @throws ReturnPathConnectInProgressException - If the Returnpath connection is in Progress.
        * @throws com.nds.core.FeatureNotSupportedException if neither FEATURE_IP_SUPPORT
        *			nor FEATURE_PSTN_CALLBACK is used.
	 */

	public static boolean connect(int ReturnPathType)
			throws ReturnPathActiveException {
//[FEATURE_RETURN_PATH_SUPPORTED_START]//
		if(FEATURE_SUPPORTED)
		{
			boolean rc = false;

			switch (ReturnPathType) {
			case RETURNPATH_PSTN: {
				// System.out.println(" RP_DBG: case PSTN:");
				switch (natConnectPSTNReturnPath()) {
				case -1:
					throw new ReturnPathActiveException();
				case 0: {
					rc = true;
					break;
				}
				case OFS_IF_IN_USE:
					throw new ReturnPathActiveException("RETURNPATH IN USE ");
				case OFS_IF_NOT_CONFIGURED:
					throw new ReturnPathActiveException(
							"RETURNPATH NOT CONFIGURED ");
				case OFS_IF_NOT_CONNECTED:
					throw new ReturnPathActiveException("RETURNPATH NOT CONNECTED ");
				case ERROR_MISSING_HARDWARE:
					throw new ReturnPathActiveException(
							"RETURNPATH INTERFACE NOT AVAILABLE ");
				default:
					rc = false;
					break;
				}
			}
				break;

			case RETURNPATH_ETHERNET: {
				// System.out.println(" RP_DBG: case ETHERNET:");
				switch (natConnectIPReturnPath()) {
				case -1:
					throw new ReturnPathActiveException();
				case 0: {
					rc = true;
					break;
				}
				case OFS_IF_IN_USE:
					throw new ReturnPathActiveException("RETURNPATH IN USE ");
				case OFS_IF_NOT_CONFIGURED:
					throw new ReturnPathActiveException(
							"RETURNPATH NOT CONFIGURED ");
				case OFS_IF_NOT_CONNECTED:
					throw new ReturnPathActiveException("RETURNPATH NOT CONNECTED ");
				case ERROR_MISSING_HARDWARE:
					throw new ReturnPathActiveException(
							"RETURNPATH INTERFACE NOT AVAILABLE ");
				case OFS_IF_CONFIG_PROGRESS:
					throw new ReturnPathConnectInProgressException(
							"RETURNPATH INTERFACE CONFIGURATION IN PROGRESS ");
				default:
					rc = false;
					break;
				}
			}
				break;

			case RETURNPATH_BOTH_UNAVAILABLE:
				throw new ReturnPathActiveException("NO RETURNPATH AVAILABLE ");

			default:
				rc = false;
				break;
			}

			return rc;
		}
		else
//[FEATURE_RETURN_PATH_SUPPORTED_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_IP_SUPPORT);
		}
	}

	/**
	 * Attempt to disconnect an active return path.
	 * If the request is accepted, the final result will be reflected via any listener registered
	 * with <code>registerStatusListener</code>.
	 * @return	<code>true</code> if the request has been honoured,
	 *			<code>false</code> if the request fails.
        * @throws com.nds.core.FeatureNotSupportedException if neither FEATURE_IP_SUPPORT
        *			nor FEATURE_PSTN_CALLBACK is used.
	 */
	public static boolean disconnect() {
//[FEATURE_RETURN_PATH_SUPPORTED_START]//
		if(FEATURE_SUPPORTED)
		{
			boolean rc;
			switch (dropConnection()) {
			case 0:
				rc = true;
				break;
			default:
				rc = false;
				break;
			}
			return rc;
		}
		else
//[FEATURE_RETURN_PATH_SUPPORTED_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_IP_SUPPORT);
		}
	}

	/**
	 * Check to see if the application already has an active return channel.
	 *
	 * @return	<code>true</code> if the application has already started a return path
	 *			connection, <code>false</code>otherwise. Also returns false if neither 
	 *			FEATURE_IP_SUPPORT nor FEATURE_PSTN_CALLBACK is used.
	 */
	public static native boolean isActive();

	/**
	 * Sets the security mode for return path connections.
	 * This defines the type of authentication and the type of encryption that will
	 * be used.
	 *
	 * @param   mode   A formatted string that specifies the details of the security
	 *                 mode to set.
	 *                 Please contact your local NDS representative for more information.
	 * @return  <code>true</code> Security mode successfully set.
	 *          <code>false</code> Error setting security mode.
        * @throws com.nds.core.FeatureNotSupportedException if neither FEATURE_IP_SUPPORT
        *			nor FEATURE_PSTN_CALLBACK is used.
	 */
	public static boolean setSecurityMode(String mode) {
//[FEATURE_RETURN_PATH_SUPPORTED_START]//
		if(FEATURE_SUPPORTED)
		{
			boolean rc;

			rc = setSecMode(mode);

			return rc;
		}
		else
//[FEATURE_RETURN_PATH_SUPPORTED_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_IP_SUPPORT);
		}
	}
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/**
	 * Gets the state [i.e.CONNECTED/NOTCONNECTED/ERROR] of a particular
	 * Connections [i.e. RS232, CABLE, PSTN, ETHERNET] link interface. This
	 * defines the state of particular link.
	 *
	 * <P>For Fusion:connection interface type can only be {@link com.nds.core.net.ReturnPathConnection#RETURNPATH_ETHERNET }
	 * and interface device type can only be be {@link com.nds.core.net.ReturnPathConnection#DEVICE_TYPE_ETH_0 }
	 * </P>
	 *
	 * @param interfaceType
	 *            an interger constants define the connection interface type.
	 *            {@link com.nds.core.net.ReturnPathConnection#RETURNPATH_RS232 }
	 *            or
	 *            {@link com.nds.core.net.ReturnPathConnection#RETURNPATH_CABLE }
	 *            or
	 *            {@link com.nds.core.net.ReturnPathConnection#RETURNPATH_PSTN }
	 *            or
	 *            {@link com.nds.core.net.ReturnPathConnection#RETURNPATH_ETHERNET }
	 * 
	 * @param deviceType
	 *            an interger constants define the interface device type.
	 *            {@link com.nds.core.net.ReturnPathConnection#DEVICE_TYPE_ETH_0 }
	 *            or
	 *            {@link com.nds.core.net.ReturnPathConnection#DEVICE_TYPE_ETH_1 }
	 *            or
	 *            {@link com.nds.core.net.ReturnPathConnection#DEVICE_TYPE_BR_0 }
	 * @throws IllegalArgumentException
	 *             If passed parameter interfaceType or deviceType is Invaild.
	 * @return integer constants return state of the connection.
	 *         {@link com.nds.core.net.ReturnPathConnection#LINK_STATE_NOT_CONNECTED}
	 *         or
	 *         {@link com.nds.core.net.ReturnPathConnection#LINK_STATE_CONNECTED}
	 *         or {@link com.nds.core.net.ReturnPathConnection#LINK_STATE_ERROR}
	 *         or {@link com.nds.core.net.ReturnPathConnection#ERROR}
        * @throws com.nds.core.FeatureNotSupportedException if neither FEATURE_IP_SUPPORT
        *			nor FEATURE_PSTN_CALLBACK is used.
	 */

	public static int getConnectionState(int interfaceType, int deviceType)
			throws IllegalArgumentException {
//[FEATURE_RETURN_PATH_SUPPORTED_START]//
		if(FEATURE_SUPPORTED)
		{

			int linkState = LINK_STATE_ERROR;
			switch (interfaceType) {
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
			case RETURNPATH_RS232:
			case RETURNPATH_CABLE:
			case RETURNPATH_PSTN:
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
			case RETURNPATH_ETHERNET:
				break;
			default:
				throw new IllegalArgumentException("Invalid argument interfaceType");
			}
			if ((deviceType != DEVICE_TYPE_ETH_0)
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
					&& (deviceType != DEVICE_TYPE_ETH_1)
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
					&& (deviceType != DEVICE_TYPE_BR_0)
					){
				throw new IllegalArgumentException("Invalid argument deviceType");
			}
			linkState = natgetCommLinkState(interfaceType, deviceType);
			return linkState;
		}
		else
//[FEATURE_RETURN_PATH_SUPPORTED_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_IP_SUPPORT);
		}
	}

//[FEATURE_RETURN_PATH_SUPPORTED_START]//
	static class ListenerWrapper {

		/* 
		 * Vector that maintains the notification for Return Path status.
		 */
		private Vector notifyListenerList = null;

		/*
		 * Callback function for the native layer, called when ReturnPath Status events are recieved.
		 */
		public void returnStatusEvent(boolean status, byte area, byte fault) {

			for (int i = 0; i < notifyListenerList.size(); i++)
			{
				final ReturnPathStatusListener statusListener = 
					(ReturnPathStatusListener) notifyListenerList.elementAt(i);
				
				if (statusListener != null)
				{
					statusListener.returnPathStatusChanged(status, area, fault);
				}
			}
		}

		public ListenerWrapper() {
			final int size = 5;
			notifyListenerList = new Vector(0, size);
		}

		private boolean isAlreadyAdded(ReturnPathStatusListener appListener) {
			boolean alreadyRegistered = false;
			ReturnPathStatusListener listener = null;
			
			for (int i = 0; i < notifyListenerList.size(); i++) {
				listener = (ReturnPathStatusListener) (notifyListenerList
						.elementAt(i));
				if (appListener.equals(listener)) {
					alreadyRegistered = true;
					break;
				}
			}
			
			return alreadyRegistered;
		}
		
		/*
		 * Method to register the listener for handling return path status events.
		 */
		public void registerStatusListener(ReturnPathStatusListener listener) {
			
			if (listenerWrapper.isAlreadyAdded(listener) == false)
			{
				if (notifyListenerList.size() == 0) {
					registerCallbackObject(listenerWrapper);
				}
				notifyListenerList.addElement(listener);
			}
		}
		
		/*
		 * Method to deregister the listener for handling return path status events.
		 */
		public void deRegisterStatusListener(ReturnPathStatusListener listener) {
			if (notifyListenerList.size() > 0) {
				notifyListenerList.removeElement(listener);
				if (notifyListenerList.size() == 0) {
					registerCallbackObject(null);
				}
			}
		}
	}
//[FEATURE_RETURN_PATH_SUPPORTED_END]//

}
