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
 *  Project Name        :  NDS Core EPG Engine - Interface
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  Port.Java
 *  Author              :  Sachin Rakshe
 *  Originated          :
 *
 ******************************************************************************/
 
package com.nds.epg.system;

/**
 * This interface provides the basic functionality of port.
 */
public interface Port {

	/**
	 * Indicates the port type DVI
	 */
	public static final byte PORT_DVI = 0;

	/**
	 * Indicates the port type HDMI
	 */
	public static final byte PORT_HDMI = 1;

	/**
	 * Indicates the port type RGBHV
	 */
	public static final byte PORT_RGBHV = 2;

	/**
	 * Indicates the port type YpbPr
	 */
	public static final byte PORT_YpbPr = 3;

	/**
	 * Indicates the port type SD
	 */
	public static final byte PORT_SD = 4;		
	
	/**
	 * Returns the port type 
	 * 
	 * @return The port type represented by a byte
	 */
	public byte getPortType();

}
