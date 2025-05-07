/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_MAT4_H_
#define _MDE_MAT4_H_
#include <math.h>
#include <mde/platform.h>

#include "vec3.h"
#include "vec4.h"
#include "mat3.h"

namespace MDE
{
  /**
    Class for 4x4 matrix storage and manipulation. The only supported datatype is float, as OpenGL ES only supports float matrices.
    @ingroup Vecmath
    */
  class mat4
  {
    public:

      /**
        Array of floats, containing all the matrix entries (4x4).
        */
      float m[16];

      /**
        Returns a pointer to the internal matrix data.
        This allows you to pass the mat4 object directly as parameter to a function expecting float*.
        @code
        mat4 matrix; 
        glUniformMatrix4fv(loc, 4, GL_FALSE, matrix);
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
        mat4 matrix;
        matrix[0] = 2.0f;
        @endcode
        @param index the index of the matrix element, range is [0,15].
        @return A reference to the matrix element at the specified index.
        */
      float& operator [] (int index)
      {
        return m[index];
      }

      /**
        Pre-multiplies the matrix with a 4-component vector.
        The operation M*v is performed, returning a 4 component vector.
        @code
        mat4 matrix;
        vec4 vector;
        vec4 result = matrix * vector;
        @endcode
        @param v the vector to multiply the matrix with
        @return The result of the multiplication
        */
      vec4 operator * (vec4 v) const
      {
        vec4 r;
        r.x = v.x*m[0] + v.y*m[4] + v.z*m[8] + v.w*m[12];
        r.y = v.x*m[1] + v.y*m[5] + v.z*m[9] + v.w*m[13];
        r.z = v.x*m[2] + v.y*m[6] + v.z*m[10] + v.w*m[14];
        r.w = v.x*m[3] + v.y*m[7] + v.z*m[11] + v.w*m[15];
        return r;
      }

      /**
        Performs matrix multiplication between the matrix and another 4x4 matrix, this results in a new 4x4 matrix.
        The internal matrix is used as left operand of the multiplication, the parameter matrix is used as right operand.
        @code
        mat4 m1, m2;
        mat4 result = m1*m2;
        @endcode
        @param mat the 4x4 matrix the matrix will be multiplied by
        @return The result of the matrix multiplication
        */
      mat4 operator * (mat4 mat) const
      {
        mat4 r;
        for (int i = 0; i < 4; ++i)
          for (int j = 0; j < 4; ++j)
            r[i*4+j] = mat[i*4+0]*m[j] + mat[i*4+1]*m[4+j] + mat[i*4+2]*m[8+j] + mat[i*4+3]*m[12+j];
        return r;
      }

      /**
        Copies data from a float pointer to the internal matrix element array
        @param d location of float data to copy into the matrix. Must contain at least 16 floats.
        @return The result of the assignment, allowing expressions like mat4 m2 = m1 = float[16]
        @see mat4& operator = (mat4& mat)
        */
      mat4& operator = (float* d)
      {
        for (int i = 0; i < 16; i++) m[i] = d[i];
        return *this;
      }

      /**
        Copies the matrix data from a given matrix, to the internal matrix element array.
        @param mat The matrix to copy from
        @return The resulting matrix after the copy operation, allowing expressions like mat4 m3 = m2 = m1
        @see mat4& operator = (float* d)
        */
      mat4& operator = (mat4 mat)
      {
        for (int i = 0; i < 16; i++) m[i] = mat.m[i];
        return *this;
      }

      /**
        Multiplies the matrix with the given matrix, the result will be written to the matrix element array.
        @param mat The matrix to multiply by, will be used as right operand.
        @return The result of the matrix multiplication, allowing expressions like mat4 m3 = m2 *= m1
        */
      mat4& operator *= (mat4 mat)
      {
        *this = (*this) * mat;
        return *this;
      }

      /**
        Returns an 4x4 identity matrix.
        @code
        mat4 matrix = mat4::identity();
        @endcode
        @return A 4x4 identity matrix
        */
      static mat4 identity()
      {
        mat4 r;
        r.m[0] = 1.0f;
        r.m[1] = 0.0f;
        r.m[2] = 0.0f;
        r.m[3] = 0.0f;
        r.m[4] = 0.0f;
        r.m[5] = 1.0f;
        r.m[6] = 0.0f;
        r.m[7] = 0.0f;
        r.m[8] = 0.0f;
        r.m[9] = 0.0f;
        r.m[10] = 1.0f;
        r.m[11] = 0.0f;
        r.m[12] = 0.0f;
        r.m[13] = 0.0f;
        r.m[14] = 0.0f;
        r.m[15] = 1.0f;
        return r;
      }

