/*
	NOTES:

	1) Insert & Delete are O(n). Can this be improved? Linked List?
	2) The index callback is called for every field change. This is wastefull. See tbl.c
	3) What happens in IndexCallback when a record is deleted in the database?
*/

#include "xdebug_ng.h"
#include "xdb_common.h"

XDEBUG_DEFINE_FILE(__FILE__, XDB)

#define INDEX_NULL	0xFFFF
/*	MSCQ602012:void *memset(void *s, int c, size_t n); 
  *	INDEX_NULL define was used before to reset sorted index no's, but it can not be used in memset,the reason is
  *	memset function truncates the value int c to be memset from int type to unsigned 
  *	char for setting the value n bytes of the object pointed  
  *	by destination pointer s and also as the INDEX_NULL value is of short type it can change in future.	
  *	Hence for the above reasons new define INDEX_NULL_MEMSET_INITIALIZER 
  *	is defined for memset usage in Refresh()
  */
#define INDEX_NULL_MEMSET_INITIALIZER 0xFF


#ifndef min  
#define min(a,b) (((a) < (b)) ? (a) : (b))
#endif


//#define MODULE_TEST

struct _xdb_index {
	INDEX_INIT		*init;
	XUSHORT			*records;	/* map sorted index number to record number */
	XUSHORT			*order;		/* map record number to sorted index number */
	XUSHORT			num_records;
	INDEX_SORT		sort;
	INDEX_FILTER	filter;
	XDB_CURSOR	*cursor;
	void			*user_data;
         XDB_TABLE       *linked_tbl;
};

static int Sort(INDEX *xdb_index, XUSHORT recnum1, XUSHORT recnum2);
static int Filter(INDEX *xdb_index, const XUSHORT rec);
static XSTATUS Refresh(INDEX *xdb_index);


/* MSCQ602012:XOR swap two items of type. */
#define SWAP(a, b, type)					\
{											\
	 *(type *) a  	^= *(type *) b; \
	 *(type *) b 	^= *(type *) a; 	\
	 *(type *) a	^= *(type *) b;	\
}


XSTATUS INDEX_AddClient(INDEX *xdb_index,INDEX_CLIENT *client);
XSTATUS _INDEX_FindRecord(INDEX *xdb_index, XUSHORT	start_num, XUCHAR *props, void **vals, XUCHAR num_vals, XBOOL *found);

static XSTATUS TBLCompareRecords(
	TBL			*tbl,
	XUSHORT		recnum1,
	XUSHORT		recnum2,
	XULONG		prop_id,
	int			*result
)
{
	XDEBUG_DEFINE_FUNC(TBLCompareRecords)

	XSTATUS			status = X_OK;
	XCHAR			*offset1;
	XCHAR			*offset2;

	XDEBUG_ASSERT (tbl);
	XDEBUG_ASSERT (result);

	offset1 =	_TBL_GetPrimary(tbl, recnum1, prop_id);
	offset2 =	_TBL_GetPrimary(tbl, recnum2, prop_id);

	status = _TBL_CompareData(tbl, offset1, offset2, prop_id, result);

	return (status);
}

static int Sort
(
	INDEX	*xdb_index,
	XUSHORT recnum1,
	XUSHORT recnum2
)
{
	XDEBUG_DEFINE_FUNC(Sort)


	char	*expr;
	int		reverse = 0;
	int		res = 0;
	XULONG	prop_id;

	XDEBUG_ASSERT (xdb_index);

	if (xdb_index->sort) {
		res = _XDB_CallSort((void *)xdb_index, (XDB_SORT)xdb_index->sort, recnum1, recnum2);
	}

	else if (xdb_index->init->sort) {

	    expr = (char *) xdb_index->init->sort;

		/* continue until we've exhausted the sort expression or we have a result */

		while (*expr && !res) {

			switch (*expr) {

				case ',':
					expr++;
					break;

				case '-':
					reverse = 1;
					expr++;
					break;

				case 'P':
				case 'p':
					expr++;
					prop_id = *expr;
					expr++;

					TBLCompareRecords(
								xdb_index->init->_tbl,
								recnum1,
								recnum2,
								prop_id,
								&res);

					if (reverse) {
						res = res * -1;
						reverse = 0;
					}
					break;
			}
		}
	}
	else {
		res = recnum2 - recnum1;
	}

	return (res);
}

/* !!! String filters not yet implemented. Awaiting final syntax */
static int Filter(INDEX *xdb_index, const XUSHORT recnum)
{
	int res;

	if (xdb_index->filter) {
		res = _XDB_CallFilter((void *)xdb_index, (XDB_FILTER)xdb_index->filter, recnum);
	}
	else {
		res = 1;
	}
	return (res);
}


 #define swapcode(TYPE, parmi, parmj, n) { 		\
	long i = (long)(n) / sizeof (TYPE); 			\
	register TYPE *pi = (TYPE *) (parmi); 		\
	register TYPE *pj = (TYPE *) (parmj); 		\
	do { 						\
		register TYPE	t = *pi;		\
		*pi++ = *pj;				\
		*pj++ = t;				\
        } while (--i > 0);				\
}

 //qsort
#define SWAPINIT(a, es) swaptype = ((char *)a - (char *)0) % sizeof(long) || \
	es % sizeof(long) ? 2 : es == sizeof(long)? 0 : 1;

