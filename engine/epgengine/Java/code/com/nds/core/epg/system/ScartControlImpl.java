/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  ScartControlImpl.java                   				*
 *  Author              :  Raghu G                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Allows user to enquire/modify info related to the 	*
 *  						SCART connector.                                 	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system;

import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.ControlException;
import com.nds.epg.system.ScartControl;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * <code> ScartControlImpl </code>Implements the interface to control the SCART
 * connector.
 * <p>
 * This interface provides APIs to change or retreive the screen format and the
 * video output formats of the SCART connector.
 * </p>
 * 
 */
public class ScartControlImpl implements ScartControl {

	/**
	 * Mask Constants
	 */
	private static final int COMMIT_NONE_MASK = 0x0000;

	private static final int COMMIT_SCREEN_FORMAT_MASK = 0x0001;

	private static final int COMMIT_VIDEO_FORMAT_MASK = 0x0002;

	private int vcrScreenFormat;

	private int tvScreenFormat;

	private int vcrVideoFormat;

	private int tvVideoFormat;

	private int commitMask;

	private int commitMode;

	/**
	 * Constructs a scart control object
	 */
	public ScartControlImpl() {
		this.commitMode = COMMIT_MODE_IMMEDIATE;
		this.commitMask = COMMIT_NONE_MASK;
	}

	/**
	 * Constructs a scart control object
	 */
	public ScartControlImpl(final int mode) {
		this.commitMode = mode;
		this.commitMask = COMMIT_NONE_MASK;
	}

	/**
	 * Gets the current screen format for the SCART connector of the given
	 * device.
	 * 
	 * @param deviceType
	 * @return the screen format, either SCREEN_FORMAT_DISABLED,
	 *         SCREEN_FORMAT_4_3 or SCREEN_FORMAT_16_9
	 * @throws InvalidParameterException
	 */
	public int getScreenFormat(final int deviceType)
			throws InvalidParameterException, ControlException {

		int ret = JNI.ERROR;

		if ((deviceType < DEVICE_TYPE_VCR) || (deviceType > DEVICE_TYPE_TV)) {
			throw new InvalidParameterException(0, "Invalid device type");
		}

		if (commitMode == COMMIT_MODE_IMMEDIATE) {
			ret = natGetScartScreenFormat(deviceType);

			if (ret == JNI.ERROR) {
				throw new ControlException(
						ControlException.GET_OPERATION_FAILED);
			}
		} else {
			if (deviceType == DEVICE_TYPE_VCR) {
				ret = vcrScreenFormat;
			} else if (deviceType == DEVICE_TYPE_TV) {
				ret = tvScreenFormat;
			}
		}
		return ret;
	}

	/**
	 * Sets the screen format of the SCART connector for the given device type.
	 * 
	 * @param deviceType
	 *            DEVICE_TYPE_TV or DEVICE_TYPE_VCR
	 * @param screenFormat
	 *            SCREEN_FORMAT_DISABLED, or SCREEN_FORMAT_4_3 or
	 *            SCREEN_FORMAT_16_9
	 * @throws InvalidParameterException
	 *             If the screenFormat or Device type is invalid
	 */
	public void setScreenFormat(final int deviceType, final int screenFormat)
			throws InvalidParameterException, ControlException {

		int ret = JNI.ERROR;

		if ((deviceType < DEVICE_TYPE_VCR) || (deviceType > DEVICE_TYPE_TV)) {
			throw new InvalidParameterException(0, "Invalid device type");
		}

		if ((screenFormat < SCREEN_FORMAT_DISABLED)
				|| (screenFormat > SCREEN_FORMAT_16_9)) {
			throw new InvalidParameterException(0, "Invalid Screen Format");
		}

		if (commitMode == COMMIT_MODE_IMMEDIATE) {
			ret = natSetScartScreenFormat(deviceType, screenFormat);

			if (ret == JNI.ERROR) {
				throw new ControlException(
						ControlException.SET_OPERATION_FAILED);
			}
		} else {
			commitMask |= COMMIT_SCREEN_FORMAT_MASK;
			if (deviceType == DEVICE_TYPE_VCR) {
				vcrScreenFormat = screenFormat;
			} else if (deviceType == DEVICE_TYPE_TV) {
				tvScreenFormat = screenFormat;
			}
		}
	}

