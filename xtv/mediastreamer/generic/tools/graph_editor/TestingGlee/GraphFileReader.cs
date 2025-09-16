using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Diagnostics; 
using System.IO; 
using System.Xml; 
using Microsoft.Msagl.Drawing;
using System.Text.RegularExpressions;

namespace TestingGlee
{
    public class GraphFileReader
    {
        #region Data Members
        private Dictionary<string, Graph> m_names_to_graphs;
        List<string> m_names;
        string m_filename; 
        #endregion 
        
        #region Public Methods

        #region Constructor
        public GraphFileReader()
        {
            InitDataMemebers(); 
        }
        #endregion 

        #region file operations
        internal void Save()
        {
            XmlDocument doc = GetXmlFromGraphs();
            doc.Save(m_filename);
        }
        #endregion 

        #region Node
        internal void AddNode(string graph_name, string node_name, string node_type)
        {
            Graph g = m_names_to_graphs[graph_name];
            g.AddNode(node_name);
            g.FindNode(node_name).LabelText = node_name;
            if (node_type == "do")
            {
                CreateDoNode(g.FindNode(node_name)); 
            }
            if (node_type == "undo")
            {
                CreateUndoNode(g.FindNode(node_name));
            }
            if (node_type == "do_and_undo")
            {
                CreateDoUndoNode(g.FindNode(node_name));
            }
        }

        internal void RemoveNode(string graph_name, string node_name)
        {
            Graph g = m_names_to_graphs[graph_name];
            List<Edge> edges_connected_to_node= new List<Edge>();
            foreach (Edge e in g.Edges)
            {
                if (e.Target.Equals(node_name) || e.Source.Equals(node_name))
                {
                    edges_connected_to_node.Add(e); 
                }
            }
            foreach (Edge e in edges_connected_to_node)
            {
                g.Edges.Remove(e);
                ((Node)g.NodeMap[e.Target]).RemoveOutEdge(e);
                ((Node)g.NodeMap[e.Target]).RemoveInEdge(e);
                ((Node)g.NodeMap[e.Source]).RemoveOutEdge(e);
                ((Node)g.NodeMap[e.Source]).RemoveInEdge(e); 
            }
            
            g.NodeMap.Remove(node_name); 

        }

        internal void RenameNode(string graph_name, string job_to_rename, string new_name, string new_type)
        {
            Graph g = m_names_to_graphs[graph_name];
            List<Edge> edges_connected_to_node = new List<Edge>();
            List<Edge> target = new List<Edge>();
            List<Edge> source = new List<Edge>();
            foreach (Edge e in g.Edges)
            {
                if (e.Target.Equals(job_to_rename) || e.Source.Equals(job_to_rename))
                {
                    if (e.Target.Equals(job_to_rename))
                    {
                        target.Add(e);
                    }
                    else
                    {
                        source.Add(e); 

                    }
                    edges_connected_to_node.Add(e);
                }
            }
            foreach (Edge e in edges_connected_to_node)
            {
                g.Edges.Remove(e);
                ((Node)g.NodeMap[e.Target]).RemoveOutEdge(e);
                ((Node)g.NodeMap[e.Target]).RemoveInEdge(e);
                ((Node)g.NodeMap[e.Source]).RemoveOutEdge(e);
                ((Node)g.NodeMap[e.Source]).RemoveInEdge(e);
            }

            g.NodeMap.Remove(job_to_rename);
            AddNode(graph_name, new_name, new_type);
            foreach (Edge e in target)
            {
                AddEdge(graph_name, e.Source, new_name); 
            }
            foreach (Edge e in source)
            {
                AddEdge(graph_name, new_name, e.Target);
            }
        }

        internal List<string> GetNodes(string graph_name)
        {
            List<string> nodes_list = new List<string>();
            Graph g = m_names_to_graphs[graph_name];
            foreach (Node n in g.NodeMap.Values)
            {
                nodes_list.Add(n.Id);
            }
            return nodes_list;
        }

        #endregion 

        #region Edge
        internal void AddEdge(string graph_name, string from_node, string to_node)
        {
            Graph g = m_names_to_graphs[graph_name];
            g.AddEdge(from_node, to_node);
        }

        internal void RemoveEdge(string graph_name, string from_node, string to_node)
        {
            Graph g = m_names_to_graphs[graph_name];
            foreach (Edge edge in g.Edges.ToArray())
            {
                if ((edge.Source == from_node) && (edge.Target == to_node))
                {
                    g.Edges.Remove(edge); 
                }
            }
        }
        #endregion 

