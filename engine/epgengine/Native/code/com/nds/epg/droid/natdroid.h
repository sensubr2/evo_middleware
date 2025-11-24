/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :  NDS Core EPG Engine
*  Task/Module Name     :  Native part of MHC_DROID module
*  File Name            :  natdroid.h
*  Author               :  basavantak
*  Originated           :  
*
*  Description          :  Native header function declaration
*
******************************************************************************/


#ifndef _NAT_DROID_H_
#define _NAT_DROID_H_

typedef struct 
    _JNI_RUN_TIME_CONFIG
{
    jstring     configFilePath;
    jstring     streamFilePath;
    jstring     featureEnabled;
    jint        streamType;
	jint        frontEndType;
    jint        suiteCount;         //below feilds are added for reboot handling
    jint        testCaseCount;
	jint        sequenceCount;
	jint        sResult;
    jint            fPassCount;
    jint            fFailCount;
    jint            fErrorCount;
    jint            pCount;
    jint            fCount;
    jint            eCount;
    jint        prevState;
    jint        fwLog;
    jint        interimLog;
    jboolean    rebootFlag;
} JNI_RUN_TIME_CONFIG;
#ifndef FEATURE_STANDARD_JNI
    typedef JNI_RUN_TIME_CONFIG* JNI_RUN_TIME_CONFIG_OBJREF;
#else
    typedef jobject JNI_RUN_TIME_CONFIG_OBJREF;
#endif /*FEATURE_STANDARD_JNI */


#define NATDROID_natLoggerWrite \
        Java_com_nds_epg_droid_LogMessenger_natLoggerWrite

#define NATDROID_natLoggerClear \
        Java_com_nds_epg_droid_LogMessenger_natLoggerClear

#define NATDROID_natLoggerInit \
        Java_com_nds_epg_droid_LogMessenger_natLoggerInit

#define NATDROID_natLoggerUnInit \
        Java_com_nds_epg_droid_LogMessenger_natLoggerUnInit

#define NATDROID_natGetRunTimeConfig\
         Java_com_nds_epg_droid_RunTimeConfig_natGetRunTimeConfig

#define NATDROID_natLog\
        Java_com_nds_epg_droid_LogMessenger_natLog
        
//For reboot handling, to write test report vector before reboot        
#define NATDROID_natWriteRunTimeConfig\
        Java_com_nds_epg_droid_RunTimeConfig_natWriteRunTimeConfig

//For reboot handling, to get reboot run time config
#define NATDROID_natGetRebootRunTimeConfig\
        Java_com_nds_epg_droid_RunTimeConfig_natGetRebootRunTimeConfig

//For reboot handling, to get test report vector if rebooted
#define NATDROID_natGetVectorRunTimeConfig\
            Java_com_nds_epg_droid_RunTimeConfig_natGetVectorRunTimeConfig

//To check if file exists in given path
#define NATDROID_natIsFilePresent\
         Java_com_nds_epg_droid_RunTimeConfig_natIsFilePresent

#define NATDROID_natGetEnvValue\
        Java_com_nds_epg_droid_RunTimeConfig_natGetEnvValue
/* functions added for reboot handling */
static int covertIntegerToString(FILE *fp, int num, UBYTE *temp_str1);
static jint aToi ( char *linePtr, jint initialOffset );
const char * getEnvValue(const char* test_name);
        
#endif /* _NAT_DROID_H_ */


