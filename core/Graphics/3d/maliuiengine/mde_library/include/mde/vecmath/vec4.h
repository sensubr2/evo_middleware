
/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_VEC4_H_
#define _MDE_VEC4_H_
#include <math.h>

namespace MDE
{
	/**
		Template class for 4-component vector storage and manipulation.
		@ingroup Vecmath
	*/
	template <typename T> class vec4t
	{
	public:
		/**
			Vector components, represented as a union between
			four values (x, y, z and w), and an array of T.
		*/
		union
		{
			struct { T x, y, z, w; };
			T coord[4];
		};

		/**
			Empty default constructor, performs no initialization
		*/
		vec4t()
		{
		}

		/**
			Constructor, initializes the vector components
			@param x The initial x-component value of the constructed vector
			@param y The initial y-component value of the constructed vector
			@param z The initial z-component value of the constructed vector
			@param w The initial w-component value of the constructed vector

		*/
		vec4t(T _x, T _y, T _z, T _w)
		{
			this->x = _x;
			this->y = _y;
			this->z = _z;
			this->w = _w;
		}

		vec4t(vec3t<T>& v)
		{
			this->x = v.x;
			this->y = v.y;
			this->z = v.z;
			this->w = 1.0f;
		}

		/**
			Returns a pointer to the internal vector data.
			This allows you to pass the vector directly to a function expecting an array of 4 T
			Example:
			@code
				vec4t<GLfloat> vector;
				glUniform4fv(someLocation, 1, vector);
			@endcode
			@return A pointer to the internal data, of type T
		*/
		operator T*()
		{
			return coord;
		}
		
		/**
			Performs component-wise vector addition of the vector and the given parameter vector, and returns the result.
			@param v Second operand of the vector addition
			Example:
			@code
				vec4t<GLfloat> a;
				vec4t<GLfloat> b;
				vec4t<GLfloat> c = a + b;
			@endcode
			@return The result of the vector addition
		*/
		vec4t<T> operator + (vec4t<T> v) const
		{
			vec4t<T> r;
			r.x = x + v.x;
			r.y = y + v.y;
			r.z = z + v.z;
			r.w = w + v.w;
			return r;
		}

		/**
			Performs component-wise vector subtraction of the vector and the given parameter vector, and returns the result.
			@param v Second operand of the vector subtraction
			Example:
			@code
				vec4t<GLfloat> a;
				vec4t<GLfloat> b;
				vec4t<Glfloat> c = a - b;
			@endcode
			@return The result of the vector subtraction
		*/
		vec4t<T> operator - (vec4t<T> v) const
		{
			vec4t<T> r;
			r.x = x - v.x;
			r.y = y - v.y;
			r.z = z - v.z;
			r.w = w - v.w;
			return r;
		}
	
		/**
			Multiplies all vector components with the given scalar parameter, and returns the result.
			@param v Scalar operand of the vector multiplication
			Example:
			@code
				vec4t<GLfloat> a;
				GLfloat b;
				vec4t<GLfloat> c = a * b;
			@endcode
			@return The result of the vector multiplication
		*/	
		vec4t<T> operator * (T v) const
		{
			vec4t<T> r;
			r.x = x * v;
			r.y = y * v;
			r.z = z * v;
			r.w = w * v;
			return r;
		}

		/**
			Divides all vector components by the given scalar parameter, and returns the result.
			@param v Second operand (denominator) of the division
			Example:
			@code
				vec4t<GLfloat> a;
				GLfloat b;
				vec4t<GLfloat> c = a / b;
			@endcode
			@return The result of the vector division
		*/
		vec4t<T> operator / (T v) const
		{
			vec4t<T> r;
			r.x = x / v;
			r.y = y / v;
			r.z = z / v;
			r.w = w / v;
			return r;
		}

		/**
			Adds the given parameter vector to the vector, component-wise.
			The result of the addition is also returned, allowing for expressions like c = b += a.
			@param v The vector to add to this vector
			Example:
			@code
				vec4t<GLfloat> a;
				vec4t<GLfloat> b;
				b += a;
			@endcode
			@return The result of the vector addition
		*/
		vec4t<T>& operator += (vec4t<T> v)
		{
			x += v.x;
			y += v.y;
			z += v.z;
			w += v.w;
			return *this;
		}

		/**
			Subtracts the given parameter vector from this vector, component-wise.
			The result of the subtraction is also returned, allowing for expressions like c = b -= a.
			@param v The vector to subtract from this vector
			Example:
			@code
				vec4t<GLfloat> a;
				vec4t<GLfloat> b;
				b -= a;
			@endcode
			@return The result of the vector subtraction
		*/
		vec4t<T>& operator -= (vec4t<T> v)
		{
			x -= v.x;
			y -= v.y;
			z -= v.z;
			w -= v.w;
			return *this;
		}

		/**
			Multiplies all vector components with the given scalar parameter.
			The result of the multiplication is also returned, allowing for expressions like c = b *= a.
			@param v The vector to multiply with this vector
			Example:
			@code
				vec4t<GLfloat> a;
				GLfloat b;
				b *= a;
			@endcode
			@return The result of the vector multiplication
		*/
		vec4t<T>& operator *= (T v)
		{
			x *= v;
			y *= v;
			z *= v;
			w *= v;
			return *this;
		}

		/**
			Performs 4-component dot-product between the vector and the given parameter vector. The scalar result is returned.
			@param v The second operand of the dot-product operation
			Example:
			@code
				vec4t<GLfloat> a;
				vec4t<GLfloat> b;
				GLfloat c = a * b;
			@endcode
			@return The scalar result of the dot-product operation
		*/
		T operator * (vec4t<T> v) const
		{
			return x*v.x + y*v.y + z*v.z + w*v.w;
		}

		/**
			Returns the squared length of the vector.
			Example:
			@code
				vec4t<GLfloat> vec;
				float lengthSquared = vec.lengthSquared();
			@endcode
			@return The squared length of the vector
		*/
		T lengthSquared() const
		{
			return (*this) * (*this);
		}

		/**
			Returns the length of the vector.
			Example:
			@code
				vec4t<GLfloat> vec;
				float length = vec.length();
			@endcode
			@return The length of the vector
		*/
		T length() const
		{
			return sqrt(lengthSquared());
		}

		/**
			Returns the vector normalized.
			Example:
			@code
				vec4t<GLfloat> a;
				vec4t<GLfloat> aNormalized = a.normalized();
			@endcode
			@return the normalized vector
		*/
		vec4t normalized() const
		{
			float len = 1.0f / length();
			return (*this * len);	
		}
	};


	// Convenient typedefs
	typedef vec4t<float> vec4;
	typedef vec4t<int> vec4i;
	typedef vec4t<unsigned int> vec4ui;
	typedef vec4t<short> vec4s;
	typedef vec4t<unsigned short> vec4us;
	typedef vec4t<char> vec4b;
	typedef vec4t<unsigned char> vec4ub;
}

#endif //_MDE_VEC4_H_

