using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.Linq;
using System.Text;
using System.Windows.Forms;
using System.Diagnostics;
using System.IO;
using Microsoft.Msagl.Drawing;


namespace TestingGlee
{
    public partial class FormMain : Form
    {
        #region Constants
        const string version = "1.3";
        const string header = "MS Graph Editor " + version;
        #endregion

        #region Data Members
        GraphFileReader m_graph_file_reader;
        bool m_state_draw_edge_mode;
        Microsoft.Msagl.Drawing.Node m_source;
        Microsoft.Msagl.Drawing.Color m_source_color;
        string m_view_name;
        List<IViewerObject> m_clipboard;
        #endregion

        #region Public Functions
        #region constructor
        public FormMain()
        {
            InitializeComponent();
            m_graph_file_reader = new GraphFileReader();
            m_state_draw_edge_mode = false;
            m_view_name = null;
            Text = header;
            m_clipboard = new List<IViewerObject>();
            MessageBox.Show("Use Ctrl+c to copy a job, when job is marked and focus is on the graph.\n" +
                            "Use Ctrl+v to paste the job, when the focus is on the graph\n" +
                            "Holding down the shift and selecting a job will make it turn pink. now select another job to draw an arrow between them\n" +
                            "When generating code, the graphs.xml will be saved automatically\n" +
                            "Pressing delete when jobs/edges are selected will erase them\n"
                            , "A small explanation");
        }
        #endregion
        #endregion

        #region Private Methods

        #region Clicks
        private void openToolStripMenuItem_Click(object sender, EventArgs e)
        {
            OpenFileDialog dialog = new OpenFileDialog();
            if (dialog.ShowDialog() == DialogResult.OK)
            {
                ReadGraphFromFile(dialog.FileName);
                string full_name = Path.GetFullPath(dialog.FileName);
                Text = header;
                m_view_name = Path.GetDirectoryName(full_name) + "\\";
                generateCodeToolStripMenuItem.Enabled = true;
                checkOutCurrentToolStripMenuItem.Enabled = false;
            }

        }

        private void openCurrentViewToolStripMenuItem_Click(object sender, EventArgs e)
        {
            char[] DELIM = { '\\' };
            string[] path = Directory.GetCurrentDirectory().Split(DELIM);
            m_view_name = path[0] + "\\" + path[1] + "\\code\\mediastreamer\\generic\\low_level_design\\graph_engine\\";
            string filename = m_view_name + "GRAPHS.XML";
            if (ReadGraphFromFile(filename))
            {
                generateCodeToolStripMenuItem.Enabled = true;
                checkOutCurrentToolStripMenuItem.Enabled = false;
                Text = header;
            }
        }

        private void checkOutCurrentToolStripMenuItem_Click(object sender, EventArgs e)
        {
            m_graph_file_reader.CheckOutCurrent();
        }

        private void listBoxGraphs_SelectedIndexChanged(object sender, EventArgs e)
        {
            gViewer.Graph = m_graph_file_reader.GetGraphByName(listBoxGraphs.Items[listBoxGraphs.SelectedIndex].ToString());
        }

        private void saveToolStripMenuItem_Click(object sender, EventArgs e)
        {
            try
            {
                m_graph_file_reader.Save();
            }
            catch (Exception ea)
            {
                ea.GetHashCode();
                System.Windows.Forms.MessageBox.Show("Cannot save GRAPHS.XML file - have you remembered to check it out ?", "Can't save, sorry");
            }
        }

        private void newGraphToolStripMenuItem_Click(object sender, EventArgs e)
        {
            FormNewGraph form_new_graph = new FormNewGraph();
            if (form_new_graph.ShowDialog() == DialogResult.OK)
            {
                BindingSource bs = (BindingSource)listBoxGraphs.DataSource;
                bs.Add(form_new_graph.GetName());
                m_graph_file_reader.AddGraph(form_new_graph.GetName());
            }
        }

        private void addNodeToolStripMenuItem_Click(object sender, EventArgs e)
        {
            FormNewNode form_new_node = new FormNewNode();
            if (form_new_node.ShowDialog() == DialogResult.OK)
            {
                m_graph_file_reader.AddNode(listBoxGraphs.Items[listBoxGraphs.SelectedIndex].ToString(), form_new_node.GetName(), form_new_node.GetNodeType());
                gViewer.Graph = m_graph_file_reader.GetGraphByName(listBoxGraphs.Items[listBoxGraphs.SelectedIndex].ToString());
            }

        }

