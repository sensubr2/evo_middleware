#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "settings.h"
#include "dictionary.h"
#include "list.h"

#define MAX_DICTIONARY_TABLE       32

extern ccl_platform_t *gPlatformIf;

struct ccl_dictionary {
    /** size of dictionary */
    unsigned int size;
    /** dictionary which has ccl_list_t in each table */
    ccl_list_t *htbl;
};

typedef struct {
    /** integer key */
    unsigned int key;
    /** value as a void pointer */
    ccl_entry_t *value;
} ccl_hashbucket_t;

static ccl_hashbucket_t *bucket_create(unsigned int key);
static int bucket_value(int type, void *value, void **newvalue);
static void bucket_destroy(void *data);
static int bucket_compare(void *data, void *key);
static unsigned int hash_index(ccl_dictionary_t *table, unsigned int key);
static unsigned int hash_string(const char *key);

ccl_dictionary_t *ccl_dictionary_create(void)
{
    ccl_dictionary_t *table = (ccl_dictionary_t *) gPlatformIf->mem_alloc(
							sizeof(ccl_dictionary_t));
    if (table == NULL) {
        return NULL;
    }
    table->size = MAX_DICTIONARY_TABLE;

    table->htbl = (ccl_list_t *) gPlatformIf->mem_alloc(table->size * sizeof(ccl_list_t));
    memset(table->htbl, 0, table->size * sizeof(ccl_list_t));

    if (table->htbl == NULL) {
        gPlatformIf->mem_free(table);
        return NULL;
    }
    if (gPlatformIf->mutex_init) {
        /** Create the mutex for list */
        void *mutex = gPlatformIf->mutex_init();
        if (!mutex) {
            fprintf(stderr, "mutex_init returns null\n");
        } else {
            unsigned int index;
            /** Assign the mutex to all the lists in the table */
            for(index = 0; index < table->size; index++)
                table->htbl[index].mutex = mutex;
        }
    }

    return table;
}

void ccl_dictionary_destroy(ccl_dictionary_t *table)
{
    unsigned int i;
    void *mutex;
    if (!table) return;
    mutex = table->htbl[0].mutex;
    for (i = 0; i < table->size; i++) {
        ccl_list_destroy(&table->htbl[i], bucket_destroy);
        table->htbl[i].mutex = NULL;
    }

    /* Destroy the mutex */
    if (mutex) {
        gPlatformIf->mutex_destroy(mutex);
    }
    gPlatformIf->mem_free(table->htbl);
    gPlatformIf->mem_free(table);
}

int ccl_dictionary_tput(ccl_dictionary_t *table, const char* key, void *value, int type)
{
    unsigned int hash, index;
    ccl_hashbucket_t *bucket;
    void *typed_value;

    if (table == NULL) return CCL_ERROR;

    if (key == NULL || *key == 0) return CCL_ERROR;

    if (bucket_value(type, value, &typed_value) != CCL_SUCCESS) {
        /* when the memory is not enough, this will fail */
        return CCL_ERROR;
    }

    /* generates an integer hash key */
    hash = hash_string(key);
    index = hash_index(table, hash);

    /* look for a bucket that has the same has key */
    bucket = (ccl_hashbucket_t *) ccl_list_find(&table->htbl[index], (void *)&hash, bucket_compare);

    /* the same hash key is found in the list, which means that the
       same key is accidentally(or intentionally) used, or the same
       hash is generated from the different key value. */
    if (bucket != NULL) {
        /* Note: some of the data in the bucket may not be freed if it is owned by the caller. */
        ccl_list_remove(&table->htbl[index], (void *)&hash, bucket_compare, bucket_destroy);
    }

    bucket = bucket_create(hash);
    bucket->value->key = ccl_strdup(key);
    bucket->value->type = (int) type;
    bucket->value->value = typed_value;

    ccl_list_add(&table->htbl[index], bucket);

    return CCL_SUCCESS;
}

void *ccl_dictionary_tget(ccl_dictionary_t *table, const char* key)
{
    unsigned int hash = hash_string(key);
    unsigned int index = hash_index(table, hash);
    ccl_hashbucket_t *bucket;
    bucket = (ccl_hashbucket_t *) ccl_list_find(&table->htbl[index], (void *)&hash, bucket_compare);
    if (bucket == NULL) {
        return NULL;
    }
    return bucket->value->value;
}

