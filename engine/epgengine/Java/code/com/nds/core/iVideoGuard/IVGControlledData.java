/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  iVideoGuard access (Store And Forward)
*  File Name           :  IVGControlledData.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   amits  $$Date:   Jul 28 2006 19:47:54  $
*
******************************************************************************/

package com.nds.core.iVideoGuard;
//[FEATURE_IVG_START]//
/**
 * <P><I>Controlled Data</I> is an iVideoGuard component that allows
 * applications to manage their data securely.  This provides applications with
 * the following features:</P>
 * <P><B>Secure Storage</B>&nbsp;&nbsp; The ability to securely store and
 * access their private data subsequent times that they run. Such data is kept
 * persistently even when the application is not running. It can also be
 * accessed by and shared with other applications.</P>
 * <P><B>Secure Forwarding</B>&nbsp;&nbsp;Immediate or deferred forwarding of
 * stored data to backend servers. This transfer is performed securely.<BR>
 */
public final
class IVGControlledData
{
    /** Data member for this class - the "filehandle".
        The native code relies on this - don't break it. */
    private
    int         fileHandle;

    /** Data member for this class - set when a file is succesfully opened, cleared on close.
        The native code relies on this - don't break it. */
    private
    boolean     opened;

    /* ******************************************************************************* */

    private native int ssfapi_open( byte[] filename, int mode, int type );
    private native int ssfapi_getfilesize( Integer returnResult );
    private native int ssfapi_getfreespace( Integer returnResult );
    private native int ssfapi_setcertificate( byte[] cert );
    private native int ssfapi_setencryptionkey( byte[] key );
    private native int ssfapi_seek( int offset, int origin );
    private native int ssfapi_tell( Integer returnResult );
    private native int ssfapi_write( byte[] data, int offset, int length );
    private native int ssfapi_read( byte[] data, int offset, int length );
    private native int ssfapi_cut( int length );
    private native int ssfapi_flush();
    private native int ssfapi_close( int mode );
    private native int ssfapi_setforwardmode( int mode, int flag );
    private native static int ssfapi_delete( byte[] filename, int type, byte[] certificate );
    private native static int ssfapi_requestimmediateforward( byte[] filename, int mediaType, byte[] cert, int randDepth );
    private native static int ssfapi_getforwardstatus( byte[] filename, int mediaType, byte[] cert, Integer returnResult );
    private native int ssfapi_overrideforwardparams( byte[] descriptor );
    private native int ssfapi_overridestoreparams( byte[] descriptor );
    private native void ssfapi_natCDFinalizer();
    private static
    void abortIVG( int code )
    {
        if ( code != 0 )
        {
            throw new IVGControlledDataException( code );
        }
    }

    /* ******************************************************************************* */

    /**
     * File open mode when creating an IVGControlledData Object.
     * Opens the file. Fails if the file does not already exist.
     */
    public static final int MODE_OPEN_EXISTING  =   0;
    /**
     * File open mode when creating an IVGControlledData Object.
     * Opens the file if it exists. If the file does not exist a new file is
     * created as if the mode was {@link #MODE_CREATE_NEW}.
     */
    public static final int MODE_OPEN_ALWAYS    =   1;
    /**
     * File open mode when creating an IVGControlledData Object.
     * Creates a new file.
     * Fails if the specified file already exists.
     */
    public static final int MODE_CREATE_NEW     =   2;
    /**
     * File open mode when creating an IVGControlledData Object.
     * Creates a new file.
     * If the file exists it is overwrittten and truncated it to a size of 0 bytes.
     */
    public static final int MODE_CREATE_ALWAYS  =   3;

    /**
     * Media Description Type
     */
    public static final int MEDIA_DEFAULT       =   0;
    /**
     * Media Description Type
     */
    public static final int MEDIA_RAM           =   1;
    /**
     * Media Description Type
     */
    public static final int MEDIA_NVRAM         =   2;
    /**
     * Media Description Type
     */
    public static final int MEDIA_FLASH         =   3;
    /**
     * Media Description Type
     */
    public static final int MEDIA_V_SMARTCARD   =   4;
    /**
     * Media Description Type
     */
    public static final int MEDIA_I_SMARTCARD   =   5;
    /**
     * Media Description Type
     */
    public static final int MEDIA_HARD_DISK     =   6;

    /**
     * Origin Flags for <code>seek</code> operation. Seek from Start of file.
     */
    public static final int SEEK_SET            =   0;
    /**
     * Origin Flags for <code>seek</code> operation. Seek from current position of file.
     */
    public static final int SEEK_CUR            =   1;
    /**
     * Origin Flags for <code>seek</code> operation. Seek relative to end of file.
     */
    public static final int SEEK_END            =   2;

