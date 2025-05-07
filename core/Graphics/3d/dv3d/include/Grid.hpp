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
*  Task/Module Name    :  Dv3 3d Framework
*  Description	       :  Class for creating a mesh or grid.
*  File Name           :  Effects.hpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#ifndef _GRID_HPP
#define _GRID_HPP

#include "GLES2/gl2.h"
#include "Rect.hpp"
#include "vecdatatypes.hpp"
#include "Geometry.hpp"


#if 1
#define CHECK_GL_ERROR() { GLenum e = glGetError(); if (e != GL_NO_ERROR){ DBG((CVR_ERR, MOD_DV3D, "file[%s]:LINE[%d]: GL error = 0x%x \n",__FILE__, __LINE__, e));}}
#else
#define CHECK_GL_ERROR()
#endif /* REVIEW */


class Grid : public TexturedGeometry 
{
	public:
		Grid(vec3 position, int gridResX, int gridResY, int numRows, int numCols, GLuint texId, vec2 texScale)
			: TexturedGeometry(position, texId, texScale), 
			  mResX(gridResX),
			  mResY(gridResY),
			  mNumRows(numRows),
			  mNumCols(numCols)
		{
			mCellSizeX = (float) mResX / mNumRows;
			mCellSizeY = (float) mResY / mNumCols;	

			// Each cell is made up of two triangles
			mNumGridTriangles = (mNumRows + 1) * (mNumCols + 1) * 2;

			// Each triangle has 3 vertices
			mNumGridVertices = mNumGridTriangles * 3;
		}
		virtual ~Grid()
		{
			Destroy();
		}
		virtual void Build()
		{
			vec2 lowerLeft(.0f,.0f), lowerRight(.0f,.0f), upperLeft(.0f, .0f), upperRight(.0f,.0f);
			
			int rowIndex = 0;
			mVertexAttribArray = new float[(mNumGridVertices * mVertexAttribPackSize)];

			if(!mVertexAttribArray)
			{
				DBG((CVR_ERR, MOD_DV3D, "Grid::Build()  : Error - Could not allocate memory for mVertexAttribArray \n"));
			}



			for(int i =0; i < mNumRows; i++)
			{
				for(int j =0; j < mNumCols; j++)
				{
					 upperLeft.x = j * mCellSizeX;
					 upperLeft.y = i * mCellSizeY;

					 upperRight.x = (j+1) * mCellSizeX;
					 upperRight.y = i * mCellSizeY;

					 lowerLeft.x = j * mCellSizeX;
					 lowerLeft.y = (i+1) * mCellSizeY;

					 lowerRight.x = (j+1) * mCellSizeX;
					 lowerRight.y = (i+1) * mCellSizeY;

					 mVertexAttribArray[rowIndex + 0] = mPos.x + upperRight.x;
					 mVertexAttribArray[rowIndex + 1] = mPos.y + upperRight.y;
 					 mVertexAttribArray[rowIndex + 2] = mPos.z + 0.0f;
					 mVertexAttribArray[rowIndex + 3] = (upperRight.x / mResX) * mTexScale.x;
 					 mVertexAttribArray[rowIndex + 4] = (upperRight.y / mResY) * mTexScale.y;

					 mVertexAttribArray[rowIndex + 5] = mPos.x + upperLeft.x;
					 mVertexAttribArray[rowIndex + 6] = mPos.y + upperLeft.y;
 					 mVertexAttribArray[rowIndex + 7] = mPos.z + 0.0f;
					 mVertexAttribArray[rowIndex + 8] = (upperLeft.x / mResX) * mTexScale.x;					 
					 mVertexAttribArray[rowIndex + 9] = (upperLeft.y / mResY) * mTexScale.y;

				 	 mVertexAttribArray[rowIndex + 10] = mPos.x + lowerLeft.x;
					 mVertexAttribArray[rowIndex + 11] = mPos.y + lowerLeft.y;
 					 mVertexAttribArray[rowIndex + 12] = mPos.z + 0.0f;
					 mVertexAttribArray[rowIndex + 13] = (lowerLeft.x / mResX) * mTexScale.x;					 
					 mVertexAttribArray[rowIndex + 14] = (lowerLeft.y / mResY) * mTexScale.y;

					 
					 mVertexAttribArray[rowIndex + 15] = mPos.x + lowerLeft.x;
					 mVertexAttribArray[rowIndex + 16] = mPos.y + lowerLeft.y;
 					 mVertexAttribArray[rowIndex + 17] = mPos.z + 0.0f;
					 mVertexAttribArray[rowIndex + 18] = (lowerLeft.x / mResX) * mTexScale.x;					 
					 mVertexAttribArray[rowIndex + 19] = (lowerLeft.y / mResY) * mTexScale.y;					 
					 
					 mVertexAttribArray[rowIndex + 20] = mPos.x + lowerRight.x;
					 mVertexAttribArray[rowIndex + 21] = mPos.y + lowerRight.y;
					 mVertexAttribArray[rowIndex + 22] = mPos.z + 0.0f;
					 mVertexAttribArray[rowIndex + 23] = (lowerRight.x / mResX) * mTexScale.x;					 
					 mVertexAttribArray[rowIndex + 24] = (lowerRight.y / mResY) * mTexScale.y;						 

				 	 mVertexAttribArray[rowIndex + 25] = mPos.x + upperRight.x;
					 mVertexAttribArray[rowIndex + 26] = mPos.y + upperRight.y;
 					 mVertexAttribArray[rowIndex + 27] = mPos.z + 0.0f;
					 mVertexAttribArray[rowIndex + 28] = (upperRight.x / mResX) * mTexScale.x;					 
					 mVertexAttribArray[rowIndex + 29] = (upperRight.y / mResY) * mTexScale.y;						 


					 //printf("Vertex Array = (%f,%f) (%f,%f)\n (%f,%f) (%f, %f) \n", mVertexAttribArray[rowIndex + 5], mVertexAttribArray[rowIndex + 6], mVertexAttribArray[rowIndex + 0], mVertexAttribArray[rowIndex + 1], mVertexAttribArray[rowIndex + 10], mVertexAttribArray[rowIndex + 11], mVertexAttribArray[rowIndex + 20], mVertexAttribArray[rowIndex + 21]);
					 //printf("Tex cords = (%f, %f)\t (%f, %f)\t (%f, %f)\t (%f, %f)\n", mVertexAttribArray[rowIndex + 8], mVertexAttribArray[rowIndex + 9], mVertexAttribArray[rowIndex + 3], mVertexAttribArray[rowIndex + 4], mVertexAttribArray[rowIndex + 18], mVertexAttribArray[rowIndex + 19], mVertexAttribArray[rowIndex + 23], mVertexAttribArray[rowIndex + 24]);
					 rowIndex += 30;
				}
			}

			glGenBuffers(1, &mVBOId);
			glBindBuffer(GL_ARRAY_BUFFER, mVBOId);
			glBufferData(GL_ARRAY_BUFFER, (mNumGridVertices* mVertexAttribPackSize) * sizeof(float), mVertexAttribArray, GL_STATIC_DRAW);



		}
		