static __inline void
swapfunc(a, b, n, swaptype)
	char *a, *b;
	int n, swaptype;
{
	if (swaptype <= 1) 
		swapcode(long, a, b, n)
	else
		swapcode(char, a, b, n)
}

#define swap(a, b)					\
	if (swaptype == 0) {				\
		long t = *(long *)(a);			\
		*(long *)(a) = *(long *)(b);		\
		*(long *)(b) = t;			\
	} else						\
		swapfunc(a, b, (int)es, swaptype)



#define vecswap(a, b, n) 	if ((n) > 0) swapfunc(a, b, n, swaptype)

static __inline char *
med3(a, b, c, cmp, xdb_index)
	char *a, *b, *c;
	int (*cmp)(INDEX *xdb_index, XUSHORT rec1, XUSHORT rec2);	
	INDEX		*xdb_index;
{
	return cmp(xdb_index, *(XUSHORT*)a, *(XUSHORT*)b) < 0 ?
	       (cmp(xdb_index, *(XUSHORT*)b, *(XUSHORT*)c) < 0 ? b : (cmp(xdb_index, *(XUSHORT*)a, *(XUSHORT*)c) < 0 ? c : a ))
              :(cmp(xdb_index, *(XUSHORT*)b, *(XUSHORT*)c) > 0 ? b : (cmp(xdb_index, *(XUSHORT*)a, *(XUSHORT*)c) < 0 ? a : c ));
}

static void
QSort(aa, n, es, cmp, xdb_index)
	void	*aa;
	size_t n, es;
	int (*cmp)(INDEX *xdb_index, XUSHORT rec1, XUSHORT rec2);	
	INDEX		*xdb_index;
{

	
	char *pa, *pb, *pc, *pd, *pl, *pm, *pn;
	int d, r, swaptype, swap_cnt;
	register char *a = aa;

	XDEBUG_DEFINE_FUNC(QSort)

loop:	SWAPINIT(a, es);
	swap_cnt = 0;
	if (n < 7) {
		for (pm = (char *)a + es; pm < (char *) a + n * es; pm += es)
			for (pl = pm; pl > (char *) a && cmp(xdb_index, *(XUSHORT*)(pl - es), *(XUSHORT*)pl) > 0;
			     pl -= es)
				swap(pl, pl - es);
		return;
	}
	pm = (char *)a + (n / 2) * es;
	if (n > 7) {
		pl = (char *)a;
		pn = (char *)a + (n - 1) * es;
		if (n > 40) {
			d = (n / 8) * es;
			pl = med3(pl, pl + d, pl + 2 * d, cmp, xdb_index);
			pm = med3(pm - d, pm, pm + d, cmp, xdb_index);
			pn = med3(pn - 2 * d, pn - d, pn, cmp, xdb_index);
		}
		pm = med3(pl, pm, pn, cmp, xdb_index);
	}
	swap(a, pm);
	pa = pb = (char *)a + es;

	pc = pd = (char *)a + (n - 1) * es;
	for (;;) {
		while (pb <= pc && (r = cmp(xdb_index, *(XUSHORT*)pb, *(XUSHORT*)a)) <= 0) {
			if (r == 0) {
				swap_cnt = 1;
				swap(pa, pb);
				pa += es;
			}
			pb += es;
		}
		while (pb <= pc && (r = cmp(xdb_index, *(XUSHORT*)pc, *(XUSHORT*)a)) >= 0) {
			if (r == 0) {
				swap_cnt = 1;
				swap(pc, pd);
				pd -= es;
			}
			pc -= es;
		}
		if (pb > pc)
			break;
		swap(pb, pc);
		swap_cnt = 1;
		pb += es;
		pc -= es;
	}
	if (swap_cnt == 0) {  /* Switch to insertion sort */
		for (pm = (char *) a + es; pm < (char *) a + n * es; pm += es)
			for (pl = pm; pl > (char *) a && cmp(xdb_index, *(XUSHORT*)(pl - es), *(XUSHORT*)pl) > 0; 
			     pl -= es)
				swap(pl, pl - es);
		return;
	}

	pn = (char *)a + n * es;
	r = min(pa - (char *)a, pb - pa);
	vecswap(a, pb - r, r);
	r = min((size_t)(pd - pc), (size_t)(pn - pd - es));
	vecswap(pb, pn - r, r);
	if ((size_t)(r = pb - pa) > es)
		QSort((void*)a, r / es, es, cmp, xdb_index);
	if ((size_t)(r = pd - pc) > es) { 
		/* Iterate rather than recurse to save stack space */
		a = pn - r;
		n = r / es;
		goto loop;
	}
/*		QSort(pn - r, r / es, es, cmp);*/
}
/*
	Use a binary search to find the order position where a new record should be inserted
*/

static XSTATUS FindPos
(
	INDEX		*xdb_index,
	XUSHORT		new_rec,
	XUSHORT		*position
)
{
	XSTATUS status = X_OK;
	XUSHORT recnum;
	XUSHORT	high;
	XUSHORT low;
	int		retval;

	// deal with empty index case

	if (!xdb_index->num_records) {
		*position = 0;
	}
	else {

		// prime a binary search

		high = xdb_index->num_records;
		low = 0;

		for (;;) {

			*position = low+(high-low)/2;
			recnum = xdb_index->records[*position];
			retval = Sort(xdb_index, new_rec, recnum);

			// if new_rec is greater, then the lowest possible position
			// to insert it is the next one

			if (retval > 0) {
				low = *position + 1;
			}

			// if new_rec is lesser, then the highest possible position
			// to insert it is this one

			if (retval < 0) {
				high = *position;
			}

			// if new_rec is equal then we can insert it here

			if (retval == 0) {
				break;
			}

			if (low >= high) {
				*position = low;
				break;
			}
		}
	}
	return (status);
}