    /**
     * Close Mode.
     */
    public static final int CLOSE               =   0;
    /**
     * Close Mode.
     */
    public static final int CLOSE_AND_DELETE    =   1;

    /**
     * Describes current forwarding status of an object.
     */
    public static final int FORWARD_DONE        =   0;
    /**
     * Describes current forwarding status of an object.
     */
    public static final int FORWARD_FAILED      =   1;
    /**
     * Describes current forwarding status of an object.
     */
    public static final int FORWARD_PENDING     =   2;
    /**
     * Describes current forwarding status of an object.
     */
    public static final int FORWARD_NOT_REQUIRED=   3;

    /** Configuration for <code>setForwardMode</code> Mode and Flag */
    public static final int UNCHANGED           =   0;

    /** Configuration for <code>setForwardMode</code> Mode */
    public static final int DO_FORWARD          =   1;

    /** Configuration for <code>setForwardMode</code> Mode */
    public static final int DO_NOT_FORWARD      =   2;

    /** Configuration for <code>setForwardMode</code> Flag */
    public static final int DELETE_DATA_AFTER_FORWARD = 1;

    /** Configuration for <code>setForwardMode</code> Flag */
    public static final int DELETE_FILE_AFTER_FORWARD = 2;
    
    /* Private Constructor */
    private
    IVGControlledData() throws IVGControlledDataException
    {
    }

    /**
     * Creates a new object and binds a new or existing file.
     *
     * @param   filename        Name of file object.
     * @param   createMode      File creation flags.
     * @param   mediaType       Type of media for file storage.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    IVGControlledData( String filename, int createMode, int mediaType ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_open( filename.getBytes(), createMode, mediaType ) );
    }

    /**
     * Get file size.
     *
     * @return Byte size of data file.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    int fileSize() throws IVGControlledDataException
    {
    	final Integer i = new Integer(0);
        abortIVG( ssfapi_getfilesize( i ) );
        return i.intValue();
    }

    /**
     * Query amount of free space the file can potentially grow in to.
     *
     * @return Byte size of media free space.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    int freeSpace() throws IVGControlledDataException
    {
    	final Integer i = new Integer(0);
        abortIVG( ssfapi_getfreespace( i ) );
        return i.intValue();
    }

    /**
     * Set the certificate associated with the file object from the given string.
     *
     * @param certifiate ANSI string certificate.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    void setCertificate( String certificate ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_setcertificate( certificate.getBytes() ) );
    }

    /**
     * Set the certificate associated with the file object from the given string.
     *
     * @param certifiate ANSI string certificate.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    void setCertificate( byte[] certificate ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_setcertificate( certificate ) );
    }

    /**
     * Set the encryption associated with the file object from the given string.
     *
     * @param key ANSI encryption string.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    void setEncryptionKey( String key ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_setencryptionkey( key.getBytes() ) );
    }

    /**
     * Set the encryption associated with the file object from the given string.
     *
     * @param key ANSI encryption string.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    void setEncryptionKey( byte[] key ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_setencryptionkey( key ) );
    }

    /**
     * Attempt to reposition the file pointer for read/write operation.
     *
     * @param   offset      Offset from origin for seek.
     * @param   origin      Seek origin.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    void seek( int offset, int origin ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_seek( offset, origin ) );
    }

    /**
     * Query the current file pointer.
     *
     * @return  Active file position, relative to start of file.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    int tell() throws IVGControlledDataException
    {
    	final Integer i = new Integer(0);
        abortIVG( ssfapi_tell( i ) );
        return i.intValue();
    }

    /**
     * Write string to the current file object.
     *
     * @param   string   String to write with characters code-page.
     *
     * @throws  IVGControlledDataException If anything anywher went wrong.
     */

     /* <---Char--->
        ------------------------
        | LSB | MSB | -  | - |
        |  0  |  1  |    |   |
        ------------------------
     */
    public
    void writeString( String inText ) throws IVGControlledDataException
    {
        /*
         * Each Java character is stored in two bytes.
         */
    	final short inTxtLength = (short)(inText.length() * 2);
        /*
         * Prepend the length of the string. Store in two bytes. Two bytes
         * are used because maximum of 4k of data can be written.
         */
        byte []bytesToWrite = new byte[ 2 + inTxtLength ];
        bytesToWrite[0] = (byte)(inTxtLength & 0xFF);
        bytesToWrite[1] = (byte)((inTxtLength & 0xFF00) >> 0x08);

        int index = 2;
        final int strLen = inText.length();
        /*
         * First two bytes is used to store the Length of the input string
         */
        for(int i = 0; i < strLen; i++)
        {
        	final char aChar = inText.charAt(i);
            bytesToWrite[index++] = (byte)(aChar & 0xFF);              /* Actual Characters */
            bytesToWrite[index++] = (byte)((aChar & 0xFF00) >> 0x08);  /* Character Code Page  */
        }
        /*
         * Write data buffer for the string to the current file object.
         */
        abortIVG( ssfapi_write( bytesToWrite, 0, bytesToWrite.length ) );
    }

