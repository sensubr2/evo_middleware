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
*  Task/Module Name     :  droid
*  File Name            :  natdroid.c
*  Author               :  basavantak
*  Originated           :
*
*  Description          :  Native function
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include "type.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif /* SAFEC_LIB_SUPPORT */

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "natdata.h"
#include "natdroid.h"
#include "type.h"
#include "apitype.h"
#include "droidlogmessenger.h"
#include "jni.h"
#include "nat.h"
#include"api_cmm.h"
#include"natutil.h"
#include <errno.h>

#define RUNTIME_DROID_INI_FILE          "DroidRunTimeConfig.ini"
#define RUNTIME_REBOOT_INI_FILE         "DroidRebootRunTimeConfig.ini"
#define DEFAULT_FILE_PATH               "/NDS/bin/DroidStreamFile.xml"
#define MAX_PATH_SIZE                   100

#define FRONT_END_TYPE_SATELLITE 	0
#define FRONT_END_TYPE_CABLE 		1
#define FRONT_END_TYPE_IP 			2
#define FRONT_END_TYPE_TERRESTRIAL 	3

#define MAX_FW_LOG_STR_LEN          7
#define MAX_INTERIM_LOG_STR_LEN     12
#define MAX_ENV_NAME_LENGTH         128

#ifndef DISABLE_DROID_GRAPHICS
extern int errno ;
#endif //DISABLE_DROID_GRAPHICS

#ifndef SAFEC_LIB_SUPPORT
#define strstr_s(s1, s1max, s2, s2max, p) strstr(s1, s2)
#define strnlen_s(s, max) strnlen(s, max)
#define rsize_t size_t
#endif /* !SAFEC_LIB_SUPPORT */

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


NATEXPORT void NATCALL NATDROID_natLoggerWrite(NatEnv* env, jclass thisClass, jint stream)
{
    APIDroidLogMessenger_Write(stream);
}

NATEXPORT void NATCALL NATDROID_natLoggerClear(NatEnv* env, jclass thisClass, jint stream)
{
    APIDroidLogMessenger_Clear(stream);
}

NATEXPORT jboolean NATCALL NATDROID_natLoggerInit(NatEnv* env, jclass thisClass, jint cacheSize, jint stream, jstring jFileName, jboolean isReboot)
{
    jboolean retVal = JNI_FALSE;
    UBYTE CMsg[MAX_PATH_SIZE] =  {0};

    if (jFileName != 0)
    {
        JavaStringToCUBYTEArray(env, jFileName, CMsg, MAX_PATH_SIZE);
        if (APIDroidLogMessenger_Init(stream, cacheSize, CMsg, isReboot) == 0)
            retVal = JNI_TRUE;
    }
    else
    {
        if (APIDroidLogMessenger_Init(stream, cacheSize, NULL, isReboot) == 0)
            retVal = JNI_TRUE;
    }

    return retVal;
}

NATEXPORT jboolean NATCALL NATDROID_natLoggerUnInit(NatEnv* env, jclass thisClass, jint stream)
{
    jboolean retVal = JNI_FALSE;

    if (APIDroidLogMessenger_UnInit(stream) == 0)
        retVal = JNI_TRUE;

    return retVal;
}

static void ReadStreamType(JNI_RUN_TIME_CONFIG* temp_run_time_config, char* streamtype)
{
    USHORT loop_index = 0;

    while(streamtype[loop_index])                   /*convert if its of lower case to upper*/
    {
        streamtype[loop_index] = toupper(streamtype[loop_index]);
        loop_index++;
    }

    if(!strncmp (streamtype, (const char *)"FILE", strlen("FILE")))
    {
        temp_run_time_config->streamType = 3;       /* file*/
    }
    else if(!strncmp (streamtype, (const char *)"COM", strlen("COM")))
    {
        temp_run_time_config->streamType = 1;       /*com*/
    }
    else
    {
        temp_run_time_config->streamType = 1;       /* com - default*/
    }
}
static void ReadFrontEndType(JNI_RUN_TIME_CONFIG* temp_run_time_config, char* frontEndtype)
{
    USHORT loop_index = 0;

    while(frontEndtype[loop_index])                   /*convert if its of lower case to upper*/
    {
        frontEndtype[loop_index] = toupper(frontEndtype[loop_index]);
        loop_index++;
    }

    if(!strncmp (frontEndtype, (const char *)"SATELLITE", strlen("SATELLITE")))
    {
        temp_run_time_config->frontEndType = FRONT_END_TYPE_SATELLITE;       /* SATELLITE*/
    }
    else if(!strncmp (frontEndtype, (const char *)"CABLE", strlen("CABLE")))
    {
        temp_run_time_config->frontEndType = FRONT_END_TYPE_CABLE;       /*CABLE*/
    }
	else if(!strncmp (frontEndtype, (const char *)"IP", strlen("IP")))
    {
        temp_run_time_config->frontEndType = FRONT_END_TYPE_IP;       /*IP*/
    }
	else if(!strncmp (frontEndtype, (const char *)"TERRESTRIAL", strlen("TERRESTRIAL")))
    {
        temp_run_time_config->frontEndType = FRONT_END_TYPE_TERRESTRIAL;       /*TERRESTRIAL*/
    }
}


NATEXPORT jboolean NATCALL NATDROID_natIsFilePresent(NatEnv* env, jclass thisClass, jstring jFilePath)
{
    jboolean retVal = JNI_FALSE;
	FILE *fp = NULL;
    UBYTE FMsg[MAX_PATH_SIZE] =  {0};

    if (jFilePath != 0)
    {
        JavaStringToCUBYTEArray(env, jFilePath, FMsg, MAX_PATH_SIZE);
        if ((fp = fopen(FMsg, "r")) != NULL)
	    {
	        retVal = JNI_TRUE;
			fclose(fp);
	    }
    }    
    return retVal;
}


