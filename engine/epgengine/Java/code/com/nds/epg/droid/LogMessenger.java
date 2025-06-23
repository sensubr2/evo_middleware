/* ******************************************************************************
 *           Copyright (c) 2009       : NDS                 
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        
 * without whose prior written permission its contents must not be published,   
 * adapted or reproduced in any form or disclosed or issued to any third party. 
 ********************************************************************************
 *                                                                             
 *  Project Name            :  EpgEngine                                      
 *  Task/Module Name        :  com.nds.epg.droid                                
 *  File Name               :  LogMessenger.java                                    
 *  Author                  :  basavantak                                              
 *  Originated              :                                                       
 *                                                                              
 *  Description             :  Interface to droid test frame work       
********************************************************************************/
package com.nds.epg.droid;


public class LogMessenger {

    public static final int STREAM_COM  = 1;
    public static final int STREAM_IP   = 2;
    public static final int STREAM_FILE = 3;
    private int stream_type = STREAM_COM;

    public LogMessenger() {
        this(STREAM_COM, -1, null);
    }

    public LogMessenger(int stream_type) {
        this( stream_type, -1, null);
    }

    public LogMessenger(int streamType, int cacheSize){
        this(streamType, cacheSize, null);
    }   

    public LogMessenger(int stream_type, int cacheSize, String fileName) {
        this(stream_type, cacheSize, fileName, false);

    }

    public LogMessenger(int stream_type, int cacheSize, String fileName, boolean isReboot) {
        if(STREAM_FILE == stream_type)
        {
            natLoggerInit(cacheSize, stream_type, fileName, isReboot);
        }
        else
        {
            //stream type is NOT STREAM_FILE, so ignore the file name
            natLoggerInit(cacheSize, stream_type, null, isReboot);
        }
        this.stream_type = stream_type;
    }


    /* Write the cached logs to output */
    public void write() {
        natLoggerWrite(this.stream_type);
    }

    /* Clear the log cache */
    public void clear() {
        natLoggerClear(this.stream_type);
    }

    //  /* Initialise the droid engine logger */
    //  public boolean init(int cacheSize, int stream) {
    //      boolean initStatus = false;
    //
    //      initStatus = natLoggerInit(cacheSize, stream);
    //      return initStatus;
    //  }

    /* UnInitialise the droid engine logger */
    public boolean unInit() {
        boolean unInitStatus = false;

        unInitStatus = natLoggerUnInit(this.stream_type);
        return unInitStatus;
    }

    public void log(String msg) {
        natLog(stream_type, msg);
    }

    private static native void natLoggerWrite(int stream);

    private static native void natLoggerClear(int stream);

    private static native boolean natLoggerInit(int cacheSize, int stream, String fileName, boolean isReboot);

    private static native boolean natLoggerUnInit(int stream);

    private static native void natLog(int stream, String msg);
}


