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

#include <stdint.h>

/** @brief A simple linked list structure to allow a sequence on tags & corresponding
  *  values to be added and subsequently checked against the real values.
    */
typedef struct method_expected_value_ll_entry
{
    char *tag_name;
    char *value;
    struct method_expected_value_ll_entry *nxt;
} METHOD_EXP_VAL_LL_ENTRY;


/*===========================================================================*/
/**  @brief Clears down the linked list of expected tags/values and resets the head
  *  tail and current to NULL
  *
  *  @return Returns void
  *
  */
/*===========================================================================*/
void InitExpectedValuesList(void);

/*===========================================================================*/
/**  @brief Adds a tag & corresponding value to the tail of the linked list
  *
  *  @return Returns METHOD_EXP_VAL_LL_ENTRY pointer if OK, else NULL
  *
  */
/*===========================================================================*/
METHOD_EXP_VAL_LL_ENTRY* AddExpectedTagValue(char *tag_name, char *value);

/*===========================================================================*/
/**  @brief Tests the tag name & value against the currently expected
  *  one. If a match is made then it moves the currently expected pointer
  *  onto the next one. If the wrong value is received, CU_FAIL is generated.
  *
  *  @return Returns void
  *
  */
/*===========================================================================*/
int TestExpectedTagAndValue(uint8_t *tag_name, char *value);

