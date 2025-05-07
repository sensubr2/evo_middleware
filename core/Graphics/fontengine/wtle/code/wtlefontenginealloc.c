
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "api_cmm.h"
#include "wtlefontenginealloc.h"
#if 0
#define DBG_WTLE(x) printf x
#else
#define DBG_WTLE(x)
#endif
/***********************************************************************************/
extern void *GUIMalloc( size_t size );
extern void *GUIRealloc( void *memblock, size_t size );
extern void GUIFree( void *memblock );
#ifdef ENABLE_LOCAL_MONOTYPE_FONT_ENGINE_MEMORY_PROFILING
/***************************** START OF MEMORY PROFILING CODE***************************/
/* To enable profiling, define ENABLE_LOCAL_MONOTYPE_FONT_ENGINE_MEMORY_PROFILING in monotypefontenginealloc.h*/
#define DBG_WTLE(x) printf x
/*************************      Local Global Variables         *************************/
static unsigned int f_totalMemoryUsed = 0;
static FontMemoryProfile f_fontMemoryProfiling[WTLE_IF_MAX_NUMBER_OF_MEMORY_SIZES ] = {0};
static unsigned char f_startMarkerFunctionName[WTLE_IF_MAX_FUNCTION_NAME_LENGTH];
static unsigned int f_startMarkerLineNumber = 0;
static unsigned char f_endMarkerFunctionName[WTLE_IF_MAX_FUNCTION_NAME_LENGTH];
static unsigned int f_endMarkerLineNumber = 0;
/************************      Internal function declarations     **********************/
static void resetTheBackupOfFontProfilingData(void);
static void printChar16(unsigned short int *string);
static void removeFromProfiling(char* funcName, unsigned int address);
static void addToProfiling(unsigned int  memorySize, char* funcName, unsigned int address);
/****************************************************************************/
void WTLE_MEMORY_PROFILING_markAndResetTheBackupOfFontProfilingData(char *funcName, unsigned int lineNumber)
{
    strncpy(f_startMarkerFunctionName, funcName, WTLE_IF_MAX_FUNCTION_NAME_LENGTH-1);
    f_startMarkerLineNumber = lineNumber;
    resetTheBackupOfFontProfilingData();
}
void WTLE_MEMORY_PROFILING_checkMemoryLeak(char *funcName, unsigned int lineNumber, unsigned short int* tag)
{
    int i = 0, memoryLeakIndex = 0, memoryFreeIndex = 0;
    int ismemoryLeakFound = 0, tempFlag = 1;
    unsigned int totalmemory = 0;
    strncpy(f_endMarkerFunctionName, funcName, WTLE_IF_MAX_FUNCTION_NAME_LENGTH-1);
    DBG_WTLE(("\nWTLE_MEMORY_PROFILING_checkMemoryLeak() :: start\n"));
    f_endMarkerLineNumber = lineNumber;
    for(i = 0; i < WTLE_IF_MAX_NUMBER_OF_MEMORY_SIZES ; i++)
    {
        int currentValue = f_fontMemoryProfiling[i].count;
        int previousValue = f_fontMemoryProfiling[i].prevCount;
        if(currentValue != previousValue)/*founf memory leak*/
        {
            int memoryLeackCount = currentValue - previousValue;
            ismemoryLeakFound = 1;
            if(tempFlag == 1)
            {
                tempFlag = 0;
                printChar16(tag);
                DBG_WTLE(("\nWTLE_MEMORY_PROFILING_checkMemoryLeak(): betWeen %s() at line %d and %s() at line %d\n\n", f_startMarkerFunctionName,
                                                                                                                                            f_startMarkerLineNumber,
                                                                                                                                            f_endMarkerFunctionName,
                                                                                                                                            f_endMarkerLineNumber));
                DBG_WTLE(("\t    memory = block  x  count"));
            }
            if(memoryLeackCount > 0)
            {
                memoryLeakIndex++;
                DBG_WTLE(("\nmem leak %2d: %5d = %5d  x %3d", memoryLeakIndex,
                                                        f_fontMemoryProfiling[i].memorySize * memoryLeackCount,
                                                        f_fontMemoryProfiling[i].memorySize ,
                                                        memoryLeackCount));
                totalmemory += f_fontMemoryProfiling[i].memorySize * memoryLeackCount;
            }
            else if(memoryLeackCount < 0)
            {
                memoryFreeIndex++;
                DBG_WTLE(("\n\t\t\t\t\t\tmem free %2d: %5d = %5d x %3d", memoryFreeIndex,
                                                        f_fontMemoryProfiling[i].memorySize * memoryLeackCount * -1,
                                                        f_fontMemoryProfiling[i].memorySize ,
                                                        memoryLeackCount * -1));
            }
        }
    }
    resetTheBackupOfFontProfilingData();
    if(ismemoryLeakFound)
    {
        DBG_WTLE(("\n\n TotalmemoryLeak = %d bytes   %.1f KB\n", totalmemory, totalmemory/1024.0));
        DBG_WTLE(("\n\n TotalMemoryUsedSinceBootup = %d bytes   %.1f KB\n", f_totalMemoryUsed, f_totalMemoryUsed/1024.0));
        DBG_WTLE(("\n***************************************************\n"));
    }
}
void WTLE_MEMORY_PROFILING_printFontEngineMemoryProfilingData(char* funcName)
{
    int i = 0, j = 0;
    int index = 0;
    unsigned int totalMemory = 0;
    DBG_WTLE(("\nWTLE_MEMORY_PROFILING_printFontEngineMemoryProfilingData(): from -> %s\n",funcName));
    for(i = 0, index = 0;i < WTLE_IF_MAX_NUMBER_OF_MEMORY_SIZES ;i++)
    {
        if(f_fontMemoryProfiling[i].memorySize != 0)/*valid memory size*/
        {
            index++;
            DBG_WTLE(("\n .%3d. memory size %d, count %d", index, f_fontMemoryProfiling[i].memorySize, f_fontMemoryProfiling[i].count));
            totalMemory += f_fontMemoryProfiling[i].memorySize * f_fontMemoryProfiling[i].count;
            /*Follwoing tells from which function memory leal has happened*/
            /* since the logs are more, based on the neccesity enable this
            for(j=0; j< WTLE_IF_MAX_NUMBER_OF_ENTRIES_PER_MEMORY_SIZE; j++)
                DBG_WTLE(("\n \t address 0X%X funcName %s", f_fontMemoryProfiling[i].memoryStats[j].address, f_fontMemoryProfiling[i].memoryStats[j].functionName));
                */
        }
    }
    DBG_WTLE(("\n\ntotalMemory = %d bytes     %.1f KB\n\n************************************\n", totalMemory, totalMemory/1024.0));
    DBG_WTLE(("\n\ntotalMemoryUsedSinceBootup = %.1f KB      %.1f MB\n\n************************************\n", f_totalMemoryUsed/1024.0, f_totalMemoryUsed/(1024.0*1024)));
}
static void resetTheBackupOfFontProfilingData(void)
{
    int i = 0;
    for(i = 0; i < WTLE_IF_MAX_NUMBER_OF_MEMORY_SIZES ; i++)
    {
        if(f_fontMemoryProfiling[i].prevCount != 0)/*reset all previous data*/
        {
            f_fontMemoryProfiling[i].prevCount = 0;
        }
    }

    for(i = 0; i < WTLE_IF_MAX_NUMBER_OF_MEMORY_SIZES ; i++)
    {
        if(f_fontMemoryProfiling[i].count != 0)/*copy current data into previous*/
        {
            f_fontMemoryProfiling[i].prevCount = f_fontMemoryProfiling[i].count;
        }
    }
}
static void addToProfiling(unsigned int  memorySize, char* funcName, unsigned int address)
{
    int i = 0, j = 0;
    int emptyProfilingSlotIndex = WTLE_IF_INVALID_SLOT_INDEX;
    int areMemoryStatsUpdated = 0, isMemorySlotFound = 0;
    for(i = 0; i < WTLE_IF_MAX_NUMBER_OF_MEMORY_SIZES ; i++)
    {
        if(f_fontMemoryProfiling[i].memorySize == 0)
        {
            emptyProfilingSlotIndex = i;
        }
        else
        {
            if(memorySize == f_fontMemoryProfiling[i].memorySize)/*Matched memory size*/
            {
                f_fontMemoryProfiling[i].count++;
                isMemorySlotFound = 1;
                for(j=0;j<WTLE_IF_MAX_NUMBER_OF_ENTRIES_PER_MEMORY_SIZE;j++)
                {
                    if(f_fontMemoryProfiling[i].memoryStats[j].address == 0)/*found empty slot*/
                    {
                        f_fontMemoryProfiling[i].memoryStats[j].address = address;
                        strncpy(f_fontMemoryProfiling[i].memoryStats[j].functionName, funcName, WTLE_IF_MAX_FUNCTION_NAME_LENGTH-1);
                        areMemoryStatsUpdated = 1;
                        f_totalMemoryUsed+=f_fontMemoryProfiling[i].memorySize;
                        break;
                    }
                }
            }
        }
        if(areMemoryStatsUpdated == 1) break;
        else if(emptyProfilingSlotIndex != WTLE_IF_INVALID_SLOT_INDEX && isMemorySlotFound == 0)/*Adding new entry of new memory size*/
        {
            f_fontMemoryProfiling[emptyProfilingSlotIndex].count = 1;
            f_fontMemoryProfiling[emptyProfilingSlotIndex].memorySize = memorySize;
            f_fontMemoryProfiling[emptyProfilingSlotIndex].memoryStats[0].address = address;
            strncpy(f_fontMemoryProfiling[emptyProfilingSlotIndex].memoryStats[0].functionName, funcName, WTLE_IF_MAX_FUNCTION_NAME_LENGTH-1);
            f_totalMemoryUsed+=f_fontMemoryProfiling[i].memorySize;
            break;
        }
    }
}
static void removeFromProfiling( char* funcName, unsigned int address)
{
    int i = 0, j = 0, isSlotRemoved = 0;
    for(i = 0; i < WTLE_IF_MAX_NUMBER_OF_MEMORY_SIZES ; i++)
    {
        if(f_fontMemoryProfiling[i].count != 0)/*valid memory size*/
        {
            int statsCount = f_fontMemoryProfiling[i].count;
            for(j=0;j<WTLE_IF_MAX_NUMBER_OF_ENTRIES_PER_MEMORY_SIZE && statsCount;j++)
            {
                if(f_fontMemoryProfiling[i].memoryStats[j].address)
                {
                    statsCount--;
                    if(f_fontMemoryProfiling[i].memoryStats[j].address == address)/*found memory stats slot*/
                    {
                        f_fontMemoryProfiling[i].count--;
                        f_fontMemoryProfiling[i].memoryStats[j].address = 0;
                        f_totalMemoryUsed-=f_fontMemoryProfiling[i].memorySize;
                        memset(f_fontMemoryProfiling[i].memoryStats[j].functionName, 0, sizeof(f_fontMemoryProfiling[i].memoryStats[j].functionName));
                        if(f_fontMemoryProfiling[i].count == 0)
                        {
                            f_fontMemoryProfiling[i].memorySize = 0;
                            memset(f_fontMemoryProfiling[i].memoryStats, 0, sizeof(f_fontMemoryProfiling[i].memoryStats));
                        }
                        isSlotRemoved = 1;
                        break;
                    }
                }
            }
            if(isSlotRemoved)
                break;
        }
    }
}
#define PRINT_STRING_16_IN_CHAR
static void printChar16(unsigned short int *string)
{
    int i = 0;
    if(string == NULL) return;
#ifdef PRINT_STRING_16_IN_CHAR
    DBG_WTLE(("\nprintChar16(): string = "));
    for (;string[i]; i++)
    {
        char ch = string[i] & 0xFF;
        DBG_WTLE(("%c", ch));
    }
#endif/*PRINT_STRING_16_IN_CHAR*/
#ifdef PRINT_STRING_16_IN_UNICODE
    DBG_WTLE(("\n\t\tUNICODE = "));
    for (i=0;string[i]; i++)
    {
        DBG_WTLE(("ox%X  ", string[i]));
    }
#endif/*PRINT_STRING_16_IN_UNICODE*/
}