int ccl_dictionary_put (ccl_dictionary_t *table, const char* key, const char *value)
{
    return ccl_dictionary_tput(table, key, (void*) value, CCL_DICT_TYPE_STRING);
}

const char *ccl_dictionary_get (ccl_dictionary_t *table, const char* key)
{
    return (const char *) ccl_dictionary_tget(table, key);
}

/* if the value is allocated by the caller, it won't be freed */
void ccl_dictionary_remove(ccl_dictionary_t *table, const char *key)
{
    unsigned int ikey = hash_string(key);
    unsigned int index = hash_index(table, ikey);

    ccl_list_remove(&table->htbl[index], (void *) &ikey, bucket_compare, bucket_destroy);
}

int ccl_dictionary_size(ccl_dictionary_t *table)
{
    unsigned int i;
    int size = 0;
    for (i = 0; i < table->size; i++) {
        size += ccl_list_get_size(&table->htbl[i]);
    }
    return size;
}

ccl_entry_t **ccl_dictionary_entries(ccl_dictionary_t *table, int *return_size)
{
    unsigned int i, j, k;
    int total = 0;
    ccl_entry_t **list;
    *return_size = 0;
    for (i = 0; i < table->size; i++) {
        total += ccl_list_get_size(&table->htbl[i]);
    }
    if (total == 0) {
        return NULL;
    }

    list = (ccl_entry_t **) gPlatformIf->mem_alloc((unsigned long) total * sizeof(ccl_entry_t *));
    if (list == NULL) {
        return NULL;
    }
    memset(list, 0, (unsigned long) total * sizeof(ccl_entry_t *));
    for (i = 0, j = 0; i < table->size; i++) {
        int len = 0;
        void **p = ccl_list_get_all(&table->htbl[i], &len);
        if (p == NULL) {
            continue;
        }
        for (k = 0; k < (unsigned int) len; k++) {
            ccl_hashbucket_t *bucket = (ccl_hashbucket_t *) p[k];
            list[j++] = bucket->value;
        }
        gPlatformIf->mem_free(p);
    }
    *return_size = total;
    return list;
}

ccl_hashbucket_t *bucket_create(unsigned int key)
{
    ccl_entry_t *entry;
    ccl_hashbucket_t *bucket = (ccl_hashbucket_t *) gPlatformIf->mem_alloc(
							sizeof(ccl_hashbucket_t));
    if (bucket == NULL) {
        return NULL;
    }
    entry = (ccl_entry_t *) gPlatformIf->mem_alloc(sizeof(ccl_entry_t));
    if (entry == NULL) {
        return NULL;
    }
    entry->key = 0;
    entry->value = 0;
    entry->type = 0;
    bucket->key = key;
    bucket->value = entry;
    return bucket;
}

int bucket_compare(void *data, void *key)
{
    ccl_hashbucket_t *bucket = (ccl_hashbucket_t *) data;
    return (bucket->key == *((unsigned int*)key)) ? 0 : 1;
}

