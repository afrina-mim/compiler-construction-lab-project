#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

extern int sem_errors;
void sem_analyze(Node *program);

#endif
