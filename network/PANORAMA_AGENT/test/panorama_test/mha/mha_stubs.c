#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <pthread.h>
#include <time.h>

void *MhwMemAllocStatic(unsigned int size){return malloc(size);}
void *MhwMemReallocStatic(void *ptr, unsigned int askedSize){return realloc(ptr,askedSize);}
int MhwMemFreeStatic(void *ptr){ free(ptr); return 0;}
//void * MhwMemAllocStaticAlign(unsigned int size, unsigned int align){return malloc(size);}
void *MhwMemCAllocStatic(unsigned int nbElem, unsigned int elemSize){return calloc(nbElem, elemSize);}
//extern char *MhwMemStrdupStatic(const char *s){return strdup(s);}
// extern char *MhwMemStrndupStatic(const char *s, unsigned int n){return strndup(s
void mhap_sleep(int sec){
    sleep(sec);
}

void mhap_printf(const char *fmt, ...)
{
    va_list args;
    va_start (args, fmt);
    vprintf (fmt, args);
    va_end (args);
}

mhap_thread_create(const char* name, int prio, void *(*start_routine)(void*), void *arg)
{
    pthread_t threadID;
    return pthread_create(&threadID, NULL, start_routine, arg);
}

void MhwClockGmtime(time_t *timeSecond, struct tm *timeTM)
{
    *timeSecond = time(NULL);
    if(timeTM){
	gmtime_r(*timeSecond, timeTM);
    }
}

static int holdPortMapping = 0;

void STUBS_HoldPortMapping(void){
    holdPortMapping = 1;
}

/**************************************************************************************/
void STUBS_ResumePortMapping(int port)
{
    holdPortMapping = 0;
}

