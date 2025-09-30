
/**
@module graphics
**/

/**
This class is providing animation & animator interface to application.
@class nds.graphics.Animagik
@example
var animagikIns = nds.graphics.Animagik();
**/

if ((undefined != nds.graphics) && (undefined === nds.graphics.Animagik))
{
    nds.graphics.Animagik = function()
    {
        var pluginIns = {};

        pluginIns.theObject = document.getElementById('__$NDS$_Animagik');

        try
        {
            if (undefined == pluginIns.theObject)
            {
                pluginIns.theObject    = document.createElement('object');
                pluginIns.theObject.id = '__$NDS$_Animagik';

                pluginIns.theObject.setAttribute('type', 'application/NDS-JS-EXT-Animagik');
                pluginIns.theObject.setAttribute('width', '0');
                pluginIns.theObject.setAttribute('height', '0');
                pluginIns.theObject.setAttribute('onStateChange', 'nds.graphics.Animagik._onStateChangeHandler();');

                document.body.appendChild(pluginIns.theObject);
            }
        }
        catch(e)
        {
            _ndsAlert("Animagik.js> object creation failed, exception[" + e + "]");

            _ndsImportCallback("nds.graphics.*", "nds.graphics.Animagik", -1);
        }


/**
Animation object is invalid.
@property ANIMATION_STATE_INVALID
@type {Integer}
@default 0
@final
**/

        pluginIns.ANIMATION_STATE_INVALID      = 0;

/**
Animation object is configured.
@property ANIMATION_STATE_CONFIGURED
@type {Integer}
@default 1
@final
**/

        pluginIns.ANIMATION_STATE_CONFIGURED   = 1;

/**
Animation object is activated.
@property ANIMATION_STATE_ACTIVATED
@type {Integer}
@default 2
@final
**/

        pluginIns.ANIMATION_STATE_ACTIVATED    = 2;

/**
Animation object is start running.
@property ANIMATION_STATE_STARTED
@type {Integer}
@default 3
@final
**/

        pluginIns.ANIMATION_STATE_STARTED      = 3;

/**
Animation object is stopped.
@property ANIMATION_STATE_STOPPED
@type {Integer}
@default 4
@final
**/

        pluginIns.ANIMATION_STATE_STOPPED      = 4;

/**
Animation object is paused.
@property ANIMATION_STATE_PAUSED
@type {Integer}
@default 5
@final
**/

        pluginIns.ANIMATION_STATE_PAUSED       = 5;

/**
Animation object is destroyed.
@property ANIMATION_STATE_DESTROYED
@type {Integer}
@default 6
@final
**/

        pluginIns.ANIMATION_STATE_DESTROYED    = 6;

/**
Animation object is crossed the boundary.
@property ANIMATION_STATE_OUT_OF_BOUND
@type {Integer}
@default 7
@final
**/

        pluginIns.ANIMATION_STATE_OUT_OF_BOUND = 7;


/**
Animation object animates once from source -> destination regardless of the loopCount.
@property LOOP_PLAY_MODE_NONE
@type {Integer}
@default 0
@final
**/

        pluginIns.LOOP_PLAY_MODE_NONE       = 0;

/**
Animation object animates from source -> destination & loop count decides the number of times animation has to happen.
@property LOOP_PLAY_MODE_FORWARD
@type {Integer}
@default 1
@final
**/

        pluginIns.LOOP_PLAY_MODE_FORWARD    = 1;

/**
Animation object animates from source -> destination -> source in the given duration 
& loop count decides the number of times animation has to happen.
@property LOOP_PLAY_MODE_TO_AND_FRO
@type {Integer}
@default 2
@final
**/

        pluginIns.LOOP_PLAY_MODE_TO_AND_FRO = 2;


/**
Animation effect progresses with linear speed along with time.
@property PROGRESSION_TYPE_LINEAR
@type {Integer}
@default 0
@final
**/

        pluginIns.PROGRESSION_TYPE_LINEAR                       = 0;

/**
Animation effect progressively decreases the speed with time.
@property PROGRESSION_TYPE_DECELERATE
@type {Integer}
@default 1
@final
**/

        pluginIns.PROGRESSION_TYPE_DECELERATE                   = 1;

/**
Animation effect progressively increases the speed with time.
@property PROGRESSION_TYPE_ACCELERATE
@type {Integer}
@default 2
@final
**/

        pluginIns.PROGRESSION_TYPE_ACCELERATE                   = 2;

/**
Animation effect would accelerate for the 1st half & would decelerate for the 2nd half of the animation duration.
@property PROGRESSION_TYPE_ACCELERATE_LINEAR_DECELERATE
@type {Integer}
@default 3
@final
**/

        pluginIns.PROGRESSION_TYPE_ACCELERATE_LINEAR_DECELERATE = 3;

        /* Config types */
        pluginIns._CONFIG_TYPE_2D = 0;
        pluginIns._CONFIG_TYPE_3D = 1;

        /* Animation types */
        pluginIns._ANIMATION_TYPE_BASIC      = 0;
        pluginIns._ANIMATION_TYPE_DELAYED    = 1;
        pluginIns._ANIMATION_TYPE_LOOP       = 2;
        pluginIns._ANIMATION_TYPE_SEQUENTIAL = 3;
        pluginIns._ANIMATION_TYPE_PARALLEL   = 4;

        /* Effect types */
        pluginIns._EFFECT_TYPE_FADE        = 0;
        pluginIns._EFFECT_TYPE_MOVE        = 1;
        pluginIns._EFFECT_TYPE_MULTI_FRAME = 2;
        pluginIns._EFFECT_TYPE_RECTANGLE   = 3;
        pluginIns._EFFECT_TYPE_WINDOW      = 4;
        pluginIns._EFFECT_TYPE_CLIP        = 5;

        pluginIns._stateChangeHandler  = null;
        pluginIns._animationJsObjArray = new Array();

/**
By using this method, application can register / deregister the animation state change listener.
There will be only one listener for all the animation objects.
@method registerStateChangeHandler
@param {Function | null} <onAnimationStateListener> Function: Application shall use animation object specific methods, after getting this callback
<br> null: application is not interested to receive the status of the animation objects
@example
animagikIns.registerStateChangeHandler(onAnimationStateListener);
**/

/**
This method is used to identify the status of animation object.
@event <onAnimationStateListener>
@param {Object} animationObj
@example
function onAnimationStateListener(animationObj) {}
**/

        pluginIns.registerStateChangeHandler = function(handler)
        {
            pluginIns._stateChangeHandler = handler;
        };

        pluginIns._onStateChangeHandler = function()
        {
            var animationNdcObj = null,
                objIndex        = 0,
                objArraySize    = 0;

            if ((undefined != pluginIns._stateChangeHandler) && (null != pluginIns._stateChangeHandler))
            {
                while (undefined != (animationNdcObj = pluginIns.theObject.getNextCbAnimationNdcObj()))
                {
                    objArraySize = pluginIns._animationJsObjArray.length;

                    for (objIndex = 0; objIndex < objArraySize; ++objIndex)
                    {
                        if (animationNdcObj == pluginIns._animationJsObjArray[objIndex].animationNdcObj)
                        {
                            pluginIns._stateChangeHandler(pluginIns._animationJsObjArray[objIndex].parent);
                            break;
                        }
                    }
                }
            }
            else
            {
                _ndsAlert("Animagik.js> _onStateChangeHandler: handler not registered");
            }

            pluginIns.theObject.enableEventPost();
        };

        pluginIns._createAnimation = function(animationType)
        {
            var animationJsObj = new AnimationObjClass(animationType);

            if (undefined != animationJsObj)
            {
                pluginIns._animationJsObjArray.push(animationJsObj);
            }

            return animationJsObj;
        };

        pluginIns._createAnimator = function(animationNatRef)
        {
            return pluginIns.theObject.createAnimator(animationNatRef);
        };


    /*******************************************************************************
                    Animation object specific common methods
    *******************************************************************************/

        AnimationObjClass = function(animationType)
        {
            this.animationNdcObj = pluginIns.theObject.createAnimation(animationType);
        };

        AnimationObjClass.prototype._getAnimationNatRef = function()
        {
            return this.animationNdcObj.getAnimationNatRef();
        };

        AnimationObjClass.prototype._getAnimationState = function()
        {
            return this.animationNdcObj.getAnimationState();
        };

        AnimationObjClass.prototype._setClipArea = function(clipRect)
        {
            if ((undefined != clipRect) && (null != clipRect))
            {
                return this.animationNdcObj.setClipArea(clipRect.x, clipRect.y, clipRect.width, clipRect.height);
            }

            _ndsAlert("Animagik.js> _setClipArea: Invalid arg(s)");
            return -1;
        };

        AnimationObjClass.prototype._setZindex = function(zIndex)
        {
            return this.animationNdcObj.setZindex(zIndex);
        };

        AnimationObjClass.prototype._bringToFront = function()
        {
            return this.animationNdcObj.bringToFront();
        };

        AnimationObjClass.prototype._sendToBack = function()
        {
            return this.animationNdcObj.sendToBack();
        };

        AnimationObjClass.prototype._destroy = function()
        {
            var objIndex     = pluginIns._animationJsObjArray.indexOf(this),
                objArraySize = pluginIns._animationJsObjArray.length,
                nfpStatus    = -1;

            if (0 == (nfpStatus = this.animationNdcObj.destroyAnimation()))
            {
                if ((0 <= objIndex) && (objIndex < objArraySize))
                {
                    pluginIns._animationJsObjArray.splice(1, objIndex);
                }

                this.animationNdcObj = undefined;
            }

            return nfpStatus;
        };


    /*******************************************************************************
                        Animation object type specific methods
    *******************************************************************************/

        AnimationObjClass.prototype._configEffect = function(effectConfig)
        {
            return _doEffectConfig(this.animationNdcObj, effectConfig, false, false);
        };

        AnimationObjClass.prototype._reconfigEffect = function(effectConfig, startFromCurFrame)
        {
            return _doEffectConfig(this.animationNdcObj, effectConfig, true, startFromCurFrame);
        };

        AnimationObjClass.prototype._setLastFrameCacheCanvas = function(source)
        {
            if ((undefined != source) && (null != source)
                && (undefined != source.canvasObj) && (null != source.canvasObj)
                && (undefined != source.inputRect) && (null != source.inputRect))
            {
                return this.animationNdcObj.setLastFrameCacheCanvas(
                    source.canvasObj._getCanvasNatRef(), source.inputRect.x, source.inputRect.y,
                    source.inputRect.width, source.inputRect.height);
            }

            _ndsAlert("Animagik.js> _setLastFrameCacheCanvas: Invalid arg(s)");
            return -1;
        };

        AnimationObjClass.prototype._configDelay = function(animationNatRef, delayInMs)
        {
            return this.animationNdcObj.configDelay(animationNatRef, delayInMs);
        };

        AnimationObjClass.prototype._reconfigDelay = function(delayInMs)
        {
            return this.animationNdcObj.reconfigDelay(delayInMs);
        };

        AnimationObjClass.prototype._configLoop = function(animationNatRef, loopCount)
        {
            return this.animationNdcObj.configLoop(animationNatRef, loopCount);
        };

        AnimationObjClass.prototype._add = function(animationType, animationNatRef)
        {
            return this.animationNdcObj.add(animationType, animationNatRef);
        };

        AnimationObjClass.prototype._remove = function(animationType, animationNatRef)
        {
            return this.animationNdcObj.remove(animationType, animationNatRef);
        };


    /*******************************************************************************
                                JS internal functions
    *******************************************************************************/

        function _doEffectConfig(animationNdcObj, effectConfig, isReconfigEffect, startFromCurFrame)
        {
            var effectCnt      = 0,
                effectListSize = 0,
                effectCfg      = null,
                nfpStatus      = -1;

            if ((undefined == effectConfig) || (null == effectConfig))
            {
                _ndsAlert("Animagik.js> _doEffectConfig: effectConfig is invalid");
                return -1;
            }
            else if ((undefined == effectConfig.source) || (null == effectConfig.source))
            {
                _ndsAlert("Animagik.js> _doEffectConfig: effectConfig.source is invalid");
                return -1;
            }
            else if ((undefined == effectConfig.source.canvasObj) || (null == effectConfig.source.canvasObj))
            {
                _ndsAlert("Animagik.js> _doEffectConfig: effectConfig.source.canvasObj is invalid");
                return -1;
            }
            else if ((undefined == effectConfig.source.inputRect) || (null == effectConfig.source.inputRect))
            {
                _ndsAlert("Animagik.js> _doEffectConfig: effectConfig.source.inputRect is invalid");
                return -1;
            }
            else if ((undefined == effectConfig.outputRect) || (null == effectConfig.outputRect))
            {
                _ndsAlert("Animagik.js> _doEffectConfig: effectConfig.outputRect is invalid");
                return -1;
            }
            else if ((undefined == effectConfig._effectList) || (null == effectConfig._effectList))
            {
                _ndsAlert("Animagik.js> _doEffectConfig: effect list is invalid");
                return -1;
            }

            if (0 != (nfpStatus = animationNdcObj.createEffectList(
                effectConfig.source.canvasObj._getCanvasNatRef(),
                effectConfig.source.inputRect.x, effectConfig.source.inputRect.y,
                effectConfig.source.inputRect.width, effectConfig.source.inputRect.height,
                effectConfig.outputRect.x, effectConfig.outputRect.y,
                effectConfig.outputRect.width, effectConfig.outputRect.height,
                effectConfig.duration, effectConfig.loopPlayMode,
                effectConfig.progressionType, effectConfig.loopCount, effectConfig.retainFrame)))
            {
                return nfpStatus;
            }

            effectListSize = effectConfig._effectList.length;

            for (effectCnt = 0; effectCnt < effectListSize; ++effectCnt)
            {
                effectCfg = effectConfig._effectList[effectCnt];

                if (animagikPkg._EFFECT_TYPE_FADE == effectCfg._effectType)
                {
                    if (0 != (nfpStatus = animationNdcObj.addEffect(effectCfg._effectType,
                        effectCfg.startAlpha, effectCfg.endAlpha)))
                    {
                        return nfpStatus;
                    }
                }
                else if (animagikPkg._EFFECT_TYPE_MOVE == effectCfg._effectType)
                {
                    if ((undefined != effectCfg.startPos) && (null != effectCfg.startPos)
                        && (undefined != effectCfg.endPos) && (null != effectCfg.endPos))
                    {
                        if (0 != (nfpStatus = animationNdcObj.addEffect(effectCfg._effectType,
                            effectCfg.startPos.x, effectCfg.startPos.y,
                            effectCfg.endPos.x, effectCfg.endPos.y)))
                        {
                            return nfpStatus;
                        }
                    }
                    else
                    {
                        _ndsAlert("Animagik.js> _doEffectConfig: MOVE_EFFECT arg(s) are invalid");
                        return -1;
                    }
                }
                else if (animagikPkg._EFFECT_TYPE_MULTI_FRAME == effectCfg._effectType)
                {
                    var sourceIndex    = 0,
                        sourceListSize = 0,
                        isInvalidArgs  = false;

                    if ((undefined != effectCfg.sourceList) && (null != effectCfg.sourceList))
                    {
                        sourceListSize = effectCfg.sourceList.length;

                        for (sourceIndex = 0; sourceIndex < sourceListSize; ++sourceIndex)
                        {
                            if ((undefined != effectCfg.sourceList[sourceIndex])
                                && (null != effectCfg.sourceList[sourceIndex]))
                            {
                                if (0 != (nfpStatus = animationNdcObj.addEffect(effectCfg._effectType,
                                    sourceIndex, sourceListSize,
                                    effectCfg.sourceList[sourceIndex].canvasObj._getCanvasNatRef(),
                                    effectCfg.sourceList[sourceIndex].inputRect.x,
                                    effectCfg.sourceList[sourceIndex].inputRect.y,
                                    effectCfg.sourceList[sourceIndex].inputRect.width,
                                    effectCfg.sourceList[sourceIndex].inputRect.height)))
                                {
                                    isInvalidArgs = true;
                                }
                            }
                            else
                            {
                                _ndsAlert("Animagik.js> _doEffectConfig: MULTI_FRAME_EFFECT arg(s) are invalid, source["
                                    + sourceIndex + " / " + sourceListSize + "]");

                                isInvalidArgs = true;
                            }
                        }
                    }
                    else
                    {
                        _ndsAlert("Animagik.js> _doEffectConfig: MULTI_FRAME_EFFECT arg(s) are invalid");
                        return -1;
                    }

                    if (true == isInvalidArgs)
                    {
                        return -1;
                    }
                }
                else if (animagikPkg._EFFECT_TYPE_RECTANGLE == effectCfg._effectType)
                {
                    if ((undefined != effectCfg.startColor) && (null != effectCfg.startColor)
                        && (undefined != effectCfg.endColor) && (null != effectCfg.endColor)
                        && (undefined != effectCfg.startRect) && (null != effectCfg.startRect)
                        && (undefined != effectCfg.endRect) && (null != effectCfg.endRect))
                    {
                        if (0 != (nfpStatus = animationNdcObj.addEffect(effectCfg._effectType,
                            effectCfg.startColor.a, effectCfg.startColor.r, effectCfg.startColor.g, effectCfg.startColor.b,
                            effectCfg.endColor.a, effectCfg.endColor.r, effectCfg.endColor.g, effectCfg.endColor.b,
                            effectCfg.startRect.x, effectCfg.startRect.y, effectCfg.startRect.width, effectCfg.startRect.height,
                            effectCfg.endRect.x, effectCfg.endRect.y, effectCfg.endRect.width, effectCfg.endRect.height)))
                        {
                            return nfpStatus;
                        }
                    }
                    else
                    {
                        _ndsAlert("Animagik.js> _doEffectConfig: RECTANGLE_EFFECT arg(s) are invalid");
                        return -1;
                    }
                }
                else if (animagikPkg._EFFECT_TYPE_WINDOW == effectCfg._effectType)
                {
                    if ((undefined != effectCfg.srcStartRect) && (null != effectCfg.srcStartRect)
                        && (undefined != effectCfg.srcEndRect) && (null != effectCfg.srcEndRect)
                        && (undefined != effectCfg.destStartRect) && (null != effectCfg.destStartRect)
                        && (undefined != effectCfg.destEndRect) && (null != effectCfg.destEndRect))
                    {
                        if (0 != (nfpStatus = animationNdcObj.addEffect(effectCfg._effectType,
                            effectCfg.srcStartRect.x, effectCfg.srcStartRect.y, effectCfg.srcStartRect.width, effectCfg.srcStartRect.height,
                            effectCfg.srcEndRect.x, effectCfg.srcEndRect.y, effectCfg.srcEndRect.width, effectCfg.srcEndRect.height,
                            effectCfg.destStartRect.x, effectCfg.destStartRect.y, effectCfg.destStartRect.width, effectCfg.destStartRect.height,
                            effectCfg.destEndRect.x, effectCfg.destEndRect.y, effectCfg.destEndRect.width, effectCfg.destEndRect.height)))
                        {
                            return nfpStatus;
                        }
                    }
                    else
                    {
                        _ndsAlert("Animagik.js> _doEffectConfig: WINDOW_EFFECT arg(s) are invalid");
                        return -1;
                    }
                }
                else if (animagikPkg._EFFECT_TYPE_CLIP == effectCfg._effectType)
                {
                    if ((undefined != effectCfg.startRect) && (null != effectCfg.startRect)
                        && (undefined != effectCfg.endRect) && (null != effectCfg.endRect))
                    {
                        if (0 != (nfpStatus = animationNdcObj.addEffect(effectCfg._effectType,
                            effectCfg.startRect.x, effectCfg.startRect.y, effectCfg.startRect.width, effectCfg.startRect.height,
                            effectCfg.endRect.x, effectCfg.endRect.y, effectCfg.endRect.width, effectCfg.endRect.height)))
                        {
                            return nfpStatus;
                        }
                    }
                    else
                    {
                        _ndsAlert("Animagik.js> _doEffectConfig: CLIP_EFFECT arg(s) are invalid");
                        return -1;
                    }
                }
            }

            if (false == isReconfigEffect)
            {
                nfpStatus = animationNdcObj.configEffect();
            }
            else
            {
                nfpStatus = animationNdcObj.reconfigEffect(startFromCurFrame);
            }

            return nfpStatus;
        };

        return pluginIns;
    }();


    /*******************************************************************************
                                Animagik classes
    *******************************************************************************/

    var animagikPkg = nds.graphics.Animagik;

	/*{{{ Source class */

/**
This class is used to provide canvas source object.
Default values will apply for empty constructor & the number of args passed to constructor is not matched with expectation.
@class nds.graphics.Animagik.Source
@constructor
@param {Object} canvasObj (default: undefined)
@param {Object} inputRect (default: undefined)
@example
var posterImgSrc = new nds.graphics.Animagik.Source(posterObj, posterRect);<br>
var posterImgSrc = new nds.graphics.Animagik.Source();
**/

	animagikPkg.Source = function(canvasObj, inputRect)
	{
		if (2 == arguments.length)
		{
			this.canvasObj = canvasObj;
			this.inputRect = inputRect;
		}
		else
		{
			this.canvasObj = undefined;
			this.inputRect = undefined;
		}
	};
	/*}}}*/


    /*{{{ _AbstractEffect class */
    animagikPkg._AbstractEffect = function(effectType)
    {
        this._effectType = effectType;
    };
    /*}}}*/


    /*{{{ FadeEffect class */

/**
The animation engine takes the starting and ending transparency values as parameters for starting the fading operation.
For Fade-In animation, startAlpha could be specified as 0 and endAlpha could be specified as 255.
The vice-versa applies for Fade-Out animation - startAlpha could be specified as 255 and endAlpha could be specified as 0.
The parameters gives the application the flexibility to decide on the transparency levels to start and end with. 
Default values will apply for empty constructor & the number of args passed to constructor is not matched with expectation.
@class nds.graphics.Animagik.FadeEffect
@constructor
@param {Integer} startAlpha range from 0 to 255 (default: 255)
@param {Integer} endAlpha range from 0 to 255 (default: 255)
@example
var fadeEffectObj = new nds.graphics.Animagik.FadeEffect(255, 0);
**/

    animagikPkg.FadeEffect = function(startAlpha, endAlpha)
    {
        if (2 == arguments.length)
        {
            this.startAlpha = startAlpha;
            this.endAlpha   = endAlpha;
        }
        else
        {
            this.startAlpha = 255;
            this.endAlpha   = 255;
        }
    };

    animagikPkg.FadeEffect.prototype = new animagikPkg._AbstractEffect(animagikPkg._EFFECT_TYPE_FADE);
    /*}}}*/


    /*{{{ MoveEffect class */

/**
The specified pixel coordinate is used to calculate the end point (endX, endY) and the path for moving the source object(pixel area). The source will be moved from the specified start point to the end point with a smooth animation effect based on the specified duration. The direction of the movement will be calculated by the engine based on the start and end points, and it could be support diagonal movement.
Default values will apply for empty constructor & the number of args passed to constructor is not matched with expectation.
@class nds.graphics.Animagik.MoveEffect
@constructor
@param {Object} startPos (default: undefined)
@param {Object} endPos (default: undefined)
@example
var moveEffectObj = new nds.graphics.Animagik.MoveEffect(startPos, endPos);
**/

    animagikPkg.MoveEffect = function(startPos, endPos)
    {
        if (2 == arguments.length)
        {
            this.startPos = startPos;
            this.endPos   = endPos;
        }
        else
        {
            this.startPos = undefined;
            this.endPos   = undefined;
        }
    };

    animagikPkg.MoveEffect.prototype = new animagikPkg._AbstractEffect(animagikPkg._EFFECT_TYPE_MOVE);
    /*}}}*/


    /*{{{ MultiFrameEffect class */

/**
This data class represents the MultiFrame animation configuration. A list of Animation Sources can be set to a MultiFrame animation, where each frame would be rendered on Animation Plane one by one. The time interval between the frames, will be calculated wrt the duration and total number of frames set.
The parameters gives the application the flexibility to set the list of src canvas and what position each and every frame has to be displayed with.
Default values will apply for empty constructor & the number of args passed to constructor is not matched with expectation.
@class nds.graphics.Animagik.MultiFrameEffect
@constructor
@param {Object} sourceList list of source objects (default: undefined)
@example
var multiFrameEffectObj = new nds.graphics.Animagik.MultiFrameEffect(sourceList);
**/

    animagikPkg.MultiFrameEffect = function(sourceList)
    {
        if (1 == arguments.length)
        {
            this.sourceList = sourceList;
        }
        else
        {
            this.sourceList = undefined;
        }
    };

    animagikPkg.MultiFrameEffect.prototype = new animagikPkg._AbstractEffect(animagikPkg._EFFECT_TYPE_MULTI_FRAME);
    /*}}}*/


    /*{{{ RectangleEffect class */

/**
Using rectangle animation, a filled rectangle can be animated and controlled on the display. The specified startRect and endRect represents the corresponding pixel area in the display to be considered for the animation. The size and position of the rectangle gradually transforms from startRect to endRect during the animation. The specified startColor and endColor are used to generate the intermediate color of rectangle frames to achieve color transition effect during animation. The Colors provided could have different translucency level (Alpha) for achieving Fade In/Out effect. Since rectangle animation works with start and end configuration, for area and color, the following effects can be achieved - Fade In/Out rectangle, Zoom In/Out rectangle, Move rectangle and the combination of all these.
Default values will apply for empty constructor & the number of args passed to constructor is not matched with expectation.
@class nds.graphics.Animagik.RectangleEffect
@constructor
@param {Object} startColor (default: undefined)
@param {Object} endColor (default: undefined)
@param {Object} startRect (default: undefined)
@param {Object} endRect (default: undefined)
@example
var rectangleEffectObj = new nds.graphics.Animagik.RectangleEffect(startColor, endColor, startRect, endRect);
**/

    animagikPkg.RectangleEffect = function(startColor, endColor, startRect, endRect)
    {
        if (4 == arguments.length)
        {
            this.startColor = startColor;
            this.endColor   = endColor;
            this.startRect  = startRect;
            this.endRect    = endRect;
        }
        else
        {
            this.startColor = undefined;
            this.endColor   = undefined;
            this.startRect  = undefined;
            this.endRect    = undefined;
        }
    };

    animagikPkg.RectangleEffect.prototype = new animagikPkg._AbstractEffect(animagikPkg._EFFECT_TYPE_RECTANGLE);
    /*}}}*/


    /*{{{ WindowEffect class */

/**
Using the window animation, destination window of the animation can be transformed (moved, resized, etc.,). Source window of the animation can also be controlled in window animation. The specified startSourceWindow and endSourceWindow represents the pixel area of the source Canvas to be considered for the animation. The window to be considered for the animation gradually transforms from srcStartRect to srcEndRect during the animation. Similarly, the specified destStartRect and destEndRect represent the corresponding pixel area in the display to be considered for the animation. The window to be considered for animation gradually transforms from startDestWindow to endDestWindow during the animation. At any point of time during the animation, current frame of Source Window will be fitted (shrinked/stretched) into the current Destination Window. The window animation provides flexibility to the application to produce a variety of animation effects like wipe, pan, shrink, stretch , zoom etc.,
Default values will apply for empty constructor & the number of args passed to constructor is not matched with expectation.
@class nds.graphics.Animagik.WindowEffect
@constructor
@param {Object} srcStartRect (default: undefined)
@param {Object} srcEndRect (default: undefined)
@param {Object} destStartRect (default: undefined)
@param {Object} destEndRect (default: undefined)
@example
var rectangleEffectObj = new nds.graphics.Animagik.WindowEffect(srcStartRect, srcEndRect, destStartRect, destEndRect);
**/

    animagikPkg.WindowEffect = function(srcStartRect, srcEndRect, destStartRect, destEndRect)
    {
        if (4 == arguments.length)
        {
            this.srcStartRect  = srcStartRect;
            this.srcEndRect    = srcEndRect;
            this.destStartRect = destStartRect;
            this.destEndRect   = destEndRect;
        }
        else
        {
            this.srcStartRect  = undefined;
            this.srcEndRect    = undefined;
            this.destStartRect = undefined;
            this.destEndRect   = undefined;
        }
    };

    animagikPkg.WindowEffect.prototype = new animagikPkg._AbstractEffect(animagikPkg._EFFECT_TYPE_WINDOW);
    /*}}}*/


    /*{{{ ClipEffect class */

/**
This effect apply a dynamic viewport on the destination graphics. The clipping region zooms from the start rectangle to the end rectangle. The zoom can be in or out, it's depends of the size of the two given rectangles.
Default values will apply for empty constructor & the number of args passed to constructor is not matched with expectation.
@class nds.graphics.Animagik.ClipEffect
@constructor
@param {Object} startRect (default: undefined)
@param {Object} endRect (default: undefined)
@example
var rectangleEffectObj = new nds.graphics.Animagik.ClipEffect(startRect, endRect);
**/

    animagikPkg.ClipEffect = function(startRect, endRect)
    {
        if (2 == arguments.length)
        {
            this.startRect = startRect;
            this.endRect   = endRect;
        }
        else
        {
            this.startRect = undefined;
            this.endRect   = undefined;
        }
    };

    animagikPkg.ClipEffect.prototype = new animagikPkg._AbstractEffect(animagikPkg._EFFECT_TYPE_CLIP);
    /*}}}*/


    /*{{{ _AbstractConfig class */
    animagikPkg._AbstractConfig = function(configType)
    {
        this.configType = configType;
    };
    /*}}}*/


    /*{{{ EffectConfig class */

/**
Default values will apply for empty constructor & the number of args passed to constructor is not matched with expectation.
@class nds.graphics.Animagik.EffectConfig
@constructor
@param {Object} source (default: undefined)
@param {Object} outputRect (default: undefined)
@param {Integer} duration (default: 0)
@param {Integer} loopPlayMode (default: nds.graphics.Animagik.LOOP_PLAY_MODE_NONE)
@param {Integer} progressionType (default: nds.graphics.Animagik.PROGRESSION_TYPE_LINEAR)
@param {Integer} loopCount (default: 0)
@param {Boolean} retainFrame (default: true)
@example
var effectConfigObj = new nds.graphics.Animagik.EffectConfig(source, outputRect, duration, loopPlayMode, progressionType, loopCount, retainFrame);
**/

    animagikPkg.EffectConfig = function(source, outputRect, duration, loopPlayMode, progressionType, loopCount, retainFrame)
    {
        this._effectList = undefined;

        if (7 == arguments.length)
        {
            this.source          = source;
            this.outputRect      = outputRect;
            this.duration        = duration;
            this.loopPlayMode    = loopPlayMode;
            this.progressionType = progressionType;
            this.loopCount       = loopCount;
            this.retainFrame     = retainFrame;
        }
        else
        {
            this.source          = undefined;
            this.outputRect      = undefined;
            this.duration        = 0;
            this.loopPlayMode    = animagikPkg.LOOP_PLAY_MODE_NONE;
            this.progressionType = animagikPkg.PROGRESSION_TYPE_LINEAR;
            this.loopCount       = 0;
            this.retainFrame     = true;
        }
    };

    animagikPkg.EffectConfig.prototype = new animagikPkg._AbstractConfig(animagikPkg._CONFIG_TYPE_2D);

/**
This method is used to set the given effect list with basic animation object.
@method setEffectList
@param {Object} effectList
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = basicAnimationObj.setEffectList(effectList);
**/

    animagikPkg.EffectConfig.prototype.setEffectList = function(effectList)
    {
        if ((undefined != effectList) && (null != effectList))
        {
            this._effectList = effectList;
            return 0;
        }

        _ndsAlert("Animagik.js> setEffectList: Invalid arg(s)");
        return -1;
    };
    /*}}}*/


    /*{{{ _AbstractAnimation class */

/**
This class represents the base functionalities for all types of animations. Animations can be created only by the sub classes of this AbstractAnimation.
@class _AbstractAnimation
@constructor
@static
**/

    animagikPkg._AbstractAnimation = function()
    {
        this._animationJsObj = undefined;
    };

    animagikPkg._AbstractAnimation.prototype._getAnimationNatRef = function()
    {
        return this._animationJsObj._getAnimationNatRef();
    };

/**
This method is used to get the animation state for the selected animation object.
@method getAnimationState
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = basicAnimationObj.getAnimationState();
status = delayedAnimationObj.getAnimationState();
**/

    animagikPkg._AbstractAnimation.prototype.getAnimationState = function()
    {
        return this._animationJsObj._getAnimationState();
    };

/**
This method is used to set the clip area for the selected animation object.
@method setClipArea
@param {Object} clipRect
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = basicAnimationObj.setClipArea(clipRect);
status = delayedAnimationObj.setClipArea(clipRect);
**/

    animagikPkg._AbstractAnimation.prototype.setClipArea = function(clipRect)
    {
        return this._animationJsObj._setClipArea(clipRect);
    };

/**
This method is used to set the 'z' order for the selected animation object.
@method setZindex
@param {Object} zIndex
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = basicAnimationObj.setZindex(zIndex);
status = delayedAnimationObj.setZindex(zIndex);
**/

    animagikPkg._AbstractAnimation.prototype.setZindex = function(zIndex)
    {
        return this._animationJsObj._setZindex(zIndex);
    };

/**
This method is used to forcefully bring the selected animation object to front.
This function will override the application selected 'z' order value.
@method bringToFront
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = basicAnimationObj.bringToFront();
status = delayedAnimationObj.bringToFront();
**/

    animagikPkg._AbstractAnimation.prototype.bringToFront = function()
    {
        return this._animationJsObj._bringToFront();
    };

/**
This method is used to forcefully send back the selected animation object.
This function will override the application selected 'z' order value.
@method sendToBack
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = basicAnimationObj.sendToBack();
status = delayedAnimationObj.sendToBack();
**/

    animagikPkg._AbstractAnimation.prototype.sendToBack = function()
    {
        return this._animationJsObj._sendToBack();
    };

/**
This method is used to destroy the selected animation object.
@method destroy
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = basicAnimationObj.destroy();
status = delayedAnimationObj.destroy();
**/

    animagikPkg._AbstractAnimation.prototype.destroy = function()
    {
        var nfpStatus = -1;

        if (0 == (nfpStatus = this._animationJsObj._destroy()))
        {
            this._animationJsObj.parent = undefined;
            this._animationJsObj        = undefined;
        }

        return nfpStatus;
    };
    /*}}}*/


    /*{{{ BasicAnimation class */

/**
This class is used to create the effect animations like fade, move, rectangle, multiframe, window & clip.
Its providing flexibility to application, to create single effect / group of effects for animation.
All the effects associated with basic animation will run parallelly.
@class nds.graphics.Animagik.BasicAnimation
@constructor
@extends _AbstractAnimation
@example
var basicAnimationObj = new nds.graphics.Animagik.BasicAnimation();
**/

    animagikPkg.BasicAnimation = function()
    {
        this._animationType         = animagikPkg._ANIMATION_TYPE_BASIC;
        this._animationJsObj        = animagikPkg._createAnimation(this._animationType);
        this._animationJsObj.parent = this;
    };

    animagikPkg.BasicAnimation.prototype = new animagikPkg._AbstractAnimation();

/**
This method is used to configure the given effect list with basic animation object.
@method configure
@param {Object} effectConfig
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = basicAnimationObj.configure(effectConfig);
**/

    animagikPkg.BasicAnimation.prototype.configure = function(effectConfig)
    {
        return this._animationJsObj._configEffect(effectConfig);
    };

/**
This method is used to reconfigure the given effect list with basic animation object.
@method reconfigure
@param {Object} effectConfig
@param {Boolean} startFromCurFrame It decides whether to consider the current frame configuration as start configuration or not
<br> true: animagik will acquire the current frame attributes as start to achieve seamless transition
<br> false: take the configuration from the given animation configuration
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = basicAnimationObj.reconfigure(effectConfig, false);
**/

    animagikPkg.BasicAnimation.prototype.reconfigure = function(effectConfig, startFromCurFrame)
    {
        return this._animationJsObj._reconfigEffect(effectConfig, startFromCurFrame);
    };

/**
On animation destroy, if lastFrameCache is set, then the last frame of animation is copied to the specified canvas.
@method setLastFrameCacheCanvas
@param {Object} source The canvas, where the last frame of animation has to be cached.
<br>This canvas should be created by application with the required dimension (dimension of the expected last frame).
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = basicAnimationObj.setLastFrameCacheCanvas(posterImgSource);
**/

    animagikPkg.BasicAnimation.prototype.setLastFrameCacheCanvas = function(source)
    {
        return this._animationJsObj._setLastFrameCacheCanvas(source);
    };
    /*}}}*/


    /*{{{ DelayedAnimation class */

/**
Delayed animation will be started after the start delay. This animation would be useful, when required to introduce a subtle delay between animation container sequences.
@class nds.graphics.Animagik.DelayedAnimation
@constructor
@extends _AbstractAnimation
@example
var delayedAnimationObj = new nds.graphics.Animagik.DelayedAnimation();
**/

    animagikPkg.DelayedAnimation = function()
    {
        this._animationType         = animagikPkg._ANIMATION_TYPE_DELAYED;
        this._animationJsObj        = animagikPkg._createAnimation(this._animationType);
        this._animationJsObj.parent = this;
    };

    animagikPkg.DelayedAnimation.prototype = new animagikPkg._AbstractAnimation();

/**
This method is used to configure the delay for the given container animation / basic animation object.
@method configure
@param {Object} animationObj
@param {Integer} delayInMs
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = delayedAnimationObj.configure(basicAnimationObj, 5000);
**/

    animagikPkg.DelayedAnimation.prototype.configure = function(animationObj, delayInMs)
    {
        return this._animationJsObj._configDelay(animationObj._getAnimationNatRef(), delayInMs);
    };

/**
This method is used to reconfigure the delay for the already associated container animation / basic animation object.
@method reconfigure
@param {Integer} delayInMs
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = delayedAnimationObj.reconfigure(5000);
**/

    animagikPkg.DelayedAnimation.prototype.reconfigure = function(delayInMs)
    {
        return this._animationJsObj._reconfigDelay(delayInMs);
    };
    /*}}}*/


    /*{{{ LoopAnimation class */

/**
This class is used to achieve loop animation, based on the count configured by application.
@class nds.graphics.Animagik.LoopAnimation
@constructor
@extends _AbstractAnimation
@example
var loopAnimationObj = new nds.graphics.Animagik.LoopAnimation();
**/

    animagikPkg.LoopAnimation = function()
    {
        this._animationType         = animagikPkg._ANIMATION_TYPE_LOOP;
        this._animationJsObj        = animagikPkg._createAnimation(this._animationType);
        this._animationJsObj.parent = this;
    };

    animagikPkg.LoopAnimation.prototype = new animagikPkg._AbstractAnimation();

/**
This method is used to configure the loop count for the given container animation / basic animation object.
@method configure
@param {Object} animationObj
@param {Integer} loopCount
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = loopAnimationObj.configure(basicAnimationObj, 10);
**/

    animagikPkg.LoopAnimation.prototype.configure = function(animationObj, loopCount)
    {
        return this._animationJsObj._configLoop(animationObj._getAnimationNatRef(), loopCount);
    };
    /*}}}*/


    /*{{{ _GroupAnimation class */
    animagikPkg._GroupAnimation = function(animationType)
    {
        this._animationType = animationType;
    };

    animagikPkg._GroupAnimation.prototype = new animagikPkg._AbstractAnimation();

    animagikPkg._GroupAnimation.prototype.add = function(animationJsObj)
    {
        return this._animationJsObj._add(this._animationType, animationJsObj._getAnimationNatRef());
    };

    animagikPkg._GroupAnimation.prototype.remove = function(animationJsObj)
    {
        return this._animationJsObj._remove(this._animationType, animationJsObj._getAnimationNatRef());
    };
    /*}}}*/


    /*{{{ SequentialAnimation class */

/**
Sequential animation is a container for other animations.
Application can combine another container animations / basic animations & construct a complex animation tree.
The first animation in the container is started first and when it finishes, the next animation is started and so on.
The container finishes when the last animation has finished. When destroy() is called for sequential animation object,
its application responsibility to destroy immediately all the associated container animations / basic animations.
@class nds.graphics.Animagik.SequentialAnimation
@constructor
@extends _AbstractAnimation
@example
var sequentialAnimationObj = new nds.graphics.Animagik.SequentialAnimation();
**/

    animagikPkg.SequentialAnimation = function()
    {
        this._animationType         = animagikPkg._ANIMATION_TYPE_SEQUENTIAL;
        this._animationJsObj        = animagikPkg._createAnimation(this._animationType);
        this._animationJsObj.parent = this;
    };

/**
This method is used to add a container animation / basic animation object to sequential animation container.
@method add
@param {Object} animationObj
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = sequentialAnimationObj.add(basicAnimationObj);
**/

/**
This method is used to remove a container animation / basic animation object from sequential animation container.
@method remove
@param {Object} animationObj
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = sequentialAnimationObj.remove(basicAnimationObj);
**/

    animagikPkg.SequentialAnimation.prototype = new animagikPkg._GroupAnimation(this._animationType);
    /*}}}*/


    /*{{{ ParallelAnimation class */

/**
Parallel animation is a container for other animations.
Application can combine another container animations / basic animations & construct a complex animation tree.
The animations are all started at the same time, and run in parallel. This container finishes when the longest lasting animation has finished.
When destroy() is called for parallel animation object,
its application responsibility to destroy immediately all the associated container animations / basic animations.
@class nds.graphics.Animagik.ParallelAnimation
@constructor
@extends _AbstractAnimation
@example
var parallelAnimationObj = new nds.graphics.Animagik.ParallelAnimation();
**/

    animagikPkg.ParallelAnimation = function()
    {
        this._animationType         = animagikPkg._ANIMATION_TYPE_PARALLEL;
        this._animationJsObj        = animagikPkg._createAnimation(this._animationType);
        this._animationJsObj.parent = this;
    };

/**
This method is used to add a container animation / basic animation object to parallel animation container.
@method add
@param {Object} animationObj
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = parallelAnimationObj.add(basicAnimationObj);<br>
status = parallelAnimationObj.add(sequentialAnimationObj);
**/

/**
This method is used to remove a container animation / basic animation object from parallel animation container.
@method remove
@param {Object} animationObj
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = parallelAnimationObj.remove(basicAnimationObj);
**/

    animagikPkg.ParallelAnimation.prototype = new animagikPkg._GroupAnimation(this._animationType);
    /*}}}*/


    /*{{{ Animator class */

/**
Animator is just like a player. Appplication can associate any animation object to animator.
This class is providing interface to application to achieve animagik player functionalities.
@class nds.graphics.Animagik.Animator
@constructor
@param {Object} animationObj Animation object could be basic / delayed / loop / sequential / parallel
@example
var animatorObj = new nds.graphics.Animagik.Animator(basicAnimationObj);
**/

    animagikPkg.Animator = function(animationJsObj)
    {
        this._animatorNdcObj = animagikPkg._createAnimator(animationJsObj._getAnimationNatRef());

        if (undefined != this._animatorNdcObj)
        {
            this._animationJsObj = animationJsObj;
        }
        else
        {
            this._animationJsObj = undefined;
        }
    };

/**
This method is used to return the animation object which is associated with animator.
@method getAnimationObj
@return {Object | undefined} Object: associated animation object
<br> undefined: animator is not associated with any animation object
@example
var animationObj;<br>
animationObj = animatorObj.getAnimationObj();
**/

    animagikPkg.Animator.prototype.getAnimationObj = function()
    {
        return this._animationJsObj;
    };

/**
This method is used to start the animation.
Once animation is started, application will be notified through registered animation state change listener.
@method start
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = animatorObj.start();
**/

    animagikPkg.Animator.prototype.start = function()
    {
        return this._animatorNdcObj.start();
    };

/**
This method is used to restart the animation, if its already started. Application shouldn't use this method to start the animation.
Once animation is restarted, application will be notified through registered animation state change listener.
@method restart
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = animatorObj.restart();
**/

    animagikPkg.Animator.prototype.restart = function()
    {
        return this._animatorNdcObj.restart();
    };

/**
This method is used to pause the animation. Application will be notified through registered animation state change listener.
@method pause
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = animatorObj.pause();
**/

    animagikPkg.Animator.prototype.pause = function()
    {
        return this._animatorNdcObj.pause();
    };

/**
This method is used to resume the animation. Application will be notified through registered animation state change listener.
@method resume
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = animatorObj.resume();
**/

    animagikPkg.Animator.prototype.resume = function()
    {
        return this._animatorNdcObj.resume();
    };

/**
This method is used to stop the animation. Application will be notified through registered animation state change listener.
@method stop
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = animatorObj.stop();
**/

    animagikPkg.Animator.prototype.stop = function()
    {
        return this._animatorNdcObj.stop();
    };

/**
This method is used to show the animation, if its in hide state.
@method show
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = animatorObj.show();
**/

    animagikPkg.Animator.prototype.show = function()
    {
        return this._animatorNdcObj.show();
    };

/**
This method is used to hide the animation.
@method hide
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = animatorObj.hide();
**/

    animagikPkg.Animator.prototype.hide = function()
    {
        return this._animatorNdcObj.hide();
    };

/**
This method is used to reverse all its associated animation object.
@method reverse
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = animatorObj.reverse();
**/

    animagikPkg.Animator.prototype.reverse = function()
    {
        return this._animatorNdcObj.reverse();
    };

/**
This method is used to apply the transition effect to all its associated animation object.
@method transitionEffect
@param {Integer} duration
@param {Object} effect Currently it support only FadeEffect
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = animatorObj.transitionEffect(1000, new nds.graphics.Animagik.FadeEffect(255, 0));
**/

    animagikPkg.Animator.prototype.transitionEffect = function(duration, effect)
    {
        if ((undefined != effect) && (null != effect)
            && (animagikPkg._EFFECT_TYPE_FADE == effect._effectType))
        {
            return this._animatorNdcObj.transitionEffect(duration, effect.startAlpha, effect.endAlpha);
        }

        _ndsAlert("Animagik.js> transitionEffect: Invalid arg(s)");
        return -1;
    };

/**
This method is used to displays the initial frame of all its associated animation object.
@method displayInitialFrame
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = animatorObj.displayInitialFrame();
**/

    animagikPkg.Animator.prototype.displayInitialFrame = function()
    {
        return this._animatorNdcObj.displayInitialFrame();
    };

/**
This method is used to destroy the animator object.
After calling this, application shouldn't use the associated animation object methods except destroy() for animation.
@method destroy
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = animatorObj.destroy();
**/

    animagikPkg.Animator.prototype.destroy = function()
    {
        var nfpStatus = -1;

        if (0 == (nfpStatus = this._animatorNdcObj.destroyAnimator()))
        {
            this._animatorNdcObj = undefined;
            this._animationJsObj = undefined;
        }

        return nfpStatus;
    };
    /*}}}*/

    _ndsImportCallback("nds.graphics.*", "nds.graphics.Animagik", 0);
}
else
{
    _ndsImportCallback("nds.graphics.*", "nds.graphics.Animagik", -1);
}


