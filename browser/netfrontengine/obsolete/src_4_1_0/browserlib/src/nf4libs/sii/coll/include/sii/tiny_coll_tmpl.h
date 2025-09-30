/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/*
    This file contains the macro templates of tiny stack, tiny queue and tiny array functions.
    The implication of "tiny" is to handle only a item of fixed-length, and can not handle inserting
    or removing a item at arbitrary places. The peculiarity is that Alloc(push, enqueue and append)
    and Dealloc(pop or dequeue) operations are excuted in O(1). Therefore, when treat many items of
    fixed-length, it has advantage than the FVarBag which is designed to be able to treat a item of
    variable-length.

    There are two kinds of macro templates. The one is expanded to public functions, and the other
    is expanded to private functions. For public functions, SII_TINY_xxx_INTERFACE is written in
    *.h file and SII_TINY_xxx_IMPLEMENT is written in *.c file. For private functions,
    SII_TINY_xxx_STATIC is written in *.c file.

    SII_TINY_STACK_INTERFACE(name, type, pagesize)

        The "name" is used for a part of struct's name and function's name. The "type" is item's C type.
        The "pagesize" is size of heap memory acquired at a time from sii_memory_alloc(). Note that
        the management data is included in "pagesize" and this size is sii_sizeof(void *) * 1.

        This macro is expanded in the following structs, defines and prototypes.

            Structs

                FTinyStack##name

                FTinyStack##name##_Page

            Defines

                FTinyStack_Initialize(FTinyStack##name *self)
                    Initializes self.

                FTinyStack_Finalize(FTinyStack##name *self)
                    Finalizes self.
                    Note; If the number of Alloc(push) accords with the number of Dealloc(pop),
                    it is unnecessary.

                type *FTinyStack_Inquire(FTinyStack##name *self)
                    Returns pointer to top(last-in) item, or sii_nil if self is empty.

            Prototypes

                type *FTinyStack##name##_Alloc(FTinyStack##name *self)
                void FTinyStack##name##_Dealloc(FTinyStack##name *self)

    SII_TINY_STACK_IMPLEMENT(name, type, pagesize)

        The "name", "type" and "pagesize" are the same as SII_TINY_STACK_INTERFACE(). This macro is
        expanded in the following functions.

            Functions

                type *FTinyStack##name##_Alloc(FTinyStack##name *self)
                    Allocates top(last-in) item and returns pointer to it, or sii_nil if
                    sii_memory_alloc() faild.

                void FTinyStack##name##_Dealloc(FTinyStack##name *self)
                    Removes top(last-in) item. If self is empty, your code will probably crash...
                    So be careful! 


    SII_TINY_STACK_X_INTERFACE(name, type, pagesize)

        The "name", "type" and "pagesize" are the same as SII_TINY_STACK_INTERFACE(). This macro is
        expanded in the following prototype as well as SII_TINY_STACK_INTERFACE(). 

            Prototype

                type *FTinyStack##name##_InquireX(FTinyStack##name *self, sii_int in_index)

    SII_TINY_STACK_X_IMPLEMENT(name, type, pagesize)

        The "name", "type" and "pagesize" are the same as SII_TINY_STACK_INTERFACE(). This macro is
        expanded in the following function as well as SII_TINY_STACK_IMPLEMENT().

            Functions

                type *FTinyStack##name##_InquireX(FTinyStack##name *self, sii_int in_index)
                    Returns pointer to item by in_index. If in_index is negative or more than the
                    number of items in self, returns sii_nil. The index of top(last-in) item is 0.

    SII_TINY_QUEUE_INTERFACE(name, type, pagesize)

        The "name" is used for a part of struct's name and function's name. The "type" is item's C type.
        The "pagesize" is size of heap memory acquired at a time from sii_memory_alloc(). Note that
        the management data is included in "pagesize" and this size is sii_sizeof(void *) * 1.

        This macro is expanded in the following structs, defines and prototypes.

            Structs

                FTinyQueue##name

                FTinyQueue##name##_Page

            Defines

                FTinyQueue_Initialize(FTinyQueue##name *self)
                    Initializes self.

                FTinyQueue_Finalize(FTinyQueue##name *self)
                    Finalizes self.
                    Note; If the number of Alloc(enqueue) accords with the number of Dealloc(dequeue),
                    it is unnecessary.

                type *FTinyQueue_Inquire(FTinyQueue##name *self)
                    Returns pointer to bottom(first-in) item, or sii_nil if self is empty.

            Prototypes

                type *FTinyQueue##name##_Alloc(FTinyQueue##name *self)
                void FTinyQueue##name##_Dealloc(FTinyQueue##name *self)

    SII_TINY_QUEUE_IMPLEMENT(name, type, pagesize)

        The "name", "type" and "pagesize" are the same as SII_TINY_QUEUE_INTERFACE(). This macro is
        expanded in the following functions.

            Functions

                type *FTinyQueue##name##_Alloc(FTinyQueue##name *self)
                    Allocates top(last-in) item and returns pointer to it, or sii_nil if
                    sii_memory_alloc() faild.

                void FTinyQueue##name##_Dealloc(FTinyQueue##name *self)
                    Removes bottom(first-in) item. If self is empty, your code will probably crash...
                    So be careful! 

    SII_TINY_QUEUE_X_INTERFACE(name, type, pagesize)

        The "name", "type" and "pagesize" are the same as SII_TINY_QUEUE_INTERFACE(). This macro is
        expanded in the following prototype as well as SII_TINY_QUEUE_INTERFACE(). 

            Prototype

                type *FTinyQueue##name##_InquireX(FTinyQueue##name *self, sii_int in_index)

    SII_TINY_QUEUE_X_IMPLEMENT(name, type, pagesize)

        The "name", "type" and "pagesize" are the same as SII_TINY_QUEUE_INTERFACE(). This macro is
        expanded in the following function as well as SII_TINY_QUEUE_IMPLEMENT().

            Functions

                type *FTinyQueue##name##_InquireX(FTinyQueue##name *self, sii_int in_index)
                    Returns pointer to item by in_index. If in_index is negative or more than the
                    number of items in self, returns sii_nil. The index of bottom(first-in) item is 0.


    SII_TINY_ARRAY_X_INTERFACE(name, type, pagesize)

        The "name" is used for a part of struct's name and function's name. The "type" is item's C type.
        The "pagesize" is size of heap memory acquired at a time from sii_memory_alloc(). Note that
        the management data is included in "pagesize" and this size is sii_sizeof(void *) * 1.

        This macro is expanded in the following structs, defines and prototypes.

            Structs

                FTinyArray##name

                FTinyArray##name##_Page

            Defines

                FTinyArray_Initialize(FTinyArray##name *self)
                    Initializes self.

                FTinyArray_Finalize(FTinyArray##name *self)
                    Finalizes self.

            Prototypes

                type *FTinyArray##name##_Alloc(FTinyArray##name *self)
                type *FTinyArray##name##_InquireX(FTinyArray##name *self, sii_int in_index)

    SII_TINY_ARRAY_X_IMPLEMENT(name, type, pagesize)

        The "name", "type" and "pagesize" are the same as SII_TINY_ARRAY_X_INTERFACE(). This macro is
        expanded in the following functions.

            Functions

                type *FTinyArray##name##_Alloc(FTinyArray##name *self)
                    Allocates last item and returns pointer to it, or sii_nil if
                    sii_memory_alloc() faild.

                type *FTinyArray##name##_InquireX(FTinyArray##name *self, sii_int in_index)
                    Returns pointer to item by in_index. If in_index is negative or more than the
                    number of items in self, returns sii_nil. The index of first item is 0.

    SII_TINY_STACK_STATIC(name, type, pagesize)
    SII_TINY_STACK_X_STATIC(name, type, pagesize)
    SII_TINY_QUEUE_STATIC(name, type, pagesize)
    SII_TINY_QUEUE_X_STATIC(name, type, pagesize)
    SII_TINY_ARRAY_X_STATIC(name, type, pagesize)

        Those macro are static version of SII_TINY_xxx.


    Usage;

        foo.h

            typedef struct FHoge_ FHoge;
            struct FHoge_ {
                sii_int fBoo;
                ....;
            };

            SII_TINY_STACK_X_INTERFACE(Hoge, FHoge, 4096);

        foo.c

            SII_TINY_STACK_X_IMPLEMENT(Hoge, FHoge, 4096);

            void foo_stack(...)
            {
                FTinyStackHoge stack;
                FHoge *hoge;

                FTinyStack_Initialize(&stack);

                // push
                hoge = FTinyStackHoge_Alloc(&stack);
                hoge->fBoo = 0;
                hoge = FTinyStack_Inquire(&stack);
                        // hoge->fBoo == 0;
                // push
                hoge = FTinyStackHoge_Alloc(&stack);
                hoge->fBoo = 1;
                hoge = FTinyStack_Inquire(&stack);
                        // hoge->fBoo == 1;
                hoge = FTinyStackHoge_InquireX(&stack, 1);
                        // hoge->fBoo == 0;
                hoge = FTinyStackHoge_InquireX(&stack, 2);
                        // hoge->fBoo == sii_nil;
                // pop
                FTinyStackHoge_Dealloc(&stack);
                hoge = FTinyStack_Inquire(&stack);
                        // hoge->fBoo == 0;
                // pop
                FTinyStackHoge_Dealloc(&stack);
                hoge = FTinyStack_Inquire(&stack);
                        // hoge->fBoo == sii_nil;

                FTinyStack_Finalize(&stack); // In fact, it's unnecessary. Because the stack is empty. 
            }

            SII_TINY_QUEUE_X_STATIC(Hoge, FHoge, 4096);

            void foo_queue(...)
            {
                FTinyQueueHoge queue;
                FHoge *hoge;

                FTinyQueue_Initialize(&queue);

                // enqueue
                hoge = FTinyQueueHoge_Alloc(&queue);
                hoge->fBoo = 0;
                hoge = FTinyQueue_Inquire(&queue);
                        // hoge->fBoo == 0;
                // enqueue
                hoge = FTinyQueueHoge_Alloc(&queue);
                hoge->fBoo = 1;
                hoge = FTinyQueue_Inquire(&queue);
                        // hoge->fBoo == 0;
                hoge = FTinyQueueHoge_InquireX(&queue, 1);
                        // hoge->fBoo == 1;
                hoge = FTinyQueueHoge_InquireX(&queue, 2);
                        // hoge->fBoo == sii_nil;
                // dequeue
                hoge = FTinyQueueHoge_Dealloc(&queue);
                hoge = FTinyQueue_Inquire(&queue);
                        // hoge->fBoo == 1;
                // dequeue
                hoge = FTinyQueueHoge_Dealloc(&queue);
                hoge = FTinyQueue_Inquire(&queue);
                        // hoge->fBoo == sii_nil;

                FTinyQueue_Finalize(&queue); // In fact, it's unnecessary. Because the queue is empty.
            }

            SII_TINY_ARRAY_X_STATIC(Hoge, FHoge, 4096);

            void foo_array(...)
            {
                FTinyArrayHoge array;
                FHoge *hoge;

                FTinyArray_Initialize(&array);

                // append
                hoge = FTinyArrayHoge_Alloc(&array);
                hoge->fBoo = 0;
                // append
                hoge = FTinyArrayHoge_Alloc(&array);
                hoge->fBoo = 1;

                hoge = FTinyArrayHoge_InquireX(&array, 0);
                        // hoge->fBoo == 0;
                hoge = FTinyArrayHoge_InquireX(&array, 1);
                        // hoge->fBoo == 1;
                hoge = FTinyArrayHoge_InquireX(&array, 2);
                        // hoge->fBoo == sii_nil;

                FTinyArray_Finalize(&array);
            }
*/

