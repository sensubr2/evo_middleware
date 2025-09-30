#ifndef __MEMMAN_MEMWATCH_FAKE_H_
#define __MEMMAN_MEMWATCH_FAKE_H_

int   fakeMEMMAN_API_MemoryInit(void);
void* fakeMEMMAN_API_AllocStatic(size_t size, const char* file, int line);
void* fakeMEMMAN_API_CallocStatic(size_t nelem, size_t elsize,
                                  const char* file, int line);
void* fakeMEMMAN_API_ReallocStatic(void *p, size_t size,
                                   const char* file, int line);
int   fakeMEMMAN_API_FreeStatic(void *p, const char* file, int line);

int   fakeMEMMAN_API_MemoryPoolCreateP(void** pPool);
void* fakeMEMMAN_API_AllocStaticP(void* pool, size_t size,
                                  const char* file, int line);
void* fakeMEMMAN_API_CallocStaticP(void* pool, size_t nelem, size_t elsize,
                                   const char* file, int line);
void* fakeMEMMAN_API_ReallocStaticP(void* pool, void *p, size_t size,
                                    const char* file, int line);
int   fakeMEMMAN_API_FreeStaticP(void* pool, void *p,
                                 const char* file, int line);
int   fakeMEMMAN_API_MemoryPoolDestroyP(void* pool);






#define MEMMAN_API_MemoryInit(a,b,c,d) \
    fakeMEMMAN_API_MemoryInit()
#define MEMMAN_API_AllocStatic(n) \
    fakeMEMMAN_API_AllocStatic(n, __FILE__, __LINE__)
#define MEMMAN_API_CallocStatic(n, e) \
    fakeMEMMAN_API_CallocStatic(n, e ,__FILE__, __LINE__)
#define MEMMAN_API_ReallocStatic(p, n) \
    fakeMEMMAN_API_ReallocStatic(p, n, __FILE__, __LINE__)
#define MEMMAN_API_FreeStatic(p) \
    fakeMEMMAN_API_FreeStatic(p, __FILE__, __LINE__)

#define MEMMAN_API_MemoryPoolCreateP(pPool,b,c,d,e,f,g) \
    fakeMEMMAN_API_MemoryPoolCreateP(pPool)
#define MEMMAN_API_MemoryPoolCreateFixedSizeP(pPool,b,c,d) \
    fakeMEMMAN_API_MemoryPoolCreateP(pPool)
#define MEMMAN_API_AllocStaticP(pool, n) \
    fakeMEMMAN_API_AllocStaticP(pool, n, __FILE__, __LINE__)
#define MEMMAN_API_CallocStaticP(pool, n, e) \
    fakeMEMMAN_API_CallocStaticP(pool, n, e, __FILE__, __LINE__)
#define MEMMAN_API_ReallocStaticP(pool, p, n) \
    fakeMEMMAN_API_ReallocStaticP(pool, p, n, __FILE__, __LINE__)
#define MEMMAN_API_FreeStaticP(pool, p) \
    fakeMEMMAN_API_FreeStaticP(pool, p, __FILE__, __LINE__)
#define MEMMAN_API_MemoryPoolDestroyP(pool) \
    fakeMEMMAN_API_MemoryPoolDestroyP(pool)

#endif
