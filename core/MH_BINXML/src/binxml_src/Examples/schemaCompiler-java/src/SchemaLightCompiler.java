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


import java.io.IOException;

import com.expway.schemacompiler.SchemaCompiler;
import com.expway.schemacompiler.SchemaCompilerException;

/**
 * This example demonstrates the generation of a schemaLight file.
 */
public class SchemaLightCompiler {

    private static String[] schemaPaths;
    private static String schemaLightPath; 

    public static void main(String[] args) {
        if (args.length == 0)
            printUsageAndExit();
        parseArgs(args);
        try {
	    SchemaCompiler.validateSchema(schemaPaths);
        } catch(SchemaCompilerException e) {
            System.err.println("Exception while validating schemalight : " + e.getMessage());
        }
        try {
            SchemaCompiler.generateSchemaLight(schemaPaths, schemaLightPath);
        } catch(IOException e) {
            System.err.println("I/O Exception while generating schemalight : " + e.getMessage());
            System.exit(1);            
        } catch(SchemaCompilerException e) {
            System.err.println("Exception while generating schemalight : " + e.getMessage());
            System.exit(1);
        }
    }

    private static void printUsageAndExit() {
        System.out.println("usage : java SchemaLightCompiler <schema_1> [<schema_2> ... <output>]");
        System.out.println("     - <schema_xx> : the path to the schemas to be injected in the schemaLight.");
        System.out.println("     - <output> : the path of the schema light file to produce.");
        System.exit(1);
    }

    private static void parseArgs(String[] args) {
        int length = args.length;
        if (length == 1) {
            schemaPaths = args;
            String path = args[0];
            int i = path.lastIndexOf('.');
            if (i != -1)
                schemaLightPath = path.substring(0, i) + ".schemaLight.xml";
            else
                schemaLightPath = path + ".schemaLight.xml";
        } else {
            schemaPaths = new String[length - 1];
            System.arraycopy(args, 0, schemaPaths, 0, length - 1);
            schemaLightPath = args[length - 1];
        }        
    }

}