#ifndef SII_TINY_COLL_TEMPL_H
#define SII_TINY_COLL_TEMPL_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

#ifndef SII_MEMORY_H
#include <sii/memory.h>
#endif

SII_BEGIN_C_LINKAGE

/*
    tiny stack
*/
#define FTinyStack_Initialize(self) ((self)->fPage = sii_nil, (self)->fItem = sii_nil)
#define FTinyStack_Inquire(self) ((self)->fItem)
#define FTinyStack_Finalize(self) \
{ \
    void *page; \
    while ((self)->fPage) { \
        page = (self)->fPage->fPrevPage; \
        sii_memory_free((self)->fPage); \
        (self)->fPage = page; \
    } \
}

#define SII_TINY_STACK_STRUCT(name, type, pagesize) \
typedef struct FTinyStack##name##_Page_ FTinyStack##name##_Page; \
struct FTinyStack##name##_Page_ { \
    FTinyStack##name##_Page *fPrevPage; \
    type fItem[((pagesize) - sii_sizeof(void *)) / sii_sizeof(type)]; \
}; \
typedef struct FTinyStack##name##_  FTinyStack##name; \
struct FTinyStack##name##_ { \
    FTinyStack##name##_Page *fPage; \
    type  *fItem; \
};

#define SII_TINY_STACK_PROTOTYPE(name, type, pagesize) \
type *FTinyStack##name##_Alloc(FTinyStack##name *self); \
void FTinyStack##name##_Dealloc(FTinyStack##name *self);

