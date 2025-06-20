/********************************************************************************
 *            Copyright (c) 2014          Cisco Systems                         *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPG engine                                           *
 *  Task/Module Name    :  com.nds.epg.diagnostics                              *
 *  File Name           :  NetflixDiagnostics.java                              *
 *  Author              :  Sasikumar                                            *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface                                            *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *                                                                              *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.diagnostics;

/**
 * <p>
 * <code>NetflixDiagnostics</code> Interface provides information related to NETFLIX
 * Feature.
 * </p>
 */
public interface NetflixDiagnostics {


	/**
	 * Method to return the Netflix ESN Number specific each STB.
	 * 
	 * @return string value. Netflix ESN Number specific each STB.
	 */
	public String getNetflixESNNumber();

	/**
	 * Method to return Software Version of Netflix App.
	 * 
	 * @return string value. Software Version of Netflix App.
	 */
	public String getNetflixSoftwareVersion();

}