static XSTATUS Delete
(
	INDEX		*xdb_index,
	XUSHORT		position,
	XUSHORT		recnum
)
{
	XSTATUS status = X_OK;
	XUSHORT	i;
    XUSHORT uniqueRecnum=0;
    XUSHORT intRecnum =0,intRecnum_index=0;
    XUSHORT max_records = 0;

    /*Find the internal record number by removing the db id*/
    /*Index in order array is calculated based on internal record number*/
    intRecnum = (recnum & 0x0fff);
    max_records = (xdb_index->init)->_tbl->init->max_records;
    intRecnum_index = max_records+ intRecnum;


	/* Verify index didn't move. This shouldn't happen, but since we saw it in the field, defensive code is added. */
    XDEBUG_ASSERT(xdb_index->records[position] == recnum);

    
    if (recnum > max_records)
    {
        xdb_index->order[intRecnum_index] = INDEX_NULL;
    }
    else
    {
	xdb_index->order[recnum] = INDEX_NULL;
    }

    
	/* verify index not already empty, to avoid wraparound of num_records. 
	This shouldn't happen, but since we saw it in the field, defensive code is added.  */
	XDEBUG_ASSERT(xdb_index->num_records > 0);
	if (xdb_index->num_records == 0)
		return X_ERROR;

	// move all the records after position up 1

	for (i=position; i<xdb_index->num_records-1; i++) {
		recnum = xdb_index->records[i+1];
		xdb_index->records[i] = recnum;
    
        if (recnum > max_records)
        {
            uniqueRecnum = (recnum & 0x0fff);
            xdb_index->order[max_records +uniqueRecnum] = i;
        }

        else
        {
		xdb_index->order[recnum] = i;
	}
	}

	// update the number of records in the index

	xdb_index->num_records--;

	return (status);
}

static XSTATUS Insert
(
	INDEX		*xdb_index,
	XUSHORT		position,
	XUSHORT		new_rec
)
{
	XSTATUS status = X_OK;
	XUSHORT recnum;
	XUSHORT	i;
    XUSHORT max_records;
    XUSHORT uniqueRecnum=0;
    
    max_records = (xdb_index->init->_tbl->init->max_records);

	// move all the records after position down 1

	for (i=xdb_index->num_records; i>position; i--) {
		recnum = xdb_index->records[i-1];
		xdb_index->records[i] = recnum;
        if (recnum > max_records)
        {
                  uniqueRecnum = (recnum & 0x0fff);
                  xdb_index->order[max_records+uniqueRecnum] = i;
        }

        else
            
		xdb_index->order[recnum] = i;


        
	}

	// insert the new one

	xdb_index->records[position]=new_rec;

    if (new_rec > max_records)
    { 
        uniqueRecnum = (new_rec & 0x0fff);
        xdb_index->order[max_records+uniqueRecnum] = position;
    }
    else
    {
	    xdb_index->order[new_rec]=position;
    }
	// update the number of records in the index

	xdb_index->num_records++;

	return (status);
}