      /**
        Creates a 4x4 rotation matrix, calculated based on the given axis and angle.
        @param angleDeg Amount of degrees to calculate the rotation from.
        @param axis The axis to rotate around
        @code
        mat3 matrix = mat3::rotation(45.0, vec3(1.0f, 0.0f, 0.0f));
        @endcode
        @return A 4x4 rotation matrix
        */
      static mat4 rotation(float angleDeg, vec3 axis)
      {	
        float angle = (float)(angleDeg * MDE_PI)  / 180.0f;
        axis = axis.normalized();
        float s = sinf(angle);
        float c = cosf(angle);
        mat4 r = mat4::identity();
        r[0] = c + (1-c)*axis.x*axis.x;
        r[4] = (1-c)*axis.x*axis.y - s*axis.z;
        r[8] = (1-c)*axis.x*axis.z + s*axis.y;

        r[1] = (1-c)*axis.y*axis.x + s*axis.z;
        r[5] = c + (1-c)*axis.y*axis.y;
        r[9] = (1-c)*axis.y*axis.z - s*axis.x;

        r[2] = (1-c)*axis.z*axis.x - s*axis.y;
        r[6] = (1-c)*axis.z*axis.y + s*axis.x;
        r[10] = c + (1-c)*axis.z*axis.z;
        return r;
      }

      /**
        Creates a 4x4 translation matrix.
        @param x The X translation
        @param y The Y translation 
        @param z The Z translation
        @code
        mat4 matrix = mat4::translation(2.0f, 3.0f, 4.0f);
        @endcode
        @return A 4x4 translation matrix
        */
      static mat4 translation(float x, float y, float z)
      {
        mat4 r = mat4::identity();
        r[12] = x;
        r[13] = y;
        r[14] = z;
        return r;
      }

      /**
        Returns the transpose of the matrix
        @return The transpose of the matrix
        */
      mat4 transposed() const
      {
        mat4 ret;
        for (int y = 0; y < 4; ++y)
        {
          for (int x = 0; x < 4; ++x)
          {
            ret[x + y*4] = m[y + x*4];
          }
        }

        return ret;
      }

      /**
        Returns the upper left 3x3 matrix elements of the matrix.
        @code
        mat4 m1;
        mat3 m2 = m1.toMat3(); 
        @endcode
        @return the 9 upper left elements of the matrix
        */
      mat3 toMat3() const
      {
        mat3 r;
        r[0] = m[0];
        r[1] = m[1];
        r[2] = m[2];
        r[3] = m[4];
        r[4] = m[5];
        r[5] = m[6];
        r[6] = m[8];
        r[7] = m[9];
        r[8] = m[10];
        return r;
      }

      /**
        Creates a 4x4 scale matrix.
        @param v 3 component vector, containing scale factors for x,y and z axis
        @code
        mat4 matrix = mat4::scale(vec3(2.0f, 2.0f, 2.0f));
        @endcode
        @return A 4x4 scale matrix
        @see static mat4 scale(vec3& scale)
        */
      static mat4 scale(vec3 v)
      {
        mat4 m = mat4::identity();
        m[0] = v.x;
        m[5] = v.y;
        m[10] = v.z;
        return m;
      }

      /**
        Creates a 4x4 scale matrix.
        @param x X axis scale factor
        @param y Y axis scale factor
        @param z Z axis scale factor
        @code
        mat4 matrix = mat4::scale(2.0f, 2.0f, 2.0f);
        @endcode
        @return A 4x4 scale matrix
        @see static mat4 scale(vec3& scale)
        */
      static mat4 scale(float x, float y, float z)
      {
        vec3 s(x, y, z);
        return scale(s);
      }

      /**
        Creates a 4x4 lookAt transform matrix, constructed from the given camera position, camera target and up vector.
        @param camera position of observer
        @param target position of observation target
        @param up up vector
        @code
        mat4 lookAtMatrix = mat4::lookAt(vec3(100.0f, 100.0f, 100.0f), vec3(0.0f, 0.0f, 0.0f), vec3(0.0f, 1.0f, 0.0f));
        @endcode
        @return a 4x4 lookAt transformation matrix
        */
      static mat4 lookAt(vec3 camera, vec3 target, vec3 up)
      {
        vec3 forward = (target - camera).normalized();

        vec3 side = forward.crossProduct(up);
        up = side.crossProduct(forward);
        up = up.normalized();
        side = side.normalized();

        mat4 m = mat4::identity();

        m[0] = side.x;
        m[4] = side.y;
        m[8] = side.z;

        m[1] = up.x;
        m[5] = up.y;
        m[9] = up.z;

        m[2] = -forward.x;
        m[6] = -forward.y;
        m[10] = -forward.z;

        mat4 t = mat4::translation(-camera.x, -camera.y, -camera.z);

        return m * t;
      }

