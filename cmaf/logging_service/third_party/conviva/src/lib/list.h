#ifndef CCLLIST_H
#define CCLLIST_H

typedef struct ccl_list ccl_list_t;

typedef struct ccl_list_node ccl_list_node_t;

/**
 * ccl_list_node_t data structure.
 * It represent the list nodes
 */
struct ccl_list_node {
    void *data;
    ccl_list_node_t *next;
};

/**
 * ccl_list_t data structure.
 * It contains the parameters for entire list
 */
struct ccl_list {
    void            *mutex;
    int             count;
    ccl_list_node_t *head;
};

/**
 * A function to be given to the List for comparison.
 */
typedef int (*list_compare) (void *data, void *input);

/**
 * A function to be given to the List for freeing the data.
 */
typedef void (*list_free) (void *data);

/**
 * A function to be given to the List for printing the data.
 */
typedef void (*list_print) (void *data);

/**
 * Adds data to the List.
 */
extern void ccl_list_add(ccl_list_t* list_handle, void *data);

/**
 * Finds a data by comparing.
 */
extern void *ccl_list_find(ccl_list_t* list_handle, void *data, list_compare func);

/**
 * Removes the data by comparing and freeing.
 */
extern void ccl_list_remove(ccl_list_t* list_handle, void *data, list_compare compare, list_free freefunc);

/**
 * Destroys the List by freeing data with a function provided.
 */
extern void ccl_list_destroy(ccl_list_t* list_handle, list_free func);

/**
 * Prints a list of the data in the List.
 */
extern void ccl_list_print(ccl_list_t* list_handle, list_print func);

/**
 * Returns the size of the List.
 */
extern int ccl_list_get_size(ccl_list_t* list_handle);

/**
 * Returns a list of data in an array of void pointers.
 */
extern void **ccl_list_get_all(ccl_list_t* list_handle, int *size);

#endif /* CCLLIST_H */
