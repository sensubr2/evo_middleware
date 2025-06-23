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
 *  File Name           :  PlpId.java
 *  Author              :  Guruprasad Jois
 *  Originated          :
 *  Description         :  Defines Auto PLP ID used for Terrestrial 2 boxes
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
 * The PlpId interface defines the Auto Physical Layer Pipe ID used
 * for terrestrial 2 boxes. MPEG2 TS's are transmitted via a group of PLPs
 */
public interface PlpId
{
	/**
	 * PLP ID is AUTO
	 */
	public static final int PLP_ID_AUTO = 0x8000;
}

