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
    public partial class FormNewNode : Form
    {
        public FormNewNode()
        {
            InitializeComponent();
        }

        private void buttonAcceptNodeName_Click(object sender, EventArgs e)
        {
            DialogResult = DialogResult.OK;
            Close(); 
        }

        private void buttonCancelNodeGraph_Click(object sender, EventArgs e)
        {
            DialogResult = DialogResult.Cancel;
            Close(); 
        }

        internal string GetName()
        {
            return textBoxNodeName.Text;
        }

        internal string GetNodeType()
        {
            return comboBoxType.Items[comboBoxType.SelectedIndex].ToString(); 
        }

        private void comboBoxType_SelectedIndexChanged(object sender, EventArgs e)
        {
            buttonAcceptNodeName.Enabled = true; 
        }
    }
}
