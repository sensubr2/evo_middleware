package com.nds.core.epg.system;

import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.UnableToSetParameterException;
import com.nds.epg.system.Port;
import com.nds.epg.system.VideoOutputGroup;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.DisplayFormatType;

public class VideoOutputGroupImpl implements VideoOutputGroup {

	private int groupId;
	private int groupType;
	private int portsConnected;
	private int aspectRatio;
	private int displayFormat;
	private int transientAspectRatio;
	private int transientDisplayFormat;
	private int transientSettingType;

	private static final byte DVI_PORT_MASK = 0x01;
	private static final byte HDMI_PORT_MASK = 0x02;
	private static final byte RGBHV_PORT_MASK = 0x04;
	private static final byte YprPb_PORT_MASK = 0x08;
	private static final byte SD_PORT_MASK = 0x10;

	public VideoOutputGroupImpl() {
		groupId = JNI.ERROR;
		groupType = JNI.ERROR;
		aspectRatio = JNI.ERROR;
		displayFormat = JNI.ERROR;
		portsConnected = 0;
		transientAspectRatio = JNI.ERROR;
		transientDisplayFormat = JNI.ERROR;
		transientSettingType = JNI.ERROR;
	}

	public int getGroupType() {
		return groupType;
	}

	public Port[] getPortsConnected() {

		int noOfPorts = 0, index = 0;
		Port[] ports;
		byte portType = 0;

		for (byte portMask = DVI_PORT_MASK; portMask <= SD_PORT_MASK; portMask <<= 1) {
			if ((portsConnected & portMask) != 0) {
				noOfPorts++;
			}
		}

		ports = new Port[noOfPorts];

		for (byte portMask = DVI_PORT_MASK; portMask <= SD_PORT_MASK; portMask <<= 1) {
			if ((portsConnected & portMask) != 0) {
				switch (portMask) {
				case DVI_PORT_MASK:
					portType = Port.PORT_DVI;
					break;
				case HDMI_PORT_MASK:
					portType = Port.PORT_HDMI;
					break;
				case RGBHV_PORT_MASK:
					portType = Port.PORT_RGBHV;
					break;
				case YprPb_PORT_MASK:
					portType = Port.PORT_YpbPr;
					break;
				case SD_PORT_MASK:
					portType = Port.PORT_SD;
					break;
				default:
					break;
				}
				ports[index] = new PortImpl(portType);
				index++;
			}
		}

		return ports;
	}

	public void setPreferredAspectRatioDisplayFormat(final int aspectRatio,
			final int displayFormat) throws IllegalArgumentException {

		if (aspectRatio < ASPECT_RATIO_4_3
				|| aspectRatio > ASPECT_RATIO_ALL_RATIOS) {
			throw new IllegalArgumentException(
					"Invalid Aspect Ratio Value Passed");
		}

		if (displayFormat < DisplayFormatType.DISPLAY_FORMAT_PASS_THROUGH
				|| displayFormat > DisplayFormatType.DISPLAY_FORMAT_CENTER_CUT_14_9_AND_BLACK_BARS) {
			throw new IllegalArgumentException(
					"Invalid Display Format Value Passed");
		}
		this.aspectRatio = aspectRatio;
		this.displayFormat = displayFormat;

	}

	public void applyPreferredAspectRatioDisplayFormat()
			throws UnableToSetParameterException {
		if (natSetPreferredAspectRatioDisplayFormat(this.groupId,
				this.aspectRatio, this.displayFormat) == JNI.ERROR) {
			throw new UnableToSetParameterException();
		}

	}

	public void commitSettings() throws PersistentStoreException {
		if (natStoreVideoOutputGroupSettings(this) == JNI.ERROR) {
			throw new PersistentStoreException();
		}

	}

	public int getPreferredAspectRatio() {
		return this.aspectRatio;
	}

	public int getPreferredDisplayFormat() {
		return this.displayFormat;
	}

	public void setTransientAspectRatioDisplayFormat(final int aspectRatio,
			final int displayFormat, final int type)
			throws IllegalArgumentException {
		if (aspectRatio < ASPECT_RATIO_4_3
				|| aspectRatio > ASPECT_RATIO_ALL_RATIOS) {
			throw new IllegalArgumentException(
					"Invalid Aspect Ratio Value Passed");
		}

		if (displayFormat < DisplayFormatType.DISPLAY_FORMAT_PASS_THROUGH
				|| displayFormat > DisplayFormatType.DISPLAY_FORMAT_CENTER_CUT_14_9_AND_BLACK_BARS) {
			throw new IllegalArgumentException(
					"Invalid Display Format Value Passed");
		}

		if (type != TRANSIENT_SETTING_TYPE_CURRENT_SERVICE) {
			throw new IllegalArgumentException(
					"Invalid Setting Type Value Passed");
		}

		this.transientAspectRatio = aspectRatio;
		this.transientDisplayFormat = displayFormat;
		this.transientSettingType = type;

	}

	public void applyTransientAspectRatioDisplayFormat()
			throws UnableToSetParameterException {
		if (natSetTransientAspectRatioDisplayFormat(this.groupId,
				this.transientAspectRatio, this.transientDisplayFormat,
				this.transientSettingType) == JNI.ERROR) {
			throw new UnableToSetParameterException();
		}

	}

	public int getCurrentAspectRatio() throws Exception {
		int currentAspectRatio = JNI.ERROR;
		currentAspectRatio = natGetCurrentAspectRatio(this.groupId);
		if (currentAspectRatio == JNI.ERROR) {
			throw new Exception();
		}
		return currentAspectRatio;
	}

	public int getCurrentDisplayFormat() throws Exception {
		int currentDisplayFormat = JNI.ERROR;
		currentDisplayFormat = natGetCurrentDisplayFormat(this.groupId);
		if (currentDisplayFormat == JNI.ERROR) {
			throw new Exception();
		}
		return currentDisplayFormat;
	}

	private native int natSetPreferredAspectRatioDisplayFormat(int groupId,
			int aspectRatio, int displayFormat);

	private native int natSetTransientAspectRatioDisplayFormat(int groupId,
			int aspectRatio, int displayFormat, int setting_type);

	private native int natGetCurrentAspectRatio(int groupId);

	private native int natGetCurrentDisplayFormat(int groupId);

	private native int natStoreVideoOutputGroupSettings(
			VideoOutputGroupImpl videoOutputGroup);

}