	/**
	 * Gets the video output format of the scart connector for the given device
	 * type
	 * 
	 * @param deviceType
	 *            DEVICE_TYPE_TV or DEVICE_TYPE_VCR
	 * @return video format
	 */

	public int getVideoFormat(final int deviceType)
			throws InvalidParameterException, ControlException {

		int ret = JNI.ERROR;
		if ((deviceType < DEVICE_TYPE_VCR) || (deviceType > DEVICE_TYPE_TV)) {
			throw new InvalidParameterException(0, "Invalid device type");
		}

		if (commitMode == COMMIT_MODE_IMMEDIATE) {
			ret = natGetScartVideoFormat(deviceType);

			if (ret == JNI.ERROR) {
				throw new ControlException(
						ControlException.GET_OPERATION_FAILED);
			}
		} else {
			if (deviceType == DEVICE_TYPE_VCR) {
				ret = vcrVideoFormat;
			} else if (deviceType == DEVICE_TYPE_TV) {
				ret = tvVideoFormat;
			}
		}
		return ret;
	}

	/**
	 * Sets the video output format of the scart connector to the given video
	 * output format
	 * 
	 * @param videoFormat
	 * @throws InvalidParameterException
	 */
	public void setVideoFormat(final int deviceType, final int videoFormat)
			throws InvalidParameterException, ControlException {

		int ret = JNI.ERROR;

		if ((deviceType < DEVICE_TYPE_VCR) || (deviceType > DEVICE_TYPE_TV)) {
			throw new InvalidParameterException(0, "Invalid device type");
		}

		if ((videoFormat < VIDEO_FORMAT_COMPOSITE_AND_RGB)
				|| (videoFormat > VIDEO_FORMAT_Y_C)) {
			throw new InvalidParameterException(0, "Invalid Video Format");
		}

		if (commitMode == COMMIT_MODE_IMMEDIATE) {
			ret = natSetScartVideoFormat(deviceType, videoFormat);

			if (ret == JNI.ERROR
					|| ret == ControlErrorCode.SET_OPERATION_FAILED_ERROR_CODE) {
				throw new ControlException(
						ControlException.SET_OPERATION_FAILED);
			} else if (ret == ControlErrorCode.OPERATION_UNSUPPORTED_ERROR_CODE) {
				throw new ControlException(
						ControlException.OPERATION_UNSUPPORTED);
			} else if (ret == ControlErrorCode.INVALID_PARAMETER_ERROR_CODE) {
				throw new ControlException(ControlException.INVALID_PARAMETER);
			}
		} else {
			commitMask |= COMMIT_VIDEO_FORMAT_MASK;
			if (deviceType == DEVICE_TYPE_VCR) {
				vcrVideoFormat = videoFormat;
			} else if (deviceType == DEVICE_TYPE_TV) {
				tvVideoFormat = videoFormat;
			}
		}
	}

	public void commit() throws PersistentStoreException {
		if (commitMode == COMMIT_MODE_IMMEDIATE) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED,
					"Unable to set ScartControl object");
		}
		((PersistentStoreManagerImpl) PersistentStoreManagerImpl.getInstance())
				.setScartControl(this);
	}

	/* Native */

	private static native int natSetScartScreenFormat(int deviceType,
			int screenFormat);

	private static native int natGetScartScreenFormat(int deviceType);

	private static native int natSetScartVideoFormat(int deviceType,
			int videoFormat);

	private static native int natGetScartVideoFormat(int deviceType);

}
