#ifndef MEM_CHECK_H_INCLUDED
#define MEM_CHECK_H_INCLUDED

#define SIZE_OF_SIGNATURE   (4)

#define MEM_CHCEK_SIGN_0_BYTE    (0xDE)
#define MEM_CHCEK_SIGN_1_BYTE    (0xAD)
#define MEM_CHCEK_SIGN_2_BYTE    (0xBE)
#define MEM_CHCEK_SIGN_3_BYTE    (0xAF)

#define SIGN_FREE_BYTE      (0xDD)

#define MEMORY_CHECKER_SUCCESS  (0)
#define MEMORY_CHECKER_ERROR    (-1)

#define MEM_CHECKER_PRINT_LEAKS printf
#define MEM_CHECKER_LOG_ERROR   MemChecker_printf
#define MEM_CHECKER_LOG_INFO    MemChecker_printf

#define MEM_CHECK_FREQUENCY     (30)


typedef struct mem_block_hdr
{
    int size;               // Size Asked By Application when mallocing
    unsigned char *ptr;     // Pointer given to Application after mallocing
}MEM_BLOCK_HDR;

typedef struct mem_check_ll_node
{
    char *ptr;
    int size;
    unsigned int flag;
    struct mem_check_ll_node *next;
}MEM_CHECK_LL_NODE;


int MemChecker_RemovePtrFromLL(MEM_CHECK_LL_NODE **first, unsigned char  *ptr, unsigned int *sizeFreed);
int MemChecker_AddPtrToLL(MEM_CHECK_LL_NODE **first, unsigned char *ptr, int size, unsigned int flag);
int MemChecker_CheckSanityLL(MEM_CHECK_LL_NODE *first);
int MemChecker_CheckLeaksLL(MEM_CHECK_LL_NODE *first, int mem_leak_monitor_fag);

char * MemChecker_addHeadSign(unsigned char *ptrOrg);
char * MemChecker_addTailSign(unsigned char *ptrOrg, int size);
int MemChecker_checkHeadSign(unsigned char *ptrToApp);
int MemChecker_checkTailSign(unsigned char *ptrToApp, int sizeAskedByApp);

int MemChecker_printf(char *fmt,...);

#endif
