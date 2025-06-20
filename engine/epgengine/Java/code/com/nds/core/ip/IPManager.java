/* ****************************************************************************
 *  Copyright (c) 2006  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L 
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  
 *  Task/Module Name    :  Proj.com.nds.core.ip
 *  File Name           :  IPManager.java 
 *  Author              :  SHIV KEDIA
 *  Originated          :
 *  Description         : Interface the IP Manager
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Modification History)
 *  -------------------------------------------------------
 *  
 ******************************************************************************/
package com.nds.core.ip;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.STBException;



/**
 * <br>
 * The IPManager is a Singleton class that is the central point for controlling
 * the IP diagnostics {@link com.nds.core.ip.IPDiagnostics},ServerInfo
 * {@link com.nds.core.ip.ServerInfo}and IP requests
 * {@link com.nds.core.ip.IPRequest}and response
 * {@link com.nds.core.ip.IPResponse}of various types. Currently, only OIG
 * query is supported. <br>
 * <br>
 * 1.The IP manager is responsible for Different server info the STB with the IP
 * configuration parameters, Headend server parameters, SI multicast address,
 * EMM multicast addresses. <br>
 * 2.The diagnostic information requested by the application will be serviced by
 * the IP manager. (Diagnostics information like DHCP server, DNS server,
 * gateway, subnet mask, port number, STBphysical address,STBIP address etc.).
 * <br>
 * 3.Any changes in IPdiagnostics and server information will be updated to
 * application through an OCT update event that should be handle through OCT
 * update listener by application. <br>
 * 4.It also handles the request [Query] and response to server, which gives
 * asset data, both filtered and ordered,and CA related data per on-demand
 * request to the headend. <br>
 * <p/>
 * 
 * <pre>
 * 
 *  
 *   
 *    
 *     
 *             &lt;font color = &quot;blue&quot;&gt;
 *                  //This class is used to represent an IPManager entry.
 *                  //IPManager.getInstance()will return an instance of this IPManagerclass.
 *                  //Create an object of singlton class IPmanager that we are going to use in below sample codes
 *             &lt;p/&gt;
 *                  IPManager myIPManagerObj = IPManager.getInstance();
 *             &lt;p/&gt;
 *             &lt;/font&gt;&lt;font color = &quot;red&quot;&gt;Sample code: 1 &lt;/font&gt;&lt;font color = &quot;blue&quot;&gt;
 *             &lt;p/&gt;
 *                  //Sample code for IPDiagnosticsInfomation
 *                  //myIPManagerObj.getIPDiagnostics()will return an object of class
 *                  //IPDiagnostics. By using this object application can access all the methods
 *                  //defined under IPDiagnostics interface {@link com.nds.core.ip.IPDiagnostics}.
 *             &lt;p/&gt;
 *             &lt;b&gt;Code example for IPDiagnostics:&lt;/b&gt;
 *                  // Use all methods those are within a IPDiagnostics {@link com.nds.core.ip.IPDiagnostics}
 *                  // Create the IPDiagnostics object
 *                  IPDiagnostics myDiagObj = myIPManagerObj.getIPDiagnostics();
 *                  byte [] macAddress;
 *             &lt;p/&gt;
 *                  // If there are info under IPDiagnostics
 *                  if (myDiagObj != null)
 *                  {
 *                      // For example get physical address.
 *                  try{
 *                      	macAddress = myDiagObj.getMAddress(IPDiagnosticsType.STB_MAC_ADDRESS)
 *                      }catch(IPException e1)
 *                      {
 *                       // here user can handle IPException thrown by above method
 *                       // for example print Stack trace &amp; print message
 *                          e1.printStackTrace();
 *                          e1.getmessage();
 *                      }
 *                         
 *                      // as shown above we can access all methods of {@link com.nds.core.ip.IPDiagnostics}
 *                  }
 *             &lt;p/&gt;
 *             &lt;/font&gt;&lt;font color = &quot;red&quot;&gt;Sample code ::2&lt;/font&gt;&lt;font color = &quot;blue&quot;&gt;
 *                   //Sample code for ServerInfo
 *                   //myIPManagerObj.ServerInfoList(serverinfotype)will return an list of  objects of class
 *                   //ServerInfo. By using this object application can access all the methods
 *                   //defined under ServerInfo interface {@link com.nds.core.ip.SerevrInfo}.
 *             &lt;p/&gt;
 *             &lt;b&gt;Code example for SerevrInfo:&lt;/b&gt;
 *             &lt;p/&gt;
 *                  // Use all methods those are within a ServerInfo {@link com.nds.core.ip.ServerInfo}
 *                  // get the ServerInfo object from ServerInfoList
 *                  ServerInfo serverInfoobj = myIPManagerObj.getServerInfoList(ServerInfoType.OIG_SERVER_INFO).elementAt(0);
 *                  // Above pass parameter is serverinfotype.This Server infoType can be any of from {@link com.nds.core.ip.ServerInfoInfoType}
 *                  string uRL;
 *             &lt;p/&gt;
 *                  // If there are info under ServerInfo object
 *                  if (serverInfoobj != null)
 *                  {
 *                      // For example get hostname for that server .
 *                      try{
 *                      	String serverName = serverInfoobj.getName()
 *                      // as shown above we can access all methods of {@link com.nds.core.ip.ServerInfo}
 *                         }catch(IPException e1)
 *                      	{
 *                       			// here user can handle IPException thrown by above method
 *                       			// for example print Stack trace &amp; print message
 *                          	e1.printStackTrace();
 *                          	e1.getMessage();
 *                      	}
 *                  }   
 *             &lt;p/&gt;
 *             &lt;/font&gt;&lt;font color = &quot;red&quot;&gt;Sample code ::3&lt;/font&gt;&lt;font color = &quot;blue&quot;&gt;
 *                  &lt;b&gt;Code example for IPRequest:&lt;/b&gt;
 *             &lt;p/&gt;
 *                  IPRequest   requestObj;
 *                  int         reqeustID;
 *             &lt;p/&gt;
 *                  try{ 
 *                      requestObj  = myIPManagerObj.createIPRequest(REQUEST_TYPE_OIG, &quot;/VOD/AIGL/request&quot;, 5, 2, &quot;OQTP://10.201.239.123:1234/VOD&quot;);
 *                  }catch(IllegalArgumentException ex1){
 *                  
 *                  }
 *                  
 *                  try{
 *                      requestID   = requestObj.send();
 *                  }catch(IPException ex3){
 *                      //handle the IPException here
 *                  }
 *             &lt;p/&gt;
 *                  //End OF sample Code
 *             &lt;p/&gt;
 *             &lt;/font&gt;
 *      
 *     
 *    
 *   
 *  
 * </pre>
 */
