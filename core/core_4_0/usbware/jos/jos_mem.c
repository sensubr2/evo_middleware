/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#define INCLUDE_MEM
#define INCLUDE_PCI
#include "jos_internal.h"

#ifndef CONFIG_MEMPOOL_ALIGN
# define CONFIG_MEMPOOL_ALIGN (sizeof(void *))
#endif

#ifdef CONFIG_MEMPOOL

#ifdef CONFIG_MEMPOOL_USAGE_SHOW
# ifndef CONFIG_MEMPOOL
#  error "Cannot show mempool statistics when mempool is not configured !"
# endif
#endif

#ifdef CONFIG_DMAPOOL_ANY_SIZE
#define M_POOL_ANY_SIZE 0x0001          /* No upper size limit on free pool
                                           item allocation */
#endif

static jdma_t *find_existing(uint32_t size, uint16_t align, uint16_t flags,
    uint16_t iflags);

void *jmemp_alloc(uint32_t size, uint16_t flags);
void jmemp_free(void *item);
#endif

#if defined(DEBUG) || defined(CONFIG_MEMPOOL_USAGE_SHOW)
static int32_t total_dma_peak_curr = 0;
static int32_t blocks_used_curr = 0;
static int32_t total_dma_free_items_curr = 0;
static int32_t total_dma_free_items_max = 0;
static int32_t total_dma_items = 0;
#endif

#if defined(DEBUG)
#define MEM_LOG_MAGIC_START     0x2B1A11CC
#define MEM_LOG_MAGIC_END       0x3C2B22DD

typedef struct memory_info_t 
{
    int32_t     magic_start;
    char        *file;
    int32_t     line;
    unsigned long size;
    void        *org;
    void        *user_ptr;
    int32_t     page_allocated;
    int32_t     freed;
    int32_t     id;
    struct memory_info_t *next, *prev;
    int32_t     magic_end;
} memory_info_t;

static memory_info_t mem_log_head[] = {{
    MEM_LOG_MAGIC_START, "head", 0, 0, (void*)0xffff, NULL,
    0, 0, 0, NULL, NULL, ~MEM_LOG_MAGIC_START }};

static int32_t mem_log_id = 0;
void mem_log_print(void)
{
    memory_info_t *curr;
    int32_t total_allocs = 0;
    int32_t total_mem = 0;

    DBG_E(DJOS, ("\n"));

    DBG_E(DJOS, ("MEM: Starting memory log dump:\n"));
    for (curr = mem_log_head->next; curr; curr = curr->next)
    {
        total_mem += curr->size;
        total_allocs ++;
        DBG_E(DJOS, ("MEM: %ld: %s:%ld - Size %ld    -  %p\n", curr->id,
            curr->file, curr->line, curr->size, curr->user_ptr));
    }
    DBG_E(DJOS, ("MEM: Total of %ld bad entries using %ld bytes of memory\n",
        total_allocs, total_mem));

    DBG_E(DJOS, ("MEM: Un-Freed DMA %ld entries using %ld bytes of dma\n",
        blocks_used_curr, total_dma_peak_curr));
}

void *jmalloc_d(uint32_t size, uint16_t flags, char *file, int32_t line)
{
    uint32_t *p = NULL;
    memory_info_t *m;

#ifdef CONFIG_MEMPOOL
    m = jmemp_alloc(size + sizeof(memory_info_t) + sizeof(uint32_t) * 2 + 4, 
        flags | M_ZERO);
#else
    m = os_malloc(size + sizeof(memory_info_t) + sizeof(uint32_t) * 2 + 4, 
        flags | M_ZERO);
#endif
    if (!m)
        return NULL;
    m->magic_start      = MEM_LOG_MAGIC_START;
    m->magic_end        = ~MEM_LOG_MAGIC_START;
    m->file             = file;
    m->line             = line;
    m->size             = size;
    m->org              = m;
    m->id               = mem_log_id ++;
    m->freed            = 0;
    m->prev             = mem_log_head;
    m->next             = mem_log_head->next;
    mem_log_head->next  = m;
    if (m->next)
        m->next->prev = m;
    
    p = (uint32_t *)(m + 1);
    m->user_ptr = (void *)p;

    p[(size / 4) + 1] = MEM_LOG_MAGIC_END;
    p[(size / 4) + 2] = ~MEM_LOG_MAGIC_END;

    return (void *)p;
}

void jfree_d(void *addr, char *file, int32_t line)
{
    memory_info_t *m = addr;
    uint32_t *p = (uint32_t *)addr;
    m--;

    KASSERT(addr, ("NULL pointer passed to os_free %s:%ld\n", file, line));
    
    KASSERT(
        (m->magic_start == MEM_LOG_MAGIC_START) &&
        (m->magic_end == ~MEM_LOG_MAGIC_START),
        ("Freeing someone else's memory %s:%ld\n", file, line));
    
    KASSERT(
        (p[(m->size / 4) + 1] == MEM_LOG_MAGIC_END) &&
        (p[(m->size / 4) + 2] == ~MEM_LOG_MAGIC_END),
        ("The memory was overflown/corrupted, allocated at %s:%ld, "
	"freed %s:%ld\n", m->file, m->line, file, line));

    KASSERT(!m->freed, ("Memory was already freed %s:%ld\n", file, line));

    m->freed ++;
    m->prev->next = m->next;
    if (m->next)
        m->next->prev = m->prev;

#ifdef CONFIG_MEMPOOL
    jmemp_free(m->org);
#else
    os_free(m->org);
#endif
}

