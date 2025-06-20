/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Engine
 *  Task/Module Name    :  com.nds.epg.system.TransportStream
 *  File Name           :  ExtendedTransmissionMode.java
 *  Author              :  Guruprasad Jois
 *  Originated          :
 *  Description         :  Defines the different transmission modes supported
                           by terrestrial boxes
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.system.transportstream;

/**
 * The ExtendedTransmissionMode interface defines the different transmission modes
 * currently supported by second generation terrestrial boxes[DVB-T2] and ISDBT boxes.
 */
public interface ExtendedTransmissionMode extends TransmissionMode
{
	/**
	 * Transmission mode 4k
	 */
	public static final byte TRANSMISSION_MODE_4K = 3;
	/**
	 * Transmission mode 1k
	 */
	public static final byte TRANSMISSION_MODE_1K= 4;
	/**
	 * Transmission mode 16k
	 */
	public static final byte TRANSMISSION_MODE_16K = 5;
	/**
	 * Transmission mode 32k
	 */
	public static final byte TRANSMISSION_MODE_32K = 6;
}

