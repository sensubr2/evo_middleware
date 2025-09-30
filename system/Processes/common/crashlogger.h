/*
 * Copyright Synamedia, All rights reserved
 */
#ifndef _CRASHLOGGER_H_
#define _CRASHLOGGER_H_

//Path to store logs , can be hdd or flash
#ifndef PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH
#define PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH "/mnt/flash/crashinfo.txt"
#endif

// Max file size to be stored
// Max no. of processes (10) * 6K frame size per process + 4K for additional data (e.g. crashProcessId)
#ifndef PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_MAX_SIZE_IN_BYTES
#define PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_MAX_SIZE_IN_BYTES (64*1024)
#endif

#ifndef PLATFORM_ANALYTICS_LOGGER_DCTAP_CRASH_TEXT_PATH
#define PLATFORM_ANALYTICS_LOGGER_DCTAP_CRASH_TEXT_PATH "/tmp/ram/dctap_crash.txt"
#endif

// Max no of addresses to be stored
#ifndef PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_MAX_NO_OF_FRAMES
#define PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_MAX_NO_OF_FRAMES (10)
#endif

// This is the Path to store deviceContext Info set by QML,
// and this data is used by the signal handler of the crashed processes.
// e.g. {"screen":"guide","deviceState":"NORMAL"}
#ifndef PLATFORM_ANALYTICS_LOGGER_DEVICE_CONTEXT_PATH
#define PLATFORM_ANALYTICS_LOGGER_DEVICE_CONTEXT_PATH "/tmp/ram/deviceContext.txt"
#endif

// Max file size for storing deviceContext Info
#ifndef PLATFORM_ANALYTICS_LOGGER_DEVICE_CONTEXT_MAX_SIZE_IN_BYTES
#define PLATFORM_ANALYTICS_LOGGER_DEVICE_CONTEXT_MAX_SIZE_IN_BYTES (2*1024)
#endif

// Single stack frame string size
#define BACKTRACE_FRAMES_MAX_STRING_SIZE (4*1024)

// Max address buffer size for hexadecimal to string conversion
// 8 * sizeof( input int ) + 1 and 1 for sign
#define ADDRESS_MAX_BUFF_SIZE (66)

// per process delimiter for crashinfo.txt parser
#define BACKTRACE_FRAME_STRING_START_DELIMITER "|^|"

// intra-process delimiter for crashinfo.txt parser
#define BACKTRACE_FRAME_STRING_END_DELIMITER "|v|"

#define BUFFER_SIZE             4096
#define MEM_INFO_BUF_SIZE       64
#define NUM_OF_TRACES_MEMINFO   5
#define PATHNAME_SIZE           256
#define PERM_STRING_BUFFER      5

/*Enum to hold the process pseudo pid*/
typedef enum _PSEUDO_PID
{
    VERIFIER = 1,
    MW,
    NSCLIENT,
    CMAF_APP,
    CMAF_LAUNCHER_APP_SEQ_SERVICE,
    CMAF_LAUNCHER_SDLM_SERVICE,
    CMAF_LAUNCHER_BRIDGE_AGENT,
    CMAF_LAUNCHER_LOGGING_SERVICE,
    CMAF_LAUNCHER_EVOJVM_CONTAINER,
    CMAF_LAUNCHER_EPG_APP,
    DCTAP
}PSEUDO_PID;

/*Structure to hold information about the crash to be dumped in the persistent
 storage */
typedef struct __attribute__((__packed__)) _crashInfo
{
    PSEUDO_PID pPid;
    time_t timeInSeconds;
    int signal;
    int isReported;
    char stackFrames[BACKTRACE_FRAMES_MAX_STRING_SIZE];
    char deviceContext[PLATFORM_ANALYTICS_LOGGER_DEVICE_CONTEXT_MAX_SIZE_IN_BYTES];
} crashInfo;

#ifdef __cplusplus
extern "C" {
#endif

#ifdef ENABLE_BACKTRACE
void getBackTrace(crashInfo *data, void *callerAddress);
#endif

char* stringConcat(char* destPtr, const char* srcPtr);
char* convertHexadecimalAddressToString(size_t hexValue, char *addressStr);
size_t getStringLength(char* string);
void InstallSignal(PSEUDO_PID pPID);

#ifdef __cplusplus
}
#endif

#endif
