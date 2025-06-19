/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  Proj.com.nds.core.pnp                  				*
 *  File Name           :  PnPManager.java	     	        				*
 *  Author              :  Rajesh Jain                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Plug and Play Device Manager for registering the listener.*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *
 *                                                                             	*
 ****************************************************************************** */


 package com.nds.core.pnp;

  /**
  * <br>
  * The PnPManager is a Singleton class that is the central point for controlling
  * the pnp Package. <br>
  * <br>
  * 1.The PnP manager is responsible for getting PnPDeviceAttached/PnPDeviceDtached
  * notification from EPGE  with payload.Payload have DeviceAttached,ActionType and
  * SubDeviceAttached <br>
  * 2. It also gives detailed information related with the subDevice attached with the
  * STB.Information like VendorId,ProductId,deviceClass etc.
  * <br>
  */

 public abstract class PnPManager {

	private static PnPManager _Instance = null;


		/**
		 * Method to get the PnPManager instance.
		 *
		 * @return PnPManager Returns the PnPManager instance
		 */
		public static PnPManager getInstance() {
			if (_Instance == null) {
				_Instance = new PnPManagerImpl();
			}
			return _Instance;
		}


	/**
	 * Register to listen for PNP event status notification .this listener will
	 * notify the arrival of PNP Event to application. <br>
	 *
	 * @param listener
	 *            Object of PnPDeviceConnectionListener -{@link com.nds.core.pnp.PnPDeviceConnectionListener}
	 */

	public abstract void addPnPDeviceConnectionListener(PnPDeviceConnectionListener listener)
				throws IllegalArgumentException;

	/**
	 * De-Register the listener for PNP event status
	 *
	 * @param listener
	 *            Object of PnPDeviceConnectionListener -
	 *            {@link com.nds.core.pnp.PnPDeviceConnectionListener}
	 */

	public abstract void removePnPDeviceConnectionListener(PnPDeviceConnectionListener listener)
			throws IllegalArgumentException;




	/**
	 * This gets the list of PnP Device Information.
	 * If no element present it throughs NoSuchElementException.
	 *
	 * @param listener
	 *			  Object of PnPDevice -
	 *			  {@link com.nds.core.pnp.PnPDevice}
	 */


 	public abstract PnPDeviceList getPnPDeviceList();

	/**
	 * Register to listen for PNP Storage Device event status notification .this
	 * listener will notify the arrival of PNP Storage device Event to application. <br>
	 *
	 * @param listener
	 *            Object of PnpStorageDeviceListener -{@link com.nds.core.PnP.PnPDiskListener}
	 */

	public abstract void addPnPStorageDeviceListener(PnPStorageDeviceListener listener)
				throws IllegalArgumentException;

	/**
	 * De-Register the listener for PNP Storage Device event status
	 *
	 * @param listener
	 *            Object of PnPStorageDeviceListener -
	 *            {@link com.nds.core.PnP.PnPStorageDeviceListener}
	 */

	public abstract void removePnPStorageDeviceListener(PnPStorageDeviceListener listener)
			throws IllegalArgumentException;


 	}


