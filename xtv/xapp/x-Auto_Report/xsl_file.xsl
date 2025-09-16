

<?xml version='1.0' encoding='utf-8' ?>
<xsl:stylesheet xmlns:xsl="http://www.w3.org/1999/XSL/Transform"  version="1.0">
  <xsl:output method="html"/>
  

  <xsl:template match="/">

    <script>
 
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

  
      function openCloseStep(Test_setPosition, Script_position,StepPosition)
      {

      var oElem = document.getElementById("step_" + Test_setPosition + "_" + Script_position+ "_" + StepPosition);
      if(oElem.style.display == "block")
      oElem.style.display = "none";
      else
      oElem.style.display = "block";
      }



    </script>
    <img src="XTV.jpg" >  </img>
    <!--display title-->
    <span style="font-family: 'Tahoma';  font-weight: '600';font-size: '40'; " >
      <center>
        <xsl:text> X-Automation Report </xsl:text>
      </center>

    </span>

    <br/>
    <br/>



    <!--variable used for statistics -->


    <xsl:variable name="total_passed" 
    select=" count(Report/TestSet/Script[RESULT='Passed'])"></xsl:variable>


    <xsl:variable name="total_failed" 
     select=" count(Report/TestSet/Script[RESULT='Failed'])"></xsl:variable>


    <xsl:variable name="total_warning" 
      select=" count(Report/TestSet/Script[RESULT='Warning'])"></xsl:variable>

    <xsl:variable name="total_tests" 
        select=" count(Report/TestSet/Script)"></xsl:variable>
    

    <xsl:variable name="total_TestSet_With_TestSet_name" 
          select=" count(Report/TestSet/TestSet_Name)"></xsl:variable>


    <span style="font-family: 'Tahoma'; font-weight: '500' ;font-size: '16'">



      <span style="font-family: 'Tahoma';  font-weight: '800';font-size: '16'">
        <xsl:text>STB: 
      </xsl:text>
      </span>
      <xsl:value-of select="Report/StbName"/>

      <xsl:text xsl:space="preserve">&#160;&#160;&#160;&#160;</xsl:text>

      <span style="font-family: 'Tahoma';  font-weight: '800';font-size: '16'">

        <b><xsl:text>Tree Version: </xsl:text></b>
      </span>
      <xsl:value-of select="Report/TreeVersion"/>
      <xsl:text xsl:space="preserve">&#160;&#160;&#160;&#160;</xsl:text>

      <span style="font-family: 'Tahoma';  font-weight: '800';font-size: '16'">
        <xsl:text>XTV Version: 
      </xsl:text>
      </span>
      <xsl:value-of select="Report/XtvVersion"/>
      <xsl:text xsl:space="preserve">&#160;&#160;&#160;&#160;</xsl:text>

      <span style="font-family: 'Tahoma';  font-weight: '800';font-size: '16'">
        <xsl:text>XApp Version: 
      </xsl:text>
      </span>
      <xsl:value-of select="Report/XappVersion"/>



  <br/>
      <br/>

    </span>


    <!--display table with summary results-->

    <span style="font-family: 'Tahoma' " >
      
      <table border="2" >


        <!--table head-->
        <thead>
          <center>
            <tr>
              <xsl:if test = " $total_TestSet_With_TestSet_name != 0 ">
                <th style="width:2.2cm; height=1cm ; background-color: none ">
                  <span style="font-family: 'Tahoma';  font-weight: '650';font-size: '17';" >
                    Test Set
                  </span>
                </th>
              </xsl:if>
              <xsl:if test = " $total_TestSet_With_TestSet_name = 0 ">
                <th></th>
              </xsl:if>
              <th style="width:2.2cm; height=1cm;background-color: none ">
                <span style="font-family: 'Tahoma';  font-weight: '650';font-size: '17';" >
                  Total
                </span>
              </th>
              
              <th style="width:2.2cm;background-color: none">
                <span style="font-family: 'Tahoma';  font-weight: '650';font-size: '17';color:green; " >
                  Passed
                </span>
              </th>
              
              <th style="width:2.2cm;background-color: none">
                <span style="font-family: 'Tahoma';  font-weight: '650';font-size: '17';color:DarkSalmon; " >
                  Failed
                </span>
              </th>
              <th style="width:2.2cm;background-color: none">
                <span style="font-family: 'Tahoma';  font-weight: '650';font-size: '17';color:DarkKhaki; " >
                  Warning
                </span>
              </th>
             <th style="width:2.2cm;background-color: none">
                <span style="font-family: 'Tahoma';  font-weight: '650';font-size: '17'; " >
                  Crashed
                </span>
              </th>

            </tr>
          </center>

        </thead>

        <!--table body-->
        <tbody>

          <xsl:for-each select="Report/TestSet">

            <xsl:variable name="CheckTestSetName" select="boolean(TestSet_Name)"/>

            <!-- in case the scripts do not run from a test set-->
            <xsl:if test = " $total_TestSet_With_TestSet_name != 0 ">
              <th style="width:2.7cm;height=1cm">
                <center>
                  <span style="font-family: 'Tahoma';  font-weight: '520';font-size: '17'" >

                    <xsl:choose>
                      <xsl:when test="$CheckTestSetName">
                        <xsl:value-of select="TestSet_Name"/>
                      </xsl:when>
                      <xsl:otherwise>
                        None
                      </xsl:otherwise>
                    </xsl:choose>

                  </span>
                </center>
              </th>

            </xsl:if>


            <xsl:if test = "$total_TestSet_With_TestSet_name  = 0 ">
              <th style="height=1cm">  </th>

            </xsl:if>


            <td>

              <center>
                <span style="font-family: 'Tahoma';  font-weight: '520';font-size: '17'" >
                  <xsl:value-of select="count(Script)"/>
                </span>
              </center>

            </td>

            <xsl:variable name="total_scripts_per_Test_set" select=" count(Script)"></xsl:variable>


            <td>
              <center>
                <span style="font-family: 'Tahoma';  font-weight: '520';font-size: '17'" >
                  <xsl:value-of select="count(Script[RESULT='Passed'])"/>
                </span>
              </center>

              <xsl:variable name="total_passed_per_Test_set" select=" count(Script[RESULT='Passed'])"></xsl:variable>





            </td>


            <td>


              <center>
                <span style="font-family: 'Tahoma';  font-weight: '520';font-size: '17'" >
                  <xsl:value-of select="count(Script[RESULT='Failed'])"/>
                </span>
              </center>


            </td>

            <td>


              <center>
                <span style="font-family: 'Tahoma';  font-weight: '520';font-size: '17'" >
                  <xsl:value-of select="count(Script[RESULT='Warning'])"/>
                </span>
              </center>


            </td>

            <td>


              <center>
                <span style="font-family: 'Tahoma';  font-weight: '520';font-size: '17'" >
                  <xsl:value-of select="count(Script) - count(Script[RESULT='Passed']) - count(Script[RESULT='Failed']) - count(Script[RESULT='Warning'])"/>
                </span>
              </center>


            </td>

            <tr></tr>
          </xsl:for-each>
        </tbody>
          <tbody style ="background-color:Linen ">
        
          <xsl:if test = " $total_TestSet_With_TestSet_name != 0 ">

            <th style="width:2.7cm;height=1cm">
              <center>
                <span style="font-family: 'Tahoma';  font-weight: '520';font-size: '17'" >
                  Total
                </span>
              </center>
            </th>
            
            <td>
              <center>
                <span style="font-family: 'Tahoma';  font-weight: '520';font-size: '17'" >
                  <xsl:value-of select="$total_tests"/>
                </span>
              </center>
            </td>
            <td>
              <center>
                <span style="font-family: 'Tahoma';  font-weight: '520';font-size: '17'" >
                  <xsl:value-of select="$total_passed"/>
                </span>
              </center>
            </td>
            <td>
              <center>
                <span style="font-family: 'Tahoma';  font-weight: '520';font-size: '17'" >
                  <xsl:value-of select="$total_failed"/>
                </span>
              </center>
            </td>
            <td>
              <center>
                <span style="font-family: 'Tahoma';  font-weight: '520';font-size: '17'" >
                  <xsl:value-of select="$total_warning"/>
                </span>
              </center>
            </td>
            <td>
              <center>
                <span style="font-family: 'Tahoma';  font-weight: '520';font-size: '17'" >
                  <xsl:value-of select="$total_tests - $total_passed - $total_failed - $total_warning"/>
                </span>
              </center>
            </td>
            

          </xsl:if>


                </tbody>
      </table>
    </span>

    <br/>

    
   
     
    
    
    <hr/>
    <br/>
    <br/>




    <!-- display table with tests resuls for each testset -->
    <xsl:for-each select="Report/TestSet">
      
      <xsl:variable name="TestSet_position" select="position()"/>


      <table border="1" >
        <d2>
          <span style="font-family: 'Tahoma';  font-weight: '600';font-size: '20'">
            <u>
              Test Set: <xsl:value-of select="TestSet_Name"/>
            </u>
          </span>
        </d2>




        <!--table head-->
        <thead>
          <span style="font-family: 'Tahoma';  font-weight: '500';font-size: '14'">
          <tr>
            
              <th style="width:0.5cm ;font-family: 'Tahoma';  font-weight: '600';font-size: '14'">No.</th>
              <th style="width:17.5cm ;font-family: 'Tahoma';  font-weight: '600';font-size: '14'">Script Details</th>
              <th style="width:1cm ;font-family: 'Tahoma';  font-weight: '600';font-size: '14'">Link</th>
              <th style="width:1.8cm ;font-family: 'Tahoma';  font-weight: '600';font-size: '14'">Result</th>
            
          </tr></span>
        </thead>

     
       
       

        <xsl:for-each select="Script">
          
          <xsl:variable  name="Script_position" select="position()"/>
          <xsl:variable name="CheckResult" select="boolean(RESULT)"/>


          <!--define color to result-->
          <xsl:variable name="backcolor">
            <xsl:if test = "RESULT = 'Passed'">
              lightgreen
            </xsl:if>
            <xsl:if test = "RESULT = 'Failed'">
              DarkSalmon
            </xsl:if>
            <xsl:if test = "RESULT = 'Warning'">
              Khaki
            </xsl:if>

          </xsl:variable>
          
          <xsl:variable name="id" select="generate-id()"/>


          <!--table body-->

          <tbody style="background-color:{$backcolor}">

            <td>
              <b>
                <center>
                  <!--No.-->                 
                  <xsl:number value="position()" format="1" />
                </center>
              </b>

            </td>

            
            <!--switch script text-->
            <td>
              <a style="cursor:hand" onclick="switchMenu('{$id}');" title="Click to see log info">

                <!--display script name and time-->
                 <span style="font-family: 'Tahoma';  font-weight: '600';font-size: '20'; text-align: center;">
                  <xsl:value-of disable-output-escaping ="yes" select="ScriptID"/>
                </span>
                <br/>
                <span style="font-family: 'Tahoma';  font-weight: '400';font-size: '14'; text-align: center;">
                  <xsl:text> START TIME: </xsl:text>
                  <xsl:value-of disable-output-escaping ="yes" select="START_TIME"/>
                  <xsl:text xsl:space="preserve">&#160;&#160;&#160;&#160;&#160;&#160;&#160;&#160;&#160;&#160;&#160;&#160;&#160;</xsl:text>
                  <xsl:text> END TIME: </xsl:text>
                  <xsl:value-of disable-output-escaping ="yes" select="END_TIME"/>
                  <xsl:text xsl:space="preserve">&#160;&#160;&#160;&#160;</xsl:text>
                  <xsl:text>(STB TIME ) </xsl:text>
                
                </span>






              </a>
              <div style ="display:none" id='{$id}'>
                
                <p>
                  
                  <br/>
                  
                  <!--description switch text-->
                  
                  <a href="javascript:openCloseScript({$TestSet_position}, {position()})">
                    <span style="font-family: 'Tahoma';  font-weight: '400';font-size: '14'">
                      <xsl:text>DESCRIPTION</xsl:text>
                    </span>

                  </a>

                  <div class="switchgroup1" style="display:none;" id="script_{$TestSet_position}_{position()}">

                    <xsl:for-each select="DESC">
                      <xsl:value-of select="."/>
                    </xsl:for-each>
                    <br/>
                    <br/>

                  </div>
                  <br/>
                  <br/>

                  
                  <!--step switch text-->
                  <xsl:for-each select="STEP">

                    <a href="javascript:openCloseStep({$TestSet_position}, {$Script_position},{position()})">

                      <span style="font-family: 'Tahoma';  font-weight: '600';font-size: '16'">

                        <xsl:text>STEP  </xsl:text>
                        <xsl:value-of select="position()"/>
                        <xsl:text>: </xsl:text>
                        <xsl:value-of select="@name"/>
                        <br/>
                      </span>

                    </a>

                    <div class="switchgroup1" style="display:block;" id="step_{$TestSet_position}_{$Script_position}_{position()}">

                      <!--display errors and warnings from present step-->
                      <xsl:for-each select="LOG">

                        <xsl:choose>
                          <xsl:when test="@status = 'Error'">
                            <span style="font-family: 'Tahoma';  font-weight: '550';font-size: '15'">
                              <xsl:text>ERROR : </xsl:text>
                           </span>
                            <span style="font-family: 'Tahoma';  font-weight: '400';font-size: '14'">
                              <xsl:value-of select="."/>
                            </span>
                            <br/>

                          </xsl:when>


                          <xsl:when test="@status = 'Warning'">

                            <span style="font-family: 'Tahoma';  font-weight: '550';font-size: '15'">
                              <xsl:text>WARNING : </xsl:text>
                           </span>
                            <span style="font-family: 'Tahoma';  font-weight: '400';font-size: '14'">
                              <xsl:value-of select="."/>
                            </span>
                            <br/>

                          </xsl:when>

                        </xsl:choose>

                      </xsl:for-each>
                    </div>
                  </xsl:for-each>
                </p>
              </div>
            </td>

            <!--link to log-->
            <td>

             <a href="{k }">
                <center>LOG</center> </a>
            </td>



            <!--display script result-->
            <td>

              <span style="font-family: 'Tahoma';  font-weight: '600';font-size: '16'">
                <xsl:choose>
                  <xsl:when test="$CheckResult">
                    <xsl:value-of select= "RESULT"/>
                  </xsl:when>
                  <xsl:otherwise>
                    Crashed
                  </xsl:otherwise>
                </xsl:choose>
              </span>
            </td>

          </tbody>
        </xsl:for-each>

        <!--table with summary results per test set-->
        
        <table>

          <td colspan="3">

            <span style="font-family: 'Tahoma';  font-weight: '600';font-size: '13'">
              <b>
                Total:
                <xsl:value-of select="count(Script)"/>
                <xsl:text xsl:space="preserve">&#160;&#160;&#160;</xsl:text>
              </b>


              <b style="color:green">
                Passed: <xsl:value-of select="count(Script[RESULT='Passed'])"/>
                <xsl:text xsl:space="preserve">&#160;&#160;&#160;&#160;</xsl:text>
              </b>



              <b style="color:DarkSalmon ">
                Failed: <xsl:value-of select="count(Script[RESULT='Failed'])"/>
                <xsl:text xsl:space="preserve">&#160;&#160;&#160;&#160;</xsl:text>
              </b>



              <b style="color:DarkKhaki">
                Warning: <xsl:value-of select="count(Script[RESULT='Warning'])"/>
                <xsl:text xsl:space="preserve">&#160;&#160;&#160;&#160;</xsl:text>
              </b>

              <b>
                Crashed: <xsl:value-of select="count(Script) - count(Script[RESULT='Passed']) 
                                                           - count(Script[RESULT='Failed']) 
                                                           - count(Script[RESULT='Warning'])"/>
              </b>
            </span>
          </td>



        </table>
      </table>



      <br/>
      <br/>
    </xsl:for-each>
  </xsl:template>

</xsl:stylesheet>