        #region Graph
        internal void RemoveGraph(string name)
        {
            m_names_to_graphs.Remove(name);
        }

        internal void AddGraph(string name)
        {
            m_names_to_graphs.Add(name, new Graph(name));
        }

        internal Microsoft.Msagl.Drawing.Graph GetGraphByName(string graph_name)
        {
            return m_names_to_graphs[graph_name];
        }

        internal List<string> GetGraphs(string filename)
        {
            m_filename = filename;
            PrepareGraphReader(filename);
            return m_names;
        }

        internal List<string> GetGraphsNames()
        {
            List<string> ll = new List<string>();
            foreach (string name in m_names_to_graphs.Keys)
            {
                ll.Add(name); 
            }
            return ll; 
        }
        #endregion

        #region Graph Generation
        internal int GenerateGraphs(string m_view_name)
        {
            Process proc = new Process();
            /*z:\<GIT clone>\code\mediastreamer\generic\low_level_design\graph_engine\generate_graphs.bat*/
            proc.StartInfo.FileName = m_view_name + "generate_graphs.bat";
 
            proc.StartInfo.WindowStyle = ProcessWindowStyle.Normal;

            proc.StartInfo.ErrorDialog = false;

            proc.StartInfo.WorkingDirectory = Path.GetDirectoryName(m_view_name);

            proc.Start();

            proc.WaitForExit();

            return proc.ExitCode; 
        }

        internal void CheckOutCurrent()
        {
            FileInfo currentFile = new FileInfo(m_filename); 

            Process proc = new Process();

            proc.StartInfo.FileName = "cleartool";

            proc.StartInfo.Arguments = "co -nc " + m_filename; 

            proc.StartInfo.WindowStyle = ProcessWindowStyle.Normal;

            proc.StartInfo.ErrorDialog = false;

            proc.Start();

            proc.WaitForExit();
        }

        #endregion 

        #endregion

        #region Private Functions

        private void InitDataMemebers()
        {
            m_names_to_graphs = new Dictionary<string, Graph>();
            m_names = new List<string>();
            m_filename = "";
        }

        #region XML related
        private void PrepareGraphReader(string filename)
        {
            string name;
            Graph cur_graph;
            XmlDocument doc = new XmlDocument();
            XmlTextReader reader = new XmlTextReader(filename);
            InitDataMemebers();
            reader.Read();
            doc.Load(reader);
            foreach (XmlElement graph in doc.GetElementsByTagName("graph"))
            {
                name = graph.ChildNodes[0].InnerText;
                m_names.Add(name);
                cur_graph = new Graph(name);
                m_names_to_graphs.Add(name, cur_graph);
                foreach (XmlElement job in graph.GetElementsByTagName("job"))
                {
                    AddNode(name, job.GetElementsByTagName("name")[0].InnerText, job.GetElementsByTagName("type")[0].InnerText);
                }
                foreach (XmlElement job in graph.GetElementsByTagName("job"))
                {
                    foreach (XmlElement succsessor in job.GetElementsByTagName("successor"))
                    {
                        AddEdge(name, job.GetElementsByTagName("name")[0].InnerText, succsessor.InnerText);
                    }
                }
            }
            m_filename = filename;
        }

        private XmlDocument GetXmlFromGraphs()
        {
            XmlDocument doc = new XmlDocument();
            XmlElement root = doc.CreateElement("root");
            XmlElement cur_elem;
            XmlElement name_elem;
            List<string> graph_names = new List<string>(m_names_to_graphs.Keys);
            graph_names.Sort();
            foreach (string graph_name in graph_names)
            {
                cur_elem = doc.CreateElement("graph");
                name_elem = doc.CreateElement("name");
                name_elem.InnerText = graph_name;
                cur_elem.AppendChild(name_elem); 
                UpdateElem(graph_name, cur_elem, doc); 
                root.AppendChild(cur_elem); 
            }
            doc.AppendChild(root); 
            return doc; 

        }

