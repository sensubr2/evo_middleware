#ifndef _WKMUTEX_H_
#define _WKMUTEX_H_

#ifdef __cplusplus
extern          "C" {
#endif

typedef enum {
    ModuleIdGlobal,
    ModuleIdMedia,
    ModuleIdMax
} ModuleId;

typedef struct _MutexData
{
    pthread_mutex_t     mutex;
    pthread_mutexattr_t attr;
} MutexData;

#define GLOBAL_MODULE_LOCK      WKMUTEX_MutexLock(ModuleIdGlobal)
#define GLOBAL_MODULE_UNLOCK    WKMUTEX_MutexUnlock(ModuleIdGlobal)

#define MEDIA_MODULE_LOCK       WKMUTEX_MutexLock(ModuleIdMedia)
#define MEDIA_MODULE_UNLOCK     WKMUTEX_MutexUnlock(ModuleIdMedia)


void WKMUTEX_MutexInit(void);
void WKMUTEX_MutexDeinit(void);
int WKMUTEX_MutexLock(ModuleId moduleId);
int WKMUTEX_MutexUnlock(ModuleId moduleId);

#ifdef __cplusplus
}
#endif

#endif

