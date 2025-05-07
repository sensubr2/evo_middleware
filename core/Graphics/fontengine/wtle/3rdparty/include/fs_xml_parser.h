#ifndef FS_XML_PARSER_H
#define FS_XML_PARSER_H

#include "fs_port.h"
#include "fs_object.h"
#include "fs_xml_parser_private.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Public Interface.  */
FsXmlParser*  FS_XML_InitParser             (_DS_ FILECHAR* filePathName, FS_BYTE* memoryBuffer, FS_LONG bufferSize);
void          FS_XML_ExitParser             (_DS_ FsXmlParser*  xmlState);
void          FS_XML_StartTag               (FsXmlParser*  xmlState, FILECHAR* tagString, FS_LONG tagNum);
void          FS_XML_StartEndTag            (FsXmlParser*  xmlState, FILECHAR* tagString, FS_LONG tagStartNum, FS_LONG tagEndNum);

FS_BOOLEAN    FS_XML_GetNextTag             (FsXmlParser*  xmlState, FS_LONG* tagHandle);
FS_BOOLEAN    FS_XML_FormatError            (FsXmlParser*  xmlState);


FS_BOOLEAN    FS_XML_GetIntAttribute        (FsXmlParser*  xmlState, FILECHAR* attribute, FS_LONG*  outValue);
FS_BOOLEAN    FS_XML_GetFloatAttribute      (FsXmlParser*  xmlState, FILECHAR* attribute, double*    outValue);
FS_BOOLEAN    FS_XML_GetStringAttribute     (FsXmlParser*  xmlState, FILECHAR* attribute, FILECHAR* outValue, FS_LONG maxStringLength);
FS_BOOLEAN    FS_XML_GetContent             (FsXmlParser*  xmlState, FILECHAR* outValue,  FS_LONG maxStringLength);

/*
    Example Usage:
    This example is taken from the samples\XmlExample\XmlExample.sln visual studio
    windows console application that contains everything needed to run this example.

    The example loads the file "Map.xml" that contains:

    <Map>
      <State name="Massachusetts">
        <Town name="Andover" population="33201" latitude="42.39" longitude="71.08">
          <Place>Starbuck's Coffee</Place>
        </Town>
        <Town name="Bedford" population="13320" latitude="42.29" longitude="71.16">
          <Place>Bedford Town Hall</Place>
          <Place>Hanscom Airforce Base</Place>
        </Town>
        <Town name="Concord" population="17669" latitude="42.27" longitude="71.20">
          <Place>Sleepy Hollow Cemetery</Place>
          <Place>Concord Battle Ground</Place>
          <Place>Old North Bridge</Place>
        </Town>
      </State>
    </Map>

    The ExampleUsage() function below uses the FsXmlParser to populate
    classes representing the data:
    The Map class is a list of states.
    The State class has a name and a list of towns.
    The Town class has a name, population, lat, lon, and a list of places.
    The Place class simply has a name.

    On completion we print the data found on stdout.

#define BUFFER_SIZE 32

void ExampleUsage()
{
    FsXmlParser*   pXmlParser;

    Map            map;             
    State          currentState;
    Town           currentTown;
    Place          currentPlace;

    FILECHAR        stringBuffer[BUFFER_SIZE];
    double          doubleValue;
    FS_LONG         intValue;


    // Declare tag handles we are interested in:
    enum Tags { eMAP, eMAP_END, eSTATE, eSTATE_END, eTOWN, eTOWN_END, ePLACE };

    pXmlParser = FS_XML_InitParser("Map.xml", NULL, NULL);

    if (pXmlParser)     
    {
        // Register our tags: 
        FS_XML_StartEndTag  (pXmlParser, "Map",   eMAP,     eMAP_END);
        FS_XML_StartEndTag  (pXmlParser, "State", eSTATE,   eSTATE_END);
        FS_XML_StartEndTag  (pXmlParser, "Town",  eTOWN,    eTOWN_END);
        FS_XML_StartTag     (pXmlParser, "Place", ePLACE);

        FS_LONG   currentTag;

        // Iterate over our tags.
        while (FS_XML_GetNextTag(pXmlParser, &currentTag))
        {
            switch (currentTag)
            {
                case eSTATE:
                    // Found a state tag add the name to currentState.
                    if (FS_XML_GetStringAttribute(pXmlParser, "name", stringBuffer, BUFFER_SIZE))
                    {
                        currentState.SetName(stringBuffer);
                    }
                break;

                case eSTATE_END:
                    // Nothing else for this state, so add to our map.
                    map.AddState(currentState);
                    // Reusing currentState object so clear it ready for next state's data.
                    currentState.Reset();
                break;

                case eTOWN:
                    // Found town node. Add attributes to current town object.
                    if (FS_XML_GetStringAttribute(pXmlParser, "name", stringBuffer, BUFFER_SIZE))
                    {
                        currentTown.SetName(stringBuffer);
                    }
                    if (FS_XML_GetIntAttribute(pXmlParser, "population", &intValue))
                    {
                        currentTown.SetPopulation(intValue);
                    }
                    if (FS_XML_GetFloatAttribute(pXmlParser, "latitude", &doubleValue))
                    {
                        currentTown.SetLatitude((float)doubleValue);
                    }
                    if (FS_XML_GetFloatAttribute(pXmlParser, "longitude", &doubleValue))
                    {
                        currentTown.SetLongitude((float)doubleValue);
                    }
                break;

                case eTOWN_END:
                    // Done with this town. Add to State object.
                    currentState.AddTown(currentTown);
                    // Reusing currentTown object so clear it ready for next town's data.
                    currentTown.Reset();
                break;

                case ePLACE:
                    // Found place tag. Add the content to the current town.
                    if (FS_XML_GetContent(pXmlParser, stringBuffer, BUFFER_SIZE))
                    {
                        currentPlace.SetName(stringBuffer);
                        currentTown.AddPlace(currentPlace);
                    }
                break;

                case eMAP_END:
                    // We're done, print out what we found.
                    map.Print();
                break;

            }
        }
        if (FS_XML_FormatError(pXmlParser))
        {
            printf("Error xml format error.\n");
        }
        FS_XML_ExitParser(pXmlParser);
    }
    else
    {
        printf("File not found: Map.xml");
    }
}
*/

#ifdef __cplusplus
}
#endif

#endif
