/* my-unzip.c - decompress files made by my-zip */

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc < 2) {
        printf("my-unzip: file1 [file2 ...]\n");
        exit(1);
    }

    for (int i = 1; i < argc; i++) {
        /* "rb" = read binary because the file contains raw integers. */
        FILE *fp = fopen(argv[i], "rb");
        if (fp == NULL) {
            printf("my-unzip: cannot open file\n");
            exit(1);
        }

        int count;
        char character;

        /* Read one entry at a time until the file ends. */
        while (fread(&count, sizeof(int), 1, fp) == 1 &&
               fread(&character, sizeof(char), 1, fp) == 1) {
            for (int j = 0; j < count; j++) {
                printf("%c", character);
            }
        }

        fclose(fp);
    }

    return 0;
}