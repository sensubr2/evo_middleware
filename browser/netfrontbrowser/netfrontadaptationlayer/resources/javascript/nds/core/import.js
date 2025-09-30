
/**
Application should use import module to import js packages which is having prefix "nds."
@module import
@example
script type="text/javascript" src="file:/NDS_EXT/import.js" /script
**/

/**
@class import 
**/

var nds              = undefined,
    _pkgCount        = 0,
    _pkgName         = new Array(),
    _pkgStateHandler = new Array();

if (undefined === nds)
{
    nds = {};

    if (undefined === nds.graphics)
    {
        nds.graphics = {};
    }

    function _ndsAlert(msg)
    {
        /*alert(msg);*/
    }

    /**
    This method is used to import js packages. Also application shall register callback for each js package inclusion.
    Registered callback function will be called, once js package is imported to application.
    @method ndsImport
    @param {String} jsPackageName
    @param {Function | null} <onPkgStateListener> Function: Application shall use imported js package properties & methods, after getting this callback
    <br> null: application is not interested to receive the status of the registered js package
    @example
    ndsImport("nds.graphics.*", onGraphicsPkgStateListener);
    **/

    /**
    This method is used to identify the status of imported js package.
    Once the callback is received by application with state '0', then application is ready to use the properties & methods belongs to that js.
    @event <onPkgStateListener>
    @param {String} jsPackageName
    @param {Integer} state status of the js package <br> Possible values: '0' for success & '-1' for failure
    @example
    function onGraphicsPkgStateListener(jsPackageName, state) {}
    **/

    function ndsImport(packageName, stateHandler)
    {
        _pkgName[_pkgCount]         = packageName;
        _pkgStateHandler[_pkgCount] = stateHandler;

        ++_pkgCount;

        if ("nds.graphics.*" === packageName)
        {
            document.write("<script src='file:/NDS_EXT/graphics.js' type='text/javascript'> </script>");
            document.write("<script src='file:/NDS_EXT/Canvas.js' type='text/javascript'> </script>");
            document.write("<script src='file:/NDS_EXT/Animagik.js' type='text/javascript'> </script>");
        }
    }

    function _ndsImportCallback(packageName, className, state)
    {
        _ndsAlert("import.js> _ndsImportCallback: packageName[" + packageName
            + "] className[" + className + "] state[" + state + "]");

        var pkgCount = 0;

        for (; pkgCount < _pkgCount; ++pkgCount)
        {
            if (packageName === _pkgName[pkgCount])
            {
                if ("nds.graphics.*" === packageName)
                {
                    if (0 != state)
                    {
                        _pkgStateHandler[pkgCount](className, state);
                        break;
                    }
                    else if ("nds.graphics.Animagik" === className)
                    {
                        _pkgStateHandler[pkgCount](packageName, state);
                        break;
                    }
                }
            }
        }
    }
}

