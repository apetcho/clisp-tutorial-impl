#include<assert.h>
#include<ctype.h>
#include<stdarg.h>
#include<stdbool.h>
#include<stddef.h>
#include<stdint.h>
#include<stdlib.h>
#include<string.h>
#include<stdio.h>


#define MLISP_MEMSIZE     (1024 * 64)

#define MLISP_ROOT_END ((void *)-1)

#define MLISP_ADD_ROOT(size)                         \
    void *mlisp_root_ADD_ROOT[size + 2];             \
    mlisp_root_ADD_ROOT[0] = root;                   \
    for (int i = 1; i <= size; i++)                  \
        mlisp_root_ADD_ROOT[i] = NULL;               \
    mlisp_root_ADD_ROOT[size + 1] = MLISP_ROOT_END;  \
    root = mlisp_root_ADD_ROOT

#define MLISP_DEFINE1(var1)                          \
    MLISP_ADD_ROOT(1);                               \
    Self *var1 = (Self*)(mlisp_root_ADD_ROOT + 1)

#define MLISP_DEFINE2(var1, var2)                     \
    MLISP_ADD_ROOT(2);                                \
    Self *var1 = (Self*)(mlisp_root_ADD_ROOT + 1);    \
    Self *var2 = (Self*)(mlisp_root_ADD_ROOT + 2)

#define MLISP_DEFINE3(var1, var2, var3)               \
    MLISP_ADD_ROOT(3);                                \
    Self *var1 = (Self*)(mlisp_root_ADD_ROOT + 1);    \
    Self *var2 = (Self*)(mlisp_root_ADD_ROOT + 2);    \
    Self *var3 = (Self*)(mlisp_root_ADD_ROOT + 3)

#define MLISP_DEFINE4(var1, var2, var3, var4)         \
    MLISP_ADD_ROOT(4);                                \
    Self *var1 = (Self *)(mlisp_root_ADD_ROOT + 1);   \
    Self *var2 = (Self *)(mlisp_root_ADD_ROOT + 2);   \
    Self *var3 = (Self *)(mlisp_root_ADD_ROOT + 3);   \
    Self *var4 = (Self *)(mlisp_root_ADD_ROOT + 4)


#define MLISP_SYMBOL_MAXLEN    200


typedef size_t usize;
typedef int64_t i64;
typedef uint8_t u8;
typedef double f64;
typedef struct Object* Self;
typedef Self (*CFun)(void* root, Self *env, Self *args);


static Self mlisp_eval(void* root, Self *env, Self *self);
static void mlisp_gc(void* root);   // @forward
static Self mlisp_parser_read_expr(void* root);


enum Kind {
    KD_INT,
    // KD_FLOAT,  //! @todo
    KD_CELL,
    KD_SYMBOL,
    KD_CFUN,
    KD_FUN,
    KD_MACRO,
    KD_ENV,
    // --
    KD_MOVED,
    // --
    KD_TRUE,
    KD_NIL,
    KD_DOT,
    KD_RPAREN,
};


struct Object{
    enum Kind kind; // type
    usize size;

    // -*- PAYLOAD -*-
    union{ // start-of-payload
        i64 num;
        struct {
            Self car;
            Self cdr;
        };
        char name[1]; // symbol
        CFun cfun;    // builtin function or special form
        // function | lambda or macro
        struct {
            Self params;
            Self body;
            Self env;
        };
        // - Environment
        struct {
            Self vars;  // current bindings
            Self up;    // parent env
        };
        void* moved;    // forwarding pointer
    }; // end-of-payload
};

// -*- Constants -*-
static Self mlispTrue = &(struct Object){.kind=KD_TRUE, };
static Self mlispNil = &(struct Object){.kind=KD_NIL, };
static Self mlispDot = &(struct Object){.kind=KD_DOT, };
static Self mlispRParen = &(struct Object){.kind=KD_RPAREN, };

static Self mlispSymbols;

// -------------------------
// -*- Memory management -*-
// -------------------------
static void *mlispMemory;
static void *mlispFrom;
static usize mlispMemUsed = 0;
static bool mlispGCRunning = false;
static bool mlispGCDebug = false;
static bool mlispGCAlways = false;

static Self scan1;
static Self scan2;

const char mlispSymbolChars[] = "~!@#$%^&*-_=+:/?<>";


// -*-
static void mlisp_fprint(FILE* stream, const char* fmt, ...){
    va_list args;
    va_start(args, fmt);
    vfprintf(stream, fmt, args);
    va_end(args);
}

// -*-
static void mlisp_panic(const char* fmt, ...){
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    fputc('\n', stderr);
    va_end(args);
    exit(1);
}

// -*-
static inline usize mlisp_roundup(usize varsize, usize size){
    return (varsize + size - 1) & ~(size - 1);
}

