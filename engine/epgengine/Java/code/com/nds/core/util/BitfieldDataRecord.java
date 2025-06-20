/*****************************************************************************
 *  Copyright (c) 2001  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Java Platform
 *  Task/Module Name    :  Utilities : Bitfield data records routines
 *  File Name           :  BitfieldDataRecord.java
 *  Author              :  Steve Coul
 *  Originated          :  Steve Coul
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   CoulS  $$Date:   Jun 19 2002 08:53:10  $
 *
 ******************************************************************************/
package com.nds.core.util;

/**
 * <p>
 * A class to handle binary databases where individual records are specified as
 * bitfields.
 * </p>
 * 
 * <h3>For Example</h3>
 * <p>
 * An application has a binary data file (which should be present in Java as a
 * byte array) in the following format:
 * </p>
 * 
 * <pre>
 *   <table width="100%" border=1 columns = "20%,20%,20%,20%">
 *     <tr>
 *      <td align="center"><b>Record 0</b></td>
 * 	 <td align="center"><b>Record 1</b></td>
 * 	 <td align="center"><b>...</b></td>
 * 	 <td align="center"><b>Record N-1</b></td>
 *    </tr>
 *    <tr>
 *      <td>
 * 	   <table width="100%" border=1>
 * 	     <tr>
 * 		   <td align="center"><i>Field 1</i></td>
 * 		   <td align="center"><i>Field 2</i></td>
 * 		   <td align="center"><i>Field 3</i></td>
 * 	     </tr>
 * 		 <tr>
 * 		   <td align="center">17 Bits</td>
 * 		   <td align="center">17 Bits</td>
 * 		   <td align="center">20 Bits</td>
 * 		 </tr>
 * 	   </table>
 * 		</td>
 * 		<td>
 * 			<table width="100%" border=1>
 * 			  <tr>
 * 				<td align="center"><i>Field 1</i></td>
 * 				<td align="center"><i>Field 2</i></td>
 * 				<td align="center"><i>Field 3</i></td>
 * 			  </tr>
 * 			  <tr>
 * 				<td align="center">17 Bits</td>
 * 				<td align="center">17 Bits</td>
 * 				<td align="center">20 Bits</td>
 * 			  </tr>
 * 			</table>
 * 		</td>
 * 		<td>
 * 			<table width="100%" border=1>
 * 			  <tr>
 * 				<td align="center"><i>Field 1</i></td>
 * 				<td align="center"><i>Field 2</i></td>
 * 				<td align="center"><i>Field 3</i></td>
 * 			  </tr>
 * 			  <tr>
 * 				<td align="center">17 Bits</td>
 * 				<td align="center">17 Bits</td>
 * 				<td align="center">20 Bits</td>
 * 			  </tr>
 * 			</table>
 * 		</td>
 * 		<td>
 * 			<table width="100%" border=1>
 * 			  <tr>
 * 				<td align="center"><i>Field 1</i></td>
 * 				<td align="center"><i>Field 2</i></td>
 * 				<td align="center"><i>Field 3</i></td>
 * 			  </tr>
 * 			  <tr>
 * 				<td align="center">17 Bits</td>
 * 				<td align="center">17 Bits</td>
 * 				<td align="center">20 Bits</td>
 * 			  </tr>
 * 			</table>
 * 		</td>
 * 	 </tr>
 *    </table>
 * </pre>
 * 
 * <p>
 * This class will encapsulate the raw binary stream and allow access to
 * specific bit streams, by record and field index number.
 * </p>
 * <p>
 * When constructing an instance of <code>BitfieldDataRecord</code> you specify
 * the source stream data and the format of the fields which make up a record.
 * The primary constructor describes these fields by using a <code>byte</code>
 * array where each element from 0 to N-1 holds the bit-width of that field (
 * most significant bit to least ).
 * </p>
 * <p>
 * For databases which have one, two, or three fields, there are "shortcut"
 * constructors which take field sizes as arguments rather than in an array.
 * </p>
 * 
 */
public class BitfieldDataRecord {
	/**
	 * Pointer to the raw binary data used as source.
	 */
	private byte[] database = null;

	/**
	 * Number of records available in the data source.
	 */
	private int nRecords = 0;

	/**
	 * Size in bits of each record.
	 */
	private int sizeRecord = 0;

	/**
	 * An array which describes the sizes (in bits) of each field in a record.
	 */
	private byte[] sizeFields = null;

