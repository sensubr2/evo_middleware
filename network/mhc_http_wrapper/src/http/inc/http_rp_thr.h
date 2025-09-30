/* Exported thread functions / variables / etc */


/* Thread to perform requests asynchronously */
extern SYSTEMUTIL_THR_Thread_t HTTP_RP_PerformThread;

/* Semaphore for synchronization with thread */
extern sem_t HTTP_RP_PerformThreadSem;

/* List of requests to be performed by thread */
extern SYSTEMUTIL_DLIST_List_t httpRpRequestList;

/* Mutex for access to multi handle */
extern SYSTEMUTIL_THR_Mutex_t HTTP_RP_MultiHandleMutex;

/* Boolean for thread and list creation */
extern uint8_t bHTTP_RP_PerformThreadCreated;

/* Mutex for access to multi handle */
extern SYSTEMUTIL_THR_Mutex_t HTTP_RP_RunningTransfersMutex;

/* Number of running transfers */
extern uint8_t HTTP_RP_RunningTransfers;




void * HTTP_RP_PerformThreadMain(void *);

SYSTEM_STATUS HTTP_RP_PerformThreadCreate(void);

SYSTEM_STATUS HTTP_RP_PerformThreadDestroy(void);


#define HTTP_RP_INCREASE_RUNNING_TRANSFERS(STATUS)  do { \
    (void)SYSTEMUTIL_THR_MutexLock(&HTTP_RP_RunningTransfersMutex); \
    if (HTTP_RP_RunningTransfers >= (uint8_t)HTTP_API_RP_MAX_TRANSFERS) \
    { \
      DBG_PRINT_F(("Too many running transfers")); \
      STATUS = HTTP_API_RP_STATUS_NO_MORE_CONNECTIONS; \
    } \
    else \
    { \
      HTTP_RP_RunningTransfers++; \
      DBG_PRINT_I(("The number of running transfers is %u", HTTP_RP_RunningTransfers)); \
    } \
    (void)SYSTEMUTIL_THR_MutexUnlock(&HTTP_RP_RunningTransfersMutex); \
} while (0)

#define HTTP_RP_DECREASE_RUNNING_TRANSFERS()  do { \
    (void)SYSTEMUTIL_THR_MutexLock(&HTTP_RP_RunningTransfersMutex); \
    HTTP_RP_RunningTransfers--; \
    DBG_PRINT_I(("%u running transfers.", HTTP_RP_RunningTransfers)); \
    (void)SYSTEMUTIL_THR_MutexUnlock(&HTTP_RP_RunningTransfersMutex); \
} while (0)

#define HTTP_RP_RESET_RUNNING_TRANSFERS()  do { \
    (void)SYSTEMUTIL_THR_MutexLock(&HTTP_RP_RunningTransfersMutex); \
    HTTP_RP_RunningTransfers = (uint8_t) 0U; \
    DBG_PRINT_I(("%u running transfers.", HTTP_RP_RunningTransfers)); \
    (void)SYSTEMUTIL_THR_MutexUnlock(&HTTP_RP_RunningTransfersMutex); \
} while (0)
