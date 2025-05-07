/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_TRANSFORMATION_H_
#define _MDE_TRANSFORMATION_H_

#include <mde/vecmath/mat4.h>
#include <mde/system/object.h>
#include <mde/assets/animation.h>

namespace MDE
{
	/**
		Represents a potentially animated 4x4 matrix transformation.
		This class is used in the scene graph to represent transformations for each node.
		A transformation can be one of the 7 transformation types specified in the MBA format, that is
		LookAt (9), Perspective (4), Matrix (16), Rotate(4), Translate(3), Scale(3), Skew(7). 
		The number in the parenteses are the number of floating point parameters each of these 
		transformation types requires. An Animation object with this number of components must be provieded
		when creating the Transformation object.
		@ingroup Assets
	*/
	class Transformation : public Object
	{
	public:
		/**
			Enumerates the allowed animation types.
		*/
		enum Type
		{
			/**
				Camera look-at matrix generated with mat4::lookAt().
				Requires 9 float parameters (camera_x, camera_y, camera_z, target_x, target_y, target_z, up_x, up_y, up_z).
			*/
			TYPE_LOOKAT,

			/**
				Perspective projection generated with mat4::perspective().
				Requires 4 float-parameters (field_of_view, aspect, near_distance, far_distance).
			*/
			TYPE_PERSPECTIVE,

			/**
				A 4x4 matrix directly supplied with 16 floating point components.
				Requiers 16 float-parameters.
			*/
			TYPE_MATRIX,

			/**
				Rotation matrix generated with mat4::rotation().
				Requires 4 float-parameters (angle_radians, axis_x, axis_y, axis_z).
			*/
			TYPE_ROTATE,

			/**
				Translation matrix generated with mat4::transaltion().
				Requires 3 float-parameters (x, y, z).
			*/
			TYPE_TRANSLATE,

			/**
				Scale matrix generated with mat4::scale().
				Requires 3 float-parameters (x, y, z)
			*/
			TYPE_SCALE,

			/**
				Skew matrix as specified in the COLLADA specification. (Not yet supported correctly).
				Requires 7 float-parameters (unknown usage).
			*/				
			TYPE_SKEW
		};

	private:
		/**
			Private constructor.
			Use create() to instantiate this class.
			@param type The transformation type desired. See the Type enumeration.
			@param anim An animation with a number of components corresponding to the transformation type. See the Type enumeration.
		*/
		Transformation(Type type, Animation* anim);
		
		/**
			Private pointer to the animation object.
			Use getAnimation() to read this field.
		*/
		Animation* animation;
		
		/**
			Private transformation type.
			Use getType() to read this field.
		*/
		Type type;

	protected:
		/**
			Protected destructor.
			Use release() to release this class.
		*/
		virtual ~Transformation();

	public:
		/**
			Creates a new Transformation instance.

			@note Skew Transformations are not yet supported.

			@param type The transformation type desired. See the Type enumeration.
			@param anim An animation with a number of components corresponding to the transformation type. See the Type enumeration. Must be valid.			@return A transformation object of the given type and with the given animation.

		*/
		static Transformation* create(Type type, Animation* anim);

		/**
			Returns the animation associated with this transformation.
			@return the animation associated with this transformation.
		*/
		Animation* getAnimation();

		/**
			Returns the transformation type.
			@return the transformation type.
		*/
		Type getType();

		/**
			Samples the transformation at a given point in time.
			Depending on the animation, the transformation is not neccessarily a strict funciton of time.
			@param time Timestamp to sample the transformation at.
			@return The 4x4 matrix containig the transformation.
		*/
		mat4 sample(float time);

		/*Bonnie: To get the view matrix */
		mat4 getViewMat(float time);

		/* Inherited from Object */
		String getClassName();
	};
}

#endif //_MDE_TRANSFORMATION_H_