NATEXPORT void NATCALL NATDROID_natGetRunTimeConfig(NatEnv* env, jclass thisClass, jobject jObjRunTimeConfig )
{

 /* Applicable for only CDI boxes */
#ifdef DROID_RUN_TIME_CONFIG

    UBYTE *path = NULL;
    FILE *fp = NULL;
    JNI_RUN_TIME_CONFIG_OBJREF jni_run_time_config = NULLVAL;
    JNI_RUN_TIME_CONFIG temp_run_time_config = {0};
    UBYTE *search_str_ptr = NULL;
    UBYTE *temp_path = NULL;
    UBYTE file_path_found = FALSE;
    UBYTE temp_str[MAX_PATH_SIZE] = {0};
    UBYTE loop_counter = 0;
    UBYTE str_index=0;

     jni_run_time_config = (JNI_RUN_TIME_CONFIG_OBJREF)NAT_GET_OBJREF(env, jObjRunTimeConfig);

     if(jni_run_time_config != NULLVAL)
     {

        temp_run_time_config.configFilePath =   NAT_GET_OBJECT(env, jni_run_time_config, configFilePath, "Ljava/lang/String;");
        temp_run_time_config.streamFilePath =   NAT_GET_OBJECT(env, jni_run_time_config, streamFilePath, "Ljava/lang/String;");
        temp_run_time_config.featureEnabled =   NAT_GET_OBJECT(env, jni_run_time_config, featureEnabled, "Ljava/lang/String;");
        temp_run_time_config.streamType     =   NAT_GET_INT(env, jni_run_time_config, streamType);
		temp_run_time_config.frontEndType 	=	NAT_GET_INT(env, jni_run_time_config, frontEndType);
        temp_run_time_config.fwLog          =   NAT_GET_INT(env, jni_run_time_config, fwLog);
        temp_run_time_config.interimLog     =   NAT_GET_INT(env, jni_run_time_config, interimLog);

        fp = fopen(RUNTIME_DROID_INI_FILE, "r");
        if(fp != NULL)
        {
            path = APIMalloc(MAX_PATH_SIZE * sizeof(UBYTE));
            temp_path = path;

            if (path !=  NULL)
            {
                while(fgets(path, MAX_PATH_SIZE, fp) != NULL)
                {
                    if ((search_str_ptr = strstr(path, "CONFIG_PATH=")) != NULL)
                    {
                        search_str_ptr += strlen("CONFIG_PATH=");
                        path = search_str_ptr;
                        temp_run_time_config.configFilePath = JavaStringFromCByteArray(env, path);
                    }
                    else if ((search_str_ptr = strstr(path, "STREAM_FILE=")) != NULL)
                    {
                        search_str_ptr += strlen("STREAM_FILE=");
                        path = search_str_ptr;
                        for (loop_counter = 0, str_index = 0; loop_counter < strlen(path); loop_counter++)
                        {
                            if ((path[loop_counter] != '\t') && (path[loop_counter] != '\n') && (path[loop_counter] != '\v')
                                && (path[loop_counter] != '\f') && (path[loop_counter] != '\r') && (path[loop_counter] != ' ') )
                            {
                                temp_str[str_index] = path[loop_counter];
                                str_index++;
                            }
                        }
                        temp_str[str_index]=0;
                        temp_run_time_config.streamFilePath = JavaStringFromCByteArray(env, temp_str);
                        file_path_found = TRUE;
                    }
                    else if((search_str_ptr = strstr(path, "FEATURE_ENABLED=")) != NULL)
                    {
                        search_str_ptr += strlen("FEATURE_ENABLED=");
                        path = search_str_ptr;
                        temp_run_time_config.featureEnabled = JavaStringFromCByteArray(env, path);
                    }
                    else if((search_str_ptr = strstr(path, "STREAM_TYPE=")) != NULL)
                    {
                        search_str_ptr += strlen("STREAM_TYPE=");
                        ReadStreamType(&temp_run_time_config, search_str_ptr);                      
                    }
                    else if((search_str_ptr = strstr(path, "FRONT_END_TYPE=")) != NULL)
                    {
                        search_str_ptr += strlen("FRONT_END_TYPE=");
                        ReadFrontEndType(&temp_run_time_config, search_str_ptr);                      
                    }
                    else if ((EOK == strstr_s((char *) path, (rsize_t) MAX_PATH_SIZE,
                                (const char *) "FW_LOG=", (rsize_t) MAX_FW_LOG_STR_LEN, &search_str_ptr))
                                    && (search_str_ptr != NULL))
                    {
                        search_str_ptr += strnlen_s("FW_LOG=", MAX_FW_LOG_STR_LEN);
                        path = search_str_ptr;
                        if(path[0] == '1')
                        {
                            temp_run_time_config.fwLog = TRUE;
                        }
                        else
                        {
                            temp_run_time_config.fwLog = FALSE;
                        }
                    }
                    else if ((EOK == strstr_s((char *) path, (rsize_t) MAX_PATH_SIZE,
                                (const char *) "INTERIM_LOG=", (rsize_t) MAX_INTERIM_LOG_STR_LEN, &search_str_ptr))
                                    && (search_str_ptr != NULL))
                    {
                        search_str_ptr += strnlen_s("INTERIM_LOG=", MAX_INTERIM_LOG_STR_LEN);
                        path = search_str_ptr;
                        if(path[0] == '1')
                        {
                            temp_run_time_config.interimLog = TRUE;
                        }
                        else
                        {
                            temp_run_time_config.interimLog = FALSE;
                        }
                    }
                    search_str_ptr = NULL;
                }
                APIFree(temp_path);
            }
            fclose(fp);
            if(file_path_found == FALSE)
            {
                /*set default file path*/
                temp_run_time_config.streamFilePath = JavaStringFromCByteArray(env, DEFAULT_FILE_PATH);
            }
        }
        else 
        {
            printf( "Value of errno: %d\n", errno );
            perror("Erro : ");
        }
        jni_run_time_config = (JNI_RUN_TIME_CONFIG_OBJREF)NAT_GET_OBJREF(env, jObjRunTimeConfig);
        if(jni_run_time_config != NULL)
        {
            NAT_SET_OBJECT(env, jni_run_time_config, configFilePath, "Ljava/lang/String;", temp_run_time_config.configFilePath);
            NAT_SET_OBJECT(env, jni_run_time_config, streamFilePath, "Ljava/lang/String;", temp_run_time_config.streamFilePath);
            NAT_SET_OBJECT(env, jni_run_time_config, featureEnabled, "Ljava/lang/String;", temp_run_time_config.featureEnabled);
            NAT_SET_INT(env, jni_run_time_config, streamType, temp_run_time_config.streamType);
            NAT_SET_INT(env, jni_run_time_config, frontEndType, temp_run_time_config.frontEndType);
            NAT_SET_INT(env, jni_run_time_config, fwLog, temp_run_time_config.fwLog);
            NAT_SET_INT(env, jni_run_time_config, interimLog, temp_run_time_config.interimLog);
        }
    }
    else 
    {
        printf("jni_run_time_config is NULL\n");   
    }

 #endif /*DROID_RUN_TIMECONFIG*/

}

