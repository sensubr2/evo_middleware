#include <stdio.h>
#include <string.h>
#include <stdlib.h>



#include "gsa_types.h"
#include "gsa_api.h"
#include "gsa_test_interfaces.h"
#include "gsa_test_header.h"



/********Prototypes********/

uint8_t SetValuesFunc( GSA_PARAMETER_BAG_PARAMETER *pl_data,
                          int num_pl_data,
                          TEST_DATA_TBL *ptest_data_tbl ,
                          int tbl_len,
                          uint32_t src );

uint8_t InitGetFunc( GSA_PARAMETER_BAG_PARAMETER *pl_data,
                       int num_pl_data,
                       TEST_DATA_TBL *ptest_data_tbl ,
                       int tbl_len,
                       uint32_t src );

GSA_BASIC_STATUS GSA_TEST_PARAMMGR_CrossVerify( GSA_PARAMETER_BAG_PARAMETER *pl_data,
                                                                    int num_pl_data,
                                                                    TEST_DATA_TBL *ptest_data_tbl ,
                                                                    int tbl_len,
                                                                    int src);

int SetDVRCriteria( GSA_PARAMETER_BAG_PARAMETER *param_bags,
                   int num_of_bags );

void setSearchConfig( GSA_SEARCH_CONFIGURATIONS *d_search);






#define SETSTRING(cri,idx,val,source,str)  \
{ \
    cri[idx].type = val;\
    cri[idx].data.string_data.string.plain_string.pString = malloc(strlen(str));\
    strcpy((char *)cri[idx].data.string_data.string.plain_string.pString,str); \
    cri[idx].data.string_data.string.plain_string.string_len = strlen(str);\
    cri[idx].sources = source;\
}


/*SetValuesFunc is used to set the criteria in the data from the test data table, which is sent to Set param_bag  */

uint8_t SetValuesFunc( GSA_PARAMETER_BAG_PARAMETER *pl_data,
                          int num_pl_data,
                          TEST_DATA_TBL *ptest_data_tbl ,
                          int tbl_len,
                          uint32_t src )
{

    uint8_t l_index;
    uint8_t loop_limit;
    SYSTEM_STATUS   sys_status;

    loop_limit = ((num_pl_data < tbl_len)? num_pl_data: tbl_len);

    for(l_index = 0; l_index < loop_limit; l_index++)
    {
        pl_data[l_index].type     =   ptest_data_tbl[l_index].type;
        pl_data[l_index].sources  =   src;
        pl_data[l_index].validity =   GSA_PARAMETER_VALID;


        if( (pl_data[l_index].type > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
            (pl_data[l_index].type < GSA_PARAM_TYPE_STRING_INVLAID_HIGH))
        {
            pl_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

            sys_status = SYSTEMSTRING_Create((uint8_t *)ptest_data_tbl[l_index].str_data,
                                                strlen(ptest_data_tbl[l_index].str_data),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                SYSTEMLANG_TO_NUMBER('e','n','g'),
                                                GSA_TEST_TRUE,
                                                &(pl_data[l_index].data.string_data.string.system_string));
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                printf("SYSTEMSTRING_Create failed\n");
            }
            else
            {
                printf("SYSTEMSTRING_Create created.. handle = 0x%X for l_index = %d\n\n",
                                                 (pl_data[l_index].data.string_data.string.system_string),
                                                                l_index);
            }

        }

        else if((pl_data[l_index].type > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) &&
                (pl_data[l_index].type < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH))
        {
            pl_data[l_index].data.int_value   =   ptest_data_tbl[l_index].int_data;
        }
        else if((pl_data[l_index].type > GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_LOW) &&
                (pl_data[l_index].type < GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_HIGH))
        {
            pl_data[l_index].data.sign_int_value   =   ptest_data_tbl[l_index].sign_int_value;
        }

    }

    return loop_limit;

 }

