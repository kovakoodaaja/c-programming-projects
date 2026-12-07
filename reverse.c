#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* One line of text */
typedef struct Node {
    char *line;    
    struct Node *next;
} Node;


/* Print error message */
void die(const char *message)
{
    fprintf(stderr, "%s\n", message);
    exit(1);
}


/* Print the "cannot open file" error */
void cannot_open(const char *filename)
{
    fprintf(stderr, "reverse: cannot open file '%s'\n", filename);
    exit(1);
}


 /* Return 1 if the two paths point to the same file, otherwise 0. */
 
int same_file(const char *path1, const char *path2)
{
    struct stat info1;
    struct stat info2;

    /* If either file does not exist yet they cannot be the same file */
    if (stat(path1, &info1) != 0 || stat(path2, &info2) != 0) {
        return 0;
    }

    return info1.st_dev == info2.st_dev && info1.st_ino == info2.st_ino;
}


/*
 * Read every line from 'input' and return them as a linked list
 * in reverse order. the last line of the input is first in the list.
 */
Node *read_lines(FILE *input)
{
    Node *head = NULL;
    char *line = NULL;
    size_t size = 0;

    while (getline(&line, &size, input) != -1) {
        Node *node = malloc(sizeof(Node));
        if (node == NULL) {
            die("malloc failed");
        }

        /* Make a copy of the line because getline() reuses buffer. */
        node->line = strdup(line);
        if (node->line == NULL) {
            die("malloc failed");
        }

        /* the new node in front of the list. */
        node->next = head;
        head = node;
    }

    /* getline() also returns -1 if it could not allocate memory. */
    if (ferror(input)) {
        die("reverse: error while reading input");
    }

    free(line);
    return head;
}


/* Print every line in the list to output. */
void print_lines(Node *head, FILE *output)
{
    for (Node *node = head; node != NULL; node = node->next) {
        fprintf(output, "%s", node->line);

        /* The last line of a file does not always end with \n */
        size_t length = strlen(node->line);
        if (length == 0 || node->line[length - 1] != '\n') {
            fprintf(output, "\n");
        }
    }
}


/* Free all the memory used by the list. */
void free_lines(Node *head)
{
    while (head != NULL) {
        Node *next = head->next;
        free(head->line);
        free(head);
        head = next;
    }
}


int main(int argc, char *argv[])
{
    FILE *input = stdin;
    FILE *output = stdout;

    if (argc > 3) {
        die("usage: reverse <input> <output>");
    }

    if (argc >= 2) {
        input = fopen(argv[1], "r");
        if (input == NULL) {
            cannot_open(argv[1]);
        }
    }

    if (argc == 3) {
        
        if (strcmp(argv[1], argv[2]) == 0 || same_file(argv[1], argv[2])) {
            die("reverse: input and output file must differ");
        }

        output = fopen(argv[2], "w");
        if (output == NULL) {
            cannot_open(argv[2]);
        }
    }

    Node *lines = read_lines(input);
    print_lines(lines, output);
    free_lines(lines);

    /* Close only the files opened ourselves and not stdin/stdout. */
    if (input != stdin) {
        fclose(input);
    }
    if (output != stdout) {
        fclose(output);
    }

    return 0;
}