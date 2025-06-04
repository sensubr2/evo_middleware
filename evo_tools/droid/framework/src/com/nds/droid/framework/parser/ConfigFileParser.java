/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.droid.framework.parser.ConfigFileParser
 *  File Name           :  ConfigFileParser.java
 *  Author              :  marimuthup & basavantak 
 *
 *****************************************************************************
 */

package com.nds.droid.framework.parser;

import java.io.ByteArrayInputStream;
import java.io.IOException;

import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.droid.framework.testapp.AsyncController;
import com.nds.droid.framework.testapp.TestHarnessController;
import com.nds.droid.framework.util.TestLog;

/**
 * <code>ConfigFileParser - </code> is a Simplified DOM like parser to parse
 * given XXXConfig.xml for example "MasterConfig.xml" Steps to parse: 1. Read
 * the xml file and keep the contents in a Byte Array 2. Construct a
 * ByteArrayInputStream for the (1) given byte array 3. Pass this
 * ByteArrayInputStream to parse() method 4. parse() method will return a
 * SimpleElement object. SimpleElement - is an object represenation of master
 * config file where "enable" property is "true"
 * 
 * @author <a href="mailto:marimuthup@nds.com">marimuthup</a>
 */

public class ConfigFileParser {

    public static final int FILE_TYPE_MASTER_CONFIG = 0;

    public static final int FILE_TYPE_TESTCASE_CONFIG = 1;

    public static final int FILE_TYPE_SUITE_CONFIG = 2;

    public static final int FILE_TYPE_LINK_CONFIG = 3;

    private int fileType;

    CoreFile configFile = null;

    String fileName = null;

    Parser parser = null;

    /**
     * ConfigFileParser - the default constructor fileName - default value
     * "config/MasterConfig.xml" is assigned.
     * 
     */
    public ConfigFileParser() {
    // this("config/MasterConfig.xml");
    }

    /**
     * @param masterConfigPath
     */
    public void setPath(String path) {
    // TODO Auto-generated method stub
    TestLog.fwLog("Entering: setPath ");
    fileName = path;
    }

    /**
     * @param i
     */
    public void setFileType(int i) {
    // TODO Auto-generated method stub
    TestLog.fwLog("Entering: setConfigFileType ");
    fileType = i;
    }

    public boolean loadConfigFile() {
    boolean status = false;


    TestLog.fwLog("Entering ConfigFileParser: loadConfigFile");

    if ((fileName != null) && (fileName.length() > 0)) {
        try {
            configFile = new CoreFile(fileName, fileListener,
            FileListener.FILE_ACQUIRED
                | FileListener.FILE_NOT_ACQUIRED
                | FileListener.FILE_UPDATED);

           TestLog.fwLog(" new CoreFile " + fileName);
           configFile.open();
           status = true;
        } catch (Exception e) {
           TestLog.fwLog("File :" + fileName + " is Not Found.");
           e.printStackTrace();
        }
    } else {
        TestLog
            .fwLog("Given ConfigFile is invalid, could not proceed. \r\n\"Please Check whether the config file is there.\"");
        TestLog.fwLog("System Exits");
    }
    return status;
    }

    /**
     * Droid2.0: this is overriden method to accept parent as argument
     * which will be used to call overriden CoreFile.
     * This method is added as part of Droid2.0 to access xml files
     * directly from /NDS mount location through linuxfs support
     * 
     * @param String parent
     *        specify the file system pattern (URL) to access file from
     */
    public boolean loadConfigFile(String parent) {
    boolean status = false;

    TestLog.fwLog("Entering ConfigFileParser: loadConfigFile");

    if ((fileName != null) && (fileName.length() > 0)) {
        try {
		if(parent != null) {
			configFile = new CoreFile(parent, fileName, fileListener,
            FileListener.FILE_ACQUIRED
                | FileListener.FILE_NOT_ACQUIRED
                | FileListener.FILE_UPDATED);

        TestLog.fwLog(" new CoreFile " + fileName);
		} else {
        configFile = new CoreFile(fileName, fileListener,
            FileListener.FILE_ACQUIRED
                | FileListener.FILE_NOT_ACQUIRED
                | FileListener.FILE_UPDATED);

        TestLog.fwLog(" new CoreFile " + fileName);
		}
        configFile.open();
        status = true;
        } catch (Exception e) {
        TestLog.fwLog("File :" + fileName + " is Not Found.");
        e.printStackTrace();
        }
    } else {
        TestLog
            .fwLog("Given ConfigFile is invalid, could not proceed. \r\n\"Please Check whether the config file is there.\"");
        TestLog.fwLog("System Exits");
    }
    return status;
    }

