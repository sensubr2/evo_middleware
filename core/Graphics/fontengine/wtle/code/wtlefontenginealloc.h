
//#define ENABLE_LOCAL_WTLE_FONT_ENGINE_MEMORY_PROFILING
#ifdef ENABLE_LOCAL_WTLE_FONT_ENGINE_MEMORY_PROFILING
#define WTLE_IF_MAX_NUMBER_OF_MEMORY_SIZES 200
#define WTLE_IF_MAX_NUMBER_OF_ENTRIES_PER_MEMORY_SIZE 200
#define WTLE_IF_MAX_FUNCTION_NAME_LENGTH 50 /* characters */
#define WTLE_IF_INVALID_SLOT_INDEX -1
#define WTLE_IF_ADD_ENTRY_TO_PROFILING(x) addToProfiling(size, funcName, (unsigned int)x);
#define WTLE_IF_REMOVE_ENTRY_FROM_PROFILING(x) removeFromProfiling(funcName, (unsigned int)x);
#define WTLE_MEM_MONITOR_START_MARKER() WTLE_MEMORY_PROFILING_markAndResetTheBackupOfFontProfilingData(__FUNCTION__, __LINE__);
#define WTLE_MEM_MONITOR_END_MARKER(tag) WTLE_MEMORY_PROFILING_checkMemoryLeak(__FUNCTION__, __LINE__, tag);
#define WTLE_MEM_MONITOR_END_MARKER_NO_TAG() WTLE_MEMORY_PROFILING_checkMemoryLeak(__FUNCTION__, __LINE__, NULL);
typedef struct _fontMemStatAddressNFuncName{
    unsigned int address;
    unsigned char functionName[WTLE_IF_MAX_FUNCTION_NAME_LENGTH];
}FontMemStatAddressNFuncName;
typedef struct _fontmemoryProfile{
    unsigned int memorySize;
    unsigned int count;
    unsigned int prevCount;
    FontMemStatAddressNFuncName memoryStats[WTLE_IF_MAX_NUMBER_OF_ENTRIES_PER_MEMORY_SIZE];
}FontMemoryProfile;
void WTLE_MEMORY_PROFILING_resetTheBackupOfFontProfilingData(void);
void WTLE_MEMORY_PROFILING_markAndResetTheBackupOfFontProfilingData(char *funcName, unsigned int lineNumber);
void WTLE_MEMORY_PROFILING_checkMemoryLeak(char *funcName, unsigned int lineNumber, unsigned short* tag);
void WTLE_MEMORY_PROFILING_printFontEngineMemoryProfilingData(char *fname);
void WTLE_Client_Free(void *ptr, char*funcName);
void* WTLE_Client_Malloc(unsigned int size, char*funcName);
void* WTLE_Client_Realloc(void *ptr, unsigned int size, char*funcName);
void* WTLE_Client_Calloc(unsigned int size, unsigned count, char*funcName);
#define WTLE_CLIENT_MALLOC(a) WTLE_Client_Malloc(a, (char*)__func__)
#else
#define WTLE_IF_ADD_ENTRY_TO_PROFILING(x)
#define WTLE_IF_REMOVE_ENTRY_FROM_PROFILING(x)
#define WTLE_MEM_MONITOR_START_MARKER()
#define WTLE_MEM_MONITOR_END_MARKER(tag)
#define WTLE_MEM_MONITOR_END_MARKER_NO_TAG()
void WTLE_Client_Free(void *ptr);
void* WTLE_Client_Malloc(unsigned int size);
void* WTLE_Client_Realloc(void *ptr, unsigned int size);
void* WTLE_Client_Calloc(unsigned int size, unsigned count);
#define WTLE_CLIENT_MALLOC(a) WTLE_Client_Malloc(a)
#endif /*ENABLE_LOCAL_WTLE_FONT_ENGINE_MEMORY_PROFILING*/

