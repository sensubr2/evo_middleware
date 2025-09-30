function loadXMLDoc(dname)
{
	var xmlDoc;
	if (window.XMLHttpRequest)
	{
		xmlDoc=new window.XMLHttpRequest();
		xmlDoc.open("GET",dname,false);
		xmlDoc.send("");
		return xmlDoc.responseXML;
	}
	// IE 5 and IE 6
	else if (ActiveXObject("Microsoft.XMLDOM"))
	{
		xmlDoc=new ActiveXObject("Microsoft.XMLDOM");
		xmlDoc.async=false;
		xmlDoc.load(dname);
		return xmlDoc;
	}
	alert("Error loading document");
	return null;
}
function readXmlToString(strFileName)
{
	var xmlDoc=loadXMLDoc(strFileName);
	alert(xmlDoc);
	var serializer = new XMLSerializer();
	var xml = serializer.serializeToString(xmlDoc);
	alert(xml);
	return xml;
}