#else
void mem_log_print(void)
{
}

#endif

/* 
 * Statically allocated memory management 
 *
 * Automaticaly allocate fragments from a large buffer passed during
 * initialization of the stack. Used instead of having to call the OS's
 * os_alloc/os_free/os_dma_alloc/etc. */

#ifdef CONFIG_MEMPOOL

typedef enum {
    POOL_VIRTUAL,
#ifdef CONFIG_POOL_DMA 
    POOL_DMA,
# ifdef CONFIG_POOL_DMA_CACHABLE
    POOL_DMA_CACHABLE,
# endif
#endif    
    POOL_LAST
} pool_types;
   
static uint32_t pool_offset[POOL_LAST];
static uint32_t pool_size[POOL_LAST];
static uint8_t *pool_vbuf[POOL_LAST];
static uint8_t *pool_pbuf[POOL_LAST];

static void pool_init(pool_types type, void *vstart, 
    void *pstart, uint32_t size)
{
    uint32_t offset;
  
    DBG_I(DJOS_MEM, ("MEM: New pool %d size %d from [%x:%x]\n",
        type, size, vstart, pstart));

    offset = (uint32_t)(vstart) % CONFIG_MEMPOOL_ALIGN;
    if (offset)
        offset = CONFIG_MEMPOOL_ALIGN - offset;

    pool_offset[type] = offset;
    pool_size[type] = size;
    pool_vbuf[type] = (uint8_t *)vstart;
    pool_pbuf[type] = (uint8_t *)pstart;
}

static result_t pool_alloc(uint32_t size, void **vaddr, void **paddr, 
    pool_types type)
{
    uint32_t alloc_size = size;

    DBG_I(DJOS_MEM, ("MEM: Pool alloc %d from pool %d\n", size, type));
    
    if (alloc_size % CONFIG_MEMPOOL_ALIGN)
    {
        alloc_size = (alloc_size + CONFIG_MEMPOOL_ALIGN) - 
            (alloc_size % CONFIG_MEMPOOL_ALIGN);
    }

    if (pool_offset[type] + alloc_size >= pool_size[type])
    {
        DBG_E(DJOS_MEM, ("JOS_MEM: Not enough memory on pool %d, "
            "need %ld have %ld\n", type, size,
            pool_size[type] - pool_offset[type]));
        return UWE_NOMEM;
    }
    
    if (vaddr)
        *vaddr = (void *)&((pool_vbuf[type])[pool_offset[type]]);

    if (paddr)
        *paddr = (void *)&((pool_pbuf[type])[pool_offset[type]]);

    pool_offset[type] += alloc_size;

    return UWE_OK;
}

#endif

/* 
 * DMA Memory pool management 
 *
 * We need to allocate a lot of small (many 8 byte, some larger)
 * memory blocks that can be used for DMA.  Using the bus_dma
 * routines directly would incur large overheads in space and time. */

#define DMA_MEM_BLOCK   32

#ifdef CONFIG_MEMPOOL_USAGE_SHOW
static uint32_t blocks_used_max = 0;
static uint32_t total_dma_peak_max = 0;

# define DBG_INC(x)             ((x)++)
# define DBG_DEC(x)             ((x)--)
#else
# define DBG_INC(x)
# define DBG_DEC(x)
#endif

#ifdef CONFIG_MEMPOOL

/* 
 * Implementation of Memory Pool allocation
 * ----------------------------------------
 * The code below allocates a single large block of memory from the
 * porting layer during the stack initialization and uses block lists to 
 * support basic malloc/free 
 * 
 * */

/* Set the distribution of item sizes */
uint32_t alloc_list_size[] =    {16, 32, 64, 128, 256};
#define ALLOC_LIST_GET(i)       (alloc_list_size[i])

#define ALLOCATION_LISTS        (sizeof(alloc_list_size) / sizeof(uint32_t))

/* Holds the head of all allocation lists - last one for un-even sized blocks */
void *alloc_list[ALLOCATION_LISTS + 1];

#define ITEM_NEXT(x)            (*((void **)(x)))
#define ITEM_SIZE(x)            (((uint32_t *)(x))[-1])

#ifdef CONFIG_MEMPOOL_USAGE_SHOW
# define ITEM_SIZE_USED(x)      (((uint32_t *)(x))[-2])
static uint32_t alloc_list_watch[ALLOCATION_LISTS + 1][2];
static uint32_t total_peak_curr = 0;
static uint32_t total_peak_max = 0;
static uint32_t total_allocated = 0;

static void dump_mem_status(void);
#endif

static void *memp_item_alloc(uint32_t size);
static void *memp_item_get(void **head, uint32_t size);
static void *memp_item_get_ex(void **head, uint32_t size);