static XSTATUS Refresh
(
	INDEX		*xdb_index
)
{
	XDEBUG_DEFINE_FUNC(Refresh)

	XSTATUS		status = X_OK;
	TBL_INIT	*tbl_init;
	INDEX_INIT	*init = xdb_index->init;
	XBOOL		alloc;
	XBOOL		isFilterReq = XTRUE;
	XBOOL		isSortReq = XTRUE;
	XUSHORT		max_records;
	XUSHORT		recnum;
	XUSHORT		i;
	
	XUSHORT    linkedDB = 0;
	XUSHORT    uniqueRecnum=0; /*Unique record numbers should be stored in the index*/
	XUSHORT    DbRecnum=0; 


	status = TBL_GetInit(init->_tbl, &tbl_init);

	if (!status) {

				// transfer the records that meet the filter criteria to the index
		if(!xdb_index->filter)
		{
			isFilterReq = XFALSE;
		}
		if(!xdb_index->sort && !xdb_index->init->sort)
		{
			isSortReq = XFALSE;
		}

		max_records = tbl_init->max_records;
		xdb_index->num_records = 0;

		for (i=0; i<max_records; i++) {
			status = TBL_IsAlloc(init->_tbl, i, &alloc);
			if (!status && alloc && (!isFilterReq || Filter(xdb_index, i))) {
				xdb_index->records[xdb_index->num_records] = i;
				xdb_index->num_records++;
			}
		}

		/* TRANSCODING change*/
		/*### Transcoding change  start ####*/  
		/*If there is a linked table associated with this index, then load the entries
		  from the table.Some of the indexes of xinfo are linked to transcode db*/
		if (xdb_index->linked_tbl != XNULL) 
		{

			/*This index has to get entries from linked table*/
			/*Get the maxinum number of records supported by the table which is linked to this index*/
			XUSHORT	 link_max_record =((xdb_index->linked_tbl)->init)->max_records;

			XDEBUG_LOW_REPORT_2(0," There is a linked table %d with max records  %d \n",xdb_index->linked_tbl,link_max_record);

			for (i=0; i<link_max_record; i++) 
			{
				uniqueRecnum = 0;

				status = TBL_IsAlloc(xdb_index->linked_tbl, i, &alloc);

				linkedDB = xdb_index->init->linked_db_id;

				if (!status && alloc)
				{

					/*Here,Attach  db_id to the recordnum as a prefix and store it.
					  Because we have to store unique program handles in the view
					<-------8bits---><------8bits--->*/
				/*  _________________________________
					|db_id	|       |		|		 |               
					|_______|_______|_______|______ _|*/
					/*Max number of records possible with linked db is 4095*/

                    /*Filter should again work on the unique index*/
					uniqueRecnum = ((linkedDB<<12)|i);
						
					if( Filter(xdb_index, uniqueRecnum)) {



						xdb_index->records[xdb_index->num_records] = uniqueRecnum;
						xdb_index->num_records++;
					}

				}
	}
	
		}
		/*### Transcoding change  end ####*/  
	}

	// sort the filtered records

	if (!status) {
		
		if(isSortReq)
		{
			QSort ((void*)xdb_index->records, (size_t)xdb_index->num_records, sizeof(XUSHORT), Sort, xdb_index);
		}
		// set up the mapping of recnum -> sort-index
		/*MSCQ602012: Optimization*/
		if (xdb_index->linked_tbl != XNULL) 
			max_records = ((xdb_index->linked_tbl)->init)->max_records + tbl_init->max_records;

		memset(&xdb_index->order[0],INDEX_NULL_MEMSET_INITIALIZER, max_records*sizeof(xdb_index->order[0]));
		
		for (i=0; i<xdb_index->num_records; i++)
		 {

			recnum = xdb_index->records[i];
			DbRecnum = 0;
            /*TODO Ideal checking should be with DB ID*/
			if (recnum > init->_tbl->init->max_records)
			{
				DbRecnum = (recnum & 0x0fff);
				/*Remove the DB id */
				xdb_index->order[(init->_tbl->init->max_records)+DbRecnum]=i;

			}
			else
			{
			xdb_index->order[recnum] = i;


			}

		}
	}
	

	return (status);
}

static XSTATUS Reposition(INDEX *xdb_index, XUSHORT recnum)
{
	XSTATUS		status = X_OK;
	INDEX_INIT	*init = xdb_index->init;
	XUSHORT		order;
	XBOOL		filtered = XTRUE;
	XBOOL		was_filtered;
	XBOOL		changed = XFALSE;
	XBOOL		alloc;
	int			retval;

    XUSHORT     intRecnum=0;    /*Internal Record num*/
    XUSHORT     intRecnum_index=0;


	
	// a record in the database has changed. Most changes will have no effect on the sort order.
	// we check if that is the case here as an optimization.

	// if it was filtered out and is now filtered in or vice-versa, that is a change


    /* TRANSCODING change start*/


    /*Remove the DB id from the recnum for getting the selection from order array*/
    intRecnum = (recnum & 0x0fff);
    intRecnum_index = (init->_tbl)->init->max_records + intRecnum;

     
    if (recnum < (init->_tbl)->init->max_records)
    {
	order = xdb_index->order[recnum];
    }
    else if (xdb_index->linked_tbl)
    {
         order = xdb_index->order[intRecnum_index];
    }
    else
    {
         order = INDEX_NULL;
    }

		
	
    /* TRANSCODING change end */
	was_filtered = (XBOOL)(order != INDEX_NULL);

	/* TRANSCODING change*/

	/*Recnum received here can be part of linked table also*/
	if (recnum < (init->_tbl)->init->max_records)
	{
	status = TBL_IsAlloc(init->_tbl, recnum, &alloc);

	}
	else
	{
		/*check in linked table */
		/*to remove the hardcoding here*/


         /*Allocation has to be checked, only if the index has a linked table */
         if (xdb_index->linked_tbl != XNULL)
         {
                status = TBL_IsAlloc(xdb_index->linked_tbl, intRecnum, &alloc);
         }
         else
         {
             /*recnum belongs to linked database used by other indexes*/
             /*For this index,there is no linking and hence cannot check allocation*/
             /*and also it doesnt belong here*/
             alloc = XFALSE;


         }
         

	}
    
	filtered = I2XBOOL(alloc && Filter(xdb_index, recnum));

    
	if ( was_filtered != filtered )
		changed = XTRUE;



	// if it was filtered in and is still filtered in, see if has changed position

	if (!changed && was_filtered && filtered) {

		// if it's not the first item, see if it is still greater than the one before it

		if (order > 0) {
			retval = Sort(xdb_index, recnum, xdb_index->records [order - 1]);
			if (retval < 0)
				changed = XTRUE;
		}

		// if it's not the last item, see if it is still less than the one after it

		if (order < (xdb_index->num_records-1)) {
			retval = Sort(xdb_index, recnum, xdb_index->records [order + 1]);
			if (retval > 0)
				changed = XTRUE;
		}
	}

	if (changed) {

		// Need to remove the record and re-insert it
		/*Debug print to be removed*/

		if (order != INDEX_NULL)
		{

			Delete (xdb_index, order, recnum);

		}

		if (filtered) {
			FindPos (xdb_index, recnum, &order);
			Insert (xdb_index, order, recnum);
		}
	}



	return (status);
}

