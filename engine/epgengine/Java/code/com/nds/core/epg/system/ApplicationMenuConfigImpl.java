/* ******************************************************************************
 *                                                                              *
 *                  Copyright Synamedia, All rights reserved                    *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  Engine                                               *
 *  Task/Module Name    :  com.nds.core.epg.system                              *
 *  File Name           :  ApplicationMenuConfigImpl.java                       *
 *  Author              :  Basavantak                                           *
 *                                                                              *
 *  Description         :  Implementation class to get app menu config data     *
 *                                                                              *
 *******************************************************************************/
package com.nds.core.epg.system;

import com.nds.epg.system.ApplicationMenuConfig;
import com.nds.epg.system.BlockMenuItemList;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.appbase.JNI;

public class ApplicationMenuConfigImpl implements ApplicationMenuConfig{

	private BlockMenuItemList blockMenuItemList = null;
	private Boolean blockState = new Boolean(false);

	public ApplicationMenuConfigImpl() throws PersistentStoreException {
        natGetAppMenuBlockState(this.blockState);
        blockMenuItemList = new BlockMenuItemListImpl();
	}

	public boolean isBlocked(){
		return blockState.booleanValue();
	}

	public BlockMenuItemList getBlockMenuItemList(){
		return blockMenuItemList;
	}

	public void enableBlock(final boolean state) throws PersistentStoreException {
	    final byte blockState = (byte)((state == true)? 1 : 0);
        if (JNI.OK != natSetAppMenuBlockState(blockState)){
            throw new PersistentStoreException(PersistentStoreException.NVRAM_SET_FAILED);
        }
	}

	private static native void natGetAppMenuBlockState(Boolean blockState);
	private static native int natSetAppMenuBlockState(byte blockState);
}