	/* ******************************************************************** */

	/**
	 * Native method to actually get the given field in the given record.
	 */
	private native int nativeGet(int record, int field);

	/* ******************************************************************** */

	/**
	 * Internal routine to configure an object instance. Common code for all
	 * constructors.
	 */
	private void configure(byte[] sourceData, byte[] fieldSizes) {
		int i = 0;

		database = sourceData;
		sizeFields = fieldSizes;
		sizeRecord = 0;

		for (i = 0; i < sizeFields.length; i++) {
			sizeRecord += sizeFields[i];
		}
		nRecords = (database.length * 8) / sizeRecord;
	}

	/* ******************************************************************** */

	/**
	 * Create an empty Bitfield database instance.
	 */
	public BitfieldDataRecord() {
		database = null;
		nRecords = 0;
		sizeRecord = 0;
		sizeFields = null;
	}

	/**
	 * Create a database instance and configure the format of an individual
	 * record.
	 * 
	 * @param sourceData
	 *            Byte array containing the binary form of the database source.
	 * @param fieldSizes
	 *            An array which describes the format of a data record. Each
	 *            byte is the size in bits of a field. Specified in this array
	 *            in the order the data appears in the bit-stream
	 *            most-significant to least.
	 */
	public BitfieldDataRecord(byte[] sourceData, byte[] fieldSizes) {
		configure(sourceData, fieldSizes);
	}

	/**
	 * A simplified constructor for cases where a record has only one field.
	 * 
	 * @param sourceData
	 *            Byte array containing the binary form of the database source.
	 * @param sizeOne
	 *            Bit-size of first (and only) field within a record.
	 */
	public BitfieldDataRecord(byte[] sourceData, int sizeOne) {
		byte[] sizes = new byte[1];
		sizes[0] = (byte) sizeOne;
		configure(sourceData, sizes);
	}

	/**
	 * A simplified constructor for cases where a record has only two fields.
	 * 
	 * @param sourceData
	 *            Byte array containing the binary form of the database source.
	 * @param sizeOne
	 *            Bit-size of first field within a record.
	 * @param sizeTwo
	 *            Bit-size of second field within a record.
	 */
	public BitfieldDataRecord(byte[] sourceData, int sizeOne, int sizeTwo) {
		byte[] sizes = new byte[2];
		sizes[0] = (byte) sizeOne;
		sizes[1] = (byte) sizeTwo;
		configure(sourceData, sizes);
	}

	/**
	 * A simplified constructor for cases where a record has only three fields.
	 * 
	 * @param sourceData
	 *            Byte array containing the binary form of the database source.
	 * @param sizeOne
	 *            Bit-size of first field within a record.
	 * @param sizeTwo
	 *            Bit-size of second field within a record.
	 * @param sizeThree
	 *            Bit-size of third field within a record.
	 */
	public BitfieldDataRecord(byte[] sourceData, int sizeOne, int sizeTwo,
			int sizeThree) {
		byte[] sizes = new byte[3];
		sizes[0] = (byte) sizeOne;
		sizes[1] = (byte) sizeTwo;
		sizes[2] = (byte) sizeThree;
		configure(sourceData, sizes);
	}

	/* ******************************************************************** */

	/**
	 * Extract an integer value from the data base bitstream. Any field size
	 * other than 32 bit will be unsigned. A 32 bit will be signed (since all
	 * bits for the int datatype will be read).
	 * 
	 * @param record
	 *            Zero based record index to query.
	 * @param field
	 *            Zero based field within the record to query.
	 * 
	 * @return The number stored within that field if possible. Bad ranges etc.
	 *         will cause an IllegalArgumentException, if the database has not
	 *         been configured with an input stream the exception
	 *         NullPointerException will be raised.
	 * @throws IllegalArgumentException
	 *             if record number or field number is invalid.
	 *             NullPointerException if database is null.
	 */
	public int get(int record, int field) throws NullPointerException,
			IllegalArgumentException {
		if (database == null) {
			throw new NullPointerException(
					"BitfieldDataRecord.get() No database");
		}

		if (record >= nRecords) {
			throw new IllegalArgumentException(
					"BitfieldDataRecord.get() Invalid record number");
		}

		if (field >= sizeFields.length) {
			throw new IllegalArgumentException(
					"BitfieldDataRecord.get() Invalid field number");
		}

		return nativeGet(record, field);
	}
}
