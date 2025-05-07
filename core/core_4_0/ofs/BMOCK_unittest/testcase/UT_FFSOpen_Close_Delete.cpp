#include <StdAfx.h>
#include "testcases.h"
using namespace bmock;

/**************************************************************/
/*********************  Actual Testing  ***************************/
/**************************************************************/

static UBYTE    *obj_name           = (UBYTE *)"ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890";
static UBYTE    *open_md            = (UBYTE *)"open_mode";
static int      status_exp          = OK;

OBJ_TAG         global_obj_tag      = 0;    /* will use this to test close object */


struct Ofs_obj_Open_Close_Del_arg 
{
    Ofs_obj_Open_Close_Del_arg()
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
BMOCK_TEST(Ofs_obj_Open_Close_Del_arg, test_invalid_obj_name) 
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
BMOCK_TEST(Ofs_obj_Open_Close_Del_arg, test_invalid_obj_name_1) 
{
    status_exp = ERR_OFS_INVALID_SCHEME;
    obj_name = (UBYTE *)"ffs:/file_nm";        /* expected is ffs:// */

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
BMOCK_TEST(Ofs_obj_Open_Close_Del_arg, test_invalid_obj_name_2) 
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
BMOCK_TEST(Ofs_obj_Open_Close_Del_arg, test_invalid_open_mode) 
{
    status_exp     = ERR_OFS_INVALID_PARAMETER;
    
    obj_name     = (UBYTE *)"ffs://file_nm";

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
BMOCK_TEST(Ofs_obj_Open_Close_Del_arg, test_invalid_open_reopen) 
{
    status_exp     = OK;
    
    obj_name     = (UBYTE *)"ffs://fl_already_open";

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
BMOCK_TEST(Ofs_obj_Open_Close_Del_arg, test_valid_open_md_r1) 
{
    status_exp = ERR_OFS_OBJECT_NOT_FOUND;            /* Expecting FFS_ERR_OPEN_MODE as we are requesting file 
                                                    in "r" mode which is actually not present. */
    obj_name = (UBYTE *)"ffs://file_nm_not_there";
    open_md = (UBYTE *)"r";

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}


/***************************************************************/
/*********** UT_9_open: test case for invalid open mode ***************/
/***************************************************************/
BMOCK_TEST(Ofs_obj_Open_Close_Del_arg, test_invalid_open_md_1) 
{
    status_exp = ERR_OFS_INVALID_PARAMETER;
    obj_name = (UBYTE *)"ffs://file_nm_6";
    open_md = (UBYTE *)"x";
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}



/***************************************************************/
/*********** UT_6_open: test case for valid open mode ****************/
/***************************************************************/
BMOCK_TEST(Ofs_obj_Open_Close_Del_arg, test_valid_open_md_w) 
{
    status_exp = OK;    

    obj_name = (UBYTE *)"ffs://file_nm_w";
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
BMOCK_TEST(Ofs_obj_Open_Close_Del_arg, test_valid_open_md_rp) 
{
    status_exp = ERR_OFS_OBJECT_NOT_FOUND;                    /* Expecting FFS_ERR_OPEN_MODE as we are requesting file 
                                                            in "r" mode which is actually not present. */
    obj_name = (UBYTE *)"ffs://file_nm_rp";
    open_md = (UBYTE *)"r+";

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &obj_tag));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}

/***************************************************************/
/*********** UT_8_open: test case for valid open mode ****************/
/***************************************************************/
BMOCK_TEST(Ofs_obj_Open_Close_Del_arg, test_valid_open_md_wp) 
{
    status_exp = OK;
    obj_name = (UBYTE *)"ffs://file_nm_wp";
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
BMOCK_TEST(Ofs_obj_Open_Close_Del_arg, test_invalid_size) 
{
    status_exp = OK;
    obj_name = (UBYTE *)"ffs://file_nm_8"; 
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
BMOCK_TEST(Ofs_obj_Open_Close_Del_arg, test_invalid_close_obj) 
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
BMOCK_TEST(Ofs_obj_Open_Close_Del_arg, test_delete_invalid_obj_1) 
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
BMOCK_TEST(Ofs_obj_Open_Close_Del_arg, test_delete_invalid_obj_2) 
{
    obj_name = (UBYTE *)"ffs:/file_nm";                    /* expected is ffs:// */

    status_exp = ERR_OFS_INVALID_SCHEME;            /*Expecting this as we are trying to delete an invalid obj */

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectRemove((const UBYTE*)obj_name));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}


/***************************************************************/
/******** /*UT_1_close: test case for invalid obj tag **********/
/***************************************************************/
BMOCK_TEST(Ofs_obj_Open_Close_Del_arg, test_delete_valid_obj_no_file) 
{
    obj_name = (UBYTE *)"ffs://close_this_file";        /* closing a file which is never opened */

    status_exp = ERR_OFS_OBJECT_NOT_FOUND;                /*Expecting this as we are trying to delete an invalid obj */

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectRemove((const UBYTE*)obj_name));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}


