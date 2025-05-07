#include <StdAfx.h>
#include "testcases.h"

/**************************************************************/
/*********************  Actual Testing  ***********************/
/**************************************************************/

static UBYTE    *obj_name = (UBYTE *)"ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890";
static UBYTE    *open_md = (UBYTE *)"open_mode";
static int      status_exp = OK;
ULONG           length_sucessfully_read = 0;

struct BFSObjectWR_Ex_arg 
{
    BFSObjectWR_Ex_arg()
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
BMOCK_TEST(BFSObjectWR_Ex_arg, test_Ex_invalid_obj_tag) 
{
    const char  *buffer_obj_w   = "Testing_write_with_bmock_!!";
    ULONG       length          = strlen((const char *)buffer_obj_w);    
    
    ULONG       length_sucessfully_read = 0;
    OBJ_TAG     object_tag_w = 0;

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
BMOCK_TEST(BFSObjectWR_Ex_arg, test_Ex_1_W_then_R_Obj) 
{
    char            *buffer_w            = "doing_testing_write_with_bmock_!!";
    char            buffer_r[50]         = {0};
    OBJ_TAG         object_tag_w         = 0;
    OBJ_TAG         object_tag_r         = 0;
    ULONG           length_w             = strlen((const char *)buffer_w);
    ULONG           length_r             = 50;
    ULONG           length_sucessfully_read = 0;

    status_exp      = OK;
    obj_name        = (UBYTE *)"bfs://b://bfs_w_test.txt";
    open_md         = (UBYTE *)"w";
	MW_LONG64 poffset ;
    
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

    poffset.data[0]= 0;

    /*Seek the offset to 0*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectSeek (object_tag_r, OFS_SEEK_SET, &poffset));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
    

    /*read the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(object_tag_r, (UBYTE *)buffer_r, length_w, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);


    printf("\n\nArv:BFS : %s \n",buffer_r);


    /*check the file is read correctly*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = strcmp(buffer_r,buffer_w));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

	status_exp      = ERR_OFS_INVALID_PARAMETER;	/*Expecting this as passing NULL for offset */
	
    /*Seek the offset to 0*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectSeek (object_tag_r, OFS_SEEK_SET, NULL));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    status_exp      = OK;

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
BMOCK_TEST(BFSObjectWR_Ex_arg, test_Ex_2_WP_Obj) 
{
    char            *buffer_w            = "doing_testing_write_read_with_bmock_!!";
    char            buffer_r[200]        = {0};
    OBJ_TAG         object_tag_wr        = 0;
    OBJ_TAG         object_tag_r         = 0;
    ULONG           length_w             = strlen((const char *)buffer_w);
    ULONG           length_r             = 200;
    MW_LONG64       poffset;
    ULONG           length_sucessfully_read = 0;
    OFS_OBJECT_ATTRIBUTES pobjectattr;

    status_exp      = OK;
    obj_name        = (UBYTE *)"bfs://b://bfs_wr_test.txt";
    open_md         = (UBYTE *)"w+";
    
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
    
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsGetObjectAttributes (obj_name, &pobjectattr));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(pobjectattr.object_size.data[0], length_w);

    poffset.data[0]= 0;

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

    printf("Arv:BFS : %s \n",buffer_r);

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
BMOCK_TEST(BFSObjectWR_Ex_arg, test_Ex_RP_obj) 
{
    char            *buffer_w            = "doing_testing_read_write_with_bmock_!!";
    char            buffer_r[200]        = {0};
    OBJ_TAG         object_tag_wr        = 0;
    OBJ_TAG         object_tag_r         = 0;
    ULONG           length_w             = strlen((const char *)buffer_w);
    ULONG           length_r             = 0;
    MW_LONG64       poffset;
    char            *buffer_w2           = "And this is rewrittern test !!";
    ULONG           length_w2            = strlen((const char *)buffer_w2);
    ULONG           length_sucessfully_read = 0;

    ULONG obj_size_tmp = length_w+1;

    status_exp        = OK;
    obj_name        = (UBYTE *)"bfs://b://bfs_rnp_test.txt";
    open_md            = (UBYTE *)"w";
    
    /*open a file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size_tmp, &object_tag_wr));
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

    poffset.data[0] = 0;
    open_md         = (UBYTE *)"r+";
 
    /*open a file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, obj_size_tmp, &object_tag_r));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
    
    /*seek the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectSeek (object_tag_r, OFS_SEEK_SET, (MW_LONG64*)&poffset)); 
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*read the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(object_tag_r, (UBYTE *)buffer_r, 100, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    printf("Arv:BFS : %s \n",buffer_r);

    /*check the file is read correctly*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = strcmp(buffer_r,buffer_w));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    #if 1
    poffset.data[0] = length_w;
    
    /*seek the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectSeek (object_tag_r, OFS_SEEK_SET, (MW_LONG64*)&poffset));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*write the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectWriteData(object_tag_r, (const UBYTE *)buffer_w, length_w, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    poffset.data[0]= 0;

    /*seek the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectSeek (object_tag_r, OFS_SEEK_SET, (MW_LONG64*)&poffset));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    length_r = length_w + 2 + length_w2 + 2;
    
    /*read the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(object_tag_r, (UBYTE *)buffer_r, 500, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    printf("Arv:BFS : %s \n",buffer_r);

	/*read the file without seeting any offset... should fail as we are at EOF*/
	status_exp = ERR_OFS_END_OF_FILE;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(object_tag_r, (UBYTE *)buffer_r, 500, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
    
	status_exp = OK;

    poffset.data[0] = length_w - 7;

    /*seek the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectSeek (object_tag_r, OFS_SEEK_SET, (MW_LONG64*)&poffset));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    length_r = length_w + 2 + length_w2 + 2;
    
    /*read the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(object_tag_r, (UBYTE *)buffer_r, length_r, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    printf("Arv:BFS : %s \n",buffer_r);
#endif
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
                UT_4_WR: Pass invalid parameter 
***************************************************************/
BMOCK_TEST(BFSObjectWR_Ex_arg, test_Rd_invalid_para) 
{
    char	*buffer_w   = (char  *)NULL;    
	ULONG   length          = 10;    

    ULONG       length_sucessfully_w = 0;
    OBJ_TAG     object_tag_w = 123;

    status_exp = ERR_OFS_INVALID_PARAMETER;            /* Passing NULL */

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(object_tag_w, (UBYTE *)buffer_w, length, TRUE, &length_sucessfully_w));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    buffer_w   = (char *)"junk";
    length     = 0;   

	BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(object_tag_w, (UBYTE *)buffer_w, length, TRUE, &length_sucessfully_w));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

	buffer_w   = (char *)"junk";
    length     = 10;   

	BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(object_tag_w, (UBYTE *)buffer_w, length, TRUE, NULL));    
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}

/***************************************************************
                UT_4_WR: Pass invalid parameter 
***************************************************************/
BMOCK_TEST(BFSObjectWR_Ex_arg, test_Wr_invalid_para) 
{
    char		*buffer_w   = (char  *)NULL;    
	ULONG       length_w    = 10;    

    ULONG       length_sucessfully_w = 0;
    OBJ_TAG     object_tag_w = 123;

    status_exp = ERR_OFS_INVALID_PARAMETER;            /* Passing NULL */

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectWriteData(object_tag_w, (const UBYTE *)buffer_w, length_w, TRUE, &length_sucessfully_w));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    buffer_w	= (char  *)"junk";
    length_w    = 0;   

	BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectWriteData(object_tag_w, (const UBYTE *)buffer_w, length_w, TRUE, &length_sucessfully_w));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

	buffer_w	= (char  *)"junk";
    length_w    = 10;   

	BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectWriteData(object_tag_w, (const UBYTE *)buffer_w, length_w, TRUE, NULL));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);
}


/***************************************************************
                UT_2_Write:   opening a file in WR mode 
                                    writing into it
                                    Seeking offset to EOF
                                    Reading the file(Expected to fail)
                                    closing the file                                    
                                    Deleting the file
***************************************************************/
BMOCK_TEST(BFSObjectWR_Ex_arg, test_Ex_WP_Obj_EOF) 
{
    char            *buffer_w            = "doing_testing_write_read_with_bmock_!!";
    char            buffer_r[200]        = {0};
    OBJ_TAG         object_tag_wr        = 0;
    OBJ_TAG         object_tag_r         = 0;
    ULONG           length_w             = strlen((const char *)buffer_w);
    ULONG           length_r             = 200;
    MW_LONG64       poffset;
    ULONG           length_sucessfully_read = 0;
    ULONG           length_sucessfully_written = 0;

    status_exp      = OK;
    obj_name        = (UBYTE *)"bfs://b://bfs_wr_test.txt";
    open_md         = (UBYTE *)"w+";
    
    /*open a file in W+ mode */
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectOpen(obj_name, open_md, length_w, &object_tag_wr));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    /*write the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectWriteData(object_tag_wr, (const UBYTE *)buffer_w, length_w, TRUE, &length_sucessfully_written));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

    poffset.data[0]= length_w;

    /*Seek tto offset EOF i.e.length_w*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectSeek (object_tag_wr, OFS_SEEK_SET, (MW_LONG64*)&poffset));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

	status_exp = ERR_OFS_END_OF_FILE;	/* expecting this as we are trying to read beyond EOF */

    /*read the file*/
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(status = APIOfsObjectReadData(object_tag_wr, (UBYTE *)buffer_r, length_w+50, TRUE, &length_sucessfully_read));
    BMOCK_VERIFY;
    BOOST_CHECK_EQUAL(status_exp, status);

	status_exp = OK;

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