int bucket_value(int type, void *value, void **newvalue)
{
    void *copied = NULL;

    if (type & CCL_DICT_TYPE_ARRAY) {
        int i;
        int num;
        if ((type & CCL_DICT_TYPE_NUMBER) || (type & CCL_DICT_TYPE_BOOL)) {
            int32_t *tmp;
            int32_t *number = (int32_t *) value;
            for (num = 0; number[num] != NUMBER_ARRAY_TERMINATOR; num++) ;
            tmp = (int32_t *) gPlatformIf->mem_alloc(sizeof(int32_t) * ((unsigned long) (num+1)));
            if (tmp == NULL) {
                return CCL_ERROR;
            }
            for (i = 0; i < num; i++) {
                tmp[i] = number[i];
            }
            tmp[i] = NUMBER_ARRAY_TERMINATOR;
            copied = (void *) tmp;
        }
        else if (type & CCL_DICT_TYPE_REAL) {
            double *tmp;
            double *number = (double *) value;
            for (num = 0; number[num] > (double) NUMBER_ARRAY_TERMINATOR; num++) ;
            tmp = (double *) gPlatformIf->mem_alloc(
		sizeof(double) * ((unsigned long) (num+1)));
            if (tmp == NULL) {
                return CCL_ERROR;
            }
            for (i = 0; i < num; i++) {
                tmp[i] = number[i];
            }
            tmp[i] = NUMBER_ARRAY_TERMINATOR;
            copied = (void *) tmp;
        }
        else if (type & CCL_DICT_TYPE_STRING) {
            char **tmp;
            char **str = (char **) value;
            for (num = 0; str[num] != 0; num++) ;
            tmp = (char **) gPlatformIf->mem_alloc(
		sizeof(char*) * ((unsigned long) (num+1)));
            if (tmp == NULL) {
                return CCL_ERROR;
            }
            for (i = 0; i < num; i++) {
                if (str[i] == NULL) {
                    tmp[i] = NULL;
                } else {
                    tmp[i] = ccl_strdup(str[i]);
                }
                if (tmp[i] == NULL) {
                    int j;
                    for (j = 0; j < i; j++) {
                        gPlatformIf->mem_free(tmp[j]);
                    }
                    gPlatformIf->mem_free(tmp);
                    return CCL_ERROR;
                }
            }
            tmp[i] = 0;
            copied = (void *) tmp;
        }
        else if (type & CCL_DICT_TYPE_OBJECT) {
            copied = (void *) value;
        }
        else if (type & CCL_DICT_TYPE_DICTIONARY) {
            ccl_dictionary_t **tmp;
            ccl_dictionary_t **dic = (ccl_dictionary_t **) value;
            for (num = 0; dic[num] != 0; num++) ;
            tmp = (ccl_dictionary_t **) gPlatformIf->mem_alloc(
		sizeof(ccl_dictionary_t *) * ((unsigned long)(num+1)));
            if (tmp == NULL) {
                return CCL_ERROR;
            }
            for (i = 0; i < num; i++) {
                tmp[i] = dic[i];
            }
            tmp[i] = 0;
            copied = (void *) tmp;
        }
    } else {
        switch(type) {
        case CCL_DICT_TYPE_REAL: {
            copied = (void *) gPlatformIf->mem_alloc(sizeof(double));
            if (copied == NULL) {
                return CCL_ERROR;
            }
            *((double *) copied) = (double) *((double*)value);
            break;
        }
        case CCL_DICT_TYPE_NUMBER:
        case CCL_DICT_TYPE_BOOL: {
            copied = gPlatformIf->mem_alloc(sizeof(int32_t));
            if (copied == NULL) {
                return CCL_ERROR;
            }
            *((int32_t *) copied) = (int32_t) ((intptr_t) value);
            break;
        }
        case CCL_DICT_TYPE_STRING: {
            if (value) {
                copied = (void *) ccl_strdup((char *) value);
            } else {
                copied = NULL;
            }
            break;
        }
        case CCL_DICT_TYPE_OBJECT:
            copied = value;
            break;
        case CCL_DICT_TYPE_DICTIONARY:
            copied = value;
            break;
        case CCL_DICT_TYPE_NULL:
            copied = 0;
            break;
        case CCL_DICT_TYPE_ARRAY:
            /* array of array not supported */
            break;
        }
    }

    *newvalue = copied;

    return CCL_SUCCESS;
}

void bucket_destroy(void *data)
{
    ccl_hashbucket_t *bucket = (ccl_hashbucket_t *) data;

    ccl_entry_t *entry = bucket->value;

    if (entry) {
        if (entry->type & CCL_DICT_TYPE_ARRAY) {
            if ((entry->type & CCL_DICT_TYPE_NUMBER) ||
                (entry->type & CCL_DICT_TYPE_REAL) ||
                (entry->type & CCL_DICT_TYPE_BOOL)) {
                gPlatformIf->mem_free(entry->value);
            }
            else if (entry->type & CCL_DICT_TYPE_STRING) {
                char **str = (char **) entry->value;
                int i;
                for (i = 0; str[i] != 0; i++) {
                    gPlatformIf->mem_free(str[i]);
                }
                gPlatformIf->mem_free(str);
            }
            else if (entry->type & CCL_DICT_TYPE_DICTIONARY) {
                ccl_dictionary_t ** dic = (ccl_dictionary_t **) entry->value;
                int i;
                for (i = 0; dic[i] != 0; i++) {
                    ccl_dictionary_destroy(dic[i]);
                }
                gPlatformIf->mem_free(dic);
            }
        } else {
            switch(entry->type) {
            case CCL_DICT_TYPE_STRING:
            case CCL_DICT_TYPE_NUMBER:
            case CCL_DICT_TYPE_REAL:
            case CCL_DICT_TYPE_BOOL:
                gPlatformIf->mem_free(entry->value);
                break;
            case CCL_DICT_TYPE_OBJECT:
            case CCL_DICT_TYPE_NULL:
            case CCL_DICT_TYPE_ARRAY:
                break;
            case CCL_DICT_TYPE_DICTIONARY:
                ccl_dictionary_destroy((ccl_dictionary_t *) entry->value);
                break;
            }
        }

        if (entry->key != NULL) {
            gPlatformIf->mem_free(entry->key);
        }

        gPlatformIf->mem_free(entry);
    }

    gPlatformIf->mem_free(bucket);
}

