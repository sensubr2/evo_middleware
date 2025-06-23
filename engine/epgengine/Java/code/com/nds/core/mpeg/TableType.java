/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  MPEG                                           *
 *  Task/Module Name    :  com.nds.core.mpeg                            *
 *  File Name           :  TableType.java                             *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.core.mpeg;

/**
 * <code>TableType</code> will be the listed the all the SI Table Types.
 */
public interface TableType {

	/**
	 * PMT stands for Program Map Table <br>
	 * PMT identifies and indicates the locations of the streams that make up
	 * each service <br> and the location of the Program Clock Reference fields for a
	 * service.
	 */
	public static int PMT = 0;
	
	/**
	 * PAT stands for Program Association Table <br>
	 * PAT indicates the location (the Packet Identifier (PID) values of the
	 * Transport Stream (TS) packets) <br>
	 * of the corresponding Program Map Table (PMT)
	 */
	public static int PAT = 1;
	
}
