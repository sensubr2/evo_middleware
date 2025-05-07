/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_MAT3_H_
#define _MDE_MAT3_H_

#include <math.h>
#include <mde/platform.h>

#include "vec3.h"


namespace MDE
{
	/**
		Class for 3x3 matrix storage manipulation. The only supported datatype is float, as OpenGL ES only supports float matrices.
		@ingroup Vecmath
	*/
	class mat3
	{
	public:

		/**
			Array of floats, containing all the matrix entries (3x3).
		*/
		float m[9];

		/**
		Returns a pointer to the internal matrix data.
			This allows you to pass the mat3 object directly as parameter to a function expecting float*.
			@code
				mat3 matrix; 
				glUniformMatrix3fv(loc, 3, GL_FALSE, matrix);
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
				mat3 matrix;
				matrix[0] = 2.0f;
			@endcode
			@param index the index of the matrix element, range is [0,8].
			@return A reference to the matrix element at the specified index.
		*/
		float& operator [] (int index)
		{
			return m[index];
		}

		/**
			Pre-multiplies the matrix with a 3-component vector.
			The operation M*v is performed, returning a 3 component vector.
			@code
				mat3 matrix;
				vec3 vector;
				vec3 result = matrix * vector;
			@endcode
			@param v the vector to multiply the matrix with
			@return The result of the multiplication
		*/
		vec3 operator * (vec3 v) const
		{
			vec3 r;
			r.x = v.x * m[0] + v.y * m[1] + v.z * m[2];
			r.y = v.x * m[3] + v.y * m[4] + v.z * m[5];
			r.z = v.x * m[6] + v.y * m[7] + v.z * m[8];
			return r;
		}

		/**
			Performs matrix multiplication between the matrix and another 3x3 matrix, this results in a new 3x3 matrix.
			The internal matrix is used as left operand of the multiplication, the parameter matrix is used as right operand.
			@code
				mat3 m1, m2;
				mat3 result = m1*m2;
			@endcode
			@param mat the 3x3 matrix the matrix will be multiplied by
			@return The result of the matrix multiplication
		*/
		mat3 operator * (mat3 mat) const
		{
			mat3 r;
			for (int i = 0; i < 3; ++i)
				for (int j = 0; j < 3; ++j)
					r[i*3+j] = mat[i*3+0]*m[j] + mat[i*3+1]*m[3+j] + mat[i*3+2]*m[6+j];
			return r;
		}

		/**
			Copies data from a float pointer to the internal matrix element array
			@param d location of float data to copy into the matrix. Must contain at least 9 floats.
			@return The result of the assignment, allowing expressions like mat3 m2 = m1 = float[9]
			@see mat3& operator = (mat3& mat)	
		*/
		mat3& operator = (float* d)
		{
			for (int i = 0; i < 9; i++) m[i] = d[i];
			return *this;
		}

		/**
			Copies the matrix data from a given matrix, to the internal matrix element array.
			@param mat The matrix to copy from
			@return The resulting matrix after the copy operation, allowing expressions like mat3 m3 = m2 = m1
			@see mat3& operator = (float* d)
		*/
		mat3& operator = (mat3 mat)
		{
			for (int i = 0; i < 9; i++) m[i] = mat.m[i];
			return *this;
		}

		/**
			Multiplies the matrix with the given matrix, the result will be written to the matrix element array.
			@param mat The matrix to multiply by, will be used as right operand.
			@return The result of the matrix multiplication, allowing expressions like mat3 m3 = m2 *= m1
		*/
		mat3& operator *= (mat3 mat)
		{
			*this = (*this) * mat;
			return *this;
		}

		/**
			Returns an 3x3 identity matrix.
			@code
				mat3 matrix = mat3::identity();
			@endcode
			@return A 3x3 identity matrix
		*/
		static mat3 identity()
		{
			mat3 r;
			r[0] = 1.0f;
			r[1] = 0.0f;
			r[2] = 0.0f;
			r[3] = 0.0f;
			r[4] = 1.0f;
			r[5] = 0.0f;
			r[6] = 0.0f;
			r[7] = 0.0f;
			r[8] = 1.0f;
			return r;
		}

