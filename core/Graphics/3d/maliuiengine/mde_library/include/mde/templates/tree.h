/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_TREE_H_
#define _MDE_TREE_H_

#include <cstring>

namespace MDE
{
	/**
		Template class for representing trees.
		@ingroup Templates
	*/
	template <typename T> class Tree
	{
		/**
			Pointer to the next sibling of this treenode.
			Use getNextSibling() to access this value.
		*/
		Tree* nextSibling;

		/**
			Pointer to the first child of the treenode.
			Use getFirstChild() to access this value.
		*/
		Tree* firstChild;
	public:
		/**
			Data field of the treenode
		*/
		T data;

		/**
			Constructs a empty tree node.
		*/
		Tree()
		{
			data = 0;
			nextSibling = 0;
			firstChild = 0;
		}

		/**
			Constructs a tree node intialized with a data value.
			@param data The data to initialize the tree with.
		*/
		Tree(T _data)
		{
			this->data = _data;
			nextSibling = 0;
			firstChild = 0;
		}

		/**
			Recursivly destroys a tree node and all of its siblings and childs.
		*/
		~Tree()
		{
			if (nextSibling) delete nextSibling;
			if (firstChild) delete firstChild;
		}

		/**
			Returns a pointer to the next sibling of a tree node.
			If the tree node does not have a next sibling, null is returned.
			@return A pointer to the next sibling of a tree node or null if none exists.
		*/
		Tree* getNextSibling()
		{
			return nextSibling;
		}

		/**
			Returns a pointer to the first child of a tree node. 
			If the tree node does not have a first child, null is returned.
			@return A pointer to the first child of the tree node or null if none exists.
			@see addChild()
		*/
		Tree* getFirstChild()
		{
			return firstChild;
		}

		/**
			Constructs a tree node intialized with a data value and adds it as a child to the tree node.
			If this tree node already has a child, the new child will be added as the sibling of the
			tree node's first childs last sibling. 
			@param data The data value to initialize the new tree node with.
			@return A pointer to the added node.
			@see getFirstChild()
		*/
		Tree* addChild(T _data)
		{
			return addChild(new Tree(_data));
		}

		/**
			Adds a child to a tree node.
			If this tree node already has a child, the new child will be added as the sibling of the
			tree node's first childs last sibling. 
			@param node The tree node to add.
			@return A pointer to the added node.
			@see getFirstChild()
		*/
		Tree* addChild(Tree* node)
		{
			if (firstChild)	firstChild->getLastSibling()->nextSibling = node;
			else firstChild = node;
			return node;
		}

		/**
			Returns the number of children the node has.
			This method is slow because of the linked list nature of this class.
			@return the number of children the node has.
		*/
		unsigned int getChildCount()
		{
			if (!firstChild) return 0;
			unsigned int c = 0;
			Tree* t = firstChild;
			while (t)
			{
				t = t->getNextSibling();
				c++;
			}
			return c;
		}

		/**
			Gets a child node by index.
			This method is slow because of the linked list nature of this class. Iterating through
			the children using getFirstChild() and getNextSibling() is reccomended.
			@param index Index of the child to retrieve.
			@return The requested child node, or NULL if the index was out of bounds.
		*/
		Tree* getChild(unsigned int index)
		{
			unsigned int c = 0;
			Tree* t = firstChild;
			while (t)
			{
				if (c == index) return t;
				t = t->getNextSibling();
				c++;
			}
			return NULL;
		}

		/**
			Adds a sibling to a tree node.
			@param node The tree node to add.
			@return A pointer to the added node.
			@see getLastSibling()
		*/
		Tree* addSibling(Tree* node)
		{
			getLastSibling()->nextSibling = node;
			return node;
		}

		/**
			Constructs a tree node intialized with a data value and adds it as a sibling to the tree node.
			@param data The data value to initialize the new tree node with.
			@return A pointer to the added node.
		*/
		Tree* addSibling(T _data)
		{
			Tree* sibling = new Tree(_data);
			addSibling(sibling);
			return sibling;
		}

		/**
			Returns a pointer to a tree node's last sibling or a pointer to itself if no siblings are found.
			@return A pointer to the tree node's last sibling or a pointer to itself if no siblings are found.
			@see addSibling()
		*/
		Tree* getLastSibling()
		{
			if (nextSibling) return nextSibling->getLastSibling();
			else return this;
		}

		/**
			Removes a given child, whether it is the tree node's first child or a sibling of the first child.
			@param node A pointer to the child tree node to remove.
			@see addChild()
		*/
		void removeChild(Tree* node)
		{
			if (!firstChild) return;
			if (firstChild == node)
			{
				firstChild = node->nextSibling;
				return;
			}
			Tree* k = firstChild;
			while ((k->nextSibling) && (k->nextSibling != node)) k = k->nextSibling;
			if (!k->nextSibling) return;
			k->nextSibling = k->nextSibling->nextSibling;
		}
	};
}

#endif //_MDE_TREE_H_
