/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_VEC3_H_
#define _MDE_VEC3_H_
#include <math.h>

namespace MDE
{
	/**
		Template class for 3-component vector storage and manipulation.
		@ingroup Vecmath
	*/
	template <typename T> class vec3t
	{
	public:

		/**
			Vector components, represented as a union between
			three values (x, y and z), and an array of T.
		*/
		union
		{
			struct { T x, y, z; };
			T coord[3];
		};

		/**
			Empty default constructor, performs no initialization
		*/
		vec3t()
		{
		}

		/**
			Constructor, initializes the vector components
			@param x The initial x-component value of the constructed vector
			@param y The initial y-component value of the constructed vector
			@param z The initial z-component value of the constructed vector
		*/
		vec3t(T _x, T _y, T _z)
		{
			this->x = _x;
			this->y = _y;
			this->z = _z;
		}

		/**
			Returns a pointer to the internal vector data.
			This allows you to pass the vector directly to a function expecting an array of 3 T
			Example:
			@code
				vec3t<GLfloat> vector;
				glUniform3fv(someLocation, 1, vector);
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
				vec3t<GLfloat> a;
				vec3t<GLfloat> b;
				vec3t<GLfloat> c = a + b;
			@endcode
			@return The result of the vector addition
		*/
		vec3t<T> operator + (vec3t<T> v) const 
		{
			vec3t<T> r;
			r.x = x + v.x;
			r.y = y + v.y;
			r.z = z + v.z;
			return r;
		}

		/**
			Performs component-wise vector subtraction of the vector and the given parameter vector, and returns the result.
			@param v Second operand of the vector subtraction
			Example:
			@code
				vec3t<GLfloat> a;
				vec3t<GLfloat> b;
				vec3t<Glfloat> c = a - b;
			@endcode
			@return The result of the vector subtraction
		*/
		vec3t<T> operator - (vec3t<T> v) const 
		{
			vec3t<T> r;
			r.x = x - v.x;
			r.y = y - v.y;
			r.z = z - v.z;
			return r;
		}

		/**
			Multiplies all vector components with the given scalar parameter, and returns the result.
			@param v Scalar operand of the vector multiplication
			Example:
			@code
				vec3t<GLfloat> a;
				GLfloat b;
				vec3t<GLfloat> c = a * b;
			@endcode
			@return The result of the vector multiplication
		*/	
		vec3t<T> operator * (T v) const
		{
			vec3t<T> r;
			r.x = x * v;
			r.y = y * v;
			r.z = z * v;
			return r;
		}

		/**
			Divides all vector components by the given scalar parameter, and returns the result.
			@param v Second operand (denominator) of the division
			Example:
			@code
				vec3t<GLfloat> a;
				GLfloat b;
				vec3t<GLfloat> c = a / b;
			@endcode
			@return The result of the vector division
		*/
		vec3t<T> operator / (T v) const
		{
			vec3t<T> r;
			r.x = x / v;
			r.y = y / v;
			r.z = z / v;
			return r;
		}

		/**
			Adds the given parameter vector to the vector, component-wise.
			The result of the addition is also returned, allowing for expressions like c = b += a.
			@param v The vector to add to this vector
			Example:
			@code
				vec3t<GLfloat> a;
				vec3t<GLfloat> b;
				b += a;
			@endcode
			@return The result of the vector addition
		*/
		vec3t<T>& operator += (vec3t<T> v)
		{
			x += v.x;
			y += v.y;
			z += v.z;
			return *this;
		}

		/**
			Subtracts the given parameter vector from this vector, component-wise.
			The result of the subtraction is also returned, allowing for expressions like c = b -= a.
			@param v The vector to subtract from this vector
			Example:
			@code
				vec3t<GLfloat> a;
				vec3t<GLfloat> b;
				b -= a;
			@endcode
			@return The result of the vector subtraction
		*/
		vec3t<T>& operator -= (vec3t<T> v)
		{
			x -= v.x;
			y -= v.y;
			z -= v.z;
			return *this;
		}

		/**
			Multiplies all vector components with the given scalar parameter.
			The result of the multiplication is also returned, allowing for expressions like c = b *= a.
			@param v The vector to multiply with this vector
			Example:
			@code
				vec3t<GLfloat> a;
				GLfloat b;
				b *= a;
			@endcode
			@return The result of the vector multiplication
		*/
		vec3t<T>& operator *= (T v)
		{
			x *= v;
			y *= v;
			z *= v;
			return *this;
		}

		/**
			Performs 3-component dot-product between the vector and the given parameter vector. The scalar result is returned.
			@param v The second operand of the dot-product operation
			Example:
			@code
				vec3t<GLfloat> a;
				vec3t<GLfloat> b;
				GLfloat c = a * b;
			@endcode
			@return The scalar result of the dot-product operation
		*/
		T operator * (vec3t<T> v) const
		{
			return x*v.x + y*v.y + z*v.z;
		}

		/**
			Returns the squared length of the vector.
			Example:
			@code
				vec3t<GLfloat> vec;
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
				vec3t<GLfloat> vec;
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
				vec3t<GLfloat> a;
				vec3t<GLfloat> aNormalized = a.normalized();
			@endcode
			@return the normalized vector
		*/
		vec3t normalized() const
		{
			float len = 1.0f / length();
			return *this * len;
		}

		/**
			Calculates the cross product between the vector and the given parameter vector (*this x v). 
			@param v Second operand of the cross product operation
			Example:
			@code
				vec3t<GLfloat> a;
				vec3t<GLfloat> b;
				vec3<GLfloat> c = a.crossProduct(b);
			@endcode
			@return The vector result of the cross product operation
		*/
		vec3t<T> crossProduct(vec3t<T> v)
		{
			vec3t<T> r;
			r.x = y*v.z - z*v.y;
			r.y = z*v.x - x*v.z;
			r.z = x*v.y - y*v.x;
			return r;
		}
	};

	// Convenient defines
	typedef vec3t<float> vec3;
	typedef vec3t<int> vec3i;
	typedef vec3t<unsigned int> vec3ui;
	typedef vec3t<short> vec3s;
	typedef vec3t<unsigned short> vec3us;
	typedef vec3t<char> vec3b;
	typedef vec3t<unsigned char> vec3ub;
}

#endif //_MDE_VEC3_H_

