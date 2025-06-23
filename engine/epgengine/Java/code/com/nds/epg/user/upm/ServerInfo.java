//[FEATURE_DUPM_SUPPORT_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.user.upm
 *  File Name           :  ServerInfo.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         :  Interface to provide Server info.
 *
 ******************************************************************************/
package com.nds.epg.user.upm;

/**
 * <code>ServerInfo</code> provides server info to application.
 */
public interface ServerInfo {
	/**
	 * Method to get the server info type
	 * 
	 * @return int can be any of the below, <br>
	 *         {@link com.nds.core.ip.ServerInfoType#CMDC_SERVER_INFO}, <br>
	 *         {@link com.nds.core.ip.ServerInfoType#UPM_SERVER_INFO}, <br>
	 *         {@link com.nds.core.ip.ServerInfoType#PPS_SERVER_INFO}, <br>
	 *         {@link com.nds.core.ip.ServerInfoType#PRM_SERVER_INFO}
	 */
	public int getType();
}
//[FEATURE_DUPM_SUPPORT_END]//