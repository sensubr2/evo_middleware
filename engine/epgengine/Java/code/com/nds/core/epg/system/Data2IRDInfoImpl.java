package com.nds.core.epg.system;

import java.util.Hashtable;

import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.system.Data2IRDException;
import com.nds.epg.system.Data2IRDInfo;

public class Data2IRDInfoImpl implements Data2IRDInfo {
	private ServiceLocator servLocator = null;

	private byte actionType;

	private Hashtable epgData = null;

	public Data2IRDInfoImpl() {
		actionType = -1;
		servLocator = new DVBServiceLocatorImpl();
	}

	public Data2IRDInfoImpl(final byte actionType) {
		this.actionType = actionType;
		servLocator = new DVBServiceLocatorImpl();
	}

	public ServiceLocator getServiceLocator() throws Data2IRDException {
		if (actionType != Data2IRDInfo.DATA2IRD_NCP_FORCE_TUNE) {
			throw new Data2IRDException(Data2IRDException.INVALID_ACTION_TYPE);
		}
		return servLocator;
	}

	public byte getActionType() {
		return actionType;
	}

	/* Fill the hash table over here */
	public Hashtable getEPGData() throws Data2IRDException {

		int retVal = JNI.OK;

		if (actionType != Data2IRDInfo.DATA2IRD_EPG_DATA_UPDATE) {
			throw new Data2IRDException(Data2IRDException.INVALID_ACTION_TYPE);
		}

		if (epgData == null) {
			// Create the event Cache list.
			final int size = natGetEPGDataListSize();

			// If list size is greater than 0, then only add the info objects.
			if (size > 0) {
				Integer[] epgCompActionType = new Integer[size];
				byte[][] epgPayload = new byte[size][];

				for (int i = 0; i < size; i++) {
					epgCompActionType[i] = new Integer(0);
				}

				retVal = natGetEPGDataPayload(epgCompActionType, epgPayload,
						size);
				if (retVal == JNI.OK) {
					epgData = new Hashtable(size);
					for (int i = 0; i < size; i++) {
						//In hashtable cannot insert the NULL element. Hence creating dummy byte array object
						if (epgPayload[i] == null) {
							epgPayload[i] = new byte[]{(byte) 0xff};
						}
						epgData.put(epgCompActionType[i], epgPayload[i]);
					}
				} else {
					throw new Data2IRDException(Data2IRDException.DATA_NOT_AVAILABLE);
				}
			} else {
				throw new Data2IRDException(Data2IRDException.DATA_NOT_AVAILABLE);
			}
		}
		return epgData;
	}

	private static native int natGetEPGDataListSize();

	private static native int natGetEPGDataPayload(
			Integer[] data2IrdEpgCompActionType, byte[][] data2IrdEpgPayload,
			int size);
}
