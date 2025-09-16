#ifndef INDEX_H
#define INDEX_H

/*** already defined in xdb_common.h
struct _xdb_index;
typedef struct _xdb_index INDEX;
***/

typedef struct _index_client {
	// callback
	XULONG			userdata;
} INDEX_CLIENT;

XSTATUS INDEX_Init
(
	INDEX		**xdb_index,
	INDEX_INIT	*init
);

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
XSTATUS INDEX_Term(INDEX		*xdb_index);
#else
XSTATUS INDEX_Term(void);
#endif
XSTATUS INDEX_GetInit(
	INDEX		*xdb_index,
	INDEX_INIT	**init
);

//
// get the number of items that match the filter
//
XSTATUS INDEX_GetNumItems(
	INDEX		*xdb_index,
	XUSHORT		*num
);

//
// get the record number of the num'th item
//
XSTATUS INDEX_GetItem(
	INDEX		*xdb_index,
	XUSHORT		num,
	XUSHORT		*rec_num
);

//
// get the xdb_index of record rec_num
//
XSTATUS INDEX_GetNum(
	INDEX		*xdb_index,
	XUSHORT		rec_num,
	XUSHORT		*num
);

XSTATUS INDEX_GetFirst(
	INDEX		*xdb_index,
	XUSHORT		*rec_num
);

XSTATUS INDEX_GetLast(
	INDEX		*xdb_index,
	XUSHORT		*rec_num
);

XSTATUS INDEX_GetNext(
	INDEX		*xdb_index,
	XUSHORT		*rec_num
);

XSTATUS INDEX_GetPrev(
	INDEX		*xdb_index,
	XUSHORT		*rec_num
);

XSTATUS INDEX_Refresh(
	INDEX		*xdb_index
);

//
// for dynamic notifications of xdb_index changes - not implemented yet
//

XSTATUS _INDEX_AddClient(
	INDEX			*xdb_index,
	INDEX_CLIENT	*client
);


/************************************************************************************/
/************************************************************************************/
/**										-------									   **/
/**										WARNING									   **/
/**										-------									   **/
/**				   THE FOLLOWING ARE 'FRIEND' FUNCTIONS. DO NOT USE!!			   **/
/************************************************************************************/
/************************************************************************************/

typedef int (*INDEX_SORT)(void *userdata, XUSHORT rec1, XUSHORT rec2);
typedef int (*INDEX_FILTER)(void *userdata, XUSHORT rec);

XSTATUS _INDEX_FilterFromIndex(INDEX *xdb_index, INDEX *src_xdb_index);

XSTATUS _INDEX_CopyFromIndex(INDEX *xdb_index, INDEX *src_xdb_index);

XSTATUS _INDEX_Reposition(
	INDEX		*xdb_index,
	XUSHORT		recnum
);

XSTATUS _INDEX_SetSort(
	INDEX			*xdb_index,
	INDEX_SORT		sort
);

XSTATUS _INDEX_SetFilter(
	INDEX			*xdb_index,
	INDEX_FILTER	filter
);

XSTATUS _INDEX_GetSort(
	INDEX			*xdb_index,
	INDEX_SORT		*sort
);

XSTATUS _INDEX_GetFilter(
	INDEX			*xdb_index,
	INDEX_FILTER	*filter
);

XSTATUS _INDEX_SetUserdata(
	INDEX	*xdb_index,
	void	*data
);

XSTATUS _INDEX_GetUserdata(
	INDEX	*xdb_index,
	void	**data
);
XSTATUS INDEX_GetCursor
(
	INDEX		*xdb_index,
	XDB_CURSOR	**cursor
);
XSTATUS INDEX_SetCursor
(
	INDEX		*xdb_index,
	XDB_CURSOR	**cursor
);
XSTATUS _INDEX_LinkedTbl_isAlloc(INDEX	*xdb_index,XUSHORT row_num,XBOOL *alloc);
XSTATUS INDEX_ResetCursor(INDEX		*xdb_index);


#endif
