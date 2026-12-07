/* punzip.c - parallel unzip: decompress files made by pzip or my-zip using threads */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

/* Everything one thread needs: input file and result. */
typedef struct {
    FILE *fp;
    char *text;
    size_t length;
    size_t capacity;
} Job;


/* Print a error message and stop the program with exit 1. */
void die(const char *message)
{
    printf("%s\n", message);
    exit(1);
}

/*
Read the whole file into memory with one fread() call and return it.
The size of the file is stored in *size.
 */
char *read_whole_file(FILE *fp, long *size)
{
    fseek(fp, 0, SEEK_END);
    *size = ftell(fp);
    rewind(fp);

    char *data = malloc(*size + 1);   /* +1 so an empty file also works */
    if (data == NULL) {
        die("punzip: malloc failed");
    }

    if (fread(data, 1, *size, fp) != (size_t) *size) {
        die("punzip: cannot read file");
    }
    return data;
}


/* Add one character to the end of the job's text buffer. */
void add_char(Job *job, char c)
{
    /* If the buffer is full, make it twice as big. */
    if (job->length == job->capacity) {
        if (job->capacity == 0) {
            job->capacity = 4096;
        } else {
            job->capacity = job->capacity * 2;
        }

        job->text = realloc(job->text, job->capacity);
        if (job->text == NULL) {
            die("punzip: malloc failed");
        }
    }

    job->text[job->length] = c;
    job->length++;
}


/* decompress one file into job->text. */
void *decompress_file(void *arg)
{
    Job *job = (Job *) arg;

    long size;
    char *data = read_whole_file(job->fp, &size);

    /* Every entry is 5 bytes: 4 bytes of count, then 1 character. */
    for (long i = 0; i + 5 <= size; i += 5) {
        int count;
        memcpy(&count, &data[i], sizeof(int));   /* copy the 4 bytes into int */
        char character = data[i + 4];

        for (int j = 0; j < count; j++) {
            add_char(job, character);
        }
    }

    free(data);
    return NULL;
}


int main(int argc, char *argv[])
{
    if (argc < 2) {
        die("punzip: file1 [file2 ...]");
    }

    int file_count = argc - 1;

    /* One Job and one thread for every file. */
    Job *jobs = malloc(file_count * sizeof(Job));
    pthread_t *threads = malloc(file_count * sizeof(pthread_t));
    if (jobs == NULL || threads == NULL) {
        die("punzip: malloc failed");
    }

    /* Open all files first so a missing file is noticed before any work. */
    for (int i = 0; i < file_count; i++) {
        /* file contains raw integers. */
        jobs[i].fp = fopen(argv[i + 1], "rb");
        if (jobs[i].fp == NULL) {
            die("punzip: cannot open file");
        }
        jobs[i].text = NULL;
        jobs[i].length = 0;
        jobs[i].capacity = 0;
    }

    /* Start one thread per file. They all run at the same time. */
    for (int i = 0; i < file_count; i++) {
        if (pthread_create(&threads[i], NULL, decompress_file, &jobs[i]) != 0) {
            die("punzip: cannot create thread");
        }
    }

    /* Wait until every thread has finished. */
    for (int i = 0; i < file_count; i++) {
        pthread_join(threads[i], NULL);
    }

    /* Print the results in file order. Only the main thread writes. */
    for (int i = 0; i < file_count; i++) {
        fwrite(jobs[i].text, sizeof(char), jobs[i].length, stdout);
    }

    /* Clean up. */
    for (int i = 0; i < file_count; i++) {
        fclose(jobs[i].fp);
        free(jobs[i].text);
    }
    free(jobs);
    free(threads);

    return 0;
}