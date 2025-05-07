#include <StdAfx.h>
#include "testcases.h"

/**************************************************************/
/*********************  Actual Testing  ***********************/
/**************************************************************/

static UBYTE *obj_name = (UBYTE *)"ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890";
static UBYTE *open_md = (UBYTE *)"open_mode";
static int status_exp = OK;

struct FFSObjectWR_Ex_arg 
{
    FFSObjectWR_Ex_arg()
    :status(0)
    ,obj_tag(0x25)
    {}
    static const int obj_size = 200;

    OBJ_TAG obj_tag;
    int status;
};


/***************************************************************
                UT_1_WR: Try writing in a non existing file
                                Try to Write a file which is not existing 
***************************************************************/
BMOCK_TEST(FFSObjectWR_Ex_arg, test_Ex_invalid_obj_tag) 
{
    const char  *buffer_obj_w   = "Testing_write_with_bmock_!!";
    ULONG       length          = strlen((const char *)buffer_obj_w);    
    
    ULONG       length_sucessfully_read = 0;
    OBJ_TAG object_tag_w = 0;

    status_exp = ERR_OFS_INVALID_OBJECT_TAG;            /* Trying to write a file without opening, so expecting this */

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectWriteData(object_tag_w, (const UBYTE *)buffer_obj_w, length, TRUE, &length_sucessfully_read));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}


