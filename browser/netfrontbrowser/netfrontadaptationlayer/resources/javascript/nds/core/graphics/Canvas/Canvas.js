
/**
@module graphics
**/

/**
Canvas is a graphics context that can be used for primitive 2D drawing as well as for decoding an image.
This class is providing interface to application like canvas creation, canvas copy, line, rectangle, font selection & text drawing etc.,
@class nds.graphics.Canvas
@example
var canvasIns = nds.graphics.Canvas();
**/

if ((undefined != nds.graphics) && (undefined === nds.graphics.Canvas))
{
    nds.graphics.Canvas = function()
    {
        var pluginIns = {};

        pluginIns.theObject = document.getElementById('__$NDS$_Canvas');

        try
        {
            if (undefined == pluginIns.theObject)
            {
                pluginIns.theObject    = document.createElement('object');
                pluginIns.theObject.id = '__$NDS$_Canvas';

                pluginIns.theObject.setAttribute('type', 'application/NDS-JS-EXT-Canvas');
                pluginIns.theObject.setAttribute('width', '0');
                pluginIns.theObject.setAttribute('height', '0');
                pluginIns.theObject.setAttribute('onStateChange', 'nds.graphics.Canvas._onStateChangeHandler();');

                document.body.appendChild(pluginIns.theObject);
            }
        }
        catch(e)
        {
            _ndsAlert("Canvas.js> object creation failed, exception[" + e + "]");

            _ndsImportCallback("nds.graphics.*", "nds.graphics.Canvas", -1);
        }


/**
Canvas object is successfully created based on given width & height.
@property CANVAS_STATE_OK
@type {Integer}
@default 0
@final
**/

        pluginIns.CANVAS_STATE_OK                 = 0;

/**
Canvas object is successfully created based on given image url. Size of the canvas is same as image resolution.
@property CANVAS_STATE_IMAGE_ACQUIRED
@type {Integer}
@default 1
@final
**/

        pluginIns.CANVAS_STATE_IMAGE_ACQUIRED     = 1;

/**
Canvas object is not ready to use. Not able to acquire the given image url.
@property CANVAS_STATE_IMAGE_NOT_ACQUIRED
@type {Integer}
@default 2
@final
**/

        pluginIns.CANVAS_STATE_IMAGE_NOT_ACQUIRED = 2;

/**
Canvas object is not ready to use. Acquiring the given image url in async mode. Application will be notified once it's completed.
@property CANVAS_STATE_PROGRESS
@type {Integer}
@default 3
@final
**/

        pluginIns.CANVAS_STATE_PROGRESS           = 3;

/**
Canvas object is not ready to use. Creation of canvas is failed with lack of memory.
@property CANVAS_STATE_NO_MEMORY
@type {Integer}
@default 4
@final
**/

        pluginIns.CANVAS_STATE_NO_MEMORY          = 4;

/**
Canvas object is not ready to use. Reason could be failure file operation / graphics component is not able to create canvas at the moment.
@property CANVAS_STATE_ERROR
@type {Integer}
@default 5
@final
**/

        pluginIns.CANVAS_STATE_ERROR              = 5;

        pluginIns._stateChangeHandler = null;
        pluginIns._canvasJsObjArray   = new Array();

/**
By using this method, application can register / deregister the canvas state change listener.
There will be only one listener for all the canvas objects.
Registered callback function will be called, for both successful & failure operation.
@method registerStateChangeHandler
@param {Function | null} <onCanvasStateListener> Function: Reference to an application function to be called when the Canvas state changes.  The listener when invoked will be provided with the Canvas instance that had undergone a state change, application can use that instance to query the state or invoke drawing operations on it.
<br> null: Registering null suggest that application is not interested to receive the status of the canvas objects.
@example
canvasIns.registerStateChangeHandler(onCanvasStateListener);
**/

/**
This method is used to identify the status of canvas object.
Once the callback is received by application, based on canvas state, application can start use the canvas object specific properties & methods.
@event <onCanvasStateListener>
@param {Object} canvasObj
@example
function onCanvasStateListener(canvasObj) {}
**/

        pluginIns.registerStateChangeHandler = function(handler)
        {
            pluginIns._stateChangeHandler = handler;
        };

        pluginIns._onStateChangeHandler = function()
        {
            var canvasNdcObj = null,
                objIndex     = 0,
                objArraySize = 0;

            _ndsAlert("Canvas.js> _onStateChangeHandler: start");

            if ((undefined != pluginIns._stateChangeHandler) && (null != pluginIns._stateChangeHandler))
            {
                _ndsAlert("Canvas.js> _onStateChangeHandler: handler registered");

                while (undefined != (canvasNdcObj = pluginIns.theObject.getNextCbCanvasNdcObj()))
                {
                    objArraySize = pluginIns._canvasJsObjArray.length;

                    _ndsAlert("Canvas.js> _onStateChangeHandler: canvasNdcObj[" + canvasNdcObj + "] objArraySize[" + objArraySize + "]");

                    for (objIndex = 0; objIndex < objArraySize; ++objIndex)
                    {
                        if (canvasNdcObj == pluginIns._canvasJsObjArray[objIndex].canvasNdcObj)
                        {
                            pluginIns._stateChangeHandler(pluginIns._canvasJsObjArray[objIndex]);
                            break;
                        }
                    }
                }
            }
            else
            {
                _ndsAlert("Canvas.js> _onStateChangeHandler: handler not registered");
            }

            pluginIns.theObject.enableEventPost();
        };

/**
This method is used to create canvas object, either based on given imageUrl (or) width & height.
If imageUrl is not null, then canvas will be created based on given image resolution. Also the image will be copied into canvas.
Else empty canvas will be created based on given width & height.
@method createCanvas
@param {String | null} imageUrl
@param {Integer} width
@param {Integer} height
@return {Object | undefined} Object: canvas object creation success
<br> undefined: canvas object creation failed. Failure case there won't be state change callback notification for application.
@example
var canvasObj;<br>
canvasObj = canvasIns.createCanvas("http://10.201.234.201/menuBgImage.png", 0, 0);<br>
canvasObj = canvasIns.createCanvas("posterNavigation/posterImage.png", 0, 0);<br>
canvasObj = canvasIns.createCanvas(null, 400, 300);
**/

        pluginIns.createCanvas = function(imageUrl, width, height)
        {
            var canvasJsObj = null;

            if (undefined == imageUrl)
            {
                imageUrl = null;
            }

            canvasJsObj = new CanvasObjClass(imageUrl, width, height);

            if ((undefined != canvasJsObj) && (null != canvasJsObj))
            {
                pluginIns._canvasJsObjArray.push(canvasJsObj);
            }

            return canvasJsObj;
        };


    /*******************************************************************************
                            Canvas object specific methods
    *******************************************************************************/

        CanvasObjClass = function(imageUrl, width, height)
        {
            this.canvasNdcObj = pluginIns.theObject.createCanvas(imageUrl, width, height);
        };

        CanvasObjClass.prototype._getCanvasNatRef = function()
        {
            return this.canvasNdcObj.getCanvasNatRef();
        };

/**
This method is used to get the state of canvas object.
@method getCanvasState
@return {Integer} canvasState (refer canvas properties starting with 'CANVAS_STATE_')
@example
var canvasState;<br>
canvasState = canvasObj.getCanvasState();
**/

        CanvasObjClass.prototype.getCanvasState = function()
        {
            return this.canvasNdcObj.getCanvasState();
        };

/**
This method is used to copy one canvas data to another canvas object with given alpha.
@method blit
@param {Object} srcCanvasObj
@param {Object} inputRect
@param {Object} outputRect
@param {Integer} alpha range from 0 to 255
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = canvasObj.blit(posterImgSrc, posterRect, 100);
**/

        CanvasObjClass.prototype.blit = function(srcCanvasObj, inputRect, outputRect, alpha)
        {
            if ((undefined != srcCanvasObj) && (null != srcCanvasObj)
                && (undefined != inputRect) && (null != inputRect)
                && (undefined != outputRect) && (null != outputRect))
            {
                return this.canvasNdcObj.blit(srcCanvasObj._getCanvasNatRef(),
                    inputRect.x, inputRect.y, inputRect.width, inputRect.height,
                    outputRect.x, outputRect.y, outputRect.width, outputRect.height, alpha);
            }

            _ndsAlert("Canvas.js> blit: Invalid arg(s)");
            return -1;
        };

/**
This method is used to set the color for line / rectangle / text drawings.
@method setColor
@param {Object} color
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = canvasObj.setColor(rectColor);
**/

        CanvasObjClass.prototype.setColor = function(color)
        {
            if ((undefined != color) && (null != color))
            {
                return this.canvasNdcObj.setColor(color.a, color.r, color.g, color.b);
            }

            _ndsAlert("Canvas.js> setColor: Invalid arg(s)");
            return -1;
        };

/**
This method is used to fill the canvas data based on given rect & the color mentioned in setColor() method.
@method fillRect
@param {Object} rect
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = canvasObj.fillRect(posterRect);
**/

        CanvasObjClass.prototype.fillRect = function(rect)
        {
            if ((undefined != rect) && (null != rect))
            {
                return this.canvasNdcObj.fillRect(rect.x, rect.y, rect.width, rect.height);
            }

            _ndsAlert("Canvas.js> fillRect: Invalid arg(s)");
            return -1;
        };

/**
This method is used to clear the canvas data based on given rect with transparent color.
@method clearRect
@param {Object} rect
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = canvasObj.clearRect(posterRect);
**/

        CanvasObjClass.prototype.clearRect = function(rect)
        {
            if ((undefined != rect) && (null != rect))
            {
                return this.canvasNdcObj.clearRect(rect.x, rect.y, rect.width, rect.height);
            }

            _ndsAlert("Canvas.js> clearRect: Invalid arg(s)");
            return -1;
        };

/**
This method is used to draw the line in canvas, based on the color mentioned in setColor() method.
@method drawLine
@param {Object} startPos
@param {Object} endPos
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = canvasObj.drawLine(startPos, endPos);
**/

        CanvasObjClass.prototype.drawLine = function(startPos, endPos)
        {
            if ((undefined != startPos) && (null != startPos) && (undefined != endPos) && (null != endPos))
            {
                return this.canvasNdcObj.drawLine(startPos.x, startPos.y, endPos.x, endPos.y);
            }

            _ndsAlert("Canvas.js> drawLine: Invalid arg(s)");
            return -1;
        };

/**
This method is used to select & prepare the font based on given font object.
@method setFont
@param {Object} font
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = canvasObj.setFont(new nds.graphics.Font("TBold", 32));
**/

        CanvasObjClass.prototype.setFont = function(font)
        {
            if ((undefined != font) && (null != font) && (null != font.fontName))
            {
                return this.canvasNdcObj.setFont(font.fontName, font.fontSize);
            }

            _ndsAlert("Canvas.js> setFont: invalid arg(s)");
            return -1;
        };

/**
This method is used to set the background color for text drawing.
@method setFontBgColor
@param {Object} color
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = canvasObj.setFontBgColor(bgColor);
**/

        CanvasObjClass.prototype.setFontBgColor = function(color)
        {
            if ((undefined != color) && (null != color))
            {
                return this.canvasNdcObj.setFontBgColor(color.a, color.r, color.g, color.b);
            }

            _ndsAlert("Canvas.js> setFontBgColor: Invalid arg(s)");
            return -1;
        };

/**
This method is used to draw text in canvas, based on setColor(), setFontBgColor() & setFont() method.
@method drawText
@param {String} textStr
@param {Object} pos
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = canvasObj.drawText("NF: Animagik demo", textPos);
**/

        CanvasObjClass.prototype.drawText = function(textStr, pos)
        {
            if ((undefined != textStr) && (null != textStr)
                && (undefined != pos) && (null != pos))
            {
                return this.canvasNdcObj.drawText(textStr, pos.x, pos.y);
            }

            _ndsAlert("Canvas.js> drawText: Invalid arg(s)");
            return -1;
        };

/**
This method is used to destroy the canvas object.
@method destroy
@return {Integer} '0' for success & negative value for failure
@example
var status;<br>
status = canvasObj.destroy();
**/

        CanvasObjClass.prototype.destroy = function()
        {
            var objIndex     = pluginIns._canvasJsObjArray.indexOf(this),
                objArraySize = pluginIns._canvasJsObjArray.length,
                nfpStatus    = -1;

            if (0 == (nfpStatus = this.canvasNdcObj.destroyCanvas()))
            {
                if ((0 <= objIndex) && (objIndex < objArraySize))
                {
                    pluginIns._canvasJsObjArray.splice(1, objIndex);
                }

                this.canvasNdcObj = undefined;
            }
            else if (-2 == nfpStatus)
            {
                throw "Canvas is used by other module, not in destroyable state";
            }

            return nfpStatus;
        };

        return pluginIns;
    }();

    _ndsImportCallback("nds.graphics.*", "nds.graphics.Canvas", 0);
}
else
{
    _ndsImportCallback("nds.graphics.*", "nds.graphics.Canvas", -1);
}