void mempool_init(void)
{
    int_t i;

#ifdef CONFIG_MEMPOOL_USAGE_SHOW
    for (i = 0; i < ALLOCATION_LISTS + 1; i++)
    {
        alloc_list_watch[i][0] = 0;
        alloc_list_watch[i][1] = 0;
    }
#endif
    
    /* Zero the lists */
    for (i = 0; i < ALLOCATION_LISTS + 1; i++)
        alloc_list[i] = NULL;

#ifdef DEBUG
    /* In debug mode we have an overhead per malloc for the memory debug module,
     * so increase the alloc lists accordingly */
# define DEBUG_ALLOC_OVERHEAD \
    (sizeof(memory_info_t) + sizeof(uint32_t) * 2 + 4)

    for (i = 0; i < ALLOCATION_LISTS; i++)
        alloc_list_size[i] += DEBUG_ALLOC_OVERHEAD;
#endif
}

void mempool_uninit(void)
{
#ifdef CONFIG_MEMPOOL_USAGE_SHOW
    dump_mem_status();
#endif
}

void *jmemp_alloc(uint32_t size, uint16_t flags)
{
    int_t i;
    void *item;

    /* Find smallest pool to alloc from */
    for (i = 0; i < ALLOCATION_LISTS && size > ALLOC_LIST_GET(i); i++)
        ;

    /* Get an item off the list */
    if (i < ALLOCATION_LISTS)
    {
        DBG_X(DJOS_MEM, ("JOS_MEM: Allocating item from const list %d\n", i));
        item = memp_item_get(&(alloc_list[i]), ALLOC_LIST_GET(i));
    }
    /* Use the un-even sized pool */
    else
    {
        DBG_X(DJOS_MEM, ("JOS_MEM: Allocating from variable sized list\n"));
        item = memp_item_get_ex(&alloc_list[ALLOCATION_LISTS], size);
    }

    DBG_I(DJOS_MEM, ("JOS_MEM: Allocated %p size %ld pool %d\n", 
        item, size, i));

#ifdef CONFIG_MEMPOOL_USAGE_SHOW
    if (item)
    {
        alloc_list_watch[i][0]++;
        alloc_list_watch[i][1] = MAX(alloc_list_watch[i][0],
            alloc_list_watch[i][1]);

        ITEM_SIZE_USED(item) = size;
        total_peak_curr += size;
        total_peak_max = MAX(total_peak_max, total_peak_curr);
    }
#endif
    if (item && (flags & M_ZERO))
        j_memset(item, 0, size);
    
    return item;
}

void jmemp_free(void *item)
{
    uint32_t size;
    int_t i;

    size = ITEM_SIZE(item);
    
    /* Find the pool we alloced from */
    for (i = 0; i < ALLOCATION_LISTS && size > ALLOC_LIST_GET(i); i++)
        ;

    DBG_I(DJOS_MEM, ("JOS_MEM: Freeing item %p size %ld pool %d\n",
        item, size, i));

#ifdef CONFIG_MEMPOOL_USAGE_SHOW
    alloc_list_watch[i][0]--;
    total_peak_curr -= ITEM_SIZE_USED(item);
#endif

    ITEM_NEXT(item) = alloc_list[i];
    alloc_list[i] = item;
}

static void *memp_item_alloc(uint32_t size)
{
    uint32_t *item;
    uint32_t alloc_size = size + sizeof(uint32_t);
    void *ptr;

#ifdef CONFIG_MEMPOOL_USAGE_SHOW
    alloc_size += sizeof(uint32_t);
#endif 

    DBG_X(DJOS_MEM, ("JOS_MEM:  Allocating a new item size %ld\n" , size));
#ifdef CONFIG_MEMPOOL
    if (pool_alloc(alloc_size, &ptr, NULL, POOL_VIRTUAL))
    {
        DBG_E(DJOS_MEM, ("JOS_MEM: Not enough memory in pool\n"));
        return NULL;
    }
#else
    ptr = os_malloc(alloc_size, 0);
    if (!ptr)
        return NULL;
#endif
    
    item = (uint32_t *)ptr;

#ifdef CONFIG_MEMPOOL_USAGE_SHOW
    /* Save space to put the "used size" of the item */
    item = &(item[1]);
    total_allocated += alloc_size;
#endif

    /* Save size of the item at the start */
    item[0] = size;

    DBG_X(DJOS_MEM, ("JOS_MEM:  Allocated %p (orig %p) - %ld\n",
        &item[1], item, item[0]));

    /* Advance actual pointer to follow the size */
    return ((void *) &(item[1]));
}

static void *memp_item_get(void **head, uint32_t size)
{
    void *item;
   
    /* If the list is empty alloc new item */
    if (!*head)
    {
        item = memp_item_alloc(size);
        if (!item)
            return NULL;
    }
    /* Get one off the list */
    else
    {
        DBG_X(DJOS_MEM, ("JOS_MEM: Getting item of list %p\n", *head));
        item = *head;
        *head = ITEM_NEXT(item);
    }

    return item;
}

static void *memp_item_get_ex(void **head, uint32_t size)
{
    void *item = NULL;
    void **curr = head;
    
    DBG_I(DJOS_MEM, ("JOS_MEM: Item_get_ex %p size %ld\n", *head, size));

    while (*curr)
    {
        DBG_V(DJOS_MEM, ("JOS_MEM: Checking %p size %ld\n",
            *curr, ITEM_SIZE(*curr)));

        if (ITEM_SIZE(*curr) >= size)
        {
            item = *curr;
            *curr = ITEM_NEXT(item);
            break;
        }

	/* Get the next item from the start of the previous mem block */
        curr = &(ITEM_NEXT(*curr));
    }

    if (!item)
    {
        DBG_V(DJOS_MEM, ("JOS_MEM: Nothing fitting found, making new one\n"));
        item = memp_item_alloc(size);
        if (!item)
            return NULL;
    }
    else
    {
        DBG_I(DJOS_MEM, ("JOS_MEM: Reusing big block %p sized %ld\n", item, 
            ITEM_SIZE(item)));
    }

    return item;
}

