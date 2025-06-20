/****************************************************************************
 *  Copyright (c) 2014  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.file
 *  File Name           :  File.java
 *  Author              : 	Sunil H
 *  Originated          :
 *
 ******************************************************************************/
 //[FEATURE_GENIE_SUPPORT_START]//
package com.nds.epg.droidFileOpr;

import java.io.IOException;

import com.nds.core.epg.droidFileOpr.DroidFileOprImpl;
import com.nds.epg.appbase.InvalidParameterException;

public abstract class DroidFileOpr {

	/**
	 * Beginning of file
	 * */
	public static final int SEEK_SET = 0;

	/**
	 * Current position of the file pointer
	 * */
	public static final int SEEK_CUR = 1;

	/**
	 * End of file
	 * */
	public static final int SEEK_END = 2;

	/**
	 * Return an instance of FILE class.
	 * 
	 * @return FileImpl
	 * */
	public static DroidFileOpr getInstance() {
		return new DroidFileOprImpl();
	}

	/**
	 * The open() function opens the file whose name is the string pointed to by
	 * pathName and associates a stream with it. The argument mode points to a
	 * string beginning with one of the following sequences (Additional
	 * characters may follow these sequences.):
	 * 
	 * 'r' : Open text file for reading. The stream is positioned at the
	 * beginning of the file.
	 * 
	 * 'r+' : Open for reading and writing. The stream is positioned at the
	 * beginning of the file.
	 * 
	 * 'w' : Truncate file to zero length or create text file for writing. The
	 * stream is positioned at the beginning of the file.
	 * 
	 * 'w+' : Open for reading and writing. The file is created if it does not
	 * exist, otherwise it is truncated. The stream is positioned at the
	 * beginning of the file.
	 * 
	 * 'a' : Open for appending (writing at end of file). The file is created if
	 * it does not exist. The stream is positioned at the end of the file.
	 * 
	 * 'a+' : Open for reading and appending (writing at end of file). The file
	 * is created if it does not exist. The initial file position for reading is
	 * at the beginning of the file, but output is always appended to the end of
	 * the file.
	 * 
	 * @params
	 * 
	 * @pathname - name of the file
	 * @mode - file opening mode
	 * 
	 * @return : either 1 or 0. 1 - if file creation is fails. 0 - if file
	 *         creation is success
	 * @throws IOException
	 * 
	 * */
	public abstract int open(String pathName, String mode)
			throws InvalidParameterException, IOException;

	/**
	 * The function read() reads iOffset elements of data, each size bytes long,
	 * from the stream pointed to by stream, storing them at the location given
	 * by ptr.
	 * 
	 * @params:
	 * 
	 * @bData[] - byte array of the data to be written to the file
	 * @size - int :  size of each in element in byte
	 * @nmemb - int : number of elememts
	 * 
	 * @return : return the number of items successfully read.
	 * 
	 * */
	public abstract int read(byte bData[], int size, int nmemb)
			throws InvalidParameterException;

	/**
	 * This method writes the data into the file.
	 * 
	 * The function write() writes iOffset elements of data, each size bytes
	 * long, to the stream pointed to by stream, obtaining them from the
	 * location given by ptr.
	 * 
	 * @params:
	 * 
	 * @bData[] - byte array of the data to be written to the file
	 * @iOffset - int : Offset from which the data is to be written
	 * @iLength - int : Size to be written on to the file
	 * 
	 * @return : return the number of items successfully written.
	 * @throws IOException
	 * 
	 */
	public abstract int write(byte bData[], int iLength, int iOffset)
			throws InvalidParameterException, IOException;

	/**
	 * 
	 * The close() function will flush the stream (writing any buffered output
	 * data using fflush(3)) and close the underlying file handler.
	 * 
	 * 
	 * @return : Upon successful closing 0 is returned.
	 * 
	 * */
	public abstract int close() throws InvalidParameterException;

	/**
	 * 
	 * The delete() method will delete the file from the disk
	 * 
	 * @return : Upon successful deletion of file , it will Zero.
	 * 
	 * */
	public abstract int delete() throws InvalidParameterException;

	/**
	 * 
	 * The seek() method sets the file position indicator for the stream pointed
	 * to by stream. The new position, measured in bytes, is obtained by adding
	 * offset bytes to the position specified by whence.
	 * 
	 * If whence is set to SEEK_SET, SEEK_CUR, or SEEK_END, the offset is
	 * relative to the start of the file, the current position indicator, or
	 * end-of-file, respectively.
	 * 
	 * @param whence
	 *            - SEEK_SET , SEEK_CUR ,SEEK_END
	 * 
	 * 
	 * @return : Upon successful completion, fseek() return 0.
	 * 
	 * */
	public abstract int seek(int offset, int whence)
			throws InvalidParameterException;

}
 //[FEATURE_GENIE_SUPPORT_END]//