// -*-
static Self mlisp_alloc(void* root, enum Kind kind, usize size){
    size = mlisp_roundup(size, sizeof(void*));
    size += offsetof(struct Object, num);
    size = mlisp_roundup(size, sizeof(void*));

    if(mlispGCAlways && !mlispGCRunning){
        mlisp_gc(root);
    }

    if(!mlispGCAlways && MLISP_MEMSIZE < mlispMemUsed + size){
        mlisp_gc(root);
    }

    if(MLISP_MEMSIZE < mlispMemUsed + size){
        mlisp_panic("Error: memory exhausted.");
    }

    // Allocate the object.
    Self self = mlispMemory + mlispMemUsed;
    self->kind = kind;
    self->size = size;
    mlispMemUsed += size;

    return self;
}

// -*-
static inline Self mlisp_forward(Self self){
    ptrdiff_t offset = (u8 *)self - (u8 *)mlispFrom;
    if(offset < 0 || MLISP_MEMSIZE <= offset){
        return self;
    }
    if(self->kind == KD_MOVED){
        return self->moved;
    }

    Self myloc = scan2;
    memcpy(myloc, self, self->size);
    scan2 = (Self)((u8*)scan2 + self->size);
    self->kind = KD_MOVED;
    self->moved = myloc;
    return myloc;
}

// -*-
static void* mlisp_alloc_semispace(void){
    void* mem = calloc(1, MLISP_MEMSIZE);
    if(mem == NULL){
        mlisp_panic("Error: memory allocation failed");
    }
    return mem;
}

// -*-
static void mlisp_forward_root_objects(void* root){
    mlispSymbols = mlisp_forward(mlispSymbols);
    for(void **frame=root; frame; frame = *(void***)frame){
        for(int i=1; frame[i] != MLISP_ROOT_END; i++){
            if(frame[i]){
                frame[i] = mlisp_forward(frame[i]);
            }
        }
    }
}

// -*-
static void mlisp_gc(void* root){
    assert(!mlispGCRunning);
    mlispGCRunning = true;

    // Allocate a new semi-space
    mlispFrom = mlispMemory;
    mlispMemory = mlisp_alloc_semispace();
    scan1 = scan2 = mlispMemory;
    mlisp_forward_root_objects(root);
    while(scan1 < scan2){
        switch(scan1->kind){
        case KD_INT:
        case KD_SYMBOL:
        case KD_CFUN:
            break;
        case KD_CELL:
            scan1->car = mlisp_forward(scan1->car);
            scan1->cdr = mlisp_forward(scan1->cdr);
            break;
        case KD_FUN:
        case KD_MACRO:
            scan1->params = mlisp_forward(scan1->params);
            scan1->body = mlisp_forward(scan1->body);
            scan1->env = mlisp_forward(scan1->env);
            break;
        case KD_ENV:
            scan1->vars = mlisp_forward(scan1->vars);
            scan1->up = mlisp_forward(scan1->up);
            break;
        default:
            mlisp_panic("TypeError: copy: unknown type %d", scan1->kind);
            break; // never reach
        }
        scan1 = (Self)((u8*)scan1 + scan1->size);
    }

    // -*-
    free(mlispFrom);
    usize oldUsed = mlispMemUsed;
    mlispMemUsed = (usize)((u8*)scan1 - (u8*)mlispMemory);
    if(mlispGCDebug){
        mlisp_fprint(stderr, "GC: %zu bytes out of %zu bytes copied.\n", mlispMemUsed, oldUsed);
    }
    mlispGCRunning = false;
}

// --------------------
// -*- Constructors -*-
// --------------------

// -*-
static Self mlisp_new_integer(void* root, i64 num){
    Self self = mlisp_alloc(root, KD_INT, sizeof(i64));
    self->num = num;
    return self;
}

// -*-
static Self mlisp_new_cell(void* root, Self *car, Self *cdr){
    Self self = mlisp_alloc(root, KD_CELL, sizeof(Self)*2);
    self->car = *car;
    self->cdr = *cdr;
    return self;
}

// -*-
static Self mlisp_new_symbol(void* root, char *name){
    Self sym = mlisp_alloc(root, KD_SYMBOL, strlen(name)+1);
    strcpy(sym->name, name);
    return sym;
}

// -*-
static Self mlisp_new_cfun(void* root, CFun cfun){
    Self self = mlisp_alloc(root, KD_CFUN, sizeof(CFun));
    self->cfun = cfun;
    return self;
}

// -*-
static Self mlisp_new_function(
    void* root, Self *env, enum Kind kind, Self *params, Self *body
){
    assert(kind == KD_FUN || kind == KD_MACRO);
    Self self = mlisp_alloc(root, kind, sizeof(Self)*3);
    self->params = *params;
    self->body = *body;
    self->env = *env;
    return self;
}

