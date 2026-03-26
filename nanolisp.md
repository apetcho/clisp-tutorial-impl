
```c++
/*
(quote expr)
>> (unquote expr)
>> (quasiquote expr)
>> (unquote-splicing expr)
(cons car cdr)
(car xs)
(cdr xs)
(setq name val ...)                 ==> (var name val)
(setcar xs expr)
>> (get xs idx)
>> (set xs idx val)
(while cond ...)
(gensym)
(+ ...)
(- ...)
(* ...)
(/ ...)
(% lhs rhs)
(< lhs rhs)
(<= lhs rh)
(> lhs rhs)
(>= lhs rhs)
(= lhs rhs)
(lambda (...) ...)
(defun name (...) ...)                  ==> (fun name (...) [docstr] ...)
(define name value)                     ==> (def name value [docstr])
(defmacro name (...) ... )              ==> (macro name (...) [docstr] ...)
(macroexpand macro argv)
(println expr)                          ==> (println ....)
>> (eprintln ...)
>> (input [prompt])
>> (panic ...)
(if cond ok no)
(equal lhs rhs)

>> (cond ...)
>> (progn ...)
>> (let (...) ...)
>> (format fmt)
>> (min ...)
>> (max ...)
>> (map fn xs ys)
>> (filter predicate xs)
>> (reduce binaryfn xs init)
>> (apply fn xs)
>> (zip xs ys)


// -*-
class Error : public std::expection{ ... }
class ValueError : public Error { ... }
class SyntaxError : public Error{ ...}
class TypeError: public Error{ ... }
class RuntimeError: public Error{ ... }

class Kalix;
template<typename T>
using Vec = std::vector<T>;
using Self = std::shared_ptr<Object>;
using CFun = Self (*)(Vec<Self>&);
using Func = Self (*)(Kalix, Vec<Self>&);

class Object{ ... }
class Nil : public Object { ... };
class Number : public Object { ... }
class Symbol : public Object { ... }
class String : public Object { ... }
class List: public Object { ... }
class Callable : public Object { ... }
class Builtin: public Callable{ ... }
class KeywordFn: public Callable { ... }
class Closure: public Callable{ ... }
class Lambda: public Closure{ ... }
class Function: public Closure { ... }
class Macro: public Callable{ ... }

TokenKind{
    Invalid,
    Eof,
    SYMBOL,
    STRING,
    INT,
    FLOAT,
    QUOTE, UNQUOTE, QUASIQUOTE, UNQUOE_SPLICING,
    VAR, <GET, SET,>
    LAMBDA, FUN, MACRO, DEFINE,
    IF, WHILE, COND, LET, PROGN,
}
struct Token{
    TokenKind kind;
    Str::iterator start;
    Str::iterator end;
    i32 row;
    i32 col;
};

class Env{
    add(key, Nil) -> void
    add(key, Number) -> void
    add(key, Symbol) -> void
    add(key, String) -> void
    add(key, List) -> void
    add(key, CFun) -> void
    add(key, Func) -> void
    add(key, Lambda) -> void
    add(key, Function) -> void
    add(key, Macro) -> vid
    
    update(key, Nil) -> void
    update(key, Number) -> void
    update(key, Symbol) -> void
    update(key, String) -> void
    update(key, List) -> void
    update(key, CFun) -> void
    update(key, Func) -> void
    update(key, Lambda) -> void
    update(key, Function) -> void
    update(key, Macro) -> vid

    get(key) -> Object*;
    find(key) -> Object*;

    -m_bindings: std::map<Str, Self>
    -m_parent: Env*
}

class Parser{
    parse() -> object
    next_token() -> Token
    parse_symbol() -> Self
    parse_number() -> Self
    parse_string() -> Self
    parse_list() -> Self
    skip_comment() -> void
    skip_whitespace() -> void
    peek(i32) -> i32
    is_eof(void) -> bool
    advance(i32) -> void
    match(Token, const Str&) -> bool
    expect(Token) -> void;
    ::SymbolChars: Str
    -m_src: Str
    -m_idx: i32
    -m_beg: Str::iterator
    -m_end: Str::iterator
}

class Kalix{
    :prelude: Env
    :globalEnv: Env
    -m_runtime: Env

    eval() -> Self
    eval_quote() -> Self
    eval_unquote() -> Self
    eval_quasiquote() -> Self
    eval_unquote_splicing() -> Self
    eval_var() -> Self
    eval_let() -> Self
    eval_define() -> Self
    eval_fun() -> Self
    eval_macro() -> Self
    eval_list() -> Self
    input() -> Str
    input(std::ifstream stream) -> Str

    ::run() -> void
    ::repl() -> void
    ::prompt() -> void
    // -*-
    using CFun = Self (*)(Vec<Self>&);
    ::cfun_integer
    ::cfun_float
    ::cfun_string
    ::cfun_isInteger
    ::cfun_isFloat
    ::cfun_isNumber
    ::cfun_isString
    ::cfun_isSymbol
    ::cfun_isList
    ::cfun_isCallable
    ::cfun_isBuiltin
    ::cfun_isClosure
    ::cfun_isLambda
    ::cfun_isFunction
    ::cfun_isMacro
    ::cfun_add
    ::cfun_sub
    ::cfun_mul
    ::cfun_div
    ::cfun_mod
    ::cfun_lt
    ::cfun_le
    ::cfun_gt
    ::cfun_ge
    ::cfun_eq
    ::cfun_ne
    ::cfun_cons
    ::cfun_car
    ::cfun_cdr
    ::cfun_list
    ::cfun_get
    ::cfun_set
    ::cfun_format
    ::cfun_println
    ::cfun_eprintln
    ::cfun_panic
    ::cfun_input
    ::cfun_min
    ::cfun_max
    ::cfun_map
    ::cfun_filter
    ::cfun_reduce
    ::cfun_apply
    ::cfun_zip
    ::cfun_random
    ::cfun_linspace
    ::cfun_range
    ::cfun_eval
    ::cfun_help
    ::cfun_macroexpand

    // -*-
    using Func = Self (*)(Kalix, Vec<Self>&);
    ::func_var                          ==> "var"
    ::func_let                          ==> "let"
    ::func_define                       ==> "define"
    ::func_lambda                       ==> "lambda"
    ::func_fun                          ==> "fun"
    ::func_macro                        ==> "macro"
    ::func_while                        ==> "while"
    ::func_if                           ==> "if"
    ::func_cond                         ==> "cond"
    ::func_progn                        ==> "progn"
    ::func_quasiquote                   ==> "quasiquote"        | "`"
    ::func_quote                        ==> "quote"             | "'"
    ::func_unquote                      ==> "unquote"           | ","
    ::func_unquote_splicing             ==> "unquote-splicing"  | ",@"
}

*/
```