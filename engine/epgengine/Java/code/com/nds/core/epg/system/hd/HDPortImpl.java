//[FEATURE_HDSUPPORT_START]//
package com.nds.core.epg.system.hd;

import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.appbase.JNI;

import com.nds.epg.system.hd.HDDiagnostics;
import com.nds.epg.system.hd.HDException;
import com.nds.epg.system.hd.HDPort;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.hd.HDResInfo;
import com.nds.epg.system.hd.HDResInfoList;
import com.nds.epg.system.hd.HDConstant;
import com.nds.epg.system.VideoOutputGroup;
import com.nds.epg.system.DisplayModeType;

public class HDPortImpl implements HDPort {

	/**
	 * HDPort Mask Constants
	 */
	public static final int COMMIT_NONE_MASK = 0x0000;

	private static final int COMMIT_PREF_VIDEO_MODE_MASK  = 0x0001;

	private static final int COMMIT_ACTIVE_VIDEO_MODE_MASK = 0x0002;

	private static final int COMMIT_DISPLAY_FORMAT_MASK = 0x0004;

	private static final int COMMIT_ASPECT_RATIO_MASK = 0x0008;

	private static final int COMMIT_ENABLE_MASK = 0x0010;

	private static final int COMMIT_PORT_TYPE_MASK = 0x0020;

	private HDResInfoImpl[] prefVideoMode;

	private HDResInfoImpl activeVideoMode;

	private int aspectRatio;

	private int enable;

	private int portType;

	private int commitMask;

	protected HDPortImpl() {
		prefVideoMode = new HDResInfoImpl[HDConstant.MAX_DISPLAY_RESOLUTIONS];
		for (int i = 0; i < prefVideoMode.length; i++) {
			prefVideoMode[i] = new HDResInfoImpl();
		}

		activeVideoMode = new HDResInfoImpl();
		aspectRatio = VideoOutputGroup.ASPECT_RATIO_4_3;
		portType = -1;
		enable = JNI.FALSE;
		commitMask = COMMIT_NONE_MASK;
	}

	protected HDPortImpl(final byte portType) throws HDException {
		this();
		this.portType = portType;
		commitMask = COMMIT_PORT_TYPE_MASK;
		try {
			((PersistentStoreManagerImpl) PersistentStoreManagerImpl
					.getInstance()).loadHDPortSettings(this);
		} catch (PersistentStoreException e) {
			throw new HDException(HDException.GET_FAILED,
					"Unable to GET");
		}
	}

	public byte getPortType() {
		return (byte)portType;
	}

	public HDResInfoList getSupportedResolutions() throws HDException {
		return new HDResInfoListImpl((byte)portType);
	}

	public void setPreferredResolutions(final HDResInfoList resList)
			throws HDException {

		if (natSetPreferredResolution((byte)portType, ((HDResInfoListImpl) resList)
				.getElementData()) == JNI.ERROR) {
			throw new HDException(HDException.SET_FAILED,
					" Set Preffered Resolution Failed ");
		}
		this.prefVideoMode = (HDResInfoImpl[]) (new HDResInfoListImpl(resList))
				.getElementData();
		commitMask |= COMMIT_PREF_VIDEO_MODE_MASK;
	}

	public boolean isEnabled() throws HDException {
		return (enable == JNI.TRUE);
	}

	public void enableOutputPort(final boolean enable) throws HDException {
		if (natSetEnable((byte)portType, enable) == JNI.ERROR) {
			throw new HDException(HDException.SET_FAILED,
					"Enabling / Disabling Output Port Fails");
		}

		this.enable = enable ? JNI.TRUE : JNI.FALSE;
		commitMask |= COMMIT_ENABLE_MASK;
	}

	public HDResInfo getActiveResolution() throws HDException {
		return activeVideoMode;
	}

