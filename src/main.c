#include "parser/parser.h"
#include "interpreter/interpreter.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char**argv){if(argc!=2){fprintf(stderr,"usage: %s <file.hk>\n",argv[0]);return 2;}FILE*f=fopen(argv[1],"rb");if(!f){perror(argv[1]);return 1;}if(fseek(f,0,SEEK_END)){fclose(f);return 1;}long z=ftell(f);rewind(f);if(z<0){fclose(f);return 1;}char*src=malloc((size_t)z+1);if(!src){fclose(f);return 1;}size_t n=fread(src,1,(size_t)z,f);fclose(f);src[n]=0;Parser p;parser_init(&p,src,n,argv[1]);Stmt*tree=parser_program(&p);Interpreter i;interpreter_init(&i,argv[1]);int ok=!p.failed&&interpreter_run(&i,tree);stmt_free(tree);interpreter_free(&i);free(src);return ok?0:1;}