#define SII_TINY_STACK_ALLOC(name, type, pagesize) \
type * \
FTinyStack##name##_Alloc(FTinyStack##name *self) \
{ \
    FTinyStack##name##_Page *page; \
\
    if (self->fPage == sii_nil || self->fItem == &(self->fPage->fItem[((pagesize) - sii_sizeof(void *)) / sii_sizeof(type) - 1])) { \
        page = sii_memory_alloc(pagesize); \
        if (page == sii_nil) { \
            return sii_nil; \
        } \
        page->fPrevPage = self->fPage; \
        self->fPage = page; \
        self->fItem = page->fItem; \
        return page->fItem; \
    } else { \
        return ++(self->fItem); \
    } \
}

#define SII_TINY_STACK_DEALLOC(name, type, pagesize) \
void \
FTinyStack##name##_Dealloc(FTinyStack##name *self) \
{ \
    FTinyStack##name##_Page *page; \
\
    if (self->fItem == self->fPage->fItem) { \
        page = self->fPage->fPrevPage; \
        sii_memory_free(self->fPage); \
        self->fPage = page; \
        if (page == sii_nil) { \
            self->fItem = sii_nil; \
        } else { \
            self->fItem = &(page->fItem[((pagesize) - sii_sizeof(void *)) / sii_sizeof(type) - 1]); \
        } \
    } else { \
        (self->fItem)--; \
    } \
}

