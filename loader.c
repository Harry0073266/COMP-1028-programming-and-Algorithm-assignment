/* loader.c -- 功能1：文档加载
 * 读取清单文件，逐行得到文档路径，把每篇文档正文读进堆内存并以 '\0' 结尾，
 * 填好 Document 元数据（id / filename / filepath / content / content_len）。
 * total_terms 与 unique_terms 由建索引(功能3)阶段回填。
 */
#include "dsir_common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 释放文档数组及其内部 content */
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

/* 从清单文件加载文档集合。成功返回文档数组，失败返回 NULL。 */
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
            /* 路径过长：丢弃本行剩余字符 */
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

        /* 读入整篇正文 */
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
        content[n] = '\0';   /* 保证正文以 NUL 结尾，供分词器安全扫描 */

        /* 扩容文档数组 */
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

        /* 取最后一个路径分隔符之后作为文件名 */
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
