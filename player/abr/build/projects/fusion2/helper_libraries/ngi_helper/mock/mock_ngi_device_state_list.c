/**
******************************************************************
* @file mock_ngi_device_state_list.c
*
* Copyright (c) NDS Limited 2010
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*
******************************************************************
*/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "mock_ngi_overview.h"
#include "mocks_priv.h"

/*Store the head of the Device linked list*/
static NGI_DEVICE_STATE_T *HEAD_NGI_DEVICE_STATE;

void free_singleLinkedList(singleLinkedList *node);
/* Function to add device to the device list
*/
NGI_DEVICE_STATE_T *add_device_to_list(NGIDevice device)
{
  NGI_DEVICE_STATE_T *listElement = NULL;
  listElement = (NGI_DEVICE_STATE_T *) malloc(sizeof(NGI_DEVICE_STATE_T));

  if(listElement != NULL)
  {
    listElement->device = device;
    listElement->state = NGI_STATE_DEVICE_START;
    listElement->next = HEAD_NGI_DEVICE_STATE;
    listElement->services[0] = NGI_SERVICE_UNDEF;
    listElement->services[1] = NGI_SERVICE_UNDEF;
    listElement->services[2] = NGI_SERVICE_UNDEF;
    listElement->capabilities.features = 0x00000000U;
    listElement->head_ngi_port_mapping = NULL; 
    HEAD_NGI_DEVICE_STATE = listElement;
    memset(&(listElement->lanhostDeviceParams),0,sizeof(lanhostDevParams_t));

  }
  return listElement;
}

/* Function to retrieve device state by index
*/
NGI_DEVICE_STATE_T *get_device_from_list_by_index(int iIndex)
{
  int count = 0, found = 0;
  NGI_DEVICE_STATE_T *listElement = NULL, *resElement = NULL;

  listElement = HEAD_NGI_DEVICE_STATE;

  while (listElement)
  {
    count++;
    if(count == iIndex)
    {
      found = 1;
      break;
    }
    listElement = listElement->next;
  }

  if(found == 1)
    resElement = listElement;

  return resElement;
}

/* Funtion to retrieve device state by value
*/
NGI_DEVICE_STATE_T *get_device_from_list_by_value(NGIDevice device)
{
  int found = 0;
  NGI_DEVICE_STATE_T *listElement = NULL, *resElement = NULL;

  listElement = HEAD_NGI_DEVICE_STATE;

  while (listElement)
  {
    if(listElement->device.handle == device.handle)
    {
      found = 1;
      break;
    }
    listElement = listElement->next;
  }

  if(1 == found)
    resElement = listElement;

  return resElement;

}
void free_singleLinkedList(singleLinkedList *node)
{
    singleLinkedList *prev = NULL;
    while(node)
    {
        prev = node;
        if(node->data) free(node->data);
        node = node->next;
        free(prev);
    }
}
/* Function to destroy the complete device list
*/
void destroy_device_list()
{
  NGI_DEVICE_STATE_T *listElement = NULL, *prevElement = NULL;
  NGIPortMappingList_t  *port_mapping_entry = NULL,*prev_port_mapping_entry = NULL;

  listElement = HEAD_NGI_DEVICE_STATE;

  while (listElement)
  {
    port_mapping_entry = listElement->head_ngi_port_mapping;
    while(port_mapping_entry)
    {
        prev_port_mapping_entry = port_mapping_entry;
        port_mapping_entry = port_mapping_entry->next;
        free(prev_port_mapping_entry);
    }
    free_singleLinkedList(listElement->lanhostDeviceParams.preassignedAddressListHead);
    free_singleLinkedList(listElement->lanhostDeviceParams.ipInterfacesListHead);
    free_singleLinkedList(listElement->lanhostDeviceParams.HNClientConfigDeviceListHead);

    prevElement = listElement;
    listElement = listElement->next;
    free(prevElement);
  }

  HEAD_NGI_DEVICE_STATE = NULL;

}

//#define __NGI_TEST_MOCK_NGI_DEVICE_STATE_LIST__
#ifdef __NGI_TEST_MOCK_NGI_DEVICE_STATE_LIST__

void print_List(NGI_DEVICE_STATE_T * Head)
{

  NGI_DEVICE_STATE_T *listElement = NULL;
  int counter = 0;
  listElement = Head;

  while (listElement)
  {
    
    printf("\nCount:%d Device Handle:%d  State:%d", ++counter, listElement->device.handle, listElement->state);
    listElement = listElement->next;
  }
}

int main()
{
  NGIDevice temp;
  NGI_DEVICE_STATE_T *value;
  int counter = 0;

  temp.handle = 12345;
  add_device_to_list(temp);
  temp.handle = 23456;
  add_device_to_list(temp);
  temp.handle = 34567;
  add_device_to_list(temp);
  print_List(HEAD_NGI_DEVICE_STATE);

  temp.handle = 12345;
  value = get_device_from_list_by_value(temp);

  print_List(value);

  value->state = NGI_STATE_DEVICE_OBTAINED;

  print_List(value);

  destroy_list(HEAD_NGI_DEVICE_STATE);

}

#endif
