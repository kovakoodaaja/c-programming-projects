/* pzip.c - parallel zip: compress files with run-length encoding with threads */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

/* count copies of character. */
typedef struct {
    int count;
    char character;
} Run;

/* Everything one thread needs: input file and result. */
typedef struct {
    FILE *fp;
    Run *runs;
    int run_count;
    int capacity;
} Job;


/* Print a error message and stop the program with exit 1. */
void die(const char *message)
{
    printf("%s\n", message);
    exit(1);
}

/*
Read the whole file into memory with fread() call and return it.
The size of the file is stored in *size.
 */
char *read_whole_file(FILE *fp, long *size)
{
    fseek(fp, 0, SEEK_END);
    *size = ftell(fp);
    rewind(fp);

    char *data = malloc(*size + 1);   /* +1 so a empty file also works */
    if (data == NULL) {
        die("pzip: malloc failed");
    }

    if (fread(data, 1, *size, fp) != (size_t) *size) {
        die("pzip: cannot read file");
    }
    return data;
}

/* Add a new run to the end of the job's list. */
void add_run(Job *job, char c)
{
    /* If the list is full then make it twice as big. */
    if (job->run_count == job->capacity) {
        if (job->capacity == 0) {
            job->capacity = 1024;
        } else {
            job->capacity = job->capacity * 2;
        }

        job->runs = realloc(job->runs, job->capacity * sizeof(Run));
        if (job->runs == NULL) {
            die("pzip: malloc failed");
        }
    }
    job->runs[job->run_count].count = 1;
    job->runs[job->run_count].character = c;
    job->run_count++;
}

/*
compress one file into job->runs.
pthread_create() can only pass one pointer to the thread, so all the
information is packed into a Job struct.
 */
void *compress_file(void *arg)
{
    Job *job = (Job *) arg;

    long size;
    char *data = read_whole_file(job->fp, &size);

    for (long i = 0; i < size; i++) {
        char c = data[i];

        /* Same character as in the last run: make that run longer. */
        if (job->run_count > 0 && job->runs[job->run_count - 1].character == c) {
            job->runs[job->run_count - 1].count++;
        } else {
            /* A different character: start a new run. */
            add_run(job, c);
        }
    }

    free(data);
    return NULL;
}

/*
Copy one run into the output buffer at position *pos, in the zip format:
4 bytes of count, then 1 byte of character. *pos moves forward by 5.
*/
void put_run(char *output, long *pos, Run run)
{
    memcpy(&output[*pos], &run.count, sizeof(int));
    output[*pos + 4] = run.character;
    *pos = *pos + 5;
}


int main(int argc, char *argv[])
{
    if (argc < 2) {
        die("pzip: file1 [file2 ...]");
    }

    int file_count = argc - 1;

    /* One Job and one thread for every file. */
    Job *jobs = malloc(file_count * sizeof(Job));
    pthread_t *threads = malloc(file_count * sizeof(pthread_t));
    if (jobs == NULL || threads == NULL) {
        die("pzip: malloc failed");
    }

    /* Open all files first, so a missing file is noticed before any work. */
    for (int i = 0; i < file_count; i++) {
        jobs[i].fp = fopen(argv[i + 1], "r");
        if (jobs[i].fp == NULL) {
            die("pzip: cannot open file");
        }
        jobs[i].runs = NULL;
        jobs[i].run_count = 0;
        jobs[i].capacity = 0;
    }

    /* Start one thread per file. They all run at the same time. */
    for (int i = 0; i < file_count; i++) {
        if (pthread_create(&threads[i], NULL, compress_file, &jobs[i]) != 0) {
            die("pzip: cannot create thread");
        }
    }

    /* Wait until every thread has finished. */
    for (int i = 0; i < file_count; i++) {
        pthread_join(threads[i], NULL);
    }

    /*
    Collect the output in one buffer and write it with a single fwrite()
    at the end. Same reason in read_whole_file: one big call instead
    of millions of small ones. Every run takes 5 bytes, so 5 bytes per
    run is always enough space.
    */
    long total_runs = 0;
    for (int i = 0; i < file_count; i++) {
        total_runs += jobs[i].run_count;
    }

    char *output = malloc(total_runs * 5 + 1);
    if (output == NULL) {
        die("pzip: malloc failed");
    }
    long pos = 0;   /* how many bytes of output are ready */

    /*
    Go through the runs in file order. pending is the run that has not
    been saved yet. It is kept back because the next file might start
    with the same character, and then the two runs must become one.
    */
    Run pending;
    pending.count = 0;

    for (int i = 0; i < file_count; i++) {
        for (int j = 0; j < jobs[i].run_count; j++) {
            Run run = jobs[i].runs[j];

            if (pending.count > 0 && pending.character == run.character) {
                /* Same character continues (only happens between files). */
                pending.count += run.count;
            } else {
                if (pending.count > 0) {
                    put_run(output, &pos, pending);
                }
                pending = run;
            }
        }
    }

    /* The very last run is still waiting. */
    if (pending.count > 0) {
        put_run(output, &pos, pending);
    }

    fwrite(output, 1, pos, stdout);
    free(output);

    /* Clean up. */
    for (int i = 0; i < file_count; i++) {
        fclose(jobs[i].fp);
        free(jobs[i].runs);
    }
    free(jobs);
    free(threads);

    return 0;
}