/**
 * Kheni: Function added for reboot handling in Droid to get 
 * run time configurations after reboot.
 */
NATEXPORT void NATCALL NATDROID_natGetRebootRunTimeConfig(NatEnv* env, jclass thisClass, jobject jObjRunTimeConfig)
{

 /* Applicable for only CDI boxes */
#ifdef DROID_RUN_TIME_CONFIG

    UBYTE *path = NULL;
    FILE *fp = NULL;
    JNI_RUN_TIME_CONFIG_OBJREF jni_run_time_config = NULLVAL;
    JNI_RUN_TIME_CONFIG temp_run_time_config = {0};
    UBYTE *search_str_ptr = NULL;
    UBYTE *temp_path = NULL;
    UBYTE temp_str[MAX_PATH_SIZE] = {0};
    UBYTE loop_counter = 0;
    UBYTE str_index=0;
    int ret_val = -1;

     jni_run_time_config = (JNI_RUN_TIME_CONFIG_OBJREF)NAT_GET_OBJREF(env, jObjRunTimeConfig);

     if(jni_run_time_config != NULLVAL)
     {
        temp_run_time_config.rebootFlag     =   NAT_GET_BOOLEAN(env, jni_run_time_config, rebootFlag);
        temp_run_time_config.suiteCount     =   NAT_GET_INT(env, jni_run_time_config, suiteCount);
        temp_run_time_config.testCaseCount  =   NAT_GET_INT(env, jni_run_time_config, testCaseCount);
        temp_run_time_config.sequenceCount  =   NAT_GET_INT(env, jni_run_time_config, sequenceCount);
        temp_run_time_config.prevState      =   NAT_GET_INT(env, jni_run_time_config, prevState);
        temp_run_time_config.sResult        =   NAT_GET_INT(env, jni_run_time_config, sResult);
        temp_run_time_config.fwLog          =   NAT_GET_INT(env, jni_run_time_config, fwLog);
        temp_run_time_config.interimLog     =   NAT_GET_INT(env, jni_run_time_config, interimLog);

        fp = fopen(RUNTIME_REBOOT_INI_FILE, "r");

        if(fp != NULL)
        {
            path = APIMalloc(MAX_PATH_SIZE * sizeof(UBYTE));
            temp_path = path;

            if (path !=  NULL)
            {
                while(fgets(path, MAX_PATH_SIZE, fp) != NULL)
                {
                    if ((search_str_ptr = strstr(path, "REBOOT_DONE=")) != NULL)
                    {
                        search_str_ptr += strlen("REBOOT_DONE=");
                        path = search_str_ptr;
                        if(path[0] == '1')
                        {
                            temp_run_time_config.rebootFlag = TRUE;
                        }
                        else
                        {
                            temp_run_time_config.rebootFlag = FALSE;
                        }
                    }
                    else if ((search_str_ptr = strstr(path, "SUITE_COUNT=")) != NULL)
                    {
                        search_str_ptr += strlen("SUITE_COUNT=");
                        path = search_str_ptr;
                        for (loop_counter = 0, str_index = 0; loop_counter < strlen(path); loop_counter++)
                        {
                            if ((path[loop_counter] >= '0') && (path[loop_counter] <= '9') )
                            {
                                temp_str[str_index] = path[loop_counter];
                                str_index++;
                            }
                        }
                        temp_run_time_config.suiteCount = aToi(temp_str, 0);
                        memset(temp_str, 0, sizeof(temp_str));
                    }
                    else if ((search_str_ptr = strstr(path, "TC_COUNT=")) != NULL)
                    {
                        search_str_ptr += strlen("TC_COUNT=");
                        path = search_str_ptr;
                        
                        for (loop_counter = 0, str_index = 0; loop_counter < strlen(path); loop_counter++)
                        {
                            if ((path[loop_counter] >= '0') && (path[loop_counter] <= '9') )
                            {
                                temp_str[str_index] = path[loop_counter];
                                str_index++;
                            }                           
                        }
                        temp_run_time_config.testCaseCount = aToi(temp_str, 0);
                        memset(temp_str, 0, sizeof(temp_str));
                    }
                    else if ((search_str_ptr = strstr(path, "SEQ_COUNT=")) != NULL)
                    {
                        search_str_ptr += strlen("SEQ_COUNT=");
                        path = search_str_ptr;
                        
                        for (loop_counter = 0, str_index = 0; loop_counter < strlen(path); loop_counter++)
                        {
                            if ((path[loop_counter] >= '0') && (path[loop_counter] <= '9') )
                            {
                                temp_str[str_index] = path[loop_counter];
                                str_index++;
                            }                           
                        }
                        temp_run_time_config.sequenceCount = aToi(temp_str, 0);
                        memset(temp_str, 0, sizeof(temp_str));
                    }
                    else if ((search_str_ptr = strstr(path, "PREV_STATE=")) != NULL)
                    {
                        search_str_ptr += strlen("PREV_STATE=");
                        path = search_str_ptr;
                        
                        for (loop_counter = 0, str_index = 0; loop_counter < strlen(path); loop_counter++)
                        {
                            if ((path[loop_counter] >= '0') && (path[loop_counter] <= '9') )
                            {
                                temp_str[str_index] = path[loop_counter];
                                str_index++;
                            }                       
                        }
                        temp_run_time_config.prevState = aToi(temp_str, 0);
                        memset(temp_str, 0, sizeof(temp_str));
                    }
                    else if ((search_str_ptr = strstr(path, "SEQ_RESULT=")) != NULL)
                    {
                        search_str_ptr += strlen("SEQ_RESULT=");
                        path = search_str_ptr;
                        
                        for (loop_counter = 0, str_index = 0; loop_counter < strlen(path); loop_counter++)
                        {
                            if ((path[loop_counter] >= '0') && (path[loop_counter] <= '9') )
                            {
                                temp_str[str_index] = path[loop_counter];
                                str_index++;
                            }                       
                        }
                        temp_run_time_config.sResult = aToi(temp_str, 0);
                        memset(temp_str, 0, sizeof(temp_str));
                    }
                    else if ((EOK == strstr_s((char *) path, (rsize_t) MAX_PATH_SIZE,
                                (const char *) "FW_LOG=", (rsize_t) MAX_FW_LOG_STR_LEN, &search_str_ptr))
                                    && (search_str_ptr != NULL))
                    {
                        search_str_ptr += strnlen_s("FW_LOG=", MAX_FW_LOG_STR_LEN);
                        path = search_str_ptr;
                        if(path[0] == '1')
                        {
                            temp_run_time_config.fwLog = TRUE;
                        }
                        else
                        {
                            temp_run_time_config.fwLog = FALSE;
                        }
                    }
                    else if ((EOK == strstr_s((char *) path, (rsize_t) MAX_PATH_SIZE,
                                (const char *) "INTERIM_LOG=", (rsize_t) MAX_INTERIM_LOG_STR_LEN, &search_str_ptr))
                                    && (search_str_ptr != NULL))
                    {
                        search_str_ptr += strnlen_s("INTERIM_LOG=", MAX_INTERIM_LOG_STR_LEN);
                        path = search_str_ptr;
                        if(path[0] == '1')
                        {
                            temp_run_time_config.interimLog = TRUE;
                        }
                        else
                        {
                            temp_run_time_config.interimLog = FALSE;
                        }
                    }
                    search_str_ptr = NULL;
                }
                APIFree(temp_path);
            }
            ret_val = fclose(fp);
        }
        else
        {
            printf("GK: error opening in file, %s\n", RUNTIME_REBOOT_INI_FILE);
            perror("ERROR: ");
        }
        jni_run_time_config = (JNI_RUN_TIME_CONFIG_OBJREF)NAT_GET_OBJREF(env, jObjRunTimeConfig);
        if(jni_run_time_config != NULL)
        {
            NAT_SET_INT(env, jni_run_time_config, suiteCount, temp_run_time_config.suiteCount);
            NAT_SET_INT(env, jni_run_time_config, testCaseCount, temp_run_time_config.testCaseCount);
            NAT_SET_INT(env, jni_run_time_config, sequenceCount, temp_run_time_config.sequenceCount);
            NAT_SET_BOOLEAN(env, jni_run_time_config, rebootFlag, temp_run_time_config.rebootFlag);
            NAT_SET_BOOLEAN(env, jni_run_time_config, prevState, temp_run_time_config.prevState);
            NAT_SET_INT(env, jni_run_time_config, sResult, temp_run_time_config.sResult);
            NAT_SET_INT(env, jni_run_time_config, fwLog, temp_run_time_config.fwLog);
            NAT_SET_INT(env, jni_run_time_config, interimLog, temp_run_time_config.interimLog);
        }
    }

 #endif /*DROID_RUN_TIMECONFIG*/
}

