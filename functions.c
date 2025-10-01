#include "functions.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void nonexist() {
	printf(
	    "[!] File does not exist. Set a file with 'set <filename>' "
	    "first.\n");
}

void wrongsyntax(const char *usage) {
	printf("[!] Invalid usage.\n[!] Usage: %s\n", usage);
}

int list(char *edval) {
	char str[256];
	int i = 1;

	FILE *fp = fopen(edval, "r");
	if (!fp) {
		printf("[!] File is empty\n");
		return 1;
	}

	while (fgets(str, sizeof(str), fp)) {
		printf("%d. %s", i, str);
		i++;
	}

	fclose(fp);
	return 0;
}

int add(int argc, char **argv, char *edval) {
	if (argc < 3) {
		wrongsyntax("add <text> OR add <line_number> <text>");
		return 1;
	}

	FILE *fp_check = fopen(edval, "a");
	if (!fp_check) {
		printf(
		    "[!] File does not exist. Set a file with 'set <filename>' "
		    "first.\n");
		return 1;
	}
	fclose(fp_check);

	int insert_line = 0;
	char *text_to_add;

	if (argc >= 4 && sscanf(argv[2], "%d", &insert_line) == 1) {
		text_to_add = argv[3];
	} else {
		text_to_add = argv[2];
	}

	if (insert_line == 0) {
		FILE *fp = fopen(edval, "a");
		fprintf(fp, "%s\n", text_to_add);
		fclose(fp);
		list(edval);
		return 0;
	}

	FILE *read_fp = fopen(edval, "r");
	FILE *temp = fopen("temp.txt", "w");
	char line[512];
	int current_line = 1;
	int inserted = 0;
	while (fgets(line, sizeof(line), read_fp)) {
		if (current_line == insert_line) {
			fprintf(temp, "%s\n", text_to_add);
			inserted = 1;
		}
		fputs(line, temp);
		current_line++;
	}
	if (!inserted) {
		fprintf(temp, "%s\n", text_to_add);
	}
	fclose(read_fp);
	fclose(temp);
	remove(edval);
	rename("temp.txt", edval);

	list(edval);
	return 0;
}

int del(int argc, char **argv, char *edval) {
	if (argc < 3) {
		wrongsyntax("del <line_number>");
		list(edval);
		return 1;
	}

	int line_to_delete = atoi(argv[2]);
	const char *tempfile = "temp.txt";

	FILE *fp = fopen(edval, "r");
	if (!fp) {
		nonexist();
		return 1;
	}

	FILE *temp = fopen(tempfile, "w");
	if (!temp) {
		perror("[!] Failed to open temp file");
		fclose(fp);
		return 1;
	}

	char str[512];
	int current_line = 1;
	while (fgets(str, sizeof(str), fp)) {
		if (current_line != line_to_delete) {
			fputs(str, temp);
		}
		current_line++;
	}

	fclose(fp);
	fclose(temp);

	if (remove(edval) != 0 || rename(tempfile, edval) != 0) {
		perror("[!] Failed to replace file");
		return 1;
	}

	printf("[!] Line %d deleted.\n", line_to_delete);
	list(edval);
	return 0;
}