        private void UpdateElem(string graph_name, XmlElement cur_elem, XmlDocument doc)
        {
            Graph cur_graph = m_names_to_graphs[graph_name];
            XmlElement job;
            XmlElement job_property;
            List<Node> nodes_list = new List<Node>();
            List<Edge> edges_list; 

            foreach (Node cur_node in cur_graph.NodeMap.Values)
            {
                nodes_list.Add(cur_node); 
            }

            nodes_list.Sort(CompareNodes);

            foreach (Node cur_node in nodes_list)
            {
                job = doc.CreateElement("job");
                job_property = doc.CreateElement("name");
                job_property.InnerText = cur_node.Id;
                job.AppendChild(job_property);

                job_property = doc.CreateElement("type");
                job_property.InnerText = ColorToJobType(cur_node.Attr.FillColor);
                job.AppendChild(job_property);

                job_property = doc.CreateElement("is_abortable");
                job_property.InnerText = "False"; 
                job.AppendChild(job_property);

                edges_list = new List<Edge>();

                foreach (Edge e in cur_node.OutEdges)
                {
                    edges_list.Add(e); 
                }
                edges_list.Sort(CompareEdges); 


                foreach (Edge e in edges_list)
                {
                    job_property = doc.CreateElement("successor");
                    job_property.InnerText = e.TargetNode.Id;
                    job.AppendChild(job_property);
                }
                cur_elem.AppendChild(job); 
            }
        }

        private string ColorToJobType(Color color)
        {
            string ret_val = "ERROR"; 
            if (color == Microsoft.Msagl.Drawing.Color.Green) 
            {
                ret_val = "do"; 
            }
            if (color == Microsoft.Msagl.Drawing.Color.Red)
            {
                ret_val = "undo";
            }
            if (color == Microsoft.Msagl.Drawing.Color.Orange)
            {
                ret_val = "do_and_undo";
            }
            return ret_val; 
        }
        #endregion 

        #region static private functions

        #region compare functions
        private static int CompareNodes(Node x, Node y)
        {
            return x.Id.CompareTo(y.Id);
        }

        private static int CompareEdges(Edge x, Edge y)
        {
            return x.TargetNode.Id.CompareTo(y.TargetNode.Id);
        }
        #endregion 

        #region Create Nodes
        private static void CreateDoNode(Node a)
        {
            a.Attr.Shape = Microsoft.Msagl.Drawing.Shape.Box;
            a.Attr.YRadius = 1;
            a.Attr.YRadius = 1;
            a.Attr.FillColor = Microsoft.Msagl.Drawing.Color.Green;
            a.Attr.LineWidth = 1;
        }

        private static void CreateUndoNode(Node a)
        {
            a.Attr.Shape = Microsoft.Msagl.Drawing.Shape.Box;
            a.Attr.YRadius = 1;
            a.Attr.YRadius = 1;
            a.Attr.FillColor = Microsoft.Msagl.Drawing.Color.Red;
            a.Attr.LineWidth = 1;
        }

        private static void CreateDoUndoNode(Node a)
        {
            a.Attr.Shape = Microsoft.Msagl.Drawing.Shape.Box;
            a.Attr.YRadius = 1;
            a.Attr.YRadius = 1;
            a.Attr.FillColor = Microsoft.Msagl.Drawing.Color.Orange;
            a.Attr.LineWidth = 1;
        }
        #endregion 

        #endregion 
        #endregion

        internal void RenameGraph(string oldname, string newname)
        {
            Graph g = m_names_to_graphs[oldname];
            m_names_to_graphs.Add(newname, g);
            m_names_to_graphs.Remove(oldname); 
        }

        internal List<string> findGraphsAndJobs(string graph_exp, string job_exp, bool should_mark)
        {
            List<string> chosen_graphs = new List<string>();
            foreach (string gn in m_names_to_graphs.Keys)
            {
                if (Regex.IsMatch(gn, ".*?" + graph_exp.ToUpper() + ".*?") && MatchJobs(gn, job_exp.ToUpper(), should_mark))
                {
                    chosen_graphs.Add(gn);
                }
            }
            m_names.Clear();
            m_names.AddRange(chosen_graphs);
            return chosen_graphs;
        }

        private bool MatchJobs(string gn, string job_exp, bool should_mark)
        {
            bool retval = false;
            Graph g = m_names_to_graphs[gn];
            foreach (string job_name in g.NodeMap.Keys)
            {
                g.FindNode(job_name).Attr.Shape = Shape.Box;
                g.FindNode(job_name).Attr.Color = Color.Black;
                g.FindNode(job_name).Attr.ClearStyles(); 

                if (Regex.IsMatch(job_name, ".*?" + job_exp + ".*?"))
                {
                    retval = true;
                    if (should_mark)
                    {
                        g.FindNode(job_name).Attr.Shape = Shape.Ellipse;
                        g.FindNode(job_name).Attr.Color = Color.Blue;
                        g.FindNode(job_name).Attr.AddStyle( Style.Dashed );
                    }
                }
            }
            return retval;
        }


        internal void AddNodeFromAnotherNode(string graph_name, IViewerNode node)
        {
            AddNode(graph_name,node.Node.LabelText,ColorToJobType(node.Node.Attr.FillColor)); 
        }
    }
}
