using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.Linq;
using System.Text;
using System.Windows.Forms;

namespace TestingGlee
{
    public partial class RemoveNode : Form
    {
        public RemoveNode(List<string> nodes, string selected_node)
        {
            InitializeComponent();
            foreach (string node in nodes)
            {
                comboBox1.Items.Add(node); 
            }
            if (selected_node != null)
            {
                for (int i = 0; i < comboBox1.Items.Count; ++i)
                {
                    if (comboBox1.Items[i].ToString().Equals(selected_node))
                    {
                        comboBox1.SelectedItem = i;
                        buttonAcceptRemoveNode.Enabled = true;
                        break; 
                    }
                }
            }
        }

        private void buttonAcceptRemoveNode_Click(object sender, EventArgs e)
        {
            DialogResult = DialogResult.OK;
            Close(); 
        }

        private void buttonCancelRemoveNode_Click(object sender, EventArgs e)
        {
            DialogResult = DialogResult.Cancel;
            Close(); 
        }

        internal string GetName()
        {
            return comboBox1.SelectedItem.ToString();
        }

        private void comboBox1_SelectedIndexChanged(object sender, EventArgs e)
        {
            buttonAcceptRemoveNode.Enabled = true; 
        }

    }
}
