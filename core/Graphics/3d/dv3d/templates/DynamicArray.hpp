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

namespace GraphicsTemplates
{
	template <class T>
	class DynamicArray
	{
		public:
			 /**
			 Constructor : Creates an empty array.
			 */
			DynamicArray();
			/**
			 Constructor : Creates an empty array of capacity 'size'.
			 @param : size - Size of the array to create.
			 */
			DynamicArray(unsigned int size);
			 /**
			 Destructor for DynamicArray.
			 */
			~DynamicArray();
			 /**
			 To get the Data at particular index.
			 @param : index of the data to be fetched.
			 */
			T& getData(unsigned int index);
			
			/**
			 Resize the array - expanding or contracting.
			 @param : the new index to which the array needs to be resized.
			 */			
			void resize(unsigned int size);

			 /**
			 To add a generic item at the end of the array.
			 @param : 'item' - The data to be added to the array. 
			 */
			unsigned int add(T item);
			/**
			 To add a generic item at a particular index. All the subsequent elements will be incremented by 1 unit. 
			 @param : 'item' - The data to be added to the array. 
			 @param : index - The index at which data needs to be inserted. 
			 */
			unsigned int add(unsigned int index, T item);
			/**
			 To get the index of an item in the array.
			 @param : 'item' - The item for which the index needs to be found.
			 */
			int indexOf(T item);
			/**
			 To remove an item at the particular index. All the subsequant elements will decremented by 1 unit 
			 @param : 'item' - The data to be added to the array. 
			 */
			void removeAt(unsigned int index);
			 /**
			 To return the number of elements in the array. 
			 */
			unsigned int getSize();
			 /**
			 To get the capacity of an array. The amount of space currently reserved for insertion.
			 */
			unsigned int getCapacity();
			 /**
			 To clear the contents of array and sets the capacity to 0.
			 */
			void clear();

		private:
			 /**
			 Pointer to the first element in the data array
			 */
			 T* m_Data;

			/**
			 The maximum number of elements the array currently can contain
			 */
			 unsigned int m_Capacity;

			/**
			 The number of elements currently contained in the array.
			 Less than or equal to the arrays capacity.
			 */
			 unsigned int m_Used;
	};
}
#include "DynamicArray.cpp"

#endif //_DYNAMICARRAY_H