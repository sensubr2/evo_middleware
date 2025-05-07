/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_MAT2_H_
#define _MDE_MAT2_H_

#include <math.h>
#include <mde/platform.h>

#include "vec2.h"


namespace MDE
{
	/**
		Class for 2x2 matrix storage and manipulation. The only supported datatype is float, as OpenGL ES only supports float matrices.
		@ingroup Vecmath
	*/
	class mat2
	{
	public:

		/**
			Array of floats, containing all the matrix entries (2x2).
		*/
		float m[4];

		/**
			Returns a pointer to the internal matrix data.
			This allows you to pass the mat2 object directly as parameter to a function expecting float*.
			@code
				mat2 matrix; 
				glUniformMatrix2fv(loc, 2, GL_FALSE, matrix);
			@endcode
			@return Pointer to internal matrix element data
		*/
		operator float* ()
		{
			return m;
		}

		/**
			Returns a reference to the matrix element indicated by index.
			This allows you to access individual elements of the matrix.
			@code
				mat2 matrix;
				matrix[0] = 2.0f;
			@endcode
			@param index the index of the matrix element, range is [0,3].
			@return A reference to the matrix element at the specified index.
		*/
		float& operator [] (int index)
		{
			return m[index];
		}

		/**
			Pre-multiplies the matrix with a 2-component vector.
			The operation M*v is performed, returning a 2 component vector.
			@code
				mat2 matrix;
				vec2 vector;
				vec2 result = matrix * vector;
			@endcode
			@param v the vector to multiply the matrix with
			@return The result of the multiplication
		*/
		vec2 operator * (vec2 v) const
		{
			vec2 r;
			r.x = v.x*m[0] + v.y*m[2];
			r.y = v.x*m[1] + v.y*m[3];
			return r;
		}

		/**
			Performs matrix multiplication of the matrix and another 2x2 matrix, this results in a new 2x2 matrix.
			The internal matrix is used as left operand of the multiplication, the parameter matrix is used as right operand.
			@code
				mat2 m1, m2;
				mat2 result = m1*m2;
			@endcode
			@param mat the 2x2 matrix the matrix will be multiplied by
			@return The result of the matrix multiplication
		*/
		mat2 operator * (mat2 mat) const
		{
			mat2 r;
		    for(int i = 0; i < 2; ++i)
				for(int j = 0; j < 2; ++j)
					r.m[i*2+j] = mat.m[i*2+0] * m[0+j] + mat.m[i*2+1] * m[2+j];
			return r;
		}

		/**
			Copies data from a float pointer to the internal matrix element array
			@param d location of float data to copy into the matrix. Must contain at least 4 floats.
			@return The result of the assignment, allowing expressions like mat2 m2 = m1 = float[4]
			@see mat2& operator = (mat2& mat)	
		*/
		mat2& operator = (float* d)
		{
			for (int i = 0; i < 4; i++) m[i] = d[i];
			return *this;
		}

		/**
			Copies the matrix data from a given matrix, to the internal matrix element array.
			@param mat The matrix to copy from
			@return The resulting matrix after the copy operation, allowing expressions like mat2 m3 = m2 = m1
			@see mat2& operator = (float* d)
		*/
		mat2& operator = (mat2 mat)
		{
			for (int i = 0; i < 4; i++) m[i] = mat.m[i];
			return *this;
		}

		/**
			Multiplies the matrix with the given matrix, the result will be written to the matrix element array.
			@param mat The matrix to multiply by, will be used as right operand.
			@return The result of the matrix multiplication, allowing expressions like mat2 m3 = m2 *= m1
		*/
		mat2& operator *= (mat2 mat)
		{
			*this = (*this) * mat;
			return *this;
		}

		/**
			Returns an 2x2 identity matrix.
			@code
				mat2 matrix = mat2::identity();
			@endcode
			@return A 2x2 identity matrix
		*/
		static mat2 identity()
		{
			mat2 r;
			r.m[0] = 1.0f;
			r.m[1] = 0.0f;
			r.m[2] = 0.0f;
			r.m[3] = 1.0f;
			return r;
		}

		/**
			Returns a 2x2 rotation matrix, calculated based on the given angle.
			@param angleDeg Amount of degrees to calculate the rotation from.
			@code
				mat2 matrix = mat2::rotation(45.0);
			@endcode
			@return A 2x2 rotation matrix
		*/
		static mat2 rotation(float angleDeg)
		{
			float angle = (float)(angleDeg * MDE_PI) / 180.0f;
			float s = sinf(angle);
			float c = cosf(angle);
			mat2 r;			
			r.m[0] = c;
			r.m[1] = s;
			r.m[2] = -s;
			r.m[3] = c;
			return r;
		}

		/**
			Attempts to calculate the inverse of the matrix.
			@code
				mat2 matrix = mat2::rotation(45.0f); 
				mat2 invertedMatrix;
				bool isInvertable = matrix.invert(invertedMatrix);
			@endcode
			@param out The inverted matrix is written here if the matrix is invertable, if not the parameter matrix is left untouched.
			@return True if the matrix is invertable, false if not
		*/
		bool invert(mat2& out) const
		{
			float determinant = m[0]*m[3]-m[1]*m[2];
			if (fabs(determinant) < 0.0001) return false; //singular matrix, non-invertable
			
			//matrix is invertable, find inverted matrix part
			mat2 inverted;
			inverted[0] =  m[3];
			inverted[1] = -m[1];
			inverted[2] = -m[2];
			inverted[3] =  m[0];

			//multiply all elements with reciprocial determinant, copy result
			float rdet = 1.0f / determinant;
			for (int i = 0; i < 4; i++)
			{
				inverted[i] *= rdet;
				out[i] = inverted[i];
			}

			return true;
		}

		/**
			Returns the transpose of the matrix
			@code
				mat2 matrix = mat2::identity();
				mat2 transposedMatrix = matrix.transposed();
			@endcode
			@return The transpose of the matrix
		*/
		mat2 transposed() const
		{
			mat2 ret;
			ret[0] = m[0];
			ret[1] = m[2];
			ret[2] = m[1];
			ret[3] = m[3];
			return ret;
		}
	};
}

#endif //_MDE_MAT2_H_