/***************************************************************
      UT_1_Write:    opening a file in W mode 
                            writing into it
                            closing the file
                            Reopening the file in R mode
                            Seeking to offset 0
                            reading the file
                            closing the file 
                            Deleting the file
***************************************************************/
BMOCK_TEST(FFSObjectWR_Ex_arg, test_Ex_1_W_then_R_Obj) 
{
    char            *buffer_w            = "doing_testing_write_with_bmock_!!";
    char            buffer_r[50]         = {0};
    OBJ_TAG         object_tag_w         = 0;
    OBJ_TAG         object_tag_r         = 0;
    ULONG           length_w             = strlen((const char *)buffer_w);
    ULONG           length_r             = 50;

    status_exp      = OK;
    obj_name        = (UBYTE *)"ffs://ffs_w_test.txt";
    open_md         = (UBYTE *)"w";
    
    ULONG           length_sucessfully_read = 0;

    /*open a file in W mode*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &object_tag_w));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*write the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectWriteData(object_tag_w, (const UBYTE *)buffer_w, length_w, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*Close the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectClose(object_tag_w));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    open_md     = (UBYTE *)"r";

    /*Reopen a file in R mode*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &object_tag_r));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    int poffset = 0;

    /*Seek the offset to 0*/
    BMOCK_REPLAY; 
    BOOST_CHECK_NO_THROW(status = APIOfsObjectSeek (object_tag_r, OFS_SEEK_SET, (MW_LONG64*)&poffset));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
    

    /*read the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(object_tag_r, (UBYTE *)buffer_r, length_w, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);


    printf("\n\nArv : %s \n",buffer_r);


    /*check the file is read correctly*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = strcmp(buffer_r,buffer_w));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);


    /*Close the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectClose(object_tag_r));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
    

    /*Delete the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectRemove(obj_name));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}


/***************************************************************
                UT_2_Write:   opening a file in WR mode 
                                    writing into it
                                    Seeking offset to 0
                                    Reading the file
                                    closing the file                                    
                                    Deleting the file
***************************************************************/
BMOCK_TEST(FFSObjectWR_Ex_arg, test_Ex_2_WP_Obj) 
{
    char            *buffer_w            = "doing_testing_write_read_with_bmock_!!";
    char            buffer_r[200]        = {0};
    OBJ_TAG         object_tag_wr        = 0;
    OBJ_TAG         object_tag_r         = 0;
    ULONG           length_w             = strlen((const char *)buffer_w);
    ULONG           length_r             = 200;

    status_exp      = OK;
    obj_name        = (UBYTE *)"ffs://ffs_wr_test.txt";
    open_md         = (UBYTE *)"w+";
    
    ULONG           length_sucessfully_read = 0;

    /*open a file in W+ mode*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &object_tag_wr));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*write the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectWriteData(object_tag_wr, (const UBYTE *)buffer_w, length_w, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    int poffset = 0;

    /*Seek tto offset 0*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectSeek (object_tag_wr, OFS_SEEK_SET, (MW_LONG64*)&poffset));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*read the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(object_tag_wr, (UBYTE *)buffer_r, length_w, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    printf("Arv : %s \n",buffer_r);

    /*check the file is read correctly*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = strcmp(buffer_r,buffer_w));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*Close the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectClose(object_tag_wr));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
    
    /*Delete the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectRemove(obj_name));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}



/***************************************************************
                UT_3_Write:      opening a file in W mode 
                                        writing 'n' bytes into it
                                        Close the file
                                        Open file in R+ mode
                                        Seek the file to offset 0
                                        reading the file
                                        Seek to 'n' bytes
                                        write again after 'n' bytes
                                        Seek the file to offset 0
                                        Reding the file
                                        Seek again for (0 + n -7) bytes
                                        Read the file
                                        close the file 
                                        Delete the file
***************************************************************/
BMOCK_TEST(FFSObjectWR_Ex_arg, test_Ex_RP_obj) 
{
    char            *buffer_w            = "doing_testing_read_write_with_bmock_!!";
    char            buffer_r[200]        = {0};
    OBJ_TAG         object_tag_wr        = 0;
    OBJ_TAG         object_tag_r         = 0;
    ULONG           length_w             = strlen((const char *)buffer_w);
    ULONG           length_r             = 0;
    int             poffset              = 0;
    char            *buffer_w2           = "And this is rewrittern test !!";
    ULONG           length_w2            = strlen((const char *)buffer_w2);

    status_exp        = OK;
    obj_name        = (UBYTE *)"ffs://ffs_rp_test.txt";
    open_md            = (UBYTE *)"w";
    
    ULONG           length_sucessfully_read = 0;

    /*open a file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &object_tag_wr));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*write the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectWriteData(object_tag_wr, (const UBYTE *)buffer_w, length_w, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*Close the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectClose(object_tag_wr));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    poffset     = 0;
    open_md         = (UBYTE *)"r+";

    /*open a file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &object_tag_wr));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
    
    /*seek the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectSeek (object_tag_wr, OFS_SEEK_SET, (MW_LONG64*)&poffset));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*read the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(object_tag_wr, (UBYTE *)buffer_r, length_w, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    printf("Arv : %s \n",buffer_r);

    /*check the file is read correctly*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = strcmp(buffer_r,buffer_w));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    poffset     = length_w;
    
    /*seek the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectSeek (object_tag_wr, OFS_SEEK_SET, (MW_LONG64*)&poffset));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*write the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectWriteData(object_tag_wr, (const UBYTE *)buffer_w, length_w, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    poffset     = 0;

    /*seek the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectSeek (object_tag_wr, OFS_SEEK_SET, (MW_LONG64*)&poffset));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    length_r = length_w + 2 + length_w2 + 2;
    
    /*read the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(object_tag_wr, (UBYTE *)buffer_r, length_r, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    printf("Arv : %s \n",buffer_r);

    poffset     = length_w - 7;

    /*seek the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectSeek (object_tag_wr, OFS_SEEK_SET, (MW_LONG64*)&poffset));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    length_r = length_w + 2 + length_w2 + 2;
    
    /*read the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(object_tag_wr, (UBYTE *)buffer_r, length_r, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    printf("Arv : %s \n",buffer_r);

    /*Close the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectClose(object_tag_wr));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
    
    /*Delete the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectRemove(obj_name));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}



/***************************************************************
      UT_1_Write:    opening a file in W mode 
                            writing into it
                            closing the file
                            Reopening the file in R mode
                            Seeking to offset 0
                            reading the file
                            closing the file 
                            Deleting the file
***************************************************************/
BMOCK_TEST(FFSObjectWR_Ex_arg, test_Ex_1_mis_Obj) 
{
    char            *buffer_w            = "doing_testing_write_with_bmock_!!";
    char            buffer_r[50]         = {0};
    OBJ_TAG         object_tag_w         = 0;
    OBJ_TAG         object_tag_r         = 0;
    ULONG           length_w             = strlen((const char *)buffer_w);
    ULONG           length_r             = 50;

    status_exp      = OK;
    obj_name        = (UBYTE *)"ffs://ffs_w_test.txt";
    open_md         = (UBYTE *)"w";
    
    ULONG           length_sucessfully_read = 0;

    /*open a file in W mode*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &object_tag_w));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*write the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectWriteData(object_tag_w, (const UBYTE *)buffer_w, length_w, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*Close the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectClose(object_tag_w));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    
    /*Delete the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectRemove(obj_name));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);


    //open_md     = (UBYTE *)"r";

    /*Reopen a file in R mode*/
    //BMOCK_REPLAY;
    //BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size, &object_tag_r));
    //BMOCK_VERIFY;
    //BOOST_CHECK_EQUAL(status_exp, status);

    status_exp      = ERR_OFS_OBJ_NOT_FOUND;		/*expecting this as we are trying to seek a just closed file*/

    int poffset = 0;

    /*Seek the offset to 0*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectSeek (object_tag_w, OFS_SEEK_SET, (MW_LONG64*)&poffset));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    status_exp      = ERR_OFS_INVALID_OBJECT_TAG;

	/*read the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(object_tag_w, (UBYTE *)buffer_r, length_r, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}

