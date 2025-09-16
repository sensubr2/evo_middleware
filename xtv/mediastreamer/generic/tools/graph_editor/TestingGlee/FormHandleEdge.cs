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
    public partial class FormHandleEdge : Form
    {
        bool m_from_selected ;
        bool m_to_selected; 
        public FormHandleEdge(List<string> nodes)
        {
            InitializeComponent();
            m_from_selected = false;
            m_to_selected = false; 
            foreach (string n in nodes)
            {
                comboBoxFromNode.Items.Add(n); 
                comboBoxToNode.Items.Add(n); 
            }
        }

        internal string GetFrom()
        {
            return comboBoxFromNode.SelectedItem.ToString(); 
        }

        internal string GetTo()
        {
            return comboBoxToNode.SelectedItem.ToString(); 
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

        private void comboBoxFromNode_SelectedIndexChanged(object sender, EventArgs e)
        {
            m_from_selected = true;
            HandleAcceptEnable(); 
        }

        private void comboBoxToNode_SelectedIndexChanged(object sender, EventArgs e)
        {
            m_to_selected = true;
            HandleAcceptEnable(); 
        }

        private void HandleAcceptEnable()
        {
            if (m_to_selected && m_from_selected)
            {
                buttonAcceptRemoveNode.Enabled = true; 
            }

        }
    }
}
