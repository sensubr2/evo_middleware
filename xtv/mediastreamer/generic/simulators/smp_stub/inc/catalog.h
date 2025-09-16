#ifndef _CATALOG_H_
#define _CATALOG_H_


typedef struct _catalog_entry catalog_entry; /*!< @brief one  catalog entry (stream file)  */

/**
 * @brief catalog entry object
 */
struct _catalog_entry
{
    char  *p_name; /*!< @brief  file name */
};

#define MAX_PATH 256 	/*!< @brief max length of path */


/* function declarations */
/** 
 * @brief create a new catalog. Note this function uses malloc() to allocate
 * object, you must call release_catalog() to free it afterwards.
 * 
 * @param[in] base_dir directory to look for stream files under {SIZENULL SIZECONST(MAX_PATH)}
 * 
 * @return 0 on success, -1 on failure
 */
int create_catalog(const char *base_dir);

/** 
 * @brief release a catalog
 * 
 */
void release_catalog(void);

/** 
 * @brief print the whole catalog
 * 
 */
void print_catalog(void);

/** 
 * @brief gets a specific catalog entry
 * 
 * @param[in] i id of entry to retrieve
 * 
 * @return name of catalog entry (stream file name)
 */
const char *get_catalog_entry(int i);

/** 
 * @brief changes forward slashes to backwards ones, this is done in place.
 * 
 * @param[in] path given path {SIZENULL SIZECONST(MAX_PATH)}
 * 
 * @return pointer to same path, after it is fixed
 */
char *BackSlashify(char *path);

#endif /* _CATALOG_H_ */