int rep(int argc, char **argv, char *edval) {
	if (argc < 2) {
		printf("[!] Usage: rep <line> <line>\n");
		printf("[!] Usage: rep <:instance> <:instance>\n(you can also mix and match instance with line)\n");
		list(edval);
		return 1;
	}

	char arg1[1024];
	char arg2[1024];
	strncpy(arg1, argv[0], sizeof(arg1) - 1);
	arg1[sizeof(arg1) - 1] = 0;
	strncpy(arg2, argv[1], sizeof(arg2) - 1);
	arg2[sizeof(arg2) - 1] = 0;

	int arg1_literal = 0;
	int arg2_literal = 0;

	if (arg1[0] == ':') {
		arg1_literal = 1;
		memmove(arg1, arg1 + 1, strlen(arg1));
	}
	if (arg2[0] == ':') {
		arg2_literal = 1;
		memmove(arg2, arg2 + 1, strlen(arg2));
	}

	int arg1_num = !arg1_literal;
	int arg2_num = !arg2_literal;

	FILE *fp;
	fp = fopen(edval, "r");
	if (!fp) {
		printf("[!] File not found\n");
		list(edval);
		return 1;
	}

	char **lines = NULL;
	size_t line_count = 0;
	char *buf = NULL;
	size_t bufsize = 0;
	while (getline(&buf, &bufsize, fp) != -1) {
		if (buf[strlen(buf) - 1] == '\n') {
			buf[strlen(buf) - 1] = 0;
		}
		lines = realloc(lines, sizeof(char *) * (line_count + 1));
		lines[line_count] = strdup(buf);
		line_count++;
	}


	if (arg1_num && arg2_num) {
		int n = atoi(arg1);
		int m = atoi(arg2);
		if (n < 1 || n > (int)line_count || m < 1 ||
		    m > (int)line_count) {
			printf("[!] Invalid line number\n");
			goto cleanup;
		}
		free(lines[n - 1]);
		lines[n - 1] = strdup(lines[m - 1]);
		printf("[!] Line %d replaced with contents of line %d\n", n, m);
	} else if (arg1_num && arg2_literal) {
		int n = atoi(arg1);
		if (n < 1 || n > (int)line_count) {
			printf("[!] Invalid line number\n");
			goto cleanup;
		}
		free(lines[n - 1]);
		lines[n - 1] = strdup(arg2);
		printf("[!] Line %d replaced with literal '%s'\n", n, arg2);
	} else if (arg1_literal) {
		int replaced = 0;
		size_t i;
		for (i = 0; i < line_count; i++) {
			char *line = lines[i];
			// Skip leading whitespace for matching
			char *search_start = line;
			while (*search_start == ' ' || *search_start == '\t')
				search_start++;

			char *pos = strstr(search_start, arg1);
			while (pos) {
				size_t newlen = strlen(lines[i]) +
						strlen(arg2) - strlen(arg1) + 1;
				char *newline = malloc(newlen);

				size_t prefix_len = pos - lines[i];
				strncpy(newline, lines[i], prefix_len);
				newline[prefix_len] = 0;

				strcat(newline, arg2);
				strcat(newline, pos + strlen(arg1));

				free(lines[i]);
				lines[i] = newline;
				replaced++;

				// continue searching in the same line after
				// replacement
				search_start =
				    lines[i] + prefix_len + strlen(arg2);
				pos = strstr(search_start, arg1);
			}
		}
		if (replaced) {
			printf(
			    "[!] All instances of '%s' replaced with literal "
			    "'%s'\n",
			    arg1, arg2);
		} else {
			printf("[!] No instances of '%s' found\n", arg1);
		}
	}

	fp = fopen(edval, "w");
	size_t i;
	for (i = 0; i < line_count; i++) {
		fprintf(fp, "%s\n", lines[i]);
		free(lines[i]);
	}
	free(lines);
	fclose(fp);

	list(edval);
	return 0;

cleanup:
	for (i = 0; i < line_count; i++) {
		free(lines[i]);
	}
	free(lines);
	list(edval);
	return 1;
}

int set(int argc, char **argv) {
	if (argc < 3) {
		wrongsyntax("set <filename>");
		return 1;
	}

	FILE *fp = fopen("/dev/shm/editor", "w");
	if (!fp) {
		perror("[!] Failed to open editor file");
		return 1;
	}

	fprintf(fp, "%s", argv[2]);
	fclose(fp);

	printf("[!] %s set for editing\n", argv[2]);
	return 0;
}

int clearfile(char *edval) {
	FILE *fp = fopen(edval, "w");
	if (!fp) {
		nonexist();
		return 1;
	}
	fclose(fp);
	printf("[!] File cleared.\n");
	return 0;
}

