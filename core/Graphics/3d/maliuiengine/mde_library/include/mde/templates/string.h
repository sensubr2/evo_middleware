/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_STRING_H_
#define _MDE_STRING_H_

namespace MDE
{
	/**
		Template class for representing strings.
		@ingroup Templates
	*/

	// forward declaration
	template <typename T> class Array;
	
	class String
	{
		/**
			Internal class representing a string. Can be referenced by multiple String objects, to avoid 
			duplication of string data in memory.
		*/
		class SharedString
		{
			~SharedString();
		public:		
			char* data;
			unsigned int length;
			int refCount;
			SharedString(unsigned int length);
			void setData(const char *source, unsigned int length);
			void addRef();
			void release();
		};

		/**
			A SharedString containing the Strings actual data
		*/
		SharedString* shared;

		/**
			Private constructor to create a string from a given SharedString
		*/
		String(SharedString* shared);
	public:

		/**
			Constructs a empty string.
		*/
		String();

		/**
			Constructs a string initialized with a int value.
			@param value Int value to initialize with.
		*/
		String(int value);

		/**
			Constructs a string initialized with a float value.
			@param value Float value to initialize with.
		*/
		String(float value);		

		/**
			Constructs a string initialized with all the characters from a char array.
			@param cstr Array of chars to copy.
		*/
		String(const char* cstr);

		/**
			Constructs a string initialized with a specified number of characters from a char array.
			@param str Array of chars to copy.
			@param count Number of chars to copy from the char array.
		*/
		String(char* str, unsigned int count);

		/**
			Assigns one string to another.
			@param s String to assign from.
		*/
		String(const String& s);
		
		/**
			Destroys the string.
		*/
		~String();

		/**
			Assigns one string to another
			@param s String to assign from.
			@return Returns a String with the same value as s.
		*/
		String operator = (const String& s);

		/**
			Compares two strings. 
			@param s String to compare with.
			@return Returns true if the strings are equal, otherwise returns false.
		*/
		bool operator == (String s);

		/**
			Compares two strings.
			@param s String to compare with.
			@return Returns true if the strings are different, otherwise returns false.
		*/
		bool operator != (String s);

		/**
			Concatenates two strings.
			@param s String to concatenate with.
			@return A string containing the result of concatenating the two strings.
		*/
		String operator + (String s);

		/**
			Appends one string to another.
			@param s String to append
			@return A string containing the result of appending one string to another.
		*/
		String operator += (String s);

		/**
			Returns the number of characters in a string. 
			@return The number of characters in the string.
		*/
		unsigned int getLength();

		/**
			Returns an array of chars representing the content of a string.
			@return A char array representing the content of the string.
		*/
		const char* getCharString();
		
		/**
			Splits a string into separate strings at each occurence of a separator character.
			The separator character will not occur in the result. Each splitted substring will
			be added to the output array list, which must be provided. The output list will
			not be cleared prior to adding. If the string contains only a separator character,
			two empty strings will be added to the output list. If the string contains no separator
			characters, the entire string will be added to the output list as one entry.
			@param separator The character to split at.
			@param outputList A reference to an array of strings to which the splitted substrings will be added.
		*/
		void split(const char separator, Array<String>& outputList);
		
		/**
			Removes all occurrences of the specified character from the string.
			@param character The character to remove.
		*/
		void strip(const char character);

		/**
		*	Returns an upper case copy of the string.
		*	@return A upper case copy of the string.
		*/
		String toUpper();

		/**
		*	Returns an lower case copy of the string.
		*	@return A lower case copy of the string.
		*/
		String toLower();
	};
}


#endif //_MDE_STRING_H_
