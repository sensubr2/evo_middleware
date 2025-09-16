using System;
using System.IO;
using System.Xml;
using System.Xml.Serialization;
using System.Windows.Forms;

namespace SharePointUpdater
{
    public class SharePointServices
    {
        public static bool UpdateGantt()
        {
            MediaStreamerSPWebServices.Lists lists = new MediaStreamerSPWebServices.Lists();
            lists.UseDefaultCredentials = true;

            if (!ListRequiresUpdate(lists, "Tasks"))
                return false;
            
            XmlNode node = lists.GetListItems("Tasks", "{8CF29130-020E-4B18-B11F-F3C2C773232E}", null, null, null, null, null);
            XmlTextReader reader = new XmlTextReader(node.OuterXml, XmlNodeType.Element, null);
            XmlSerializer serializer = new XmlSerializer(typeof(ListResults));
            ListResults results = (ListResults)(serializer.Deserialize(reader));

//            MessageBox.Show(node.OuterXml);
            results.Data.FixGantt();

            TasksSoapUpdateRequest updateRequest = new TasksSoapUpdateRequest();
            bool hasUpdates = false;

            foreach (ListItem item in results.Data.Items)
            {
                if (item.WasUpdated)
                {
                    updateRequest.UpdateTask(item);
                    hasUpdates = true;
                }
            }

            if (hasUpdates)
            {
                lists.UpdateListItems("Tasks", updateRequest.GenerateSoapXML());
                return true;
            }
            else
            {
                return false;
            }

            //updateRequest.CreateTask(new ListItem("HIIIIIIIIII Gal", "(2) Normal"));
            
        }

        private static bool ListRequiresUpdate(MediaStreamerSPWebServices.Lists lists, string listName)
        {
            string lastRunFileName = "LastRun.cfg";
            DateTime lastRunTime;

            if (!System.IO.File.Exists(lastRunFileName))
            {
                StreamWriter writer = File.CreateText(lastRunFileName);
                writer.Write(DateTime.Now.Ticks);                
                writer.Close();
                return true;
            }

            StreamReader reader = File.OpenText(lastRunFileName);
            string ticksString = reader.ReadLine();
            reader.Close();
            try
            {

                long ticks = long.Parse(ticksString);
                lastRunTime = new DateTime(ticks);
            }
            catch
            {
                return true;
            }

            XmlNode node = lists.GetList(listName);
            string xmlModifiedVariable = "Modified=\"";
            int modifiedTimeIndexStart = node.OuterXml.IndexOf(xmlModifiedVariable);
            if (modifiedTimeIndexStart == -1)
            {
                return true;
            }
            
            modifiedTimeIndexStart+=xmlModifiedVariable.Length;

            int modifiedTimeIndexEnd = node.OuterXml.IndexOf("\"", modifiedTimeIndexStart+1);
            string time = node.OuterXml.Substring(modifiedTimeIndexStart,
                                                  modifiedTimeIndexEnd - modifiedTimeIndexStart);

            try 
            {               
                int year = int.Parse(time.Substring(0, 4));
                int month = int.Parse(time.Substring(4, 2));
                int day = int.Parse(time.Substring(6, 2));
                int hours = int.Parse(time.Substring(9,2));
                int mins = int.Parse(time.Substring(12, 2));
                int seconds = int.Parse(time.Substring(15, 2));

                DateTime lastUpdate = new DateTime(year, month, day, hours, mins, seconds);
                lastUpdate = lastUpdate.AddHours(15); /* for some reason the last update is 15 hours back - probably time zone issue */

                StreamWriter writer = File.CreateText(lastRunFileName);
                writer.Write(DateTime.Now.Ticks);
                writer.Close();

                if (lastRunTime >= lastUpdate)
                    return false;
                else
                    return true;

            }
            catch 
            {
                return true;
            }            

            return true;
        }

        public static string GetVersion()
        {
            return 
                "Version: " + 
                System.Reflection.Assembly.GetExecutingAssembly( ).GetName().Version.ToString() + 
                " Built at: " +
                System.IO.File.GetCreationTime(System.Reflection.Assembly.GetExecutingAssembly().Location).ToString();
        }
    }
}