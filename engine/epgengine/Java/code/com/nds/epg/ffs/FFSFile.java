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
 *  Project Name        :  EpgEngine                                            *
 *  Task/Module Name    :  com.nds.epg.ffs										*
 *  File Name           :  FFSFile.java               							*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to perform file operations on FFS File 	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   latishg  $$Date:   Jul 19 2007 18:06:20  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.ffs;

/**
 *  This interface exposes API to access the file & file data from FFS
 */
public interface FFSFile
{

	/**
	 *  This method writes the data into the file.
	 *
	 *  @bData[] - byte array of the data to be written to the file
	 *  @iOffset - int : Offset from which the data is to be written
	 *  @iLength - int : Size to be written on to the file
	 *
	 */
	public void write(byte bData[], int iLength, int iOffset) throws FFSException;

	/**
	 *  This method writes the data into the file.
	 *
	 *  @bData[] - byte array of the data to be written to the file
	 *  @iLength - int : Size to be written on to the file
	 *
	 */
	public void write(byte bData[], int iLength) throws FFSException;


	/**
	 *  This method reads the data from the file.
	 *
	 *  @bData[] - byte array to which the data is to be copied
	 *  @iOffset - int : Offset from which the data is to be read
	 *  @iLength - int : Size to be read & copied
	 *
	 */
	public int read(byte bData[], int iLength, int iOffset) throws FFSException;

	/**
	 *  This method reads the data from the file.
	 *
	 *  @bData[] - byte array to which the data is to be copied
	 *  @iLength - int : Size to be read & copied
	 *
	 */
	public int read(byte bData[], int iLength) throws FFSException;

	/**
	 *  This method moves the file pointer to offset passed as parameter
	 *
	 *  @iOffset - int : Offset to move.
	 *
	 */
	public void seek(int iOffset) throws FFSException;

	/**
	 *  This method returns the size of the file
	 *
	 *  @return int - size of the file.
	 */
	public int getSize();

	/**
	 *  This method deletes the current file from FFS
	 *
	 */
	public void delete() throws FFSException;

}