#ifdef CONFIG_POOL_DMA
static result_t pool_dma_alloc(uint32_t size, void **vaddr, void **paddr,
    uint16_t flags, bool_t *cachable)
{
#ifdef CONFIG_POOL_DMA_CACHABLE
    result_t rc;
#endif

    DBG_V(DJOS_MEM, ("JOS_MEM: Allocating a new dma buffer size %ld\n" , size));

#ifdef CONFIG_POOL_DMA_CACHABLE
    /* For cachable buffers check if there is room in the cachable pool */
    if (flags & M_CACHABLE)
    {
        rc = pool_alloc(size, vaddr, paddr, POOL_DMA_CACHABLE);
        if (!rc)
        {
            (*cachable) = 1;
            return UWE_OK;
        }
    }
#endif

    *cachable = 0;
    return pool_alloc(size, vaddr, paddr, POOL_DMA);
}
#endif

#ifdef CONFIG_MEMPOOL_USAGE_SHOW
static void dump_mem_status(void)
{
    int_t i;

    jprintf("\n");

    jprintf("Memory utilization:\n");

    jprintf("\n");

    jprintf("RAM buffer usage: %ld\n", total_allocated);
    
#ifdef DEBUG
    DBG_E(DJOS_MEM, ("(with %ld bytes per malloc debug overhead)\n",
        DEBUG_ALLOC_OVERHEAD));
#endif

    jprintf("\n");
    
    jprintf("Actual Max use:\n");

    jprintf("RAM: %ld DMA: %ld Total: %ld\n",
        total_peak_max, total_dma_peak_max,
        total_peak_max + total_dma_peak_max);

    jprintf("\n");

    jprintf("Dumping RAM allocation statistics:\n");

    for (i = 0; i < ALLOCATION_LISTS + 1; i++)
    {
        jprintf("  %d: Size %4d in use %3d max used %3d\n",
            i, (i < ALLOCATION_LISTS ? ALLOC_LIST_GET(i) : 0),
            alloc_list_watch[i][0], alloc_list_watch[i][1]);
    }

    jprintf("\n");

    jprintf("Total dma entries %d, max on free list: %d \n",
        total_dma_items, total_dma_free_items_max);
    
    jprintf("\n");
}
#endif

#endif

#ifdef DEBUG
# define CORRUPT_CHECK_MAGIC    0xAABB00CC
#endif

static jdma_t *dma_freelist = NULL;

void *jdma_phys_addr(jdma_handle p, uint32_t offset)
{
    return (void *)(((char *)((jdma_t *)p)->buffer.paddr) + offset);
}

void *jdma_virt_addr(jdma_handle p, uint32_t offset)
{
    return (void *)(((char *)((jdma_t *)p)->buffer.vaddr) + offset);
}

mem_desc_h jdma_buffer_get(jdma_handle p)
{
    return &(((jdma_t *)p)->buffer);
}

static void jdma_add_to_freelist(jdma_t *dma)
{
#ifdef CONFIG_DMAPOOL_ANY_SIZE
    KASSERT(!dma->offset, ("MEM: jdma_add_to_freelist: DMA block "
        "(0x%p) realigned!\n", dma));
#endif

#if defined(DEBUG) || defined(CONFIG_MEMPOOL_USAGE_SHOW)
    total_dma_free_items_curr++;
    total_dma_free_items_max = 
        MAX(total_dma_free_items_max, total_dma_free_items_curr);
#endif

#ifdef DEBUG
    ((uint32_t *)jdma_virt_addr(dma, 0))[0] = CORRUPT_CHECK_MAGIC;
#endif

#if defined(CONFIG_DMAPOOL_ANY_SIZE)
    {
        jdma_t **curr;

        /* Find location for free dma block.
         * (i.e. Sort free list in ascending order of size and alignment) */
        for (curr = &dma_freelist;
            *curr && ((*curr)->size < dma->size ||
            ((*curr)->size == dma->size && (*curr)->align < dma->align));
            curr = &(*curr)->next)
            ;

        /* Insert */
        dma->next = *curr;
        *curr = dma;
    }
#else
    /* Insert head */
    dma->next = dma_freelist;
    dma_freelist = dma;
#endif
}

