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

Ty_ty actual_ty(Ty_ty ty)
{
    if(ty == NULL) 
    {
        fprintf(stderr, "NULL type error actual_ty()\n");
        return NULL;
    }
    // if(expire <= 0) 
    // {
    //     fprintf(stderr, "Cycling type error actual_ty()\n");
    //     return NULL;
    // }
    if(Ty_name != ty -> kind) return ty;
    if (!ty->u.name.ty) return ty;
    return actual_ty(ty -> u.name.ty);
}
int has_same_ty(Ty_ty ty1, Ty_ty ty2)
{
    ty1 = actual_ty(ty1);
    ty2 = actual_ty(ty2);

    if (!ty1 || !ty2) return 0;
    if (ty1 == ty2) return 1;
    if (ty1->kind == Ty_nil && ty2->kind == Ty_record) return 1;
    if (ty2->kind == Ty_nil && ty1->kind == Ty_record) return 1;
    return 0;
}
Ty_tyList makeFormalTyList(S_table tenv, A_fieldList afields)
{
    if(afields == NULL) return NULL;
    A_field afield = afields -> head;
    //S_symbol name = afield.name;
    S_symbol typ = afield -> typ;
    Ty_ty ty = (Ty_ty)S_look(tenv, typ);
    if (ty == NULL) {
        EM_error(afield->pos, "undefined type %s", S_name(typ));
        ty = Ty_Int(); 
    }
    return Ty_TyList(ty, makeFormalTyList(tenv, afields -> tail));
}
string type_msg(Ty_ty ty)
{
    ty = actual_ty(ty);
    if (!ty) return "unknown";
    switch (ty->kind) {
        case Ty_int: return "int";
        case Ty_string: return "string";
        case Ty_record: return "record";
        case Ty_array: return "array";
        case Ty_nil: return "nil";
        case Ty_void: return "void";
        case Ty_name: return "name";
    }
    return "unknown";
}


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