/**
 * Kheni: Function added for reboot handling in Droid to get 
 * suite vector params after reboot.
 */

NATEXPORT void NATCALL NATDROID_natGetVectorRunTimeConfig(NatEnv* env, jclass thisClass, jobject jObjRunTimeConfig)
{

 /* Applicable for only CDI boxes */
#ifdef DROID_RUN_TIME_CONFIG

    UBYTE *path = NULL;
    FILE *fp = NULL;
    JNI_RUN_TIME_CONFIG_OBJREF jni_run_time_config = NULLVAL;
    JNI_RUN_TIME_CONFIG temp_run_time_config = {0};
    UBYTE *search_str_ptr = NULL;
    UBYTE *temp_path = NULL;
    UBYTE temp_str[MAX_PATH_SIZE] = {0};
    UBYTE loop_counter = 0;
    UBYTE str_index=0;
    int ret_val = -1;

     jni_run_time_config = (JNI_RUN_TIME_CONFIG_OBJREF)NAT_GET_OBJREF(env, jObjRunTimeConfig);

     if(jni_run_time_config != NULLVAL)
     {
        temp_run_time_config.fPassCount =   NAT_GET_INT(env, jni_run_time_config, fPassCount);
        temp_run_time_config.fFailCount =   NAT_GET_INT(env, jni_run_time_config, fFailCount);
        temp_run_time_config.fErrorCount=   NAT_GET_INT(env, jni_run_time_config, fErrorCount);
        temp_run_time_config.pCount     =   NAT_GET_INT(env, jni_run_time_config, pCount);
        temp_run_time_config.fCount     =   NAT_GET_INT(env, jni_run_time_config, fCount);
        temp_run_time_config.eCount     =   NAT_GET_INT(env, jni_run_time_config, eCount);

        fp = fopen(RUNTIME_REBOOT_INI_FILE, "r");

        if(fp != NULL)
        {
            path = APIMalloc(MAX_PATH_SIZE * sizeof(UBYTE));
            temp_path = path;

            if (path !=  NULL)
            {
                while(fgets(path, MAX_PATH_SIZE, fp) != NULL)
                {
                    if ((search_str_ptr = strstr(path, "FINAL_PASS_COUNT=")) != NULL)
                    {
                        search_str_ptr += strlen("FINAL_PASS_COUNT=");
                        path = search_str_ptr;
                        
                        for (loop_counter = 0, str_index = 0; loop_counter < strlen(path); loop_counter++)
                        {
                            if ((path[loop_counter] >= '0') && (path[loop_counter] <= '9') )
                            {
                                temp_str[str_index] = path[loop_counter];
                                str_index++;
                            }                       
                        }
                        temp_run_time_config.fPassCount = aToi(temp_str, 0);
                        memset(temp_str, 0, sizeof(temp_str));
                    }
                    else if ((search_str_ptr = strstr(path, "FINAL_FAIL_COUNT=")) != NULL)
                    {
                        search_str_ptr += strlen("FINAL_FAIL_COUNT=");
                        path = search_str_ptr;
                        
                        for (loop_counter = 0, str_index = 0; loop_counter < strlen(path); loop_counter++)
                        {
                            if ((path[loop_counter] >= '0') && (path[loop_counter] <= '9') )
                            {
                                temp_str[str_index] = path[loop_counter];
                                str_index++;
                            }                       
                        }
                        temp_run_time_config.fFailCount = aToi(temp_str, 0);
                        memset(temp_str, 0, sizeof(temp_str));
                    }
                    else if ((search_str_ptr = strstr(path, "FINAL_ERROR_COUNT=")) != NULL)
                    {
                        search_str_ptr += strlen("FINAL_ERROR_COUNT=");
                        path = search_str_ptr;
                        
                        for (loop_counter = 0, str_index = 0; loop_counter < strlen(path); loop_counter++)
                        {
                            if ((path[loop_counter] >= '0') && (path[loop_counter] <= '9') )
                            {
                                temp_str[str_index] = path[loop_counter];
                                str_index++;
                            }                           
                        }
                        temp_run_time_config.fErrorCount = aToi(temp_str, 0);
                        memset(temp_str, 0, sizeof(temp_str));
                    }
                    else if ((search_str_ptr = strstr(path, "P_COUNT=")) != NULL)
                    {
                        search_str_ptr += strlen("P_COUNT=");
                        path = search_str_ptr;
                        
                        for (loop_counter = 0, str_index = 0; loop_counter < strlen(path); loop_counter++)
                        {
                            if ((path[loop_counter] >= '0') && (path[loop_counter] <= '9') )
                            {
                                temp_str[str_index] = path[loop_counter];
                                str_index++;
                            }                       
                        }
                        temp_run_time_config.pCount = aToi(temp_str, 0);
                        memset(temp_str, 0, sizeof(temp_str));
                    }
                    else if ((search_str_ptr = strstr(path, "F_COUNT=")) != NULL)
                    {
                        search_str_ptr += strlen("F_COUNT=");
                        path = search_str_ptr;
                        
                        for (loop_counter = 0, str_index = 0; loop_counter < strlen(path); loop_counter++)
                        {
                            if ((path[loop_counter] >= '0') && (path[loop_counter] <= '9') )
                            {
                                temp_str[str_index] = path[loop_counter];
                                str_index++;
                            }                       
                        }
                        temp_run_time_config.fCount = aToi(temp_str, 0);
                        memset(temp_str, 0, sizeof(temp_str));
                    }
                    else if ((search_str_ptr = strstr(path, "E_COUNT=")) != NULL)
                    {
                        search_str_ptr += strlen("E_COUNT=");
                        path = search_str_ptr;
                        
                        for (loop_counter = 0, str_index = 0; loop_counter < strlen(path); loop_counter++)
                        {
                            if ((path[loop_counter] >= '0') && (path[loop_counter] <= '9') )
                            {
                                temp_str[str_index] = path[loop_counter];
                                str_index++;
                            }                           
                        }
                        temp_run_time_config.eCount = aToi(temp_str, 0);
                        memset(temp_str, 0, sizeof(temp_str));
                    }
                    search_str_ptr = NULL;
                }
                APIFree(temp_path);
            }
            ret_val = fclose(fp);
        }
        else
        {
            printf("GK: error opening in file, %s\n", RUNTIME_REBOOT_INI_FILE);
            perror("ERROR: ");
        }
        jni_run_time_config = (JNI_RUN_TIME_CONFIG_OBJREF)NAT_GET_OBJREF(env, jObjRunTimeConfig);
        if(jni_run_time_config != NULL)
        {
            NAT_SET_INT(env, jni_run_time_config, fPassCount, temp_run_time_config.fPassCount);
            NAT_SET_INT(env, jni_run_time_config, fFailCount, temp_run_time_config.fFailCount);
            NAT_SET_INT(env, jni_run_time_config, fErrorCount, temp_run_time_config.fErrorCount);
            NAT_SET_INT(env, jni_run_time_config, pCount, temp_run_time_config.pCount);
            NAT_SET_INT(env, jni_run_time_config, fCount, temp_run_time_config.fCount);
            NAT_SET_INT(env, jni_run_time_config, eCount, temp_run_time_config.eCount);
        }
    }

 #endif /*DROID_RUN_TIMECONFIG*/
}