static result_t dma_block_gen(uint32_t size, bool_t cachable, 
    uint8_t *vaddr, uint8_t *paddr, void *handle, jdma_t **dmab)
{
    uint32_t addr = (uint32_t)paddr;
    jdma_t *dma;
    uint16_t i;

    KASSERT(!((uint32_t)vaddr % CONFIG_MEMPOOL_ALIGN),
        ("MEM: New buffer is incorrectly aligned\n"));

#if defined(DEBUG) || defined(CONFIG_MEMPOOL_USAGE_SHOW)
    total_dma_items ++;
#endif

    dma = jmalloc(sizeof(struct dma_block_s), M_ZERO);
    if (!dma)
        return UWE_NOMEM;

    DBG_V(DJOS_MEM, ("MEM: dma_block_gen(size %ld [%p:%p] as %p)\n",
        size, vaddr, paddr, dma));

    MEM_DESC_SET(&(dma->buffer), (void *)vaddr, (phys_addr)paddr, NULL);
    
    dma->size = size;

    if (cachable)
        dma->flags |= BLOCK_CACHABLE;
    
    /* Calculate buffer alignment */
    for (i = 1; !(addr & i) && (i <= 4096); i *= 2)
	    ;
    dma->align = i;
    
    /* Check if does not cross page boundry */
    if (((addr / PAGE_SIZE) == (addr + size) / PAGE_SIZE))
        dma->flags |= BLOCK_PAGE_ALIGN;

    /* Save handle if this struct owns the real buffer */
    if (handle)
    {
        dma->os_handle = handle;
        dma->flags |= BLOCK_OWNER;
    }

    *dmab = dma;
    return UWE_OK;
}

static result_t dma_block_alloc_os(uint32_t size, void **vaddr, void **paddr,
    uint16_t flags, bool_t *cachable, void **handle)
{
    result_t rc = UWE_OK;

#ifdef CONFIG_MEMPOOL_DMABLE
    *vaddr = jmalloc(size, 0);
    if (!*vaddr)
    {
        rc = UWE_NOMEM;
        goto Exit;
    }
    
    *handle = *paddr = *vaddr;
    *cachable = 0;

#elif defined(CONFIG_POOL_DMA)
     /* Alloc memory block */
    rc = pool_dma_alloc(size, vaddr, paddr, flags, cachable);
    if (rc)
        goto Exit;

    *handle = NULL;
#else
    rc = os_dma_alloc(size, vaddr, paddr, flags, handle);
    if (rc)
        goto Exit;

    *cachable = 0;
#endif

Exit:
    DBG_IF (rc)
    {
        DBG_E(DJOS_MEM, ("MEM: Could not allocate dma size %d, flags %d\n",
            size, flags));
    }
    return rc;
}

#ifdef CONFIG_MEM_DMA_MIN_ALLOC
static result_t dma_block_alloc_frags(uint32_t size, uint16_t align, 
    uint16_t flags, jdma_t **dmab)
{
    uint32_t offset;
    uint16_t realign;
    uint8_t *vaddr, *paddr;
    void *vtemp, *ptemp;
    void *handle;
    bool_t cachable;
    bool_t first = 1;
    jdma_t *dma;
    result_t rc;
    int_t i;
#ifdef DEBUG
    uint32_t frag_count = 0;
#endif

    /* Round up the size to the nearest 2^n */
    for (i = 0; i < CONFIG_MEM_DMA_MIN_ALLOC && size > (1 << i); i++)
        ;
    size = 1 << i;

    /* Get a minimal sized block for our needs */
    rc = dma_block_alloc_os(CONFIG_MEM_DMA_MIN_ALLOC, &vtemp, &ptemp, 
        flags, &cachable, &handle);
    if (rc)
        return rc;

    vaddr = (uint8_t *)vtemp;
    paddr = (uint8_t *)ptemp;

    DBG_I(DJOS_MEM, ("MEM: Alloc frags: %d/%d, align %d [%x:%x]\n",
        size, CONFIG_MEM_DMA_MIN_ALLOC, align, vaddr, paddr));

    /* Create a pool of buffers */
    for (offset = 0; ; offset += size)
    {
        /* Make sure we have the buffers minimally aligned */
        realign = (((uint32_t)paddr) + offset) % CONFIG_MEMPOOL_ALIGN;
        if (realign)
            offset += CONFIG_MEMPOOL_ALIGN - realign;

        DBG_X(DJOS_MEM, ("MEM: Alloc frags: Adding frag offset %d [%d] %d\n", 
            offset, realign, size));

        /* Are we done ? */
        if ((offset + size) > CONFIG_MEM_DMA_MIN_ALLOC)
            break;

        /* Add new block to the lists */
        rc = dma_block_gen(size, cachable, vaddr + offset, paddr + offset,
            first ? handle : NULL, &dma);
        if (rc)
            break;

        jdma_add_to_freelist(dma);
        first = 0;

#ifdef DEBUG
        frag_count ++;
#endif
    }
        
    DBG_V(DJOS_MEM, ("MEM: Alloc frags: Added %d frags of %d size\n",
        frag_count, size));
   
    /* If we didn't add a cachable buffer, 
     * we don't try to find it on the list */
    if (!cachable)
        flags &= ~M_CACHABLE;

    /* Check that we have what we need */
    dma = find_existing(size, align, flags, 0);
    if (!dma)
    {
        DBG_W(DJOS_MEM, ("MEM: Buffer partitioning didn't create a "
            "frag as needed, size %d align %d flags %x\n",
            size, align, flags));
        return UWE_NOMEM;
    }

    *dmab = dma;
    return UWE_OK;
}
#endif

/**
 * Function name:  dma_block_recover
 * Description:    Try to recover memory region around a new block
 * Parameters:
 *     @size:      Size of available space for recovery
 *     @cachable:  Cachability of memory region
 *     @vaddr:     Virtual address of start of free region
 *     @paddr:     Physical address of start of free region
 *
 * Return value:   None
 * Scope:          Local
 **/
