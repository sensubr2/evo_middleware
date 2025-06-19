/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG ENgine
 *  Task/Module Name    :  com.nds.core.dlna
 *  File Name           :  DLNAServerDevice.java
 *  Author              :  Vijay Prakash
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;


/**
 * <br>
 * The <code> DLNAServer </code> is a Singleton class that is the central point
 * for controlling the MR DVR functionality. <br>
 * <p>
 * DLNAServer has been added to support the MR DVR functionality that enables
 * STB to function as a server. An STB with MR DVR functionality can be
 * discovered by other clients - STBs(PVR or Zapper) as any other DLNA Device.
 * The recorded content on a MR DVR Server can then be played back by the
 * connected clients. This should not be confused with DMS device.
 * </p>
 * 
 * <p>
 * 1. DLNAServer provides API to enable or disable the MR DVR function. It is
 * enabled by default. See <code> enable </code> API <br>
 * <code> isEnabled </code> can be used to get the enabled status of Server <br>
 * 
 * 2. It also provides APIs to get and set the friendly name. The default
 * friendly name is of the format "STB HW ID" - "STB serial NO" Example:
 * 56-1234567890<br>
 * </p>
 */
public class DLNAServer {
	DLNAServer() {
		/* Default Constructor */
	}

	/**
	 * @deprecated use new method
	 *             {@link com.nds.epg.system.UPNPDeviceSettings#enableServices(int, boolean)}
	 *
	 *             Enable or Disable DLNAServer i.e. MR DVR Server. DLNAServer
	 *             is enabled by default. The enabled status will persist after
	 *             reboot as it will be stored in NVRAM.
	 *
	 * @param enable
	 *            - pass true to enable, false to disable
	 * 
	 * @throws DLNAException
	 *             If failed to enable or disable
	 */
	public void enable(boolean enable) throws DLNAException {
		throw new DLNAException(DLNAException.DLNA_SERVER_OPERATION_FAILED);
	}

	/**
	 * @deprecated use new method
	 *             {@link com.nds.epg.system.UPNPDeviceSettings#getFriendlyName()}
	 *
	 *             Get the friendly name of DLNAServer i.e. MR DVR Server.
	 *
	 * @return friendly name string representing the MR DVR Server name.
	 * 
	 * @throws DLNAException
	 *             If failed fetch the friendly name
	 */
	public String getFriendlyName() throws DLNAException {
			throw new DLNAException(DLNAException.DLNA_SERVER_OPERATION_FAILED);
	}

	/**
	 * @deprecated use new method
	 *             {@link com.nds.epg.system.UPNPDeviceSettings#setFriendlyName(String)}
	 *
	 *             Set the friendly name of DLNAServer i.e. MR DVR Server. This
	 *             can be called any time, regardless of server being enabled or
	 *             not.
	 *
	 * @param name
	 *            - Friendly name String
	 * 
	 * @throws DLNAException
	 *             If failed to set friendly name
	 * 
	 * @throws IllegalArgumentException
	 *             if null friendly name is passed.
	 */
	public void setFriendlyName(String name) throws DLNAException,
			IllegalArgumentException {
		throw new DLNAException(DLNAException.DLNA_SERVER_OPERATION_FAILED);
	}

	/**
	 * @deprecated use new method
	 *             {@link com.nds.epg.system.UPNPDeviceSettings#getCurrentlyEnabledServices()}
	 *
	 *             Get the status of DLNAServer i.e. MR DVR Server, whether
	 *             enabled or disabled
	 *
	 * @return true if enabled, false if disabled
	 * 
	 * @throws DLNAException
	 *             If failed to get enabled status
	 */
	public boolean isEnabled() throws DLNAException {
        return false;
    }
}	
//[FEATURE_MEDIA_EXTENDER_END]//
