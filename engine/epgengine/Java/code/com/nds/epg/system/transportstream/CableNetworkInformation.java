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
 *  Task/Module Name    :  com.nds.epg.system.transportstream					*
 *  File Name           :  CableNetworkInformation.java        					*
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with cable network module        	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 * 																				*
 * 																				*
 * 																				*
 * 																				*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * Interface <CODE>CableNetworkInformation</CODE> provides user to define
 * basic information about the list of TransportStream to be created dynamically
 * for the network scanning. For example, User can specify a start frequency
 * (Say 0x01114000), end frequency (Say 0x01114010), the step frequency (Say
 * 0x08) and other cable delivery input as fixed data. Then the list of
 * TransportStream will be {0x01114000,0x217020,0x430,0x01,3,0,1},
 * {0x01114008,0x217020,0x430,0x01,3,0,0},
 * {0x01114010,0x217020,0x430,0x01,3,0,0}
 */
public interface CableNetworkInformation extends NetworkInformation {

    /**
     * Method to set the start frequency range
     * 
     * @param startFrequency
     * @throws InvalidParameterException -
     *             This exception will be raised if the input frequency
     *             in < 0
     */
    public void setStartFrequency(long startFrequency) throws InvalidParameterException;

    /**
     * Method to get the start frequency range
     * 
     * @return
     */
    public long getStartFrequency();

    /**
     * Method to set the end frequency range
     * 
     * @param endFreq
     * @throws InvalidParameterException -
     *             This exception will be raised if the input frequency
     *             in < 0
     */
    public void setEndFrequency(long endFrequency) throws InvalidParameterException;

    /**
     * Method to get the end frequency range
     * 
     * @return
     */
    public long getEndFrequency();

    /**
     * Method to set the step frequency. This will be used to increment the
     * start frequency.
     * 
     * @param stepFreq
     * @throws InvalidParameterException -
     *             This exception will be raised if the input frequency
     *             in < 0
     */
    public void setStepFrequency(long stepFrequency) throws InvalidParameterException;

    /**
     * Method to get the step frequency. This will be used to increment the
     * start frequency.
     * 
     * @return
     */
    public long getStepFrequency();

    /**
     * Method to set the list of symbol rates.
     * 
     * @param symRate
     * @throws InvalidParameterException -
     *             This exception will be raised if the input validation
     *             fails in < 0
     */
    public void setSymbolRate(long[] symRate) throws InvalidParameterException;

    /**
     * Method to get the list of symbol rates.
     * 
     * @return
     */
    public long[] getSymbolRate();

    /**
     * Sets the FEC Outer Rate used for <code>CableDeliveryDescriptor</code>
     * 
     * @param FECOuterRate
     * 
     * @return status code of the operation
     * @see <code>com.nds.epg.setup.FECRate</code> for possible values of
     *      FECOuterRate
     * @throws InvalidParameterException -
     *             This exception will be raised if the input FEC outer
     *             value is not defined in FECRate
     */
    public void setFECOuterRate(int FECOuterRate) throws InvalidParameterException;

    /**
     * Gets the FEC Outer Rate used for <code>CableDeliveryDescriptor</code>
     * 
     * @return FECOuterRate, for possible values
     * @see <code>com.nds.epg.setup.FECRate</code>
     */
    public int getFECOuterRate();

    /**
     * Sets the FECInnerRate of <code>CableDeliveryDescriptor</code>
     * 
     * @param FECInnerRate
     * 
     * @throws InvalidParameterException -
     *             This exception will be raised if the input FEC inner
     *             value is not defined in FECRate
     */
    public void setFECInnerRate(int FECInnerRate) throws InvalidParameterException;

    /**
     * Gets the FEC Inner Rate used for the <code>CableDeliveryDescriptor</code>
     * 
     * @return FECInnerRate of <code>DVBDeliveryDescriptor</code>
     */
    public int getFECInnerRate();

    /**
     * Method to set the list of modulation.
     * 
     * @param modulation
     * @throws InvalidParameterException -
     *             This exception will be raised if the input modulation
     *             is null or empty
     */
    public void setModulation(long[] modulation) throws InvalidParameterException;

    /**
     * Method to get the list of modulation.
     * 
     * @return
     */
    public long[] getModulation();
}
