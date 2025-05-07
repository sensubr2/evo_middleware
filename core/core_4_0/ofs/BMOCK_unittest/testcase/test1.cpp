#include <StdAfx.h>
#include "testcases.h"
using namespace bmock;


int tmp;
static UBYTE    *obj_name           = (UBYTE *)"ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890";
static UBYTE    *open_md            = (UBYTE *)"open_mode";
static int      status_exp          = OK;
static const char s_str[] = "qwertyuiop[]";
static char s_str_exp[] = "asdfghjkl;'zxcvbnm,.";
struct test_arg 
{
    test_arg()
    {
        strcpy(buf, s_str);
    }
    static const size_t L = sizeof(s_str_exp);
    static const int obj_size = 200;
    char buf[L];
    OBJ_TAG obj_tag;
    int status;
};

BMOCK_TEST(test_arg, test_char_OK) 
{
    BMOCK_CREATE_FUNCTION_MOCK(APIOfsObjectOpen123);
    BMOCK_EXPECT(APIOfsObjectOpen123(in_out_str(s_str, s_str_exp)));
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(APIOfsObjectOpen123(buf));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(mismatch_at(buf, buf+L, s_str_exp), L);
}

/********************************************************/
struct tst_argument 
{
    tst_argument()
    :z_actual(0)
    {}
    static const int x = 2;
    static const int y = 3;
    static const int z = 5;

    int z_actual;
};

BMOCK_TEST(tst_argument, test_calc_OK) 
{
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(z_actual = APIOfsObjectOpen456(x,y));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(z, z_actual);
}

/***************************************************************/
/******* *UT_1_open: test case for invalid scheme **************/
/***************************************************************/
BMOCK_TEST(test_arg, test_invalid_obj_name) 
{
    status_exp  = OK;
    obj_name    = (UBYTE *)"file:myfile.log";

    open_md     = (UBYTE *)"r";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    obj_name    = (UBYTE *)"dsmcc:myfile.log";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    obj_name    = (UBYTE *)"http:/myfile.log";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    obj_name    = (UBYTE *)"https:/myfile.log";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
    
    obj_name    = (UBYTE *)"archive://myfile.log";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    obj_name    = (UBYTE *)"a:/myfile.log";

    status_exp = ERR_OFS_INVALID_SCHEME;
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}

/***************************************************************/
/******* *UT_1_open: test case for invalid scheme **************/
/***************************************************************/
BMOCK_TEST(test_arg, test_int_dirAction) 
{
    status_exp  = FFS_ERR_PARAMETER;
    
    obj_name    = NULL;
  
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIFFS_DeleteDirectory((unsigned char *)obj_name));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    obj_name    = (UBYTE *)"";

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIFFS_DeleteDirectory(obj_name));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    obj_name    = NULL;
  
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIFFS_CreateDirectory((unsigned char *)obj_name));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    obj_name    = (UBYTE *)"";

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIFFS_CreateDirectory(obj_name));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}


/***************************************************************/
/******* *UT_1_open: test case for invalid scheme **************/
/***************************************************************/
BMOCK_TEST(test_arg, test_int_BFSOpen) 
{
    status_exp  = BFS_VALUE_INVALID;
    BFS_FILE*	fp = NULL;
	BFS_FILE*	ex = NULL;
    obj_name    = NULL;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(fp = BFS_API_Open((const char *)obj_name, (BFS_FILE_MODE_SUPPORTED)READWRITE_WRITE_FROM_EOF));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(ex, fp);

    obj_name = (UBYTE *)"a://abc";

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(fp = BFS_API_Open((const char *)obj_name, (BFS_FILE_MODE_SUPPORTED)READWRITE_WRITE_FROM_EOF));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(ex, fp);

    obj_name = (UBYTE *)"x://abc";

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(fp = BFS_API_Open((const char *)obj_name, (BFS_FILE_MODE_SUPPORTED)READWRITE_WRITE_FROM_EOF));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(ex, fp);
}

/***************************************************************/
/******* *UT_1_open: test case for invalid scheme **************/
/***************************************************************/
void* x_Push(SECTOR_FREE_LIST_STACK *self)
{
	return NULL;
}
void* y_Push(SECTOR_FREE_LIST_STACK *self)
{
	return (void*)&tmp;
}


