

function switchMenu(obj) {
var el = document.getElementById(obj);
if ( el.style.display != 'none' ) {
el.style.display = 'none';
}
else {
el.style.display = '';
}
}



 function openCloseScript(scriptPosition, position)
      {

      var oElem = document.getElementById("script_" + scriptPosition + "_" + position);
      if(oElem.style.display == "none")
      oElem.style.display = "block";
      else
      oElem.style.display = "none";
      }

      function Total_statistics (total_tests, total_per_result)
      {
      return total_per_result/total_tests*100;

      }

 function openClose2(scriptPosition, position)
      {

      var oElem = document.getElementById("kobi_" + scriptPosition + "_" + position);
      if(oElem.style.display == "none")
      oElem.style.display = "block";
      else
      oElem.style.display = "none";
      }

 function openCloseStep(Test_setPosition, Script_position,StepPosition)
      {

      var oElem = document.getElementById("step_" + Test_setPosition + "_" + Script_position+ "_" + StepPosition);
      if(oElem.style.display == "block")
      oElem.style.display = "none";
      else
      oElem.style.display = "block";
      }


   