public abstract class IPManager {

	/**
	 * Used to create a request of OIG type. See
	 * {@link IPManager#createIPRequest(int)}
	 */
	public static final int REQUEST_TYPE_OQTP = 2;

	/**
	 * Constant to create Name Resolution Request Type Synchronous.
	 * {@link IPManager#createHostNameResolutionRequest(String, int, int)}
	 */
	public static final int NAME_RESOLUTION_REQUEST_TYPE_SYNCHRONOUS = 0;

	/**
	 * Constant to create Name Resolution Type Asynchronous.
	 * {@link IPManager#createHostNameResolutionRequest(String, int, int)}
	 */
	public static final int NAME_RESOLUTION_REQUEST_TYPE_ASYNCHRONOUS = 1;
	/**
	 * The private class instance based on singleton class design pattern.
	 */
	private static IPManager _Instance = null;

	public static final boolean featureEnabled = true;
	
	/**
	 * Constant used to indicate the devicetype as ethernet with the interface
	 * coexistance enabled
	 */
	public static final int NW_DEV_TYPE_ETHERNET = 0;
	
	/**
	 * Constant used to indicate the devicetype as wifi with the interface
	 * coexistance enabled
	 */
	public static final int NW_DEV_TYPE_WIFI = 1;

	/**
	 * Constant used to indicate the device type as MoCA
	 */
	public static final int NW_DEV_TYPE_MOCA = 3;
	
	/**
	 * Constant used to indicate the device type as Bridge
	 */
	public static final int NW_DEV_TYPE_BRIDGE = 4;

