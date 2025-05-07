/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/templates/string.h>
#include <mde/templates/array.h>
#include <cstdio>
#include <ctype.h>
#include <cstring>

namespace MDE
{
	String::SharedString::~SharedString()
	{
		delete[] data;
	}

	String::SharedString::SharedString(unsigned int length)
	{
		this->length = length;
		this->data = new char[length+1];
		MDE_CHECK(NULL != this->data, "Out of memory when allocating string");
		this->data[length] = 0;
		this->refCount = 1;
	}
		
	void String::SharedString::addRef()
	{
		refCount++;
	}
	
	void String::SharedString::release()
	{
		refCount--;
		if (refCount < 1) delete this;
	}

	void String::SharedString::setData(const char *source, unsigned int length)
	{
		if (length > this->length)
		{
			MDE_GENERAL_ERROR( "String::SharedString::setData() with source bytes > destination length");
		}
		::strncpy(this->data, source, length);
	}

	String::String(SharedString* shared)
	{
		this->shared = shared;
	}

	String::String()
	{
		shared = new SharedString(0);
	}

	String::String(int value)
	{
		char buf[25];
		::snprintf(buf, 25, "%i", value);
		unsigned int length = static_cast<unsigned int>(::strlen(buf));
		shared = new SharedString(length);
		shared->setData(buf, length);
	}

	String::String(float value)
	{
		char buf[25];
		::snprintf(buf, 25, "%f", value);
		unsigned int length = static_cast<unsigned int>(::strlen(buf));
		shared = new SharedString(length);
		shared->setData(buf, length);
	}

	String::String(const char* cstr)
	{
		MDE_CHECK(NULL != cstr, "Tried to initialize a String with a NULL pointer");
		unsigned int length = static_cast<unsigned int>(::strlen(cstr));
		shared = new SharedString(length);
		shared->setData(cstr, length);
	}

	String::String(char* str, unsigned int length)
	{
		MDE_CHECK(NULL != str, "Tried to initialize a String with a NULL pointer");
		shared = new SharedString(length);
		shared->setData(str, length);
	}

	String::String(const String &s)
	{
		shared = s.shared;
		shared->addRef();
	}

	String::~String()
	{
		shared->release();
	}

	String String::operator = (const String& s)
	{
		shared->release();
		shared = s.shared;
		shared->addRef();
		return *this;
	}

	bool String::operator == (String s)
	{
		if (shared == s.shared) return true;
		if (shared->length != s.shared->length) return false;
		return 0 == ::strncmp(shared->data, s.shared->data, shared->length);
	}

	bool String::operator != (String s)
	{
		return !(*this == s);
	}

	String String::operator + (String s)
	{
		SharedString* ns = new SharedString(getLength() + s.getLength());
		for (unsigned int i = 0; i < shared->length; i++) ns->data[i] = shared->data[i];
		for (unsigned int i = 0; i < s.shared->length; i++) ns->data[shared->length+i] = s.shared->data[i];
		return String(ns);
	}

	String String::operator += (String s)
	{
		String k = *this + s;
		shared->release();
		shared = k.shared;
		shared->addRef();
		return *this;
	}

	unsigned int String::getLength()
	{
		return shared->length;
	}

	const char* String::getCharString()
	{
		return shared->data;
	}

	void String::split(const char separator, Array<String>& output)
	{
		int separators = 0;
		for (unsigned int i = 0; i < shared->length; i++) if (shared->data[i] == separator) separators++;
		output.reserve(output.getSize()+separators+1);

		char* last = shared->data;
		char* current = shared->data;
		for (unsigned int i = 0; i < shared->length; i++)
		{
			if (*current == separator)
			{
				output.add(String(last, (unsigned int)(current-last)));
				last = current+1;
			}
			current++;
		}
		output.add(String(last, (unsigned int)(current-last)));
	}

	void String::strip(const char character)
	{
		/* Count characters to remove */
		int num = 0;
		for(unsigned int i = 0; i < shared->length; i++)
		{
			if(shared->data[i] == character) num++;
		}

		/* Copy everything else */
		int newlen = shared->length-num;
		SharedString *newShared = new SharedString(newlen);
		MDE_CHECK(NULL != newShared, "Out of memory when allocating memory for a stripped string");
		char *newData = newShared->data;
		for(unsigned int i = 0; i < shared->length; i++)
		{
			if(shared->data[i] != character)
			{
				*newData++ = shared->data[i];
			}
		}

		/* Release ownership to previous string and create a new */
		shared->release();
		shared = newShared;
	}

	String String::toLower()
	{
		unsigned int newlen = shared->length;
		char* newData = new char[newlen+1];
		for(unsigned int i = 0; i < shared->length; i++)
			newData[i] = tolower(shared->data[i]);
		newData[newlen] = '\0';
		String s = String(newData);
		delete []newData;
		return s;
		
	}

	String String::toUpper()
	{
		unsigned int newlen = shared->length;
		char* newData = new char[newlen+1];
		for(unsigned int i = 0; i < shared->length; i++)
			newData[i] = toupper(shared->data[i]);
		newData[newlen] = '\0';
		String s = String(newData);
		delete []newData;
		return s;
	}

}
