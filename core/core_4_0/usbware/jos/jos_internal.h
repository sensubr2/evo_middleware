/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _JOS_INTERNAL_H_
#define _JOS_INTERNAL_H_

#define JOS_IMPLEMENT
#include <include/jos.h>

struct driver_list_s;

struct jdevice_s {
    struct driver_list_s *jdrv;
    struct jdevice_s    *parent;
    void                *softc;
    int_t               type;
    
    union {
        jbus_h          bus;
        void            *usbd_device;
    } bus_u;
    
    void            *ivars;
    
    uint32_t            unit;
    char                *nameunit;
    char                *desc;

    TAILQ_ENTRY(jdevice_s) next;
};

result_t jos_safe_init(void);
void jos_safe_uninit(void);
result_t jos_sync_init(void);
void jos_sync_uninit(void);

/* DMA block descriptor */
typedef struct dma_block_s {
    mem_desc_t          buffer;
    uint32_t            size;
    uint16_t            align;
#define BLOCK_CACHABLE   0x01
#define BLOCK_PAGE_ALIGN 0x02
#define BLOCK_OWNER      0x04
#define BLOCK_DUMMY      0x08
    uint8_t             flags;
    void                *os_handle;
    struct dma_block_s  *next;
#ifdef CONFIG_DMAPOOL_ANY_SIZE
    uint32_t            offset;
#endif
} jdma_t;

result_t jos_mem_init(uw_args_t *args);
void jos_mem_uninit(void);
void jdma_free_all(void);

struct jtask_s {
    struct jtask_s 	*next;
    jtime_t		timeout;
    jtask_type          type;
    jthread_func 	cb;
    void		*arg;
#define JTASK_STOPPED           0
#define JTASK_RUNNING           1
#define JTASK_PENDING           2
#define JTASK_RUN_N_PEND        3
#define JTASK_STOPPING          4
    uint8_t             state;
    uint32_t            start_context;
    jmsleep_h           sleep_handle;
#ifdef DEBUG
    char		*file;
    int			line;
#endif
};

#ifdef DEBUG
void debug_init(void);
#endif

struct jcritical_lock_s
{
#ifdef DEBUG_SYNC
    char        *locker_file;
    int_t        locker_line;
    bool_t       initialized;
#endif
    uint32_t     count;
};

#endif

