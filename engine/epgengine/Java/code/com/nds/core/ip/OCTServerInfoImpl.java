//[FEATURE_IP_PDL_START]//
/* ******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.ip										*
 *  File Name           :  OCTServerInfoImpl.java                     		    *
 *  Author              :  basavantak                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  To get oct server information				                        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/
 
package com.nds.core.ip;

/**
 * @see com.nds.core.ip.OCTServerInfo for more information
 * 
 */
public class OCTServerInfoImpl implements OCTServerInfo {
      
    private String serverName;

    private String portNumber;

    public OCTServerInfoImpl() {
        this.serverName = new String();
		this.portNumber = new String();
    }

	public String getServerURI() {
        return (serverName+":"+portNumber);
	}

    public String getServerName(){
        return serverName;
    }

    public String getPortNumber() {
        return portNumber;
    }

}
//[FEATURE_IP_PDL_END]//

