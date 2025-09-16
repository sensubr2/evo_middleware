using System.Text;
using System.Collections.Generic;
using System.Xml;

public class TasksSoapUpdateRequest
{
    List<ListItem> m_updatedItems;
    List<ListItem> m_newItems;

    public TasksSoapUpdateRequest()
    {
        m_updatedItems = new List<ListItem>();
        m_newItems = new List<ListItem>();
    }

    public void UpdateTask(ListItem item)
    {
        m_updatedItems.Add(item);
    }

    public void CreateTask(ListItem item)
    {
        m_newItems.Add(item);
    }

    public XmlNode GenerateSoapXML()
    {
        XmlDocument xmlDoc = new System.Xml.XmlDocument();
        XmlElement batch = xmlDoc.CreateElement("Batch");
        StringBuilder builder = new StringBuilder();
        int counter = 1;
        
        batch.SetAttribute("OnError", "Continue");
        
        foreach (ListItem item in m_newItems)
        {
            AddSoapMethod(builder, counter++, item, true);
        }
        foreach (ListItem item in m_updatedItems)
        {
            AddSoapMethod(builder, counter++, item, false);
        }

        batch.InnerXml = builder.ToString();
        return batch;
    }

    private void AddSoapMethod(StringBuilder builder, int method_id, ListItem item, bool is_new)
    {
        builder.Append("<Method ID=\"" + method_id.ToString() + "\" Cmd=\"");
        if (is_new)
            builder.Append("New");
        else
            builder.Append("Update");
        builder.Append("\">");
        if (!is_new)
            builder.Append("<Field Name=\"ID\">" + item.ID.ToString() + "</Field>");
        builder.Append("<Field Name=\"Title\">" + item.Title + "</Field>");
        builder.Append("<Field Name=\"StartDate\">" + item.StartDate + "</Field>");
        builder.Append("<Field Name=\"DueDate\">" + item.DueDate+ "</Field>");
        builder.Append("<Field Name=\"WorkDays\">" + item.WorkDays + "</Field>");
        builder.Append("<Field Name=\"TitleAndAssignedTo\">" + item.TitleAndAssignedTo + "</Field>");        
        builder.Append("</Method>");
        builder.Replace("&", "&amp;");        
    }
}