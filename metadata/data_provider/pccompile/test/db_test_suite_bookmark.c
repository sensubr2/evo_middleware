#include "db_test_internal.h"

#include "bookmark_db.h"

#define BOOKMARK_TEST_ANNOTATION_LENGTH (60)

#define BOOKMARK_TEST_MEDIA_URI_LENGTH  (60)

void Test_insert_bookmark()
{
    DBB_BOOKMARK_INFO bookmark_info;

    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    uint32_t bookmark_id = 0  ;
    uint8_t index = 0;
    bookmark_info.p_annotation = malloc ( BOOKMARK_TEST_ANNOTATION_LENGTH * sizeof(char));
    bookmark_info.p_media_uri= malloc ( BOOKMARK_TEST_ANNOTATION_LENGTH * sizeof(char));
    bookmark_info.bookmark_type = DBB_BOOKMARK_TYPE_USER ;
    strcpy(bookmark_info.p_annotation,"annotation_1");
    bookmark_info.position_in_ms = 3232;
    bookmark_info.program_id = 6111;
    bookmark_info.media_img_width = 144;
    bookmark_info.media_img_height = 176;
    
    bookmark_info.annotation_len = strlen(bookmark_info.p_annotation);
        
    for( index = 1 ; index <= 10 ; index++ )
    {
        sprintf(bookmark_info.p_media_uri,"hdd://6111\\%d.bmp",index);
        bookmark_info.media_uri_len = strlen(bookmark_info.p_media_uri);
        return_status = DBB_API_InsertIntoDB (&bookmark_info,&bookmark_id);
        CU_ASSERT_EQUAL(return_status,DP_API_STATUS_OK);
    }
    
    free(bookmark_info.p_annotation);
    free(bookmark_info.p_media_uri);
}

void Test_delete_bookmark()
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBB_BOOKMARK_INFO bookmark_info;
    uint16_t index = 0 ;
    
    uint32_t bookmark_id= 0  ; 
    
    bookmark_info.p_annotation = malloc ( BOOKMARK_TEST_ANNOTATION_LENGTH * sizeof(char));
    bookmark_info.p_media_uri= malloc ( BOOKMARK_TEST_ANNOTATION_LENGTH * sizeof(char));
    bookmark_info.bookmark_type = DBB_BOOKMARK_TYPE_USER ;
    strcpy(bookmark_info.p_annotation,"annotation_1");
    strcpy(bookmark_info.p_media_uri,"hdd://6111\\43.bmp");
    bookmark_info.position_in_ms = 3232;
    bookmark_info.program_id = 1;
    bookmark_info.annotation_len = strlen(bookmark_info.p_annotation);
    bookmark_info.media_uri_len = strlen(bookmark_info.p_media_uri);
    
    return_status = DBB_API_InsertIntoDB (&bookmark_info,&bookmark_id);
    CU_ASSERT_EQUAL(return_status,DP_API_STATUS_OK);
    
    free(bookmark_info.p_annotation);
    free(bookmark_info.p_media_uri);

    return_status = DBB_API_DeleteFromDB(bookmark_id);
    CU_ASSERT_EQUAL(return_status,DP_API_STATUS_OK);
    
}


