#include <StdAfx.h>
#include "testcases.h"
using namespace bmock;

/**************************************************************/
/*********************  Actual Testing  ***************************/
/**************************************************************/

static UBYTE    *obj_name           = (UBYTE *)"ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890";
static UBYTE    *open_md            = (UBYTE *)"open_mode";
static int      status_exp          = OK;

struct BFS_obj_Open_Close_Del_arg 
{
    BFS_obj_Open_Close_Del_arg()
    :status(0)
    ,obj_tag(0x25)
    {}
    static const int obj_size = 200;

    OBJ_TAG obj_tag;
    int status;
};

/***************************************************************/
/*********** *UT_1_open: test case for invalid scheme ****************/
/***************************************************************/

BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_BFS_open_invalid_1) 
{
    status_exp  = ERR_OFS_ACCESS_FORBIDDEN;         /* Expecting this as we are trying to write in a:// OR Invalid partition */
    obj_name    = (UBYTE *)"bfs://a://bfs_file.txt";

    BFSInit();

    open_md     = (UBYTE *)"w";

    BFSInit();

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}


BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_BFS_open_invalid_2) 
{
    status_exp  = ERR_OFS_ACCESS_FORBIDDEN;         /* Expecting this as we are trying to write in a:// OR Invalid partition */
    obj_name    = (UBYTE *)"bfs://bfs_file.txt";

    open_md     = (UBYTE *)"w";

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}

/***************************************************************/
/*********** *UT_1_open: test case for invalid scheme ****************/
/***************************************************************/
BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_invalid_obj_name) 
{
    status_exp  = ERR_OFS_INVALID_SCHEME;
    obj_name    = (UBYTE *)"abcdefgh";

    open_md     = (UBYTE *)"r";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    open_md = (UBYTE *)"w";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    open_md = (UBYTE *)"r+";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    open_md = (UBYTE *)"w+";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}

/***************************************************************/
/*********** UT_2_open: test case for invalid scheme ******************/
/***************************************************************/
BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_invalid_obj_name_1) 
{
    status_exp = ERR_OFS_INVALID_SCHEME;
    obj_name = (UBYTE *)"bfs:/file_nm";        /* expected is bfs://b:// */

    open_md = (UBYTE *)"r";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    open_md = (UBYTE *)"w";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    open_md = (UBYTE *)"r+";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    open_md = (UBYTE *)"w+";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}

/***************************************************************/
/*********** UT_3_open: test case for invalid obj name ******************/
/***************************************************************/
BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_invalid_obj_name_2) 
{
    status_exp     = ERR_OFS_INVALID_PARAMETER;
    obj_name     = NULL;

    open_md     = (UBYTE *)"r";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    open_md = (UBYTE *)"w";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    open_md = (UBYTE *)"r+";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    open_md = (UBYTE *)"w+";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}

/***************************************************************/
/*********** UT_3_open: test case for invalid obj name ******************/
/***************************************************************/
BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_invalid_open_mode) 
{
    status_exp     = ERR_OFS_INVALID_PARAMETER;
    
    obj_name     = (UBYTE *)"bfs://b://file_nm";

    open_md     = NULL;
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

}


/***************************************************************/
/*********** UT_3_open: test case for invalid obj name ******************/
/***************************************************************/
BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_invalid_open_reopen) 
{
    status_exp     = OK;
    
    obj_name     = (UBYTE *)"bfs://b://fl_already_open";

    open_md     = (UBYTE *)"w+";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));        /* This file is opened here 'n' we will try 
                                                                                                    to reopen in different modes without closing */
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
    /**************************************************************************************/
    status_exp = ERR_OFS_OBJECT_IN_USE;

    OBJ_TAG    this_obj = 0;
    open_md = (UBYTE *)"w";

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    this_obj = obj_tag;            /* storing obj tag which will be used to be close the file/obj */
 
    open_md = (UBYTE *)"w";

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    open_md = (UBYTE *)"r+";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    open_md = (UBYTE *)"w+";
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
     
    status_exp = OK;    /*Close the file*/
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectClose(this_obj));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectRemove(obj_name));    /*Delete the file*/
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}

/***************************************************************/
/*********** UT_4_open: test case for invalid obj name ******************/
/***************************************************************/
BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_valid_open_md_r1) 
{
    status_exp = ERR_OFS_OBJECT_OPEN_INVALID_MODE;            /* Expecting BFS_ILLEGAL_FILE_OP_MODE as we are requesting file 
                                                    in "r" mode which is actually not present. */
    obj_name = (UBYTE *)"bfs://b://file_nm_not_there";
    open_md = (UBYTE *)"r";

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}

/***************************************************************/
/*********** UT_9_open: test case for invalid open mode ***************/
/***************************************************************/
BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_invalid_open_md_1) 
{
    status_exp = ERR_OFS_INVALID_PARAMETER;
    obj_name = (UBYTE *)"bfs://b://file_nm_6";
    open_md = (UBYTE *)"x";
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}

