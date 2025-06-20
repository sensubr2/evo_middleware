/* ***************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  FrontEndConfiguration.java
 *  Author              :  
 *  Originated          :
 *  Description         :
 *
 **
 ******************************************************************************/
package com.nds.epg.system;

/**
 * Interface <code>FrontEndConfiguration</code> provides methods for frontend
 * related configurations. <br>
 * Ex Active tuners, Passive tuners and Simultaneous Recordings per frontend
 * type.
 * 
 * @see SystemManager#getFrontEndConfiguration(int frontEndType).
 * @see SystemManager#setFrontEndConfiguration(FrontEndConfiguration
 *      frontEndConfig).
 * @see FrontEndType
 */
public interface FrontEndConfiguration {

	/**
	 * Method to get the frontend type associated with this
	 * <code>FrontEndConfiguration</code> object.
	 * 
	 * @return : frontEndType:
	 *         {@link com.nds.epg.system.transportstream.FrontEndType}
	 */
	int getFrontEndType();

	/**
	 * Method to retrieve the total number of simultaneous recordings allowed.
	 * 
	 * @return maximumSR – maximum simultaneous recordings supported.
	 */
	int getMaxSR();

	/**
	 * Method to configure the total number of simultaneous recordings.
	 * 
	 * @param numOfSR
	 *            : Total simultaneous recordings to be supported.
	 * 
	 * @throws IllegalArgumentException
	 *             if simultaneous recordings per frontend type is less than
	 *             Zero.
	 * 
	 *             Note : Value "Zero" for simultaneous recordings is a valid
	 *             condition
	 */
	void setMaxSR(int numOfSR);

	/**
	 * Method to retrieve the total number of active tuners supported. <br>
	 * Active tuners which are available for recording & live viewing.
	 * 
	 * @return activeTuner : Total number of active tuners supported
	 */

	int getNumberOfActiveTuners();

	/**
	 * Method to configure the total number of active tuners. <br>
	 * Active tuners which are available for recording & live viewing
	 * 
	 * @param numOfTuners
	 *            : Total number of active tuners to be supported.
	 * 
	 * @throws IllegalArgumentException
	 *             if active tuners per frontend type is <= zero or less than
	 *             number of simultaneous recordings.
	 * 
	 *             Note : Value "Zero" for active tuners per frontend type is an
	 *             invalid condition
	 */

	void setNumberOfActiveTuners(int numOfTuners);

	/**
	 * Method to retrieve the total number of passive tuners supported. <br>
	 * Passive tuners which are reserved for special use and not available for
	 * recording or live viewing.
	 * 
	 * @return passiveTuner : Total number of tuners passive supported
	 */

	int getNumberOfPassiveTuners();

}
