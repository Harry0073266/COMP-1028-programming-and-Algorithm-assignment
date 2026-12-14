
//Function 5: Relevance ranking deterministic scoring (at least consider word frequency); person in charge:HUANG HAOXUAN ID: 20907762
#include <stdio.h>
#include <stdlib.h>
#include "dsir_common.h"


// scoringtool: A tool for assigning scores to keywords within a specified document.
//  The custom function "scoringtool" operates as follows: 
//Check the number of occurrences of a keyword in the document, Appears n times = +n points; Doesn't appear = 0 points
double scoringtool(const IndexEntry *a, const char *b, int c)
                                                                                // a：倒排索引的链表头（索引组员建好，我只读不建）
                                                                                // b：要查的关键词 term（查哪个词）
                                                                                // c：要打分的文档编号 doc_id（算哪篇文章的分数）
{
    const IndexEntry *d = herald3to4and5(a, b); //#                                     // d：查到的词条表项指针；词不存在则为 NULL
    if (d == NULL)
        return 0.0;                           // 关键词不在索引里 → 0 分

    const Posting *e;                                                            // e：遍历投递链表用的指针
    for (e = d->postings; e != NULL; e = e->next) {
        if (e->doc_id == c)
            return (double)e->freq;                                              // 该文档出现 n 次 => 返回 n 分
    }

    return 0.0;                               // 该文档没出现这个关键词 → 0 分
}
//---------------------------------------------------------------------------------------------------------------------------------//功能分割mark计算工具上面计算分数下面mark排序
        

                                                                                 // f：排序比较函数（给 qsort 用）。分数高的排前面；同分按文档 ID 升序 
static int f(const void *g, const void *h)
                                                                                  // g：指向第一个待比较 Result 的指针
                                                                                 // h：指向第二个待比较 Result 的指针
{
    if (((const Result *)g)->score < ((const Result *)h)->score) return  1;  // g 分低 => 排后面
    if (((const Result *)g)->score > ((const Result *)h)->score) return -1;  // g 分高 => 排前面
    return ((const Result *)g)->doc_id - ((const Result *)h)->doc_id;        // 同分 => ID 小的排前面
}

                                                                                 // i：排序入口。给候选文档逐个算总分，再按分数降序排好，填进结果数组 
int herald5to4(const IndexEntry *j, const char *const k[], int l, //#
      const int m[], int n, Result *o)
                                                                                 // j：倒排索引链表头（索引组员建好，只读）
                                                                                 // k：查询词数组（查询组员分好词后传入）
                                                                                 // l：查询词个数
                                                                                 // m：候选文档编号数组
                                                                                 // n：候选文档个数
                                                                                 // o：输出结果数组（调用方分配好空间）
{
    int p;                                                                        // p：循环变量，遍历候选文档
    for (p = 0; p < n; ++p) {
        o[p].doc_id        = m[p];           // 记录文档编号
        o[p].score         = 0.0;            // 总分先清零
        o[p].matched_terms = 0;              // 命中数先清零
        o[p].filename[0]   = '\0';           // 文件名留空，界面组员回填

        int q;                                                                   // q：循环变量，遍历查询词
        for (q = 0; q < l; ++q) {
            double r = scoringtool(j, k[q], m[p]);                              // r：单个关键词的得分
            o[p].score += r;                 // 直接累加进结果里的总分
            if (r > 0.0)
                ++o[p].matched_terms;        // 命中 => 结果里的命中数 +1
        }
    }

    qsort(o, (size_t)n, sizeof(Result), f);  // 按 f 规则：分数降序
    return n;                                // 返回结果条数
}