#define SII_TINY_STACK_INQUIRE_X(name, type, pagesize) \
type * \
FTinyStack##name##_InquireX(FTinyStack##name *self, sii_int in_index) \
{ \
    FTinyStack##name##_Page *page; \
    sii_int n; \
\
    if (self->fPage != sii_nil && in_index >= 0) { \
        n = self->fItem - self->fPage->fItem; \
        if (n >= in_index) { \
            return self->fPage->fItem + (n - in_index); \
        } else { \
            in_index -= n; \
            page = self->fPage->fPrevPage; \
            while (page) { \
                if (((pagesize) - sii_sizeof(void *)) / sii_sizeof(type) >= in_index) { \
                    return page->fItem + (((pagesize) - sii_sizeof(void *)) / sii_sizeof(type) - in_index); \
                } \
                in_index -= ((pagesize) - sii_sizeof(void *)) / sii_sizeof(type); \
                page = page->fPrevPage; \
            } \
        } \
    } \
    return sii_nil; \
}

#define SII_TINY_STACK_INTERFACE(name, type, pagesize) \
SII_TINY_STACK_STRUCT(name, type, pagesize) \
SII_TINY_STACK_PROTOTYPE(name, type, pagesize)

#define SII_TINY_STACK_IMPLEMENT(name, type, pagesize) \
SII_TINY_STACK_ALLOC(name, type, pagesize) \
SII_TINY_STACK_DEALLOC(name, type, pagesize)