BMOCK_TEST(test_arg, test_int_BFSWr) 
{
    typedef struct _bfs_file_
    {
        char                     fname[BFS_MAX_FILE_NAME_LEN];
        UINT                     size;
        ULONG                    created_time;
        ULONG                    offset;
        BFS_FILE_MODE_SUPPORTED  mode;
        void                     *partition;
        FILE_SECTOR_TABLE        *sectorTable;
    } BFS_FILE_INFO;

    typedef struct tagBfsPartition
    {
        SECTOR_FREE_LIST_STACK  free_sector;
        OS_EVENT                *mutex;
        ULONG                   sector_size;
        ULONG                   number_of_sectors;
        ULONG                   max_no_of_files;
        ULONG                   max_sectors_per_file;
        BFS_STATUS              bfs_status;
        ULONG                   free_memory_available;
        ULONG                   max_memory_allocated;
        ULONG                   max_file_size;
        char                    drive[3];
    } BFS_PARTITION;
    
    FILE_SECTOR_TABLE * xx = (FILE_SECTOR_TABLE*)malloc(sizeof(FILE_SECTOR_TABLE));
    //xx->next = xx;
    FILE_SECTOR_TABLE tmp0 = (FILE_SECTOR_TABLE)"1234";
	FILE_SECTOR_TABLE secTable[5] ;
    
    secTable[0] = *xx;
    secTable[1] = *xx;
    secTable[2] = *xx;
    secTable[3] = *xx;
    
    BFS_FILE_INFO bfs_file;
    bfs_file.sectorTable = secTable;


    BFS_PARTITION bfs_partition;
    BFS_PARTITION *bfs_file_pointer = NULL;
    status_exp  = 0;
    int size    = 10;
    bfs_file_pointer    = NULL;
    UBYTE *buf = (UBYTE *)"junk";
  
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = BFS_API_Write((UBYTE *)NULL, size, (BFS_FILE *)&bfs_file));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = BFS_API_Write(buf, size, (BFS_FILE *)NULL));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    bfs_file.partition = NULL;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = BFS_API_Write(buf, 10, (BFS_FILE *)&bfs_file));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

	bfs_file.partition = &bfs_partition;
	bfs_file.mode = UNALLOCATED ;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = BFS_API_Write(buf, 10, (BFS_FILE *)&bfs_file));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

	bfs_file.mode = CLOSED  ;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = BFS_API_Write(buf, 10, (BFS_FILE *)&bfs_file));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

	bfs_file.mode = READONLY   ;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = BFS_API_Write(buf, 10, (BFS_FILE *)&bfs_file));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

	bfs_file.mode = WRITEONLY   ;
	((BFS_PARTITION*)(bfs_file.partition))->max_sectors_per_file = 0;

	BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = BFS_API_Write(buf, 10, (BFS_FILE *)&bfs_file));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

	((BFS_PARTITION*)(bfs_file.partition))->max_sectors_per_file = 100;

	BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = BFS_API_Write(buf, 0, (BFS_FILE *)&bfs_file));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

	((BFS_PARTITION*)(bfs_file.partition))->max_sectors_per_file = 10; 
    
	((BFS_PARTITION*)(bfs_file.partition))->free_sector.Pop = y_Push;

	BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = BFS_API_Write(buf, 10, (BFS_FILE *)&bfs_file));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}

/***************************************************************/
/******* *UT_1_open: test case for invalid scheme **************/
/***************************************************************/
BMOCK_TEST(test_arg, test_int_BFSClose) 
{
    typedef struct _bfs_file_
    {
        char                     fname[BFS_MAX_FILE_NAME_LEN];
        UINT                     size;
        ULONG                    created_time;
        ULONG                    offset;
        BFS_FILE_MODE_SUPPORTED  mode;
        void                     *partition;
        FILE_SECTOR_TABLE        *sectorTable;
    } BFS_FILE_INFO;

    typedef struct tagBfsPartition
    {
        SECTOR_FREE_LIST_STACK  free_sector;
        OS_EVENT                *mutex;
        ULONG                   sector_size;
        ULONG                   number_of_sectors;
        ULONG                   max_no_of_files;
        ULONG                   max_sectors_per_file;
        BFS_STATUS              bfs_status;
        ULONG                   free_memory_available;
        ULONG                   max_memory_allocated;
        ULONG                   max_file_size;
        char                    drive[3];
    } BFS_PARTITION;

    BFS_FILE bfs_file;
    BFS_PARTITION bfs_partition;
    BFS_PARTITION *bfs_file_pointer = NULL;
    status_exp  = BFS_VALUE_INVALID;
    
    bfs_file_pointer    = NULL;
  
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = BFS_API_Close((BFS_FILE *)bfs_file_pointer));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    BFS_FILE_INFO bfs_file_info;
    bfs_file_info.partition = NULL;
    //bfs_file_pointer = bfs_file_info;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = BFS_API_Close((BFS_FILE *)&bfs_file_info));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    bfs_file_info.size    = 15;
    bfs_file_info.partition = &bfs_partition;
    bfs_file_info.mode = UNALLOCATED;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = BFS_API_Close((BFS_FILE *)&bfs_file_info));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}


/***************************************************************/
/******* *UT_1_open: test case for invalid scheme **************/
/***************************************************************/
BMOCK_TEST(test_arg, test_int_BFSDel) 
{
    status_exp  = BFS_VALUE_INVALID;
    
    obj_name    = NULL;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = BFS_API_Delete((char *)obj_name));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    obj_name = (UBYTE *)"a://abc";

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = BFS_API_Delete((char *)obj_name));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    obj_name = (UBYTE *)"x://abc";

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = BFS_API_Delete((char *)obj_name));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}