	/**
	 * Constant used to indicate the unknown devicetype
	 * 
	 */
	public static final int DEV_TYPE_INVALID = 0x7F;
	/**
	 * Method to get the IPManager instance.
	 * 
	 * @return IPManager Returns the IPManager instance
	 */
	public static IPManager getInstance() {
		//[FEATURE_IP_SUPPORT_START]//
		if (featureEnabled) {
			if (_Instance == null) {
				_Instance = new IPManagerImpl();
			}
			return _Instance;
		} else
		//[FEATURE_IP_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_IP_SUPPORT);
		}
	}

	/**
	 * Create a default IPRequest object of the type specified. Currently, only
	 * OIG requests are supported. <p/>The default values of the IPRequest
	 * object could be as follows <br>
	 * reqString - null <br>
	 * timeOut -<br>
	 * numOfRetry -<br>
	 * url - null
	 * 
	 * @param requestType
	 *            Type of the protocol, like
	 *            {@link com.nds.core.ip.IPManager#REQUEST_TYPE_OQTP}
	 * @return IPRequest object of the specified type.
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public abstract IPRequest createIPRequest(int requestType)
			throws IllegalArgumentException;

	/**
	 * Create an IPRequest object of the specified type and parameters like URL,
	 * number of retries, timeout and request string. <br>
	 * Currently, only OIG requests are supported.
	 * 
	 * @param requestType
	 *            The protocol type, like
	 *            {@link com.nds.core.ip.IPManager#REQUEST_TYPE_OQTP}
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
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public abstract IPRequest createIPRequest(int requestType,
			String reqString, long timeOut, int numOfRetry, String url)
			throws IllegalArgumentException;

	/**
	 * Register to listen for response to IP requests sent. <p/>User will be
	 * notified in the following two cases: <br>
	 * 1. If the response is been received from server <br>
	 * 2. If the system failed to get the response
	 * 
	 * @param listener
	 *            The IPResponseListener object is registered to get the
	 *            notification about the data that is requested.
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 *  
	 */
	public abstract void registerIPResponseListener(IPResponseListener listener)
			throws IllegalArgumentException;

	/**
	 * De-register the listener for IP responses.
	 * 
	 * @param listener
	 *            The IPResponseListener object.
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 *  
	 */
	public abstract void deregisterIPResponseListener(
			IPResponseListener listener) throws IllegalArgumentException;

	/**
	 * Registration API to get the config file acquired notification.
	 * 
	 * @param listener
	 *            Object of ConfigFileStatusListener
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public abstract void registerConfigFileStatusListener(
			ConfigFileStatusListener listener) throws IllegalArgumentException;

	/**
	 * De-Registration API to remove the config file acquired notification
	 * listener.
	 * 
	 * @param listener
	 *            Object of ConfigFileStatusListener
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public abstract void deRegisterConfigFileStatusListener(
			ConfigFileStatusListener listener) throws IllegalArgumentException;

	/**
	 * Get reference to an object of <code>IP Diagnostics</code> class
	 * {@link com.nds.core.ip.IPDiagnostics}<br>
	 * As soon as application will receive a new OCT event they can update there
	 * diagnostics information.
	 * 
	 * @return IPDiagnostics object {@link com.nds.core.ip.IPDiagnostics}
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 */
	public abstract IPDiagnostics getIPDiagnostics() throws IPException;
	
	/**
	 * Get reference to an object of <code>IP Diagnostics</code> class
	 * {@link com.nds.core.ip.IPDiagnostics}<br>
	 * Application can query for diagnostics parameters based on the
	 * IPDiagnostics object created by using deviceType
	 *
	 * @param deviceType
	 *            : Network deviceType should be one of :
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_ETHERNET} or
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_WIFI} or
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_MOCA} or
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_BRIDGE}
	 * @return IPDiagnostics object {@link com.nds.core.ip.IPDiagnostics}
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 * @throws IllegalArgumentException
	 *             - If input parameter is invalid.
	 */
	public abstract IPDiagnostics getIPDiagnostics(int deviceType)
			throws IPException, IllegalArgumentException;
	/**
	 * @deprecated replaced by {@link #getIPProvisionInfo()}
	 *             <li>use IPProvisionInfo object to get
	 *             getServerInfoList(ServerInfoFilter)</li>
	 * @see IPManager.getIPProvisionInfo() Get reference to an list of objects
	 *      <code>IP ServerInfo</code> class <br>
	 *      <p>
	 *      As soon as application will receive a new OCT event they should
	 *      update their Server information.
	 *      </p>
	 * @param filter
	 *            is an object of ServerInfoFilter class. Application need to
	 *            set the filter before calling this Interface. filter contains
	 *            server info type .{@link com.nds.core.ip.ServerInfoType }
	 * @return List of ServerInfo object {@link com.nds.core.ip.ServerInfo}
	 * @throws IPException
	 *             Requested Serevr information is not available.
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public abstract ServerInfoList getServerInfoList(ServerInfoFilter filter)
			throws IPException;

	/**
	 * Method to get the IPProvisionInfo object, through which application can
	 * query verious provisioning information
	 * 
	 * @return IPProvisionInfo
	 * @throws IPException -
	 *             IF unable to get the IPProvisionInfo
	 */
	public abstract IPProvisionInfo getIPProvisionInfo() throws IPException;

	/**
	 * Register to listen for OCT event status notification .this listener will
	 * notify the arrival of OCT Event to application. <br>
	 * As soon as application will receive an new OCT event they should update
	 * their diagnostics and provision information.
	 * 
	 * @param listener
	 *            Object of OCTUpdateListener -
	 *            {@link com.nds.core.ip.OCTUpdateListener}
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public abstract void registerOCTUpdateListener(OCTUpdateListener listener)
			throws IllegalArgumentException;

	/**
	 * De-Register the listener for OCT event status
	 * 
	 * @param listener
	 *            Object of OCTUpdateListener -
	 *            {@link com.nds.core.ip.OCTUpdateListener}
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public abstract void deRegisterOCTUpdateListener(OCTUpdateListener listener)
			throws IllegalArgumentException;
    
    /**
	 * Method to get the OCTServerInfo object, through which application can
	 * query OCT server info information
	 * 
	 * @param serverType
	 *        The int value defined in OCTServerInfo interface for different servers.
	 *
	 * @return OCTServerInfo object {@link com.nds.core.ip.OCTServerInfo}
	 *
	 * @throws IPException -
	 *             If unable to get the OCTServerInfo
	 *         STBException -
	 *             If server type passed is invalid
	 */
	public abstract OCTServerInfo getOCTServerInfo(int serverType)
	        throws STBException, IPException;
	/**
	 * Method to get the PingRequest object, through which application can ping
	 * to requested IP Address.
	 * 
	 * @param address
	 *            Address on which JEPG want to ping
	 * 
	 * @param timeOut
	 *            timeout in seconds.
	 * 
	 * @param numOfRetry
	 *            Maximum retries which the STB should perform to PING the
	 *            server.
	 * 
	 * @return PingRequest object {@link com.nds.core.ip.PingRequest}
	 * 
	 * @throws NullPointerException -
	 *             If input parameter is NULL.
	 * 
	 * @throws IllegalArgumentException -
	 *             If input parameter is invalid.
	 */
	public abstract PingRequest createPingRequest(String address, int timeOut,
			int numOfRetry) throws IllegalArgumentException,
			NullPointerException;

	
	/**
	 * Method to get the PingRequest object, through which application can ping
	 * to requested IP Address.
	 * 
	 * @param address
	 *            Address on which JEPG want to ping
	 * 
	 * @param timeOut
	 *            timeout in seconds.
	 * 
	 * @param numOfRetry
	 *            Maximum retries which the STB should perform to PING the
	 *            server.
	 * 
	 * @param deviceType
	 *            : Network deviceType should be one of :
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_ETHERNET} or
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_WIFI}
	 * 
	 * @return PingRequest object {@link com.nds.core.ip.PingRequest}
	 * 
	 * @throws NullPointerException -
	 *             If input parameter is NULL.
	 * 
	 * @throws IllegalArgumentException -
	 *             If input parameter is invalid.
	 */
	public abstract PingRequest createPingRequest(String address, int timeOut,
			int numOfRetry,int deviceType);
	
	/**
	 * Method to get the NameResolutionRequest object, through which JEPG can
	 * Resolve Host name.
	 * 
	 * @param name.
	 *            host name.
	 * @param requestType
	 *            {@link com.nds.core.ip.IPManager#NAME_RESOLUTION_REQUEST_TYPE_SYNCHRONOUS},
	 *            {@link com.nds.core.ip.IPManager#NAME_RESOLUTION_REQUEST_TYPE_ASYNCHRONOUS}
	 * 
	 * @param lookInCache
	 *            If true then check in Local cache to resolve Host Name.
	 * 
	 * @return NameResolutionRequest object
	 *         {@link com.nds.core.ip.NameResolutionRequest}
	 * 
	 * @throws NullPointerException -
	 *             If input parameter is NULL.
	 * 
	 * @throws IllegalArgumentException -
	 *             If input parameter is invalid.
	 */
	public abstract NameResolutionRequest createNameResolutionRequest(
			String name, int requestType, boolean lookInCache)
			throws IllegalArgumentException, NullPointerException;

	/**
	 * Recover network stack of STB. This method can be used when the network
	 * unreachable.
	 *
	 * MW performs reset of network in multiple possible steps and responds with
	 * status.<br>
	 * - LNB reset (in some projects HPNA switch/MoCA switch is used for
	 * network, powered via LNB, hence LNB reset will reset ip network).<br>
	 * - Network interface bring down and bring up. (kernel calls to make
	 * interface down/up)
	 *
	 * @param listener
	 *            The RecoverNetworkStatusListener object is registered to get
	 *            the status of the recovery.
	 * @throws IPException
	 *            Any of the steps failed in middleware.
	 */
	public abstract void recoverNetwork(RecoverNetworkStatusListener listener) throws IPException;
}