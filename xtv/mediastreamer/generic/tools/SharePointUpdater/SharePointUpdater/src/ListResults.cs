using System.Xml;
using System.Xml.Serialization;
using System;
using System.Collections;
using System.Collections.Generic;


#region "Generic List Classes, should not need to be changed"

[XmlRoot(ElementName = "listitems", Namespace = "http://schemas.microsoft.com/sharepoint/soap/")]
public class ListResults
{
    [XmlElement(ElementName = "data", Namespace = "urn:schemas-microsoft-com:rowset")]
    public ListData Data;
}


public class ListData
{
    public ListData()
    {
    }

    [XmlAttributeAttribute("ItemCount")]
    public int ItemCount;

    [XmlElement(ElementName = "row", Namespace = "#RowsetSchema")]
    public ListItem[] Items;

    public void FixGantt()
    {
        Hashtable hashtable = new Hashtable(ItemCount);
        Hashtable updatedHashtable = new Hashtable(ItemCount);
        foreach (ListItem item in Items)
        {
            hashtable.Add(item.ID, item);
        }

        foreach (ListItem item in Items)
        {
            UpdateItem(item, hashtable, updatedHashtable);
        }
    }

    private void UpdateItem(ListItem item, Hashtable hashtable, Hashtable updatedHashtable)
    {
        if (updatedHashtable.Contains(item.ID))
        {
            return;
        }
        else if (!item.HasPrecedingTask())
        {
            updatedHashtable.Add(item.ID, item);
            UpdateItemDetails(item);
        }
        else
        {
            ListItem precedingTask = (ListItem)hashtable[item.GetPrecedingTaskID()];

            if (precedingTask != null && precedingTask != item)
            {
                if (!updatedHashtable.Contains(item.GetPrecedingTaskID()))
                {
                    UpdateItem(precedingTask, hashtable, updatedHashtable);
                }

                DateTime date = ListItem.DateStringToDateTime(precedingTask.DueDate);
                date = date.AddDays(1);
                if (date.DayOfWeek > DayOfWeek.Thursday)
                {
                    date = date.AddDays(7 - ((int)date.DayOfWeek));
                }
                string newStartDate = ListItem.DateTimeToDateString(date);
                if (item.StartDate == null || !item.StartDate.Equals(newStartDate))
                {
                    item.StartDate = newStartDate;
                    item.WasUpdated = true;
                }
            }
            updatedHashtable.Add(item.ID, item);
            UpdateItemDetails(item);
        }
    }

    private void UpdateItemDetails(ListItem item)
    {
        UpdateItemCalculatedFields(item);
        UpdateItemWork(item);
    }

    private void UpdateItemCalculatedFields(ListItem item)
    {
        string titleAndAssignedTo = item.Title;
        if (item.AssignedTo != null)
        {
            titleAndAssignedTo += " (assigned to: " + item.GetAssignedName() + ")";
        }
        else
        {
            titleAndAssignedTo += " (not assigned)";
        }

        if (item.TitleAndAssignedTo == null || !item.TitleAndAssignedTo.Equals(titleAndAssignedTo))
        {
            item.TitleAndAssignedTo = titleAndAssignedTo;
            item.WasUpdated = true;
        }
    }

    private void UpdateItemWork(ListItem item)
    {
        if (item.StartDate != null)
        {
            if (item.IsEstimationByWorkDays)
            {
                if (item.WorkDays > 0 && item.StartDate != null)
                {
                    DateTime dueDate = ListItem.DateStringToDateTime(item.StartDate);
                    int grossWorkDays = (int)item.WorkDays - 1;
                    grossWorkDays += (grossWorkDays / 5) * 2;
                    if (((int)dueDate.DayOfWeek) + (((int)item.WorkDays - 1) % 5) > (int)DayOfWeek.Thursday)
                        grossWorkDays += 2;

                    dueDate = dueDate.AddDays(grossWorkDays);
                    string dueDateString = ListItem.DateTimeToDateString(dueDate);
                    if (item.DueDate == null || !item.DueDate.Equals(dueDateString))
                    {
                        item.DueDate = dueDateString;
                        item.WasUpdated = true;
                    }
                }
            }
            else if (item.DueDate != null) /* for estimation by due date, we need due date */
            {
                DateTime startDate = ListItem.DateStringToDateTime(item.StartDate);
                DateTime dueDate = ListItem.DateStringToDateTime(item.DueDate);
                TimeSpan diff = dueDate.Subtract(startDate);
                if (diff.Days < 0)
                {
                    dueDate = startDate;
                    item.DueDate = ListItem.DateTimeToDateString(dueDate);
                    item.WasUpdated = true;
                    diff = dueDate.Subtract(startDate);
                }
                int days = (diff.Days / 7) * 5;
                days += 1; /* if start and end are the same day, then this is one work day */
                days += diff.Days % 7;
                if (startDate.DayOfWeek + (diff.Days % 7) >= DayOfWeek.Saturday)
                    days -= 2;
                else if (startDate.DayOfWeek + (diff.Days % 7) >= DayOfWeek.Friday)
                    days -= 1;
                if (item.WorkDays != days)
                {
                    item.WorkDays = days;
                    item.WasUpdated = true;
                }
            }
        }
    }

}