// -*-
static Self mlisp_new_env(void* root, Self *vars, Self *up){
    Self self = mlisp_alloc(root, KD_ENV, sizeof(Self)*2);
    self->vars = *vars;
    self->up = *up;
    return self;
}

// -*-
static Self mlisp_new_acons(void* root, Self *x, Self *y, Self *a){
    MLISP_DEFINE1(cell);
    *cell = mlisp_new_cell(root, x, y);
    return mlisp_new_cell(root, cell, a);
}

// --------------
// -*- Parser -*-
// --------------

// -*-
static int mlisp_parser_peek(void){
    int c = getchar();
    ungetc(c, stdin);
    return c;
}

// -*-
static Self mlisp_parser_reverse(Self xs){
    Self self = mlispNil;
    while(xs != mlispNil){
        Self head = xs;
        xs = xs->cdr;
        head->cdr = self;
        self = head;
    }
    return self;
}

// -*-
static void mlisp_parser_skip_line(void){
    for(;;){
        int c = getchar();
        if(c==EOF || c=='\n'){ return; }
        if(c=='\r'){
            if(mlisp_parser_peek() == '\n'){ getchar(); }
            return;
        }
    }
}

// -*-
static Self mlisp_parser_read_list(void* root){
    MLISP_DEFINE3(self, head, last);
    *head = mlispNil;
    Self result = NULL;
    for(;;){
        *self = mlisp_parser_read_expr(root);
        if(!*self){
            mlisp_panic("SyntaxError: unclosed parenthesis");
        }
        if(*self == mlispRParen){
            result = mlisp_parser_reverse(*head);
            break;
        }
        if(*self == mlispDot){
            *last = mlisp_parser_read_expr(root);
            if(mlisp_parser_read_expr(root) != mlispRParen){
                mlisp_panic("SyntaxError: closed parenthesis expected after dot.");
            }
            result = mlisp_parser_reverse(*head);
            (*head)->cdr = *last;
            //return result;
            break;
        }
        *head = mlisp_new_cell(root, self, head);
    }
    return result;
}

// -*-
static Self mlisp_parser_intern(void* root, char* name){
    for(Self self=mlispSymbols; self != mlispNil; self = self->cdr){
        if(strcmp(name, self->car->name)==0){
            return self->car;
        }
    }
    MLISP_DEFINE1(sym);
    *sym = mlisp_new_symbol(root, name);
    mlispSymbols = mlisp_new_cell(root, sym, &mlispSymbols);
    return *sym;
}

// -*-
static Self mlisp_parser_read_quote(void* root){
    MLISP_DEFINE2(sym, tmp);
    *sym = mlisp_parser_intern(root, "quote");
    *tmp = mlisp_parser_read_expr(root);
    *tmp = mlisp_new_cell(root, tmp, &mlispNil);
    *tmp = mlisp_new_cell(root, sym, tmp);
    return *tmp;
}

// -*-
static i64 mlisp_parser_read_integer(i64 val){
    while(isdigit(mlisp_parser_peek())){
        val = val * 10 + (getchar() - '0');
    }
    return val;
}

// -*-
static Self mlisp_parser_read_symbol(void* root, char c){
    char buffer[MLISP_SYMBOL_MAXLEN + 1] = {0};
    buffer[0] = c;
    usize len = 1;
    while(isalnum(mlisp_parser_peek()) || strchr(mlispSymbolChars, mlisp_parser_peek())){
        if(MLISP_SYMBOL_MAXLEN <= len){
            mlisp_panic("Error: symbol too long.");
        }
        buffer[len++] = getchar();
    }
    return mlisp_parser_intern(root, buffer);
}

// -*-
static Self mlisp_parser_read_expr(void* root){
    for(;;){
        int c = getchar();
        if(c==' ' || c == '\n' || c == '\r' || c == '\t'){
            continue;
        }
        if(c == EOF){ return NULL; }
        if(c==';'){
            mlisp_parser_skip_line();
            continue;
        }
        if(c=='('){ return mlisp_parser_read_list(root); }
        if(c==')'){ return mlispRParen; }
        if(c=='.'){ return mlispDot; }
        if(c=='\''){ return mlisp_parser_read_quote(root); }
        if(isdigit(c)){
            return mlisp_new_integer(root, mlisp_parser_read_integer(c-'0'));
        }
        if(isalpha(c) || strchr(mlispSymbolChars, c)){
            return mlisp_parser_read_symbol(root, c);
        }
        mlisp_panic("Error: don't know how to handle %c.", c);
    }
    return NULL; // never reach.
}

