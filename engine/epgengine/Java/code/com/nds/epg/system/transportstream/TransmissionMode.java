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
 *  File Name           :  TransmissionMode.java
 *  Author              :  Guruprasad Jois
 *  Originated          :
 *  Description         :  Defines the different transmission modes supported
                           by terrestrial box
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
 * The TransmissionMode interface defines the different transmission modes supported
 * by terrestrial box.
 */
public interface TransmissionMode
{
	/**
	 * Transmission mode 2k
	 */
	public static final byte TRANSMISSION_MODE_2K = 0;
	/**
	 * Transmission mode 8k
	 */
	public static final byte TRANSMISSION_MODE_8K = 1;
	/**
	 * Transmission mode AUTO
	 */
	public static final byte TRANSMISSION_MODE_AUTO = 2;
}

