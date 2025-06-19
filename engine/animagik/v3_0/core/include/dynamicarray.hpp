/* ****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  3D UI Engine
*  Task/Module Name    :  NDS Templates
*  Description	       :  Generic Dynamic Array implementation.
*  File Name           :  DynamicArray
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#ifndef _DYNAMICARRAY_H
#define _DYNAMICARRAY_H

namespace Animagik
{
    template <class T>
	class DynamicArray : public AXBase
    {
        typedef AX_BOOL (*CompareFn)(T firstIndex, T secondIndex);
        public:
             /**
             Constructor : Creates an empty array.
             */
            DynamicArray();
            /**
             Constructor : Creates an empty array of capacity 'size'.
             @param : size - Size of the array to create.
             */
            DynamicArray(AX_UINT32 size);
             /**
             Destructor for DynamicArray.
             */
            ~DynamicArray();
             /**
             To get the Data at particular index.
             @param : index of the data to be fetched.
             */
            T& getData(AX_UINT32 index);

            /**
             Resize the array - expanding or contracting.
             @param : the new index to which the array needs to be resized.
             */
            void resize(AX_UINT32 size);

             /**
             To add a generic item at the end of the array.
             @param : 'item' - The data to be added to the array.
             */
            AX_UINT32 add(T item);
            /**
             To add a generic item at a particular index. All the subsequent elements will be incremented by 1 unit.
             @param : 'item' - The data to be added to the array.
             @param : index - The index at which data needs to be inserted.
             */
            AX_UINT32 add(AX_UINT32 index, T item);
            /**
             To get the index of an item in the array.
             @param : 'item' - The item for which the index needs to be found.
             */
            int indexOf(T item);
            /**
             To remove an item at the particular index. All the subsequant elements will decremented by 1 unit
             @param : 'item' - The data to be added to the array.
             */
            void removeAt(AX_UINT32 index);
             /**
             To return the number of elements in the array.
             */
            AX_UINT32 getSize();
             /**
             To get the capacity of an array. The amount of space currently reserved for insertion.
             */
            AX_UINT32 getCapacity();

             /**
             To clear the contents of array and sets the capacity to 0.
             */
            void clear();

            /**
             For debug, used to print the elements
             */
            void printElements();

            /*Push the element to back of the list*/
            AX_UINT32 push_back(T item);

            /*Push the element to front of the list*/
            AX_UINT32 push_front(T item);

            /*Remove the element from the array*/
            void remove(T item);

            /*Get the last element*/
            T& back();

            /*Get the front element*/
            T& front();

            /*Sort the array in ascending order*/
            void sort(CompareFn fn);

            AX_BOOL isAvailable(T item);


        private:
             /**
             Pointer to the first element in the data array
             */
             T* m_Data;

            /**
             The maximum number of elements the array currently can contain
             */
             AX_UINT32 m_Capacity;

            /**
             The number of elements currently contained in the array.
             Less than or equal to the arrays capacity.
             */
             AX_UINT32 m_Used;


            void swap(T &value1, T &value2);
            void sort(AX_UINT32 startIndex, AX_UINT32 endIndex, CompareFn fn);
    };
};

#include "dynamicarray.cpp"

#endif //_DYNAMICARRAY_H