#define SII_TINY_STACK_X_INTERFACE(name, type, pagesize) \
SII_TINY_STACK_INTERFACE(name, type, pagesize) \
type *FTinyStack##name##_InquireX(FTinyStack##name *self, sii_int in_index);

#define SII_TINY_STACK_X_IMPLEMENT(name, type, pagesize) \
SII_TINY_STACK_IMPLEMENT(name, type, pagesize) \
SII_TINY_STACK_INQUIRE_X(name, type, pagesize)

#define SII_TINY_STACK_STATIC(name, type, pagesize) \
SII_TINY_STACK_STRUCT(name, type, pagesize) \
static SII_TINY_STACK_ALLOC(name, type, pagesize) \
static SII_TINY_STACK_DEALLOC(name, type, pagesize)

#define SII_TINY_STACK_X_STATIC(name, type, pagesize) \
SII_TINY_STACK_STATIC(name, type, pagesize) \
static SII_TINY_STACK_INQUIRE_X(name, type, pagesize)

/*
    tiny queue
*/
#define FTinyQueue_Initialize(self) ((self)->fHeadPage = sii_nil, (self)->fTailPage = sii_nil, (self)->fHeadItem = sii_nil, (self)->fTailItem = sii_nil)
#define FTinyQueue_Inquire(self) ((self)->fHeadItem)
#define FTinyQueue_Finalize(self) \
{ \
    void *page; \
    while ((self)->fHeadPage) { \
        page = (self)->fHeadPage->fNextPage; \
        sii_memory_free((self)->fHeadPage); \
        (self)->fHeadPage = page; \
    } \
}

#define SII_TINY_QUEUE_STRUCT(name, type, pagesize) \
typedef struct FTinyQueue##name##_Page_ FTinyQueue##name##_Page; \
struct FTinyQueue##name##_Page_ { \
    FTinyQueue##name##_Page *fNextPage; \
    type fItem[((pagesize) - sii_sizeof(void *)) / sii_sizeof(type)]; \
}; \
typedef struct FTinyQueue##name##_  FTinyQueue##name; \
struct FTinyQueue##name##_ { \
    FTinyQueue##name##_Page *fHeadPage; \
    FTinyQueue##name##_Page *fTailPage; \
    type  *fHeadItem; \
    type  *fTailItem; \
}; \

#define SII_TINY_QUEUE_PROTOTYPE(name, type, pagesize) \
type *FTinyQueue##name##_Alloc(FTinyQueue##name *self); \
void FTinyQueue##name##_Dealloc(FTinyQueue##name *self);

#define SII_TINY_QUEUE_ALLOC(name, type, pagesize) \
type * \
FTinyQueue##name##_Alloc(FTinyQueue##name *self) \
{ \
    FTinyQueue##name##_Page *page; \
\
    if (self->fHeadPage == sii_nil) { \
        page = sii_memory_alloc(pagesize); \
        if (page == sii_nil) { \
            return sii_nil; \
        } \
        page->fNextPage = sii_nil; \
        self->fHeadPage = page; \
        self->fTailPage = page; \
        self->fHeadItem = page->fItem; \
        self->fTailItem = page->fItem; \
        return page->fItem; \
    } else if (self->fTailItem == &(self->fTailPage->fItem[((pagesize) - sii_sizeof(void *)) / sii_sizeof(type) - 1])) { \
        page = sii_memory_alloc(pagesize); \
        if (page == sii_nil) { \
            return sii_nil; \
        } \
        page->fNextPage = sii_nil; \
        self->fTailPage->fNextPage = page; \
        self->fTailPage = page; \
        self->fTailItem = page->fItem; \
        return page->fItem; \
    } else { \
        return ++(self->fTailItem); \
    } \
}