static void mlisp_print(Self self){
    switch(self->kind){
    case KD_CELL:
        mlisp_fprint(stdout, "(");
        for(;;){
            mlisp_print(self->car);
            if(self->cdr == mlispNil){ break; }
            if(self->cdr->kind==KD_CELL){
                mlisp_fprint(stdout, " . ");
                mlisp_print(self->cdr);
                break;
            }
            mlisp_fprint(stdout, " ");
            self = self->cdr;
        }
        mlisp_fprint(stdout, ")");
        return;

#define MLISP_CASE(ty, ...)                 \
    case ty:                                \
        mlisp_fprint(stdout, __VA_ARGS__);  \
        return

    MLISP_CASE(KD_INT, "%s", self->num);
    MLISP_CASE(KD_SYMBOL, "%s", self->name);
    MLISP_CASE(KD_CFUN, "<primitive>");
    MLISP_CASE(KD_FUN, "<function>");
    MLISP_CASE(KD_MACRO, "<macro>");
    MLISP_CASE(KD_MOVED, "<moved>");
    MLISP_CASE(KD_TRUE, "t");
    MLISP_CASE(KD_NIL, "()");
#undef MLISP_CASE
    default:
        mlisp_panic("Error: print: unknown object kind: %d", self->kind);
    }
}

// -*-
static usize mlisp_length(Self self){
    usize len = 0;
    for(; self->kind == KD_CELL; self = self->cdr){
        len++;
    }
    return (self == mlispNil ? len : 1);
}

// -----------------
// -*- Evaluator -*-
// -----------------

static
void mlisp_env_add_variable(void* root, Self *env, Self *sym, Self *val){
    MLISP_DEFINE2(vars, tmp);
    *vars = (*env)->vars;
    *tmp = mlisp_new_acons(root, sym, val, vars);
    (*env)->vars = *tmp;
}

static Self mlisp_env_push(void* root, Self *env, Self *vars, Self *vals){
    MLISP_DEFINE3(self, sym, val);
    *self = mlispNil;
    for(; (*vars)->kind==KD_CELL; *vars = (*vars)->cdr, *vals = (*vals)->cdr){
        if((*vals)->kind != KD_CELL){
            mlisp_panic("SyntaxError: cannot apply function: number of arguments does not match.");
        }
        *sym = (*vars)->car;
        *val = (*vals)->car;
        *self = mlisp_new_acons(root, sym, val, self);
    }
    if(*vars != mlispNil){
        *self = mlisp_new_acons(root, vars, vals, self);
    }

    return mlisp_new_env(root, self, env);
}

static Self mlisp_progn(void* root, Self *env, Self *xs){
    MLISP_DEFINE2(self, result);
    for(*self = *xs; *self != mlispNil; *self = (*self)->cdr){
        *result = (*self)->car;
        *result = mlisp_eval(root, env, result);
    }
    return *result;
}

// -*-
static Self mlisp_eval_list(void* root, Self *env, Self *xs){
    MLISP_DEFINE4(head, self, expr, result);
    *head = mlispNil;
    for(self = xs; *self != mlispNil; *self = (*self)->cdr){
        *expr = (*self)->car;
        *result = mlisp_eval(root, env, expr);
        *head = mlisp_new_cell(root, result, head);
    }

    return mlisp_parser_reverse(*head);
}

// -*-
static bool mlisp_is_list(Self self){
    return (self == mlispNil || self->kind==KD_CELL);
}

// -*-
static Self mlisp_apply_func(void* root, Self *env, Self *fn, Self *args){
    MLISP_DEFINE3(params, ctx, body);
    *params = (*fn)->params;
    *ctx = (*fn)->env;
    *ctx = mlisp_env_push(root, ctx, params, args);
    *body = (*fn)->body;
    return mlisp_progn(root, ctx, body);
}

// -*-
static Self mlisp_apply(void* root, Self *env, Self *fn, Self *args){
    if(!mlisp_is_list(*args)){
        mlisp_panic("TypeError: argument must be a list.");
    }
    if((*fn)->kind==KD_CFUN){
        return (*fn)->cfun(root, env, args);
    }
    if((*fn)->kind==KD_FUN){
        MLISP_DEFINE1(argv);
        *argv = mlisp_eval(root, env, args);
        return mlisp_apply_func(root, env, fn, argv);
    }
    mlisp_panic("Error: not supported.");
    return NULL; // not reached.
}

// -*-
static Self mlisp_env_find(Self *env, Self sym){
    for(Self self = *env; self != mlispNil; self = self->up){
        for(Self cell = self->vars; cell != mlispNil; cell=cell->cdr){
            Self bind = cell->car;
            if(sym == bind->car){
                return bind;
            }
        }
    }
    return NULL;
}