unsigned int hash_index(ccl_dictionary_t *table, unsigned int key)
{
    return key % table->size;
}

unsigned int hash_string(const char *key)
{
    const char *q;
    unsigned int h;
    h = 5381;
    for (q = key; *q != 0; q++) {
        h = ((h << 5) + h) + (unsigned char) *q;
    }
    return h;
}

static void duplicate_dictionary_impl(ccl_dictionary_t *to, ccl_dictionary_t *from)
{
    int num_list = 0;
    ccl_entry_t **list = ccl_dictionary_entries(from, &num_list);
    int i;

    for (i = 0; i < num_list; i++) {
        ccl_entry_t *p = list[i];
        if (p->type & CCL_DICT_TYPE_ARRAY) {
            if (p->type & CCL_DICT_TYPE_STRING) {
                ccl_dictionary_tput(to, p->key, p->value, CCL_DICT_TYPE_ARRAY|CCL_DICT_TYPE_STRING);
            } else if (p->type & CCL_DICT_TYPE_NUMBER) {
                ccl_dictionary_tput(to, p->key, p->value, CCL_DICT_TYPE_ARRAY|CCL_DICT_TYPE_NUMBER);
            } else if (p->type & CCL_DICT_TYPE_DICTIONARY) {
                ccl_dictionary_t ** dic = (ccl_dictionary_t **) p->value;
                int len;
                for (len = 0; dic[len] != 0; len++) ;
                if (len > 0) {
                    ccl_dictionary_t **t = (ccl_dictionary_t **) gPlatformIf->mem_alloc(
					sizeof(ccl_dictionary_t *) * (unsigned long) (len+1));
                    for (len = 0; dic[len] != 0; len++) {
                        t[len] = ccl_dictionary_create();
                        duplicate_dictionary_impl(t[len], dic[len]);
                    }
                    t[len] = 0;
                    ccl_dictionary_tput(to, p->key, t, CCL_DICT_TYPE_ARRAY|CCL_DICT_TYPE_DICTIONARY);
                    gPlatformIf->mem_free(t);
                }
            }
        } else {
            if (p->type == CCL_DICT_TYPE_STRING) {
                ccl_dictionary_tput(to, p->key, p->value, CCL_DICT_TYPE_STRING);
            } else if (p->type == CCL_DICT_TYPE_NULL) {
                ccl_dictionary_tput(to, p->key, NULL, CCL_DICT_TYPE_NULL);
            } else if (p->type == CCL_DICT_TYPE_NUMBER) {
                int v = CCL_POINTER_TO_NUMBER(p->value);
                ccl_dictionary_tput(to, p->key, CCL_NUMBER_TO_POINTER(v), CCL_DICT_TYPE_NUMBER);
            } else if (p->type == CCL_DICT_TYPE_BOOL) {
                int v = CCL_POINTER_TO_NUMBER(p->value);
                ccl_dictionary_tput(to, p->key, CCL_NUMBER_TO_POINTER(v), CCL_DICT_TYPE_BOOL);
            } else if (p->type == CCL_DICT_TYPE_REAL) {
                double f = (double) (*(double*)(p->value));
                ccl_dictionary_tput(to, p->key, &f, CCL_DICT_TYPE_REAL);
            } else if (p->type == CCL_DICT_TYPE_DICTIONARY) {
                ccl_dictionary_t *t = ccl_dictionary_create();
                duplicate_dictionary_impl(t, (ccl_dictionary_t *) p->value);
                ccl_dictionary_tput(to, p->key, t, CCL_DICT_TYPE_DICTIONARY);
            }
        }
    }

    gPlatformIf->mem_free(list);
}