static XSTATUS IndexCallback(void *userdata, XUSHORT recnum)
{
	return ( Reposition((INDEX *)userdata, recnum ));
}


XSTATUS INDEX_Init
(
	INDEX		**xdb_index,
	INDEX_INIT	*init
)
{
	XDEBUG_DEFINE_FUNC(INDEX_Init)

	XSTATUS	status = X_OK;
	XUSHORT	max_records;
	TBL_INIT *tbl_init;

	/* Transcoding change start */
	TBL *linked_tbl =XNULL;
	TBL *temp     =XNULL; 
	/* Transcoding change  end */ 

	XDEBUG_ASSERT (xdb_index && init && init->_tbl);


	// allocate space for the index control structure

	TBL_GetInit(init->_tbl, &tbl_init);
	max_records = tbl_init->max_records;
	(*xdb_index) = (INDEX *)DBPORT_Calloc(sizeof(INDEX),1);
	(*xdb_index)->init = (INDEX_INIT *)DBPORT_Calloc(sizeof(INDEX_INIT), 1);


	memcpy((*xdb_index)->init, init, sizeof(INDEX_INIT));

	/*Check from the index init, if this index should contain the entries from the linked database*/
	if (init->linked_db_id !=  XDB_NO_LINK)
	{
		/*Need to link this view to a DB eg)transcode*/

		XDEBUG_LOW_REPORT_1(0u,"There is a linked db %d",(init->linked_db_id));
		/*Get the address of the table to be linked*/
		status = XDB_GetLinkedTbl(init->linked_db_id,0,&temp) ;
		(*xdb_index)->linked_tbl =  temp;
		linked_tbl = (*xdb_index)->linked_tbl;

		if ((status == X_OK ) && (linked_tbl != XNULL))
		{
			/*Changing the number of records to hold  entries of both tables*/
			max_records = (tbl_init->max_records)+(linked_tbl)->init->max_records;
			//printf(" SABITHA new max records =%d , tbl_int max%d , linked max =%d \n",max_records,(tbl_init->max_records),(linked_tbl->init)->max_records);
		}
		else
		{
			/*Error as we are not able to find a valid table for linking. Check the configuration*/
			XDEBUG_ASSERT(linked_tbl != XNULL);
		}

	}  
	else
	{
		(*xdb_index)->linked_tbl = XNULL;

	}

	/*Allocate record and order array depending on max_records. If there is no linking supported, then max_records = maximum records supported by table.
	  If linking is supported then max_records will be sum of "max no of records" supported by own table,and linked table*/
	(*xdb_index)->records = (XUSHORT *)DBPORT_Calloc(sizeof(XUSHORT), max_records);
	(*xdb_index)->order = (XUSHORT *)DBPORT_Calloc(sizeof(XUSHORT), max_records);
	(*xdb_index)->cursor = XNULL;

	Refresh(*xdb_index);


	// if auto-update, register for change notify

	if (init->flags & INDEX_AUTO)
		status = TBL_AddClient ( init->_tbl, *xdb_index, IndexCallback );

	return (status);
}
#ifdef XTVSER_FEATURE_SAFE_REMOVAL

XSTATUS INDEX_Term(INDEX		*xdb_index)
{
	XSTATUS	status = X_OK;

    if(xdb_index == NULL)
        return status;


    if (xdb_index->init  != XNULL)
	{
        DBPORT_Free(xdb_index->init );

    }

    if (xdb_index->records  != XNULL)
	{
        DBPORT_Free(xdb_index->records );

    }
     
    if (xdb_index->order  != XNULL)
	{
        DBPORT_Free(xdb_index->order );

    }
	return (status);
}
#else

XSTATUS INDEX_Term(void)
{
	XSTATUS	status = X_OK;

	return (status);
}
#endif

XSTATUS INDEX_GetInit
(
	INDEX		*xdb_index,
	INDEX_INIT	**init
)
{
	XDEBUG_DEFINE_FUNC(INDEX_GetInit)

	XSTATUS status = X_OK;

	XDEBUG_ASSERT (xdb_index && init);

	*init = xdb_index->init;

	return (status);
}

XSTATUS INDEX_GetCursor
(
	INDEX		*xdb_index,
	XDB_CURSOR	**cursor
)
{
	XDEBUG_DEFINE_FUNC(INDEX_GetCursor)
	XSTATUS status = X_OK;

	XDEBUG_ASSERT (xdb_index && cursor);
	*cursor = xdb_index->cursor;

	return (status);
}

XSTATUS INDEX_SetCursor
(
	INDEX		*xdb_index,
	XDB_CURSOR	**cursor
)
{
	XDEBUG_DEFINE_FUNC(INDEX_SetCursor)
	XSTATUS status = X_OK;

	XDEBUG_ASSERT (xdb_index && cursor);
	xdb_index->cursor = *cursor;

	return (status);
}

XSTATUS INDEX_ResetCursor(INDEX		*xdb_index)
{

	XDEBUG_DEFINE_FUNC(INDEX_ResetCursor)
    XDEBUG_ASSERT (xdb_index);

	xdb_index->cursor = XNULL;
    xdb_index->filter = XNULL;
    xdb_index->sort = XNULL;

    return X_OK;


}

