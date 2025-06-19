/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VM Engine
 *  Task/Module Name    :  com.nds.core.ip.IPConnectionType
 *  File Name           :  IPConnectionType.java
 *  Author              :  ashishg
 *  Originated          :  ashishg
 *
 *
 ******************************************************************************/

package com.nds.core.ip;

/**
 * IPConnectionType is an interface having different Connection Types. <br>
 * 
 * @see com.nds.core.ip.IPDiagnostics#getMulticastInfo
 */
public interface IPConnectionType {

	/**
	 * Connection LIVE.
	 */
	public static final int LIVE = 0;

	/**
	 * Connection RECORDING.
	 */
	public static final int RECORDING = 1;

}
