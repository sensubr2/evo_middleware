package base;

import java.io.File;
import java.io.FileFilter;
import java.io.FileOutputStream;
import java.io.IOException;

import com.expway.encoder.BinXMLEncoder;
import com.expway.encoder.EncoderException;

/** Example of how to encode a Directory of .xml Files.
 * 
 */
public class BinXMLEncoderDirectory {

	static String xmlExtension = ".xml";
	static String bixExtension = ".bix";
	
	BinXMLEncoder encoder = null;
	
    /** This function initializes the manager, and launches the encoding of the directory.
    * The full directory tree will be created as necessary.
    * Only .xml files will be parsed and encoded.
    *
    * @param inputDir     the source directory
    * @param outputDir    the output directory
    * @param configFile    the Configuration File
    */
    public void encode(String inputDir, String outputDir, String configFile) {
    	try {
        	// 0. register the License
        	// BinXMLEncoder.registerLicenseFile();
        	
        	// 1. Create an encoder
        	encoder = BinXMLEncoder.createEncoder(configFile);
        } catch (EncoderException e) {
            System.err.println("Encoder Exception while creating: " + e.getMessage());
        	return;
        }
    	// 2. Encode the Directory
        File file = new File(inputDir);
        if(!file.isDirectory()) {
            System.err.println("Input argument: " + inputDir + " is not a directory.");
        	return;
        }
//        sAbsoluteInputDir = file.getAbsolutePath();
//        sAbsoluteOutputDir = (new File(outputDir)).getAbsolutePath();
        
        encodeDir(inputDir, outputDir);
        try {
        	// 4. Save the decoderInit
            File decoderInitFile = new File((new File(outputDir)), "decoderInit");
            FileOutputStream outputStream = new FileOutputStream(decoderInitFile);
            outputStream.write(encoder.getInitBuffer());
            outputStream.close();
        } catch (IOException e) {
            System.err.println("IOException while writing decoderInit. " + 
            		" Message:"+ e.getMessage());         
            System.exit(1);
        }
    }
    
    /** Recursively encode a directory
     * 
     * @param inputDir	name of input directory
     * @param outputDir	name of output directory
     */
    private void encodeDir(String inputDir, String outputDir) {
        new File(outputDir).mkdirs();

        File file = new File(inputDir);
        
        // 1 Encode The Subdirectories
        File[] children = file.listFiles(new FileFilter(){
            public boolean accept(File path){
            	return path.isDirectory(); }
            });
        
        for(int i = 0; i < children.length; i++)
        	encodeDir(inputDir + "/" + children[i].getName(), outputDir + "/" + children[i].getName());
        

        // 2. Encode The Files
        // 2.1 Get a list of ".xml" files
        children = file.listFiles(new FileFilter(){
            public boolean accept(File path){
                String sName = path.getName();
                if(sName != null && (sName.length() > xmlExtension.length()) && 
                		xmlExtension.equalsIgnoreCase(sName.substring(sName.length() - xmlExtension.length())))
                    return true;
                return false;
                }
            });
        
        // 2.2 Create the outputdir
        
        // 2.2 For Each File, create the output file name, and encode
        for(int i = 0; i < children.length; i++) {
            String inputName = children[i].getName();
            StringBuffer sOutputFilename = new StringBuffer(outputDir);
            sOutputFilename.append("/");
            sOutputFilename.append(inputName.substring(
            		0, inputName.length()-xmlExtension.length())); // works with 3 letter extensions only (.xml)
            sOutputFilename.append(bixExtension);
            File outputFile = new File(sOutputFilename.toString());

            encodeFile(children[i].getAbsolutePath(), outputFile.getAbsolutePath());
        }
    }
    
    /** Encode a single File
     * 
     * @param inputFile   Name of input file
     * @param outputFile  Name of output file
     */
    private void encodeFile(String inputFile, String outputFile) {
		
    	// 1. Encode
    	try {
    		byte[] result = encoder.encode(inputFile);
    		// 2. Write result to stream
		    FileOutputStream outputStream = null;
		    outputStream = new FileOutputStream(new File(outputFile));
		    outputStream.write(result);
		    outputStream.close();
    	}
    	catch(EncoderException e) {
    		System.err.println(" Encoding of File " + inputFile + " failed");
    		System.err.println(e);
    		System.exit(1);
    	} catch(IOException e) {
    		System.err.println(" Writing File " + outputFile + " failed");
    		System.err.println(e);
    		System.exit(1);
    	}
    }

    
    /** main parses the command line, and calls encode.
     *
     * @param args <inputFile> <outputFile> <configFile>
     */
    public static void main(String[] args) {
        if (args.length < 3) {
            System.err.println("usage : java BaseEncoderDirectory <inputDirectory> <outputDirectory> <configFile>");
        }
        BinXMLEncoderDirectory encoder = new BinXMLEncoderDirectory();
        encoder.encode(args[0], args[1], args[2]);
    }

}