/**
 * Kheni: Function added for reboot handling in Droid 
 * This function actually creates new file to write
 * pre reboot conditions like number of test suites, test cases
 * already executed and other suite vector params
 * which will be read after reboot
 */

NATEXPORT void NATCALL NATDROID_natWriteRunTimeConfig(NatEnv* env, jclass thisClass, jobject jObjRunTimeConfig )
{

/* Applicable for only CDI boxes */
#ifdef DROID_RUN_TIME_CONFIG

 UBYTE *path = NULL;
 FILE *fp = NULL;
 JNI_RUN_TIME_CONFIG_OBJREF jni_run_time_config = NULLVAL;
 JNI_RUN_TIME_CONFIG temp_run_time_config = {0};
 UBYTE *search_str_ptr = NULL;
 UBYTE *temp_path = NULL;
 UBYTE temp_str[MAX_PATH_SIZE] = {0};
 UBYTE temp_str1[MAX_PATH_SIZE] = {0};
 UBYTE loop_counter = 0;
 int str_index=0;
 UBYTE num = 0;
 int ret = -1;
 int write_cnt = 0;
 char ch = '\0';

  jni_run_time_config = (JNI_RUN_TIME_CONFIG_OBJREF)NAT_GET_OBJREF(env, jObjRunTimeConfig);

  if(jni_run_time_config != NULLVAL)
  {
    temp_run_time_config.rebootFlag     =   NAT_GET_BOOLEAN(env, jni_run_time_config, rebootFlag);
    temp_run_time_config.suiteCount     =   NAT_GET_INT(env, jni_run_time_config, suiteCount);
    temp_run_time_config.testCaseCount  =   NAT_GET_INT(env, jni_run_time_config, testCaseCount);
    temp_run_time_config.sequenceCount  =   NAT_GET_INT(env, jni_run_time_config, sequenceCount);
    temp_run_time_config.fPassCount     =   NAT_GET_INT(env, jni_run_time_config, fPassCount);
    temp_run_time_config.fFailCount     =   NAT_GET_INT(env, jni_run_time_config, fFailCount);
    temp_run_time_config.fErrorCount    =   NAT_GET_INT(env, jni_run_time_config, fErrorCount);
    temp_run_time_config.pCount         =   NAT_GET_INT(env, jni_run_time_config, pCount);
    temp_run_time_config.fCount         =   NAT_GET_INT(env, jni_run_time_config, fCount);
    temp_run_time_config.eCount         =   NAT_GET_INT(env, jni_run_time_config, eCount);
    temp_run_time_config.prevState      =   NAT_GET_INT(env, jni_run_time_config, prevState);
    temp_run_time_config.sResult        =   NAT_GET_INT(env, jni_run_time_config, sResult);

    if(temp_run_time_config.rebootFlag)
    {
        ret = remove(RUNTIME_REBOOT_INI_FILE);
        printf("GK: natWriteRunTimeConfig1: remove returns - %d\n", ret);
        temp_run_time_config.rebootFlag = FALSE;
        NAT_SET_BOOLEAN(env, jni_run_time_config, rebootFlag, temp_run_time_config.rebootFlag);
    }
    else 
    {
        fp = fopen(RUNTIME_REBOOT_INI_FILE, "w+");
        if(fp != NULL)
        {
         path = APIMalloc(MAX_PATH_SIZE * sizeof(UBYTE));
         temp_path = path;

         if (path !=  NULL)
         {
             //Write REBOOT_DONE= with flag value to file
             if(temp_run_time_config.rebootFlag) 
             {
                memcpy(temp_str, "REBOOT_DONE=", strlen("REBOOT_DONE="));
                strncat(temp_str, "0", 1);
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             }
             else 
             {
                memcpy(temp_str, "REBOOT_DONE=", strlen("REBOOT_DONE="));
                strncat(temp_str, "1", 1);
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);                       
             }
             write_cnt = fwrite("\n", sizeof(char), 1, fp);
             write_cnt = 0;
             memset(temp_str, 0, sizeof(temp_str));
             
             //Write SUITE_COUNT= with suite skip cout value to file
             num = temp_run_time_config.suiteCount;
             str_index = covertIntegerToString(fp, num, temp_str1);
             
             if(str_index > 0) 
             {
                memcpy(temp_str, "SUITE_COUNT=", strlen("SUITE_COUNT="));
                strncat(temp_str, temp_str1, str_index);
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             } 
             else 
             {
                memcpy(temp_str, "SUITE_COUNT=0", strlen("SUITE_COUNT=0"));
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             }
             write_cnt = fwrite("\n", sizeof(char), 1, fp);
             write_cnt = 0;
             memset(temp_str, 0, sizeof(temp_str));
             memset(temp_str1, 0, sizeof(temp_str1));

             //Write TC_COUNT= with tc skip count value to file
             num = temp_run_time_config.testCaseCount;
             str_index = covertIntegerToString(fp, num, temp_str1);
             
             if(str_index > 0) 
             {
                memcpy(temp_str, "TC_COUNT=", strlen("TC_COUNT="));
                strncat(temp_str, temp_str1, str_index);
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             } 
             else 
             {
                memcpy(temp_str, "TC_COUNT=0", strlen("TC_COUNT=0"));
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             }
             write_cnt = fwrite("\n", sizeof(char), 1, fp);
             write_cnt = 0;
             memset(temp_str, 0, sizeof(temp_str));
             memset(temp_str1, 0, sizeof(temp_str1));

             //Write SEQ_COUNT= with sequence skip count value to file
             num = temp_run_time_config.sequenceCount;
             str_index = covertIntegerToString(fp, num, temp_str1);
             
             if(str_index > 0) 
             {
                memcpy(temp_str, "SEQ_COUNT=", strlen("SEQ_COUNT="));
                strncat(temp_str, temp_str1, str_index);
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
            } 
             else 
             {
                memcpy(temp_str, "SEQ_COUNT=0", strlen("SEQ_COUNT=0"));
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             }
             write_cnt = fwrite("\n", sizeof(char), 1, fp);
             write_cnt = 0;
             memset(temp_str, 0, sizeof(temp_str));
             memset(temp_str1, 0, sizeof(temp_str1));

             //Write FINAL_PASS_COUNT= with tc skip count value to file
             num = temp_run_time_config.fPassCount;
             str_index = covertIntegerToString(fp, num, temp_str1);
             
             if(str_index > 0) 
             {
                memcpy(temp_str, "FINAL_PASS_COUNT=", strlen("FINAL_PASS_COUNT="));
                strncat(temp_str, temp_str1, str_index);
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             } 
             else 
             {
                memcpy(temp_str, "FINAL_PASS_COUNT=0", strlen("FINAL_PASS_COUNT=0"));
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             }
             write_cnt = fwrite("\n", sizeof(char), 1, fp);
             write_cnt = 0;
             memset(temp_str, 0, sizeof(temp_str));
             memset(temp_str1, 0, sizeof(temp_str1));

             //Write FINAL_FAIL_COUNT= with tc skip count value to file
             num = temp_run_time_config.fFailCount;
             str_index = covertIntegerToString(fp, num, temp_str1);
             
             if(str_index > 0) 
             {
                memcpy(temp_str, "FINAL_FAIL_COUNT=", strlen("FINAL_FAIL_COUNT="));
                strncat(temp_str, temp_str1, str_index);
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             } 
             else 
             {
                memcpy(temp_str, "FINAL_FAIL_COUNT=0", strlen("FINAL_FAIL_COUNT=0"));
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             }
             write_cnt = fwrite("\n", sizeof(char), 1, fp);
             write_cnt = 0;
             memset(temp_str, 0, sizeof(temp_str));
             memset(temp_str1, 0, sizeof(temp_str1));

             //Write FINAL_ERROR_COUNT= with tc skip count value to file
             num = temp_run_time_config.fErrorCount;
             str_index = covertIntegerToString(fp, num, temp_str1);
             
             if(str_index > 0) 
             {
                memcpy(temp_str, "FINAL_ERROR_COUNT=", strlen("FINAL_ERROR_COUNT="));
                strncat(temp_str, temp_str1, str_index);
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             } 
             else 
             {
                memcpy(temp_str, "FINAL_ERROR_COUNT=0", strlen("FINAL_ERROR_COUNT=0"));
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             }
             write_cnt = fwrite("\n", sizeof(char), 1, fp);
             write_cnt = 0;
             memset(temp_str, 0, sizeof(temp_str));
             memset(temp_str1, 0, sizeof(temp_str1));

             //Write P_COUNT= with tc skip count value to file
             num = temp_run_time_config.pCount;
             str_index = covertIntegerToString(fp, num, temp_str1);
             
             if(str_index > 0) 
             {
                memcpy(temp_str, "P_COUNT=", strlen("P_COUNT="));
                strncat(temp_str, temp_str1, str_index);
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             } 
             else 
             {
                memcpy(temp_str, "P_COUNT=0", strlen("P_COUNT=0"));
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             }
             write_cnt = fwrite("\n", sizeof(char), 1, fp);
             write_cnt = 0;
             memset(temp_str, 0, sizeof(temp_str));
             memset(temp_str1, 0, sizeof(temp_str1));

             //Write F_COUNT= with tc skip count value to file
             num = temp_run_time_config.fCount;
             str_index = covertIntegerToString(fp, num, temp_str1);
             
             if(str_index > 0) 
             {
                memcpy(temp_str, "F_COUNT=", strlen("F_COUNT="));
                strncat(temp_str, temp_str1, str_index);
				write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             } 
             else 
             {
                memcpy(temp_str, "F_COUNT=0", strlen("F_COUNT=0"));
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             }
             write_cnt = fwrite("\n", sizeof(char), 1, fp);
             write_cnt = 0;
             memset(temp_str, 0, sizeof(temp_str));
             memset(temp_str1, 0, sizeof(temp_str1));

             //Write E_COUNT= with tc skip count value to file
             num = temp_run_time_config.eCount;
             str_index = covertIntegerToString(fp, num, temp_str1);
             
             if(str_index > 0) 
             {
                memcpy(temp_str, "E_COUNT=", strlen("E_COUNT="));
                strncat(temp_str, temp_str1, str_index);
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             } 
             else 
             {
                memcpy(temp_str, "E_COUNT=0", strlen("E_COUNT=0"));
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             }
             write_cnt = fwrite("\n", sizeof(char), 1, fp);
             write_cnt = 0;
             memset(temp_str, 0, sizeof(temp_str));
             memset(temp_str1, 0, sizeof(temp_str1));

             //Write PREV_STATE= with previous state to file
             num = temp_run_time_config.prevState;
             str_index = covertIntegerToString(fp, num, temp_str1);
             
             if(str_index > 0) 
             {
                memcpy(temp_str, "PREV_STATE=", strlen("PREV_STATE="));
                strncat(temp_str, temp_str1, str_index);
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             } 
             else 
             {
                memcpy(temp_str, "PREV_STATE=0", strlen("PREV_STATE=0"));
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             }
             write_cnt = fwrite("\n", sizeof(char), 1, fp);
             write_cnt = 0;
             memset(temp_str, 0, sizeof(temp_str));
             memset(temp_str1, 0, sizeof(temp_str1));

             //Write SEQ_RESULT= with flag value to file
             num = temp_run_time_config.sResult;
             str_index = covertIntegerToString(fp, num, temp_str1);
             
             if(str_index > 0) 
             {
                memcpy(temp_str, "SEQ_RESULT=", strlen("SEQ_RESULT="));
                strncat(temp_str, temp_str1, str_index);
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             } 
             else 
             {
                memcpy(temp_str, "SEQ_RESULT=0", strlen("SEQ_RESULT=0"));
                write_cnt = fwrite(temp_str, sizeof(char), strlen(temp_str), fp);
             }
             write_cnt = fwrite("\n", sizeof(char), 1, fp);
             write_cnt = 0;
             memset(temp_str, 0, sizeof(temp_str));
             memset(temp_str1, 0, sizeof(temp_str1));

             APIFree(temp_path);
         }
         fflush(fp);
         sync();
         ret = fclose(fp);
		 
         //Uninitialize droid log messenger
         APIDroidLogMessenger_UnInit(STREAM_FILE);
     }
     else 
     {
        printf( "Value of errno: %d\n", errno );
        perror("Erro in fopen: ");
     }
    }
 }

