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
 *  Task/Module Name    :  com.nds.core.epg.system.TransportStream				*
 *  File Name           :  LNBConfigImpl.java  	   		             			*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various TransportStream module*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   ramarajb  $$Date:   24 Nov 2006 02:12:26  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.transportstream.LNBConfig;
import com.nds.epg.system.transportstream.LNBMode;
import com.nds.epg.system.transportstream.LNBType;

/**
 * 
 * 
 */
public class LNBConfigImpl implements LNBConfig {

	/**
	 * LNB low freq
	 */
	private int[] lnbOscillatorFrequency;

	/**
	 * LNB high freq
	 */

	/**
	 * LNB switch point
	 */
	private int switchPoint;

	/**
	 * LNB polarisation mode
	 */
	private int polarisationMode;
	private int lnbType;

	/**
	 * LNB invert modulation
	 */
	private boolean invertModulation;

	/**
	 * Constructs the LNB configuration object
	 * 
	 * @param index
	 *            index in the LNB config settings list
	 */
	public LNBConfigImpl() {
		switchPoint = JNI.ERROR;
		polarisationMode = JNI.ERROR;
		lnbType = LNBType.UNKNOWN;
		lnbOscillatorFrequency = new int [3];
	}

	/**
	 * Parameterized constructor. The application LNBConfig can only create a
	 * new LNBConfig object, but can not add it in the list as the number of
	 * entries in the list is a constant.
	 * 
	 * @throws InvalidParameterException
	 */
	public LNBConfigImpl(final int lowOscFreq, final int upOscFreq, final int switchPoint,
			final int polarisationMode, final boolean invertModulation)
			throws InvalidParameterException {
		if ((lowOscFreq < 0) || (upOscFreq < 0) || (switchPoint < 0)) {
			throw new InvalidParameterException(0, "Invalid Parameter");
		}
		if ((polarisationMode < LNBConfig.POLARISATION_VOLTAGE_MODE)
				|| (polarisationMode > LNBConfig.NO_POLARISATION_CONTROL)) {
			throw new InvalidParameterException(0, "Invalid Polrisation Mode");
		}
		lnbOscillatorFrequency = new int [3];
		this.polarisationMode = polarisationMode;
		this.switchPoint = switchPoint;
		this.invertModulation = invertModulation;
		this.lnbType = LNBType.UNKNOWN;
		lnbOscillatorFrequency[0] = lowOscFreq;
		lnbOscillatorFrequency[1] = upOscFreq;	
		lnbOscillatorFrequency[2] = 0;	
		}
	public LNBConfigImpl(final int switchPoint,
			final int polarisationMode, final boolean invertModulation,final int lnbType,int [] lnbOscFreq )
			throws InvalidParameterException {
			int index ;				 
			index = lnbOscFreq.length; 	
			if((index <= 0)&& (lnbOscFreq == null)){ 
					throw new IllegalArgumentException();
					}
			else {
						for (int i = 0; i < index ; i++ ){							
							 if(lnbOscFreq[i] <= 0 ){
							 	throw new IllegalArgumentException();
								}
							}
		}
		if ((polarisationMode < LNBConfig.POLARISATION_VOLTAGE_MODE)
				|| (polarisationMode > LNBConfig.NO_POLARISATION_CONTROL)) {
			throw new InvalidParameterException(0, "Invalid Polrisation Mode");
		}
		this.polarisationMode = polarisationMode;
		this.switchPoint = switchPoint;
		this.invertModulation = invertModulation;
		this.lnbType = lnbType;
		this.lnbOscillatorFrequency = new int[3];
		this.lnbOscillatorFrequency[0] = 0;
		this.lnbOscillatorFrequency[1] = 0;	
		this.lnbOscillatorFrequency[2] = 0;	
		System.arraycopy(lnbOscFreq, 0, this.lnbOscillatorFrequency, 0,
				lnbOscFreq.length);
	}

	/**
	 * @see com.nds.epg.system.transportstream.LNBConfig
	 */
	public int getLowerOscillatorFrequency() {

		return lnbOscillatorFrequency[0];
	}

