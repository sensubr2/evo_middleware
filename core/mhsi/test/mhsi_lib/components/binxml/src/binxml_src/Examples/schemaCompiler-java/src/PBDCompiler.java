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
 * This example demonstrates the generation of a compiled schema file.
 */
public class PBDCompiler {

    private static String schemaLightPath;
    private static String pbdPath;
    private static String ccPath = null;

    public static void main(String[] args) {
        if (args.length < 2 || args.length > 3)
            printUsageAndExit();
        parseArgs(args);
        try {
            SchemaCompiler.generatePrecompiledSchema(schemaLightPath, pbdPath, ccPath);
        } catch(IOException e) {
            System.err.println("I/O Exception while generating PBD : " + e.getMessage());
            System.exit(1);
        } catch(SchemaCompilerException e) {
            System.err.println("Exception while generating PBD : " + e.getMessage());
            System.exit(1);
        }
    }

    private static void printUsageAndExit() {
        System.out.println("usage : java schemalight.PBDCompiler <schemaLight> <output> [<compatibilityConfig>]");
        System.out.println("     - <schemaLight> : the path to the schemalight.");
        System.out.println("     - <output> : the path of the compiled schema file to produce.");
        System.out.println("     - <compatibilityConfig> : compatibility config file path. Optional.");
        System.exit(1);
    }

    private static void parseArgs(String[] args) {
        schemaLightPath = args[0];
        pbdPath = args[1];
        if (args.length == 3)
            ccPath = args[2];
    }

}
