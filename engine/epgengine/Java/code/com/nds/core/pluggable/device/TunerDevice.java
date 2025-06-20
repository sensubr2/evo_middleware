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
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.core.pluggable.device                  		*
 *  File Name           :  TunerDevice.java	     	        					*
 *  Author              :  Anoop Samar                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Tuner device Interface 								*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 ****************************************************************************** */

//[FEATURE_PLUGGABLE_DEVICE_START]//
package com.nds.core.pluggable.device;

/**
 * <p>
 * <code>TunerDevice</code> Interface gives the tuner device information.
 * </p>
 */
public interface TunerDevice extends Device {

	/**
	 * Constant to indicate that tuner device mode is none.
	 */
	public static final byte TUNER_MODE_NONE = 0x0000;

	/**
	 * Constant to indicate that tuner device mode is satellite DVB-S.
	 */
	public static final byte TUNER_MODE_SAT_DVB_S = 0x0001;

	/**
	 * Constant to indicate that tuner device mode is satellite DVB-S2.
	 */
	public static final byte TUNER_MODE_SAT_DVB_S2 = 0x0002;

	/**
	 * Constant to indicate that tuner device mode is terrestrial DVB-T.
	 */
	public static final byte TUNER_MODE_TERR_DVB_T = 0x0004;

	/**
	 * Constant to indicate that tuner device mode is terrestrial DVB-T2.
	 */
	public static final byte TUNER_MODE_TERR_DVB_T2 = 0x0008;

	/**
	 * Constant to indicate that tuner device mode is terrestrial DVB-ATSC
	 */
	public static final byte TUNER_MODE_TERR_DVB_ATSC = 0x0010;

	/**
	 * Method returns the front end type of tuner device. Front end type values
	 * can any from {@link FrontEndType#SATELLITE} or {@link FrontEndType#CABLE}
	 * or {@link FrontEndType#IP} or {@link FrontEndType#TERRESTRIAL}
	 *
	 * @return tuner type.
	 * @see com.nds.epg.system.transportstream.FrontEndType
	 */
	public int getTunerType();

	/**
	 * Method returns the mode of the device.Tuner mode values can any from
	 * {@link TunerDevice#TUNER_MODE_NONE} or
	 * {@link TunerDevice#TUNER_MODE_SAT_DVB_S} or
	 * {@link TunerDevice#TUNER_MODE_SAT_DVB_S2} or
	 * {@link TunerDevice#TUNER_MODE_TERR_DVB_T} or
	 * {@link TunerDevice#TUNER_MODE_TERR_DVB_T2} or
	 * {@link TunerDevice#TUNER_MODE_TERR_DVB_ATSC}
	 *
	 * @return tuner mode.
	 */
	public int getMode();

	/**
	 * Method tells that whether the tuner device is white listed passed (i.e.
	 * whether it can be used as a tuner or not) or not. Possible return values
	 * for the method are 0(device is not white listed passed device) and
	 * 1(device is white listed passed device).
	 *
	 * @return boolean - tuner device is validated or not.
	 */
	public boolean isWhiteListed();
}
//[FEATURE_PLUGGABLE_DEVICE_END]//
