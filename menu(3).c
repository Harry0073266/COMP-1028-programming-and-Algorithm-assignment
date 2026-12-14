// 主菜单，用户输入数字选择不同的功能  |  Users enter a number to choose an option from the main menu.
// 检查输入是否正确，并调用对应的函数  |  Check the input and call the corresponding function.
#include "dsir_common.h"
#include "persistence.h"
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Document *docs;  // 保存加载的文档  |  Store the loaded documents.
static int count;  // 文档数量  |  Number of documents.
static IndexEntry *index_head;  // 索引链表的头指针  |  Pointer to the first node in the index.
static int indexed;  // 0 表示未建索引，1 表示已经建立  |  0 means the index has not been built. 1 means it is ready.

enum InputStatus { INPUT_END, INPUT_OK, INPUT_TOO_LONG };

// 读取用户输入，如果输入太长就清除剩下的字符  |  Read the input and discard any extra characters if the line is too long.
static enum InputStatus lh_read_line(char *line, int size)
{
    if (!fgets(line, size, stdin)) return INPUT_END;
    char *newline = strchr(line, '\n');
    if (newline) {
        *newline = '\0';
        return INPUT_OK;
    }
    int ch = getchar();
    if (ch == '\n' || ch == EOF) return INPUT_OK;
    while ((ch = getchar()) != '\n' && ch != EOF) {}
    return INPUT_TOO_LONG;
}

static int lh_parse_number(const char *text, int min, int max, int *number)
{
    char *end;
    errno = 0;
    // 将输入的字符串转换成数字  |  Convert the input string to a number.
    long value = strtol(text, &end, 10);
    // 检查是否读到了数字，以及数字是否在允许的范围内  |  Check that a number was read and falls within the allowed range.
    if (end == text || errno == ERANGE || value < min || value > max) return 0;
    while (isspace((unsigned char)*end)) end++;
    if (*end) return 0;
    *number = (int)value;
    return 1;
}

static void lh_print_menu(void)
{
    puts("\n1. Load collection");
    puts("2. Build index");
    puts("3. Show statistics");
    puts("4. Search");
    puts("5. View document");
    puts("6. Save report");
    puts("7. Save index");
    puts("8. Load index");
    puts("9. Exit");
    printf("Choice: ");
}

// 重新加载文件或退出程序时释放之前申请的内存  |  Free the allocated memory when reloading documents or exiting.
static void lh_clear_collection(void)
{
    herald3to7_free(&index_head);          // 释放索引链表  |  Free the index linked list.
    herald1to7_freedocs(docs, count);      // 释放文档数组和正文占用的内存  |  Free the document array and the text of each document.
    index_head = NULL;
    docs = NULL;
    count = 0;
    indexed = 0;
}

static void lh_handle_load(void)
{
    char path[DSIR_MAX_FILENAME];
    printf("Document list [documents.txt]: ");
    enum InputStatus status = lh_read_line(path, sizeof path);
    if (status == INPUT_END) return;
    if (status == INPUT_TOO_LONG) {
        puts("List path is too long.");
        return;
    }

    int new_count = 0;
    Document *new_docs = herald1to7(*path ? path : "documents.txt", &new_count);
    if (!new_docs) {
        puts("Could not load a collection with readable documents.");
        return;
    }
    lh_clear_collection();
    docs = new_docs;
    count = new_count;
    printf("Loaded %d documents.\n", new_count);
}

static void lh_handle_build_index(void)
{
    // 没有加载文档就不能建立索引  |  Load documents before building the index.
    if (!count) {
        puts("Load a collection first.");
        return;
    }
    if (!herald3to7_build(&index_head, docs, (size_t)count)) {
        puts("Could not build the index.");
        return;
    }
    indexed = 1;
    puts("Index built.");
}

static void lh_handle_statistics(void)
{
    if (!count) {
        puts("Load a collection first.");
        return;
    }
    herald6to7_print(docs, count, index_head);
}