#endregion


public class ListItem
{
    private int m_id;
    private double m_workDays;
    private string m_title;
    private string m_assignedTo;
    private string m_priority;
    private string m_startDate;
    private string m_dueDate;
    private string m_startsAfter;
    private string m_workEstimation;
    private string m_relevantCQ;
    private string m_titleAndAssignedTo;
    private bool m_wasUpdated;


    public ListItem()
    {
        m_wasUpdated = false;
    }

    public ListItem(string title, string priority)
    {
        m_wasUpdated = false;
        m_title = title;
    }

    public bool HasPrecedingTask()
    {
        return (m_startsAfter != null) && (GetPrecedingTaskID() > 0);
    }

    public int GetPrecedingTaskID()
    {
        return Int32.Parse(m_startsAfter.Split(new char[] { ';' })[0]);
    }

    public string GetAssignedName()
    {
        if (m_assignedTo == null)
            return null;
        return m_assignedTo.Substring(m_assignedTo.IndexOf("#") + 1);
    }

    public static DateTime DateStringToDateTime(string dateString)
    {
        /* date string is in format of yyyy-mm-dd */
        int year = Int32.Parse(dateString.Substring(0, 4));
        int month = Int32.Parse(dateString.Substring(5, 2));
        int day = Int32.Parse(dateString.Substring(8, 2));
        DateTime result = new DateTime(year, month, day);
        return result;
    }

    public static string DateTimeToDateString(DateTime dateTime)
    {
        return dateTime.Year.ToString() + "-" +
            dateTime.Month.ToString("d2") + "-" +
            dateTime.Day.ToString("d2") +
            " 00:00:00";
    }

    [XmlAttributeAttribute("ows_ID")]
    public int ID
    {
        get { return m_id; }
        set { m_id = value; }
    }

    [XmlAttributeAttribute("ows_Title")]
    public string Title
    {
        get { return m_title; }
        set { m_title = value; }
    }

    [XmlAttributeAttribute("ows_AssignedTo")]
    public string AssignedTo
    {
        get { return m_assignedTo; }
        set { m_assignedTo = value; }
    }

    [XmlAttributeAttribute("ows_Priority")]
    public string Priority
    {
        get { return m_priority; }
        set { m_priority = value; }
    }

    [XmlAttributeAttribute("ows_StartDate")]
    public string StartDate
    {
        get { return m_startDate; }
        set { m_startDate = value; }
    }

    [XmlAttributeAttribute("ows_DueDate")]
    public string DueDate
    {
        get { return m_dueDate; }
        set { m_dueDate = value; }
    }

    [XmlAttributeAttribute("ows_StartsAfter")]
    public string StartsAfter
    {
        get { return m_startsAfter; }
        set { m_startsAfter = value; }
    }

    [XmlAttributeAttribute("ows_WorkEstimation")]
    public string WorkEstimation
    {
        get { return m_workEstimation; }
        set { m_workEstimation = value; }
    }

    [XmlAttributeAttribute("ows_WorkDays")]
    public double WorkDays
    {
        get { return m_workDays; }
        set { m_workDays = value; }
    }

    [XmlAttributeAttribute("ows_RelevantCQ")]
    public string RelevantCQ
    {
        get { return m_relevantCQ; }
        set { m_relevantCQ = value; }
    }

    [XmlAttributeAttribute("ows_TitleAndAssignedTo")]
    public string TitleAndAssignedTo
    {
        get { return m_titleAndAssignedTo; }
        set { m_titleAndAssignedTo = value; }
    }

    public bool WasUpdated
    {
        get { return m_wasUpdated; }
        set { m_wasUpdated = value; }
    }

    public bool IsEstimationByWorkDays
    {
        get { return m_workEstimation.Equals("By work days"); }
    }
}