// -*-
static Self mlisp_macroexpand(void* root, Self *env, Self *self){
    if((*self)->kind != KD_CELL || (*self)->car->kind != KD_SYMBOL){
        return *self;
    }
    MLISP_DEFINE3(bind, macro, args);
    *bind = mlisp_env_find(env, (*self)->car);
    if(!*bind || (*bind)->cdr->kind != KD_MACRO){
        return *self;
    }
    *macro = (*bind)->cdr;
    *args = (*self)->cdr;
    return mlisp_apply_func(root, env, macro, args);
}

// -*-
static Self mlisp_eval(void* root, Self *env, Self *self){
    switch((*self)->kind){
    case KD_INT:
    case KD_CFUN:
    case KD_FUN:
    case KD_TRUE:
    case KD_NIL:
        // self-evaluating objects
        return *self;
    case KD_SYMBOL:{
            // -
            Self bind = mlisp_env_find(env, *self);
            if(!bind){
                mlisp_panic("UndefinedError: undefined symbol: %s", (*self)->name);
            }
            assert(bind != NULL);
            return bind->cdr;
        }
    case KD_CELL:{
            MLISP_DEFINE3(fn, expanded, args);
            *expanded = mlisp_macroexpand(root, env, self);
            if(*expanded != *self){
                return mlisp_eval(root, env, expanded);
            }
            assert(*self != NULL);
            *fn = (*self)->car;
            *fn = mlisp_eval(root, env, fn);
            *args = (*self)->cdr;
            if((*fn)->kind != KD_CFUN && (*fn)->kind != KD_FUN){
                mlisp_panic("Error: the head of a list must be a function.");
            }
            return mlisp_apply(root, env, fn, args);
        }
    default:
        mlisp_panic("Error: eval: unknown object kind: %d", (*self)->kind);
    }
    return NULL;
}

// ---------------------------------------------
// -*- PRIMITIVE FUNCTIONS AND SPECIAL FORMS -*-
// ---------------------------------------------
// 'expr
static Self mlisp_fn_quote(void* root, Self *env, Self *xs){
    if(mlisp_length(*xs) != 1){
        mlisp_panic("SyntaxError: malformed quote");
    }
    return (*xs)->car;
}

// (cons expr expr)
static Self mlisp_fn_cons(void* root, Self *env, Self *xs){
    if(mlisp_length(*xs) != 2){
        mlisp_panic("SyntaxError: malformed cons.");
    }
    Self self = mlisp_eval_list(root, env, xs);
    self->cdr = self->cdr->car;
    return self;
}

// (car xs)
static Self mlisp_fn_car(void* root, Self *env, Self *xs){
    Self args = mlisp_eval_list(root, env, xs);
    if(args->car->kind != KD_CELL || args->cdr != mlispNil){
        mlisp_panic("SyntaxError: malformed car");
    }
    return args->car->car;
}

// (cdr xs)
static Self mlisp_fn_cdr(void* root, Self *env, Self *xs){
    Self args = mlisp_eval_list(root, env, xs);
    if(args->car->kind != KD_CELL || args->cdr != mlispNil){
        mlisp_panic("SyntaxError: malformed cdr");
    }
    return args->car->cdr;
}


static Self mlisp_fn_setq(void* root, Self *env, Self *xs){
    if(mlisp_length(*xs) != 2 || (*xs)->car->kind != KD_SYMBOL){
        mlisp_panic("SyntaxError: malformed setq");
    }
    MLISP_DEFINE2(var, val);
    *var = mlisp_env_find(env, (*xs)->car);
    if(!*var){
        mlisp_panic("ValueError: unbound varaible %s", (*xs)->car->name);
    }
    *val = (*xs)->cdr->car;
    *val = mlisp_eval(root, env, val);
    (*var)->cdr = *val;
    return *val;
}

// (setcar xs expr)
static Self mlisp_fn_setcar(void* root, Self *env, Self *xs){
    MLISP_DEFINE1(args);
    *args = mlisp_eval_list(root, env, xs);
    if(mlisp_length(*args) != 2 || (*args)->car->kind != KD_CELL){
        mlisp_panic("SyntaxError: malformed setcar");
    }
    (*args)->car->car = (*args)->cdr->car;
    return (*args)->car;
}

// -*-
static Self mlisp_fn_while(void* root, Self *env, Self *xs){
    if(mlisp_length(*xs) < 2){
        mlisp_panic("SyntaxError: malformed while");
    }
    MLISP_DEFINE2(cond, body);
    *cond = (*xs)->car;
    while(mlisp_eval(root, env, cond) != mlispNil){
        *body = (*xs)->cdr;
        mlisp_eval_list(root, env, body);
    }
    return mlispNil;
}

// (gensym)
static Self mlisp_fn_gensym(void* root, Self *env, Self *xs){
    static i64 count = 0;
    char buffer[10] = {0};
    snprintf(buffer, sizeof(buffer), "G__%lld", count++);
    return mlisp_new_symbol(root, buffer);
}