#endif /*DROID_RUN_TIMECONFIG*/

}
NATEXPORT void NATCALL NATDROID_natLog(NatEnv* env, jclass thisClass, jint stream, jstring msg )
{

    UBYTE CMsg[512] =  {0};
    JavaStringToCUBYTEArray(env, msg, CMsg, 512);
    APIDroidLogMessenger_Log(stream, CMsg);
}

//Changes for reboot handling
//Coversion of ASCII to Integer
static jint aToi ( char *linePtr, jint initialOffset )
{
    jint num = 0;
    jbyte c;

    jbyte *aData = linePtr;
    c = *aData;

    if ( c == '-' ) {
        aData++;
        initialOffset++;
    }
    while ((*aData >= '0') && (*aData <= '9') && initialOffset < sizeof(linePtr)) {
        num *= 10;
        num = (num + *aData - '0');
        aData++;
        initialOffset++;
    }
    return (c == '-' ? -num: num);
}

//Conversion from integer to string
static int covertIntegerToString(FILE *fp, int num, UBYTE *temp_str1)
{
    int str_index = 0;
    int str_index1 = 0;
    int digit = 0;
    char ch = '\0';
    UBYTE temp_str[MAX_PATH_SIZE] = {0};

    ch = '\0'; 
    while(num) {
        digit = num % 10;
        temp_str[str_index] = digit + '0';
        num = num / 10;
        str_index++;
    }
    str_index--;
    //Loop to initialize string in correct order
    while(str_index >= 0) {
        temp_str1[str_index1] = temp_str[str_index];
        str_index--;
        str_index1++;
    }
    return str_index1;
}