        private void removeNodeToolStripMenuItem_Click(object sender, EventArgs e)
        {
            string graph_name = listBoxGraphs.Items[listBoxGraphs.SelectedIndex].ToString();
            string selected_node;
            try
            {
                selected_node = ((Node)gViewer.SelectedObject).Id;
            }
            catch (Exception o)
            {
                o.GetHashCode();
                selected_node = null;
            }
            RemoveNode form_remove_node = new RemoveNode(m_graph_file_reader.GetNodes(graph_name), selected_node);
            if (form_remove_node.ShowDialog() == DialogResult.OK)
            {
                m_graph_file_reader.RemoveNode(graph_name, form_remove_node.GetName());
                gViewer.Graph = m_graph_file_reader.GetGraphByName(graph_name);
            }
        }

        private void addEdgeToolStripMenuItem_Click(object sender, EventArgs e)
        {
            string graph_name = listBoxGraphs.Items[listBoxGraphs.SelectedIndex].ToString();
            FormHandleEdge form_handle_edge = new FormHandleEdge(m_graph_file_reader.GetNodes(graph_name));
            form_handle_edge.Name = "Add Edge";
            if (form_handle_edge.ShowDialog() == DialogResult.OK)
            {
                m_graph_file_reader.AddEdge(graph_name, form_handle_edge.GetFrom(), form_handle_edge.GetTo());
                gViewer.Graph = m_graph_file_reader.GetGraphByName(graph_name);
            }
        }

        private void removeEdgeToolStripMenuItem_Click(object sender, EventArgs e)
        {
            string graph_name = listBoxGraphs.Items[listBoxGraphs.SelectedIndex].ToString();
            FormHandleEdge form_handle_edge = new FormHandleEdge(m_graph_file_reader.GetNodes(graph_name));
            form_handle_edge.Name = "Delete Edge";
            if (form_handle_edge.ShowDialog() == DialogResult.OK)
            {
                m_graph_file_reader.RemoveEdge(graph_name, form_handle_edge.GetFrom(), form_handle_edge.GetTo());
                gViewer.Graph = m_graph_file_reader.GetGraphByName(graph_name);
            }
        }

        private void removeGraphToolStripMenuItem_Click(object sender, EventArgs e)
        {
            string graph_name = listBoxGraphs.Items[listBoxGraphs.SelectedIndex].ToString();
            FormRemoveGraph form_remove_graph = new FormRemoveGraph(m_graph_file_reader.GetGraphsNames(), graph_name);
            if (form_remove_graph.ShowDialog() == DialogResult.OK)
            {
                BindingSource bs = (BindingSource)listBoxGraphs.DataSource;
                bs.Remove(form_remove_graph.GetName());
                m_graph_file_reader.RemoveGraph(form_remove_graph.GetName());
            }
        }

        private void exitToolStripMenuItem_Click(object sender, EventArgs e)
        {
            Close();
        }

        private void generateCodeToolStripMenuItem_Click(object sender, EventArgs e)
        {
            int gen_error = 0;
            try
            {
                m_graph_file_reader.Save();
                gen_error = m_graph_file_reader.GenerateGraphs(m_view_name);
            }
            catch (Exception ea)
            {
                ea.GetHashCode();
                System.Windows.Forms.MessageBox.Show("Cannot save GRAPHS.XML file - have you remembered to check it out ?", "Can't save, sorry");
            }
            if (gen_error != 0)
            {
                System.Windows.Forms.MessageBox.Show(" GRAPHS WERE NOT GENERATED!!!!!!!!!! error_code=" + gen_error, "Can't generate, sorry");
            }
            else
            {
                System.Windows.Forms.MessageBox.Show("Graphs were generated successfully", "Well Done!");
            }
        }

        private void renameJobToolStripMenuItem_Click(object sender, EventArgs e)
        {
            string graph_name = listBoxGraphs.Items[listBoxGraphs.SelectedIndex].ToString();
            string selected_node;
            try
            {
                selected_node = ((Node)gViewer.SelectedObject).Id;
            }
            catch (Exception o)
            {
                o.GetHashCode();
                selected_node = null;
            }

            FormRenameJob frj = new FormRenameJob(m_graph_file_reader.GetNodes(graph_name), selected_node);
            if (frj.ShowDialog() == DialogResult.OK)
            {
                m_graph_file_reader.RenameNode(listBoxGraphs.Items[listBoxGraphs.SelectedIndex].ToString(), frj.getNameToChange(), frj.GetName(), frj.GetNodeType());
                gViewer.Graph = m_graph_file_reader.GetGraphByName(listBoxGraphs.Items[listBoxGraphs.SelectedIndex].ToString());
            }
        }

