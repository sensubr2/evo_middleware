#ifndef __IPLIB_SINGLELINKLIST_H__
#define __IPLIB_SINGLELINKLIST_H__


#ifdef __cplusplus
extern "C"
{
#endif
#include <stdio.h>
#include <stdlib.h>
#include "IPHelperInt.h"

typedef struct __singleLinkedList{
	void *data;
	struct __singleLinkedList *next;
}singleLinkedList;



#define ADD_ELEMENT_TO_LIST(value,Head,ret) {  \
	singleLinkedList *listElement = (singleLinkedList*)IPLIB_MALLOC(sizeof(singleLinkedList)); \
	if(listElement == NULL) ret = -1; \
	else { \
		 listElement->data = (void*)value; \
		listElement->next = Head; \
		Head = listElement; \
		ret  = 0; \
	}	\
}



#define GET_ELEMENT_FROM_LIST_BY_INDEX(index,Head,Element,type) \
{ \
	int count=0; \
	singleLinkedList *listElement=Head; \
	Element = NULL; \
	while(listElement) { \
		count++;  \
		if(count == index) {Element = (type*)listElement->data;break;} \
		listElement = listElement->next; \
	} \
}

#define GET_ELEMENT_FROM_LIST_BY_VALUE(value,Head,type,Element,member) \
{    																\
	singleLinkedList *listElement=Head;	Element = NULL; 			\
	while(listElement) 												\
	{ 																\
		if(((type*)(listElement->data))->member == value) {Element = (type*)(listElement->data);break;} \
		listElement = listElement->next; \
	} \
}

#define GET_ELEMENT_FROM_LIST_BY_VALUE2(value1,Head,type,Element,member1,value2,member2) \
{    																\
	singleLinkedList *listElement=Head;	Element = NULL; 			\
	while(listElement) 												\
	{ 																\
		if((((type*)(listElement->data))->member1 == value1) && (((type*)(listElement->data))->member2 == value2) )  \
			{Element = (type*)(listElement->data);break;} \
		listElement = listElement->next; \
	} \
}

#define GET_NEXT_NODE_FROM_LIST_BY_VALUE(value,Head,type,Element,member) \
{    																\
	singleLinkedList *listElement=Head;	Element = NULL; 			\
	while(listElement) 												\
	{ 																\
		if(((type*)(listElement->data))->member == value) {Element = listElement);break;} \
		listElement = listElement->next; \
	} \
}


#define GET_NODE_FROM_LIST_BY_VALUE(value,Head,type,Element,member) \
{    																\
	singleLinkedList *listElement=Head;	Element = NULL; 			\
	while(listElement) 												\
	{ 																\
		if(((type*)(listElement->data))->member == value) {Element = listElement);break;} \
		listElement = listElement->next; \
	} \
}


#define REMOVE_ELEMENT_FROM_LIST_BY_INDEX(index,Head) \
{ \
	int count=0; \
	singleLinkedList *listElement = Head,*prevElement=NULL; \
	while(listElement) {\
		count++;   \
		if(index == count) \
		{ \
			if(index == 1)  \
				Head = listElement->next; \
			else \
				prevElement->next = listElement->next; \
			IPLIB_FREE(listElement);break; \
			if(index == 1)  Head=NULL;\
			break; \
		} \
		prevElement = listElement; \
		listElement = listElement->next; \
	} \
}

#define REMOVE_ELEMENT_FROM_LIST_BY_ELEMENT(Head,type,Element) \
{ \
	type *freeElement;  \
	singleLinkedList *listElement = Head, *prevElement=NULL; \
	while(listElement){  \
        if(0 == memcmp(((type*)listElement->data), Element,sizeof(type))) \
		{                           \
			if(listElement == Head) \
				Head = listElement->next; \
			else \
				prevElement->next = listElement->next; \
			freeElement = (type *) listElement->data; \
			IPLIB_FREE(freeElement);  \
		    IPLIB_FREE(listElement); \
		    if(listElement == Head)  Head=NULL;\
			break; \
        } \
		prevElement = listElement; \
		listElement = listElement->next; \
	} \
}

#define GET_LIST_SIZE(Head,list_size) \
{    \
	singleLinkedList *listElement=Head; \
	list_size=0; \
	while(listElement) \
	{ \
	    ++list_size;  \
		listElement = listElement->next; \
	} \
} 

#define REMOVE_ELEMENT_FROM_LIST_BY_VALUE(value,Head,type,Element,member) \
{ \
	singleLinkedList *listElement = Head, *prevElement=NULL; \
	while(listElement){  \
		if(((type*)listElement->data)->member == value) \
		{                           \
			if(listElement == Head) \
				Head = listElement->next; \
			else \
				prevElement->next = listElement->next; \
		   IPLIB_FREE(listElement->data);					\
		    IPLIB_FREE(listElement); \
		    if(listElement == Head)  Head=NULL;\
			break; \
        } \
		prevElement = listElement; \
		listElement = listElement->next; \
	} \
}


/* Can only print integers*/
#define print_List(Head) \
{ \
	singleLinkedList *listElement=Head; \
	int counter=0; \
	while(listElement) \
	{ \
		printf("\nCount:%d value:%d",++counter,((int*)(listElement->data))[0]); \
		listElement = listElement->next; \
	} \
}

#define DESTROY_LIST(Head) \
{ \
	singleLinkedList *listElement=(singleLinkedList *)Head,*prevElement=NULL; \
	IPLIB_TRACE(("Destroying List:%s\n",#Head)); \
	while(listElement){  \
		prevElement = listElement; \
		listElement = listElement->next; \
		IPLIB_FREE(prevElement->data); \
		IPLIB_FREE(prevElement); \
	} \
	Head = NULL; \
} \

#endif