/***************************************************************/
/*********** UT_6_open: test case for valid open mode ****************/
/***************************************************************/
BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_valid_open_md_w) 
{
    status_exp = OK;    

    obj_name = (UBYTE *)"bfs://b://file_nm_w";
    open_md = (UBYTE *)"w";

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
    
    /*Close the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectClose(obj_tag));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*Delete the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectRemove(obj_name));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

}

/***************************************************************/
/*********** UT_7_open: test case for valid open mode ****************/
/***************************************************************/
BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_valid_open_md_rp) 
{
    status_exp = ERR_OFS_OBJECT_OPEN_INVALID_MODE;                    /* Expecting FFS_ERR_OPEN_MODE as we are requesting file 
                                                            in "r" mode which is actually not present. */
    obj_name = (UBYTE *)"bfs://b://file_nm_rp";
    open_md = (UBYTE *)"r+";

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}

/***************************************************************/
/*********** UT_8_open: test case for valid open mode ****************/
/***************************************************************/
BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_valid_open_md_wp) 
{
    status_exp = OK;
    obj_name = (UBYTE *)"bfs://b://file_nm_wp";
    open_md = (UBYTE *)"w+";
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
    
    /*Close the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectClose(obj_tag));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    
    /*Delete the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectRemove(obj_name));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}


/***************************************************************/
/*********** UT: test case for invalid scheme ******************/
/***************************************************************/
BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_invalid_size) 
{
    status_exp = OK;
    obj_name = (UBYTE *)"bfs://b://file_nm_8"; 
    open_md = (UBYTE *)"w";
    OBJ_TAG obj_tag_UT = 0;

    /*Open a file in W mode*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag_UT));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
    
    /*Close the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectClose(obj_tag_UT));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*Open the file again in R mode*/
    open_md = (UBYTE *)"r";
    obj_tag_UT = 0;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag_UT));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*Close the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectClose(obj_tag_UT));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    
    /*Delete the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectRemove(obj_name));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}

/***************************************************************/
/*********** /*UT_1_close: test case for invalid obj tag ****************/
/***************************************************************/
BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_invalid_close_obj) 
{
    obj_tag = 0;

    status_exp = ERR_OFS_INVALID_OBJECT_TAG;            /*Expecting this as we are trying to close an invalid obj tag*/

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectClose(obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}


/***************************************************************/
/*********** /*UT_1_close: test case for invalid obj tag ****************/
/***************************************************************/
BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_delete_invalid_obj_1) 
{
    obj_name = (UBYTE *)"abcdefgh";

    status_exp = ERR_OFS_INVALID_SCHEME;            /*Expecting this as we are trying to delete an invalid obj */

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectRemove((const UBYTE*)obj_name));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}


/***************************************************************/
/******* /*UT_1_close: test case for invalid obj tag ***********/
/***************************************************************/
BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_delete_invalid_obj_2) 
{
    obj_name = (UBYTE *)"ffs:/file_nm";                    /* expected is bfs://b:// */

    status_exp = ERR_OFS_INVALID_SCHEME;            /*Expecting this as we are trying to delete an invalid obj */

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectRemove((const UBYTE*)obj_name));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}


/***************************************************************/
/******** /*UT_1_close: test case for invalid obj tag **********/
/***************************************************************/
BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_delete_valid_obj_no_file) 
{
    obj_name = (UBYTE *)"bfs://b://close_this_file";        /* closing a file which is never opened */

    status_exp = ERR_OFS_INVALID_PARAMETER;                /*Expecting this as we are trying to delete an invalid obj */

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectRemove((const UBYTE*)obj_name));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}

/***************************************************************/
/*********** /*UT_1_close: test case for invalid obj tag ****************/
/***************************************************************/
BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_invalid_parameter) 
{
	UBYTE *object_name = NULL;
    status_exp = ERR_OFS_INVALID_PARAMETER;            /*obj name is NULL*/

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectRemove(object_name));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}



BMOCK_TEST(BFS_obj_Open_Close_Del_arg, test_multi_file_open_wp) 
{
    status_exp = OK;
    obj_name = (UBYTE *)"bfs://b://file_nm_wp";
    open_md = (UBYTE *)"w+";
	UBYTE *buffer_w = (UBYTE*)"Arvind_Test!!!";
	ULONG length_w = strlen((const char *)buffer_w);
	ULONG length_sucessfully_written;
    ULONG           length_r             = 200;
    MW_LONG64       poffset;
    ULONG           length_sucessfully_read = 0;
    char            buffer_r[200]        = {0};


	BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

	/*write the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectWriteData(obj_tag, (const UBYTE *)buffer_w, length_w, TRUE, &length_sucessfully_written));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

	poffset.data[0]= 0;


    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectSeek (obj_tag, OFS_SEEK_SET, (MW_LONG64*)&poffset));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

	/*read the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(obj_tag, (UBYTE *)buffer_r, length_r, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*Close the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectClose(obj_tag));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    open_md = (UBYTE *)"r";

	for(int i=0; i<700 ; i++)
	{
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
    
	poffset.data[0]= 0;

    /*Seek tto offset EOF i.e.length_w*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectSeek (obj_tag, OFS_SEEK_SET, (MW_LONG64*)&poffset));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
	
    /*read the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(obj_tag, (UBYTE *)buffer_r, length_r, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

	printf(">>>>>>>>>>>>> %s ",buffer_r);

	if((i!=5)||(i!=18)||(i!=26)||(i!=67)||(i!=77))
	{
    /*Close the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectClose(obj_tag));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
	}
	}
}