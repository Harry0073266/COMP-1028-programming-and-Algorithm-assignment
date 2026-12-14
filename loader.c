// loader.c -- Part 1: document loading
//Reads a list file, one path per line. For each path the whole document is read into heap memory and ends with '\0'.
//It fills the Document metadata (id / filename / filepath / content / content_len).
//total_terms and unique_terms are filled in later, when the index is built (part 3).
 
#include "dsir_common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//Free the document array and the content inside it.
void herald1to7_freedocs(Document *docs, int count)
{
    if (docs == NULL) {
        return;
    }
    for (int i = 0; i < count; ++i) {
        free(docs[i].content);
        docs[i].content = NULL;
    }
    free(docs);
}

//Load the collection from the list file. Returns the document array, or NULL on failure.
Document *herald1to7(const char *list, int *count)
{
    FILE *input = fopen(list, "r");
    if (input == NULL) {
        return NULL;
    }

    Document *docs = NULL;
    char path[DSIR_MAX_FILENAME + 2];
    int used = 0;
    int failed = 0;

    while (fgets(path, sizeof path, input)) {
        size_t len = strcspn(path, "\r\n");
        if (len >= DSIR_MAX_FILENAME) {
            //Path too long: throw away the rest of this line. 
            if (!strchr(path, '\n')) {
                int ch;
                while ((ch = fgetc(input)) != '\n' && ch != EOF) {}
            }
            puts("Skipping an overlong document path.");
            continue;
        }
        path[len] = '\0';
        if (len == 0) {
            continue;
        }

        //Read the whole document.
        FILE *article = fopen(path, "rb");
        if (article == NULL) {
            printf("Cannot open document: %s\n", path);
            continue;
        }
        if (fseek(article, 0, SEEK_END) != 0) {
            fclose(article);
            failed = 1;
            break;
        }
        long size = ftell(article);
        if (size < 0) {
            fclose(article);
            failed = 1;
            break;
        }
        rewind(article);

        char *content = (char *)malloc((size_t)size + 1u);
        if (content == NULL) {
            fclose(article);
            failed = 1;
            break;
        }
        size_t n = fread(content, 1, (size_t)size, article);
        fclose(article);
        content[n] = '\0';   //end the text with NUL, so the tokenizer can scan it safely.

        //Make the document array one element bigger.
        Document *next = (Document *)realloc(docs, ((size_t)used + 1u) * sizeof(Document));
        if (next == NULL) {
            free(content);
            failed = 1;
            break;
        }
        docs = next;

        docs[used].id           = used + 1;
        docs[used].total_terms  = 0;
        docs[used].unique_terms = 0;
        docs[used].content      = content;
        docs[used].content_len  = (long)n;
        strcpy(docs[used].filepath, path);

        //The file name is what comes after the last path separator.
        int start = 0;
        for (int i = 0; path[i] != '\0'; ++i) {
            if (path[i] == '/' || path[i] == '\\') {
                start = i + 1;
            }
        }
        strcpy(docs[used].filename, path + start);
        used++;
    }

    if (ferror(input)) {
        failed = 1;
    }
    fclose(input);

    if (failed) {
        herald1to7_freedocs(docs, used);
        return NULL;
    }
    *count = used;
    return docs;
}
