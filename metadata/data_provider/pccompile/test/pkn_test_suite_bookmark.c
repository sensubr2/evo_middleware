#include "db_test_internal.h"
#include "bookmark_db.h"
#include "bookmark_pkn.h"

static uint32_t program_id1 ;

void Test_GetLastBookmarkIdForProgram ()
{
    
    DBB_BOOKMARK_TYPE bookmark_type =  DBB_BOOKMARK_TYPE_UNDEF ; 
    uint32_t bookmark_id_1 = 0; 
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    
   
    
    return_status = PKNB_API_GetLastBookmarkIdForProgram ( 1, bookmark_type , &bookmark_id_1  );
	if ( return_status == DP_API_STATUS_OK)
    {
        program_id1++;
        printf("bookmark_id_1 = %d\n",bookmark_id_1);
    }
	printf("status = %d | expected = %d\n",return_status,DP_API_STATUS_OK);
	CU_ASSERT_EQUAL(return_status,DP_API_STATUS_OK);
    
}



static uint32_t bookmark_id_2  ;

void test_get_book_info ()
{

	DBB_BOOKMARK_INFO bookmark_info = {0};
	bookmark_info.p_annotation = malloc(50*sizeof(uint8_t));
	bookmark_info.p_media_uri= malloc(50*sizeof(uint8_t));
	bookmark_info.annotation_len = 50 ;
	bookmark_info.media_uri_len = 50 ;
	SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
	uint32_t bookmark_id = 1 ;

	 return_status = PKNB_API_GetBookmarkInfo (  bookmark_id , &bookmark_info );
	  
	if (DP_API_STATUS_OK == return_status  )
	{
	    if (bookmark_info.program_id != 0)
	    {
	        printf("bookmark_id : %d  | type: %d | program_id : %d | position : %d | annotation : %s | uri : %s \n",
	        bookmark_id,
	        bookmark_info.bookmark_type,
	        bookmark_info.program_id,
	        bookmark_info.position_in_ms,
	        bookmark_info.p_annotation,
	        bookmark_info.p_media_uri );

			printf("<SH> position : %d \n",bookmark_info.position_in_ms);
	    }
	    else
	    {
	        printf("test_get_book_info. No match found for ROWID: %d\n", bookmark_id_2);
	        bookmark_id_2++;
	    }
	}
	else
	{
	    printf("PKNB_API_GetBookmarkInfo failed");
	}
	free(bookmark_info.p_annotation);
	free(bookmark_info.p_media_uri);
	printf("status = %d | expected = %d\n",return_status,DP_API_STATUS_OK);


	CU_ASSERT_EQUAL(return_status,DP_API_STATUS_OK);
}

static uint32_t program_id_2  ;

void Testbookmark_count()
{
    DBB_BOOKMARK_TYPE bookmark_type_1 =  DBB_BOOKMARK_TYPE_USER; 
    uint16_t count_1 = 0 ;
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
	return_status = PKNB_API_GetNumBookmarkIdsForProgram (1 , bookmark_type_1 , &count_1 );
    if (DP_API_STATUS_OK == return_status )
    {
        program_id_2++;
        printf("count_1 = %d\n",count_1);
    }
    printf("status = %d | expected = %d\n",return_status,DP_API_STATUS_OK);
    CU_ASSERT_EQUAL(return_status,DP_API_STATUS_OK);
}