	public void setActiveResolution(final HDResInfo videoMode) throws HDException {
		activeVideoMode.setRefreshRate(videoMode.getRefreshRate());
		activeVideoMode.SetResolution(videoMode.getResolution());
		commitMask |= COMMIT_ACTIVE_VIDEO_MODE_MASK;

		if (natSetActiveResolution((byte)portType, videoMode.getResolution(),
				videoMode.getRefreshRate()) == JNI.ERROR) {
			throw new HDException(HDException.SET_FAILED,
					"Set Active Resolution Fails");
		}
	}

	public void commit() throws PersistentStoreException {
		((PersistentStoreManagerImpl) PersistentStoreManagerImpl.getInstance())
				.saveHDPortSettings(this);
	}

	public HDDiagnostics getDiagnostics(final byte portType) throws HDException {
		return new HDDiagnosticsImpl(portType);
	}

	protected boolean isDeviceConnected(final byte port) throws HDException{
		int connected = JNI.FALSE ;
		if ((connected = natIsDeviceConnected(port))  == JNI.ERROR) {
			throw new HDException(HDException.GET_FAILED,
					"Get Failed");
		}
		return ((connected == JNI.TRUE) ? true : false);
	}

	public void setTransientDisplayFormat(final int transientDisplayFormat)
			throws HDException {
		if ((transientDisplayFormat < DisplayModeType.HORIZ_EXPANSION)
				|| (transientDisplayFormat > DisplayModeType.FIT_TO_SCREEN)) {
			throw new HDException(HDException.HD_INVALID_PARAM,
					"Invalid Display Format");
		}
		if (natSetTransientAspectRatioDisplayFormat((byte) portType,this.aspectRatio,
				transientDisplayFormat) == JNI.ERROR) {
			throw new HDException(HDException.SET_FAILED,
					"Set Transient Display Format Fails");
		}
	}

	public int getTransientDisplayFormat() throws HDException {
		int transientDisplayFormat = JNI.ERROR;
		transientDisplayFormat = natGetTransientDisplayFormat((byte) portType);
		if (transientDisplayFormat == JNI.ERROR) {
			throw new HDException(HDException.GET_FAILED,
					"Unable to get Display Format");
		}
		return transientDisplayFormat;
	}

		
	public int getPbitDCRes() throws HDException {
			try {
				final int resolution = ((PersistentStoreManagerImpl) PersistentStoreManagerImpl
						.getInstance()).getPbitDCRes();
				return resolution;
			} catch (PersistentStoreException e) {
				throw new HDException(HDException.GET_FAILED, "Unable to GET");
		}
	}

	public void setPbitDCRes(final int resolution) throws HDException {
			try {
				((PersistentStoreManagerImpl) PersistentStoreManagerImpl
						.getInstance()).setPbitDCRes(resolution);
			} catch (PersistentStoreException e) {
				throw new HDException(HDException.SET_FAILED, "Unable to SET");
		}
	}

	public int getHDPortCommitMask() {
		return commitMask;
	}

	public void clearHDPortCommitMask() {
		commitMask = COMMIT_NONE_MASK;
	}

	public byte[] getEDID() throws HDException {
		byte[] edidInfo = natGetEDID((byte) portType);
		if (edidInfo == null || edidInfo.length == 0) {
			throw new HDException(HDException.GET_FAILED, "Unable to get EDID info");
		}
		return edidInfo;
	}

	private  static native int natIsDeviceConnected(byte port);

	private  static native int natSetPreferredResolution(byte port,
			Object[] prefRes);

	private  static native int natSetEnable(byte port,
			boolean enable);

	protected  static native int natGetActiveResolution(byte port,
			HDResInfoImpl videoMode);

	protected  static native int natSetActiveResolution(byte port,
			int Resolution, int refresh_rate);

	private static native int natSetTransientAspectRatioDisplayFormat(byte portType, int transientAspectRatio,
			int transientDisplayFormat);

	private static native int natGetTransientDisplayFormat(byte portType);

	private static native byte[] natGetEDID(byte port);
}
//[FEATURE_HDSUPPORT_END]//