NATEXPORT jstring NATCALL NATDROID_natGetEnvValue(_in_ NatEnv *env,_in_ jclass thisClass,_in_ jstring jname)
{

    jstring result = NULL;
    jchar *chars_u16 = NULL;
    USHORT len = 0;
    char name[MAX_ENV_NAME_LENGTH] = {0};
    int idx = 0;

    chars_u16 = NAT_GET_STRING_CHARS(env,jname);
    EPGE_DBG(("NATDROID_natGetEnvValue --chars_u16:%s",chars_u16));

    len = (USHORT)NAT_GET_STRING_LEN(env,jname);

    EPGE_DBG(("NATDROID_natGetEnvValue --len:%u",len));
    for (idx = 0; idx < len && idx < MAX_ENV_NAME_LENGTH; idx++) {
        name[idx] = (char)chars_u16[idx];
    }
    name[idx] = '\0';
    const char * value = getEnvValue((const char *)name);
    EPGE_DBG(("NATDROID_natGetEnvValue --value:%s",value));

    if (value != NULL)
        result = NAT_NEW_STRING(env, value, strlen((char *)value));
    else
        result = NULL;

    EPGE_DBG(("NATDROID_natGetEnvValue --result:%p",result));

    NAT_RELEASE_STRING_CHARS (env,jname,chars_u16);
    return result;
}


const char * getEnvValue(const char* test_name)
{
    const char * value = getenv(test_name);
    if (value != NULL) {
        EPGE_DBG(("getEnvValue testname: value:[%s] ,[%s]", test_name, value));
    } else {
        EPGE_DBG(("getEnvValue testname: [%s] not set", test_name));
    }

    return value;
}