    FileListener fileListener = new FileListener() {

    /**
     * FileListener:: fileStateChanged implementation of the call back
     * method. this method should get call after file is opened
     * successfully.
     * 
     * @param theFile
     *            - CoreFile
     * @param theState
     *            - file has been changed to this new State, thats why we
     *            got call back
     */
    public void fileStateChanged(CoreFile theFile, int theState) {
        configFile = theFile;

        TestLog.fwLog("Entering ConfigFileParser: fileStateChanged");

        if (theState == FileListener.FILE_ACQUIRED) {

        try {
            TestLog.fwLog("");
            TestLog.fwLog("FILE NAME : " + theFile.getPath());
            TestLog
                .fwLog("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~");

                    switch (fileType) {
                    case FILE_TYPE_LINK_CONFIG:
                        TestHarnessController
                                .getInstance()
                                .notifyStatus(
                                        AsyncController.STATUS_MASTER_CONFIG_LINK_FILE_ACQUIRED,
                                        null);
                        break;

                    case FILE_TYPE_MASTER_CONFIG:
                        TestHarnessController.getInstance().notifyStatus(
                                AsyncController.STATUS_TEST_SUITE_LIST_AQURIED,
                                null);
                        break;
                    case FILE_TYPE_TESTCASE_CONFIG:// CLIENT-CONFIG FILE
                        TestHarnessController
                                .getInstance()
                                .notifyStatus(
                                        AsyncController.STATUS_TEST_CASE_CONFIG_AQURIED,
                                        getTestCaseID());
                        break;
                    case FILE_TYPE_SUITE_CONFIG:
                        TestHarnessController.getInstance().notifyStatus(
                                AsyncController.STATUS_SUITE_CONFIG_AQURIED,
                                getTestCaseID());
                        break;
                    }
                } catch (Exception e) {
                    TestLog.fwLog("Unknown Exception Occured :"
                            + " printing the stack trace >>>>");
                    e.printStackTrace();
                }
            } else if (theState == FileListener.FILE_NOT_ACQUIRED) {
                if (theFile != null) {
                    TestLog.fwLog("ERR: Given XML [" + theFile.getPath()
                            + "] File Not Found");
                }
                TestLog.fwLog("ERR: Check the existance of the file "
                        + theFile.getName());

                switch (fileType) {
                case FILE_TYPE_LINK_CONFIG:
                    TestHarnessController
                            .getInstance()
                            .notifyStatus(
                                    AsyncController.STATUS_MASTER_CONFIG_LINK_FILE_NOT_ACQUIRED,
                                    theFile.getPath());
                    TestLog.fwLog("ERR: Check the existance of the file "
                            + theFile.getName());
                    break;

                case FILE_TYPE_MASTER_CONFIG:
                    TestHarnessController.getInstance().notifyStatus(
                            AsyncController.STATUS_TEST_SUITE_LIST_NOT_AQURIED,
                            theFile.getPath());
                    break;
                case FILE_TYPE_TESTCASE_CONFIG:// CLIENT-CONFIG FILE
                    TestHarnessController
                            .getInstance()
                            .notifyStatus(
                                    AsyncController.STATUS_TEST_CASE_CONFIG_NOT_AQURIED,
                                    getTestCaseID());
                    break;
                case FILE_TYPE_SUITE_CONFIG:
                    TestHarnessController.getInstance().notifyStatus(
                            AsyncController.STATUS_SUITE_CONFIG_NOT_AQURIED,
                            getTestCaseID());
                    break;
                }
            } else {
                if (theFile != null) {
                    TestLog.fwLog("ERR: Error on file : " + theFile.getPath());
                } else {
                    TestLog.fwLog("ERR: Error on file : " + fileName);
                }
            }
        }
    };

    public SimpleElement parseConfigFile() throws IOException {
    SimpleElement simpleElement = null;
    ByteArrayInputStream bais = null;

    bais = new ByteArrayInputStream(readBytes());
    parser = new XMLParser();

    simpleElement = parser.tokenize(bais);

    simpleElement.removeInvalidElements();

    /*
     * display() is for debugging purpose only and does not have any
     * functional value
     */
    simpleElement.display();
    bais = null;
    return simpleElement;
    }

