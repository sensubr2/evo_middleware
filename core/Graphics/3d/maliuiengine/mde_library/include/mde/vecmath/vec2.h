/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_VEC2_H_
#define _MDE_VEC2_H_
#include <math.h>

namespace MDE
{
	/**
		Template class for 2-component vector storage and manipulation.
		@ingroup Vecmath
	*/
	template <typename T> class vec2t
	{
	public:
		/**
			Vector components, represented as a union between
			two values (x and y), and an array of T.
		*/
		union
		{
			struct { T x, y; };
			T coord[2];
		};

		/**
			Empty default constructor, performs no initialization
		*/
		vec2t()
		{
		}

		/**
			Constructor, initializes the vector components
			@param x The initial x-component value of the constructed vector
			@param y The initial y-component value of the constructed vector
			
		*/
		vec2t(T _x, T _y)
		{
			this->x = _x;
			this->y = _y;
		}

		/**
			Returns a pointer to the internal vector data.
			This allows you to pass the vector directly to a function expecting an array of 2 T
			Example:
			@code
				vec2t<GLfloat> vector;
				glUniform2fv(someLocation, 1, vector);
			@endcode
			@return A pointer to the internal data, of type T
		*/
		operator float*()
		{
			return coord;
		}

		/**
			Performs component-wise vector addition of the vector and the given parameter vector, and returns the result.
			@param v Second operand of the vector addition
			Example:
			@code
				vec2t<GLfloat> a;
				vec2t<GLfloat> b;
				vec2t<GLfloat> c = a + b;
			@endcode
			@return The result of the vector addition
		*/
		vec2t<T> operator + (vec2t<T> v) const
		{
			vec2t<T> r;
			r.x = x + v.x;
			r.y = y + v.y;
			return r;
		}

		/**
			Performs component-wise vector subtraction of the vector and the given parameter vector, and returns the result.
			@param v Second operand of the vector subtraction
			Example:
			@code
				vec2t<GLfloat> a;
				vec2t<GLfloat> b;
				vec2t<Glfloat> c = a - b;
			@endcode
			@return The result of the vector subtraction
		*/
		vec2t<T> operator - (vec2t<T> v) const
		{
			vec2t<T> r;
			r.x = x - v.x;
			r.y = y - v.y;
			return r;
		}

		/**
			Multiplies all vector components with the given scalar parameter, and returns the result.
			@param v Scalar operand of the vector multiplication
			Example:
			@code
				vec2t<GLfloat> a;
				GLfloat b;
				vec2t<GLfloat> c = a * b;
			@endcode
			@return The result of the vector multiplication
		*/
		vec2t<T> operator * (T v) const
		{
			vec2t<T> r;
			r.x = x * v;
			r.y = y * v;
			return r;
		}

			/**
			Divides all vector components by the given scalar parameter, and returns the result.
			@param v Second operand (denominator) of the division
			Example:
			@code
				vec2t<GLfloat> a;
				GLfloat b;
				vec2t<GLfloat> c = a / b;
			@endcode
			@return The result of the vector division
		*/
		vec2t<T> operator / (T v) const
		{
			vec2t<T> r;
			r.x = x / v;
			r.y = y / v;
			return r;
		}

		/**
			Adds the given parameter vector to the vector, component-wise.
			The result of the addition is also returned, allowing for expressions like c = b += a.
			@param v The vector to add to this vector
			Example:
			@code
				vec2t<GLfloat> a;
				vec2t<GLfloat> b;
				b += a;
			@endcode
			@return The result of the vector addition
		*/
		vec2t<T>& operator += (vec2t<T> v)
		{
			x += v.x;
			y += v.y;
			return *this;
		}

		/**
			Subtracts the given parameter vector from this vector, component-wise.
			The result of the subtraction is also returned, allowing for expressions like c = b -= a.
			@param v The vector to subtract from this vector
			Example:
			@code
				vec2t<GLfloat> a;
				vec2t<GLfloat> b;
				b -= a;
			@endcode
			@return The result of the vector subtraction
		*/
		vec2t<T>& operator -= (vec2t<T> v)
		{
			x -= v.x;
			y -= v.y;
			return *this;
		}

			/**
			Multiplies all vector components with the given scalar parameter.
			The result of the multiplication is also returned, allowing for expressions like c = b *= a.
			@param v The vector to multiply with this vector
			Example:
			@code
				vec2t<GLfloat> a;
				GLfloat b;
				b *= a;
			@endcode
			@return The result of the vector multiplication
		*/
		vec2t<T>& operator *= (T v)
		{
			x *= v;
			y *= v;
			return *this;
		}

		/**
			Performs 2-component dot-product between the vector and the given parameter vector. The scalar result is returned.
			@param v The second operand of the dot-product operation
			Example:
			@code
				vec2t<GLfloat> a;
				vec2t<GLfloat> b;
				GLfloat c = a * b;
			@endcode
			@return The scalar result of the dot-product operation
		*/
		T operator * (vec2t<T> v) const
		{
			return x*v.x + y*v.y;
		}

		/**
			Returns the squared length of the vector.
			Example:
			@code
				vec2t<GLfloat> vec;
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
				vec2t<GLfloat> vec;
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
				vec2t<GLfloat> a;
				vec2t<GLfloat> aNormalized = a.normalized();
			@endcode
			@return the normalized vector
		*/
		vec2t normalized() const
		{
			float len = 1.0f / length();
			return *this * len;
		}
	};

	// Convenient defines
	typedef vec2t<float> vec2;
	typedef vec2t<int> vec2i;
	typedef vec2t<unsigned int> vec2ui;
	typedef vec2t<short> vec2s;
	typedef vec2t<unsigned short> vec2us;
	typedef vec2t<char> vec2b;
	typedef vec2t<unsigned char> vec2ub;
}

#endif //_MDE_VEC2_H_