static void lh_handle_search(void)
{
    // 搜索前先检查索引是否已经建立  |  Check that the index is ready before searching.
    if (!indexed) {
        puts("Build the index first.");
        return;
    }

    char query[DSIR_MAX_QUERY];
    printf("Query: ");
    enum InputStatus status = lh_read_line(query, sizeof query);
    if (status == INPUT_END) return;
    if (status == INPUT_TOO_LONG) {
        puts("Query is too long.");
        return;
    }
    // 检查输入中有没有英文字母  |  Check whether the input contains any English letters.
    if (!strpbrk(query, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz")) {
        puts("Query contains no searchable words.");
        return;
    }

    char text[32];
    int limit = 5;
    printf("Top results [5], range 1-%d: ", DSIR_MAX_RESULTS);
    status = lh_read_line(text, sizeof text);
    if (status == INPUT_END) return;
    if (status == INPUT_TOO_LONG ||
        (*text && !lh_parse_number(text, 1, DSIR_MAX_RESULTS, &limit))) {
        puts("Invalid result limit.");
        return;
    }

    // 把用户输入的内容分成单词，重复的单词只保留一次  |  Split the input into words and keep each word only once.
    char terms[DSIR_MAX_QUERY / 2 + 1][DSIR_MAX_TERM];
    const char *term_ptrs[DSIR_MAX_QUERY / 2 + 1];
    int n_terms = 0;
    const char *pos = query;
    char t[DSIR_MAX_TERM];
    while (herald2to3and4(&pos, t)) {
        int dup = 0;
        for (int i = 0; i < n_terms; i++) {
            if (strcmp(terms[i], t) == 0) { dup = 1; break; }
        }
        if (!dup) {
            strcpy(terms[n_terms], t);
            term_ptrs[n_terms] = terms[n_terms];
            n_terms++;
        }
    }
    if (n_terms == 0) {
        puts("Query contains no searchable words.");
        return;
    }

    // 找出包含搜索关键词的文档，保存它们的编号  |  Save the IDs of documents that contain any of the search terms.
    int *doc_ids = malloc(count * sizeof(int));
    if (doc_ids == NULL) {
    puts("Memory allocation failed.");
    return;
    }
    int n_docs = herald4to7(index_head, query, doc_ids, count);
    if (n_docs == 0) {
        printf("Query: %s\nMatches: 0\nNo matching documents.\n", query);
        return;
    }

    // 计算每篇匹配文章的分数，并从高到低排序  |  Score each matching document and sort the scores from highest to lowest.
    Result *results = malloc(n_docs * sizeof(Result));

    if (results == NULL) {
    free(doc_ids);
    free(results);
    puts("Memory allocation failed.");
    return;
    }
    int n_results = herald5to4(index_head, term_ptrs, n_terms, doc_ids, n_docs, results);

    // 根据文档编号找到文件名，显示用户要求的前几条结果  |  Look up file names by document ID and show the requested number of top results.
    int shown = n_results < limit ? n_results : limit;
    for (int i = 0; i < shown; i++) {
        strcpy(results[i].filename, docs[results[i].doc_id - 1].filename);
    }
    printf("Query: %s\nMatches: %d\n", query, n_results);
    for (int i = 0; i < shown; i++) {
        printf("%d. [ID %d] %s | score %.0f | matched terms %d\n",
               i + 1, results[i].doc_id, results[i].filename,
               results[i].score, results[i].matched_terms);
    }
}

static void lh_handle_view_document(void)
{
    if (!count) {
        puts("Load a collection first.");
        return;
    }

    char text[32];
    int id;
    printf("Document ID (1-%d): ", count);
    enum InputStatus status = lh_read_line(text, sizeof text);
    if (status == INPUT_END) return;
    if (status == INPUT_TOO_LONG || !lh_parse_number(text, 1, count, &id)) {
        puts("Invalid document ID.");
        return;
    }

    const Document *doc = &docs[id - 1];
    FILE *article = fopen(doc->filepath, "r");
    if (!article) {
        printf("Cannot open document: %s\n", doc->filepath);
        return;
    }
    puts(doc->filepath);
    if (indexed)
        printf("Total terms: %d | Unique terms: %d\n", doc->total_terms, doc->unique_terms);
    char line[512];
    int has_text = 0;
    while (fgets(line, sizeof line, article)) {
        has_text = 1;
        fputs(line, stdout);
    }
    if (ferror(article)) puts("\nCould not finish reading the document.");
    else if (!has_text) puts("(Empty document)");
    else putchar('\n');
    fclose(article);
}

static void lh_handle_save_report(void)
{
    if (!count) {
        puts("Load a collection first.");
        return;
    }
    if (herald6to7_save(docs, count, index_head, "report.txt") != 0) {
        puts("Could not write report.txt.");
        return;
    }
    puts("Saved report.txt.");
}

static void lh_handle_save_index(void)
{
    if (!indexed) {
        puts("Build the index first.");
        return;
    }
    long bytes = 0;
    PersistStatus st = herald9to7_save("dsir_index.idx", docs, count, index_head, &bytes);
    if (st == DSIR_PERSIST_OK) {
        printf("Index saved successfully (%ld bytes).\n", bytes);
    } else {
        printf("Save failed: %s\n", herald9to7_strerror(st));
    }
}

static void lh_handle_load_index(void)
{
    Document *new_docs = NULL;
    int new_count = 0;
    IndexEntry *new_index = NULL;
    PersistStatus st = herald9to7_load("dsir_index.idx", &new_docs, &new_count, &new_index);
    if (st != DSIR_PERSIST_OK) {
        printf("Load failed: %s\n", herald9to7_strerror(st));
        return;
    }
    lh_clear_collection();
    docs = new_docs;
    count = new_count;
    index_head = new_index;
    indexed = 1;
    printf("Index reloaded: %d documents.\n", new_count);
}

int main(void)
{
    int running = 1;
    // 重复显示菜单，直到用户退出或输入结束  |  Keep showing the menu until the user exits or input ends.
    while (running && !feof(stdin) && !ferror(stdin)) {
        char line[64];
        int choice;
        lh_print_menu();
        enum InputStatus status = lh_read_line(line, sizeof line);
        if (status == INPUT_END) break;
        if (status == INPUT_TOO_LONG || !lh_parse_number(line, 1, 9, &choice)) {
            puts("Invalid choice. Enter a number from 1 to 9.");
            continue;
        }
        // 根据用户输入的数字调用对应的函数  |  Call the function that matches the user's menu choice.
        switch (choice) {
            case 1: lh_handle_load();         break;
            case 2: lh_handle_build_index();  break;
            case 3: lh_handle_statistics();   break;
            case 4: lh_handle_search();       break;
            case 5: lh_handle_view_document();break;
            case 6: lh_handle_save_report();  break;
            case 7: lh_handle_save_index();   break;
            case 8: lh_handle_load_index();   break;
            case 9: running = 0;              break;
        }
    }
    lh_clear_collection();
    return 0;
}
