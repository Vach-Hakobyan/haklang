#include "ast.h"
#include <stdlib.h>
void expr_free(Expr*e){if(!e)return;expr_free(e->left);expr_free(e->right);free(e->text);for(size_t i=0;i<e->arg_count;i++)expr_free(e->args[i]);free(e->args);for(size_t i=0;i<e->arg_count;i++)free(e->keys?e->keys[i]:NULL);free(e->keys);free(e);}
void stmt_free(Stmt*s){if(!s)return;expr_free(s->expr);expr_free(s->target);stmt_free(s->step);stmt_free(s->body);stmt_free(s->alternative);stmt_free(s->init);for(size_t i=0;i<s->count;i++)stmt_free(s->items[i]);free(s->items);for(size_t i=0;i<s->param_count;i++)free(s->params[i]);free(s->params);free(s->name);free(s);}
