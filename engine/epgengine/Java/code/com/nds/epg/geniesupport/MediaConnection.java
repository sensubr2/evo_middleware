//[FEATURE_GENIE_SUPPORT_START]//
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
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.geniesupport
 *  File Name           :  MediaConnection.java
 *  Author              :  Thangarasu K
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.geniesupport;

public interface MediaConnection {

	/* Invalid media connection type */
	public static final int MEDIA_CONNECTION_TYPE_INVALID	= 0;
	
	/* Live media connection */
	public static final int MEDIA_CONNECTION_TYPE_LIVE 		= 1;
	
	/* SI media connection */
	public static final int MEDIA_CONNECTION_TYPE_SI 		= 2;
	
	/* Record media connection */
	public static final int MEDIA_CONNECTION_TYPE_RECORD	= 3;	
	
	/**
	 * @return the frontEndDeviceType {@link com.nds.epg.system.transportstream.FrontEndType}
	 */
	public int getFrontEndDeviceType();
}

//[FEATURE_GENIE_SUPPORT_END]//