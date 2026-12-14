//功能6  统计报表：负责人HUANG HAOXUAN ID:20907762
#include <stdio.h>
#include "dsir_common.h"

/* reportingtool：统计报表的"小弟工具(自定义函数工具)"。
 * 逻辑：汇总集合统计（文档数/总词数/唯一词条/投递数）+ 打印每篇文档统计 */
int herald6to7_print(const Document *a, int b, const IndexEntry *c) //#
                                                                           // a：文档数组（加载组员填好，只读）
                                                                           // b：文档个数
                                                                           // c：倒排索引链表头（索引组员建好，只读）
{
    long d = 0;                                                           // d：累加所有文档的总词数 total_terms
    int e;                                                                // e：循环变量，遍历每篇文档
    for (e = 0; e < b; ++e)
        d += a[e].total_terms;

    printf(" <<<Collection statistics>>> \n");
    printf("documents    : %d\n", b);                        // 文档数
    printf("total terms  : %ld\n", d);                       // 总词数（含重复）
    printf("unique terms : %d\n", herald3to6_terms(c)); //#      // 唯一词条数（来自索引）
    printf("postings     : %d\n", herald3to6_postings(c)); //#   // 投递关系总数（来自索引）
    printf("\n");

    printf(" <<<Per-document statistics>>> \n");
    for (e = 0; e < b; ++e) {
        printf("doc %d  %-24s  total=%d  unique=%d\n",
               a[e].id, a[e].filename, a[e].total_terms, a[e].unique_terms);
    }
    return 0;                            // 成功返回 0
}

                                                                            // f：把统计结果保存到文件(report.txt)
int herald6to7_save(const Document *g, int h, const IndexEntry *i, const char *j) //#
                                                                           // g：文档数组（只读）
                                                                          // h：文档个数
                                                                        // i：倒排索引链表头（只读）
                                                                           // j：输出文件路径       ("report.txt")
{
    FILE *k = fopen(j, "w");                                             // k：输出文件指针
    if (k == NULL)
        return -1;                       // 打不开文件 → 返回 -1

    long l = 0;                                                                // l：累加所有文档的总词数
    int m;                                                                   // m：循环变量，遍历每篇文档
    for (m = 0; m < h; ++m)
        l += g[m].total_terms;

    fprintf(k, "documents,%d\n", h);
    fprintf(k, "total_terms,%ld\n", l);
    fprintf(k, "unique_terms,%d\n", herald3to6_terms(i)); //#
    fprintf(k, "postings,%d\n", herald3to6_postings(i)); //#
    for (m = 0; m < h; ++m)
        fprintf(k, "%d,%s,%d,%d\n", g[m].id, g[m].filename,
                g[m].total_terms, g[m].unique_terms);

    fclose(k);
    return 0;                            // 成功返回 0
}  