      /**
        Creates a 4x4 perspective transform matrix.
        @param fovDeg The desired field of view, given in degrees
        @param aspect The width/height aspect ratio of the viewport
        @param nearz The desired near plane depth
        @param farz The desired far plane depth
        @code
        mat4 perspectiveMatrix = mat4::perspective(45.0f, 4.0f/3.0f, 1.0f, 1000.0f);
        @endcode
        @return A 4x4 perspective transformation matrix
        */
      static mat4 perspective(float fovDeg, float aspect, float nearz, float farz)
      {
        float sine, cotangent;
        float radians = (float)fovDeg / 2.0f * MDE_PI / 180.0f;

        float zdelta = farz - nearz;
        sine = sinf(radians);

        cotangent = cosf(radians) / sine;

        mat4 m = mat4::identity();
        m[0] = cotangent / aspect;
        m[5] = cotangent;
        m[10] = -(farz + nearz) / zdelta;
        m[11] = -1;
        m[14] = -2 * nearz * farz / zdelta;
        m[15] = 0;

        return m;
      }

	  /* Bonnie: Added this functionality, to create a projection matrix from screen cordinates */

      static mat4 frustrum(	float left,
                            float right,
                            float bottom,
                            float top,
                            float zNear,
                            float zFar)

      {
        mat4 mOut;
        mOut[ 0]= (2.0f * zNear)/(right - left);      
        mOut[ 1]=0.0f;      
        mOut[ 2]=0.0f;      
        mOut[ 3]=0.0f;      

        mOut[ 4]=0.0f;
        mOut[ 5]= (2.0f * zNear)/(top - bottom);
        mOut[ 6]=0.0f;
        mOut[ 7]=0.0f;

        mOut[ 8]= (right + left)/(right - left);
        mOut[ 9]= (top + bottom)/(top - bottom);
        mOut[10]= -(zFar + zNear)/(zFar - zNear);
        mOut[11]= -1.0f;

        mOut[12]=0.0f;
        mOut[13]=0.0f;
        mOut[14]= -(2.0f * zFar * zNear)/(zFar - zNear);
        mOut[15]=0.0f;

        return mOut;
      }

    /* Bonnie: Added this functionality, to create a reflection matrix from a world matrix */

   	  static mat4 reflect(mat4 WorldMatrix)
	  {
         mat4 mOut = WorldMatrix;
      	 vec3 objPos = vec3(WorldMatrix.m[12], WorldMatrix.m[13], WorldMatrix.m[14]);
		 mOut = mat4::translation(-objPos.x, -objPos.y, -objPos.z) * mOut;			
		 mOut = mat4::scale(1.0f, -1.0f, 1.0f) * mOut;
		 mOut = mat4::translation(objPos.x, -objPos.y, objPos.z ) * mOut;
	     return mOut;
      }

      /**
        Attempts to calculate the inverse of the matrix
        @param out The inverted matrix will be written here. If the matrix isn't invertable, it will not be modified by this function
        @code
        mat4 matrix = mat4::scale(2.0f, 2.0f, 2.0f);
        mat4 invertedMatrix;
        bool isInvertable = matrix.invert(invertedMatrix);
        @endcode
        @return true if the matrix is invertable, false if not
        */
      bool invert(mat4& out) const
      {
        mat4 inverse = mat4::identity();

        float t;
        float temp[4][4];

        for (int i=0; i<4; i++)
        {
          for (int j=0; j<4; j++) 
          {
            temp[i][j] = m[i*4+j];
          }
        }

        int j;
        for (int i = 0; i < 4; i++) 
        {
          if (temp[i][i] == 0.0f)
          {
            for (j = i + 1; j < 4; j++) 
              if (temp[j][i] != 0.0f) break;

            if (j != 4) 
            {
              for (int k = 0; k < 4; k++) 
              {
                t = temp[i][k];
                temp[i][k] = temp[j][k];
                temp[j][k] = t;

                t = inverse[i*4+k];
                inverse[i*4+k] = inverse[j*4+k];
                inverse[j*4+k] = t;
              }
            }
            else
            {
              return false;
            }
          }

          t = 1.0f / temp[i][i];

          for (int k = 0; k < 4; k++) 
          {
            temp[i][k] *= t;
            inverse[i*4+k] *= t;
          }
          for ( j = 0; j < 4; j++) 
          {
            if (j != i) 
            {
              t = temp[j][i];
              for (int k = 0; k < 4; k++) 
              {
                temp[j][k] -= temp[i][k]*t;
                inverse[j*4+k] -= inverse[i*4+k]*t;
              }
            }
          }
        }
        for (int i = 0; i < 16; i++) out.m[i] = inverse[i];
        return true;
      }
  };
}

#endif //_MDE_MAT4_H_