#define SII_TINY_QUEUE_DEALLOC(name, type, pagesize) \
void \
FTinyQueue##name##_Dealloc(FTinyQueue##name *self) \
{ \
    FTinyQueue##name##_Page *page; \
\
    if (self->fHeadItem == self->fTailItem) { \
        sii_memory_free(self->fHeadPage); \
        self->fHeadPage = sii_nil; \
        self->fTailPage = sii_nil; \
        self->fHeadItem = sii_nil; \
        self->fTailItem = sii_nil; \
    } else if (self->fHeadItem == &(self->fHeadPage->fItem[((pagesize) - sii_sizeof(void *)) / sii_sizeof(type) - 1])) { \
        page = self->fHeadPage->fNextPage; \
        sii_memory_free(self->fHeadPage); \
        self->fHeadPage = page; \
        self->fHeadItem = page->fItem; \
    } else { \
        (self->fHeadItem)++; \
    } \
}

#define SII_TINY_QUEUE_INQUIRE_X(name, type, pagesize) \
type * \
FTinyQueue##name##_InquireX(FTinyQueue##name *self, sii_int in_index) \
{ \
    FTinyQueue##name##_Page *page; \
    sii_int n; \
\
    if (self->fHeadPage != sii_nil && in_index >= 0) { \
        if (self->fHeadPage == self->fTailPage) { \
            n = self->fTailItem - self->fHeadItem; \
        } else { \
            n = &(self->fHeadPage->fItem[((pagesize) - sii_sizeof(void *)) / sii_sizeof(type) - 1]) - self->fHeadItem; \
        } \
        if (n >= in_index) { \
            return self->fHeadItem + in_index; \
        } \
        page = self->fHeadPage->fNextPage; \
        while (page) { \
            in_index -= n + 1; \
            if (page == self->fTailPage) { \
                n = self->fTailItem - page->fItem; \
            } else { \
                n = ((pagesize) - sii_sizeof(void *)) / sii_sizeof(type) - 1; \
            } \
            if (n >= in_index) { \
                return page->fItem + in_index; \
            } \
            page = page->fNextPage; \
        } \
    } \
    return sii_nil; \
}

#define SII_TINY_QUEUE_INTERFACE(name, type, pagesize) \
SII_TINY_QUEUE_STRUCT(name, type, pagesize) \
SII_TINY_QUEUE_PROTOTYPE(name, type, pagesize)

#define SII_TINY_QUEUE_IMPLEMENT(name, type, pagesize) \
SII_TINY_QUEUE_ALLOC(name, type, pagesize) \
SII_TINY_QUEUE_DEALLOC(name, type, pagesize)

#define SII_TINY_QUEUE_X_INTERFACE(name, type, pagesize) \
SII_TINY_QUEUE_INTERFACE(name, type, pagesize) \
type *FTinyQueue##name##_InquireX(FTinyQueue##name *self, sii_int in_index);

#define SII_TINY_QUEUE_X_IMPLEMENT(name, type, pagesize) \
SII_TINY_QUEUE_IMPLEMENT(name, type, pagesize) \
SII_TINY_QUEUE_INQUIRE_X(name, type, pagesize)

#define SII_TINY_QUEUE_STATIC(name, type, pagesize) \
SII_TINY_QUEUE_STRUCT(name, type, pagesize) \
static SII_TINY_QUEUE_ALLOC(name, type, pagesize) \
static SII_TINY_QUEUE_DEALLOC(name, type, pagesize)

#define SII_TINY_QUEUE_X_STATIC(name, type, pagesize) \
SII_TINY_QUEUE_STATIC(name, type, pagesize) \
static SII_TINY_QUEUE_INQUIRE_X(name, type, pagesize)

/*
    tiny array
*/
#define FTinyArray_Initialize(self) ((self)->fHeadPage = sii_nil, (self)->fTailPage = sii_nil, (self)->fTailItem = sii_nil)
#define FTinyArray_Finalize(self) \
{ \
    void *page; \
    while ((self)->fHeadPage) { \
        page = (self)->fHeadPage->fNextPage; \
        sii_memory_free((self)->fHeadPage); \
        (self)->fHeadPage = page; \
    } \
}