		/**
			Returns a 3x3 rotation matrix, calculated based on the given axis and angle.
			@param angleDeg Amount of degrees to calculate the rotation from.
			@param axis The axis to rotate around
			@code
				mat3 matrix = mat3::rotation(45.0, vec3(1.0f, 0.0f, 0.0f));
			@endcode
			@return A 3x3 rotation matrix
		*/
		static mat3 rotation(float angleDeg, vec3 axis)
		{
			float angle = (float)(angleDeg * MDE_PI) / 180.0f;
			axis = axis.normalized();
			float s = sinf(angle);
			float c = cosf(angle);
			mat3 r;
			r[0] = c + (1-c)*axis.x*axis.x;
			r[3] = (1-c)*axis.x*axis.y - s*axis.z;
			r[6] = (1-c)*axis.x*axis.z + s*axis.y;

			r[1] = (1-c)*axis.y*axis.x + s*axis.z;
			r[4] = c + (1-c)*axis.y*axis.y;
			r[7] = (1-c)*axis.y*axis.z - s*axis.x;

			r[2] = (1-c)*axis.z*axis.x - s*axis.y;
			r[5] = (1-c)*axis.z*axis.y + s*axis.x;
			r[8] = c + (1-c)*axis.z*axis.z;
			return r;
		}

		/**
			Returns a 3x3 scale matrix.
			@param x X axis scale factor
			@param y Y axis scale factor
			@param z Z axis scale factor
			@code
				mat3 matrix = mat3::scale(2.0f, 2.0f, 2.0f);
			@endcode
			@return A 3x3 scale matrix
			@see static mat3 scale(vec3& scale)
		*/
		static mat3 scale(float x, float y, float z)
		{
			mat3 result = identity();
			result[0] = x;
			result[4] = y;
			result[8] = z;
			return result;
		}

		/**
			Returns a 3x3 scale matrix.
			@param scale 3 component vector, containing scale factors for x,y and z axis
			@code
				mat3 matrix = mat3::scale(vec3(2.0f, 2.0f, 2.0f));
			@endcode
			@return A 3x3 scale matrix
			@see static mat3 scale(vec3& scale)
		*/
		static mat3 scale(vec3 scale)
		{
			return mat3::scale(scale.x, scale.y, scale.z);
		}

		/**
			Attempts to calculate the inverse of the matrix.
			@code
				mat3 matrix = mat3::scale(2.0f, 2.0f, 2.0f);
				mat3 invertedMatrix;
				bool isInvertable = matrix.invert(invertedMatrix);
			@endcode
			@param out If the matrix is invertable, the inverted matrix is written here. If the matrix isn't invertable, it will not be modified.
			@return true if the matrix is invertable, false if not
		*/
		bool invert(mat3& out) const
		{
			float determinant = m[0]*(m[4]*m[8] - m[5]*m[7])  -  m[1]*(m[3]*m[8] - m[5]*m[6])  +  m[2]*(m[3]*m[7] - m[4]*m[6]);	
			if (fabs(determinant) < 0.0000001f) return false; //singular matrix, not invertable

			// the matrix is invertable, proceed with cofactor expansion
			mat3 cofactorMatrix;
			cofactorMatrix[0] = (m[4]*m[8] - m[5]*m[7]);
			cofactorMatrix[1] = -(m[3]*m[8] - m[5]*m[6]);
			cofactorMatrix[2] = (m[3]*m[7] - m[4]*m[6]);
			cofactorMatrix[3] = -(m[1]*m[8] - m[2]*m[7]);
			cofactorMatrix[4] = (m[0]*m[8] - m[2]*m[6]);
			cofactorMatrix[5] = -(m[0]*m[7] - m[1]*m[6]);
			cofactorMatrix[6] = (m[1]*m[5] - m[2]*m[4]);
			cofactorMatrix[7] = -(m[0]*m[5] - m[2]*m[3]);
			cofactorMatrix[8] = (m[0]*m[4] - m[1]*m[3]);
			
			//transpose the cofactor matrix
			mat3 transposedCofactorMatrix = cofactorMatrix.transposed();

			//multiply with reciprocial determinant to obtain inverted matrix
			float rdet = 1.0f / determinant;
			for (int i = 0; i < 9; i++) out[i] = rdet * transposedCofactorMatrix[i];

			return true;
		}

		/**
			Returns the transpose of the matrix.
			@return the transpose of the matrix
		*/
		mat3 transposed()
		{
			mat3 result;
			for (int x = 0; x < 3; x++)
			{
				for (int y = 0; y < 3; y++)
				{
					result.m[x + y*3] = this->m[y + x*3]; 
				}
			}

			return result;
		}
	};
}

#endif //_MDE_MAT3_H_

