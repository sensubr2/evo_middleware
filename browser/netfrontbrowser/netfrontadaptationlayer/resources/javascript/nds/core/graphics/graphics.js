
if ((undefined != nds.graphics) && (undefined === nds.graphics.Color))
{
    /**
    This module provides helper classes for graphics operations like color, rectangle, and position.
    @module graphics
    **/

    /**
    This class is used to provide the object for ARGB color.
    Default values will apply for empty constructor & the number of args passed to constructor is not matched with expectation.
    @class nds.graphics.Color
    @constructor
    @param {Integer} a alpha: range from 0 to 255 (default: 0)
    @param {Integer} r red: range from 0 to 255 (default: 0)
    @param {Integer} g green: range from 0 to 255 (default: 0)
    @param {Integer} b blue: range from 0 to 255 (default: 0)
    @example
    var rectColor = new nds.graphics.Color(255, 100, 100, 100);<br>
    var rectColor = new nds.graphics.Color();
    **/

    nds.graphics.Color = function(a, r, g, b)
    {
        if (4 == arguments.length)
        {
            this.a = a;
            this.r = r;
            this.g = g;
            this.b = b;
        }
        else
        {
            this.a = 0;
            this.r = 0;
            this.g = 0;
            this.b = 0;
        }
    };

    /**
    This class is used to provide the object for x & y coordinates.
    Default values will apply for empty constructor & the number of args passed to constructor is not matched with expectation.
    @class nds.graphics.Position
    @constructor
    @param {Integer} x (default: 0)
    @param {Integer} y (default: 0)
    @example
    var textPos = new nds.graphics.Position(350, 200);<br>
    var textPos = new nds.graphics.Position();
    **/

    nds.graphics.Position = function(x, y)
    {
        if (2 == arguments.length)
        {
            this.x = x;
            this.y = y;
        }
        else
        {
            this.x = 0;
            this.y = 0;
        }
    };

    /**
    This class is used to provide the object for rectangular coordinate.
    Default values will apply for empty constructor & the number of args passed to constructor is not matched with expectation.
    @class nds.graphics.Rect
    @constructor
    @param {Integer} x (default: 0)
    @param {Integer} y (default: 0)
    @param {Integer} width (default: 0)
    @param {Integer} height (default: 0)
    @example
    var posterRect = new nds.graphics.Rect(300, 150, 200, 300);<br>
    var posterRect = new nds.graphics.Rect();
    **/

    nds.graphics.Rect = function(x, y, width, height)
    {
        if (4 == arguments.length)
        {
            this.x      = x;
            this.y      = y;
            this.width  = width;
            this.height = height;
        }
        else
        {
            this.x      = 0;
            this.y      = 0;
            this.width  = 0;
            this.height = 0;
        }
    };

    /**
    This class is used to provide the object for font.
    Default values will apply for empty constructor & the number of args passed to constructor is not matched with expectation.
    @class nds.graphics.Font
    @constructor
    @param {String} fontName (default: null)
    @param {Integer} fontSize (default: 0)
    @example
    var fontObj = new nds.graphics.Font("TBold", 32);<br>
    var fontObj = new nds.graphics.Font();
    **/

    nds.graphics.Font = function(fontName, fontSize)
    {
        if (2 == arguments.length)
        {
            this.fontName = fontName;
            this.fontSize = fontSize;
        }
        else
        {
            this.fontName = null;
            this.fontSize = 0;
        }
    };

    _ndsImportCallback("nds.graphics.*", "nds.graphics", 0);
}
else
{
    _ndsImportCallback("nds.graphics.*", "nds.graphics", -1);
}

