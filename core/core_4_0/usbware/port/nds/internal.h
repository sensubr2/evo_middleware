/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _INTERNAL_H_
#define _INTERNAL_H_

#define DEFAULT_THREAD_QUEUE_SIZE       0x8
#define DEFAULT_THREAD_QUEUE_ITEM_SIZE  (sizeof(int))

/* No vsnprintf in ST's stdlib */
#define vsnprintf(buf, size, fmt, args) vsprintf(buf, fmt, args)

#define OS_ASSERT(expr,msg) do {				\
	if (!(expr)) {						\
	    os_printf msg ;					\
	    os_panic("Assertion");				\
	}							\
    } while(0)

/************************************************************************/
/* Synchronization                                                      */
/************************************************************************/

result_t os_sync_init(void);
void os_sync_uninit(void);

/************************************************************************/
/* Bus                                                                  */
/************************************************************************/

/* Keep track of process state */

extern int in_intr;

#ifdef CONFIG_XTVFS
int block_dev_init(void);
void block_dev_uninit(void);
#endif

#ifdef CONFIG_JHOST_CDC_ECM
int cdc_ecm_init(void);
void cdc_ecm_uninit(void);
#endif

#ifdef CONFIG_PORT_NET_DEV
result_t net_dev_init(void);
void net_dev_uninit(void);
#endif

#endif