XSTATUS INDEX_GetNumItems
(
	INDEX		*xdb_index,
	XUSHORT		*num
)
{
	XDEBUG_DEFINE_FUNC(INDEX_GetNumItems)

	XDEBUG_ASSERT (xdb_index && num);

	*num = xdb_index->num_records;

	return (X_OK);
}

XSTATUS INDEX_GetItem
(
	INDEX		*xdb_index,
	XUSHORT		num,
	XUSHORT		*rec_num
)
{
	XDEBUG_DEFINE_FUNC(INDEX_GetItem)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT (xdb_index && rec_num);

//	XDB_ASSERT2 (num < index->num_records, W_XDB_INVALID_INDEX);
    if (num >= xdb_index->num_records){
	    XDEBUG_LOW_REPORT_1(0u, "Record number %d doesn't exist in this index\n",num);
		stat = W_XDB_INVALID_INDEX;
   
	} else 
	*rec_num = xdb_index->records[num];

	return stat;
}

XSTATUS INDEX_GetNum
(
	INDEX		*xdb_index,
	XUSHORT		rec_num,
	XUSHORT		*num
)
{
	XDEBUG_DEFINE_FUNC(INDEX_GetNum)

	XSTATUS stat = X_OK;
    XUSHORT max_records;

    XUSHORT order_index = 0;

	XDEBUG_ASSERT (xdb_index && num);


    /*Transcoding change*/    
    max_records = (xdb_index->init->_tbl->init->max_records);

    order_index = (rec_num < max_records)?(rec_num):(max_records+(rec_num & 0x0fff));

    if (xdb_index->order[order_index] == INDEX_NULL)
	   stat = X_ERROR;

   
    if (stat == X_OK)
	    *num = xdb_index->order[order_index];

	return stat;
}

XSTATUS INDEX_GetFirst
(
	INDEX		*xdb_index,
	XUSHORT		*rec_num
)
{
	XDEBUG_DEFINE_FUNC(INDEX_GetFirst)

	XSTATUS		status = X_OK;

	XDEBUG_ASSERT (xdb_index && rec_num);

	if (xdb_index->num_records == 0) {
		status = X_ERROR;
	} else {
		*rec_num = xdb_index->records[0];
	}
	return (status);
}

XSTATUS INDEX_GetLast
(
	INDEX		*xdb_index,
	XUSHORT		*rec_num
)
{
	XDEBUG_DEFINE_FUNC(INDEX_GetLast)

	XSTATUS		status = X_OK;

	XDEBUG_ASSERT (xdb_index && rec_num);

	if (xdb_index->num_records == 0) {
		status = X_ERROR;
	} else {
		*rec_num = xdb_index->records[xdb_index->num_records -1];
	}
	return (status);
}

XSTATUS INDEX_GetNext
(
	INDEX		*xdb_index,
	XUSHORT		*rec_num
)
{
	XDEBUG_DEFINE_FUNC(INDEX_GetNext)

	XSTATUS		status;
	XUSHORT		num;

	XDEBUG_ASSERT (xdb_index && rec_num);

	status = INDEX_GetNum(xdb_index, *rec_num, &num);

	if (!status) {
		num++;
		if (num < xdb_index->num_records) {
			status = INDEX_GetItem(xdb_index, num, rec_num);
		}
		else {
			status = X_ERROR;
		}
	}

	return (status);
}

XSTATUS INDEX_GetPrev
(
	INDEX		*xdb_index,
	XUSHORT		*rec_num
)
{
	XDEBUG_DEFINE_FUNC(INDEX_GetPrev)

	XSTATUS		status;
	XUSHORT		num;

	XDEBUG_ASSERT (xdb_index && rec_num);

	status = INDEX_GetNum(xdb_index, *rec_num, &num);

	if (!status) {
		if (num > 0) {
			num--;
			status = INDEX_GetItem(xdb_index, num, rec_num);
		}
		else {
			status = X_ERROR;
		}
	}

	return (status);
}

XSTATUS INDEX_AddClient
(
	INDEX			*xdb_index,
	INDEX_CLIENT	*client
)
{
	XDEBUG_DEFINE_FUNC(INDEX_AddClient)

	XDEBUG_ASSERT (xdb_index && client);
	if(xdb_index == XNULL || client == XNULL)
		return(X_ERROR);

	return (X_OK);
}


XSTATUS _INDEX_SetSort
(
	INDEX			*xdb_index,
	INDEX_SORT		sort
)
{
	XDEBUG_DEFINE_FUNC(_INDEX_SetSort)

	XSTATUS status = X_OK;

	XDEBUG_ASSERT (xdb_index);
	xdb_index->sort = sort;

	return (status);
}

XSTATUS _INDEX_SetFilter
(
	INDEX			*xdb_index,
	INDEX_FILTER	filter
)
{
	XDEBUG_DEFINE_FUNC(_INDEX_SetFilter)

	XSTATUS status = X_OK;

	XDEBUG_ASSERT (xdb_index);
	xdb_index->filter = filter;

	return (status);
}

XSTATUS _INDEX_GetSort
(
	INDEX			*xdb_index,
	INDEX_SORT		*sort
)
{
	XDEBUG_DEFINE_FUNC(_INDEX_GetSort)

	XSTATUS status = X_OK;

	XDEBUG_ASSERT (xdb_index);
	*sort = xdb_index->sort;

	return (status);
}

