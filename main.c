#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "functions.h"

int main(int argc, char **argv) {
	if (argc < 2 && argc <= 1) {
		wrongsyntax("set|list|add|del|rep|clear");
		return 1;
	}

	if (argc < 2) {
		wrongsyntax("<command>");
		return 1;
	}

	if (strcmp(argv[1], "set") == 0) {
		return set(argc, argv);
	}

	char edval[512];
	FILE *ed = fopen("/dev/shm/editor", "r");
	if (!ed) {
		nonexist();
		return 1;
	}
	if (!fgets(edval, sizeof(edval), ed)) {
		fclose(ed);
		nonexist();
		return 1;
	}
	edval[strcspn(edval, "\n")] = 0;  // remove trailing newline
	fclose(ed);

	if (strcmp(argv[1], "list") == 0) return list(edval);
	if (strcmp(argv[1], "add") == 0) return add(argc, argv, edval);
	if (strcmp(argv[1], "del") == 0) return del(argc, argv, edval);
	if (strcmp(argv[1], "rep") == 0) return rep(argc - 2, argv + 2, edval);
	if (strcmp(argv[1], "clear") == 0) return clearfile(edval);

	wrongsyntax("set|list|add|del|rep|clear");
	return 1;
}