static void dma_block_recover(uint32_t size, bool_t cachable, 
    uint8_t *vaddr, uint8_t *paddr)
{
    uint32_t phys_addr = (uint32_t)paddr;
    uint32_t offset = 0;
    jdma_t *dma;
    result_t rc;

    /* Is the size enough to fit in the minimal block ? */
    if (size < DMA_MEM_BLOCK)
        return;

    /* Do we need to re-align for platform requirements ? */
    if (phys_addr % CONFIG_MEMPOOL_ALIGN)
        offset = CONFIG_MEMPOOL_ALIGN - (phys_addr % CONFIG_MEMPOOL_ALIGN);

    /* Did the re-alignment larger then the size we have ? */
    if (size <= offset)
        return;

    /* Do we still fit the minimal block (after re-align) */
    if ((size - offset) < DMA_MEM_BLOCK)
        return;

    /* Add new block */
    rc = dma_block_gen(size - offset, cachable, 
        (void *)((uint32_t)vaddr + offset), 
        (void *)((uint32_t)paddr + offset), NULL, &dma);
    if (!rc)
        jdma_add_to_freelist(dma);
}

static result_t dma_block_alloc_full(uint32_t size, uint16_t align, 
        uint16_t flags, jdma_t **dmab)
{
    result_t rc;
    bool_t cachable = 0;
    uint32_t needed_offset = 0;
    uint32_t alloc_size = size;
    uint8_t *vaddr, *paddr;
    void *vtemp, *ptemp = NULL;
    void *handle = NULL;

    /* Make sure the user doesn't want something crazy */
    if ((flags & M_PAGE_ALIGN) && (size > PAGE_SIZE))
    {
        DBG_E(DJOS_MEM, ("MEM: Requested buffer not to fall on page boundry "
            "while buffer is larger then a page\n"));
        return UWE_INVAL;
    }
    
    /* Make sure we allocate aleast DMA_MEM_BLOCK size */
    alloc_size = MAX(alloc_size, DMA_MEM_BLOCK);

    /* Extra space for alignment */
    alloc_size += align - 1;

    /* Extra space for page boundry restriction */
    if (flags & M_PAGE_ALIGN)
        alloc_size += alloc_size;

    DBG_V(DJOS_MEM, ("MEM: dma_block_alloc_full(size %ld real %ld)\n",
        alloc_size, size));

    /* Alloc memory block */
    rc = dma_block_alloc_os(alloc_size, &vtemp, &ptemp, 
        flags, &cachable, &handle);
    if (rc)
        return rc;

    vaddr = (uint8_t *)vtemp;
    paddr = (uint8_t *)ptemp;

    /* See if page bounds are crossed */
    if (flags & M_PAGE_ALIGN)
    {
        if ((((uint32_t)paddr % PAGE_SIZE) + (size + align - 1)) > PAGE_SIZE)
            needed_offset = PAGE_SIZE - ((uint32_t)paddr % PAGE_SIZE);
    }

    /* See if we need to realign the resulting buffer */
    if (((uint32_t)paddr + needed_offset) % align)
    {
        needed_offset = needed_offset + align - 
            (((uint32_t)paddr + needed_offset) % align);
    }

    /* Recover the wasted space around the allocated buffer */
    dma_block_recover(needed_offset, cachable, vaddr, paddr);
    dma_block_recover(alloc_size - size - needed_offset, cachable, 
        vaddr + needed_offset + size, 
        paddr + needed_offset + size);

    /* Generate jdma block and return it */
    return dma_block_gen(size, cachable, vaddr + needed_offset, 
        paddr + needed_offset, handle, dmab);
}

static result_t dma_block_alloc(uint32_t size, uint16_t align, uint16_t flags,
    jdma_t **dmab)
{
    KASSERT(size, ("MEM: Cannot use dma_block_alloc for zero "
        "sized blocks\n"));

#ifdef CONFIG_MEM_DMA_MIN_ALLOC
    /* If this is a small alloc, create a big buffer and fragment it */
    if ((size * 4) < CONFIG_MEM_DMA_MIN_ALLOC && 
        align < CONFIG_MEM_DMA_MIN_ALLOC)
    {
        if (dma_block_alloc_frags(size, align, flags, dmab) == UWE_OK)
            return UWE_OK;
    }
#endif

    return dma_block_alloc_full(size, align, flags, dmab);
}

#ifdef DEBUG
void dump_dma_freelist(void)
{
    jdma_t *dma = NULL;
    int_t i;

    jprintf("\n");
    jprintf("Dumping DMA free list:\n");
    
    /* First check the free list. */
    for (i = 0, dma = dma_freelist; dma;
        i++, dma = dma->next) 
    {
        jprintf("%02d Size %d Align %d Flags %02x [%x:%x] handle %p\n",
            i, dma->size, dma->align, dma->flags, 
            dma->buffer.vaddr, dma->buffer.paddr, dma->os_handle);
    }

    jprintf("\n");
}
#endif

