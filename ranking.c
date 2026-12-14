
//Function 5: Relevance ranking deterministic scoring (at least consider word frequency); person in charge:HUANG HAOXUAN ID: 20907762
#include <stdio.h>
#include <stdlib.h>
#include "dsir_common.h"


// scoringtool: A tool for assigning scores to keywords within a specified document.
//  The custom function "scoringtool" operates as follows: 
//Check the number of occurrences of a keyword in the document, Appears n times = +n points; Doesn't appear = 0 points
double scoringtool(const IndexEntry *a, const char *b, int c)
                                                                                // a：倒排索引的链表头（索引组员建好，我只读不建） :English Head of the linked list for the inverted index (the index components have already been built; I only perform read operations, not construction)
                                                                                // b：要查的关键词 term（查哪个词）
                                                                                // c：要打分的文档编号 doc_id（算哪篇文章的分数）  :The keyword to search for (which term to look up)
{
    const IndexEntry *d = herald3to4and5(a, b); //#                                     // d：查到的词条表项指针；词不存在则为 NULL :Pointer to the found dictionary entry; NULL if the term does not exist
    if (d == NULL)
        return 0.0;                           // 关键词不在索引里 => 0 分 : Keyword not in index =>0 points

    const Posting *e;                                                            // e：遍历投递链表用的指针 : A pointer used for traversing the submission linked list
    for (e = d->postings; e != NULL; e = e->next) {
        if (e->doc_id == c)
            return (double)e->freq;                                              // 该文档出现 n 次 => 返回 n 分 :If the document appears n times => return n points
    }

    return 0.0;                               // 该文档没出现这个关键词 => 0 分 :This keyword does not appear in the document => 0 points
}
//---------------------------------------------------------------------------------------------------------------------------------//功能分割mark计算工具上面计算分数下面mark排序:Functional breakdown and scoring tool: calculates scores at the top and ranks items based on those scores at the bottom.
        

                                                                                 // f：排序比较函数（给 qsort 用）。分数高的排前面；同分按文档 ID 升序 :Comparison function for sorting (for use with `qsort`). Higher scores come first; for equal scores, sort by document ID in ascending order.
static int f(const void *g, const void *h)
                                                                                  // g：指向第一个待比较 Result 的指针 :A pointer to the first Result to be compared
                                                                                 // h：指向第二个待比较 Result 的指针 :A pointer to the second Result to be compared
{
    if (((const Result *)g)->score < ((const Result *)h)->score) return  1;  // g 分低 => 排后面 :Low score => ranked further back
    if (((const Result *)g)->score > ((const Result *)h)->score) return -1;  // g 分高 => 排前面 :Higher score => ranked higher
    return ((const Result *)g)->doc_id - ((const Result *)h)->doc_id;        // 同分 => ID 小的排前面: In case of a tie, the one with the smaller ID comes first.
}

                                                                                 // i：排序入口。给候选文档逐个算总分，再按分数降序排好，填进结果数组 : Sorting entry point. Calculate a total score for each candidate document, sort them in descending order based on these scores, and populate the result array.
int herald5to4(const IndexEntry *j, const char *const k[], int l, //#
      const int m[], int n, Result *o)
                                                                                 // j：倒排索引链表头（索引组员建好，只读） :Inverted index linked-list head (created by index members; read-only)
                                                                                 // k：查询词数组（查询组员分好词后传入） :Array of query terms (passed in after the query has been tokenized)
                                                                                 // l：查询词个数 :Number of query terms
                                                                                 // m：候选文档编号数组:Array of candidate document IDs
                                                                                 // n：候选文档个数: Number of candidate documents:
                                                                                 // o：输出结果数组（调用方分配好空间） :Output result array (with space pre-allocated by the caller)
{
    int p;                                                                        // p：循环变量，遍历候选文档:Loop variable, iterating through candidate documents
    for (p = 0; p < n; ++p) {
        o[p].doc_id        = m[p];           // 记录文档编号:Record Document Number
        o[p].score         = 0.0;            // 总分先清零:Reset the total score to zero
        o[p].matched_terms = 0;              // 命中数先清零:Reset the hit count to zero.
        o[p].filename[0]   = '\0';           // 文件名留空，界面组员回填:Leave the filename blank; the interface team members will fill it in.

        int q;                                                                   // q：循环变量，遍历查询词:Loop variable, iterating through query terms
        for (q = 0; q < l; ++q) {
            double r = scoringtool(j, k[q], m[p]);                              // r：单个关键词的得分:Score for an individual keyword
            o[p].score += r;                 // 直接累加进结果里的总分:Total score added directly into the result
            if (r > 0.0)
                ++o[p].matched_terms;        // 命中 => 结果里的命中数 +1:Hit => Increment the hit count in the results by 1
        }
    }

    qsort(o, (size_t)n, sizeof(Result), f);  // 按 f 规则：分数降序:Apply rule f: Sort by score in descending order
    return n;                                // 返回结果条数:Number of returned results
}