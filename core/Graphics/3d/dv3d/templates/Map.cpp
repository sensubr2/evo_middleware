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
*  Description	       :  Generic MAP <key, value> implementation
*  File Name           :  MAP
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#include "Map.hpp"

using namespace GraphicsTemplates;

template <class KeyType, class ValueType>
Map<KeyType, ValueType> :: Map()
{

}

template <class KeyType, class ValueType>
Map<KeyType, ValueType> :: ~Map()
{

}

template <class KeyType, class ValueType>
bool Map<KeyType, ValueType> :: containsKey(KeyType key)
{
	if(m_Keys.indexOf(key) != -1)
		return true;
	else
		return false;
}

template <class KeyType, class ValueType>
ValueType Map<KeyType, ValueType> :: getValueForKey(KeyType key)
{
	unsigned int index = (unsigned int)m_Keys.indexOf(key);
	return m_Values.getData(index);
}

template <class KeyType, class ValueType>
int Map<KeyType, ValueType> :: add(KeyType key, ValueType value)
{
	int index = m_Keys.indexOf(key);
	if (index == -1)
	{
		m_Keys.add(key);
		index = m_Values.add(value);
	}
	return index;
}

template <class KeyType, class ValueType>
void Map<KeyType, ValueType> :: remove(KeyType key)
{
	int index  = m_Keys.indexOf(key);
	if(index != -1)
	{
		m_Keys.removeAt(index);
		m_Values.removeAt(index);
	}
}

template <class KeyType, class ValueType>
unsigned int Map<KeyType, ValueType> :: getSize()
{
	return m_Keys.getSize();
}