        private void renameGraphToolStripMenuItem_Click(object sender, EventArgs e)
        {
            FormRenameGraph form_rename_graph = new FormRenameGraph(listBoxGraphs.Items);
            if (form_rename_graph.ShowDialog() == DialogResult.OK)
            {
                m_graph_file_reader.RenameGraph(form_rename_graph.GetNameToChange(), form_rename_graph.GetNewName());
                BindingSource bs = (BindingSource)listBoxGraphs.DataSource;
                bs.Remove(form_rename_graph.GetNameToChange());
                bs.Add(form_rename_graph.GetNewName());
            }

        }

        private void findGraphJobToolStripMenuItem_Click(object sender, EventArgs e)
        {
            FormFindGraphJob ffgj = new FormFindGraphJob();
            List<string> chosen;
            if (ffgj.ShowDialog() == DialogResult.OK)
            {
                chosen = m_graph_file_reader.findGraphsAndJobs(ffgj.GetGraphExpression(), ffgj.GetJobExpression(), true);
                BindingSource bs = (BindingSource)listBoxGraphs.DataSource;
                bs.Clear();
                foreach (string cur in chosen)
                {
                    bs.Add(cur);
                }

            }
            if (listBoxGraphs.SelectedIndex == -1)
            {
                gViewer.Graph = null;
            }
            else
            {
                gViewer.Graph = m_graph_file_reader.GetGraphByName(listBoxGraphs.Items[listBoxGraphs.SelectedIndex].ToString());
            }
            buttonClearSearchResults.Enabled = true;
        }

        private void buttonClearSearchResults_Click(object sender, EventArgs e)
        {
            List<string> chosen;
            chosen = m_graph_file_reader.findGraphsAndJobs("", "", false);
            BindingSource bs = (BindingSource)listBoxGraphs.DataSource;
            bs.Clear();
            foreach (string cur in chosen)
            {
                bs.Add(cur);
            }
            gViewer.Graph = m_graph_file_reader.GetGraphByName(listBoxGraphs.Items[listBoxGraphs.SelectedIndex].ToString());
            buttonClearSearchResults.Enabled = false;
        }

        private void higherGraphToolStripMenuItem_Click(object sender, EventArgs e)
        {
            gViewer.Height += 10;
        }

        private void lowerGraphToolStripMenuItem_Click(object sender, EventArgs e)
        {
            gViewer.Height -= 10;
        }

        private void widerGraphToolStripMenuItem_Click(object sender, EventArgs e)
        {
            gViewer.Width += 10;
        }

        private void narrowerGraphToolStripMenuItem_Click(object sender, EventArgs e)
        {
            gViewer.Width -= 10;
        }

        private void smallDisplayToolStripMenuItem_Click(object sender, EventArgs e)
        {
            gViewer.Height = 600;
            gViewer.Width = 400;
        }

        #endregion

        #region keys
        private void gViewer_KeyDown(object sender, KeyEventArgs e)
        {
            Microsoft.Msagl.GraphViewerGdi.DEdge d_edge;
            List<IViewerObject> entities = new List<IViewerObject>();
            if (e.KeyCode == Keys.Delete)
            {
                foreach (IViewerObject obj in gViewer.Entities)
                {
                    if (obj is IViewerEdge)
                    {
                        d_edge = (Microsoft.Msagl.GraphViewerGdi.DEdge)obj;

                        if (d_edge.SelectedForEditing)
                        {
                            entities.Add(obj);
                        }
                    }
                    if (obj is IViewerNode)
                    {
                        if (obj.MarkedForDragging)
                        {
                            entities.Add(obj);
                        }
                    }
                }
                foreach (IViewerObject cur_obj in entities)
                {
                    if (cur_obj is IViewerNode)
                    {
                        gViewer.RemoveNode((IViewerNode)cur_obj, true);
                    }
                    if (cur_obj is IViewerEdge)
                    {
                        gViewer.RemoveEdge((IViewerEdge)cur_obj, true);
                    }
                }
            }
            if (e.KeyCode == Keys.C)
            {
                m_clipboard = new List<IViewerObject>();
                foreach (IViewerObject obj in gViewer.Entities)
                {
                    if (obj is IViewerNode)
                    {
                        if (obj.MarkedForDragging)
                        {
                            m_clipboard.Add(obj);
                        }
                    }

                }
            }
            if (e.KeyCode == Keys.V)
            {
                foreach (IViewerObject obj in m_clipboard)
                {
                    m_graph_file_reader.AddNodeFromAnotherNode(listBoxGraphs.Items[listBoxGraphs.SelectedIndex].ToString(), (IViewerNode)obj);
                }
                m_clipboard.Clear();
                gViewer.Graph = m_graph_file_reader.GetGraphByName(listBoxGraphs.Items[listBoxGraphs.SelectedIndex].ToString());
            }
            if (e.KeyCode == Keys.ShiftKey)
            {
                if (!m_state_draw_edge_mode)
                {
                    Debug.WriteLine("ShiftKeyPressedDown");
                    m_state_draw_edge_mode = true;
                    m_source = null;
                }
            }
        }

