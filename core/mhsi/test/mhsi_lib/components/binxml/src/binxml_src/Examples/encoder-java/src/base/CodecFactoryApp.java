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
import com.expway.encoder.BinXMLEncoder;
import com.expway.encoder.EncoderException;
import com.expway.encoder.dataencoder.ICodecRegistrator;

import java.io.FileOutputStream;
import java.io.IOException;
import java.io.File;

/**
 * This example demonstrates the encoding of a single XML File,
 * using a user-defined codec.
 *
 * First, the instances of the codec are registered using ICodecRegistrator.registerCodecInstance()
 * Then, the instances are mapped to specific types using ICodecRegistrator.registerCodecMapping()
 * To decode the resulting Bix File, the relevant codec will have to be registered with
 * the decoder.
 */
public class CodecFactoryApp {


    /** This function initializes the BinXML-Encoder, and launches the encoding of the document.
    *
    * @param outputFileName     the source file
    * @param inputFileName    the output file 
    * @param configFile    the Configuration File
    */
    public void encode(String inputFileName, String outputFileName, String configFile) {
        try {
        	// 0. register the License
        	// BinXMLEncoder.registerLicenseFile();
        	
        	// 1. Create an encoder
        	BinXMLEncoder encoder = BinXMLEncoder.createEncoder(configFile);

            // 2. Create and Register the Codec Instances
            // 2.1 Here Setting the different Encoder Instances, with their different parameters.
            // The parameter being the instance ID
            FullTestCodec Instance1 = new FullTestCodec(1);
            FullTestCodec Instance2 = new FullTestCodec(2);
            FullTestCodec Instance3 = new FullTestCodec(3);

            // 2.2 Getting the Codec Registrator Interface
            ICodecRegistrator codecRegistrator = encoder.getCodecRegistrator();
            
            // 2.3 Registering the Instances
            byte[] params = new byte[1];
            params[0] = 1;
            int iCodecInstanceID1 = codecRegistrator.registerCodecInstance(Instance1, params);
            params[0] = 2;
            int iCodecInstanceID2 = codecRegistrator.registerCodecInstance(Instance2, params);
            params[0] = 3;
            int iCodecInstanceID3 = codecRegistrator.registerCodecInstance(Instance3, params);

            // 2.4 Mapping the Instances to the types
            codecRegistrator.registerCodecMapping(iCodecInstanceID1,
                            "www.expway.com/codecFactory/test:Drv2.ST", false);
            codecRegistrator.registerCodecMapping(iCodecInstanceID2,
                            "www.expway.com/codecFactory/test:Base.ST", true);
            codecRegistrator.registerCodecMapping(iCodecInstanceID3,
                            "www.expway.com/codecFactory/test:Drv1.ST", true);
            codecRegistrator.registerCodecMapping(iCodecInstanceID1,
                            "www.expway.com/codecFactory/test:Drv3.ST", false);
            codecRegistrator.registerCodecMapping(iCodecInstanceID3,
                            "http://www.w3.org/2001/XMLSchema:float", true);

            codecRegistrator.registerContextualMapping(iCodecInstanceID3,
                            "http://www.w3.org/2001/XMLSchema:float");

        	// 3. Encode the file
            byte[] result = encoder.encode(inputFileName);
            
        	// 4. Save the result
            try {
                FileOutputStream outputStream = new FileOutputStream(outputFileName);
                outputStream.write( result );
                outputStream.close();
            } catch (IOException e) {
                System.err.println("I/O Exception : " + e.getMessage());
            }
            
            // 5. Save the decoderInit
            File decoderInitFile = new File((new File(outputFileName)).getParentFile(), "decoderInit");
            FileOutputStream outputStream = new FileOutputStream(decoderInitFile);
            outputStream.write(encoder.getInitBuffer());
            outputStream.close();
        } catch (EncoderException e) {
            System.err.println("Encoder Exception : " + e.getMessage());
        } catch (IOException e) {
            e.printStackTrace();
            System.exit(1);
        }
    }

	
	
	
    /** main parses the command line, and calls encode.
    *
    * @param args <inputFile> <outputFile> <configFile>
    */
   public static void main(String[] args) {
       if (args.length < 3) {
           System.err.println("usage : java CodecFactoryApp <inputFile> <outputFile> <configFile>");
       }
       CodecFactoryApp application = new CodecFactoryApp();
       application.encode(args[0], args[1], args[2]);
   }
	
}
