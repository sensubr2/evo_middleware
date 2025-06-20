/********************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.system.TransportStream              *
 *  File Name           :  LNBConnectionConfigImpl.java  	   		   			*
 *  Author              :  Roshini Hegde                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class providing Connection Configuration of LNB      *
 *                         with STB .                                           *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.epg.system.transportstream;

import com.nds.epg.system.transportstream.LNBConnectionConfig;

/**
 * Class providing the LNB Connection Configuration.
 */
public class LNBConnectionConfigImpl implements LNBConnectionConfig {

	private int switchType = LNBConnectionConfig.NONE;
	private boolean areTunersLooped = true;

	public void setSwitchType(final int switchType)
		throws IllegalArgumentException {
		if ((switchType < LNBConnectionConfig.NONE)
				|| (switchType > LNBConnectionConfig.MULTISWITCH)) {
			throw new IllegalArgumentException();
		}
		this.switchType = switchType;
	}

	public int getSwitchType() {
		return switchType;
	}

	public void setTunerLoopThroughStatus(final boolean enabled) {
		this.areTunersLooped = enabled;
	}

	public boolean isTunerLoopThroughEnabled() {
		return areTunersLooped;
	}
}
