/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <stdio.h>
#include <mde/assets/transformation.h>

namespace MDE
{
	Transformation::Transformation(Type type, Animation* animation)
	{
		this->type = type;
		this->animation = animation;
		this->animation->addRef();		
	}

	Transformation::~Transformation()
	{
		animation->release();
	}

	Transformation* Transformation::create(Type type, Animation* animation)
	{
		MDE_CHECK(animation, "animation was NULL");
		
		switch (type)
		{
		case TYPE_LOOKAT: MDE_CHECK(animation->getComponentCount() == 9, "Creating a TYPE_LOOKAT transformation with an animation with wrong number of components"); break;
		case TYPE_PERSPECTIVE: MDE_CHECK(animation->getComponentCount() == 4, "Creating a TYPE_PERSPECTIVE transformation with an animation with wrong number of components"); break;
		case TYPE_MATRIX: MDE_CHECK(animation->getComponentCount() == 16, "Creating a TYPE_MATRIX transformation with an animation with wrong number of components"); break;
		case TYPE_ROTATE: MDE_CHECK(animation->getComponentCount() == 4, "Creating a TYPE_ROTATE transformation with an animation with wrong number of components"); break;
		case TYPE_TRANSLATE: MDE_CHECK(animation->getComponentCount() == 3, "Creating a TYPE_TRANSLATE transformation with an animation with wrong number of components"); break;
		case TYPE_SCALE: MDE_CHECK(animation->getComponentCount() == 3, "Creating a TYPE_TRANSLATE transformation with an animation with wrong number of components"); break;
		case TYPE_SKEW: MDE_CHECK(animation->getComponentCount() == 7, "Creating a TYPE_TRANSLATE transformation with an animation with wrong number of components"); break;
		default: MDE_GENERAL_ERROR("invalid transformation type"); break;
		}

		return new Transformation(type, animation);
	}

	Animation* Transformation::getAnimation()
	{
		return animation;
	}

	Transformation::Type Transformation::getType()
	{
		return type;
	}
        /*Bonnie: Added an API to get the camera view matrix. 
Since we are not getting camera look-at from the collada or modelling tool. We have to calculate the 
camera view matrix from the camera's orientation. It involves the translation(-x) and roation(-theta)
along each axis. */
	mat4 Transformation::getViewMat(float time)
	{
	
	  float v[16];
	  mat4 matrix;
	
	  switch (type)
	  {

	
	  case TYPE_ROTATE:
		  animation->sample(time, v);
		  matrix = mat4::rotation(-v[3], vec3(v[0], v[1], v[2]));
		  break;
	
	  case TYPE_TRANSLATE:
		  animation->sample(time, v);
		  matrix = mat4::translation(-v[0], -v[1], -v[2]);
		  break;
	

	
	  default:
		//  MDE_GENERAL_ERROR("invalid transformation type");
		  break;
	  }
	
	  return matrix;
	  
	}


	mat4 Transformation::sample(float time)
	{
		float v[16];
		mat4 matrix;

		switch (type)
		{
		case TYPE_LOOKAT: 
      //printf("Transformation::sample TYPE_LOOKAT\n");
			animation->sample(time, v);
			matrix = mat4::lookAt(vec3(v[0], v[1], v[2]), vec3(v[3], v[4], v[5]), vec3(v[6], v[7], v[8])); 
			break;

		case TYPE_MATRIX: 
      //printf("Transformation::sample TYPE_MATRIX\n");
			animation->sample(time, matrix);
			// COLLADA/MBA stores matrices with opposite majority from the MDE vecmath library
			// Transposing to change row/column majority.
			matrix = matrix.transposed();  
			break;

		case TYPE_PERSPECTIVE:
      //printf("Transformation::sample TYPE_PERSPECTIVE\n");
			animation->sample(time, v);
			matrix = mat4::perspective(v[0], v[1], v[2], v[3]);
			break;

		case TYPE_ROTATE:
      //printf("Transformation::sample TYPE_ROTATE\n");
			animation->sample(time, v);
			matrix = mat4::rotation(v[3], vec3(v[0], v[1], v[2]));
			break;

		case TYPE_TRANSLATE:
			animation->sample(time, v);
			matrix = mat4::translation(v[0], v[1], v[2]);
      //printf("Transformation::sample TYPE_TRANSLATE tx %f ty %f tz %f\n", v[0], v[1], v[2]);
			break;

		case TYPE_SCALE:
			animation->sample(time, v);
			matrix = mat4::scale(v[0], v[1], v[2]);
      //printf("Transformation::sample TYPE_SCALE sx %f sy %f sz %f\n", v[0], v[1], v[2]);
			break;

		case TYPE_SKEW:
			MDE_GENERAL_ERROR("skew transformation is not supported");
			break;

		default:
			MDE_GENERAL_ERROR("invalid transformation type");
			break;
		}

		return matrix;
		
	}

	String Transformation::getClassName()
	{
		return "Transformation";
	}
}
