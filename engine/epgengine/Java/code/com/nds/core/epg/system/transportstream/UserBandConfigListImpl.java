/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VMENgine
 *  Task/Module Name    :  com.nds.core.epg.system.TransportStream
 *  File Name           :  UserBandConfigListImpl.java
 *  Author              :  Pramod
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.system.transportstream;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.system.transportstream.UserBandConfigList;

public class UserBandConfigListImpl extends ListIteratorImpl implements
		UserBandConfigList {

	private int satcrIdx = 0;
		
	public UserBandConfigListImpl(final int satcrDevice, final int satcrIdx)
			throws PersistentStoreException {

		this.satcrIdx = satcrIdx;

		int ret = natCreateUserbandConfigListCache(satcrDevice, satcrIdx);

        if (ret == JNI.ERROR) {
            throw new IllegalArgumentException();
        }

		if (ret > 0) {
			for (int i = 0; i < ret; i++) {
				try {
					this.add(new UserBandConfigImpl());
				} catch (Exception e1) {
					ret = JNI.ERROR;
					break;
				}
			}

			((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
					.getUserbandConfigList(super.elementData, 0, ret,
							satcrDevice, satcrIdx);
			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e2) {
				ret = JNI.ERROR;
			}
		}

		if (ret <= JNI.ERROR) {
			throw new PersistentStoreException(0, "invalid list");
		}

	}

	/**
	 * Saves the UserBandListObject into the PersistentStore (NVRAM) once it
	 * gets the UserBandList from user
	 */
	public void commit() throws PersistentStoreException {
		// set the native data.
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setUserbandConfigList(super.elementData, 0, super.size(),
						this.satcrIdx);
	}

	// implementation of native Event list methods.
	private static native int natCreateUserbandConfigListCache(int satcrDevice,
			int satcrIndex);

}
