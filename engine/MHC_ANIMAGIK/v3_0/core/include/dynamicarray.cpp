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
*  Description           :  Generic Dynamic Array implementation.
*  File Name           :  DynamicArray
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

/** Todo: Replace all new, delete with NDS new **/

using namespace Animagik;

/**
 Constructor : Creates an empty array.
 */
template <class T>
DynamicArray<T> ::DynamicArray()
{
    m_Data = (T*)AXBase::heapAllocate(sizeof(T) * 5);
    m_Capacity = 5;
    m_Used = 0;
}
/**
 Constructor : Creates an empty array of capacity 'size'.
 @param : size - Size of the array to create.
 */
template <class T>
DynamicArray<T>::DynamicArray(AX_UINT32 size)
{
    m_Data = (T*)AXBase::heapAllocate(sizeof(T) * size);
    m_Capacity = size;
}
 /**
 Destructor for DynamicArray.
 */
template <class T>
DynamicArray<T>::~DynamicArray()
{
    AXBase::heapDeallocate(m_Data);
}
 /**
 To get the Data at particular index.
 @param : index of the data to be fetched.
 */
template <class T>
T& DynamicArray<T>::getData(AX_UINT32 index)
{
    return m_Data[index];
}

/**
 Resize the array - expanding or contracting.
 @param : the new index to which the array needs to be resized.
 */
template <class T>
void DynamicArray<T>::resize(AX_UINT32 size)
{
    if(size < m_Capacity)
    {
        return; /* Capacity of the array is already more than the requested size. So no further reallocation.*/
    }

    T* newDataArray = (T*)AXBase::heapAllocate(sizeof(T) * size);
    
    for (AX_UINT32 i = 0; i < m_Used; i++)
    {
        newDataArray[i] = m_Data[i];
    }
    
    AXBase::heapDeallocate(m_Data);
    m_Data = newDataArray;
    m_Capacity = size;
}

 /**
 To add a generic item at the end of the array.
 @param : 'item' - The data to be added to the array.
 */
template <class T>
AX_UINT32 DynamicArray<T>::add(T item)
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
AX_UINT32 DynamicArray<T>::add(AX_UINT32 index, T item)
{
    if (index > m_Used)
    {
        return -1;
    }
    add(item);
    for( AX_UINT32 i = (m_Used-1); i > index; i--)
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
    for(AX_UINT32 i = 0; i < m_Used; i++)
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
void DynamicArray<T>::removeAt(AX_UINT32 index)
{
    if(index > m_Used)
        return;

    for (AX_UINT32 i = index; i < (m_Used -1); i++)
    {
        m_Data[i] = m_Data[i+1];
    }
    m_Used--;
}

 /**
 To return the number of elements in the array.
 */
template <class T>
AX_UINT32 DynamicArray<T>::getSize()
{
    return m_Used;
}

 /**
 To get the capacity of an array. The amount of space currently reserved for insertion.
 */
template <class T>
AX_UINT32 DynamicArray<T>::getCapacity()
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


/**
 * To print the elements of the array.
 */

template <class T>
void DynamicArray<T>::printElements()
{
    /*printf("PrintElements Start\n");
    for (AX_UINT32 i = 0; i < m_Used; i++)
    {
        printf("Index: %d Data:%d\n", i, m_Data[i]);
    }
    printf("PrintElements End\n");*/

}

/**
 * To print the elements of the array.
 */

template <class T>
AX_UINT32 DynamicArray<T>::push_back(T item)
{
    return add(item);
}

template <class T>
AX_UINT32 DynamicArray<T>::push_front(T item)
{
    return add(0, item);
}

template <class T>
void DynamicArray<T>::remove(T item)
{
    AX_UINT32 index = 0;

    index = indexOf(item);
    removeAt(index);
}

template <class T>
T& DynamicArray<T>::front()
{
    return getData(0);
}

template <class T>
T& DynamicArray<T>::back()
{
    return getData(m_Used-1);
}

template <class T>
void DynamicArray<T>::sort(CompareFn fn)
{
    sort(0, m_Used - 1, fn);
}

template <class T>
void DynamicArray<T>::swap(T &value1, T &value2)
{
    const T t = value1;
    value1 = value2;
    value2 = t;
}

template <class T>
void DynamicArray<T>::sort(AX_UINT32 startIndex, AX_UINT32 endIndex, CompareFn fn)
{
    top:
        int span = endIndex - startIndex;

        if (span < 2)
        {
            return;
        }

        --endIndex;

        AX_UINT32 low = startIndex, high = endIndex - 1;
        AX_UINT32 pivot = startIndex + span / 2;

        if (fn(m_Data[endIndex], m_Data[startIndex]))
        {
            swap(m_Data[endIndex], m_Data[startIndex]);
        }

        if (span == 2)
        {
            return;
        }

        if (fn(m_Data[pivot], m_Data[startIndex]))
        {
            swap(m_Data[pivot], m_Data[startIndex]);
        }

        if (fn(m_Data[endIndex], m_Data[pivot]))
        {
            swap(m_Data[endIndex], m_Data[pivot]);
        }

        if (span == 3)
        {
            return;
        }

        swap(m_Data[pivot], m_Data[endIndex]);

        while (low < high)
        {
            while (low < high && fn(m_Data[low], m_Data[endIndex]))
                ++low;

            while (high > low && fn(m_Data[endIndex], m_Data[high]))
                --high;

            if (low < high)
            {
                swap(m_Data[low], m_Data[high]);
                ++low;
                --high;
            }
            else
            {
                break;
            }
        }

        if (fn(m_Data[low], m_Data[endIndex]))
            ++low;

        swap(m_Data[endIndex], m_Data[low]);
        sort(startIndex, low, fn);

        startIndex = low + 1;
        ++endIndex;
        goto top;
}

template <class T>
AX_BOOL DynamicArray<T>::isAvailable(T item)
{
    AX_INT32 index = -1;
    AX_BOOL retStatus = AX_FALSE;
    
    index = indexOf(item);

    if(index != -1)
    {
        retStatus = AX_TRUE;
    }
    return retStatus;
}   



