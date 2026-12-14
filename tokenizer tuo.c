// Tokenizer.c






#include"dsir_common.h"
#include<ctype.h>
int herald2to3and4(const char **position,char term[DSIR_MAX_TERM]) //#
{
    const char *p=*position;
    while(*p!='\0'){
        int length=0;
        int too_long=0;
        while(*p!='\0'&&!isalpha((unsigned char)*p)){
            p++;
        }
        if(*p=='\0'){
            break;
        }
        while(*p!='\0'&&isalpha((unsigned char)*p)){
            if(length<DSIR_MAX_TERM-1){
                term[length]=(char)tolower((unsigned char)*p);
                length++;
            }else{
                too_long=1;
            }
            p++;
        }
        if(!too_long){
            term[length]='\0';
            *position=p;
            return 1;
        }
    }
    *position=p;
    return 0;
}