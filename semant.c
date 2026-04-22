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
    switch (v->kind) {
    case A_simpleVar: {
        E_enventry x = S_look(venv, v->u.simple);
        if (!x || x->kind != E_varEntry) {
            EM_error(v->pos, "undefined variable %s", S_name(v->u.simple));
            return expTy(NULL, Ty_Int());
        }
        return expTy(NULL, actual_ty(x->u.var.ty));
    }

    case A_fieldVar: {
        struct expty var = transVar(venv, tenv, v->u.field.var);
        Ty_ty t = actual_ty(var.ty);

        if (t->kind != Ty_record) {
            EM_error(v->pos, "not a record type");
            return expTy(NULL, Ty_Int());
        }

        Ty_fieldList fl = t->u.record;
        for (; fl; fl = fl->tail) {
            if (fl->head->name == v->u.field.sym)
                return expTy(NULL, fl->head->ty);
        }

        EM_error(v->pos, "field %s doesn't exist", S_name(v->u.field.sym));
        return expTy(NULL, Ty_Int());
    }

    case A_subscriptVar: {
        struct expty var = transVar(venv, tenv, v->u.subscript.var);
        struct expty idx = transExp(venv, tenv, v->u.subscript.exp);

        if (actual_ty(var.ty)->kind != Ty_array) {
            EM_error(v->pos, "not an array");
            return expTy(NULL, Ty_Int());
        }

        if (actual_ty(idx.ty)->kind != Ty_int) {
            EM_error(v->pos, "array index must be int");
        }

        return expTy(NULL, actual_ty(var.ty)->u.array);
    }
    }
    return expTy(NULL, Ty_Int());
}

struct expty transExp(S_table venv, S_table tenv, A_exp a) {
    switch (a->kind) {

    case A_intExp:
        return expTy(NULL, Ty_Int());

    case A_stringExp:
        return expTy(NULL, Ty_String());

    case A_nilExp:
        return expTy(NULL, Ty_Nil());

    case A_varExp:
        return transVar(venv, tenv, a->u.var);

    case A_opExp: {
        struct expty left = transExp(venv, tenv, a->u.op.left);
        struct expty right = transExp(venv, tenv, a->u.op.right);

        switch (a->u.op.oper) {
        case A_plusOp:
        case A_minusOp:
        case A_timesOp:
        case A_divideOp:
            if (actual_ty(left.ty)->kind != Ty_int ||
                actual_ty(right.ty)->kind != Ty_int) {
                EM_error(a->pos, "integer required");
            }
            return expTy(NULL, Ty_Int());

        case A_eqOp:
        case A_neqOp:
            if (!has_same_ty(left.ty, right.ty)) {
                EM_error(a->pos, "types do not match");
            }
            return expTy(NULL, Ty_Int());

        case A_ltOp:
        case A_leOp:
        case A_gtOp:
        case A_geOp:
            if (actual_ty(left.ty)->kind != actual_ty(right.ty)->kind) {
                EM_error(a->pos, "same type required");
            }
            return expTy(NULL, Ty_Int());
        }
    }

    case A_seqExp: {
        A_expList l = a->u.seq;
        Ty_ty t = Ty_Void();

        for (; l; l = l->tail) {
            struct expty e = transExp(venv, tenv, l->head);
            t = e.ty;
        }
        return expTy(NULL, t);
    }

    case A_assignExp: {
        struct expty var = transVar(venv, tenv, a->u.assign.var);
        struct expty exp = transExp(venv, tenv, a->u.assign.exp);

        if (!has_same_ty(var.ty, exp.ty)) {
            EM_error(a->pos, "assignment type mismatch");
        }

        return expTy(NULL, Ty_Void());
    }

    case A_ifExp: {
        struct expty test = transExp(venv, tenv, a->u.iff.test);
        struct expty then = transExp(venv, tenv, a->u.iff.then);

        if (actual_ty(test.ty)->kind != Ty_int)
            EM_error(a->pos, "if test must be int");

        if (a->u.iff.elsee) {
            struct expty elsee = transExp(venv, tenv, a->u.iff.elsee);
            if (!has_same_ty(then.ty, elsee.ty)) {
                EM_error(a->pos, "then and else type mismatch");
            }
            return expTy(NULL, then.ty);
        }

        return expTy(NULL, Ty_Void());
    }

    case A_whileExp: {
        struct expty test = transExp(venv, tenv, a->u.whilee.test);
        struct expty body = transExp(venv, tenv, a->u.whilee.body);

        if (actual_ty(test.ty)->kind != Ty_int)
            EM_error(a->pos, "while test must be int");

        if (actual_ty(body.ty)->kind != Ty_void)
            EM_error(a->pos, "while body must be void");

        return expTy(NULL, Ty_Void());
    }

    case A_letExp: {
        S_beginScope(venv);
        S_beginScope(tenv);

        A_decList d = a->u.let.decs;
        for (; d; d = d->tail)
            transDec(venv, tenv, d->head);

        struct expty body = transExp(venv, tenv, a->u.let.body);

        S_endScope(venv);
        S_endScope(tenv);

        return body;
    }

    default:
        return expTy(NULL, Ty_Int());
    }
}

void transDec(S_table venv, S_table tenv, A_dec d) {
    switch (d->kind) {

    case A_varDec: {
        struct expty init = transExp(venv, tenv, d->u.var.init);

        Ty_ty ty;
        if (d->u.var.typ) {
            ty = S_look(tenv, d->u.var.typ);
            if (!ty) {
                EM_error(d->pos, "undefined type %s", S_name(d->u.var.typ));
                ty = Ty_Int();
            }
            if (!has_same_ty(ty, init.ty)) {
                EM_error(d->pos, "type mismatch in var declaration");
            }
        } else {
            ty = init.ty;
        }

        S_enter(venv, d->u.var.var, E_VarEntry(ty));
        break;
    }

    default:
        break;
    }
}

Ty_ty transTy(S_table tenv, A_ty a) {
    switch (a->kind) {

    case A_nameTy: {
        Ty_ty t = S_look(tenv, a->u.name);
        if (!t) {
            EM_error(a->pos, "undefined type %s", S_name(a->u.name));
            return Ty_Int();
        }
        return t;
    }

    case A_arrayTy: {
        Ty_ty t = S_look(tenv, a->u.array);
        if (!t) {
            EM_error(a->pos, "undefined type %s", S_name(a->u.array));
            return Ty_Int();
        }
        return Ty_Array(t);
    }

    case A_recordTy: {
        Ty_fieldList fields = NULL, tail = NULL;

        for (A_fieldList fl = a->u.record; fl; fl = fl->tail) {
            Ty_ty t = S_look(tenv, fl->head->typ);
            if (!t) {
                EM_error(fl->head->pos, "undefined type %s", S_name(fl->head->typ));
                t = Ty_Int();
            }

            Ty_field f = Ty_Field(fl->head->name, t);
            if (!fields)
                fields = tail = Ty_FieldList(f, NULL);
            else {
                tail->tail = Ty_FieldList(f, NULL);
                tail = tail->tail;
            }
        }

        return Ty_Record(fields);
    }
    }

    return Ty_Int();
}