// (+ x0 x1 ...)
static Self mlisp_fn_add(void* root, Self *env, Self *xs){
    i64 result = 0;
    for(Self self = mlisp_eval_list(root, env, xs); self != mlispNil; self = self->cdr){
        if(self->car->kind != KD_INT){
            mlisp_panic("SyntaxError: + takes only numbers");
        }
        result += self->car->num;
    }

    return mlisp_new_integer(root, result);
}

// (- x0 ...)
static Self mlisp_fn_sub(void* root, Self *env, Self *xs){
    Self argv = mlisp_eval_list(root, env, xs);
    for(Self self = argv; self != mlispNil; self = self->cdr){
        if(self->car->kind != KD_INT){
            mlisp_panic("TypeError: `-`. takes only numbers");
        }
    }
    if(argv->cdr == mlispNil){
        return mlisp_new_integer(root, -argv->car->num);
    }

    i64 result = argv->car->num;
    for(Self self = argv->cdr; self != mlispNil; self = self->cdr){
        result -= self->car->num;
    }
    return mlisp_new_integer(root, result);
}

// (* x ...)
static Self mlisp_fn_mul(void* root, Self *env, Self *xs){
    i64 result = 1;
    for(Self self = mlisp_eval_list(root, env, xs); self != mlispNil; self = self->cdr){
        if(self->car->kind != KD_INT){
            mlisp_panic("SyntaxError: `*' takes only numbers");
        }
        result *= self->car->num;
    }

    return mlisp_new_integer(root, result);
}

// (/ x ...)
static Self mlisp_fn_div(void* root, Self *env, Self *xs){
    Self argv = mlisp_eval_list(root, env, xs);
    for(Self self = argv; self != mlispNil; self = self->cdr){
        if(self->car->kind != KD_INT){
            mlisp_panic("TypeError: `/`. takes only numbers");
        }
    }
    if(argv->cdr == mlispNil){
        mlisp_panic("SyntaxError: `/' expected at least 2 arguments");
    }

    i64 result = argv->car->num;
    for(Self self = argv->cdr; self != mlispNil; self = self->cdr){
        if(self->car->num == 0){
            mlisp_panic("ValueError: division by zero");
        }
        assert(self->car->num != 0);
        result /= self->car->num;
    }
    return mlisp_new_integer(root, result);
}

// (% x y)
static Self mlisp_fn_mod(void* root, Self *env, Self *xs){
    Self argv = mlisp_eval_list(root, env, xs);
    for(Self self = argv; self != mlispNil; self = self->cdr){
        if(self->car->kind != KD_INT){
            mlisp_panic("TypeError: `/`. takes only numbers");
        }
    }
    if(mlisp_length(argv) != 2){
        mlisp_panic("SyntaxError: `%%' expected exactly 2 arguments");
    }
    if(argv->cdr == mlispNil){
        mlisp_panic("SyntaxError: `/' expected at least 2 arguments");
    }

    i64 x = argv->car->num;
    i64 y = argv->cdr->car->num;
    if(y==0){
        mlisp_panic("ValueError: division by zero.");
    }

    assert(y != 0);
    i64 result = (x % y);
    return mlisp_new_integer(root, result);
}

// (< x y)
static Self mlisp_fn_lt(void* root, Self *env, Self *xs){
    Self argv = mlisp_eval_list(root, env, xs);
    if(mlisp_length(argv) != 2){
        mlisp_panic("SyntaxError: malformed <");
    }
    for(Self self = argv; self != mlispNil; self = self->cdr){
        if(self->car->kind == KD_INT){
            mlisp_panic("TypeError: `<' takes only numbers");
        }
    }
    Self lhs = argv->car;
    Self rhs = argv->cdr->car;
    return (lhs->num < rhs->num ? mlispTrue : mlispNil);
}

static Self mlisp_fn_le(void* root, Self *env, Self *xs){
    Self argv = mlisp_eval_list(root, env, xs);
    if(mlisp_length(argv) != 2){
        mlisp_panic("SyntaxError: malformed <=");
    }
    for(Self self = argv; self != mlispNil; self = self->cdr){
        if(self->car->kind == KD_INT){
            mlisp_panic("TypeError: `<=' takes only numbers");
        }
    }
    Self lhs = argv->car;
    Self rhs = argv->cdr->car;
    return (lhs->num <= rhs->num ? mlispTrue : mlispNil);
}

// -*-
static Self mlisp_fn_gt(void* root, Self *env, Self *xs){
    Self argv = mlisp_eval_list(root, env, xs);
    if(mlisp_length(argv) != 2){
        mlisp_panic("SyntaxError: malformed >");
    }
    for(Self self = argv; self != mlispNil; self = self->cdr){
        if(self->car->kind == KD_INT){
            mlisp_panic("TypeError: `>' takes only numbers");
        }
    }
    Self lhs = argv->car;
    Self rhs = argv->cdr->car;
    return (lhs->num > rhs->num ? mlispTrue : mlispNil);
}

