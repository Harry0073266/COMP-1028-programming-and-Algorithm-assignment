// Index.c







#include "dsir_common.h"
#include <stdlib.h>

// Compare two words. Return 1 if they are the same, otherwise return 0
static int same_word(const char *a,const char *b)
{
    int i=0;
    while(a[i]!='\0'&&b[i]!='\0'){
        if(a[i]!=b[i]){
            return 0;
        }
        i++;
    }
    return a[i]=='\0'&&b[i]=='\0';
}

// Search the index list for a word
static IndexEntry *find_entry(IndexEntry *head,const char *term)
{
    if(term==NULL){
        return NULL;
    }
    while(head!=NULL){
        if(same_word(head->term,term)){
            return head;
        }
        head=head->next;
    }
    return NULL;
}

// Create a new index entry and copy the word into it
static IndexEntry *make_entry(const char*term)
{
    IndexEntry *entry;
    int i=0;
    entry=malloc(sizeof(IndexEntry));
    if(entry==NULL){
        return NULL;
    }
    while(term[i]!='\0'&&i<DSIR_MAX_TERM-1){
        entry->term[i]=term[i];
        i++;
    }
    if(term[i]!='\0'){
        free(entry);
        return NULL;
    }
    entry->term[i]='\0';
    entry->postings=NULL;
    entry->next=NULL;
    return entry;
}

// Search a word's posting list for a document ID
static Posting *find_posting(Posting *head,int doc_id)
{
    while(head!=NULL){
        if(head->doc_id==doc_id){
            return head;
        }
        head=head->next;
    }
    return NULL;
}

// Create a posting for a document. The first frequency is 1
static Posting *make_posting(int doc_id)
{
    Posting *posting;
    posting=malloc(sizeof(Posting));
    if(posting==NULL){
        return NULL;
    }
    posting->doc_id=doc_id;
    posting->freq=1;
    posting->next=NULL;
    return posting;
}

// Add a word and document ID to the index. Update the frequency if this word is already in the document
static int add_term(IndexEntry **head,const char *term,int doc_id,int *is_new_posting)
{
    IndexEntry *entry;
    Posting *posting;
    entry=find_entry(*head,term);
    if(entry==NULL){
        entry=make_entry(term);
        if(entry==NULL){
            return 0;
        }
        entry->next=*head;
        *head=entry;
    }
    posting=find_posting(entry->postings,doc_id);
    if(posting!=NULL){                   // This word already has a posting for this document
        posting->freq++;
        *is_new_posting=0;
        return 1;
    }
    posting=make_posting(doc_id);
    if(posting==NULL){
        return 0;
    }
    posting->next=entry->postings;
    entry->postings=posting;
    *is_new_posting=1;
    return 1;
}

const IndexEntry *herald3to4and5(const IndexEntry *head,const char *term) //#
{
    if(term==NULL){
        return NULL;
    }
    while(head!=NULL){
        if(same_word(head->term,term)){
            return head;
        }
        head=head->next;
    }
    return NULL;
}

int herald3to6_terms(const IndexEntry *head) //#
{
    int count=0;
    while(head!=NULL){
        count++;
        head=head->next;
    }
    return count;
}

int herald3to6_postings(const IndexEntry *head) //#
{
    int count=0;
    while(head!=NULL){
        const Posting *posting=head->postings;
        while(posting!=NULL){
            count++;
            posting=posting->next;
        }
        head=head->next;
    }
    return count;
}

void herald3to7_free(IndexEntry **head) //#
{
    if(head==NULL){
        return;
    }
    IndexEntry *entry=*head;
    while(entry!=NULL){
        IndexEntry *next_entry=entry->next;
        Posting *posting=entry->postings;
        while(posting!=NULL){
            Posting *next_posting=posting->next;
            free(posting);
            posting=next_posting;
        }
        free(entry);
        entry=next_entry;
    }
    *head=NULL;
}

int herald3to7_build(IndexEntry **head,Document documents[],size_t document_count) //#
{
    size_t d;
    if(head==NULL ||(document_count>0&&documents==NULL)){
        return 0;
    }
    herald3to7_free(head); //#
    for(d=0;d<document_count;d++){
        const char *position;
        char term[DSIR_MAX_TERM];
        documents[d].total_terms=0;
        documents[d].unique_terms=0;
        if(documents[d].content==NULL){
            continue;
        }
        position=documents[d].content;
        while(herald2to3and4(&position,term)){ //#
            int is_new_posting;
            if(!add_term(head,term,documents[d].id,&is_new_posting)){
                herald3to7_free(head); //#
                return 0;
            }
            documents[d].total_terms++;
            if(is_new_posting){
                documents[d].unique_terms++;
            }
        }
    }
    return 1;
}