	/**
	 * @see com.nds.epg.system.transportstream.LNBConfig
	 */
	public void setLowerOscillatorFrequency(final int lowBand)
			throws InvalidParameterException {
		if (lowBand < 0) {
			throw new InvalidParameterException(0,
					"Invalid lowerOscillatorFrequency");
		}
		lnbOscillatorFrequency[0] = lowBand;
	}

	/**
	* @see com.nds.epg.system.transportstream.LNBConfig
	*/
	 public int getLnbType(){
			return lnbType;
		 	}
	/**					 
	* @see com.nds.epg.system.transportstream.LNBConfig
	*/
	public void setLnbType(final int lnbType)
		    throws IllegalArgumentException {
		   if((lnbType < 0) || (lnbType > 8)){
		   	throw new IllegalArgumentException();
		   	   	}
			this.lnbType= lnbType;
		}
	/**					 
	* @see com.nds.epg.system.transportstream.LNBConfig
	*/
	public int[] getOscillatorFrequency(){
	int length;
	switch(lnbType)
		{
			case LNBType.NORTH:
				length = 3;
				break;
			case LNBType.VH:
			case LNBType.UNKNOWN:
			case LNBType.UNIVERSAL:
			case LNBType.SOUTH:
			case LNBType.D_NORTH:
			case LNBType.D_SOUTH:
			default:
				length = 2;
				break;	
		 }
	 int [] oscillatorFrequency = new int[length];
		System.arraycopy(lnbOscillatorFrequency, 0, oscillatorFrequency, 0,
				length);
		return oscillatorFrequency;
		}
	/**					 
	* @see com.nds.epg.system.transportstream.LNBConfig
	*/
	public void setOscillatorFrequency(int [] lnbOscFreq)
						 throws IllegalArgumentException{
				int index ;				 
				index = lnbOscFreq.length; 		 
				if((index <= 0)&& (lnbOscFreq == null)){ 
					throw new IllegalArgumentException();
					}
				else {
						for (int i = 0; i < index ; i++ ){							
							 if(lnbOscFreq[i] <= 0 ){
							 	throw new IllegalArgumentException();
								}
							}
					  }
			System.arraycopy(lnbOscFreq, 0, this.lnbOscillatorFrequency, 0,
				lnbOscFreq.length);
		}
	/**
	 * @see com.nds.epg.system.transportstream.LNBConfig
	 */
	public int getUpperOscillatorFrequency() {

		return lnbOscillatorFrequency[1];
	}

	/**
	 * @see com.nds.epg.system.transportstream.LNBConfig
	 */
	public void setUpperOscillatorFrequency(final int highBand)
			throws InvalidParameterException {
		if (highBand < 0) {
			throw new InvalidParameterException(0,
					"Invalid upperOscillatorFrequency ");
		}
			lnbOscillatorFrequency[1] = highBand;
	}

	/**
	 * @see com.nds.epg.system.transportstream.LNBConfig
	 */
	public int getSwitchPoint() {

		return switchPoint;
	}

	/**
	 * @see com.nds.epg.system.transportstream.LNBConfig
	 */
	public void setSwitchPoint(final int switchPoint)
			throws InvalidParameterException {
		if (switchPoint < 0) {
			throw new InvalidParameterException(0, "Invalid switchPoint");
		}
		this.switchPoint = switchPoint;
	}

	/**
	 * @see com.nds.epg.system.transportstream.LNBConfig
	 */
	public boolean isInvertModulation() {

		return invertModulation;
	}

	/**
	 * @see com.nds.epg.system.transportstream.LNBConfig
	 */
	public void setModulationSense(final boolean bInvert) {

		this.invertModulation = bInvert;
	}

	/**
	 * @see com.nds.epg.system.transportstream.LNBConfig
	 */
	public int getPolarisationMode() {

		return polarisationMode;
	}

	/**
	 * @see com.nds.epg.system.transportstream.LNBConfig
	 */
	public void setPolarisationMode(final int polarisation)
			throws InvalidParameterException {

		if (polarisation < LNBConfig.POLARISATION_VOLTAGE_MODE
				|| polarisation > LNBConfig.NO_POLARISATION_CONTROL) {
			throw (new InvalidParameterException(0, "Invalid Polarisation"));
		}
		this.polarisationMode = polarisation;
	}

}
