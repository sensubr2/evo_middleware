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

#include "DynamicArray.hpp"

/** Todo: Replace all new, delete with NDS new **/

using namespace GraphicsTemplates;

/**
 Constructor : Creates an empty array.
 */
template <class T>
DynamicArray<T> ::DynamicArray()
{
	m_Data = new T[1];
	m_Capacity = 1;
	m_Used = 0;
}
/**
 Constructor : Creates an empty array of capacity 'size'.
 @param : size - Size of the array to create.
 */
template <class T>
DynamicArray<T>::DynamicArray(unsigned int size)
{
	m_Data = new T[size];
	m_Capacity = size;
}
 /**
 Destructor for DynamicArray.
 */
template <class T>
DynamicArray<T>::~DynamicArray()
{
	delete[] m_Data;
}
 /**
 To get the Data at particular index.
 @param : index of the data to be fetched.
 */
template <class T>
T& DynamicArray<T>::getData(unsigned int index)
{
	return m_Data[index];
}

/**
 Resize the array - expanding or contracting.
 @param : the new index to which the array needs to be resized.
 */
template <class T>
void DynamicArray<T>::resize(unsigned int size)
{
	if(size < m_Capacity)
	{
		return; /* Capacity of the array is already more than the requested size. So no further reallocation.*/
	}
	T* newDataArray = new T[size];
	for (unsigned int i = 0; i < m_Used; i++)
	{
		newDataArray[i] = m_Data[i];
	}

	delete[] m_Data;
	m_Data = newDataArray;
	m_Capacity = size;
}

 /**
 To add a generic item at the end of the array.
 @param : 'item' - The data to be added to the array.
 */
template <class T>
unsigned int DynamicArray<T>::add(T item)
{
	if((m_Used + 1) > m_Capacity)
	{
		resize(m_Used + 5);
	}
	m_Data[m_Used++] = item;
	return (m_Used-1);
}

/**
 To add a generic item at a particular index. All the subsequent elements will be incremented by 1 unit.
 @param : 'item' - The data to be added to the array.
 @param : index - The index at which data needs to be inserted.
 */
template <class T>
unsigned int DynamicArray<T>::add(unsigned int index, T item)
{
	if (index > m_Used)
	{
		return -1;
	}
	add(item);
	for( int i = (m_Used-1); i > index; i--)
	{
		m_Data[i] = m_Data[i-1];
	}
	m_Data[index] = item;
	return index;
}

/**
 To get the index of an item in the array.
 @param : 'item' - The item for which the index needs to be found.
 */
template <class T>
int DynamicArray<T>::indexOf(T item)
{
	for(unsigned int i = 0; i < m_Used; i++)
	{
		if (m_Data[i] == item)
			return i;
	}

	return -1;
}

/**
 To remove an item at the particular index. All the subsequant elements will decremented by 1 unit
 @param : 'item' - The data to be added to the array.
 */
template <class T>
void DynamicArray<T>::removeAt(unsigned int index)
{
	if(index > m_Used)
		return;

	for (unsigned int i = index; i < (m_Used -1); i++)
	{
		m_Data[i] = m_Data[i+1];
	}
	m_Used--;
}

 /**
 To return the number of elements in the array.
 */
template <class T>
unsigned int DynamicArray<T>::getSize()
{
	return m_Used;
}

 /**
 To get the capacity of an array. The amount of space currently reserved for insertion.
 */
template <class T>
unsigned int DynamicArray<T>::getCapacity()
{
	return m_Capacity;
}

 /**
 To clear the contents of array and sets the capacity to 0.
 */
template <class T>
void DynamicArray<T>::clear()
{
	m_Used = 0;
}