		void Render(float fElapsedTime)
		{

			glViewport(0, 0, 1280,720);
			glDisable(GL_DEPTH_TEST);
			glDisable(GL_CULL_FACE);

	
			int vertexIndex = -1;
			int texcordIndex = -1;
			int timeIndex = -1;
			int textureIndex = -1;

			mCurrentShader = mDefShader;
			if(mEffect)
			{
				mCurrentShader = mEffect->mShader;
				mEffect->Process(fElapsedTime);
			}

			
			glUseProgram(mCurrentShader);
			CHECK_GL_ERROR();
			glBindBuffer(GL_ARRAY_BUFFER, mVBOId);
			CHECK_GL_ERROR();
			vertexIndex = glGetAttribLocation(mCurrentShader, "POSITION");
			texcordIndex = glGetAttribLocation(mCurrentShader, "TEXCOORD0");
			textureIndex = glGetUniformLocation(mCurrentShader, "TEXTURE");
			CHECK_GL_ERROR();
			
			if(vertexIndex < 0 || texcordIndex < 0 || textureIndex < 0)
			{
				DBG((CVR_ERR, MOD_DV3D, "Grid::Render() , Unable to get the vertexIndex[%d] or texcoordIndex[%d] or textureIndex[%d]\n", vertexIndex, texcordIndex, textureIndex));
			}

			

			glEnableVertexAttribArray(vertexIndex);	
			//CHECK_GL_ERROR();
			glEnableVertexAttribArray(texcordIndex);
			//CHECK_GL_ERROR();

			glActiveTexture(GL_TEXTURE0);
			// CHECK_GL_ERROR();
			glBindTexture(GL_TEXTURE_2D, mTexId);
			// CHECK_GL_ERROR();
			glUniform1i(textureIndex, 0);
			// CHECK_GL_ERROR();
			
			
			glVertexAttribPointer(vertexIndex, 
								 3, 
								 GL_FLOAT, 
								 GL_FALSE,
								 mVertexAttribPackSize * sizeof(float), 
								 (const void *)0); 
			//CHECK_GL_ERROR();

			glVertexAttribPointer(texcordIndex, 
								 2, 
								 GL_FLOAT, 
								 GL_FALSE,
								 mVertexAttribPackSize * sizeof(float), 
								 (const void*)(mVertexAttribSOffset * sizeof(GLfloat))); 
			//CHECK_GL_ERROR();

    		glDrawArrays(GL_TRIANGLES, 0, mNumGridVertices);
			//CHECK_GL_ERROR();
			
		}
		void Destroy()
		{


		}
	private:
		int mResX;
		int mResY;
		int mNumRows;
		int mNumCols;

		float mCellSizeX;
		float mCellSizeY;

		int mNumGridTriangles;
		int mNumGridVertices;

		GLuint mCurrentShader;
};


#endif // _GRID_HPP

