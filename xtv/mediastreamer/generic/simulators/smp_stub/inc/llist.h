/* linked list */
typedef struct _llist llist;

/* linked list node */
struct _llist
{
    llist 	*p_next;
    llist 	*p_prev;
    void        *p_data;    
};

/* comparator which can be used to find a node holding specific data in the
   llist. The function should return an  integer  less  than, equal to, or
   greater than zero if p_data1 is found, respectively, to be less than, to
   match, or be greater than p_data2 (similar to strcmp) */  
typedef int (*llist_comparator)(void *p_data1, void *p_data2);

/* adds a new node before the given llist and sets it's data to p_data */
llist *llist_add_before(llist *p_head, void *p_data);

/* finds the first llist node, begining from p_head, that's data equals to 
   p_data (according to the given comparator), or NULL if not found */
llist *llist_find(llist *p_head, llist_comparator comp, void *p_data);

/* get next node in list */
llist *llist_next(llist *p_llist);

/* get previous node in list */
llist *llist_prev(llist *p_llist);

/* remove the given llist from p_llist, return the next node in list */
llist *llist_remove(llist *p_llist);
