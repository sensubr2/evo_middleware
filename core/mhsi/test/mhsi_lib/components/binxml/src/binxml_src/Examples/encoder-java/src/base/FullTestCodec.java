/*
 *					NOTICE
 *
 * This source code is protected by copyright laws,
 * international copyright, patents, trade secrets and other
 * intellectual property rights.
 *
 * Except otherwise specified in the relevant written license
 * agreement duly executed between you and EXPWAY S.A., EXPWAY
 * S.A. shall retain all right, title, interest, ownership and
 * intellectual property rights in and to this source code.
 *
 * Whatever the rights granted to you in the license agreement,
 * you shall not, in any case, modify or create derivative
 * works of this source code in whole or part.
 *
 * You shall be responsible to take any appropriate security
 * measures to avoid such unauthorized actions.
 *
 * The present notice shall not be removed from the present
 * file nor altered.
 *
 * (c) EXPWAY S.A. - 2005
 */



package base;

import com.expway.encoder.dataencoder.EncodedData;
import com.expway.encoder.dataencoder.IEncoderCodec;

import java.util.Vector;

/** A sample codec.
 *
 * This codec stores a lot of information about it's state, to be able
 * to retrieve them at decoding time.
 * It truncates strings at 127 characters.
 * The codecID is also stored in the codec parameters.
 */
public class FullTestCodec implements IEncoderCodec {

    public int iCodecID;
    public int iNbCalls = 0;
    public int iNbStartSkippable = 0;
    public int iNbEndSkippable = 0;

    public Vector contextualCalls = new Vector();

    public FullTestCodec(int iCodecID) { this.iCodecID = iCodecID; }
    /**Returns the codec's name, encoded as an UTF-8, null terminated string.*/
    public String  getURIName () { return "com.expway.codec/testCodec"; }

    /**Encodes a given string into a bit sequence.
    * @param sXMLInputBuffer 	String representing the value to encode
    * @return  the encoding result
    */
    public EncodedData  encode (String sXMLInputBuffer) {

        EncodedData retData = new EncodedData();

        // 1. Compute the full bistream length
        int iStringLength = sXMLInputBuffer.length();
        if(iStringLength > 127) iStringLength=127;
        int iLength = 6 + iStringLength;
        for( int i = 0; i < contextualCalls.size(); ++i )
            iLength += 2 + ((String)contextualCalls.elementAt(i)).length();

        // 2. Allocate the buffer
        retData.outputBuffer = new byte[iLength];
        retData.NbMeaningfulBits = iLength*8;

        // 3. Write the data into the buffer
        // 3.1 CodecID, number of calls, ...
        retData.outputBuffer[0] = (byte)iCodecID;
        retData.outputBuffer[1] = (byte)iNbCalls;
        retData.outputBuffer[2] = (byte)iNbStartSkippable;
        retData.outputBuffer[3] = (byte)iNbEndSkippable;

        // 3.2 encoded value
        retData.outputBuffer[4] = (byte) iStringLength;
        for(int i = 0; i<iStringLength; ++i)
            retData.outputBuffer[5+i] = (byte) sXMLInputBuffer.charAt(i);


        // 3.4 contextual calls
        retData.outputBuffer[5+iStringLength] = (byte)contextualCalls.size();

        int iCurrentPosition = 6+iStringLength;
        for( int i = 0; i < contextualCalls.size(); ++i ) {
            String sContextualValue = (String) contextualCalls.elementAt(i);
            iStringLength = sContextualValue.length();
            if(iStringLength > 127) iStringLength=127;
            retData.outputBuffer[iCurrentPosition] = (byte) iStringLength;
            iCurrentPosition++;
            for(int j = 0; j<iStringLength; ++j)
                retData.outputBuffer[iCurrentPosition+j] = (byte) sContextualValue.charAt(j);
            iCurrentPosition += iStringLength;
        }

        contextualCalls.clear();
        iNbCalls++;

        return retData;
    }


    /**This method will be called each time the encoder starts a new FU.
    * It can be used to prepare the codec for a new FU ( e.g. perform a reset of the codec, or flush current buffers )
    */
    public void  newFU() {
        iNbStartSkippable = 0;
        iNbEndSkippable = 0;
    }

      /**This method will be called each time the encoder finishes a FU.
      * No Encoder Codec will be called for this FU after endFU() has been called while
      * newFU() hasn't been called again.
      */
      public void  endFU() { return; }

    /**This method will be called each time the encoder enters a skippable part. */
    public void  startSkippablePart() { ++iNbStartSkippable;     }

    /**This method will be called each time the encoder ends a skippable part.*/
    public void endSkippablePart() { ++iNbEndSkippable; }

    /**
    * This method will be called for contextual codecs, each time that a registered type is being encountered
    *  The value being encoded for the type will be passed to this method, to allow the codec to enter the relevant mode.
    * @param  sValue the qualified name of the type.
    */
    public void  setContextualValue(String sValue) {
        contextualCalls.add(sValue);
    }
}
