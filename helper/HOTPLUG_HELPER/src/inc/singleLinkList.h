#ifndef __NGI_SINGLELINKLIST_H__
#define __NGI_SINGLELINKLIST_H__


#ifdef __cplusplus
extern "C"
{
#endif
/*#include <stdio.h>
#include <stdlib.h>*/

typedef struct __singleLinkedList{
	void *data;
	struct __singleLinkedList *next;
}singleLinkedList;



/*FUNC_RESULT add_element_to_list(int data,singleLinkedList **Head)*/
#define add_element_to_list(value,Head,ret) {  \
	singleLinkedList *listElement = (singleLinkedList*)malloc(sizeof(singleLinkedList)); \
	if(listElement == NULL) ret = -1; \
	else { \
		 listElement->data = (void*)value; \
		listElement->next = Head; \
		Head = listElement; \
		ret  = 0; \
	}	\
}



#define get_element_from_list_by_index(index,Head,Element,type) \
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

#define get_element_from_list_by_strcmp(value,Head,type,Element,member) \
{    																\
	singleLinkedList *listElement=Head;	Element = NULL; 			\
	while(listElement) 												\
	{ 																\
	    printf("listElement->data=%p \n value:%s \n path=%s\n",(type*)(listElement->data),value,((type*)(listElement->data))->member);\
		if(strncmp(((type*)(listElement->data))->member,value,strlen(value)) == 0) {printf("match");Element = (type*)(listElement->data);break;} \
		printf("no_match"); listElement = listElement->next; \
	} \
}

#define get_element_from_list_by_value2(value1,Head,type,Element,member1,value2,member2) \
{    																\
	singleLinkedList *listElement=Head;	Element = NULL; 			\
	while(listElement) 												\
	{ 																\
		if((((type*)(listElement->data))->member1 == value1) && (((type*)(listElement->data))->member2 == value2) )  \
			{Element = (type*)(listElement->data);break;} \
		listElement = listElement->next; \
	} \
}

#define get_next_node_from_list_by_value(value,Head,type,Element,member) \
{    																\
	singleLinkedList *listElement=Head;	Element = NULL; 			\
	while(listElement) 												\
	{ 																\
		if(((type*)(listElement->data))->member == value) {Element = listElement);break;} \
		listElement = listElement->next; \
	} \
}


#define get_node_from_list_by_value(value,Head,type,Element,member) \
{    																\
	singleLinkedList *listElement=Head;	Element = NULL; 			\
	while(listElement) 												\
	{	                                                            \
		if(memcmp(((type*)(listElement->data))->member,value,sizeof(value)) == 0) {Element = listElement);break;} \
		listElement = listElement->next; \
	} \
}


#define remove_element_from_list_by_index(index,Head) \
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
			free(listElement);break; \
			if(index == 1)  Head=NULL;\
			break; \
		} \
		prevElement = listElement; \
		listElement = listElement->next; \
	} \
}

#define remove_element_from_list_by_Element(Head,type,Element) \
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
			free(freeElement);  \
		    free(listElement); \
		    if(listElement == Head)  Head=NULL;\
			break; \
        } \
		prevElement = listElement; \
		listElement = listElement->next; \
	} \
}

#define get_list_size(Head,list_size) \
{    \
	singleLinkedList *listElement=Head; \
	list_size=0; \
	while(listElement) \
	{ \
	    ++list_size;  \
		listElement = listElement->next; \
	} \
} 

#define remove_element_from_list_by_value(value,Head,type,Element,member) \
{ \
	singleLinkedList *listElement = Head, *prevElement=NULL; \
	while(listElement){  \
		if(((type*)listElement->data)->member == value) \
		{                           \
			if(listElement == Head) \
				Head = listElement->next; \
			else \
				prevElement->next = listElement->next; \
		   free(listElement->data);					\
		    free(listElement); \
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

#define destroy_list(Head) \
{ \
	singleLinkedList *listElement=(singleLinkedList *)Head,*prevElement=NULL; \
	while(listElement){  \
		prevElement = listElement; \
		listElement = listElement->next; \
		free(prevElement->data); \
		free(prevElement); \
	} \
	Head = NULL; \
} \

#ifdef TEST_DATA_STRUCTURE_FREE

typedef struct __testStruct{
	int value;
}testStruct;


int main()
{
	singleLinkedList *Head=NULL;
	testStruct *temp=NULL;
	int counter=0,ret=0;
	ret = 0;
	testStruct *var = malloc(sizeof(testStruct));

	var->value = 1;
	add_element_to_list(&var[0],Head,ret);

	var = malloc(sizeof(int));
	var->value = 2;
	add_element_to_list(&var[0],Head,ret);

	var = malloc(sizeof(int));
	var->value = 3;
	add_element_to_list(&var[0],Head,ret);

	var = malloc(sizeof(int));
	var->value = 4;
	add_element_to_list(&var[0],Head,ret);

	var = malloc(sizeof(int));
	var->value = 5;
	add_element_to_list(&var[0],Head,ret);

	get_element_from_list_by_index(1,Head,temp,testStruct);

	printf("\nget_element_from_list_by_index:%d",temp->value);
	get_element_from_list_by_index(3,Head,temp,testStruct);

	printf("\nget_element_from_list_by_index:%d",temp->value);

    get_element_from_list_by_value(3,Head,testStruct,temp,value);
	printf("\nget_element_from_list_by_value:%d",temp->value);

    get_element_from_list_by_value(4,Head,testStruct,temp,value);
	printf("\nget_element_from_list_by_value:%d",temp->value);

	print_List(Head);

	/*remove_element_from_list_by_index(2,Head);
	remove_element_from_list_by_index(5,Head);

	remove_element_from_list_by_index(1,Head);
	remove_element_from_list_by_index(1,Head);
    remove_element_from_list_by_index(2,Head);

    printf("\nAfter Remove Element by index");*/

    remove_element_from_list_by_value(2,Head,testStruct,temp,value);
    remove_element_from_list_by_value(5,Head,testStruct,temp,value);
    remove_element_from_list_by_value(1,Head,testStruct,temp,value);
    remove_element_from_list_by_value(3,Head,testStruct,temp,value);
    /*remove_element_from_list_by_value(4,Head,testStruct,temp,value);*/


    /*remove_element_from_list_by_value(value,Head,type,Element,member);*/

    printf("\nAfter Remove Element by value");

    print_List(Head);

	destroy_list(Head);
	return 0;

}

#endif

#endif