        private void gViewer_KeyUp(object sender, KeyEventArgs e)
        {
            if (e.KeyCode == Keys.ShiftKey)
            {
                Debug.WriteLine("ShiftKeyPressedUp");
                m_state_draw_edge_mode = false;
                if (m_source != null)
                {
                    MakeNodeMarkedInView(m_source, gViewer, m_source_color);
                }
                m_source = null;
            }
        }

        #endregion

        #region Mouse

        private void gViewer_Click(object sender, EventArgs e)
        {
            object obj;
            if (m_state_draw_edge_mode)
            {
                obj = gViewer.SelectedObject;

                if (null == m_source)
                {
                    try
                    {
                        m_source = (Microsoft.Msagl.Drawing.Node)obj;
                        m_source_color = m_source.Attr.FillColor;
                        MakeNodeMarkedInView(m_source, gViewer, Microsoft.Msagl.Drawing.Color.Coral);
                    }
                    catch (Exception ea)
                    {
                        ea.GetHashCode();
                        m_source = null;
                    }
                }
                else
                {
                    try
                    {
                        IViewerEdge edge = gViewer.CreateEdge(m_source, ((Microsoft.Msagl.Drawing.Node)obj));
                        if (!IsEdgeInView(edge, gViewer))
                        {
                            gViewer.AddEdge(edge, true);
                            MakeNodeMarkedInView(m_source, gViewer, m_source_color);
                        }
                    }
                    catch (Exception ea)
                    {
                        ea.GetHashCode();
                    }
                }
            }
        }

        #endregion

        #region Helpers

        private bool ReadGraphFromFile(string filename)
        {
            bool ret_val = false;
            try
            {
                BindingSource bs = new BindingSource(m_graph_file_reader.GetGraphs(filename), null);
                listBoxGraphs.DataSource = bs;
                saveToolStripMenuItem.Enabled = true;
                graphToolStripMenuItem.Enabled = true;
                gViewer.Enabled = true;
                ret_val = true;
            }
            catch (Exception ea)
            {
                ea.GetHashCode();
                System.Windows.Forms.MessageBox.Show(filename + "\n\nNot a valid .XML file - maybe the <root> tag is missing ?", "Something went wrong...");
            }
            return ret_val;

        }

        private void MakeNodeMarkedInView(Node cur_node, Microsoft.Msagl.GraphViewerGdi.GViewer gViewer, Microsoft.Msagl.Drawing.Color color)
        {
            IViewerNode node;
            foreach (IViewerObject ivo in gViewer.Entities)
            {
                if (ivo is IViewerNode)
                {
                    node = (IViewerNode)ivo;
                    if (node.Node.ToString().Equals(cur_node.ToString()))
                    {
                        node.Node.Attr.FillColor = color;
                        node.SetStrokeFill();
                        gViewer.Refresh();
                    }
                }
            }
        }


        private bool IsEdgeInView(IViewerEdge edge, Microsoft.Msagl.GraphViewerGdi.GViewer l_gViewer)
        {
            bool retval = false;
            IViewerEdge cur_edge;
            foreach (IViewerObject obj in l_gViewer.Entities)
            {
                if (obj is IViewerEdge)
                {
                    cur_edge = (IViewerEdge)obj;
                    if (cur_edge.Edge.SourceNode.Equals(edge.Edge.SourceNode) &&
                        cur_edge.Edge.TargetNode.Equals(edge.Edge.TargetNode))
                    {
                        retval = true;
                        break;
                    }
                }
            }
            return retval;
        }
        #endregion

        #endregion


    }
}