/* InitGetFunc is used to initial the memory to retrieve the values from param bag*/
 uint8_t InitGetFunc( GSA_PARAMETER_BAG_PARAMETER *pl_data,
                       int num_pl_data,
                       TEST_DATA_TBL *ptest_data_tbl ,
                       int tbl_len,
                       uint32_t src )
 {
     uint8_t l_index;
     uint8_t loop_limit;

     loop_limit = (num_pl_data < tbl_len)? num_pl_data: tbl_len;


     for(l_index = 0;  l_index < loop_limit; l_index++)
     {

         pl_data[l_index].type                  =  ptest_data_tbl[l_index].type;
         pl_data[l_index].sources               =  src;
         pl_data[l_index].validity              = GSA_PARAMETER_INVALID;

         if((pl_data[l_index].type > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
              (pl_data[l_index].type < GSA_PARAM_TYPE_STRING_INVLAID_HIGH))
         {

             pl_data[l_index].data.string_data.string.plain_string.pString =(int8_t*)
             malloc((uint8_t)(strlen(ptest_data_tbl[l_index].str_data)+1));

         }

     }
     return loop_limit;
 }

 /* GSA_TEST_PARAMMGR_CrossVerify function is used to cross verify if the values set into the param bag are correct */
 GSA_BASIC_STATUS GSA_TEST_PARAMMGR_CrossVerify( GSA_PARAMETER_BAG_PARAMETER *pl_data,
                                                                    int num_pl_data,
                                                                    TEST_DATA_TBL *ptest_data_tbl ,
                                                                    int tbl_len,
                                                                    int src)
    {

     uint8_t param_index;
     uint8_t str_cmp_value = 0;
     uint8_t int_cmp_value = 0;

     GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

     //uint8_t l_index;
     uint8_t loop_limit;

    loop_limit = ((num_pl_data < tbl_len)? num_pl_data: tbl_len);


    for(param_index=0;param_index<loop_limit;param_index++)
     {

        if((pl_data[param_index].type > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
           (pl_data[param_index].type < GSA_PARAM_TYPE_STRING_INVLAID_HIGH))

        {
            if(pl_data[param_index].data.string_data.string.plain_string.pString!= NULL)
            {

                str_cmp_value= strcmp((char *)pl_data[param_index].data.string_data.string.plain_string.pString , (char *)ptest_data_tbl[param_index].str_data);

                printf("\nStr_cmp value:%d\n",str_cmp_value);

                printf("\n\n\npl_data[%d].type:%d,ptest_data_tbl[%d].type:%d\n\n"
                   ,param_index,pl_data[param_index].type
                   ,param_index,ptest_data_tbl[param_index].type);
                printf("\n\nActual string:%s\n\n,test string:%s\n\n"
                   ,pl_data[param_index].data.string_data.string.plain_string.pString
                   ,ptest_data_tbl[param_index].str_data);
            }

        }

        if((pl_data[param_index].type > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) &&
           (pl_data[param_index].type < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH))

        {
            printf("\n\pl_data[%d].data.int_value%d\n,ptest_data_tbl[%d].int_data:%d\n\n"
                    ,param_index,pl_data[param_index].data.int_value
                    ,param_index,ptest_data_tbl[param_index].int_data);

            if(pl_data[param_index].data.int_value   ==   ptest_data_tbl[param_index].int_data)
            {
            int_cmp_value =  0;
            }

            else

            {
            int_cmp_value = 1;
            }
            printf("\n\nInt_cmp value:%d\n\n",int_cmp_value);

        }

            if((pl_data[param_index].type == ptest_data_tbl[param_index].type) &&
                ((str_cmp_value == 0)|| (int_cmp_value == 0)))
            {
                status = GSA_STATUS_OK;
            }
            else

            {
                status = GSA_STATUS_NOT_OK;
                return status;
            }
      }


    return status;

 }


/*----------------------------------------------------*/

void setSearchConfig( GSA_SEARCH_CONFIGURATIONS *d_search)
{
uint8_t l_index;

    for(l_index = 0; l_index < GSA_MAX_SORT_CRITERIA ; l_index++)
    {
        d_search->sort_criteria.criteria[l_index].field_type = 3;

        d_search->sort_criteria.criteria[l_index].order_type = 1;
    }

    d_search->sort_criteria.num_sort_criterion = l_index;

    for(l_index = 0 ; l_index < GSA_MAX_SEARCH_SOURCES; l_index++)
    {
        d_search->source_list.source[l_index] = 1;
    }

    d_search->source_list.num_sources = l_index;

    d_search->max_results_req = 5;
    d_search->partial_threshold = 1;
    d_search->char_encoding = 2;
    d_search->string_type = 2;
}

int SetDVRCriteria( GSA_PARAMETER_BAG_PARAMETER *param_bags,
                   int num_of_bags )
{
    int l_index = 0;

    SETSTRING(param_bags,l_index,GSA_PARAM_TYPE_RESULT_NAME,GSA_SEARCH_SOURCE_DVR,"event");
    l_index+=1;
    /*SETINTEGER(param_bags,l_index,GSA_PARAM_TYPE_START_TIME,GSA_SEARCH_SOURCE_DVR,200000);
    l_index+=1;*/
    /*SETINTEGER(param_bags,l_index,GSA_PARAM_TYPE_SUB_GENRE,GSA_SEARCH_SOURCE_DVR,300000);
    l_index+=1;*/
return 0;
}

/*--------------------------------------------------------------*/


