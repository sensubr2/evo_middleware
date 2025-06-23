/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        	:  NDS EPG Engine
 *  Task/Module Name    	:  com.nds.epg.diagnostics
 *  File Name           	:  MediaGatewayClientInfo.java
 *  Author              	:  Gaurav B
 *  Originated          	:
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.diagnostics;

import com.nds.epg.appbase.Locator;

/**
 * The <code>MediaGatewayClientInfo</code>  provides objects to get
 * all the Remote Connected client  related information.
 */

public interface MediaGatewayClientInfo {
    
  /**
   * Gets the ip address of this client.
   *
   * @return ip address of remote client in string format
   */
  public String getIp();
  
  /**
   * Gets the id of this client.
   *
   * @return drm device id  of remote client in string format
   */
  public String getId();

  /**
   * Gets the current locator associated with the Media Gateway connected client.
   * the type of the locator shall be either DVBEVentLocator in case of live streaming scenario or XTVEventLocator in case of recorded content streaming scenario. 
   * @return the locator of the connected client when succeeded else it returns null in case of failure.
   */
  public Locator getLocator();
  
}