    /**
     * Attempt to write a block of data to the current file object.
     *
     * @param   data        Source data store.
     * @param   offset      Offset into source data for first byte to write.
     * @param   length      Number of bytes to write.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    void write( byte[] data, int offset, int length ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_write( data, offset, length ) );
    }

    /**
     * Write an ANSI string to the current file object.
     *
     * @param   string      String to write, the string is written as ANSI, and
     *                      therefore has each characters code-page removed.
     * @throws  IVGControlledDataException If anything anywher went wrong.
     */
    public
    void writeANSI( String text ) throws IVGControlledDataException
    {
    	final byte[] r = new byte[1];
        write( text.getBytes(), 0, text.length() );
        write( r,0,1 );
    }

    /**
     * Read string from the current file object.
     *
     * @return The string read from the file.
     *
     * @throws  IVGControlledDataException If anything anywher went wrong.
     */
    public
    String readString() throws IVGControlledDataException
    {
        String strToRead = "";
        /*
         * First two bytes hold the length of the string.
         */
        final byte []byteLength = new byte[2];
        /*
         * Read and calculate the length of the string
         */
        abortIVG( ssfapi_read( byteLength, 0, 2 ) );
        final short outTxtLength = (short)((byteLength[0] & 0xFF) | (byteLength[1] << 8));

        /*
         * Read the string from the file.
         */
        if (outTxtLength != 0)
        {
            /*
             * Allocate a byte array for storing the string to read.
             */
        	final byte []bytesToRead = new byte[outTxtLength];
            /*
             * Read the string data bytes from the persistent/non-persistant memory
             */
            abortIVG( ssfapi_read( bytesToRead, 0, bytesToRead.length ) );

            /*
             * Convert byte array into Java string.
             */
            for(int i = 0; i < bytesToRead.length; i+=2)
            {
            	final char aChar = (char)((bytesToRead[i] & 0xFF) | (bytesToRead[i+1] << 8));
                strToRead = strToRead + aChar;
            }
        }
        return strToRead;
    }

    /**
     * Read an ANSI string to the current file object.
     *
     * @return An 8bit per character string from the file.
     *
     * @throws  IVGControlledDataException If anything anywher went wrong.
     */
    public
    String readANSI() throws IVGControlledDataException
    {
    	final StringBuffer sb = new StringBuffer();
        while(1==1)
        {
        	final byte[] b = new byte[1];
            read( b, 0, 1 );
            if ( b[0] == 0 ) break;
            sb.append( (char)b[0] );
        }
        return sb.toString();
    }

