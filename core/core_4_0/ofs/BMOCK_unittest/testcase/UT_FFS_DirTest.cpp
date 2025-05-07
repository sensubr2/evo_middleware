#include <StdAfx.h>
#include "testcases.h"
using namespace bmock;

/**************************************************************/
/*********************  Actual Testing  ***************************/
/**************************************************************/

static UBYTE    *dir_name           = (UBYTE *)"ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890";
static UBYTE    *open_md            = (UBYTE *)"open_mode";
static int      status_exp          = OK;

struct FFS_Dir_Create_Del_arg 
{
    FFS_Dir_Create_Del_arg()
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

BMOCK_TEST(FFS_Dir_Create_Del_arg, test_BFS_Dir) 
{
    dir_name    = (UBYTE *)"ffs://ffs_dir";
    OFS_DIRECTORY_PARAMS dir_params;

    dir_params.create_dir.pdir_create_path = dir_name;

    status_exp  = OK;                       /*Expecting OK as we creating dir with proper name*/
    OFS_DIRECTORY_ACTION action = CREATE_DIRECTORY;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsDirectoryAction(action, dir_params));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
    
    status_exp  = OK;                       /*Expecting OK as we deleting just created dir*/
    action = REMOVE_DIRECTORY;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsDirectoryAction(action, dir_params));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    status_exp  = FEATURE_NOT_SUPPORTED;    /*Expecting NOT_OK as Renaming dir feature is not supported in ffs*/
    action = RENAME_DIRECTORY;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsDirectoryAction(action, dir_params));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    status_exp  = FEATURE_NOT_SUPPORTED;    /*Expecting NOT_OK as we Changin dir feature is not supported in ffs*/
    action = CHANGE_DIRECTORY_MODE;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsDirectoryAction(action, dir_params));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    status_exp  = ERR_OFS_INVALID_PARAMETER;    /*Expecting ERR_OFS_INVALID_PARAMETER */
    action = (OFS_DIRECTORY_ACTION)0xFF;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsDirectoryAction(action, dir_params));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}