// -*-
static Self mlisp_fn_ge(void* root, Self *env, Self *xs){
    Self argv = mlisp_eval_list(root, env, xs);
    if(mlisp_length(argv) != 2){
        mlisp_panic("SyntaxError: malformed >=");
    }
    for(Self self = argv; self != mlispNil; self = self->cdr){
        if(self->car->kind == KD_INT){
            mlisp_panic("TypeError: `>=' takes only numbers");
        }
    }
    Self lhs = argv->car;
    Self rhs = argv->cdr->car;
    return (lhs->num >= rhs->num ? mlispTrue : mlispNil);
}

static Self mlisp_handle_func(void* root, Self *env, Self *xs, enum Kind kind){
    if((*xs)->kind!=KD_CELL || !mlisp_is_list((*xs)->car) || (*xs)->cdr->kind != KD_CELL){
        mlisp_panic("SyntaxError: malformed lambda");
    }
    Self paramslist = (*xs)->car; // -*- params
    for(; paramslist->kind == KD_CELL; paramslist = paramslist->cdr){
        if(paramslist->car->kind != KD_SYMBOL){
            mlisp_panic("TypeError: parameter must be a symbol.");
        }
    }
    if(paramslist != mlispNil && paramslist->kind != KD_SYMBOL){
        mlisp_panic("TypeError: parameter must be a symbol.");
    }
    MLISP_DEFINE2(params, body);
    *params = (*xs)->car;
    *body = (*xs)->cdr;
    return mlisp_new_function(root, env, kind, params, body);
}

// (lambda (...) ...)
static Self mlisp_fn_lambda(void* root, Self *env, Self *xs){
    return mlisp_handle_func(root, env, xs, KD_FUN);
}

static Self mlisp_handle_defun(void* root, Self *env, Self *xs, enum Kind kind){
    if((*xs)->car->kind != KD_SYMBOL || (*xs)->cdr->kind != KD_CELL){
        mlisp_panic("SyntaxError: malformed defun");
    }
    MLISP_DEFINE3(func, name, rest);
    *name = (*xs)->car;
    *rest = (*xs)->cdr;
    *func = mlisp_handle_func(root, env, rest, kind);
    mlisp_env_add_variable(root, env, name, func);
    return *func;
}

// (defun name ( ... ) ... )
static Self mlisp_fn_defun(void* root, Self *env, Self *xs){
    return mlisp_handle_defun(root, env, xs, KD_FUN);
}

// (define var val)
static Self mlisp_fn_define(void* root, Self *env, Self *xs){
    if(mlisp_length(*xs) != 2 || (*xs)->car->kind != KD_SYMBOL){
        mlisp_panic("SyntaxError. malformed define.");
    }
    MLISP_DEFINE2(var, val);
    *var = (*xs)->car;
    *val = (*xs)->cdr->car;
    *val = mlisp_eval(root, env, val);
    mlisp_env_add_variable(root, env, var, val);
    return *val;
}

// (defmacro name (...) ... )
static Self mlisp_fn_defmacro(void* root, Self *env, Self *xs){
    return mlisp_handle_defun(root, env, xs, KD_MACRO);
}

static Self mlisp_fn_macroexpand(void* root, Self *env, Self *xs){
    if(mlisp_length(*xs) != 1){
        mlisp_panic("SyntaxError: malformed macroexpand");
    }
    MLISP_DEFINE1(body);
    *body = (*xs)->car;
    return mlisp_macroexpand(root, env, body);
}

// (println expr)
static Self mlisp_fn_println(void* root, Self *env, Self *xs){
    MLISP_DEFINE1(self);
    *self = (*xs)->car;
    mlisp_print(mlisp_eval(root, env, self));
    mlisp_fprint(stdout, "\n");
    return mlispNil;
}

// (if expr ...)
static Self mlisp_fn_if(void* root, Self *env, Self *xs){
    if(mlisp_length(*xs) < 2){
        mlisp_panic("SyntaxError: malformed `if'");
    }
    MLISP_DEFINE3(cond, yes, no);
    *cond = (*xs)->car;
    *cond = mlisp_eval(root, env, cond);
    if(*cond != mlispNil){
        *yes = (*xs)->cdr->car;
        return mlisp_eval(root, env, yes);
    }
    *no = (*xs)->cdr->cdr;
    return (*no == mlispNil ? mlispNil : mlisp_progn(root, env, no));
}

