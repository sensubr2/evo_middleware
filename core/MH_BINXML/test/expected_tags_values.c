/*
    Copyright (c) NDS Limited 2010

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
#include <stdlib.h>
#include <stdbool.h>
#include <Automated.h>

#include "binxml_log.h"
#include "expected_tags_values.h"

static METHOD_EXP_VAL_LL_ENTRY *val_lle_head = NULL;
static METHOD_EXP_VAL_LL_ENTRY *val_lle_tail = NULL;
static METHOD_EXP_VAL_LL_ENTRY *val_lle_curr = NULL;
static uint32_t num_values = 0U;
static uint32_t expected_num_values = 0U;
extern bool crosscheck_decoded_values;


/*===========================================================================*/
/**  @brief Clears down the linked list of expected tags/values and resets the head
  *  tail and current to NULL
  *
  *  @return Returns void
  *
  */
/*===========================================================================*/
void InitExpectedValuesList(void)
{
    METHOD_EXP_VAL_LL_ENTRY *ptr_lle = val_lle_head;
    METHOD_EXP_VAL_LL_ENTRY *ptr_nxt_lle;
    while(NULL != ptr_lle)
    {
        ptr_nxt_lle = ptr_lle->nxt;
        free( ptr_lle->tag_name );
        free( ptr_lle->value);
        free( ptr_lle );
        ptr_lle = ptr_nxt_lle;
    }
    val_lle_head = NULL;
    val_lle_tail = NULL;
    val_lle_curr = NULL;
    num_values = 0U;
    expected_num_values = 0U;
}

/*===========================================================================*/
/**  @brief Adds a tag & corresponding value to the tail of the linked list
  *
  *  @return Returns METHOD_EXP_VAL_LL_ENTRY pointer if OK, else NULL
  *
  */
/*===========================================================================*/
METHOD_EXP_VAL_LL_ENTRY* AddExpectedTagValue(char *tag_name, char *value)
{
    METHOD_EXP_VAL_LL_ENTRY *ptr_lle = malloc( sizeof( METHOD_EXP_VAL_LL_ENTRY ) );

    /* MISRA */
    tag_name = tag_name;
    value = value;


    if (NULL != ptr_lle)
    {
        ptr_lle->tag_name = malloc( (strlen( tag_name ) + (size_t)1) );
        ptr_lle->value = malloc( (strlen(value)+(size_t)1));

        if (NULL != ptr_lle->tag_name)
        {
            strcpy(ptr_lle->tag_name, tag_name);
            strcpy(ptr_lle->value, value);
            ptr_lle->nxt = NULL;
            if (NULL == val_lle_head)
            {
                val_lle_head = ptr_lle;
                val_lle_tail = ptr_lle;
                val_lle_curr = ptr_lle;
            }
            else
            {
                val_lle_tail->nxt = ptr_lle;
                val_lle_tail = ptr_lle;
            }
            expected_num_values++;
        }
        else
        {
            free( ptr_lle );
            ptr_lle = NULL;
        }
    }
    if (NULL == ptr_lle)
    {
        CU_FAIL("Out of memory in AddExpectedTagValue");
    }
    return ptr_lle;
}

/*===========================================================================*/
/**  @brief Tests the tag name & value against the currently expected
  *  one. If a match is made then it moves the currently expected pointer
  *  onto the next one. If the wrong value is received, CU_FAIL is generated.
  *
  *  @return Returns int
  *
  */
/*===========================================================================*/
int TestExpectedTagAndValue(uint8_t *tag_name, char *value)
{
    int ret = 0;

    BINXML_DECLARE_FUNCTION("TestExpectedTagAndValue");

    /* MISRA */
    tag_name = tag_name;
    value = value;

    if(crosscheck_decoded_values == true)
    {
        if (num_values < expected_num_values)
        {
            if (NULL != val_lle_curr)
            {
                if (strcmp(val_lle_curr->tag_name, (char *)tag_name) != 0)
                {
                    CU_FAIL("Expected Tag Name out of sequence!!");
                    BINXML_LOG_ERROR(("********** Error - Expected: (Tag:%s, Value:%s) | Received: (Tag:%s, Value:%s) **********",
                                    val_lle_curr->tag_name, val_lle_curr->value, tag_name, value));
                    ret = 1;
                }
                else if(strcmp(val_lle_curr->value, value) != 0)
                {
                    CU_FAIL("Expected Values out of sequence!!");
                    BINXML_LOG_ERROR(("********** Error - Expected: (Tag:%s, Value:%s) | Received: (Tag:%s, Value:%s) **********",
                                    val_lle_curr->tag_name, val_lle_curr->value, tag_name, value));
                    ret = 1;
                }
                else
                {
                    BINXML_LOG_INFO1(("********** Expected: (Tag:%s, Value:%s) | Received: (Tag:%s, Value:%s) **********",
                                    val_lle_curr->tag_name, val_lle_curr->value, tag_name, value));
                }
                val_lle_curr = val_lle_curr->nxt;
                num_values++;
                if(num_values == expected_num_values)
                {
                    crosscheck_decoded_values = false;
                }
            }
            else
            {
                BINXML_LOG_ERROR(("********** Error: Memory corruption!   Received: (Tag:%s, Value:%s) **********\n",
                       tag_name, value));
                CU_FAIL("Memory corruption in TestExpectedTagAndValue!!");
                ret = 2;
            }
        }
        else
        {
            CU_FAIL("Too many Tag/Values!");
            BINXML_LOG_ERROR(("********** Error: Too many Tag/Values are Received: (Tag:%s, Value:%s) **********\n",
                  tag_name, value));
            ret = 3;
        }
    }
    return ret;
}

