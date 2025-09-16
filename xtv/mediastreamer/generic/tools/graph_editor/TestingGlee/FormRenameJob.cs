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
    public partial class FormRenameJob : Form
    {
        public FormRenameJob(List<string> nodes, string selected_node)
        {
            InitializeComponent();
            foreach (string node in nodes)
            {
                comboBoxJobToRename.Items.Add(node); 
            }
            if (selected_node != null)
            {
                for (int i = 0; i < comboBoxJobToRename.Items.Count; ++i)
                {
                    if (comboBoxJobToRename.Items[i].ToString().Equals(selected_node))
                    {
                        comboBoxJobToRename.SelectedItem = i;
                        buttonAcceptNodeName.Enabled = true;
                        break; 
                    }
                }
            }
        }
        public FormRenameJob()
        {
            InitializeComponent();
        }

        internal string GetName()
        {
            return textBoxNodeName.Text;
        }

        internal string GetNodeType()
        {
            return comboBoxType.Items[comboBoxType.SelectedIndex].ToString();
        }

        internal string getNameToChange()
        {
            return comboBoxJobToRename.SelectedItem.ToString(); 
        }

        private void comboBoxJobToRename_SelectedIndexChanged(object sender, EventArgs e)
        {
            buttonAcceptNodeName.Enabled = true; 
        }

        private void buttonCancelNodeGraph_Click(object sender, EventArgs e)
        {
            DialogResult = DialogResult.Cancel;
            Close(); 
            
        }

        private void buttonAcceptNodeName_Click(object sender, EventArgs e)
        {
            DialogResult = DialogResult.OK;
            Close(); 

        }
    }
}