    /**
     * Attempt to read a block of data from the current file object.
     *
     * @param   data        Data store.
     * @param   offset      Offset into data store for first byte read.
     * @param   length      Number of bytes to read.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    void read( byte[] data, int offset, int length ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_read( data, offset, length ) );
    }

    /**
     * Delete a number of bytes of data from the current file position.
     *
     * @param   length      Number of bytes to delete.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    void cut( int length ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_cut( length ) );
    }

    /**
     * Commits changes to the permanent storage device from the temporary buffer.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    void flush() throws IVGControlledDataException
    {
        abortIVG( ssfapi_flush() );
    }

    /**
     * Close and/or delete the current file. If the object is garbage collected, the
     * default action of <code>close(CLOSE)</code> will occur, IE the file will not be
     * deleted.
     *
     * @param   mode    Closure mode.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    void close( int mode ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_close(mode) );
    }

    /**
     * Sets file forward mode and regulates files state after forward.
     *
     * @param   mode    New forward mode.
     * @param   flag    Flag for above.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    void setForwardMode( int mode, int flag )    throws IVGControlledDataException
    {
        abortIVG( ssfapi_setforwardmode( mode, flag ) );
    }

    /**
     * Attempt to remove the described file from it's storage media.
     *
     * @param   filename        Name of file to remove.
     * @param   mediaType       Media host for file.
     * @param   certificate     ANSI String representing file's certificate.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public static
    void deleteFile( String filename, int mediaType, String certificate ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_delete( filename.getBytes(), mediaType, certificate.getBytes() ) );
    }

    /**
     * Attempt to remove the described file from it's storage media.
     *
     * @param   filename        Name of file to remove.
     * @param   mediaType       Media host for file.
     * @param   certificate     ANSI String representing file's certificate.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public static
    void deleteFile( String filename, int mediaType, byte[] certificate ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_delete( filename.getBytes(), mediaType, certificate ) );
    }

    /**
     * Attempt to remove the described file from it's storage media. This interface should be
     * used only if a certificate has been specified for the file in the currently loaded iCO.
     *
     * @param   filename        Name of file to remove.
     * @param   mediaType       Media host for file.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public static
    void deleteFile( String filename, int mediaType) throws IVGControlledDataException
    {
        abortIVG( ssfapi_delete( filename.getBytes(), mediaType, null) );
    }

    /**
     * Requests immediate file forward (asynchronous operation).
     *
     * @param   filename        Name of file to remove.
     * @param   mediaType       Media host for file.
     * @param   certificate     ANSI String representing file's certificate.
     * @param   randDepth       a number which sets the randomization depth in seconds of the requested connection.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public static
    void requestImmediateForward( String filename, int mediaType, String certificate, int randDepth ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_requestimmediateforward( filename.getBytes(), mediaType, certificate.getBytes(), randDepth ) );
    }

    /**
     * Requests immediate file forward (asynchronous operation).
     *
     * @param   filename        Name of file to remove.
     * @param   mediaType       Media host for file.
     * @param   certificate     ANSI String representing file's certificate.
     * @param   randDepth       a number which sets the randomization depth in seconds of the requested connection.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public static
    void requestImmediateForward( String filename, int mediaType, byte[] certificate, int randDepth ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_requestimmediateforward( filename.getBytes(), mediaType, certificate, randDepth ) );
    }

    /**
     * Requests immediate file forward (asynchronous operation). This interface should be
     * used only if a certificate has been specified for the file in the currently loaded iCO.
     *
     * @param   filename        Name of file to remove.
     * @param   mediaType       Media host for file.
     * @param   randDepth       a number which sets the randomization depth in seconds of the requested connection.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public static
    void requestImmediateForward( String filename, int mediaType, int randDepth ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_requestimmediateforward( filename.getBytes(), mediaType, null, randDepth ) );
    }

    /**
     * Returns the forwarding status.
     *
     * @param   filename        Name of file to remove.
     * @param   mediaType       Media host for file.
     * @param   certificate     ANSI String representing file's certificate.
     *
     * @return Forwarding status {@link #FORWARD_DONE}, {@link #FORWARD_FAILED},
     *         {@link #FORWARD_PENDING}, {@link #FORWARD_NOT_REQUIRED}
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public static
    int getForwardStatus( String filename, int mediaType, String certificate ) throws IVGControlledDataException
    {
    	final Integer i = new Integer(0);
        abortIVG( ssfapi_getforwardstatus( filename.getBytes(), mediaType, certificate.getBytes(), i ) );
        return i.intValue();
    }

    /**
     * Returns the forwarding status.
     *
     * @param   filename        Name of file to remove.
     * @param   mediaType       Media host for file.
     * @param   certificate     ANSI String representing file's certificate.
     *
     * @return Forwarding status {@link #FORWARD_DONE}, {@link #FORWARD_FAILED},
     *         {@link #FORWARD_PENDING}, {@link #FORWARD_NOT_REQUIRED}
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public static
    int getForwardStatus( String filename, int mediaType, byte[] certificate ) throws IVGControlledDataException
    {
    	final Integer i = new Integer(0);
        abortIVG( ssfapi_getforwardstatus( filename.getBytes(), mediaType, certificate, i ) );
        return i.intValue();
    }

    /**
     * Returns the forwarding status. This interface should be used only if a
     * certificate has been specified for the file in the currently loaded iCO.
     *
     * @param   filename        Name of file to remove.
     * @param   mediaType       Media host for file.
     *
     * @return Forwarding status {@link #FORWARD_DONE}, {@link #FORWARD_FAILED},
     *         {@link #FORWARD_PENDING}, {@link #FORWARD_NOT_REQUIRED}
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public static
    int getForwardStatus( String filename, int mediaType) throws IVGControlledDataException
    {
    	final Integer i = new Integer(0);
        abortIVG( ssfapi_getforwardstatus( filename.getBytes(), mediaType, null, i ) );
        return i.intValue();
    }


    /**
     * Overrides some default settings - Not for general usage
     *
     * @param descriptor ANSI string representing configuration parameters.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    void overrideForwardParams( byte[] descriptor ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_overrideforwardparams( descriptor ) );
    }

    /**
     * Overrides some default settings - Not for general usage
     *
     * @param descriptor ANSI string representing configuration parameters.
     *
     * @throws  IVGControlledDataException If anything anywhere went wrong.
     */
    public
    void overrideStoreParams( byte[] descriptor ) throws IVGControlledDataException
    {
        abortIVG( ssfapi_overridestoreparams( descriptor ) );
    }

    protected void finalize()
    {
    	ssfapi_natCDFinalizer();
    }
}

//[FEATURE_IVG_END]//