XSTATUS _INDEX_GetFilter
(
	INDEX			*xdb_index,
	INDEX_FILTER	*filter
)
{
	XDEBUG_DEFINE_FUNC(_INDEX_GetFilter)

	XSTATUS status = X_OK;

	XDEBUG_ASSERT (xdb_index);
	*filter = xdb_index->filter;

	return (status);
}

XSTATUS INDEX_Refresh
(
	INDEX		*xdb_index
)
{
	return (Refresh(xdb_index));
}
 
XSTATUS _INDEX_FilterFromIndex(INDEX *xdb_index, INDEX *src_xdb_index)
{
	XSTATUS		status = X_OK;
	XBOOL 		isFilterReq = XTRUE;
	XUSHORT		i;
	TBL_INIT	*tbl_init;
	INDEX_INIT	*init = xdb_index->init;
	int max_records=0;
	XUSHORT recnum ;
	XUSHORT	uniqueRecnum;

	XDEBUG_DEFINE_FUNC(_INDEX_FilterFromIndex)

    /*Verfiy that copy happens only across same sized indexes*/


	status = TBL_GetInit(init->_tbl, &tbl_init);
	if(!status)
	{



    
        XDEBUG_ASSERT((xdb_index->linked_tbl == XNULL && 
                       src_xdb_index->linked_tbl== XNULL)||
                       (xdb_index->linked_tbl != XNULL &&
                       src_xdb_index->linked_tbl!= XNULL ));
        
		if(!xdb_index->filter)
			isFilterReq = XFALSE;
		
		xdb_index->num_records = 0;
		for (i=0; i<src_xdb_index->num_records; i++) 
		{
			if (!isFilterReq || Filter(xdb_index, src_xdb_index->records[i])) 
             {
				xdb_index->records[xdb_index->num_records] = src_xdb_index->records[i];
				xdb_index->num_records++;
			}
		}
		if (xdb_index->linked_tbl != XNULL)
        {      
			max_records = ((xdb_index->linked_tbl)->init)->max_records + 
	              (tbl_init->max_records);
		}
        else
        {
			max_records = (tbl_init->max_records);
        }
		memset(&xdb_index->order[0],INDEX_NULL_MEMSET_INITIALIZER, max_records *sizeof(xdb_index->order[0]));


		/*change this */
		for (i=0; i<xdb_index->num_records; i++) {
	

			recnum = xdb_index->records[i];
			uniqueRecnum = 0;
		
			if (recnum > init->_tbl->init->max_records)
			{
				uniqueRecnum = (recnum & 0x0fff);
				
				/*Remove the DB id */
				xdb_index->order[(init->_tbl->init->max_records)+uniqueRecnum]=i;

			}
			else
			{
				xdb_index->order[recnum] = i;
			}

	
		}


	}

	return status;
}

XSTATUS _INDEX_CopyFromIndex(INDEX *xdb_index, INDEX *src_xdb_index)
{
   	XDEBUG_DEFINE_FUNC(_INDEX_CopyFromIndex)
	XSTATUS		status = X_OK;
	TBL_INIT	*tbl_init;
	INDEX_INIT	*init = xdb_index->init;
	int copySize =0;



	status = TBL_GetInit(init->_tbl, &tbl_init);

    /*Verfiy that copy happens only across same sized indexes*/

    XDEBUG_ASSERT((xdb_index->linked_tbl == XNULL && 
                  src_xdb_index->linked_tbl== XNULL)||
                  (xdb_index->linked_tbl != XNULL && 
                  src_xdb_index->linked_tbl!= XNULL ));
    
	if (xdb_index->linked_tbl != XNULL)
		copySize= ((xdb_index->linked_tbl)->init)->max_records + 
		            (tbl_init->max_records);
	else 
		copySize= (tbl_init->max_records);

	
	if(!status)
	{
		memcpy(&xdb_index->records[0],&src_xdb_index->records[0],copySize*sizeof(xdb_index->records[0]));
		memcpy(&xdb_index->order[0],&src_xdb_index->order[0],copySize*sizeof(xdb_index->order[0]));

		xdb_index->num_records = src_xdb_index->num_records;
		


	}

	return status;
}

XSTATUS _INDEX_Reposition
(
	INDEX		*xdb_index,
	XUSHORT		recnum
)
{
	XDEBUG_DEFINE_FUNC(_INDEX_Reposition)

	XSTATUS		status;
	TBL_INIT	*tbl_init;
	INDEX_INIT	*init = xdb_index->init;

	XDEBUG_ASSERT (xdb_index && init);

	status = TBL_GetInit(init->_tbl, &tbl_init);
    /*### Transcoding change  start ####*/  

	//XDEBUG_ASSERT (recnum < tbl_init->max_records); //TO BE removed.
    /*### Transcoding change  end ####*/  

	if (!status)
		status = Reposition(xdb_index, recnum);




	return (status);
}

XSTATUS _INDEX_LinkedTbl_isAlloc(INDEX	*xdb_index,XUSHORT row_num,XBOOL *alloc)
{
	XDEBUG_DEFINE_FUNC(_INDEX_LinkedTbl_isAlloc)

    XSTATUS stat;

	row_num = (row_num & 0x0FFF);
	
    if (xdb_index->linked_tbl != XNULL)
	    stat= TBL_IsAlloc(xdb_index->linked_tbl, row_num,alloc );
    else
    {
        
        XDEBUG_ASSERT(xdb_index->linked_tbl != XNULL);
        stat = X_ERROR;
    }
    return stat;

}


