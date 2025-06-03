#include <stdio.h>
#include "load.h"

extern fd_globals g;

void
dump_tree(NameTree *t, i16 i)
{
	if (t->nodes[i].left != -1) {
		dump_tree(t, t->nodes[i].left);
	}
	printf("%s\n", t->buf->data + t->nodes[i].offset);
	if (t->nodes[i].right != -1) {
		dump_tree(t, t->nodes[i].right);
	}
}

int
main(int args, char *argv[])
{
	char buf[1024];

	if (init_trees(1024, 100, 100, 100) != 0) {
		printf("init_trees failed\n");
		return 1;
	}

	while (fgets(buf, sizeof(buf), stdin) != 0) {
		if (add_tree_node(&g.cls_tree, buf) == -1) {
			printf("failed to add string \"%s\" to tree\n", buf);
		}
	}


	/* dump out tree */
	dump_tree(&g.cls_tree, g.cls_tree.top_node);

	return 0;
}

