/* ******************************************************************************
 *                                                                              *
 *                  Copyright Synamedia, All rights reserved                    *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  Engine                                               *
 *  Task/Module Name    :  com.nds.core.epg.system                              *
 *  File Name           :  AppMenuConfigEventImpl.java                          *
 *  Author              :  Basavantak                                           *
 *                                                                              *
 *  Description         :  Implementation class to get app menu config data     *
 *                                                                              *
 *******************************************************************************/
package com.nds.core.epg.system;

import com.nds.epg.system.AppMenuConfigEvent;

public class AppMenuConfigEventImpl implements AppMenuConfigEvent {

	private boolean blocked = false;

	private int unBlockExpiryTime = 0;

	public AppMenuConfigEventImpl(final boolean blocked,final int expiryTime) {
		this.blocked = blocked;
		this.unBlockExpiryTime = expiryTime;
	}

	public boolean isBlocked(){
		return blocked;
	}
	public int getUnblockExpiryTime(){
		return unBlockExpiryTime;
	}
}
