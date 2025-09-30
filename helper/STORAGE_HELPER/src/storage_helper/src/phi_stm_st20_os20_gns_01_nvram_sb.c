#include <sys/types.h>

/* private include */
#include <storage_priv.h>


/**
 * @brief Super Block data
 */
static const unsigned char dataarray[] ={ \
78,68,78,86,16,2,100,40,5,103,238,0,0,1,16,0,17,255,114,243,0,0,1,18,0,18,127,108,225,0,0
,1,18,128,29,127,121,243,0,0,1,29,128,29,255,115,226,0,0,1,30,0,31,255,0,0,0,0,0,0,0,0,0
,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};

unsigned char *nvramfs_sb = (unsigned char*) dataarray; /**< @brief Pointer to Super Block Data */
size_t nvramfs_sbsize = sizeof(dataarray); /**< @brief Size of Super Block */
#ifdef _STORAGE_NVRAMFS_SUPERBLOCK_OFFSET
off_t nvramfs_sboffset = _STORAGE_NVRAMFS_SUPERBLOCK_OFFSET;   /**< @brief Super Block starting offset */
#else
off_t nvramfs_sboffset = 3746; /**< @brief Super Block starting offset */
#endif
