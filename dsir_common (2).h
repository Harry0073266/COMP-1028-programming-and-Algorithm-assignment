/* ============================================================================
 * dsir_common.h —— 全组共享的数据结构与跨模块接口契约
 * Shared types + cross-module interface contract (one header for the whole group)
 * ----------------------------------------------------------------------------
 * 课程：COMP1028 Programming and Algorithms
 * 项目：Document Search and Information Retrieval System in C (Group Coursework)
 *
 * 【为什么要有这个文件】
 *   整个小组被拆成多个模块：文档加载(1)/分词(2)/索引(3,4)/查询处理(4)、
 *   相关性排序(5)、统计报表(6)、菜单界面(7)。要让"我写的功能 5/6"能和
 *   "组员写的加载/索引/菜单"无缝链接，所有人必须共用同一套结构体定义，
 *   以及一组明确声明的跨模块函数。这个头文件就是那份"契约"。
 *
 * 【模块分工】
 *   功能 1/2/3/4（加载、分词、建倒排索引）：其他组员实现。
 *       - 他们产出 Document / IndexEntry / Posting 结构体；
 *       - 他们实现下面声明的三个索引接口函数：
 *           index_find          按词条查索引
 *           index_term_count    唯一词条数
 *           index_posting_count 投递关系总数
 *   功能 5（相关性排序）：ranking.c    —— 只"消费" index_find + Posting。
 *   功能 6（统计报表）  ：reporting.c  —— 只"消费" Document + IndexEntry + 计数函数。
 *
 * 【集成方式】每个组员的 .c 文件都 #include 本头文件，最后统一链接：
 *     gcc -std=c11 -Wall -Wextra -O2 -o dsir.exe \
 *         loader.c tokenizer.c index.c query.c ranking.c reporting.c menu.c
 * ========================================================================== */

#ifndef DSIR_COMMON_H
#define DSIR_COMMON_H

#include <stddef.h>   /* size_t */

/* ---------------------------- 常量（统一约定） --------------------------- */
#define DSIR_MAX_FILENAME 512    /* 文件名/路径最大长度 */
#define DSIR_MAX_TERM     64     /* 单个词条最大长度   */
#define DSIR_MAX_QUERY    1024   /* 查询串最大长度     */
#define DSIR_MAX_RESULTS  256    /* 单次查询最多返回条数 */

/* ---------------------------- 核心结构体 --------------------------------- */

/* 投递记录：某个词出现在"哪篇文档 + 出现几次"，用单链表串起来。
 * 这是倒排索引的叶子节点，也是打分(5)时统计词频的直接来源。 */
typedef struct Posting {
    int  doc_id;              /* 出现在哪个文档 */
    int  freq;                /* 该词在此文档中的出现次数（词频） */
    struct Posting *next;     /* 指向下一条投递记录 */
} Posting;

/* 倒排索引的一个"词条表项"：term -> 投递链表；词条之间也用链表串联。 */
typedef struct IndexEntry {
    char  term[DSIR_MAX_TERM];/* 规范化后的词条 */
    Posting *postings;        /* 指向该词条的投递链表头 */
    struct IndexEntry *next;  /* 指向下一个词条 */
} IndexEntry;

/* 一篇文档的元信息（加载组员负责填充） */
typedef struct Document {
    int   id;                          /* 文档唯一编号 */
    char  filename[DSIR_MAX_FILENAME]; /* 文件名 */
    char  filepath[DSIR_MAX_FILENAME]; /* 完整路径 */
    int   total_terms;                 /* 总词数（含重复） */
    int   unique_terms;                /* 去重词条数 */
    char *content;                     /* 正文（堆内存，可为 NULL） */
    long  content_len;                 /* 正文字节数 */
} Document;

/* 一条检索结果（排序模块(5)负责填充，界面模块(7)负责展示） */
typedef struct Result {
    int    doc_id;                     /* 文档编号 */
    char   filename[DSIR_MAX_FILENAME];/* 文件名（由界面模块回填） */
    double score;                      /* 相关性得分 */
    int    matched_terms;              /* 命中几个不同的查询词 */
} Result;

/* ---------------------------------------------------------------------------
 * 跨模块接口 —— 由"索引"组员实现；排序(5)与报表(6)模块只调用、不实现。
 * 这里只声明、不定义，保证接口稳定，便于并行开发。
 * ------------------------------------------------------------------------- */
const IndexEntry *herald3to4and5(const IndexEntry *head, const char *term); //#
int herald3to6_terms(const IndexEntry *head); //#
int herald3to6_postings(const IndexEntry *head); //#

#endif /* DSIR_COMMON_H */