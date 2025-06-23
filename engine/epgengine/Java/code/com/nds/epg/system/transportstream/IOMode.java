/* **************************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ****************************************************************************************
 *
 *  Project Name        :  Engine
 *  Task/Module Name    :  com.nds.epg.system.TransportStream
 *  File Name           :  IOMode.java
 *  Author              :  Guruprasad Jois
 *  Originated          :
 *  Description         :  Defines different I/O modes supported by terrestrial 2 boxes
 *
 *
 ****************************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ****************************************************************************************/

package com.nds.epg.system.transportstream;

/**
 * The IOMode interface defines the different I/O modes supported
 * by terrestrial 2 boxes.
 * Currently there are two types of input modes SISO and MISO
 * SISO - Single Input Single Output
 * MISO - Mulitple Input Single Output
 */
public interface IOMode
{
	/**
	 * IO Mode is SISO
	 */
	public static final byte IO_MODE_SISO = 0;
	/**
	 * IO Mode is MISO
	 */
	public static final byte IO_MODE_MISO = 1;
	/**
	 * IO Mode is Auto
	 */
	public static final byte IO_MODE_AUTO = 2;
}