/*Instead of find, why not add another client filter?!*/
/*because it's temporary? No.*/

// XSTATUS INDEX_Find
// (
// )
// {
// 	XSTATUS		status = X_ERROR;
// 
// 	return (status);
// }

XSTATUS _INDEX_SetUserdata
(
	INDEX	*xdb_index,
	void	*data
)
{
	xdb_index->user_data = data;
	return (X_OK);
}

XSTATUS _INDEX_GetUserdata
(
	INDEX	*xdb_index,
	void	**data
)
{
	*data = xdb_index->user_data;
	return (X_OK);
}


//
// search the index for a record with specific property values
//
// This function should be eliminated.
// What we really want here is an expression though we may not want to pay for parsing...
// '(' 'P' 1 '>' Num(12345) ')' '&&'
//

XSTATUS _INDEX_FindRecord(
	INDEX			*xdb_index,
	XUSHORT			start_num,
	XUCHAR			*props,
	void			**vals,
	XUCHAR			num_vals,
	XBOOL			*found
)
{
	XUSHORT			i, j;
	XCHAR			*data;
	XSTATUS			status = X_OK;
	int				res;
	TBL				*tbl = xdb_index->init->_tbl;

	*found = XFALSE;
	res = 0;

	for (i=start_num; i<xdb_index->num_records && !(*found); i++) {
		for (j=0; j<num_vals && !status && !res; j++) {
			data   = _TBL_GetPrimary( tbl, xdb_index->records[i], props[j] );
			status = _TBL_CompareData( tbl, data, vals[j], props[j], &res);
		}
		if (j == num_vals) {
			*found = XTRUE;
		}
	}
	return (status);
}


#ifdef MODULE_TEST

#define NAME	1
#define NUMBER  2
#define ADDRESS 3
#define NULLMAP	4

int sort(INDEX *xdb_index, const XUSHORT *rec1, const XUSHORT *rec2)
{
	XSTATUS		status = X_OK;
	INDEX_INIT	*init;
	XCHAR		str1[40];
	XCHAR		str2[40];

	INDEX_GetInit (xdb_index, &init);

	status = TBL_GetSetProp( init->tbl, *rec1, NAME, 0, str1, XELEMS(str1), XFALSE);
	status = TBL_GetSetProp( init->tbl, *rec2, NAME, 0, str2, XELEMS(str1), XFALSE);

	return (strcmp(str1, str2));
}

int filter(INDEX *xdb_index, const XUSHORT rec)
{
	return (1);
}

XSTATUS INDEX_Test()
{

	TBL_PROP props[] = {
		{ NAME,		TBL_PROP_CHAR	| TBL_PROP_STRING | TBL_PROP_PRIMARY, 40 },
		{ NUMBER,	TBL_PROP_USHORT	| TBL_PROP_PRIMARY,	3 },
		{ ADDRESS,	TBL_PROP_CHAR	| TBL_PROP_STRING,	100 },
		{ NULLMAP,	TBL_PROP_ULONG	| TBL_PROP_NULLMAP | TBL_PROP_PRIMARY, 1 },
	};

	TBL_INIT init = {
		0,				// XUSHORT		index;
		0,				// XULONG		schema;
		"c:/test.dbf",	// XSTRING		filename;
		XELEMS(props),	// XUCHAR		num_props;
		props,			// TBL_PROP		*props;
		10,				// XSHORT		max_records;
		3,				// XSHORT		max_cached;
		5,				// XUCHAR		max_indexes;
		5000,			// XLONG		max_lock_milli;
		10000			// XLONG		flush_milli;
	};

	INDEX_INIT index_init = {
		NULL,
		sort,
		filter,
		INDEX_AUTO,
		5
	};


	XUSHORT	i;
	XCHAR	nums[] = { 5,3,7,9,0,2,1,4,6,8 };
	XUSHORT recnum;
	XUSHORT num_items;
	XSTATUS status;
	TBL		*tbl;
	INDEX   *xdb_index;

	XCHAR	str[40];

	status = TBL_Init(&tbl, &init);

	// test basic sort/filter. In this test we make sure that an index is created correctly
	// at initialization

	// first write 5 records out of order alphabetically

	for (i=0; i<5; i++) {
		sprintf (str, "Reuven [%d]", nums[i]);
		status = TBL_AllocRec( tbl, &recnum);
		status = TBL_GetSetProp( tbl, recnum, NAME, 0, str, XELEMS(str), XTRUE);
	}

	// create an index on this database that sorts alphabetically

	index_init.tbl = tbl;
	INDEX_Init(&xdb_index, &index_init);

	// write 5 more records out of order alphabetically
	// these will invoke the index auto-update

	for (i=5; i<10; i++) {
		sprintf (str, "Reuven [%d]", nums[i]);
		status = TBL_AllocRec( tbl, &recnum);
		status = TBL_GetSetProp( tbl, recnum, NAME, 0, str, XELEMS(str), XTRUE);
	}

	// dump the sorted index

	INDEX_GetNumItems(xdb_index, &num_items);
	for (i=0; i<num_items; i++) {
		INDEX_GetItem(xdb_index, i, &recnum);
		status = TBL_GetSetProp( tbl, recnum, NAME, 0, str, XELEMS(str), XFALSE);
		//printf("%s\n", str);
	}

	return (status);
}

#endif