    /**
     * Method added for reboot handling
     * which takes two skip counts, one for suite other for testcase
     * based on the skip counts xmlparser will prepare the suitelist and 
     * test case list to be executed
     */
    public SimpleElement parseConfigFileWithSkipCount(int suiteSkipCount, int tcSkipCount) throws IOException {
        SimpleElement simpleElement = null;
        ByteArrayInputStream bais = null;

        bais = new ByteArrayInputStream(readBytes());
        parser = new XMLParser();

        simpleElement = parser.tokenize(bais, suiteSkipCount, tcSkipCount);

        simpleElement.removeInvalidElements();

        /*
         * display() is for debugging purpose only and does not have any
         * functional value
         */
        simpleElement.display();
        bais = null;
        return simpleElement;
    }

    /**
     * Method added for reboot handling
     * which takes a sequence skip count
     * based on the skip count xmlparser will prepare the sequence list 
     * for test case
     */
    public SimpleElement parseConfigFileWithSeqSkipCount(int seqSkipCount) throws IOException {
        SimpleElement simpleElement = null;
        ByteArrayInputStream bais = null;

        bais = new ByteArrayInputStream(readBytes());
        parser = new XMLParser();

        simpleElement = parser.tokenize(bais, seqSkipCount);

        simpleElement.removeInvalidElements();

        /*
         * display() is for debugging purpose only and does not have any
         * functional value
         */
        simpleElement.display();
        bais = null;
        return simpleElement;
    }
    
    /**
     * cleanUp : to clean unused memory objects
     * 
     */
    public void cleanUp() {
    TestLog.fwLog("Entering ConfigFileParser: cleanUp");

    if (configFile != null) {
        try {
        configFile.close();
        } catch (IOException e) {
        TestLog.fwLog("ERR : Unable to close theFile : "
            + configFile.getPath());
        }
        configFile = null;
    }
    if (parser != null) {
        parser.cleanUp();
    }
    }

    /**
     * readBytes() reads bytes form the <b>CoreFile</b> object, and stores to
     * <b>data</b>.
     * 
     * @return data - the byte[] : file contents
     */

    private byte[] readBytes() {

    TestLog.fwLog("Entering ConfigFileParser: readBytes");
    byte[] data = null;
    int length = 0;

    try {
        length = configFile.available();
        data = new byte[length];
        configFile.read(data, 0, length);
        configFile.close();
    } catch (IOException e) {
        TestLog.fwLog("ERR IOException : " + e.getMessage());
    } catch (Exception e) {
        TestLog.fwLog("ERR Exception : " + e.getMessage());
    }

    if ((data == null) || (data.length == 0)) {
        TestLog.fwLog("No data found in the config file : " + fileName);
    }

    return data;
    }

    private String getTestCaseID() {
    String testCaseID = null;

    TestLog.fwLog("Entering ConfigFileParser: getTestCaseID");

    try {
        int lastIndexOfDot = 0;
        int firstIndex = 0;
        int secondIndex = 0;
        TestLog.fwLog("fileName : " + fileName);
        
        /*
         * ULive01942252
         * Earlier if we do sub packaging in java files, corresponding XML file sub packaging for testcases was not supported, 
		 * instead we need to put all XML files for tescases in the same Suite folder,  
		 * so commenting the below logic for supporting sub packaging for XML files for corresponding Java files packaging. 
         * */

      /*  lastIndex = fileName.lastIndexOf('/');
        lastIndex = fileName.lastIndexOf('/', lastIndex - 1);
        lastIndex++; */
        
        /*
         * With below changes now, if we do sub packaging for java files, the corresponding XML files sub packaging is also supported. 
         * please see corresponding changes in @SimpleElement.getClientFileName() API
         * Asif K   
         * */
        firstIndex = fileName.indexOf('/');
        secondIndex = fileName.indexOf('/', firstIndex+1);
        secondIndex++;
        
        
        lastIndexOfDot = fileName.lastIndexOf('.');
        if (lastIndexOfDot > 0) {
        testCaseID = fileName.substring(secondIndex, lastIndexOfDot);
        testCaseID = testCaseID.replace('/', '.');
        }
        TestLog.fwLog("FileName:" + testCaseID + " secondIndex:" + secondIndex
            + " lastIndexOfDot:" + lastIndexOfDot);

        TestLog.fwLog("Final FileName:" + testCaseID);
    } catch (Exception e) {
        TestLog.fwLog("ERR: Could not get TestCase ID for: " + fileName);
    }
    return testCaseID;
    }
}