// (= lhs rhs)
static Self mlisp_fn_num_eq(void* root, Self *env, Self *xs){
    if(mlisp_length(*xs) != 2){
        mlisp_panic("SyntaxError: malformed `='");
    }
    Self argv = mlisp_eval_list(root, env, xs);
    Self lhs = argv->car;
    Self rhs = argv->cdr->car;
    if(lhs->kind != KD_INT || rhs->kind != KD_INT){
        mlisp_panic("SyntaxError: `=' only takes numbers");
    }
    return (lhs->num == rhs->num ? mlispTrue : mlispNil);
}

// (eq lhs rhs)
static Self mlisp_fn_eq(void* root, Self *env, Self *xs){
    if(mlisp_length(*xs) != 2){
        mlisp_panic("SyntaxError: malformed `eq'.");
    }
    Self argv = mlisp_eval_list(root, env, xs);
    Self lhs = argv->car;
    Self rhs = argv->cdr->car;
    return (lhs == rhs ? mlispTrue : mlispNil);
}

static void mlisp_add_cfun(void* root, Self *env, char* name, CFun cfun){
    MLISP_DEFINE2(sym, fn);
    *sym = mlisp_parser_intern(root, name);
    *fn = mlisp_new_cfun(root, cfun);
    mlisp_env_add_variable(root, env, sym, fn);
}

// -*-
static void mlisp_define_constants(void* root, Self *env){
    MLISP_DEFINE1(var);
    *var = mlisp_parser_intern(root, "t");
    mlisp_env_add_variable(root, env, var, &mlispTrue);
}

// -*-
static void mlisp_define_cfun(void* root, Self *env){
    mlisp_add_cfun(root, env, "quote", mlisp_fn_quote);
    mlisp_add_cfun(root, env, "cons", mlisp_fn_cons);
    mlisp_add_cfun(root, env, "car", mlisp_fn_car);
    mlisp_add_cfun(root, env, "cdr", mlisp_fn_cdr);
    mlisp_add_cfun(root, env, "setq", mlisp_fn_setq);
    mlisp_add_cfun(root, env, "setcar", mlisp_fn_setcar);
    mlisp_add_cfun(root, env, "while", mlisp_fn_while);
    mlisp_add_cfun(root, env, "gensym", mlisp_fn_gensym);
    mlisp_add_cfun(root, env, "+", mlisp_fn_add);
    mlisp_add_cfun(root, env, "-", mlisp_fn_sub);
    mlisp_add_cfun(root, env, "*", mlisp_fn_mul);
    mlisp_add_cfun(root, env, "/", mlisp_fn_div);
    mlisp_add_cfun(root, env, "%", mlisp_fn_mod);
    mlisp_add_cfun(root, env, "<", mlisp_fn_lt);
    mlisp_add_cfun(root, env, "<=", mlisp_fn_le);
    mlisp_add_cfun(root, env, ">", mlisp_fn_gt);
    mlisp_add_cfun(root, env, ">=", mlisp_fn_ge);
    mlisp_add_cfun(root, env, "=", mlisp_fn_num_eq);
    mlisp_add_cfun(root, env, "define", mlisp_fn_define);
    mlisp_add_cfun(root, env, "defun", mlisp_fn_defun);
    mlisp_add_cfun(root, env, "defmacro", mlisp_fn_defmacro);
    mlisp_add_cfun(root, env, "macroexpand", mlisp_fn_macroexpand);
    mlisp_add_cfun(root, env, "lambda", mlisp_fn_lambda);
    mlisp_add_cfun(root, env, "if", mlisp_fn_if);
    mlisp_add_cfun(root, env, "println", mlisp_fn_println);
}


// -------------------
// -*- Entry Point -*-
// -------------------
static bool mlisp_get_env_flag(const char* name){
    char* key = getenv(name);
    return key && key[0];
}


int main(int argc, char **argv){
    // DEBUG_FLAGS
    mlispGCDebug = mlisp_get_env_flag("MLISP_GC_DEBUG");
    mlispGCAlways = mlisp_get_env_flag("MLISP_GC_ALWAYS");

    // Memory allocation
    mlispMemory = mlisp_alloc_semispace();
    mlispSymbols = mlispNil;
    void *root = NULL;
    MLISP_DEFINE2(env, expr);
    *env = mlisp_new_env(root, &mlispNil, &mlispNil);
    mlisp_define_constants(root, env);
    mlisp_define_cfun(root, env);

    // THE MAIN LOOP
    while(true){
        mlisp_fprint(stdout, "\x1b[32meka\x1b[0m>> ");
        *expr = mlisp_parser_read_expr(root);
        if(!*expr){ break; }
        if(*expr == mlispRParen){
            mlisp_panic("Stray close parenthesis.");
        }
        if(*expr == mlispDot){
            mlisp_panic("Stray dot.");
        }
        mlisp_print(mlisp_eval(root, env, expr));
        mlisp_fprint(stdout, "\n");
    }

    return EXIT_SUCCESS;
}