static jdma_t *find_existing(uint32_t size, uint16_t align, uint16_t flags,
    uint16_t iflags)
{
    jdma_t *dma, *found = NULL;
    jdma_t **pp_dma;

    /* First check the free list. */
    for (pp_dma = &dma_freelist; 
        *pp_dma && size; 
        pp_dma = &(*pp_dma)->next) 
    {
        dma = *pp_dma;

#ifdef DEBUG
        if (((uint32_t *)jdma_virt_addr(dma, 0))[0] != CORRUPT_CHECK_MAGIC)
        {
            DBG_E(DJOS_MEM, ("MEM: DMA block %p or freelist became corrupted\n",
                dma));
            return NULL;
        }
#endif
        /* Make sure its has the same cachablitity */
        if (((flags & M_CACHABLE) && !(dma->flags & BLOCK_CACHABLE)) ||
            (!(flags & M_CACHABLE) && (dma->flags & BLOCK_CACHABLE)))
        {
            continue;
        }

        /* Make sure buffer is page aligned, if required */
        if ((flags & M_PAGE_ALIGN) && !(dma->flags & BLOCK_PAGE_ALIGN))
            continue;

        /* We need a block about the same size */
        if (dma->size < size ||
#ifndef CONFIG_DMAPOOL_ANY_SIZE
            dma->size >= size * 2)
#else
            ((!iflags & M_POOL_ANY_SIZE) && (dma->size >= size * 2)))
#endif
        {
            continue;
        }

        /* Make sure the alignment requirment is met */
        if (dma->align < align)
        {
#ifndef CONFIG_DMAPOOL_ANY_SIZE
            continue;
#else
            uint32_t offset;
            
            KASSERT(!dma->offset, ("MEM: find_existing: non-zero offset "
                "(0x%x)\n", dma));

            /* If dma->size is the same as requested size, we cannot realign */
            if (dma->size == size)
                continue;

            /* Peek at the next element.
             * If it is not the last element of this size, we may still find
             * one that has the proper alignment */
            if (dma->next && (dma->size == dma->next->size))
                continue;

            /* OK, it seems we are at the last element of the current
             * acceptable size. Try to realign it to suit the requirement */
            offset = align - (dma->buffer.paddr % align);
            if (dma->buffer.paddr + offset + size >
                dma->buffer.paddr + dma->size)
            {
                continue;
            }

            /* We have enough room for realignment.
             * Modify buffer desc, and save realignment offset */
            dma->offset = offset;
            dma->buffer.paddr += offset;
            dma->buffer.vaddr = (void*)((char*)dma->buffer.vaddr + offset);

            DBG_X(DJOS_MEM, ("MEM: Realigning block: [orig=%u/%u @ 0x%x] "
                "[new=%u/%u @ 0x%x]\n", dma->size, dma->align,
                dma->buffer.paddr - offset, size, align, dma->buffer.paddr));
#endif
        }

        /* Remove from list */
        *pp_dma = (*pp_dma)->next;

#if defined(DEBUG) || defined(CONFIG_MEMPOOL_USAGE_SHOW)
        total_dma_free_items_curr --;
#endif

        found = dma;

        DBG_X(DJOS_MEM,("MEM: Found block %p size %ld\n", dma, dma->size));
        break;
    }

    return found;
}

result_t jdma_alloc(uint32_t size, uint16_t align, void **vaddr, void **paddr, 
    uint16_t flags, jdma_handle *handle)
{
    result_t err;
    jdma_t *dma = NULL; 
#ifdef DEBUG
    uint32_t calc;
#endif

    DBG_I(DJOS_MEM, ("MEM: j_dma_alloc(%ld align %d flags %x)\n",
        size, align, flags));

    /* Handle empty dummy blocks */
    if (size == 0)
    {
        dma = jmalloc(sizeof(struct dma_block_s), M_ZERO);
        if (!dma)
            return UWE_NOMEM;

        DBG_X(DJOS_MEM, ("MEM: Alloc dummy %p\n", dma));

        dma->flags |= BLOCK_DUMMY;

        *handle = (jdma_handle)dma;

#if defined(DEBUG) || defined(CONFIG_MEMPOOL_USAGE_SHOW)
        blocks_used_curr ++;
#endif
        return UWE_OK;
    }

    /* Make sure we allocate aleast DMA_MEM_BLOCK size */
    size = MAX(size, DMA_MEM_BLOCK);  

    /* Make alignment reasonable */
    align = MAX(align, CONFIG_MEMPOOL_ALIGN);

    /* Try to find an existing buffer on the free list */
    dma = find_existing(size, align, flags, 0);
      
    /* If we didn't find a cachable buffer, get a normal one */
    if ((!dma) && (flags & M_CACHABLE))
        dma = find_existing(size, align, (flags & ~M_CACHABLE), 0);

    /* If we didn't find a suitable buffer, allocate a new one */
    if (!dma)
    {
        /* Alloc a new block if nothing matching was found */
        err = dma_block_alloc(size, align, flags, &dma);
        if (err)
        {
#ifdef CONFIG_DMAPOOL_ANY_SIZE
            DBG_V(DJOS_MEM, ("MEM: Attempting free_pool allocation using "
                "M_POOL_ANY_SIZE\n"));

            dma = find_existing(size, align, flags, M_POOL_ANY_SIZE);

            /* If we didn't find a cachable buffer, try for a normal one */
            if (!dma && (flags & M_CACHABLE))
            {
                dma = find_existing(size, align, (flags & ~M_CACHABLE),
                    M_POOL_ANY_SIZE);
            }

            if (dma)
                goto Found;
#endif
            DBG_E(DJOS_MEM, ("MEM: Failed allocating dma item, "
                "size %d align %d flags %x\n", size, align, flags));

#ifdef DEBUG
            dump_dma_freelist();
#endif
            return (err);
        }

#if defined(DEBUG) || defined(CONFIG_MEMPOOL_USAGE_SHOW)
        total_dma_free_items_curr --;
#endif
    }

#ifdef CONFIG_DMAPOOL_ANY_SIZE
Found:
#endif

    if (handle)
	*handle = (jdma_handle)dma;

    if (vaddr)
        *vaddr = jdma_virt_addr(dma, 0);

    if (paddr)
        *paddr = jdma_phys_addr(dma, 0);

    if (flags & M_ZERO)
        j_memset(jdma_virt_addr(dma, 0), 0, size);

    DBG_I(DJOS_MEM, ("MEM: jdma_alloc_done(%p:%p)\n",
        jdma_virt_addr(dma, 0),
        jdma_phys_addr(dma, 0)));

#if defined(DEBUG) || defined(CONFIG_MEMPOOL_USAGE_SHOW)
    total_dma_peak_curr += dma->size;
    blocks_used_curr ++;
#endif

#ifdef CONFIG_MEMPOOL_USAGE_SHOW
    total_dma_peak_max = MAX(total_dma_peak_max, total_dma_peak_curr);
    blocks_used_max = MAX(blocks_used_max, blocks_used_curr);
#endif

#ifdef DEBUG
    /* Check the alignment is as requested */
    calc = (uint32_t)jdma_phys_addr(dma, 0);
    if (calc % align)
    {
        DBG_E(DJOS_MEM, ("MEM: Allocated buffer does not fit requirment\n"));
        return UWE_INVAL;
    }

    if (flags & M_PAGE_ALIGN)
    {
		uint32_t page_end = calc - (calc % PAGE_SIZE) + PAGE_SIZE;

		if (calc + size > page_end)
		{
            DBG_E(DJOS_MEM, ("MEM: Allocated buffer does not fit "
                "requirment buff %x size %d page end 0x%08x\n", calc, size,
                page_end));
            return UWE_INVAL;
        }
    }
#endif

    return UWE_OK;
}

