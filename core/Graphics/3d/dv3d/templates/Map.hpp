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
#ifndef _MAP_H
#define _MAP_H

#include "DynamicArray.hpp"

namespace GraphicsTemplates
{
	template <class KeyType, class ValueType>
	class Map
	{
		public:
			Map();
			~Map();

			bool containsKey(KeyType key);
			ValueType getValueForKey(KeyType key);
			int add(KeyType key, ValueType value);
			void remove(KeyType key);
			unsigned int getSize();

		private:
			GraphicsTemplates::DynamicArray<KeyType> m_Keys;
			GraphicsTemplates::DynamicArray<ValueType> m_Values;
	};
}

#include "Map.cpp"

#endif // _MAP_H