#define SII_TINY_ARRAY_STRUCT(name, type, pagesize) \
typedef struct FTinyArray##name##_Page_ FTinyArray##name##_Page; \
struct FTinyArray##name##_Page_ { \
    FTinyArray##name##_Page *fNextPage; \
    type fItem[((pagesize) - sii_sizeof(void *)) / sii_sizeof(type)]; \
}; \
typedef struct FTinyArray##name##_  FTinyArray##name; \
struct FTinyArray##name##_ { \
    FTinyArray##name##_Page *fHeadPage; \
    FTinyArray##name##_Page *fTailPage; \
    type  *fTailItem; \
}; \

#define SII_TINY_ARRAY_X_PROTOTYPE(name, type, pagesize) \
type *FTinyArray##name##_Alloc(FTinyArray##name *self); \
type *FTinyArray##name##_InquireX(FTinyArray##name *self, sii_int in_index);

#define SII_TINY_ARRAY_ALLOC(name, type, pagesize) \
type * \
FTinyArray##name##_Alloc(FTinyArray##name *self) \
{ \
    FTinyArray##name##_Page *page; \
\
    if (self->fHeadPage == sii_nil) { \
        page = sii_memory_alloc(pagesize); \
        if (page == sii_nil) { \
            return sii_nil; \
        } \
        page->fNextPage = sii_nil; \
        self->fHeadPage = page; \
        self->fTailPage = page; \
        self->fTailItem = page->fItem; \
        return page->fItem; \
    } else if (self->fTailItem == &(self->fTailPage->fItem[((pagesize) - sii_sizeof(void *)) / sii_sizeof(type) - 1])) { \
        page = sii_memory_alloc(pagesize); \
        if (page == sii_nil) { \
            return sii_nil; \
        } \
        page->fNextPage = sii_nil; \
        self->fTailPage->fNextPage = page; \
        self->fTailPage = page; \
        self->fTailItem = page->fItem; \
        return page->fItem; \
    } else { \
        return ++(self->fTailItem); \
    } \
}

#define SII_TINY_ARRAY_INQUIRE_X(name, type, pagesize) \
type * \
FTinyArray##name##_InquireX(FTinyArray##name *self, sii_int in_index) \
{ \
    FTinyArray##name##_Page *page; \
    sii_int n; \
\
    if (self->fHeadPage != sii_nil && in_index >= 0) { \
        if (self->fHeadPage == self->fTailPage) { \
            n = self->fTailItem - self->fHeadPage->fItem; \
        } else { \
            n = ((pagesize) - sii_sizeof(void *)) / sii_sizeof(type) - 1; \
        } \
        if (n >= in_index) { \
            return self->fHeadPage->fItem + in_index; \
        } \
        page = self->fHeadPage->fNextPage; \
        while (page) { \
            in_index -= n + 1; \
            if (page == self->fTailPage) { \
                n = self->fTailItem - page->fItem; \
            } else { \
                n = ((pagesize) - sii_sizeof(void *)) / sii_sizeof(type) - 1; \
            } \
            if (n >= in_index) { \
                return page->fItem + in_index; \
            } \
            page = page->fNextPage; \
        } \
    } \
    return sii_nil; \
}

#define SII_TINY_ARRAY_X_INTERFACE(name, type, pagesize) \
SII_TINY_ARRAY_STRUCT(name, type, pagesize) \
SII_TINY_ARRAY_X_PROTOTYPE(name, type, pagesize)

#define SII_TINY_ARRAY_X_IMPLEMENT(name, type, pagesize) \
SII_TINY_ARRAY_ALLOC(name, type, pagesize) \
SII_TINY_ARRAY_INQUIRE_X(name, type, pagesize)

#define SII_TINY_ARRAY_X_STATIC(name, type, pagesize) \
SII_TINY_ARRAY_STRUCT(name, type, pagesize) \
static SII_TINY_ARRAY_ALLOC(name, type, pagesize) \
static SII_TINY_ARRAY_INQUIRE_X(name, type, pagesize)

SII_END_C_LINKAGE

#endif