void jdma_free(jdma_handle p)
{
    jdma_t *dma = (jdma_t *)p;
    
#ifdef CONFIG_DMAPOOL_ANY_SIZE
    if (dma->offset)
    {
        /* Restore original buffer */
        dma->buffer.paddr -= dma->offset;
        dma->buffer.vaddr = (void*)((char*)dma->buffer.vaddr - dma->offset);
        dma->offset = 0;
    }
#endif

    DBG_V(DJOS_MEM, ("MEM: jdma_free(%p - [%p:%p] size %ld)\n",
	dma, dma->buffer.vaddr, dma->buffer.paddr, dma->size));

    if (dma->flags & BLOCK_DUMMY)
    {
        if (dma->size)
            DBG_E(DJOS_MEM, ("MEM: Dummy was not reset before being freed\n"));

        DBG_X(DJOS_MEM, ("MEM: Freeing dummy !\n"));
        jfree(dma);

#if defined(DEBUG) || defined(CONFIG_MEMPOOL_USAGE_SHOW)
        blocks_used_curr --;
#endif
        return;
    }

    jdma_add_to_freelist(dma);

#if defined(DEBUG) || defined(CONFIG_MEMPOOL_USAGE_SHOW)
    total_dma_peak_curr -= dma->size;
    blocks_used_curr --;
#endif
}

void jdma_free_all(void)
{
    jdma_t *dma;

    /* Free the blocks */
    for (dma = dma_freelist;
        dma;
        dma = dma_freelist)
    {
        dma_freelist = dma->next;

        if (!(dma->flags & BLOCK_OWNER))
        {
            jfree(dma);
            continue;
        }

        DBG_I(DJOS_MEM, ("MEM: Freeing block %p handle %p alignment %d\n", 
            dma, dma->os_handle, dma->align));

#ifdef CONFIG_MEMPOOL_DMABLE
        jfree(dma->os_handle);
#elif defined(CONFIG_POOL_DMA)
        /* We give the whole pool back on un-init */
#else
        os_dma_free(dma->os_handle);
#endif

        jfree(dma);
    }
}

result_t jos_mem_init(uw_args_t *args)
{
    result_t rc = UWE_OK;
   
    KASSERT(sizeof(uint32_t) <= DMA_MEM_BLOCK,
        ("MEM: Minimal dma alloc buffer is too small (%d) should"
        "be atleast %d\n", DMA_MEM_BLOCK, sizeof(uint32_t)));

#ifdef CONFIG_MEMPOOL
    mempool_init();
#endif

#ifdef CONFIG_MEMPOOL
    pool_init(POOL_VIRTUAL, args->mem_buf, args->mem_buf, args->mem_buf_size);
#endif

#ifdef CONFIG_POOL_DMA
    pool_init(POOL_DMA, args->dma_vbuf, args->dma_pbuf, args->dma_buf_size);
    
# ifdef CONFIG_POOL_DMA_CACHABLE
    pool_init(POOL_DMA_CACHABLE, args->dma_cachable_vbuf, 
        args->dma_cachable_pbuf, args->dma_cachable_size);
# endif
#endif

    return rc;
}

void jos_mem_uninit()
{
#ifdef CONFIG_MEMPOOL
    mempool_uninit();
#endif
}