ccl_dictionary_t *ccl_dictionary_duplicate(ccl_dictionary_t *orig)
{
    ccl_dictionary_t *copy = ccl_dictionary_create();
    duplicate_dictionary_impl(copy, orig);
    return copy;
}

/**
 * Merge two dictionary to new one.
 * - Overwrite newDict's value to old Dictionary if different.
 * - Add newDict's key,pair (element) not available in oldDict.
 * - "merged", output variable indicates the return dictinary instance has change or update with compare to "oldDict".
 * - Return new merged Dictionary instance, should be freed by caller.
 */
ccl_dictionary_t *ccl_dictionary_merge(ccl_dictionary_t *oldDict, ccl_dictionary_t *newDict, int *merged)
{
    int i            = 0;
    int num_list     = 0;
    const char *str1 = NULL;
    const char *str2 = NULL;

    ccl_dictionary_t *rDict  = NULL;

    if(oldDict == NULL || newDict == NULL || merged == NULL) {
        return NULL;
    }

    //Pre-set
    *merged = 0;

    //Create duplicate dictionary with "oldDict" dictionary.
    rDict = ccl_dictionary_duplicate(oldDict);

    //Get entries of newDict.
    ccl_entry_t **list = ccl_dictionary_entries(newDict, &num_list);

    //Compare the New dictionary list with old dictionary list.
    for(i = 0; i < num_list; i++) {

         //Get Entry
         ccl_entry_t *p = list[i];

         //Get Values to compare.
         str1 = ccl_dictionary_get(rDict, p->key);
         str2 = ccl_dictionary_get(newDict, p->key);

         if(str1 == NULL && str2 != NULL) {
             //Add it.
             ccl_dictionary_put(rDict, p->key, str2 );
             *merged = 1;

         } else if (str1 != NULL && str2 != NULL) {
             //Over-write if there is difference.
             if(strcmp(str1, str2)) {
                  ccl_dictionary_put(rDict, p->key, str2);
                  *merged = 1;
             }
         }
    }

    //Free entries
    gPlatformIf->mem_free(list);
    return rDict;
}


ccl_dictionary_t *ccl_dictionary_merge_ext(ccl_dictionary_t *oldDict, ccl_dictionary_t *newDict,
                                           ccl_dictionary_t *oldDelta, ccl_dictionary_t *newDelta, int *merged)
{

    int i            = 0;
    int num_list     = 0;
    const char *str1 = NULL;
    const char *str2 = NULL;

    ccl_dictionary_t *rDict  = NULL;

    if(oldDict == NULL || newDict == NULL || merged == NULL ||
	(oldDelta == NULL)||(newDelta == NULL)) {
        return NULL;
    }

    //Pre-set
    *merged = 0;

    //Create duplicate dictionary with "oldDict" dictionary.
    rDict = ccl_dictionary_duplicate(oldDict);

    //Get entries of newDict.
    ccl_entry_t **list = ccl_dictionary_entries(newDict, &num_list);

    //Compare the New dictionary list with old dictionary list.
    for(i = 0; i < num_list; i++) {

         //Get Entry
         ccl_entry_t *p = list[i];

         //Get Values to compare.
         str1 = ccl_dictionary_get(rDict, p->key);
         str2 = ccl_dictionary_get(newDict, p->key);

         if(str1 == NULL && str2 != NULL) {
             //Add it.
             ccl_dictionary_put(rDict, p->key, str2 );

             //deltaNew
             ccl_dictionary_put(newDelta, p->key, str2);  

             *merged = 1;

         } else if (str1 != NULL && str2 != NULL) {
             //Over-write if there is difference.
             if(strcmp(str1, str2)) {

                  //Delta Value old
                  ccl_dictionary_put(oldDelta, p->key, str1);

                  //Delta Value new
                  ccl_dictionary_put(newDelta, p->key, str2);

                  //New
                  ccl_dictionary_put(rDict, p->key, str2);
                  *merged = 1;
             }
         }
    }

    //Free entries
    gPlatformIf->mem_free(list);
    return rDict;

}
