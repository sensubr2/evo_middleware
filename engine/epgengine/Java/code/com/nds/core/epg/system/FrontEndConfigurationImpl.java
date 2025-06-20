/* ***************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.core.epg.system
 *  File Name           :  FrontEndConfigurationImpl.java
 *  Author              :  
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************/
package com.nds.core.epg.system;

import com.nds.epg.system.FrontEndConfiguration;

/*
 * Impl class for interface <code>FrontEndConfiguration</code>.
 */
public class FrontEndConfigurationImpl implements FrontEndConfiguration {

	private transient final int frontEndType;
	private int maxSR;
	private transient int activeTuners;
	private transient final int passiveTuners;

	/*
	 * Default constructor.
	 */
	protected FrontEndConfigurationImpl() {
		frontEndType = 0;
		maxSR = 0;
		activeTuners = 0;
		passiveTuners = 0;
	}

	protected FrontEndConfigurationImpl(final int frontEnd) {
		frontEndType = frontEnd;
		maxSR = 0;
		activeTuners = 0;
		passiveTuners = 0;
	}

	public int getFrontEndType() {
		return this.frontEndType;
	}

	public int getMaxSR() {
		return this.maxSR;
	}

	public void setMaxSR(final int numOfSR) {
		if (numOfSR < 0) {
			throw new IllegalArgumentException();
		}
		maxSR = numOfSR;
	}

	public int getNumberOfActiveTuners() {
		return this.activeTuners;
	}

	public void setNumberOfActiveTuners(final int numOfTuners) {
		if (numOfTuners <= 0) {
			throw new IllegalArgumentException();
		}
		activeTuners = numOfTuners;
	}

	public int getNumberOfPassiveTuners() {
		return this.passiveTuners;
	}
}
