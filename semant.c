#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "util.h"
#include "errormsg.h"
#include "symbol.h"
#include "absyn.h"
#include "types.h"
#include "env.h"
#include "semant.h"

Ty_ty actual_ty(Ty_ty ty);
int has_same_ty(Ty_ty ty1, Ty_ty ty2);
Ty_tyList makeFormalTyList(S_table tenv, A_fieldList afields);
string type_msg(Ty_ty ty);


void SEM_transProg(A_exp exp) {
    S_table tenv = E_base_tenv();
    S_table venv = E_base_venv();
    transExp(venv, tenv, exp);
}

struct expty transVar(S_table venv, S_table tenv, A_var v) {
    (void)venv;
    (void)tenv;
    (void)v;
    return expTy(NULL, Ty_Int());
}

struct expty transExp(S_table venv, S_table tenv, A_exp a) {
    (void)venv;
    (void)tenv;
    (void)a;
    return expTy(NULL, Ty_Void());
}

void transDec(S_table venv, S_table tenv, A_dec d) {
    (void)venv;
    (void)tenv;
    (void)d;
}

Ty_ty transTy(S_table tenv, A_ty a) {
    (void)tenv;
    (void)a;
    return Ty_Int();
}

Ty_ty actual_ty(Ty_ty ty) {
    return ty;
}

int has_same_ty(Ty_ty ty1, Ty_ty ty2) {
    return ty1 == ty2;
}

Ty_tyList makeFormalTyList(S_table tenv, A_fieldList afields) {
    (void)tenv;
    (void)afields;
    return NULL;
}

string type_msg(Ty_ty ty) {
    (void)ty;
    return "type";
}