void WTLE_Client_Free(void *ptr, char*funcName)
{
    WTLE_IF_REMOVE_ENTRY_FROM_PROFILING(ptr);
    DBG_WTLE(("WTLE_Client_Free(): address 0X%X, funcName: %s\n", ptr, funcName));
    GUIFree(ptr);
}
void* WTLE_Client_Malloc(unsigned int size, char*funcName)
{
    void* ptr = GUIMalloc(size);
    DBG_WTLE(("WTLE_Client_Malloc(): address 0X%X, size %d, funcName: %s\n", ptr, size, funcName));
    WTLE_IF_ADD_ENTRY_TO_PROFILING(ptr);
    return ptr;
}
void* WTLE_Client_Calloc(unsigned int size, unsigned count, char*funcName)
{
    void* ptr = GUIMalloc(size * count);
    memset(ptr, 0 , size * count);
    DBG_WTLE(("WTLE_Client_Calloc(): address 0X%X, size %d, funcName: %s\n", ptr, size, funcName));
    WTLE_IF_ADD_ENTRY_TO_PROFILING(ptr);
    return ptr;
}
void* WTLE_Client_Realloc(void *ptr, unsigned int size, char*funcName)
{
    void* nptr = GUIRealloc(ptr, size);
    DBG_WTLE(("WTLE_Client_Realloc(): address 0X%X, size %d, funcName: %s\n", ptr, size, funcName));
    WTLE_IF_REMOVE_ENTRY_FROM_PROFILING(ptr)
    WTLE_IF_ADD_ENTRY_TO_PROFILING(nptr);
    return nptr;
}
/***************************** END OF MEMORY PROFILING CODE***************************/
#else
void WTLE_Client_Free(void *ptr)
{
    DBG_WTLE(("WTLE_Client_Free(): address 0X%X\n", ptr));
    GUIFree(ptr);
}
void* WTLE_Client_Malloc(unsigned int size)
{
    void* ptr = GUIMalloc(size);
    DBG_WTLE(("WTLE_Client_Malloc(): address 0X%X, size %d\n", ptr, size));
    return ptr;
}
void* WTLE_Client_Calloc(unsigned int size, unsigned count)
{
    void* ptr = GUIMalloc(size * count);
    memset(ptr, 0 , size * count);
    DBG_WTLE(("WTLE_Client_Calloc(): address 0X%X, size %d\n", ptr, size));
    return ptr;
}
void* WTLE_Client_Realloc(void *ptr, unsigned int size)
{
    void* nptr = GUIRealloc(ptr, size);
    DBG_WTLE(("WTLE_Client_Realloc(): address 0X%X, size %d\n", ptr, size));
    return nptr;
}
#endif  /*ENABLE_LOCAL_MONOTYPE_FONT_ENGINE_MEMORY_PROFILING*/

