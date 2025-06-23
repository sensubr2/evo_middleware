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
 *  Task/Module Name    :  com.nds.core.ip.IPStreamType
 *  File Name           :  IPStreamType.java
 *  Author              :  ashishg
 *  Originated          :  ashishg
 *
 *
 ******************************************************************************/

package com.nds.core.ip;

/**
 * IPStreamType is an interface having different IP Stream Type. <br>
 * 
 * @see com.nds.core.ip.IPDiagnostics#getMulticastInfo
 */
public interface IPStreamType {

	/**
	 * IP stream of type AV.
	 */
	public static final int AV = 1;

	/**
	 * IP Stream of type OCT_DATA.
	 */
	public static final int OCT_DATA = 2;

	/**
	 * IP Stream of type SI_DATA.
	 */
	public static final int SI_DATA = 3;

	/**
	 * IP Stream of type CA_DATA.
	 */
	public static final int CA_DATA = 4;

	/**
	 * IP Stream of type OIG Data.
	 */
	public static final int OIG_DATA = 5;

	/**
	 * IP Stream of type ECM.
	 */
	public static final int ECM = 6;

	/**
	 * IP Stream of type ALL.
	 */
	public static final int ALL = 0xFF;

}
