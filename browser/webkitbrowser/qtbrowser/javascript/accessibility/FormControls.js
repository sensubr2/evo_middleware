document.addEventListener("focus",function(e) {
    var tagName = e.srcElement.tagName.toLowerCase();
    var inputType = tagName == "input" ? e.srcElement.type.toLowerCase() : "none";
    if (tagName == "select" || tagName == "a" || (tagName == "input" && (inputType == "radio" || inputType == "checkbox" || inputType == "submit" || inputType == "button"))) {
        var keydownHandler = function(e) {
            if (e.keyCode == 13) {
                var element = this;
                setTimeout(function(){
                var mouseEvent = document.createEvent("MouseEvents");
                mouseEvent.initMouseEvent("click", true, true, window);
                element.dispatchEvent(mouseEvent);
                if (tagName == "select") {
                    mouseEvent = document.createEvent("MouseEvents");
                    mouseEvent.initMouseEvent("mousedown", true, true, window);
                    element.dispatchEvent(mouseEvent);
                }

                },0);
                e.preventDefault();
            }
        };

        e.srcElement.addEventListener("keydown", keydownHandler);
        e.srcElement.addEventListener("blur", function(e) {
            this.removeEventListener("keydown", keydownHandler);
        });
    }
},
true);
