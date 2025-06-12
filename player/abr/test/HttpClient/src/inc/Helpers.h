/*
 * Copyright (c) 2011: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: //depot/_Core/Latest/Streaming/PublishingPoint/Helpers.h#1 $
 */

#ifndef __HELPERS_H__
#define __HELPERS_H__

#ifdef CURL_STATICLIB

#include "curl/curl.h"
#include "PortableObjects.h"

namespace abr {
namespace curl {

/// @returns true if the curl library claims to have compression support (through libz)
bool CompressionSupported();

void LogCurlVersion();

/**
 * Wrapper for libcurl's single-linked list.
 */
class Slist : private abr::porting::noncopyable {
public:
	/**
	 * Constructor.
	 */
	Slist() : _s(0) {
	}
	/**
	 * Destructor cleans up the slist.
	 */
	~Slist() {
		if(_s != 0) {
			::curl_slist_free_all(_s);
			_s = 0;
		}
	}
	/**
	 * Add the item specified to the list.
	 */
	template <typename T>
	void append(const T *t) {
		_s = ::curl_slist_append(_s, t);
	}
	/**
	 * Get at the inner curl_slist.
	 */
	operator curl_slist *() const {
		return _s;
	}
private:
	///The inner list.
	curl_slist *_s;
};

/**
 * Interface for setting libcurl easy options.
 */
struct OptionSetter {
	/**
	 * Virtual destructor.
	 */
	virtual ~OptionSetter() {}
	/**
	 * Set the option on the easy handle specified.
	 */
	virtual void setOption(CURL *handle) const = 0;
};

/**
 * Setter used where option is known at compile time but parameter value is not.
 */
template <CURLoption O, typename T>
class EasyOptionSetter : public OptionSetter {
public:
	/**
	 * Initialise value in constructor.
	 * @param[in] parameter The value.
	 */
	EasyOptionSetter(const T &parameter) : _parameter(parameter) {
	}
	/**
	 * Set the option on the handle specified.
	 */
	virtual void setOption(CURL *handle) const {
		::curl_easy_setopt(handle, O, _parameter);
	}
private:
	///The value.
	const T &_parameter;
};

/**
 * Template specialisation for Slist.
 */
template<CURLoption O>
class EasyOptionSetter<O, Slist> : public OptionSetter {
public:
	EasyOptionSetter(const Slist &parameter) : _parameter(parameter) {
	}
	virtual void setOption(CURL *handle) const {
		::curl_easy_setopt(handle, O, static_cast<curl_slist *>(_parameter));
	}
private:
	const Slist &_parameter;
};

/**
 * Alternative setter used where option is yes/no.
 */
template<CURLoption O, bool PARAM>
class EasyBoolOptionSetter : public OptionSetter {
public:
	virtual void setOption(CURL *handle) const {
		::curl_easy_setopt(handle, O, PARAM ? 1L : 0L);
	}
};

} //namespace curl
} //namespace abr

#endif //CURL_STATICLIB


#endif //__HELPERS_H__
