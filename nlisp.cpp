#include<filesystem>
#include<algorithm>
#include<exception>
#include<stdexcept>
#include<cstdint>
#include<cassert>
#include<iostream>
#include<iomanip>
#include<sstream>
#include<fstream>
#include<variant>
#include<random>
#include<string>
#include<memory>
#include<vector>
#include<cctype>
#include<cmath>
#include<stack>
#include<map>

#define NLISP_KEYWORDS()                            \
    NLISP_DEF(Import, "import")                     \
    NLISP_DEF(Var, "var")                           \
    NLISP_DEF(Let, "let")                           \
    NLISP_DEF(Define, "define")                     \
    NLISP_DEF(Fun, "fun")                           \
    NLISP_DEF(Lambda, "lambda")                     \
    NLISP_DEF(Macro, "macro")                       \
    NLISP_DEF(If, "if")                             \
    NLISP_DEF(While, "while")                       \
    NLISP_DEF(Cond, "cond")                         \
    NLISP_DEF(Progn, "progn")                       \
    NLISP_DEF(Quote, "quote")                       \
    NLISP_DEF(Quasiquote, "quasiquote")             \
    NLISP_DEF(Unquote, "unquote")                   \
    NLISP_DEF(UnquoteSplicing, "unquote-splicing")


#define NLISP_TOKENS()              \
    NLISP_DEF(INVALID, "INVALID")   \
    NLISP_DEF(Eof, "EOF")           \
    NLISP_DEF(LParen, "(")          \
    NLISP_DEF(RParen, ")")          \
    NLISP_DEF(IDENT, "IDENT")       \
    NLISP_DEF(INT, "INTEGER")       \
    NLISP_DEF(FLOAT, "FLOAT")       \
    NLISP_DEF(STRING, "STRING")     \
    NLISP_DEF(DOT, ".")             \
    NLISP_DEF(Comma, ",")           \
    NLISP_DEF(CommaAt, ",@")        \
    NLISP_DEF(BQuote, "`")          \
    NLISP_DEF(SQuote, "'")          \
    NLISP_KEYWORDS()


namespace fs = std::filesystem;

// -*----------------------------------------------------------------*-
// -*- begin::namespace::eka                                        -*-
// -*----------------------------------------------------------------*-
namespace eka{
// -
class NLisp;
class Object;
class Nil;
class Number;
class String;
class Symbol;
class List;
class Callable;
class Builtin;
class KeywordFn;
class Closure;
class Lambda;
class Function;
class Macro;
class Env;

using f64 = double;
using f32 = float;
using i64 = std::int64_t;
using u64 = std::uint64_t;
using i32 = std::int32_t;
using u32 = std::uint32_t;
using Str = std::string;
using usize = std::uint64_t;
using isize = std::int64_t;
template<typename T>
using Vec = std::vector<T>;
using Self = std::shared_ptr<Object>;
using Dict = std::map<Str, Self>;
using CFun = Self (*)(const Vec<Self>&);
using KFun = Self (*)(NLisp&, const Vec<Self>&);


static std::map<Str, Str> ekaDoc{};
// -*-
static inline void add_doc(const Str& key, const Str& docstr){
    ekaDoc[key] = docstr;
}

// -*----------------------*-
// -*- Builtin Exceptions -*-
// -*----------------------*-
class Error : public std::exception{
public:
    explicit Error() noexcept = default;
    explicit Error(const Self& self) noexcept;
    explicit Error(const Str& msg) noexcept;
    explicit Error(const Self& self, const Str& msg) noexcept;
    Error(const Error& other) noexcept;
    Error(Error&& other) noexcept;
    virtual ~Error() = default;
    Error& operator=(const Error& other) noexcept;
    Error& operator=(Error&& other) noexcept;

    const char* what(void) const noexcept override;
    virtual Str describe(void) noexcept;
    virtual Str describe(void) const noexcept;

protected:
    Self m_reason;
    Str m_msg;
};


class NotImplementedError : public Error{
public:
    explicit NotImplementedError() noexcept = default;
    explicit NotImplementedError(const Str& msg) noexcept;
    NotImplementedError(const NotImplementedError& other) noexcept;
    NotImplementedError(NotImplementedError&& other) noexcept;
    virtual ~NotImplementedError() = default;
    NotImplementedError& operator=(const NotImplementedError& other) noexcept;
    NotImplementedError& operator=(NotImplementedError&& other) noexcept;
    Str describe(void) noexcept override;
    Str describe(void) const noexcept override;
};

// -*-
class ValueError: public Error{
public:
    explicit ValueError() noexcept = default;
    explicit ValueError(const Self& self) noexcept;
    explicit ValueError(const Str& msg) noexcept;
    explicit ValueError(const Self& self, const Str& msg) noexcept;
    ValueError(const ValueError& other) noexcept;
    ValueError(ValueError&& other) noexcept;
    virtual ~ValueError() = default;
    ValueError& operator=(const ValueError& other) noexcept;
    ValueError& operator=(ValueError&& other) noexcept;

    Str describe(void) noexcept override;
    Str describe(void) const noexcept override;
};

class TypeError : public Error{
public:
    explicit TypeError() noexcept = default;
    explicit TypeError(const Self& self) noexcept;
    explicit TypeError(const Str& msg) noexcept;
    explicit TypeError(const Self& self, const Str& msg) noexcept;
    TypeError(const TypeError& other) noexcept;
    TypeError(TypeError&& other) noexcept;
    virtual ~TypeError() = default;
    TypeError& operator=(const TypeError& other) noexcept;
    TypeError& operator=(TypeError&& other) noexcept;

    Str describe(void) noexcept override;
    Str describe(void) const noexcept override;
};

// -*-
class SyntaxError : public Error{
public:
    explicit SyntaxError() noexcept = default;
    explicit SyntaxError(const Self& self) noexcept;
    explicit SyntaxError(const Str& msg) noexcept;
    explicit SyntaxError(const Self& self, const Str& msg) noexcept;
    SyntaxError(const SyntaxError& other) noexcept;
    SyntaxError(SyntaxError&& other) noexcept;
    virtual ~SyntaxError() = default;
    SyntaxError& operator=(const SyntaxError& other) noexcept;
    SyntaxError& operator=(SyntaxError&& other) noexcept;

    Str describe(void) noexcept override;
    Str describe(void) const noexcept override;
};

// -*-
class RuntimeError : public Error {
public:
    explicit RuntimeError() noexcept = default;
    explicit RuntimeError(const Self& self) noexcept;
    explicit RuntimeError(const Str& msg) noexcept;
    explicit RuntimeError(const Self& self, const Str& msg) noexcept;
    RuntimeError(const RuntimeError& other) noexcept;
    RuntimeError(RuntimeError&& other) noexcept;
    virtual ~RuntimeError() = default;
    RuntimeError& operator=(const RuntimeError& other) noexcept;
    RuntimeError& operator=(RuntimeError&& other) noexcept;

    Str describe(void) noexcept override;
    Str describe(void) const noexcept override;
};

enum class TokenKind{
#define NLISP_DEF(tok, _) tok,
    NLISP_TOKENS()
#undef NLISP_DEF
};

// -*-
struct Token{
    TokenKind kind;
    Str text;
    i32 row;
    i32 col;
    Token() = default;
    Token(TokenKind kd, Str str): kind{kd}, text{str}, row{-1}, col{-1}{}
    Token(TokenKind kd, Str str, i32 r, i32 c)
    : kind{kd}, text{str}, row{r}, col{c}{}
};

// -*-
class Env final{
public:
    explicit Env() noexcept;
    explicit Env(const Env& env) noexcept;
    explicit Env(Env&& env) noexcept;
    explicit Env(Env* parent) noexcept;
    Env& operator=(const Env& env) noexcept;
    Env& operator=(Env&& env) noexcept;
    ~Env();
    Env* parent(void);
    Env* parent(void) const;

    void add(const Str& key, [[maybe_unused]] const Nil& val);
    void add(const Str& key, const Symbol& val);
    void add(const Str& key, const String& val);
    void add(const Str& key, const Number& val);
    void add(const Str& key, const List& val);
    void add(const Str& key, const CFun& val);
    void add(const Str& key, const KFun& val);
    void add(const Str& key, const Lambda& val);
    void add(const Str& key, const Function& val);
    void add(const Str& key, const Macro& val);

    Object* update(const Str& key, const Nil& val);
    Object* update(const Str& key, const Symbol& val);
    Object* update(const Str& key, const String& val);
    Object* update(const Str& key, const Number& val);
    Object* update(const Str& key, const List& val);
    Object* update(const Str& key, const CFun& val);
    // Object* update(const Str& key, const KFun& val);
    Object* update(const Str& key, const Lambda& val);
    Object* update(const Str& key, const Function& val);
    Object* update(const Str& key, const Macro& val);

    Object* get(const Str& key) const;
    Object* find(const Str& key) const;
    bool contains(const Str& key) const;

private:
    Dict m_bindings;
    Env* m_parent;
};

// -*-
class Object{
public:
    virtual ~Object() = default;
    virtual Symbol type(void) const = 0;
    virtual bool is_nil(void) const{ return false; }
    virtual bool is_number(void) const{ return false; }
    virtual bool is_integer(void) const{ return false; }
    virtual bool is_float(void) const{ return false; }
    virtual bool is_symbol(void) const{ return false; }
    virtual bool is_string(void) const{ return false; }
    virtual bool is_list(void) const{ return false; }
    virtual bool is_keyword(void) const{ return false; }
    virtual bool is_callable(void) const{ return false; }
    virtual bool is_builtin(void) const{ return false; }
    virtual bool is_closure(void) const{ return false; }
    virtual bool is_lambda(void) const{ return false; }
    virtual bool is_function(void) const{ return false; }
    virtual bool is_macro(void) const{ return false; }
    virtual Str str(void) const{
        throw NotImplementedError("method `str()' is not implement");
    }
    virtual Str repr(void) const{
        throw NotImplementedError("method `repr()' is not implement");
    }

    bool has_doc(void) const { return this->m_docstr.length() != 0; };
    const Str& docstr(void) const{ return this->m_docstr; }
    Str& docstr(void) { return this->m_docstr; }

protected:
    Str m_docstr{};
};

// -*-
class Nil final : public Object{
public:
    explicit Nil(void) noexcept = default;
    Nil(const Nil& other) noexcept = default;
    Nil(Nil&& other) noexcept = default;
    Nil& operator=(const Nil& other) noexcept = default;
    Nil& operator=(Nil&& other) noexcept = default;
    ~Nil() = default;

    Symbol type(void) const override;
    bool is_nil(void) const override{ return true; }
    Str str(void) const override{ return "nil"; }
    Str repr(void) const override{ return "nil"; }
};

// -*-
class Number final : public Object{
public:
    explicit Number() noexcept;
    explicit Number(i64 num) noexcept;
    explicit Number(f64 num) noexcept;
    Number(const Number& other) noexcept;
    Number(Number&& other) noexcept;
    ~Number();
    Number& operator=(const Number& other) noexcept;
    Number& operator=(Number&& other) noexcept;

    Symbol type(void) const override;
    bool is_number(void) const override{ return true; }
    bool is_integer(void) const override{ return this->m_floating ? false : true; }
    bool is_float(void) const override{ return this->m_floating; }
    Str str(void) const override;
    Str repr(void) const override;

    operator i64() const;
    operator i64();
    operator f64() const;
    operator f64();

    Number& operator-();
    friend Number operator+(const Number& lhs, const Number& rhs);
    friend Number operator-(const Number& lhs, const Number& rhs);
    friend Number operator*(const Number& lhs, const Number& rhs);
    friend Number operator/(const Number& lhs, const Number& rhs);
    friend Number operator%(const Number& lhs, const Number& rhs);

    friend bool operator==(const Number& lhs, const Number& rhs);
    friend bool operator!=(const Number& lhs, const Number& rhs);
    friend bool operator<=(const Number& lhs, const Number& rhs);
    friend bool operator>=(const Number& lhs, const Number& rhs);
    friend bool operator<(const Number& lhs, const Number& rhs);
    friend bool operator>(const Number& lhs, const Number& rhs);

private:
    using Value = std::variant<f64, i64>;

    bool m_floating;
    Value m_value;

    void get(i64& num);
    void get(f64& num);
    void get(i64& num) const;
    void get(f64& num) const;
};

// -*-
class String final : public Object{
public:
    explicit String() noexcept;
    explicit String(const Str& str) noexcept;
    String(const String& other) noexcept;
    String(String&& other) noexcept;
    String& operator=(const String& other) noexcept;
    String& operator=(String&& other) noexcept;
    ~String();

    Symbol type(void) const override;
    bool is_string(void) const override{ return true; }
    Str str(void) const override{ return this->m_val; }
    Str repr(void) const override{
        std::stringstream stream;
        stream << std::quoted(this->m_val);
        return stream.str();
    }

    usize len(void) const;
    operator Str();
    operator Str() const;

    friend String operator+(const String& lhs, const String& rhs);
    friend bool operator==(const String& lhs, const String& rhs);
    friend bool operator!=(const String& lhs, const String& rhs);
    friend bool operator<=(const String& lhs, const String& rhs);
    friend bool operator>=(const String& lhs, const String& rhs);
    friend bool operator<(const String& lhs, const String& rhs);
    friend bool operator>(const String& lhs, const String& rhs);

private:
    Str m_val;
};

// -*-
class Symbol final : public Object{
public:
    explicit Symbol(const Str& val) noexcept;
    Symbol(const Symbol& other) noexcept;
    Symbol(Symbol&& other) noexcept;
    Symbol& operator=(const Symbol& other) noexcept;
    Symbol& operator=(Symbol&& other) noexcept;
    ~Symbol();

    Symbol type(void) const override;
    bool is_symbol(void) const override;
    Str str(void) const override;
    Str repr(void) const override;

    friend bool operator==(const Symbol& lhs, const Symbol& rhs);
    friend bool operator!=(const Symbol& lhs, const Symbol& rhs);

private:
    Str m_val;
};

// -*-
class List final : public Object{
public:
    explicit List() noexcept;
    explicit List(const Vec<Self>& vec) noexcept;
    List(const List& xs) noexcept;
    List(List&& xs) noexcept;
    List& operator=(const List& xs) noexcept;
    List& operator=(List&& xs) noexcept;
    ~List();

    Symbol type(void) const override;
    bool is_nil(void) const override;
    bool is_list(void) const override;
    Str str(void) const override;
    Str repr(void) const override;

    List& reverse(void);
    List reverse(void) const;
    usize len(void) const;
    Vec<Self> as_vec(void) const;
    Vec<Self> as_vec(void);

    friend List operator+(const List& lhs, const List& rhs);

private:
    Vec<Self> m_val;
};

// -*-
class Callable : public Object{
public:
    virtual ~Callable() = default;
    virtual Self call(const Vec<Self>& argv){
        throw NotImplementedError("call(argv): not implemenented");
    }
    virtual Self call(NLisp& nlisp, const Vec<Self>& argv){
        throw NotImplementedError("call(env, argv): not implemenented");
    }
};

// -*-
class Builtin final : public Callable{
public:
    explicit Builtin(const Str& name, CFun cfun, i32 minArgc=-1, i32 maxArgc=-1) noexcept;
    Builtin(const Builtin& other) noexcept;
    Builtin(Builtin&& other) noexcept;
    Builtin& operator=(const Builtin& other) noexcept;
    Builtin& operator=(Builtin&& other) noexcept;
    ~Builtin();

    Symbol type(void) const override;
    bool is_callable(void) const override;
    bool is_builtin(void) const override;
    Str str(void) const override;
    Str repr(void) const override;

    Self call(const Vec<Self>& argv) override;
    Symbol name(void) const;
    const CFun& cfun(void) const;
    i32 min_argc(void) const;
    i32 max_argc(void) const;

private:
    Symbol m_name;
    CFun m_cfun;
    i32 m_minArgc;
    i32 m_maxArgc;
};

// -*-
class KeywordFn final : public Callable{
public:
    explicit KeywordFn(const Str& name, KFun kfun, i32 minArgc=-1, i32 maxArgc=-1) noexcept;
    KeywordFn(const KeywordFn& other) noexcept;
    KeywordFn(KeywordFn&& other) noexcept;
    KeywordFn& operator=(const KeywordFn& other) noexcept;
    KeywordFn& operator=(KeywordFn&& other) noexcept;
    ~KeywordFn();

    Symbol type(void) const override;
    bool is_callable(void) const override;
    bool is_keyword(void) const override;
    Str str(void) const override;
    Str repr(void) const override;

    Self call(NLisp& nlisp, const Vec<Self>& argv) override;
    Symbol name(void) const;
    const KFun& kfun(void) const;
    i32 min_argc(void) const;
    i32 max_argc(void) const;

private:
    Symbol m_name;
    KFun m_kfun;
    i32 m_minArgc;
    i32 m_maxArgc;
};

// -*-
class Closure : public Callable{
    // NOTHING
};

// -*-
class Lambda final : public Closure{
public:
    explicit Lambda(const Vec<Symbol>& params, const Vec<Self>& body, const Env& env) noexcept;
    Lambda(const Lambda& other) noexcept;
    Lambda(Lambda&& other) noexcept;
    Lambda& operator=(const Lambda& other) noexcept;
    Lambda& operator=(Lambda&& other) noexcept;
    ~Lambda();

    Symbol type(void) const override;
    bool is_callable(void) const override;
    bool is_closure(void) const override;
    bool is_lambda(void) const override;
    Str str(void) const override;
    Str repr(void) const override;

    Self call(const Vec<Self>& argv) override;
    const Vec<Symbol>& params(void) const;
    const Vec<Self>& body(void) const;
    const Env& env(void) const;

    i32 argc(void) const;

private:
    Vec<Symbol> m_params;
    Vec<Self> m_body;
    Env m_env;
};

// -*-
class Function final : public Closure{
public:
    explicit Function(const Str& name, const Vec<Symbol>& params, const Vec<Self>& body, const Env& env) noexcept;
    Function(const Function& other) noexcept;
    Function(Function&& other) noexcept;
    Function& operator=(const Function& other) noexcept;
    Function& operator=(Function&& other) noexcept;
    ~Function();

    Symbol type(void) const override;
    bool is_callable(void) const override;
    bool is_closure(void) const override;
    bool is_function(void) const override;
    Str str(void) const override;
    Str repr(void) const override;

    Self call(const Vec<Self>& argv) override;
    const Symbol& name(void) const;
    const Vec<Symbol>& params(void) const;
    const Vec<Self>& body(void) const;
    const Env& env(void) const;
    i32 argc(void) const;

private:
    Symbol m_name;
    Vec<Symbol> m_params;
    Vec<Self> m_body;
    Env m_env;
};

// -*-
class Macro final: public Callable{
public:
    explicit Macro(const Str& name, const Vec<Symbol>& params, const Vec<Self>& body) noexcept;
    Macro(const Macro& other) noexcept;
    Macro(Macro&& other) noexcept;
    Macro& operator=(const Macro& other) noexcept;
    Macro& operator=(Macro&& other) noexcept;
    ~Macro();

    Symbol type(void) const override;
    bool is_callable(void) const override;
    bool is_macro(void) const override;
    Str str(void) const override;
    Str repr(void) const override;

    Vec<Self> expand(const Vec<Self>& argv);
    Self call(const Vec<Self>& argv) override;
    const Symbol& name(void) const;
    const Vec<Symbol>& params(void) const;
    const Vec<Self>& body(void) const;
    i32 argc(void) const;

private:
    Symbol m_name;
    Vec<Symbol> m_params;
    Vec<Self> m_body;
};

// ------------------------------------------------------------------*-
// -*- Implementation of Exceptions                                 -*-
// ------------------------------------------------------------------*-
Error::Error(const Self& self) noexcept
: m_reason{self}, m_msg{}
{}

Error::Error(const Str& msg) noexcept
: m_reason{nullptr}, m_msg{msg} {}

Error::Error(const Self& self, const Str& msg) noexcept
: m_reason{self}, m_msg{msg}
{}

Error::Error(const Error& other) noexcept
: m_reason{other.m_reason}, m_msg{other.m_msg}
{}

Error::Error(Error&& other) noexcept
: m_reason{std::move(other.m_reason)}, m_msg{std::move(other.m_msg)}
{}

Error& Error::operator=(const Error& other) noexcept{
    if(this != &other){
        this->m_reason = other.m_reason;
        this->m_msg = other.m_msg;
    }
    return *this;
}

Error& Error::operator=(Error&& other) noexcept{
    if(this != &other){
        this->m_reason = std::move(other.m_reason);
        this->m_msg = std::move(other.m_msg);
    }
    return *this;
}

const char* Error::what(void) const noexcept{
    return this->m_msg.c_str();
}

Str Error::describe(void) noexcept{
    std::stringstream stream;
    stream << "Error: " << this->m_msg;
    return stream.str();
}

Str Error::describe(void) const noexcept{
    std::stringstream stream;
    stream << "Error: " << this->m_msg;
    return stream.str();
}

// -*-
NotImplementedError::NotImplementedError(const Str& msg) noexcept
: Error(msg)
{}

// -*-
NotImplementedError::NotImplementedError(const NotImplementedError& other) noexcept
: Error(other.m_reason, other.m_msg)
{}

// -*-
NotImplementedError::NotImplementedError(NotImplementedError&& other) noexcept
: Error(std::move(other.m_reason), std::move(other.m_msg))
{}

// -*-
NotImplementedError& NotImplementedError::operator=(const NotImplementedError& other) noexcept{
    if(this != &other){
        this->m_reason = other.m_reason;
        this->m_msg = other.m_msg;
    }

    return *this;
}

// -*-
NotImplementedError& NotImplementedError::operator=(NotImplementedError&& other) noexcept{
    if(this != &other){
        this->m_reason = std::move(other.m_reason);
        this->m_msg = std::move(other.m_msg);
    }
    return *this;
}

// -*-
Str NotImplementedError::describe(void) noexcept{
    std::stringstream stream;
    stream << "NotImplementedError: " << this->m_msg;
    return stream.str();
}

// -*-
Str NotImplementedError::describe(void) const noexcept{
    std::stringstream stream;
    stream << "NotImplementedError: " << this->m_msg;
    return stream.str();
}

// -*-
ValueError::ValueError(const Self& self) noexcept
: Error(self)
{}

// -*-
ValueError::ValueError(const Str& msg) noexcept
: Error(msg)
{}

// -*-
ValueError::ValueError(const Self& self, const Str& msg) noexcept
: Error(self, msg)
{}

// -*-
ValueError::ValueError(const ValueError& other) noexcept
: Error(other.m_reason, other.m_msg)
{}

// -*-
ValueError::ValueError(ValueError&& other) noexcept
: Error(std::move(other.m_reason), std::move(other.m_msg))
{}

// -*-
ValueError& ValueError::operator=(const ValueError& other) noexcept{
    if(this != &other){
        this->m_reason = other.m_reason;
        this->m_msg = other.m_msg;
    }
    return *this;
}

// -*-
ValueError& ValueError::operator=(ValueError&& other) noexcept{
    if(this != &other){
        this->m_reason = std::move(other.m_reason);
        this->m_msg = std::move(other.m_msg);
    }
    return *this;
}

// -*-
Str ValueError::describe(void) noexcept{
    std::stringstream stream;
    stream << "ValueError: " << this->m_msg;
    return stream.str();
}

// -*-
Str ValueError::describe(void) const noexcept{
    std::stringstream stream;
    stream << "ValueError: " << this->m_msg;
    return stream.str();
}


// -*-
TypeError::TypeError(const Self& self) noexcept
: Error(self)
{}

TypeError::TypeError(const Str& msg) noexcept
: Error(msg)
{}

// -*-
TypeError::TypeError(const Self& self, const Str& msg) noexcept
: Error(self, msg)
{}

// -*-
TypeError::TypeError(const TypeError& other) noexcept
: Error(other.m_reason, other.m_msg)
{}

// -*-
TypeError::TypeError(TypeError&& other) noexcept
: Error(std::move(other.m_reason), std::move(other.m_msg))
{}

// -*-
TypeError& TypeError::operator=(const TypeError& other) noexcept{
    if(this != &other){
        this->m_reason = other.m_reason;
        this->m_msg = other.m_msg;
    }
    return *this;
}

// -*-
TypeError& TypeError::operator=(TypeError&& other) noexcept{
    if(this != &other){
        this->m_reason = std::move(other.m_reason);
        this->m_msg = std::move(other.m_msg);
    }
    return *this;
}

// -*-
Str TypeError::describe(void) noexcept{
    std::stringstream stream;
    stream << "TypeError: " << this->m_msg;
    return stream.str();
}

// -*-
Str TypeError::describe(void) const noexcept{
    std::stringstream stream;
    stream << "TypeError: " << this->m_msg;
    return stream.str();
}


// -*-
SyntaxError::SyntaxError(const Self& self) noexcept
: Error(self)
{}

// -*-
SyntaxError::SyntaxError(const Str& msg) noexcept
: Error(msg)
{}

// -*-
SyntaxError::SyntaxError(const Self& self, const Str& msg) noexcept
: Error(self, msg)
{}

// -*-
SyntaxError::SyntaxError(const SyntaxError& other) noexcept
: Error(other.m_reason, other.m_msg)
{}

// -*-
SyntaxError::SyntaxError(SyntaxError&& other) noexcept
: Error(std::move(other.m_reason), std::move(other.m_msg))
{}

// -*-
SyntaxError& SyntaxError::operator=(const SyntaxError& other) noexcept{
    if(this != &other){
        this->m_reason = other.m_reason;
        this->m_msg = other.m_msg;
    }
    return *this;
}

// -*-
SyntaxError& SyntaxError::operator=(SyntaxError&& other) noexcept{
    if(this != &other){
        this->m_reason = std::move(other.m_reason);
        this->m_msg = std::move(other.m_msg);
    }
    return *this;
}

// -*-
Str SyntaxError::describe(void) noexcept{
    std::stringstream stream;
    stream << "SyntaxError: " << this->m_msg;
    return stream.str();
}

// -*-
Str SyntaxError::describe(void) const noexcept{
    std::stringstream stream;
    stream << "SyntaxError: " << this->m_msg;
    return stream.str();
}

// -*-
RuntimeError::RuntimeError(const Self& self) noexcept
: Error(self)
{}

// -*-
RuntimeError::RuntimeError(const Str& msg) noexcept
: Error(msg)
{}

// -*-
RuntimeError::RuntimeError(const Self& self, const Str& msg) noexcept
: Error(self, msg)
{}

// -*-
RuntimeError::RuntimeError(const RuntimeError& other) noexcept
: Error(other.m_reason, other.m_msg)
{}

// -*-
RuntimeError::RuntimeError(RuntimeError&& other) noexcept
: Error(std::move(other.m_reason), std::move(other.m_msg))
{}

// -*-
RuntimeError& RuntimeError::operator=(const RuntimeError& other) noexcept{
    if(this != &other){
        this->m_reason = other.m_reason;
        this->m_msg = other.m_msg;
    }
    return *this;
}

// -*-
RuntimeError& RuntimeError::operator=(RuntimeError&& other) noexcept{
    if(this != &other){
        this->m_reason = std::move(other.m_reason);
        this->m_msg = std::move(other.m_msg);
    }
    return *this;
}

// -*-
Str RuntimeError::describe(void) noexcept{
    std::stringstream stream;
    stream << "RuntimeError: " << this->m_msg;
    return stream.str();
}

// -*-
Str RuntimeError::describe(void) const noexcept{
    std::stringstream stream;
    stream << "RuntimeError: " << this->m_msg;
    return stream.str();
}

// --------------------------------------------------------------------
// -*- Implementation of builtin objects                            -*-
// --------------------------------------------------------------------
// -*-
Symbol Nil::type(void) const{ return Symbol("nil"); }

// -*-
Number::Number() noexcept
: m_floating{false}, m_value{i64(0)}
{}

// -*-
Number::Number(i64 num) noexcept
: m_floating{false}, m_value{num}
{}

// -*-
Number::Number(f64 num) noexcept
: m_floating{true}, m_value{num}
{}

// -*-
Number::Number(const Number& other) noexcept
: m_floating{other.m_floating}, m_value{other.m_value}
{}

// -*-
Number::Number(Number&& other) noexcept
: m_floating{std::move(other.m_floating)}
, m_value{std::move(other.m_value)}
{}

// -*-
Number::~Number(){}

// -*-
Number& Number::operator=(const Number& other) noexcept{
    if(this != &other){
        this->m_floating = other.m_floating;
        this->m_value = other.m_value;
    }
    return *this;
}

Number& Number::operator=(Number&& other) noexcept{
    if(this != &other){
        this->m_floating = std::move(other.m_floating);
        this->m_value = std::move(other.m_value);
    }
    return *this;
}

// -*-
Symbol Number::type(void) const{
    return this->m_floating ? Symbol("float") : Symbol("integer");
}

// -*-
Str Number::str(void) const{
    std::stringstream stream;
    if(this->is_float()){
        f64 num{};
        this->get(num);
        stream << num;
    }else{
        i64 num{};
        this->get(num);
        stream << num;
    }
    return stream.str();
}

// -*-
Str Number::repr(void) const{
    std::stringstream stream;
    if(this->is_float()){
        f64 num{};
        this->get(num);
        stream << num;
    }else{
        i64 num{};
        this->get(num);
        stream << num;
    }
    return stream.str();
}

// -*-
Number::operator i64() const{
    if(this->is_float()){
        f64 num{};
        this->get(num);
        return static_cast<i64>(num);
    }
    i64 num{};
    this->get(num);
    return num;
}

// -*-
Number::operator i64(){
    if(this->is_float()){
        f64 num{};
        this->get(num);
        return static_cast<i64>(num);
    }
    i64 num{};
    this->get(num);
    return num;
}

// -*-
Number::operator f64() const{
    if(this->is_integer()){
        i64 num{};
        this->get(num);
        return static_cast<f64>(num);
    }
    f64 num{};
    this->get(num);
    return num;
}

// -*-
Number::operator f64(){
    if(this->is_integer()){
        i64 num{};
        this->get(num);
        return static_cast<f64>(num);
    }
    f64 num{};
    this->get(num);
    return num;
}

// -*-
Number& Number::operator-(){
    if(this->is_float()){
        f64 num{};
        this->get(num);
        this->m_value = -1.0 * num;
    }else{
        i64 num{};
        this->get(num);
        this->m_value = -1 * num;
    }
    return *this;
}

// -*-
Number operator+(const Number& lhs, const Number& rhs){
    if(lhs.is_integer() && rhs.is_integer()){
        auto x = static_cast<i64>(lhs);
        auto y = static_cast<i64>(rhs);
        return Number((x + y));
    }
    auto x = static_cast<f64>(lhs);
    auto y = static_cast<f64>(rhs);
    return Number((x + y));
}

// -*-
Number operator-(const Number& lhs, const Number& rhs){
    if(lhs.is_integer() && rhs.is_integer()){
        auto x = static_cast<i64>(lhs);
        auto y = static_cast<i64>(rhs);
        return Number((x - y));
    }
    auto x = static_cast<f64>(lhs);
    auto y = static_cast<f64>(rhs);
    return Number((x - y));
}

// -*-
Number operator*(const Number& lhs, const Number& rhs){
    if(lhs.is_integer() && rhs.is_integer()){
        auto x = static_cast<i64>(lhs);
        auto y = static_cast<i64>(rhs);
        return Number((x * y));
    }
    auto x = static_cast<f64>(lhs);
    auto y = static_cast<f64>(rhs);
    return Number((x * y));
}

// -*-
Number operator/(const Number& lhs, const Number& rhs){
    if(lhs.is_integer() && rhs.is_integer()){
        auto x = static_cast<i64>(lhs);
        auto y = static_cast<i64>(rhs);
        if(y == 0){
            throw ValueError("division by zero");
        }
        return Number((x / y));
    }
    auto x = static_cast<f64>(lhs);
    auto y = static_cast<f64>(rhs);
    if(y == 0.0){
        throw ValueError("division by zero");
    }
    return Number((x / y));
}

// -*-
Number operator%(const Number& lhs, const Number& rhs){
    if(lhs.is_integer() && rhs.is_integer()){
        auto x = static_cast<i64>(lhs);
        auto y = static_cast<i64>(rhs);
        if(y == 0){
            throw ValueError("division by zero");
        }
        return Number((x % y));
    }
    auto x = static_cast<f64>(lhs);
    auto y = static_cast<f64>(rhs);
    if(y == 0.0){
        throw ValueError("division by zero");
    }
    return Number(std::fmod(x, y));
}

// -*-
bool operator==(const Number& lhs, const Number& rhs){
    if(lhs.is_integer() && rhs.is_integer()){
        auto x = static_cast<i64>(lhs);
        auto y = static_cast<i64>(rhs);
        return (x == y);
    }
    auto x = static_cast<f64>(lhs);
    auto y = static_cast<f64>(rhs);
    return (x == y);
}

// -*-
bool operator!=(const Number& lhs, const Number& rhs){
    return !(lhs == rhs);
}

// -*-
bool operator<(const Number& lhs, const Number& rhs){
    if(lhs.is_integer() && rhs.is_integer()){
        auto x = static_cast<i64>(lhs);
        auto y = static_cast<i64>(rhs);
        return (x < y);
    }
    auto x = static_cast<f64>(lhs);
    auto y = static_cast<f64>(rhs);
    return (x < y);
}

// -*-
bool operator<=(const Number& lhs, const Number& rhs){
    return !(lhs > rhs);
}

// -*-
bool operator>=(const Number& lhs, const Number& rhs){
    return (lhs > rhs) || (lhs == rhs);    
}

// -*-
bool operator>(const Number& lhs, const Number& rhs){
    return !(lhs <= rhs);
}

// -*-
void Number::get(i64& num){
    if(this->m_floating){
        auto x = std::get<f64>(this->m_value);
        num = static_cast<i64>(x);
    }else{
        num = std::get<i64>(this->m_value);
    }
}

// -*-
void Number::get(f64& num){
    if(this->m_floating){
        num = std::get<f64>(this->m_value);
    }else{
        auto x = std::get<i64>(this->m_value);
        num = static_cast<f64>(x);
    }
}

// -*-
void Number::get(i64& num) const{
    if(this->m_floating){
        auto x = std::get<f64>(this->m_value);
        num = static_cast<i64>(x);
    }else{
        num = std::get<i64>(this->m_value);
    }
}

// -*-
void Number::get(f64& num) const{
    if(this->m_floating){
        num = std::get<f64>(this->m_value);
    }else{
        auto x = std::get<i64>(this->m_value);
        num = static_cast<f64>(x);
    }
}

// -*-
String::String() noexcept
: m_val{}
{}

// -*-
String::String(const Str& str) noexcept
: m_val{str}
{}

// -*-
String::String(const String& other) noexcept
: m_val{other.m_val}
{}

// -*-
String::String(String&& other) noexcept
: m_val{std::move(other.m_val)}
{}

// -*-
String& String::operator=(const String& other) noexcept{
    if(this != &other){
        this->m_val = other.m_val;
    }
    return *this;
}

// -*-
String& String::operator=(String&& other) noexcept{
    if(this != &other){
        this->m_val = std::move(other.m_val);
    }
    return *this;
}

// -*-
String::~String(){}


// -*-
Symbol String::type(void) const{
    return Symbol("string");
}

// -*-
usize String::len(void) const{
    return this->m_val.length();
}

// -*-
String::operator Str(){
    return this->m_val;
}

// -*-
String::operator Str() const{
    return this->m_val;
}

// -*-
String operator+(const String& lhs, const String& rhs){
    auto str = lhs.m_val + rhs.m_val;
    return String(str);
}

// -*-
bool operator==(const String& lhs, const String& rhs){
    return (lhs.m_val == rhs.m_val);
}

// -*-
bool operator!=(const String& lhs, const String& rhs){
    return !(lhs == rhs);
}

// -*-
bool operator<(const String& lhs, const String& rhs){
    return (lhs.m_val < rhs.m_val);
}

// -*-
bool operator<=(const String& lhs, const String& rhs){
    return (lhs < rhs) || (lhs == rhs);
}

// -*-
bool operator>=(const String& lhs, const String& rhs){
    return !(lhs < rhs);
}

// -*-
bool operator>(const String& lhs, const String& rhs){
    return !(lhs <= rhs);
}

// -*-
Symbol::Symbol(const Str& val) noexcept
: m_val{val}
{}

// -*-
Symbol::Symbol(const Symbol& other) noexcept
: m_val{other.m_val}
{}

// -*-
Symbol::Symbol(Symbol&& other) noexcept
: m_val{std::move(other.m_val)}
{}

// -*-
Symbol& Symbol::operator=(const Symbol& other) noexcept{
    if(this != &other){
        this->m_val = other.m_val;
    }
    return *this;
}

// -*-
Symbol& Symbol::operator=(Symbol&& other) noexcept{
    if(this != &other){
        this->m_val = std::move(other.m_val);
    }
    return *this;
}

// -*-
Symbol::~Symbol(){}

// -*-
Symbol Symbol::type(void) const{
    return Symbol("symbol");
}

// -*-
bool Symbol::is_symbol(void) const{ return true; }

// -*-
Str Symbol::str(void) const{ return this->m_val; }

// -*-
Str Symbol::repr(void) const{ return this->m_val; }

// -*-
bool operator==(const Symbol& lhs, const Symbol& rhs){
    return (lhs.m_val == rhs.m_val);
}

// -*-
bool operator!=(const Symbol& lhs, const Symbol& rhs){
    return !(lhs == rhs);
}

// -*-
List::List() noexcept
: m_val{}
{}

// -*-
List::List(const Vec<Self>& vec) noexcept
: m_val{vec}
{}

// -*-
List::List(const List& xs) noexcept
: m_val{xs.m_val}
{}

// -*-
List::List(List&& xs) noexcept
: m_val{std::move(xs.m_val)}
{}

// -*-
List& List::operator=(const List& xs) noexcept{
    if(this != &xs){
        this->m_val = xs.m_val;
    }
    return *this;
}

// -*-
List& List::operator=(List&& xs) noexcept{
    if(this != &xs){
        this->m_val = std::move(xs.m_val);
    }
    return *this;
}

// -*-
Symbol List::type(void) const{ return Symbol("list"); }

// -*-
List::~List(){}

// -*-
bool List::is_nil(void) const{ return this->len()==0; }

// -*-
bool List::is_list(void) const{ return true; }

// -*-
Str List::str(void) const{
    if(this->len() == 0){ return "()"; }

    const auto& vec = this->m_val;
    std::stringstream stream;
    stream << "(";
    for(auto i = 0; i < this->len(); i++){
        if(vec[i]->is_string()){
            stream << vec[i]->repr();
        }else{
            stream << vec[i]->str();
        }
        if(i < this->len()-1){ stream << " "; }
    }
    stream << ")";
    return stream.str();
}

// -*-
Str List::repr(void) const{
    if(this->len() == 0){ return "()"; }

    const auto& vec = this->m_val;
    std::stringstream stream;
    stream << "(";
    for(auto i = 0; i < this->len(); i++){
        if(vec[i]->is_macro()){
            auto macro = dynamic_cast<Macro*>(vec[i].get());
            stream << macro->name().str();
        }else if(vec[i]->is_builtin()){
            auto builtin = dynamic_cast<Builtin*>(vec[i].get());
            stream << builtin->name().str();
        }else if(vec[i]->is_function()){
            auto func = dynamic_cast<Function*>(vec[i].get());
            stream << func->name().str();
        }else if(vec[i]->is_keyword()){
            auto kfun = dynamic_cast<KeywordFn*>(vec[i].get());
            stream << kfun->name().str();
        }else{
            stream << vec[i]->repr();
        }
        if(i < this->len()-1){ stream << " "; }
    }
    stream << ")";
    return stream.str();
}

// -*-
List& List::reverse(void){
    Vec<Self> vec{};
    for(auto iter=this->m_val.crbegin(); iter != this->m_val.rend(); iter++ ){
        vec.push_back(*iter);
    }
    this->m_val = std::move(vec);
    return *this;
}

// -*-
List List::reverse(void) const{
    Vec<Self> vec{};
    for(auto iter=this->m_val.crbegin(); iter != this->m_val.rend(); iter++ ){
        vec.push_back(*iter);
    }
    return List(vec);
}

// -*-
usize List::len(void) const{
    return this->m_val.size();
}

// -*-
Vec<Self> List::as_vec(void) const{
    return this->m_val;
}

// -*-
Vec<Self> List::as_vec(void){
    return this->m_val;
}

// -*-
List operator+(const List& lhs, const List& rhs){
    auto vec = lhs.as_vec();
    for(const auto item: rhs.as_vec()){
        vec.push_back(item);
    }

    return List(vec);
}

// -*-
Builtin::Builtin(const Str& name, CFun cfun, i32 minArgc, i32 maxArgc) noexcept
: m_name{Symbol(name)}, m_cfun{cfun}
, m_minArgc{minArgc}, m_maxArgc{maxArgc}
{}

// -*-
Builtin::Builtin(const Builtin& other) noexcept
: m_name{other.m_name}, m_cfun{other.m_cfun}
, m_minArgc{other.m_minArgc}, m_maxArgc{other.m_maxArgc}
{}

// -*-
Builtin::Builtin(Builtin&& other) noexcept
: m_name{std::move(other.m_name)}
, m_cfun{std::move(other.m_cfun)}
, m_minArgc{std::move(other.m_minArgc)}
, m_maxArgc{std::move(other.m_maxArgc)}
{}

// -*-
Builtin& Builtin::operator=(const Builtin& other) noexcept{
    if(this != &other){
        this->m_name = other.m_name;
        this->m_cfun = other.m_cfun;
    }
    return *this;
}

// -*-
Builtin& Builtin::operator=(Builtin&& other) noexcept{
    if(this != &other){
        this->m_name = std::move(other.m_name);
        this->m_cfun = std::move(other.m_cfun);
    }
    return *this;
}

// -*-
Builtin::~Builtin(){}

// -*-
Symbol Builtin::type(void) const{ return Symbol("builtin"); }

// -*-
bool Builtin::is_callable(void) const{ return true; }

// -*-
bool Builtin::is_builtin(void) const{ return true; }

// -*-
Str Builtin::str(void) const{
    std::stringstream stream;
    stream << "<builtin::" << this->name().str();
    stream << " at " << std::hex << this->m_cfun << ">";
    return stream.str();
}

// -*-
Str Builtin::repr(void) const{
    return this->name().str();
}

// -*-
Self Builtin::call(const Vec<Self>& argv){
    auto narg = argv.size();
    if(narg < this->min_argc() && narg > this->max_argc()){
        std::stringstream stream;
        stream << this->repr() << ": incorrect number of arguments.";
        if(this->m_minArgc > 0){
            stream << "\nExpect at least " << this->m_minArgc;
        }
        if(this->m_maxArgc > 0){
            stream << ((this->m_minArgc > 0) ? " and at most " : "Expect at most " );
            stream << "at most " << this->m_maxArgc << " arguments but got ";
            stream << narg;
        }
        throw SyntaxError(stream.str());
    }

    return this->m_cfun(argv);
}

// -*-
Symbol Builtin::name(void) const{ return this->m_name; }

// -*-
const CFun& Builtin::cfun(void) const{ return this->m_cfun; }

// -*-
i32 Builtin::min_argc(void) const{ return this->m_minArgc; }

// -*-
i32 Builtin::max_argc(void) const{ return this->m_maxArgc; }

// -*-
KeywordFn::KeywordFn(const Str& name, KFun kfun, i32 minArgc, i32 maxArgc) noexcept
: m_name{Symbol(name)}
, m_kfun{kfun}
, m_minArgc{minArgc}
, m_maxArgc{maxArgc}
{}

// -*-
KeywordFn::KeywordFn(const KeywordFn& other) noexcept
: m_name{other.m_name}
, m_kfun{other.m_kfun}
, m_minArgc{other.m_minArgc}
, m_maxArgc{other.m_maxArgc}
{}

// -*-
KeywordFn::KeywordFn(KeywordFn&& other) noexcept
: m_name{std::move(other.m_name)}
, m_kfun{std::move(other.m_kfun)}
, m_minArgc{std::move(other.m_minArgc)}
, m_maxArgc{std::move(other.m_maxArgc)}
{}

KeywordFn& KeywordFn::operator=(const KeywordFn& other) noexcept{
    if(this != &other){
        this->m_name = other.m_name;
        this->m_kfun = other.m_kfun;
        this->m_minArgc = other.m_minArgc;
        this->m_maxArgc = other.m_maxArgc;
    }
    return *this;
}

// -*-
KeywordFn& KeywordFn::operator=(KeywordFn&& other) noexcept{
    if(this != &other){
        this->m_name = std::move(other.m_name);
        this->m_kfun = std::move(other.m_kfun);
        this->m_minArgc = std::move(other.m_minArgc);
        this->m_maxArgc = std::move(other.m_maxArgc);
    }
    return *this;
}

// -*-
KeywordFn::~KeywordFn(){}

// -*-
Symbol KeywordFn::type(void) const{
    return Symbol("keyword");
}

// -*-
bool KeywordFn::is_callable(void) const{ return true; }

// -*-
bool KeywordFn::is_keyword(void) const{ return true; }

// -*-
Str KeywordFn::str(void) const{
    std::stringstream stream;
    stream << "<keyword::" << this->name().str();
    stream << " at " << std::hex << this->m_kfun << ">";
    return stream.str();
}

// -*-
Str  KeywordFn::repr(void) const{
    return this->m_name.str();
}

// -*-
Self KeywordFn::call(NLisp& nlisp, const Vec<Self>& argv){
    auto narg = argv.size();
    if(narg < this->min_argc() && narg > this->max_argc()){
        std::stringstream stream;
        stream << this->repr() << ": incorrect number of arguments.";
        if(this->m_minArgc > 0){
            stream << "\nExpect at least " << this->m_minArgc;
        }
        if(this->m_maxArgc > 0){
            stream << ((this->m_minArgc > 0) ? " and at most " : "Expect at most " );
            stream << "at most " << this->m_maxArgc << " arguments but got ";
            stream << narg;
        }
        throw SyntaxError(stream.str());
    }
    
    auto fn = this->m_kfun;
    return fn(nlisp, argv);
}

// -*-
Symbol KeywordFn::name(void) const{ return this->m_name; }

// -*-
const KFun& KeywordFn::kfun(void) const{ return this->m_kfun; }

// -*-
i32 KeywordFn::min_argc(void) const{ return this->m_minArgc; }

// -*-
i32 KeywordFn::max_argc(void) const{ return this->m_maxArgc; }

// -*-
Lambda::Lambda(const Vec<Symbol>& params, const Vec<Self>& body, const Env& env) noexcept
: m_params{params}
, m_body{body}
, m_env{env}
{}

// -*-
Lambda::Lambda(const Lambda& other) noexcept
: m_params{other.m_params}
, m_body{other.m_body}
, m_env{other.m_env}
{}

// -*-
Lambda::Lambda(Lambda&& other) noexcept
: m_params{std::move(other.m_params)}
, m_body{std::move(other.m_body)}
, m_env{std::move(other.m_env)}
{}

// -*-
Lambda& Lambda::operator=(const Lambda& other) noexcept{
    if(this != &other){
        this->m_params = other.m_params;
        this->m_body = other.m_body;
        this->m_env = other.m_env;
    }
    return *this;
}

// -*-
Lambda& Lambda::operator=(Lambda&& other) noexcept{
    if(this != &other){
        this->m_params = std::move(other.m_params);
        this->m_body = std::move(other.m_body);
        this->m_env = std::move(other.m_env);
    }
    return *this;
}

// -*-
Symbol Lambda::type(void) const{ return Symbol("lambda");}

// -*-
Lambda::~Lambda(){}

// -*-
bool Lambda::is_callable(void) const{ return true; }

// -*-
bool Lambda::is_closure(void) const{ return true; }

// -*-
bool Lambda::is_lambda(void) const{ return true; }

// -*-
Str Lambda::str(void) const{
    std::stringstream stream;
    stream << "<lambda at " << std::hex << this << ">";
    return stream.str();
}

// -*-
Str Lambda::repr(void) const{
    std::stringstream stream;
    stream << "(lambda ";
    if(this->m_params.size()==0){ stream << "()\n"; }
    else{
        stream << "(";
        for(auto i=0; i < this->m_params.size(); i++){
            stream << this->m_params[i].repr();
            if(i < this->m_params.size()-1){ stream << " "; }
        }
        stream << ")\n";
    }
    if(this->has_doc()){
        stream << std::quoted(this->docstr()) << std::endl;
    }
    auto xs = List(this->m_body);
    stream << xs.repr() << ")";
    return stream.str();
}

// -*-
const Vec<Symbol>& Lambda::params(void) const{
    return this->m_params;
}

// -*-
const Vec<Self>& Lambda::body(void) const{
    return this->m_body;
}

// -*-
const Env& Lambda::env(void) const{
    return this->m_env;
}

// -*-
i32 Lambda::argc(void) const{ return this->m_params.size(); }

// -*-
Function::Function(const Str& name, const Vec<Symbol>& params, const Vec<Self>& body, const Env& env) noexcept
: m_name{Symbol(name)}
, m_params{params}
, m_body{body}
, m_env{env}
{}

// -*-
Function::Function(const Function& other) noexcept
: m_name{other.m_name}
, m_params{other.m_params}
, m_body{other.m_body}
, m_env{other.m_env}
{}

// -*-
Function::Function(Function&& other) noexcept
: m_name{std::move(other.m_name)}
, m_params{std::move(other.m_params)}
, m_body{std::move(other.m_body)}
, m_env{std::move(other.m_env)}
{}

// -*-
Function& Function::operator=(const Function& other) noexcept{
    if(this != &other){
        this->m_name = other.m_name;
        this->m_params = other.m_params;
        this->m_body = other.m_body;
        this->m_env = other.m_env;
    }
    return *this;
}

// -*-
Function& Function::operator=(Function&& other) noexcept{
    if(this != &other){
        this->m_name = other.m_name;
        this->m_params = other.m_params;
        this->m_body = other.m_body;
        this->m_env = other.m_env;
    }
    return *this;
}

// -*-
Function::~Function(){}

// -*-
Symbol Function::type(void) const{
    return Symbol("function");
}

// -*-
bool Function::is_callable(void) const{ return true; }

// -*-
bool Function::is_closure(void) const{ return true; }

// -*-
bool Function::is_function(void) const{ return true; }

// -*-
Str Function::str(void) const{
    std::stringstream stream;
    stream << "<function::" << this->m_name.str() << " at ";
    stream << std::hex << this << ">";
    return stream.str();
}

// -*-
Str Function::repr(void) const{
    std::stringstream stream;
    stream << "(fun " << this->m_name.str();
    if(this->m_params.size()==0){
        stream << "()\n";
    }else{
        stream << "(";
        for(auto i=0; i < this->m_params.size(); i++){
            stream << this->m_params[i].repr();
            if(i < this->m_params.size()-1){ stream << " "; }
        }
        stream << ")\n";
    }
    if(this->has_doc()){
        stream << std::quoted(this->docstr()) << std::endl;
    }
    auto xs = List(this->m_body);
    stream << xs.repr() << ")";
    return stream.str();
}

// -*-
const Symbol& Function::name(void) const{ return this->m_name; }

// -*-
const Vec<Symbol>& Function::params(void) const{ return this->m_params; }

// -*-
const Vec<Self>& Function::body(void) const{ return this->m_body; }

// -*-
const Env& Function::env(void) const{ return this->m_env; }

// -*-
i32 Function::argc(void) const{ return this->m_params.size(); }

// -*-
Macro::Macro(const Str& name, const Vec<Symbol>& params, const Vec<Self>& body) noexcept
: m_name{Symbol(name)}
, m_params{params}
, m_body{body}
{}

// -*-
Macro::Macro(const Macro& other) noexcept
: m_name{other.m_name}
, m_params{other.m_params}
, m_body{other.m_body}
{}

// -*-
Macro::Macro(Macro&& other) noexcept
: m_name{std::move(other.m_name)}
, m_params{std::move(other.m_params)}
, m_body{std::move(other.m_body)}
{}

// -*-
Macro& Macro::operator=(const Macro& other) noexcept{
    if(this != &other){
        this->m_name = other.m_name;
        this->m_params = other.m_params;
        this->m_body = other.m_body;
    }
    return *this;
}

// -*-
Macro& Macro::operator=(Macro&& other) noexcept{
    if(this != &other){
        this->m_name = std::move(other.m_name);
        this->m_params = std::move(other.m_params);
        this->m_body = std::move(other.m_body);
    }
    return *this;
}

// -*-
Macro::~Macro(){}

// -*-
Symbol Macro::type(void) const{ return Symbol("macro"); }

// -*-
bool Macro::is_callable(void) const{ return true; }

// -*-
bool Macro::is_macro(void) const{ return true; }

// -*-
Str Macro::str(void) const{
    std::stringstream stream;
    stream << "<macro::" << this->m_name.str() << " at ";
    stream << std::hex << this << ">";
    return stream.str();
}

// -*-
Str Macro::repr(void) const{
    std::stringstream stream;

    stream << "(macro " << this->m_name.str();
    if(this->m_params.size()==0){
        stream << "()\n";
    }else{
        stream << "(";
        for(auto i=0; i < this->m_params.size(); i++){
            stream << this->m_params[i].repr();
            if(i < this->m_params.size()-1){ stream << " "; }
        }
        stream << ")\n";
    }
    if(this->has_doc()){
        stream << std::quoted(this->docstr()) << std::endl;
    }
    auto xs = List(this->m_body);
    stream << xs.repr() << ")";
    return stream.str();
}

// -*-
const Symbol& Macro::name(void) const{ return this->m_name; }

// -*-
const Vec<Symbol>& Macro::params(void) const{ return this->m_params; }

// -*-
const Vec<Self>& Macro::body(void) const{ return this->m_body; }

// -*-
i32 Macro::argc(void) const{ return this->m_params.size(); }


// -*-
inline Self share(void){
    return std::make_shared<Nil>();
}

// -*-
inline Self share(i64 num){
    return std::make_shared<Number>(num);
}

// -*-
inline Self share(f64 num){
    return std::make_shared<Number>(num);
}

// -*-
inline Self share(const Str& str, bool symbol=false){
    if(symbol){
        return std::make_shared<Symbol>(str);
    }
    return std::make_shared<String>(str);
}

// -*-
inline Self share(const Vec<Self>& vec){
    return std::make_shared<List>(vec);
}

// -*-
inline Self share(const Str& name, CFun cfun){
    return std::make_shared<Builtin>(name, cfun);
}

// -*-
inline Self share(const Str& name, KFun kfun){
    return std::make_shared<KeywordFn>(name, kfun);
}

// -*-
inline Self share(const Vec<Symbol>& params, const Vec<Self>& body, const Env& env){
    return std::make_shared<Lambda>(params, body, env);
}

// -*-
inline Self share(const Str& name, const Vec<Symbol>& params, const Vec<Self>& body, const Env& env){
    return std::make_shared<Function>(name, params, body, env);
}

inline Self share(const Str& name, const Vec<Symbol>& params, const Vec<Self>& body){
    return std::make_shared<Macro>(name, params, body);
}

// -*-
inline Self share(const Number& num){
    return std::make_shared<Number>(num);
}

// -*-
inline Self share(const Symbol& sym){
    return std::make_shared<Symbol>(sym);
}

// -*-
inline Self share(const String& str){
    return std::make_shared<String>(str);
}

// -*-
inline Self share(const List& xs){
    return std::make_shared<List>(xs);
}

// -*-
inline Self share(const Builtin& builtin){
    return std::make_shared<Builtin>(builtin);
}

// -*-
inline Self share(const Lambda& lambda){
    return std::make_shared<Lambda>(lambda);
}

// -*-
inline Self share(const Function& function){
    return std::make_shared<Function>(function);
}

// -*-
inline Self share(const KeywordFn& kwfn){
    return std::make_shared<KeywordFn>(kwfn);
}

// -*-
inline Self share(const Macro& macro){
    return std::make_shared<Macro>(macro);
}

// -*-
inline Self share(Number&& num){
    return std::make_shared<Number>(std::move(num));
}

// -*-
inline Self share(Symbol&& sym){
    return std::make_shared<Symbol>(std::move(sym));
}

// -*-
inline Self share(String&& str){
    return std::make_shared<String>(std::move(str));
}

// -*-
inline Self share(List&& xs){
    return std::make_shared<List>(std::move(xs));
}

// -*-
inline Self share(Builtin&& builtin){
    return std::make_shared<Builtin>(std::move(builtin));
}

// -*-
inline Self share(Lambda&& lambda){
    return std::make_shared<Lambda>(std::move(lambda));
}

// -*-
inline Self share(Function&& function){
    return std::make_shared<Function>(std::move(function));
}

// -*-
inline Self share(KeywordFn&& kwfn){
    return std::make_shared<KeywordFn>(std::move(kwfn));
}

// -*-
inline Self share(Macro&& macro){
    return std::make_shared<Macro>(std::move(macro));
}

// -*-
inline Self share(Object* self){
    if(self->is_nil()){
        return share();
    }else if(self->is_number()){
        auto num = *dynamic_cast<Number*>(self);
        return share(num);
    }else if(self->is_string()){
        auto str = *dynamic_cast<String*>(self);
        return share(str);
    }else if(self->is_symbol()){
        auto sym = *dynamic_cast<Symbol*>(self);
        return share(sym);
    }else if(self->is_list()){
        auto xs = *dynamic_cast<List*>(self);
        return share(xs);
    }else if(self->is_macro()){
        auto macro = *dynamic_cast<Macro*>(self);
        return share(macro);
    }else if(self->is_function()){
        auto func = *dynamic_cast<Function*>(self);
        return share(func);
    }else if(self->is_lambda()){
        auto lambda = *dynamic_cast<Lambda*>(self);
        return share(lambda);
    }else{
        std::stringstream stream;
        stream << "Type " << std::quoted(self->type().str()) << " not processed";
        throw Error(stream.str());
    }
}

// -*-
class Parser final{
public:
    explicit Parser() noexcept = default;
    explicit Parser(const Str& src) noexcept;
    explicit Parser(const fs::path& fpath)noexcept;
    Parser(const Parser&) = delete;
    Parser& operator=(const Parser&) = delete;
    Parser(Parser&& other) noexcept;
    Parser& operator=(Parser&& other) noexcept;
    ~Parser();

    Vec<Self> parse(void);
    static Str symbolChars;

private:
    Str m_src;
    fs::path m_path;
    i32 m_offset;
    i32 m_row;
    i32 m_col;

    bool is_symbol_char(i32 c);
    void skip_whitespace(void);
    void skip_comment(void);
    void advance(i32 idx=1);
    i32 peek(i32 idx=0);
    bool match(const Token& token, const Str& sym);
    bool match(const Token& token, const Symbol& sym);
    bool is_eof(i32 idx=0);
    void expect(TokenKind kind, TokenKind expected);
    void expect(const Token& token, const Str& expected);
    Token next_token(void);
    Self parse_number(const Token& token);
    Self parse_symbol(const Token& token);
    Self parse_string(const Token& token);
};

// -*-
class NLisp final{
public:
    explicit NLisp() noexcept;
    explicit NLisp(const NLisp& other) noexcept;
    explicit NLisp(NLisp&& other) noexcept;
    NLisp& operator=(const NLisp& other) noexcept;
    NLisp& operator=(NLisp&& other) noexcept;
    ~NLisp();

    static Env prelude;
    static Env globalEnv;
    static std::map<TokenKind, Str> keywords;
    static std::map<TokenKind, Str> reservedTokens;

    static void init_env(void);

    static void repl(NLisp& nlisp);
    static void run(NLisp& nlisp, const fs::path& filepath);
    static Str readfile(const fs::path& filepath);
    static bool is_keyword(const Str& word);
    static Str to_string(TokenKind kind);
    static TokenKind to_kind(const Str& tok);

    Self eval(const Vec<Self>& argv);
    static Self eval(Env& env, const Self& self);

private:
    Env m_runtime;
    Str input(void);
    static void eval_args(Env& env, Vec<Self>& argv);
    static void check_type(bool pred, Self& self);
    static void check_type(bool pred, const Str& msg);
    static void check_type(bool pred, Self& self, const Str& msg);
    static void check_value(bool pred, const Str& msg);
    static void check_value(bool pred, const Self& self, const Str& msg);
    static void check_runtime(const Str& key, Self& result, const Env& env);

public:
    static Self cfun_integer(const Vec<Self>& argv);
    static Self cfun_float(const Vec<Self>& argv);
    static Self cfun_string(const Vec<Self>& argv);
    static Self cfun_symbol(const Vec<Self>& argv);
    static Self cfun_list(const Vec<Self>& argv);
    static Self cfun_isInteger(const Vec<Self>& argv);
    static Self cfun_isFloat(const Vec<Self>& argv);
    static Self cfun_isNumber(const Vec<Self>& argv);
    static Self cfun_isString(const Vec<Self>& argv);
    static Self cfun_isSymbol(const Vec<Self>& argv);
    static Self cfun_isList(const Vec<Self>& argv);
    static Self cfun_isCallable(const Vec<Self>& argv);
    static Self cfun_isBuiltin(const Vec<Self>& argv);
    static Self cfun_isClosure(const Vec<Self>& argv);
    static Self cfun_isFunction(const Vec<Self>& argv);
    static Self cfun_isMacro(const Vec<Self>& argv);
    static Self cfun_typeof(const Vec<Self>& argv);
    static Self cfun_add(const Vec<Self>& argv);
    static Self cfun_sub(const Vec<Self>& argv);
    static Self cfun_mul(const Vec<Self>& argv);
    static Self cfun_div(const Vec<Self>& argv);
    static Self cfun_mod(const Vec<Self>& argv);
    static Self cfun_lt(const Vec<Self>& argv);
    static Self cfun_le(const Vec<Self>& argv);
    static Self cfun_gt(const Vec<Self>& argv);
    static Self cfun_ge(const Vec<Self>& argv);
    static Self cfun_eq(const Vec<Self>& argv);
    static Self cfun_ne(const Vec<Self>& argv);
    static Self cfun_pop(const Vec<Self>& argv);
    static Self cfun_push(const Vec<Self>& argv);
    static Self cfun_append(const Vec<Self>& argv);
    static Self cfun_remove(const Vec<Self>& argv);
    static Self cfun_head(const Vec<Self>& argv);
    static Self cfun_tail(const Vec<Self>& argv);
    static Self cfun_concat(const Vec<Self>& argv);
    static Self cfun_len(const Vec<Self>& argv);
    static Self cfun_get(const Vec<Self>& argv);
    static Self cfun_set(const Vec<Self>& argv);
    static Self cfun_format(const Vec<Self>& argv);
    static Self cfun_print(const Vec<Self>& argv);
    static Self cfun_eprint(const Vec<Self>& argv);
    static Self cfun_println(const Vec<Self>& argv);
    static Self cfun_eprintln(const Vec<Self>& argv);
    static Self cfun_panic(const Vec<Self>& argv);
    static Self cfun_repr(const Vec<Self>& argv);
    static Self cfun_input(const Vec<Self>& argv);
    static Self cfun_min(const Vec<Self>& argv);
    static Self cfun_max(const Vec<Self>& argv);
    static Self cfun_map(const Vec<Self>& argv);
    static Self cfun_filter(const Vec<Self>& argv);
    static Self cfun_reduce(const Vec<Self>& argv);
    static Self cfun_apply(const Vec<Self>& argv);
    static Self cfun_zip(const Vec<Self>& argv);
    static Self cfun_random(const Vec<Self>& argv);
    static Self cfun_linspace(const Vec<Self>& argv);
    static Self cfun_range(const Vec<Self>& argv);
    static Self cfun_eval(const Vec<Self>& argv);
    static Self cfun_help(const Vec<Self>& argv);
    static Self cfun_macroexpand(const Vec<Self>& argv);
    // static Self cfun_(const Vec<Self>& argv);

    // -*-
    static Self kfun_import(NLisp& nlisp, const Vec<Self>& argv);
    static Self kfun_var(NLisp& nlisp, const Vec<Self>& argv);
    static Self kfun_let(NLisp& nlisp, const Vec<Self>& argv);
    static Self kfun_define(NLisp& nlisp, const Vec<Self>& argv);
    static Self kfun_lambda(NLisp& nlisp, const Vec<Self>& argv);
    static Self kfun_fun(NLisp& nlisp, const Vec<Self>& argv);
    static Self kfun_macro(NLisp& nlisp, const Vec<Self>& argv);
    static Self kfun_while(NLisp& nlisp, const Vec<Self>& argv);
    static Self kfun_if(NLisp& nlisp, const Vec<Self>& argv);
    static Self kfun_cond(NLisp& nlisp, const Vec<Self>& argv);
    static Self kfun_progn(NLisp& nlisp, const Vec<Self>& argv);
    static Self kfun_quasiquote(NLisp& nlisp, const Vec<Self>& argv);
    static Self kfun_quote(NLisp& nlisp, const Vec<Self>& argv);
    static Self kfun_unquote(NLisp& nlisp, const Vec<Self>& argv);
    static Self kfun_unquote_splicing(NLisp& nlisp, const Vec<Self>& argv);
};

// --------------------------------------------------------------------
// -*- Env: the environment                                         -*-
// --------------------------------------------------------------------
// -*-
Env::Env() noexcept
: m_bindings{}
, m_parent{nullptr}
{}

// -*-
Env::Env(const Env& env) noexcept
: m_bindings{env.m_bindings}
, m_parent{env.m_parent}
{}

// -*-
Env::Env(Env&& env) noexcept
: m_bindings{std::move(env.m_bindings)}
, m_parent{std::move(env.m_parent)}
{}

// -*-
Env& Env::operator=(const Env& env) noexcept{
    if(this != &env){
        this->m_bindings = env.m_bindings;
        this->m_parent = env.m_parent;
    }
    return *this;
}

Env& Env::operator=(Env&& env) noexcept{
    if(this != &env){
        this->m_bindings = std::move(env.m_bindings);
        this->m_parent = std::move(env.m_parent);
    }
    return *this;
}

// -*-
Env::~Env(){
    if(this->m_parent){ this->m_parent = nullptr; }
    this->m_bindings = {};
}

Env::Env(Env* parent) noexcept
: m_bindings{}
, m_parent{parent}
{}

// -*-
Env* Env::parent(void){ return this->m_parent; }

// -*-
Env* Env::parent(void) const{ return this->m_parent; }

// -*-
void Env::add(const Str& key, [[maybe_unused]] const Nil& val){
    this->m_bindings[key] = share();
}

// -*-
void Env::add(const Str& key, const Symbol& val){
    this->m_bindings[key] = share(val);
}

// -*-
void Env::add(const Str& key, const String& val){
    this->m_bindings[key] = share(val);
}

void Env::add(const Str& key, const Number& val){
    this->m_bindings[key] = share(val);
}

// -*-
void Env::add(const Str& key, const List& val){
    this->m_bindings[key] = share(val);
}

// -*-
void Env::add(const Str& key, const CFun& val){
    this->m_bindings[key] = share(key, val);
}

// -*-
void Env::add(const Str& key, const KFun& val){
    this->m_bindings[key] = share(key, val);
}

// -*-
void Env::add(const Str& key, const Lambda& val){
    this->m_bindings[key] = share(val);
}

// -*-
void Env::add(const Str& key, const Function& val){
    this->m_bindings[key] = share(val);
}

// -*-
void Env::add(const Str& key, const Macro& val){
    this->m_bindings[key] = share(val);
}

// -*-
Object* Env::update(const Str& key, const Nil& val){
    if(NLisp::is_keyword(key)){
        std::stringstream stream;
        stream << "`" << key << "' is a keyword: cannot be update.";
        throw ValueError(stream.str());
    }
    Object* self = nullptr;
    self = this->find(key);
    if(self == nullptr){
        std::stringstream stream;
        stream << "undefined symbol or variable `" << key << "'";
        throw RuntimeError(stream.str());
    }

    if(!this->contains(key)){
        std::stringstream stream;
        stream << "symbol `" << key << "' is defined out of scope.";
        throw RuntimeError(stream.str());
    }
    this->m_bindings[key] = share();
    return self;
}

// -*-
Object* Env::update(const Str& key, const Symbol& val){
    if(NLisp::is_keyword(key)){
        std::stringstream stream;
        stream << "`" << key << "' is a keyword: cannot be update.";
        throw ValueError(stream.str());
    }
    Object* self = nullptr;
    self = this->find(key);
    if(self == nullptr){
        std::stringstream stream;
        stream << "undefined symbol or variable `" << key << "'";
        throw RuntimeError(stream.str());
    }

    if(!this->contains(key)){
        std::stringstream stream;
        stream << "symbol `" << key << "' is defined out of scope.";
        throw RuntimeError(stream.str());
    }
    this->m_bindings[key] = share(val);
    return self;
}

// -*-
Object* Env::update(const Str& key, const String& val){
    if(NLisp::is_keyword(key)){
        std::stringstream stream;
        stream << "`" << key << "' is a keyword: cannot be update.";
        throw ValueError(stream.str());
    }
    Object* self = nullptr;
    self = this->find(key);
    if(self == nullptr){
        std::stringstream stream;
        stream << "undefined symbol or variable `" << key << "'";
        throw RuntimeError(stream.str());
    }

    if(!this->contains(key)){
        std::stringstream stream;
        stream << "symbol `" << key << "' is defined out of scope.";
        throw RuntimeError(stream.str());
    }
    this->m_bindings[key] = share(val);
    return self;
}

// -*-
Object* Env::update(const Str& key, const Number& val){
    if(NLisp::is_keyword(key)){
        std::stringstream stream;
        stream << "`" << key << "' is a keyword: cannot be update.";
        throw ValueError(stream.str());
    }
    Object* self = nullptr;
    self = this->find(key);
    if(self == nullptr){
        std::stringstream stream;
        stream << "undefined symbol or variable `" << key << "'";
        throw RuntimeError(stream.str());
    }

    if(!this->contains(key)){
        std::stringstream stream;
        stream << "symbol `" << key << "' is defined out of scope.";
        throw RuntimeError(stream.str());
    }
    this->m_bindings[key] = share(val);
    return self;
}

// -*-
Object* Env::update(const Str& key, const List& val){
    if(NLisp::is_keyword(key)){
        std::stringstream stream;
        stream << "`" << key << "' is a keyword: cannot be update.";
        throw ValueError(stream.str());
    }
    Object* self = nullptr;
    self = this->find(key);
    if(self == nullptr){
        std::stringstream stream;
        stream << "undefined symbol or variable `" << key << "'";
        throw RuntimeError(stream.str());
    }

    if(!this->contains(key)){
        std::stringstream stream;
        stream << "symbol `" << key << "' is defined out of scope.";
        throw RuntimeError(stream.str());
    }
    this->m_bindings[key] = share(val);
    return self;
}

// -*-
Object* Env::update(const Str& key, const CFun& val){
    if(NLisp::is_keyword(key)){
        std::stringstream stream;
        stream << "`" << key << "' is a keyword: cannot be update.";
        throw ValueError(stream.str());
    }
    Object* self = nullptr;
    self = this->find(key);
    if(self == nullptr){
        std::stringstream stream;
        stream << "undefined symbol or variable `" << key << "'";
        throw RuntimeError(stream.str());
    }

    if(!this->contains(key)){
        std::stringstream stream;
        stream << "symbol `" << key << "' is defined out of scope.";
        throw RuntimeError(stream.str());
    }
    this->m_bindings[key] = share(key, val);
    return self;
}

// -*-
Object* Env::update(const Str& key, const Lambda& val){
    if(NLisp::is_keyword(key)){
        std::stringstream stream;
        stream << "`" << key << "' is a keyword: cannot be update.";
        throw ValueError(stream.str());
    }
    Object* self = nullptr;
    self = this->find(key);
    if(self == nullptr){
        std::stringstream stream;
        stream << "undefined symbol or variable `" << key << "'";
        throw RuntimeError(stream.str());
    }

    if(!this->contains(key)){
        std::stringstream stream;
        stream << "symbol `" << key << "' is defined out of scope.";
        throw RuntimeError(stream.str());
    }
    this->m_bindings[key] = share(val);
    return self;
}

// -*-
Object* Env::update(const Str& key, const Function& val){
    if(NLisp::is_keyword(key)){
        std::stringstream stream;
        stream << "`" << key << "' is a keyword: cannot be update.";
        throw ValueError(stream.str());
    }
    Object* self = nullptr;
    self = this->find(key);
    if(self == nullptr){
        std::stringstream stream;
        stream << "undefined symbol or variable `" << key << "'";
        throw RuntimeError(stream.str());
    }

    if(!this->contains(key)){
        std::stringstream stream;
        stream << "symbol `" << key << "' is defined out of scope.";
        throw RuntimeError(stream.str());
    }
    this->m_bindings[key] = share(val);
    return self;
}

// -*-
Object* Env::update(const Str& key, const Macro& val){
    if(NLisp::is_keyword(key)){
        std::stringstream stream;
        stream << "`" << key << "' is a keyword: cannot be update.";
        throw ValueError(stream.str());
    }
    Object* self = nullptr;
    self = this->find(key);
    if(self == nullptr){
        std::stringstream stream;
        stream << "undefined symbol or variable `" << key << "'";
        throw RuntimeError(stream.str());
    }

    if(!this->contains(key)){
        std::stringstream stream;
        stream << "symbol `" << key << "' is defined out of scope.";
        throw RuntimeError(stream.str());
    }
    this->m_bindings[key] = share(val);
    return self;
}

// -*-
Object* Env::get(const Str& key) const{
    auto self = this->find(key);
    if(self == nullptr){
        std::stringstream stream;
        stream << "undefined symbol `" << key << "'.";
        throw RuntimeError(stream.str());
    }
    return self;
}

// -*-
Object* Env::find(const Str& key) const{
    auto entry = this->m_bindings.find(key);
    if(entry != this->m_bindings.end()){
        return entry->second.get();
    }else{
        if(this->m_parent == nullptr){ return nullptr; }
        return this->m_parent->get(key);
    }
}

// -*-
bool Env::contains(const Str& key) const{
    if(this->m_bindings.find(key) != this->m_bindings.end()){
        return true;
    }
    return false;
}

// --------------------------------------------------------------------
// -*- Parser                                                       -*-
// --------------------------------------------------------------------
// -*-
Parser::Parser(const Str& src) noexcept
: m_src{src}
, m_path{}
, m_offset{0}
, m_row{1}
, m_col{0}
{}

// -*-
Parser::Parser(const fs::path& fpath)noexcept
: m_src{}
, m_path{fpath}
, m_offset{0}
, m_row{1}
, m_col{0}
{
    // this->m_src = this->readfile();
    this->m_src = NLisp::readfile(this->m_path);
}

// -*-
Parser::Parser(Parser&& other) noexcept
: m_src{std::move(other.m_src)}
, m_path{std::move(other.m_path)}
, m_offset{std::move(other.m_offset)}
, m_row{std::move(other.m_row)}
, m_col{std::move(other.m_col)}
{}

// -*-
Parser& Parser::operator=(Parser&& other) noexcept{
    if(this != &other){
        this->m_src = std::move(other.m_src);
        this->m_path = std::move(other.m_path);
        this->m_offset = std::move(other.m_offset);
        this->m_row = std::move(other.m_row);
        this->m_col = std::move(other.m_col);
    }
    return *this;
}

Parser::~Parser(){}

// const char mlispSymbolChars[] = "~!@#$%^&*-_=+:/?<>";
Str Parser::symbolChars = "~!@#$%^&*-_=+:/?<>";

// -*-
bool Parser::is_symbol_char(i32 c){
    return std::isalnum(c) || (Parser::symbolChars.find(c) != Str::npos);
}

// -*-
void Parser::skip_whitespace(void){
    auto idx = this->m_offset;
    while(std::isspace(this->m_src[idx]) && !this->is_eof()){
        this->advance();
    }
}

// -*-
void Parser::skip_comment(void){
    while(this->peek() != '\n'){
        this->advance();
    }
}

// -*-
void Parser::advance(i32 idx){
    for(i32 i=0; i < idx; i++){
        auto c = this->m_src[this->m_offset+i];
        if(c == '\n'){
            this->m_row += 1;
            this->m_col = 0;
        }else{
            this->m_col += 1;
        }
    }
    this->m_offset += idx;
}

// -*-
i32 Parser::peek(i32 idx){
    auto ptr = (this->m_offset + idx);
    assert(ptr > 0);
    if(ptr >= this->m_src.length()){ return EOF; }
    return this->m_src[ptr];
}

// -*-
bool Parser::match(const Token& token, const Str& sym){
    return token.text == sym;
}

// -*-
bool Parser::match(const Token& token, const Symbol& sym){
    return (token.text == sym.str());
}

// -*-
bool Parser::is_eof(i32 idx){
    return ((this->m_offset + idx) >= this->m_src.length());
}

// -*-
void Parser::expect(TokenKind kind, TokenKind expected){
    auto lhs = NLisp::to_string(kind);
    auto rhs = NLisp::to_string(expected);
    if(lhs != rhs){
        std::stringstream stream;
        stream << "invalid token found. Expected '" << lhs << "' but got '";
        stream << rhs << "'";
        throw SyntaxError(stream.str());
    }
}

// -*-
void Parser::expect(const Token& token, const Str& expected){
    if(token.text != expected){
        std::stringstream stream;
        stream << "invalid token found at row " << token.row << " and column ";
        stream << token.col << ".\nExpected '" << expected << "' but got '";
        stream << token.text << "'";
        throw SyntaxError(stream.str());
    }
}

// -*-
Token Parser::next_token(void){
    auto is_signed_number_fn = [](i32 c0, i32 c1) -> bool {
        if((c0=='+' || c0=='-') || std::isdigit(c1)){
            return true;
        }
        return false;
    };
    this->skip_whitespace();
    auto c = this->peek();
    Token token;
    token.row = this->m_row;
    token.col = this->m_col;
    if(c==EOF || this->is_eof()){
        token.kind = TokenKind::Eof;
        token.text = "";    
        return token;
    }else if(!Parser::is_symbol_char(c)){
        std::stringstream stream;
        stream << "unexpected token symbol's character '" << c << "' found at ";
        stream << "row " << this->m_row << " and column " << this->m_col;
        token.text = stream.str();
        token.kind = TokenKind::INVALID;
        return token;
    }else if(c==';'){
        this->skip_comment();
        return this->next_token();
    } else if(c=='('){
        Token token;
        token.kind = TokenKind::LParen;
        token.text = "(";
        this->advance();
        return token;
    }else if(c==')'){
        Token token;
        token.kind = TokenKind::RParen;
        token.text = ")";
        this->advance();
        return token;
    }else if(is_signed_number_fn(c, this->peek(1)) || std::isdigit(c)){ // (|+|\-)[0-9]+[.]([0-9]*|[eE][+-][0-9]+)
        Str text{};
        text = this->peek();
        this->advance();
        bool floating = false;
        for(c=this->peek(); std::isdigit(c); this->advance()){
            text += static_cast<char>(c);
        }
        c = this->peek();
        if(c == '.' && (!this->is_eof(1) && std::isdigit(this->peek(1)))){
            floating = true;
            text += '.';
            this->advance();
            while(std::isdigit(this->peek())){
                text += static_cast<char>(this->peek());
                this->advance();
            }
        }else if(c == '.' && (!this->is_eof(1) && this->peek(1)=='e') && (!this->is_eof(2) && std::isdigit(this->peek(2)))){
            floating = true;
            text += ".e";
            this->advance(2);
        }else if(c == '.' && (!this->is_eof(1) && this->peek(1)=='E') && (!this->is_eof(2) && std::isdigit(this->peek(2)))){
            floating = true;
            text += ".E";
            this->advance(2);
        }

        // -*-
        c = this->peek();
        if(text.find('e') != Str::npos || text.find('E') != Str::npos){
            if((c=='+' || c=='-') && !this->is_eof(1) && !std::isdigit(this->peek(1))){
                std::stringstream stream;
                text += static_cast<char>(c);
                text += static_cast<char>(this->peek(1));
                stream << "invalid number token '" << text << "' found at ";
                stream << "row " << token.row << " and column " << token.col;
                text = stream.str();
                token.kind = TokenKind::INVALID;
                token.text = text;
                return token;
            }else{
                text += static_cast<char>(c);
                this->advance();
                while(std::isdigit(this->peek())){
                    text += static_cast<char>(this->peek());
                    this->advance();
                }
            }
        }
        if(floating){
            token.kind = TokenKind::FLOAT;
            token.text = text;
        }else{
            token.kind = TokenKind::INT;
            token.text = text;
        }
        return token;
    }else if(c == '"'){ // "..."
        Str text{};
        this->advance();
        c = this->peek();
        while(c != '"'){
            if(c==EOF){
                token.kind = TokenKind::Eof;
                std::stringstream stream;
                stream << "malformed string encountered at row " << token.row << " and ";
                stream << "column " << token.col;
                token.text = stream.str();
                return token;
            }
            if(c=='\\'){
                c = this->peek();
                if(c==EOF){
                    token.kind = TokenKind::Eof;
                    std::stringstream stream;
                    stream << "malformed string encountered at row " << token.row << " and ";
                    stream << "column " << token.col;
                    token.text = stream.str();
                    return token;
                }
                switch(c){
                case 'n':
                    text += "\n"; break;
                case 't':
                    text += "\t"; break;
                case 'r':
                    text += "\r"; break;
                case 'f':
                    text += "\f"; break;
                case 'b':
                    text += "\b"; break;
                case '\\':
                    text += "\\"; break;
                default:{
                        std::stringstream stream;
                        stream << "invalid escape character '\\" << static_cast<char>(c) << "'";
                        text = stream.str();
                        token.text = text;
                        token.kind = TokenKind::INVALID;
                        return token;
                    }//
                }
                this->advance(2);
                c = this->peek();
                continue;
            }
            text += static_cast<char>(c);
            this->advance();
            c = this->peek();
        }
        token.kind = TokenKind::STRING;
        token.text = text;
        return token;
    }else{
        if(c=='\''){
            token.kind = TokenKind::Quote;
            token.text = "'";
            this->advance();
            return token;
        }else if(c == ','){
            if(this->peek()=='@'){
                token.kind = TokenKind::UnquoteSplicing;
                token.text = ",@";
                this->advance(2);
                return token;
            }else{
                token.kind = TokenKind::Unquote;
                token.text = ",";
                this->advance();
                return token;
            }
        }else if(c=='`'){
            token.kind = TokenKind::Quasiquote;
            token.text = "`";
            this->advance();
            return token;
        }else{
            Str text{};
            text = static_cast<char>(c);
            this->advance();
            c = this->peek();
            while(!std::isspace(c) || !this->is_eof()){
                text += static_cast<char>(c);
                this->advance();
                c = this->peek();
            }
            if(NLisp::is_keyword(text)){
                token.kind = NLisp::to_kind(text);
                token.text = text;
                return token;
            }else{
                token.kind = TokenKind::IDENT;
                token.text = text;
                return token;
            }
        }
    }
}

// -*-
Self Parser::parse_number(const Token& token){
    if(token.kind==TokenKind::INT){
        i64 num = std::stoll(token.text);
        return share(num);
    }
    f64 num = std::stod(token.text);
    return share(num);
}

// -*-
Self Parser::parse_symbol(const Token& token){
    return share(token.text, true);
}

// -*-
Self Parser::parse_string(const Token& token){
    return share(token.text);
}

// -*-
Vec<Self> Parser::parse(void){
    Vec<Self> vec{};
    auto tok = this->next_token();
    while(tok.kind != TokenKind::Eof){
        if(tok.kind==TokenKind::INVALID){
            throw SyntaxError(tok.text);
        }else if(tok.kind==TokenKind::INT || tok.kind==TokenKind::FLOAT){
            vec.push_back(std::move(this->parse_number(tok)));
        }else if(tok.kind==TokenKind::STRING){
            vec.push_back(std::move(this->parse_string(tok)));
        }else{
            vec.push_back(std::move(this->parse_symbol(tok)));
        }
    }
    return vec;
}

// --------------------------------------------------------------------
// -*- Implementation of NLisp interpreter                          -*-
// --------------------------------------------------------------------
Env NLisp::prelude{};
Env NLisp::globalEnv{};

std::map<TokenKind, Str> NLisp::keywords = {
#define NLISP_DEF(tok, name) {TokenKind::tok, name},
    NLISP_KEYWORDS()
#undef NLISP_DEF
};

std::map<TokenKind, Str> NLisp::reservedTokens = {
#define NLISP_DEF(tok, name) {TokenKind::tok, name},
    NLISP_TOKENS()
#undef NLISP_DEF
};

// -*-
NLisp::NLisp() noexcept
: m_runtime{Env{}}
{}

// -*-
NLisp::NLisp(const NLisp& other) noexcept
: m_runtime{other.m_runtime}
{}

// -*-
NLisp::NLisp(NLisp&& other) noexcept
: m_runtime{std::move(other.m_runtime)}
{}

// -*-
NLisp& NLisp::operator=(const NLisp& other) noexcept{
    if(this != &other){
        this->m_runtime = other.m_runtime;
    }
    return *this;
}

// -*-
NLisp& NLisp::operator=(NLisp&& other) noexcept{
    if(this != &other){
        this->m_runtime = std::move(other.m_runtime);
    }
    return *this;
}

// -*-
NLisp::~NLisp(){}

// -*-
void NLisp::init_env(void){
    //NLisp::prelude = Env();
    NLisp::prelude.add("pi", Number(3.141592653589793));
    //! @todo: Add symbols: Error, ValueError, SyntaxError, TypeError, RuntimeError, ...
    // -*-
    // -*-
    NLisp::prelude.add("import", NLisp::kfun_import);
    NLisp::prelude.add("var", NLisp::kfun_var);
    NLisp::prelude.add("let", NLisp::kfun_let);
    NLisp::prelude.add("define", NLisp::kfun_define);
    NLisp::prelude.add("lambda", NLisp::kfun_lambda);
    NLisp::prelude.add("fun", NLisp::kfun_fun);
    NLisp::prelude.add("macro", NLisp::kfun_macro);
    NLisp::prelude.add("while", NLisp::kfun_while);
    NLisp::prelude.add("if", NLisp::kfun_if);
    NLisp::prelude.add("cond", NLisp::kfun_cond);
    NLisp::prelude.add("progn", NLisp::kfun_progn);
    NLisp::prelude.add("quasiquote", NLisp::kfun_quasiquote);
    NLisp::prelude.add("quote", NLisp::kfun_quote);
    NLisp::prelude.add("unquote", NLisp::kfun_unquote);
    NLisp::prelude.add("unquote-splicing", NLisp::kfun_unquote_splicing);
    // -*-
    NLisp::prelude.add("integer", NLisp::cfun_integer);
    NLisp::prelude.add("float", NLisp::cfun_float);
    NLisp::prelude.add("string", NLisp::cfun_string);
    NLisp::prelude.add("symbol", NLisp::cfun_symbol);
    NLisp::prelude.add("list", NLisp::cfun_list);
    NLisp::prelude.add("integer?", NLisp::cfun_isInteger);
    NLisp::prelude.add("float?", NLisp::cfun_isFloat);
    NLisp::prelude.add("number?", NLisp::cfun_isNumber);
    NLisp::prelude.add("string?", NLisp::cfun_isString);
    NLisp::prelude.add("symbol?", NLisp::cfun_isSymbol);
    NLisp::prelude.add("list?", NLisp::cfun_isList);
    NLisp::prelude.add("callable?", NLisp::cfun_isCallable);
    NLisp::prelude.add("builtin?", NLisp::cfun_isBuiltin);
    NLisp::prelude.add("closure?", NLisp::cfun_isClosure);
    NLisp::prelude.add("function?", NLisp::cfun_isFunction);
    NLisp::prelude.add("macro?", NLisp::cfun_isMacro);
    NLisp::prelude.add("typeof", NLisp::cfun_typeof);
    NLisp::prelude.add("+", NLisp::cfun_add);
    NLisp::prelude.add("-", NLisp::cfun_sub);
    NLisp::prelude.add("*", NLisp::cfun_mul);
    NLisp::prelude.add("/", NLisp::cfun_div);
    NLisp::prelude.add("%", NLisp::cfun_mod);
    NLisp::prelude.add("<", NLisp::cfun_lt);
    NLisp::prelude.add("<=", NLisp::cfun_le);
    NLisp::prelude.add(">", NLisp::cfun_gt);
    NLisp::prelude.add(">=", NLisp::cfun_ge);
    NLisp::prelude.add("=", NLisp::cfun_eq);
    NLisp::prelude.add("!=", NLisp::cfun_ne);
    NLisp::prelude.add("pop", NLisp::cfun_pop);
    NLisp::prelude.add("push", NLisp::cfun_push);
    NLisp::prelude.add("append", NLisp::cfun_append);
    NLisp::prelude.add("remove", NLisp::cfun_remove);
    NLisp::prelude.add("head", NLisp::cfun_head);
    NLisp::prelude.add("tail", NLisp::cfun_tail);
    NLisp::prelude.add("concat", NLisp::cfun_concat);
    NLisp::prelude.add("len", NLisp::cfun_len);
    NLisp::prelude.add("get", NLisp::cfun_get);
    NLisp::prelude.add("set", NLisp::cfun_set);
    NLisp::prelude.add("format", NLisp::cfun_format);
    NLisp::prelude.add("print", NLisp::cfun_print);
    NLisp::prelude.add("eprint", NLisp::cfun_eprint);
    NLisp::prelude.add("println", NLisp::cfun_println);
    NLisp::prelude.add("eprintln", NLisp::cfun_eprintln);
    NLisp::prelude.add("panic", NLisp::cfun_panic);
    NLisp::prelude.add("repr", NLisp::cfun_repr);
    NLisp::prelude.add("input", NLisp::cfun_input);
    NLisp::prelude.add("min", NLisp::cfun_min);
    NLisp::prelude.add("max", NLisp::cfun_max);
    NLisp::prelude.add("map", NLisp::cfun_map);
    NLisp::prelude.add("filter", NLisp::cfun_filter);
    NLisp::prelude.add("reduce", NLisp::cfun_reduce);
    NLisp::prelude.add("apply", NLisp::cfun_apply);
    NLisp::prelude.add("zip", NLisp::cfun_zip);
    NLisp::prelude.add("random", NLisp::cfun_random);
    NLisp::prelude.add("linspace", NLisp::cfun_linspace);
    NLisp::prelude.add("range", NLisp::cfun_range);
    NLisp::prelude.add("eval", NLisp::cfun_eval);
    NLisp::prelude.add("help", NLisp::cfun_help);
    NLisp::prelude.add("macroexpand", NLisp::cfun_macroexpand);

    NLisp::globalEnv = Env(&NLisp::prelude);
    return;
}

// -*-
void NLisp::repl(NLisp& nlisp){
    static i32 id = 0;
    auto promptfn = [](i32 idx){
        std::cout << "\x1b[92mnlisp:\x1b[94m" << idx << "\x1b[0m>> ";
    };

    while(true){
        promptfn(++id);
        try{
            auto src = nlisp.input();
            if(src==":q" || src==":quit"){
                break;
            }
            //! @todo: also intercept shell commands like 'ls', 'cd', ...
            //! @todo: add the command ":diary filename"
            Parser parser(src);
            auto vec = parser.parse();
            auto result = nlisp.eval(vec);
            std::cout << result->str() << std::endl;
        }catch(const Error& err){
            std::cerr << err.describe() << std::endl;
        }catch(std::exception* err){
            std::cerr << err->what() << std::endl;
        }catch(...){
            std::cerr << "unknown error occurred." << std::endl;
        }
    }
    return;
}

// -*-
void NLisp::run(NLisp& nlisp, const fs::path& filepath){
    if(!fs::exists(filepath)){
        std::cerr << "file \"" << filepath << "\" not found." << std::endl;
        std::exit(EXIT_FAILURE);
    }
    try{
        Parser parser(filepath);
        auto vec = parser.parse();
        [[maybe_unused]] auto result = nlisp.eval(vec);
    }catch(const Error& err){
        std::cerr << err.describe() << std::endl;
        std::terminate();
    }catch(std::exception* err){
        std::cerr << err->what() << std::endl;
        std::terminate();
    }catch(...){
        std::cerr << "unknown error occurred." << std::endl;
        std::terminate();
    }
    return;
}

// -*-
Str NLisp::readfile(const fs::path& filepath){
    if(!fs::exists(filepath)){
        std::stringstream stream;
        stream << "file `" << filepath << "' not found.";
        throw Error(stream.str());
    }
    auto filename = filepath.string();
    std::ifstream fin(filename, std::ios::in | std::ios::binary);
    const auto size = fs::file_size(filepath);
    std::string src(size, '\0');
    fin.read(src.data(), size);
    fin.close();
    return src;
}

// -*-
bool NLisp::is_keyword(const Str& word){
    for(const auto& [_, key]: NLisp::keywords){
        if(key==word){ return true; }
    }
    return false;
}

// -*-
Str NLisp::to_string(TokenKind kind){
    auto none = (
        kind==TokenKind::Eof ||
        kind==TokenKind::INT ||
        kind==TokenKind::FLOAT ||
        kind==TokenKind::STRING
    );
    if(kind==TokenKind::INVALID){
        throw Error("invalid token found.");
    }else if(none){
        return "";
    }
    Str ans{};
    for(const auto& [key, val]: NLisp::reservedTokens){
        if(key == kind){
            ans = val;
            break;
        }
    }
    return ans;
}

// -*-
TokenKind NLisp::to_kind(const Str& tok){
    TokenKind kind = TokenKind::INVALID;
    for(const auto& [key, val]: NLisp::reservedTokens){
        if(val==tok){
            kind = key;
            break;
        }
    }
    return kind;
}

// -*-
Str NLisp::input(void){
    std::stack<char> parens{};
    char c{};
    std::cin >> c;
    Str src{};
    Str indent(4, ' ');
    if(c=='('){
        parens.push(c);
        std::cin.unget();
        bool first = true;
        while(!parens.empty()){
            if(first){
                parens.pop();
                first = false;
            }
            Str line{};
            std::getline(std::cin >> std::ws, line);
            src += line + "\n";
            for(int i=0; i < line.length(); i++){
                c = line[i];
                if(c == ')'){ parens.pop(); }
                else if(c=='('){ parens.push(c); }
            }
            auto level = parens.size();
            if(level != 0){
                for(int k=0; k < level; k++){
                    std::cout << indent;
                }
            }
        }
    }else{
        std::cin.unget();
        std::getline(std::cin >> std::ws, src);
    }
    return src;
}

// -*-
void NLisp::eval_args(Env& env, Vec<Self>& argv){
    for(usize i=0; i < argv.size(); i++){
        argv[i] = eval(env, argv[i]);
    }
    return;
}

// -*-
Self NLisp::eval(const Vec<Self>& argv){
    Vec<Self> vec{};
    auto isLiteralFn = [](const Self& self){
        if(self->is_number() || self->is_string()){ return true; }
        return false;
    };
    auto isParenFn = [](const Symbol& sym){
        if(sym==Symbol("(") || sym==Symbol(")")){ return true; }
        return false;
    };

    auto start = argv.cbegin();
    auto end = argv.cend();
    for(auto iter=start; iter!=end; iter++){
        auto item = *iter;
        if(item->is_nil()){
            // vec.push_back(std::move(item));
            continue;
        }else if(isLiteralFn(item)){// string or numbers
            vec.push_back(std::move(item));
        }else if(item->is_symbol()){// free-variable
            auto sym = *dynamic_cast<Symbol*>(item.get());
            if(isParenFn(sym)){
                std::stringstream stream;
                stream << "unexpected variable name: " << std::quoted(sym.str());
                throw ValueError(stream.str());
            }
            vec.push_back(NLisp::eval(this->m_runtime, item));
        }else if(item->is_list()){// function call or special form application
            auto xs = *dynamic_cast<List*>(item.get());
            // (symbol ...)
            if(xs.len() < 3){
                std::stringstream stream;
                stream << "invalid function call or special form application in the expression:\n";
                stream << item->repr();
                throw SyntaxError(stream.str());
            }
            auto xvec = xs.as_vec();
            if(!xvec[0]->is_symbol() && !xvec[xs.len()-1]->is_symbol()){
                std::stringstream stream;
                stream << "invalid function call or special form application in the expression:\n";
                stream << item->repr();
                throw SyntaxError(stream.str());
            }
            auto fst = *dynamic_cast<Symbol*>(xvec[0].get());
            auto lst = *dynamic_cast<Symbol*>(xvec[1].get());
            if(fst != Symbol("(") && lst != Symbol(")")){
                std::stringstream stream;
                stream << "invalid function call or special form application in the expression:\n";
                stream << item->repr();
                throw SyntaxError(stream.str());
            }
            xvec = Vec<Self>(xvec.cbegin()+1, xvec.cend()-1);
            if(!xvec[0]->is_symbol()){
                std::stringstream stream;
                stream << "invalid function call or special form application in the expression:\n";
                stream << item->repr();
                throw SyntaxError(stream.str());
            }
            auto sym = *dynamic_cast<Symbol*>(xvec[0].get());
            auto func = this->m_runtime.get(sym.str());
            if(!func->is_callable()){
                std::stringstream stream;
                stream << "invalid function call or special form application in the expression:\n";
                stream << item->repr() << "\n";
                stream << sym.str() << " is not a callable";
                throw SyntaxError(stream.str());
            }
            auto args = Vec<Self>(xvec.cbegin()+1, xvec.cend());
            NLisp::eval_args(this->m_runtime, args);
            if(NLisp::is_keyword(sym.str())){
                auto sform = dynamic_cast<Callable*>(func);
                vec.push_back(sform->call(*this, args));
            }else{
                auto fun = dynamic_cast<Callable*>(func);
                vec.push_back(fun->call(args));
            }
        }else{ //
            std::stringstream stream;
            stream << "an error occurred in the expression:\n";
            stream << item->repr();
            throw Error(stream.str());
        }
    }
    
    return (vec.size()==0 ? share() : std::move(vec[vec.size()-1]));
}

Self NLisp::eval(Env& env, const Self& self){
    auto isLiteral = [](const Self& arg){
        if(arg->is_number() && arg->is_string()){ return true; }
        return false;
    };
    if(self->is_nil()){
        return share();
    }else if(isLiteral(self)){
        return std::move(self);
    }else if(self->is_symbol()){
        auto sym = dynamic_cast<Symbol*>(self.get());
        auto ans = env.get(sym->str());
        return share(ans);
    }else{
        std::stringstream stream;
        stream << std::quoted(self->type().str()) << " is not an atom";
        throw Error(stream.str());
    }
}

// -*-
void NLisp::check_type(bool pred, Self& self){
    //!@todo
}

// -*-
void NLisp::check_type(bool pred, const Str& msg){
    //!@todo
}

// -*-
void NLisp::check_type(bool pred, Self& self, const Str& msg){
    //!@todo
}

// -*-
void NLisp::check_value(bool pred, const Str& msg){
    //!@todo
}

// -*-
void NLisp::check_value(bool pred, const Self& self, const Str& msg){
    //!@todo
}

// -*-
void NLisp::check_runtime(const Str& key, Self& result, const Env& env){
    //!@todo
}

// -*-
static
Str integerDoc = "(integer arg)\nConvert a number or a numeric string to an integer\n\n"
    "Examples:\n"
    "---------\n"
    "   (integer 3.14)          ;-> 3\n"
    "   (integer \"2012\")      ;-> 2012\n"
    "   (integer 2)             ;-> 2\n"
    "   (integer \"hello\")     ;-> error...\n";

// -*-
Self NLisp::cfun_integer(const Vec<Self>& argv){
    auto pred = (argv.size() == 1);
    Str msg = "`integer`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    pred = (self->is_number() || self->is_string());
    msg = "`integer`: invalid argument type.\nExpect a number or string value but got ";
    msg += self->type().str();
    NLisp::check_type(pred, msg);
    i64 num{};
    if(self->is_number()){
        auto xnum = *dynamic_cast<Number*>(self.get());
        num = static_cast<i64>(xnum);
    }else{
        auto str = *dynamic_cast<String*>(self.get());
        auto isfloating = [](const Str& xstr){
            bool tst = (
                xstr.find('.') != Str::npos ||
                xstr.find('e') != Str::npos ||
                xstr.find('E') != Str::npos
            );
            return tst;
        };
        size_t size{};
        if(isfloating(str)){
            try{
                auto xval = std::stod(str, &size);
                if(size != str.len()){
                    auto emsg = "`integer`: '" + self->str() + "' is not a numeric string";
                    throw ValueError(emsg);
                }
                num = static_cast<i64>(xval);
            }catch(const ValueError& err){
                throw ValueError(err.what());
            }catch(const std::invalid_argument& err){
                throw ValueError(err.what());
            }catch(const std::out_of_range& err){
                throw ValueError(err.what());
            }catch(...){
                throw Error("`integer`: invalid application of `integer'");
            }
        }else{
            try{
                auto xval = std::stoll(str, &size);
                if(size != str.len()){
                    auto emsg = "`integer`: '" + self->str() + "' is not a numeric string";
                    throw ValueError(emsg);
                }
                num = static_cast<i64>(xval);
            }catch(const ValueError& err){
                throw ValueError(err.what());
            }catch(const std::invalid_argument& err){
                throw ValueError(err.what());
            }catch(const std::out_of_range& err){
                throw ValueError(err.what());
            }catch(...){
                throw Error("`integer`: invalid application of `integer'");
            }
        }
    }

    return share(num);
}

// -*-
static Str floatDoc = "(float arg)\nConvert a number or string to a float\n\n"
    "Examples:\n"
    "---------\n"
    "   (float 3.14)        ;-> 3.14\n"
    "   (flaot 2)           ;-> 2.0\n"
    "   (float \"2.72\")    ;-> 2.72\n"
    "   (float \"hello\")   ;-> error...\n";
// -*-
Self NLisp::cfun_float(const Vec<Self>& argv){
    auto pred = (argv.size() == 1);
    Str msg = "`float`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    pred = (self->is_number() || self->is_string());
    msg = "`float`: invalid argument type.\nExpect a number or string value but got ";
    msg += self->type().str();
    NLisp::check_type(pred, msg);
    f64 num{};
    if(self->is_number()){
        auto xnum = *dynamic_cast<Number*>(self.get());
        num = static_cast<f64>(xnum);
    }else{
        auto str = *dynamic_cast<String*>(self.get());
        auto isfloating = [](const Str& xstr){
            bool tst = (
                xstr.find('.') != Str::npos ||
                xstr.find('e') != Str::npos ||
                xstr.find('E') != Str::npos
            );
            return tst;
        };
        size_t size{};
        if(isfloating(str)){
            try{
                auto xval = std::stod(str, &size);
                if(size != str.len()){
                    auto emsg = "`float`: '" + self->str() + "' is not a numeric string";
                    throw ValueError(emsg);
                }
                num = static_cast<f64>(xval);
            }catch(const ValueError& err){
                throw ValueError(err.what());
            }catch(const std::invalid_argument& err){
                throw ValueError(err.what());
            }catch(const std::out_of_range& err){
                throw ValueError(err.what());
            }catch(...){
                throw Error("`float`: invalid application of `float'");
            }
        }else{
            try{
                auto xval = std::stoll(str, &size);
                if(size != str.len()){
                    auto emsg = "`float`: '" + self->str() + "' is not a numeric string";
                    throw ValueError(emsg);
                }
                num = static_cast<f64>(xval);
            }catch(const ValueError& err){
                throw ValueError(err.what());
            }catch(const std::invalid_argument& err){
                throw ValueError(err.what());
            }catch(const std::out_of_range& err){
                throw ValueError(err.what());
            }catch(...){
                throw Error("`float`: invalid application of `float'");
            }
        }
    }

    return share(num);
}

static Str stringDoc = "(string arg)\nConvert an object to string\n\n"
    "Examples:\n"
    "---------\n"
    "   (string 2)              ;-> 2\n"
    "   (string 3.14)           ;-> 3.14\n"
    "   (string (list 1 2 3))   ;-> \"(list 1 2 3)\"\n";

Self NLisp::cfun_string(const Vec<Self>& argv){
    auto pred = argv.size() == 1;
    Str msg = "`string`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    return share(self->str());
}

static Str symbolDoc = "(symbol arg)\nConvert arg to a symbol object.\n\n"
    "Examples:\n"
    "---------\n"
    "   (symbol \"name\")   ;-> name\n"
    "   (symbol name)       ;-> name\n"
    "   (symbol 23.2)       ;-> error...\n";
Self NLisp::cfun_symbol(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg = "`symbol`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    pred = (self->is_string() || self->is_symbol());
    msg = "`symbol`: expect a string or a symbol but got ";
    msg += self->type().str();
    NLisp::check_type(pred, msg);
    return share(self->str(), true);
}

static Str listDoc = "(list arg0 arg1 ...)\nCreate a new list of objects.\n\n"
    "Examples:\n"
    "---------\n"
    "   (list)                              ;-> ()\n"
    "   (list 1 2 3)                        ;-> (1 2 3)\n"
    "   (list 'var x 2)                     ;-> ((quote var) x 2)\n"
    "   (list \"Rust\" \"C++\" \"Python\")  ;-> (Rust C++ Python)\n";
Self NLisp::cfun_list(const Vec<Self>& argv){
    return share(argv);
}

static Str isIntegerDoc = "(integer? arg)\nCheck whether arg is an integer\n\n"
    "Examples:\n"
    "---------\n"
    "   (integer? 1)        ;-> true\n"
    "   (integer? 1.2)      ;-> false\n"
    "   (integer? nil)      ;-> false\n"
    "   (integer? name)     ;-> false\n";
Self NLisp::cfun_isInteger(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg = "`integer?`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    if(self->is_integer()){
        return share("true", true);
    }
    return share("false", true);
}

static Str isFloatDoc = "(float? arg)\nCheck whether arg is a floating point number\n\n"
    "Examples:\n"
    "---------\n"
    "   (float? 1)        ;-> true\n"
    "   (float? 1.2)      ;-> true\n"
    "   (float? nil)      ;-> false\n"
    "   (float? name)     ;-> false\n";
Self NLisp::cfun_isFloat(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg = "`float?`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    if(self->is_float()){
        return share("true", true);
    }
    return share("false", true);
}

static Str isNumberDoc = "(number? arg)\nCheck whether arg is a number\n\n"
    "Examples:\n"
    "---------\n"
    "   (number? 1)        ;-> true\n"
    "   (number? 1.2)      ;-> true\n"
    "   (number? nil)      ;-> false\n"
    "   (number? name)     ;-> false\n";
Self NLisp::cfun_isNumber(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg = "`number?`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    if(self->is_number()){
        return share("true", true);
    }
    return share("false", true);
}

static Str isStringDoc = "(string? arg)\nCheck whether arg is a string\n\n"
    "Examples:\n"
    "---------\n"
    "   (string? 1)        ;-> false\n"
    "   (string? 1.2)      ;-> false\n"
    "   (string? nil)      ;-> false\n"
    "   (string? \"name\") ;-> true\n";
Self NLisp::cfun_isString(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg = "`string?`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    if(self->is_string()){
        return share("true", true);
    }
    return share("false", true);
}

static Str isSymbolDoc = "(symbol? arg)\nCheck whether arg is a symbol\n\n"
    "Examples:\n"
    "---------\n"
    "   (symbol? 1)        ;-> false\n"
    "   (symbol? 1.2)      ;-> false\n"
    "   (symbol? nil)      ;-> true\n"
    "   (symbol? name)     ;-> true\n";
Self NLisp::cfun_isSymbol(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg = "`symbol?`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    if(self->is_symbol()){
        return share("true", true);
    }
    return share("false", true);
}

static Str isListDoc = "(list? arg)\nCheck whether arg is a list\n\n"
    "Examples:\n"
    "---------\n"
    "   (list? 1)               ;-> false\n"
    "   (list? 1.2)             ;-> false\n"
    "   (list? nil)             ;-> true\n"
    "   (list? name)            ;-> false\n"
    "   (var x (list 1 2 3))    ;-> (1 2 3)\n"
    "   (list? x)               ;-> true\n";
Self NLisp::cfun_isList(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg = "`list?`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    if(self->is_list()){
        return share("true", true);
    }
    return share("false", true);
}

static Str isCallableDoc = "(callable? arg)\nCheck whether arg is a callable\n\n"
    "Examples:\n"
    "---------\n"
    "   (callable? -)                   ;-> true\n"
    "   (callable? +)                   ;-> true\n"
    "   (callable? nil)                 ;-> false\n"
    "   (callable? 1)                   ;-> false\n"
    "   (fun axpy(a x y) (+ (* a x) y)) ;-> axpy\n"
    "   (callable? axpy)                ;-> true\n"
    "   (macro adder(x y)\n"
    "       (cond\n"
    "           ((and (number? x) (number? y)) (+ x y))\n"
    "           ((and (string? x) (string? y)) (concat x y))\n"
    "           ((and (list? x) (list? y) (concat x y)))\n"
    "           (true (panic \"incompatible arguments types\")))    ;-> adder\n"
    "   (callable? adder)               ;-> true\n";
Self NLisp::cfun_isCallable(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg = "`callable?`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    if(self->is_callable()){
        return share("true", true);
    }
    return share("false", true);
}

static Str isBuiltinDoc = "(builtin? arg)\nCheck whether arg is a builtin function\n\n"
    "Examples:\n"
    "---------\n"
    "   (builtin? -)                        ;-> true\n"
    "   (builtin? +)                        ;-> true\n"
    "   (builtin? nil)                      ;-> false\n"
    "   (builtin? 1)                        ;-> false\n"
    "   (fun axpy(a x y) (+ (* a x) y))     ;-> axpy\n"
    "   (builtin? axpy)                     ;-> false\n"
    "   (macro adder(x y)\n"
    "       (cond\n"
    "           ((and (number? x) (number? y)) (+ x y))\n"
    "           ((and (string? x) (string? y)) (concat x y))\n"
    "           ((and (list? x) (list? y) (concat x y)))\n"
    "           (true (panic \"incompatible arguments types\")))    ;-> adder\n"
    "   (builtin? adder)                    ;-> false\n";
Self NLisp::cfun_isBuiltin(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg = "`builtin?`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    if(self->is_builtin()){
        return share("true", true);
    }
    return share("false", true);
}

static Str isClosureDoc = "(closure? arg)\nCheck whether arg is a closure\n\n"
    "Examples:\n"
    "---------\n"
    "   (closure? -)                        ;-> true\n"
    "   (closure? +)                        ;-> true\n"
    "   (closure? nil)                      ;-> false\n"
    "   (closure? 1)                        ;-> false\n"
    "   (fun axpy(a x y) (+ (* a x) y))     ;-> axpy\n"
    "   (closure? axpy)                     ;-> true\n"
    "   (macro adder(x y)\n"
    "       (cond\n"
    "           ((and (number? x) (number? y)) (+ x y))\n"
    "           ((and (string? x) (string? y)) (concat x y))\n"
    "           ((and (list? x) (list? y) (concat x y)))\n"
    "           (true (panic \"incompatible arguments types\")))    ;-> adder\n"
    "   (closure? adder)                    ;-> false\n";
Self NLisp::cfun_isClosure(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg = "`closure?`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    if(self->is_closure()){
        return share("true", true);
    }
    return share("false", true);
}

static Str isFunctionDoc = "(function? arg)\nCheck whether arg is a user-defined function\n\n"
    "Examples:\n"
    "---------\n"
    "   (function? -)                       ;-> false\n"
    "   (function? +)                       ;-> false\n"
    "   (function? nil)                     ;-> false\n"
    "   (function? 1)                       ;-> false\n"
    "   (fun axpy(a x y) (+ (* a x) y))     ;-> axpy\n"
    "   (function? axpy)                    ;-> true\n"
    "   (macro adder(x y)\n"
    "       (cond\n"
    "           ((and (number? x) (number? y)) (+ x y))\n"
    "           ((and (string? x) (string? y)) (concat x y))\n"
    "           ((and (list? x) (list? y) (concat x y)))\n"
    "           (true (panic \"incompatible arguments types\")))    ;-> adder\n"
    "   (function? adder)                   ;-> false\n";
Self NLisp::cfun_isFunction(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg{};
    msg = "`function?`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    if(self->is_closure()){
        return share("true", true);
    }
    return share("false", true);
}

static Str isMacroDoc = "(macro? arg)\nCheck whether arg is a macro\n\n"
    "Examples:\n"
    "---------\n"
    "   (macro? -)                       ;-> false\n"
    "   (macro? +)                       ;-> false\n"
    "   (macro? nil)                     ;-> false\n"
    "   (macro? 1)                       ;-> false\n"
    "   (fun axpy(a x y) (+ (* a x) y))  ;-> axpy\n"
    "   (macro? axpy)                    ;-> false\n"
    "   (macro adder(x y)\n"
    "       (cond\n"
    "           ((and (number? x) (number? y)) (+ x y))\n"
    "           ((and (string? x) (string? y)) (concat x y))\n"
    "           ((and (list? x) (list? y) (concat x y)))\n"
    "           (true (panic \"incompatible arguments types\")))    ;-> adder\n"
    "   (macro? adder)                   ;-> true\n";
Self NLisp::cfun_isMacro(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg{};
    msg = "`macro?`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    if(self->is_macro()){
        return share("true", true);
    }
    return share("false", true);
}

static Str typeofDoc = "(typeof arg)\nReturn the type of arg\n\n"
    "Examples:\n"
    "---------\n"
    "   (typeof name)                    ;-> symbol\n"
    "   (typeof var)                     ;-> keyword\n"
    "   (typeof +)                       ;-> builtin\n"
    "   (typeof nil)                     ;-> nil\n"
    "   (typeof \"1\")                   ;-> string\n"
    "   (fun axpy(a x y) (+ (* a x) y))  ;-> axpy\n"
    "   (typeof axpy)                    ;-> function\n";
Self NLisp::cfun_typeof(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg{};
    msg = "`typeof`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    auto sym = self->type();
    return share(sym);
}

static Str addDoc = "(+ x0 x1 ...)\nSum 2 or more numbers\n\n"
    "Examples:\n"
    "---------\n"
    "   (+ 1 2)         ;-> 3\n"
    "   (+ 1 2.3)       ;-> 3.3\n"
    "   (+ 1 2 3 4 5)   ;-> 15\n"
    "   (+ 1 \"x\" 3)   ;-> error...\n";
Self NLisp::cfun_add(const Vec<Self>& argv){
    auto pred = (argv.size()>=2);
    Str msg{};
    msg = "`+`: expect at least 2 arguments but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    Number acc{};
    for(auto self: argv){
        pred = (self->is_number());
        msg = "`+`: expect numbers but got ";
        msg += self->type().str();
        NLisp::check_type(pred, msg);
        auto num = *dynamic_cast<Number*>(self.get());
        acc = acc + num;
    }
    return share(acc);
}

static Str subDoc = "(- x0 x1 ...)\nSubtract 2 or more numbers\n\n"
    "Examples:\n"
    "---------\n"
    "   (- 1 2)         ;-> -1\n"
    "   (- 1 2.3)       ;-> -1.3\n"
    "   (- 1 2 3 4 5)   ;-> -13\n"
    "   (- 4 2)         ;-> 2\n"
    "   (- 1 \"x\" 3)   ;-> error...\n";
Self NLisp::cfun_sub(const Vec<Self>& argv){
    auto pred = (argv.size()>=2);
    Str msg{};
    msg = "`-`: expect at least 2 arguments but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    Number acc{};
    for(auto i=0; i < argv.size(); i++){
        auto self = argv[i];
        pred = (self->is_number());
        msg  = "`-`: expect numbers but got ";
        msg += self->type().str();
        NLisp::check_type(pred, msg);
        auto num = *dynamic_cast<Number*>(self.get());
        if(i==0){
            acc = num;
            continue;
        }
        acc = acc - num;
    }
    return share(acc);
}

static Str mulDoc = "(* x0 x1 ...)\nReturn the product of 2 or more numbers\n\n"
    "Examples:\n"
    "---------\n"
    "   (* 1 2)         ;-> 2\n"
    "   (* 1 2.3)       ;-> 2.3\n"
    "   (* 1 2 3 4 5)   ;-> 120\n"
    "   (* 1 \"x\" 3)   ;-> error...\n";
Self NLisp::cfun_mul(const Vec<Self>& argv){
    auto pred = (argv.size()>=2);
    Str msg = "`*`: expect at least 2 arguments but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    Number acc{};
    for(auto i=0; i < argv.size(); i++){
        auto self = argv[i];
        pred = (self->is_number());
        msg = "`*`: expect numbers but got ";
        msg += self->type().str();
        NLisp::check_type(pred, msg);
        auto num = *dynamic_cast<Number*>(self.get());
        acc = acc * num;
    }
    return share(acc);
}

static Str divDoc = "(/ x0 x1 ...)\nReturn the product of 2 or more numbers\n\n"
    "Examples:\n"
    "---------\n"
    "   (/ 1 2)         ;-> 0\n"
    "   (/ 1 2.0)       ;-> 0.5\n"
    "   (/ 1 2. 2)      ;-> 0.25\n"
    "   (/ 1 \"x\" 3)   ;-> error...\n";
Self NLisp::cfun_div(const Vec<Self>& argv){
    auto pred = (argv.size()>=2);
    Str msg{};
    msg = "`/`: expect at least 2 arguments but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    Number acc{};
    for(auto i=0; i < argv.size(); i++){
        auto self = argv[i];
        pred = (self->is_number());
        msg = "`/`: expect numbers but got ";
        msg += self->type().str();
        NLisp::check_type(pred, msg);
        auto num = *dynamic_cast<Number*>(self.get());
        if(i==0){
            acc = num;
            continue;
        }
        pred = (num==Number(i64(0)));
        msg = "`/`: division by zero";
        NLisp::check_value(pred, msg);
        acc = acc / num;
    }
    return share(acc);
}

static Str modDoc = "(% x y)\nReturn the remainder of `x' divided by `y'.\n\n"
    "Examples:\n"
    "---------\n"
    "   (% 1 2)         ;-> 0\n"
    "   (% 3 2.0)       ;-> 1.0\n"
    "   (% 5 2)         ;-> 2\n"
    "   (% 7 \"x\")     ;-> error...\n";
Self NLisp::cfun_mod(const Vec<Self>& argv){
    auto pred = (argv.size()==2);
    Str msg{};
    msg = "`%`: expect 2 arguments but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto x = argv[0];
    auto y = argv[1];
    pred = (x->is_number() && y->is_number());
    msg = "`%`: argument must be numbers, but got ";
    NLisp::check_value(pred, msg);
    msg += x->type().str() + " and " + y->type().str();
    auto xnum = *dynamic_cast<Number*>(x.get());
    auto ynum = *dynamic_cast<Number*>(y.get());
    Number acc = xnum % ynum;
    return share(acc);
}

static Str ltDoc = "(< x y)\nCheck wheter `x' is less than `y'\n\n"
    "Examples:\n"
    "---------\n"
    "   (< 1 2)         ;-> true\n"
    "   (< -1 3)        ;-> true\n"
    "   (< 5 2)         ;-> false\n"
    "   (< 7 \"x\")     ;-> error...\n";
Self NLisp::cfun_lt(const Vec<Self>& argv){
    auto pred = (argv.size()==2);
    Str msg{};
    msg = "`<`: expect 2 arguments but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto x = argv[0];
    auto y = argv[1];
    pred = (x->is_number() && y->is_number());
    msg = "`<`: arguments must be numbers but got ";
    msg += x->type().str() + " and " + y->type().str();
    NLisp::check_value(pred, msg);
    auto xnum = *dynamic_cast<Number*>(x.get());
    auto ynum = *dynamic_cast<Number*>(y.get());
    return (xnum < ynum) ? share("true", true) : share("false", true);
}

static Str leDoc = "(<= x y)\nCheck wheter `x' is less than or equal to `y'\n\n"
    "Examples:\n"
    "---------\n"
    "   (<= 1 2)        ;-> true\n"
    "   (<= 2 2.0)      ;-> true\n"
    "   (<= 5 2)        ;-> false\n"
    "   (<= 7 \"x\")    ;-> error...\n";
Self NLisp::cfun_le(const Vec<Self>& argv){
    auto pred = (argv.size()==2);
    Str msg{};
    msg = "`<=`: expect 2 arguments but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto x = argv[0];
    auto y = argv[1];
    pred = (x->is_number() && y->is_number());
    msg = "`<=`: arguments must be numbers but got ";
    msg += x->type().str() + " and " + y->type().str();
    NLisp::check_value(pred, msg);
    auto xnum = *dynamic_cast<Number*>(x.get());
    auto ynum = *dynamic_cast<Number*>(y.get());
    return (xnum <= ynum) ? share("true", true) : share("false", true);
}

static Str gtDoc = "(> x y)\nCheck wheter `x' is greater than `y'\n\n"
    "Examples:\n"
    "---------\n"
    "   (> 1 2)         ;-> false\n"
    "   (> -1 3)        ;-> false\n"
    "   (> 5 2)         ;-> true\n"
    "   (> 7 \"x\")     ;-> error...\n";
Self NLisp::cfun_gt(const Vec<Self>& argv){
    auto pred = (argv.size()==2);
    Str msg{};
    msg = "`<=`: expect 2 arguments but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto x = argv[0];
    auto y = argv[1];
    pred = (x->is_number() && y->is_number());
    msg = "`<=`: arguments must be numbers but got ";
    msg += x->type().str() + " and " + y->type().str();
    NLisp::check_value(pred, msg);
    auto xnum = *dynamic_cast<Number*>(x.get());
    auto ynum = *dynamic_cast<Number*>(y.get());
    return (xnum > ynum) ? share("true", true) : share("false", true);
}

static Str geDoc = "(>= x y)\nCheck wheter `x' is greater than or equal to `y'.\n\n"
    "Examples:\n"
    "---------\n"
    "   (>= 1 2)        ;-> false\n"
    "   (>= -1 3)       ;-> false\n"
    "   (>= 5 2)        ;-> true\n"
    "   (>= 7 \"x\")    ;-> error...\n";
Self NLisp::cfun_ge(const Vec<Self>& argv){
    auto pred = (argv.size()==2);
    Str msg{};
    msg = "`>=`: expect 2 arguments but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto x = argv[0];
    auto y = argv[1];
    pred = (x->is_number() && y->is_number());
    msg = "`>=`: arguments must be numbers but got ";
    msg += x->type().str() + " and " + y->type().str();
    NLisp::check_value(pred, msg);
    auto xnum = *dynamic_cast<Number*>(x.get());
    auto ynum = *dynamic_cast<Number*>(y.get());
    return (xnum >= ynum) ? share("true", true) : share("false", true);
}

static Str eqDoc = "(== x y)\nCheck wheter `x' is equal to `y'.\n\n"
    "Examples:\n"
    "---------\n"
    "   (== 1 2)        ;-> false\n"
    "   (== -1 1.0)     ;-> true\n"
    "   (== 5 5)        ;-> true\n"
    "   (== 7 \"x\")    ;-> error...\n";
Self NLisp::cfun_eq(const Vec<Self>& argv){
    auto pred = (argv.size()==2);
    Str msg{};
    msg = "`==`: expect 2 arguments but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto x = argv[0];
    auto y = argv[1];
    pred = (x->is_number() && y->is_number());
    msg = "`==`: arguments must be numbers but got ";
    msg += x->type().str() + " and " + y->type().str();
    NLisp::check_value(pred, msg);
    auto xnum = *dynamic_cast<Number*>(x.get());
    auto ynum = *dynamic_cast<Number*>(y.get());
    return (xnum == ynum) ? share("true", true) : share("false", true);
}

static Str neDoc = "(!= x y)\nCheck wheter `x' is not equal to `y'.\n\n"
    "Examples:\n"
    "---------\n"
    "   (!= 1 2)        ;-> true\n"
    "   (!= -1 1.0)     ;-> false\n"
    "   (!= 5 5)        ;-> false\n"
    "   (!= 7 \"x\")    ;-> error...\n";
Self NLisp::cfun_ne(const Vec<Self>& argv){
    auto pred = (argv.size()==2);
    Str msg{};
    msg = "`!=`: expect 2 arguments but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto x = argv[0];
    auto y = argv[1];
    pred = (x->is_number() && y->is_number());
    msg = "`!=`: arguments must be numbers but got ";
    msg += x->type().str() + " and " + y->type().str();
    NLisp::check_value(pred, msg);
    auto xnum = *dynamic_cast<Number*>(x.get());
    auto ynum = *dynamic_cast<Number*>(y.get());
    return (xnum != ynum) ? share("true", true) : share("false", true);
}

static Str popDoc = "(pop xs)\nRemove the last element in the list `xs'.\n\n"
    "Examples:\n"
    "---------\n"
    "   (var xs (list 1 2 3))\n"
    "   (pop xs)        ;-> (1 2)\n"
    "   (pop xs)        ;-> (1)\n"
    "   (pop xs)        ;-> ()\n"
    "   (pop xs)        ;-> error...empty list\n";
Self NLisp::cfun_pop(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg = "`pop`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    pred = self->is_list();
    msg = "`pop`: argument must be a list but got a " + self->type().str();
    NLisp::check_type(pred, msg);
    auto xs = *dynamic_cast<List*>(self.get());
    pred = (xs.len() != 0);
    msg = "`pop`: cannot pop an empty list.";
    NLisp::check_value(pred, msg);
    auto vec = xs.as_vec();
    int n = xs.len()-1;
    auto ans = Vec<Self>(vec.begin(), vec.begin()+n);
    return share(ans);
}

static Str pushDoc = "(push xs val)\nAdd an element to the end of the list `xs'.\n\n"
    "Examples:\n"
    "---------\n"
    "   (var xs (list 1 2))\n"
    "   (push xs 3)     ;-> (1 2 3)\n"
    "   (push xs 4)     ;-> (1 2 3 4)\n"
    "   (push xs 5)     ;-> (1 2 3 4 5)\n";
Self NLisp::cfun_push(const Vec<Self>& argv){
    auto pred = (argv.size()==2);
    Str msg = "`push`: expect 2 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    pred = self->is_list();
    msg = "`push`: first argument must be a list but got a " + self->type().str();
    NLisp::check_type(pred, msg);
    auto xs = *dynamic_cast<List*>(self.get());
    auto vec = xs.as_vec();
    vec.push_back(argv[1]);
    return share(vec);
}

static Str appendDoc = "(append xs val)\nAdd an element to the end of the list `xs'.\n\n"
    "Examples:\n"
    "---------\n"
    "   (var xs (list 1 2))\n"
    "   (append xs 3)     ;-> (3 1 2)\n"
    "   (append xs 4)     ;-> (4 1 2 3)\n"
    "   (append xs 5)     ;-> (5 4 1 2 3)\n";
Self NLisp::cfun_append(const Vec<Self>& argv){
    auto pred = (argv.size()==2);
    Str msg = "`append`: expect 2 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    pred = self->is_list();
    msg = "`append`: first argument must be a list but got a " + self->type().str();
    NLisp::check_type(pred, msg);
    auto xs = *dynamic_cast<List*>(self.get());
    auto vec = xs.as_vec();
    [[maybe_unused]] auto start = vec.begin();
    start = vec.insert(start, argv[1]);
    return share(vec);
}

static Str removeDoc = "(remove xs idx)\nRemove an element at index `idx' in the list `xs'.\n\n"
    "Examples:\n"
    "---------\n"
    "   (var xs (list 1 2 3 4))\n"
    "   (remove xs 3)     ;-> (1 2 3)\n"
    "   (remove xs 1)     ;-> (1 3)\n"
    "   (remove xs 3)     ;-> error...index-out-of-range\n";
Self NLisp::cfun_remove(const Vec<Self>& argv){
    auto pred = (argv.size()==2);
    Str msg = "`remove`: expect 2 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    pred = self->is_list();
    msg = "`remove`: first argument must be a list but got a " + self->type().str();
    NLisp::check_type(pred, msg);
    auto xs = *dynamic_cast<List*>(self.get());
    auto vec = xs.as_vec();
    auto pos = argv[1];
    pred = (pos->is_integer());
    msg = "`remove`: expect the second argument to be an integer, but got ";
    msg += pos->type().str();
    NLisp::check_type(pred, msg);
    auto idx_ = *dynamic_cast<Number*>(pos.get());
    auto idx = static_cast<int>(static_cast<i64>(idx_));
    pred = (idx < 0 && idx >= xs.len());
    msg = "`remove`: index out of range.";
    NLisp::check_value(pred, msg);
    auto ptr = vec.begin() + idx;
    vec.erase(ptr);
    return share(vec);
}

static Str headDoc = "(head xs)\nReturn the first element of the list `xs'.\n\n"
    "Examples:\n"
    "---------\n"
    "   (symbol Rust)\n"
    "   (symbol Python)\n"
    "   (symbol C++)\n"
    "   (var xs (list 1 2 3 4))\n"
    "   (var langs (list Rust Python C++))\n"
    "   (head xs)       ;-> 1\n"
    "   (head langs)    ;-> Rust\n";
Self NLisp::cfun_head(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg = "`head`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    pred = self->is_list();
    msg = "`head`: argument must be a list but got a " + self->type().str();
    NLisp::check_type(pred, msg);
    auto xs = *dynamic_cast<List*>(self.get());
    pred = (xs.len()!=0);
    msg = "`head`: empty list.";
    NLisp::check_value(pred, msg);
    auto vec = xs.as_vec();
    auto ans = vec[0];
    return share(ans.get());
}

static Str tailDoc = "(tail xs)\nReturn a list of element of the list `xs' except the first.\n\n"
    "Examples:\n"
    "---------\n"
    "   (symbol Rust)\n"
    "   (symbol Python)\n"
    "   (symbol C++)\n"
    "   (var xs (list 1 2 3 4))\n"
    "   (var langs (list Rust Python C++))\n"
    "   (tail xs)       ;-> (2 3 4)\n"
    "   (tail langs)    ;-> (Python C++)\n";
Self NLisp::cfun_tail(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg = "`tail`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    pred = self->is_list();
    msg = "`tail`: argument must be a list but got a " + self->type().str();
    NLisp::check_type(pred, msg);
    auto xs = *dynamic_cast<List*>(self.get());
    if(xs.len()){
        return share(Vec<Self>{});
    }
    auto vec = xs.as_vec();
    auto ans = Vec<Self>(vec.begin()+1, vec.end());
    return share(ans);
}

static Str concatDoc = "(concat xs)\nConcatenates two or more lists or two or more strings.\n\n"
    "Examples:\n"
    "---------\n"
    "   (var xs (list 1 2 3))       ;-> (1 2 3)\n"
    "   (var ys (list 4 5 6))       ;-> (4 5 6)\n"
    "   (concat xs ys)              ;-> (1 2 3 4 5 6)\n"
    "   (var xs \"Rust\")           ;-> Rust\n"
    "   (var ys \"C++\")            ;-> C++\n"
    "   (concat xs \" and \" ys)    ;-> Rust and C++\n";
Self NLisp::cfun_concat(const Vec<Self>& argv){
    auto pred = (argv.size()>=2);
    Str msg = "`concat`: expect 2 or more arguments but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    pred = (self->is_list() || self->is_string());
    msg = "`concat`: arguments must be lists or strings but got a " + self->type().str();
    NLisp::check_type(pred, msg);
    if(self->is_list()){
        auto xs = *dynamic_cast<List*>(self.get());
        auto vec = xs.as_vec();
        for(auto i=1; i < argv.size(); i++){
            self = argv[i];
            msg = "`concat`: expect argument to be a list.";
            NLisp::check_type(self->is_list(), msg);
            xs = *dynamic_cast<List*>(self.get());
            auto xvec = xs.as_vec();
            for(const auto x: xvec){
                vec.push_back(x);
            }
        }
        return share(vec);
    }else{
        auto xstr = *dynamic_cast<String*>(self.get());
        auto str = xstr.str();
        for(auto i=1; i < argv.size(); i++){
            self = argv[i];
            msg = "`concat`: expect argument to be a string.";
            NLisp::check_type(self->is_string(), msg);
            xstr = *dynamic_cast<String*>(self.get());
            str += xstr.str();
        }
        return share(str);
    }
}

static Str lenDoc = "(len xs)\nReturn the length of a list or a string.\n\n"
    "Examples:\n"
    "---------\n"
    "   (var xs (list 1 2 3))       ;-> (1 2 3)\n"
    "   (len xs)                    ;-> 3\n"
    "   (var xs \"Rust\")           ;-> Rust\n"
    "   (len xs)                    ;-> 4\n";
Self NLisp::cfun_len(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg = "`len`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    pred = (self->is_list() || self->is_string());
    msg = "`len`: argument must be a list or a string but got a " + self->type().str();
    NLisp::check_type(pred, msg);
    if(self->is_list()){
        auto xs = *dynamic_cast<List*>(self.get());
        return share(static_cast<i64>(xs.len()));
    }else{
        auto xstr = *dynamic_cast<String*>(self.get());
        return share(static_cast<i64>(xstr.str().length()));
    }
}

static Str getDoc = "(get xs idx)\nGet an item at index `idx` from `xs`\nwhere `xs` is either a list or a string.\n\n"
    "Examples:\n"
    "---------\n"
    "   (var xs (list 1 2 3))           ;-> (1 2 3)\n"
    "   (var text \"Hello World!\")\n   ;-> Hello World!\n"
    "   (get xs 0)                      ;-> 1\n"
    "   (get text 4)                    ;-> o\n";
Self NLisp::cfun_get(const Vec<Self>& argv){
    auto pred = (argv.size()==2);
    Str msg = "`get`: expect 2 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    pred = (self->is_list() || self->is_string());
    msg = "`get`: the first argument must be a list or a string but got a " + self->type().str();
    NLisp::check_type(pred, msg);
    pred = (argv[1]->is_integer());
    msg = "`get`: the second argument must be an integer, but got " + argv[1]->type().str();
    NLisp::check_type(pred, msg);
    auto ival = *dynamic_cast<Number*>(argv[1].get());
    auto idx = static_cast<i32>(static_cast<i64>(ival));
    if(self->is_list()){
        auto xs = *dynamic_cast<List*>(self.get());
        pred = (idx >= 0 && idx < xs.len());
        msg = "`get`: index out of range.";
        NLisp::check_value(pred, msg);
        auto vec = xs.as_vec();
        auto ans = vec[idx];
        return std::move(ans);
    }else{
        auto xstr = *dynamic_cast<String*>(self.get());
        auto text = xstr.str();
        pred = (idx >= 0 && idx < text.length());
        msg = "`get`: index out of range.";
        NLisp::check_value(pred, msg);
        auto ans = Str(1, text[idx]);
        return share(ans);
    }
}

static Str setDoc = "(set xs idx val)\nUpdate an item at index `idx` from `xs`\nwith value `val` where `xs` is either a list or a string.\n\n"
    "Examples:\n"
    "---------\n"
    "   (var xs (list 1 2 3))           ;-> (1 2 3)\n"
    "   (var text \"Hallo World!\")\n   ;-> Hallo World!\n"
    "   (set xs 0 4)                    ;-> (4 2 3)\n"
    "   (set text 2 \"e\")              ;-> Hello World!\n";
Self NLisp::cfun_set(const Vec<Self>& argv){
    auto pred = (argv.size()==3);
    Str msg = "`set`: expect 3 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    pred = (self->is_list() || self->is_string());
    msg = "`set`: the first argument must be a list or a string but got a " + self->type().str();
    NLisp::check_type(pred, msg);
    pred = (argv[1]->is_integer());
    msg = "`set`: the second argument must be an integer, but got " + argv[1]->type().str();
    NLisp::check_type(pred, msg);
    auto ival = *dynamic_cast<Number*>(argv[1].get());
    auto idx = static_cast<i32>(static_cast<i64>(ival));
    auto val = argv[2];
    if(self->is_list()){
        auto xs = *dynamic_cast<List*>(self.get());
        pred = (idx >= 0 && idx < xs.len());
        msg = "`set`: index out of range.";
        NLisp::check_value(pred, msg);
        auto vec = xs.as_vec();
        auto ans = vec[idx];
        vec[idx] = std::move(val);
        return share(vec);
    }else{
        auto xstr = *dynamic_cast<String*>(self.get());
        auto text = xstr.str();
        pred = (idx >= 0 && idx < text.length());
        msg = "`set`: index out of range.";
        NLisp::check_value(pred, msg);
        pred = val->is_string();
        msg = "`set`: expect the last argument to be a string.";
        NLisp::check_type(pred, msg);
        auto vtxt = *dynamic_cast<String*>(val.get());
        auto txt = vtxt.str();
        text.insert(text.begin()+idx, std::begin(txt), std::end(txt));
        auto pos = text.begin() + idx + txt.length();
        text.erase(pos);
        return share(text);
    }
}

/*
static Str formatDoc = "(format fmtstr)\nReturn a formatted string where `fmtstr` is an interpolable string.\n\n"
    "Examples:\n"
    "---------\n"
    "   (var xs (list 1 2 3))           ;-> (1 2 3)\n"
    "   (var name \"John Doe\")\n       ;-> John Doe\n"
    "   (format \"Hello {name}\")       ;-> Hello John Doe.\n"
    "   (format \"The list is: {xs}\")  ;-> The list is: (1 2 3)\n"
    "   (format \"2 + 2 = {2 + 2}\")    ;-> 2 + 2 = 4\n";
*/
Self NLisp::cfun_format(const Vec<Self>& argv){
    auto pred = (argv.size()==1);
    Str msg = "`format`: expect 1 argument but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    auto self = argv[0];
    pred = (self->is_string());
    msg = "`format`: argument must be a string but got a " + self->type().str();
    NLisp::check_type(pred, msg);
    auto xstr = *dynamic_cast<String*>(self.get());
    auto fmtstr = xstr.str();
    std::stringstream stream;
    std::stack<char> braces{};
    auto ptr = std::begin(fmtstr);
    while(ptr != std::end(fmtstr)){
        auto c = *ptr;
        if(c=='{'){
            braces.push(c);
            ptr++;
            
            Str body{};
            for(; ptr != std::end(fmtstr); ptr++){
                c = *ptr;
                if(c=='}'){
                    
                }
            }
            continue;
        }
        
    }

    return share(stream.str());
}

Self NLisp::cfun_print(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_eprint(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_println(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_eprintln(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_panic(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_repr(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_input(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_min(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}

/*
auto pred = (argv.size()>=2);
    Str msg{};
    msg = "`>`: expect at least 2 arguments but got ";
    msg += std::to_string(argv.size());
    NLisp::check_value(pred, msg);
    Number acc{};
    for(auto i=0; i < argv.size(); i++){
        auto self = argv[i];
        pred = (self->is_number());
        msg = "`>`: expect numbers but got ";
        msg += self->type().str();
        NLisp::check_type(pred, msg);
        auto num = *dynamic_cast<Number*>(self.get());
        if(i==0){
            acc = num;
            continue;
        }
        acc = (acc > num) ? acc : num;
    }
    return share(acc);
*/
Self NLisp::cfun_max(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_map(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_filter(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_reduce(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_apply(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_zip(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_random(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_linspace(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_range(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_eval(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_help(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::cfun_macroexpand(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
    // static Self cfun_(const Vec<Self>& argv);

// -*-
Self NLisp::kfun_import(NLisp& nlisp, const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::kfun_var(NLisp& nlisp, const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::kfun_let(NLisp& nlisp, const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::kfun_define(NLisp& nlisp, const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::kfun_lambda(NLisp& nlisp, const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::kfun_fun(NLisp& nlisp, const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::kfun_macro(NLisp& nlisp, const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::kfun_while(NLisp& nlisp, const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::kfun_if(NLisp& nlisp, const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::kfun_cond(NLisp& nlisp, const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::kfun_progn(NLisp& nlisp, const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::kfun_quasiquote(NLisp& nlisp, const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::kfun_quote(NLisp& nlisp, const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::kfun_unquote(NLisp& nlisp, const Vec<Self>& argv){
    //! @todo
    return nullptr;
}
Self NLisp::kfun_unquote_splicing(NLisp& nlisp, const Vec<Self>& argv){
    //! @todo
    return nullptr;
}

/*
class NLisp final{
public:

private:
    Env m_runtime;

public:

};

*/

// -*-
Self Lambda::call(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}

// -*-
Self Function::call(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}

// -*-
Vec<Self> Macro::expand(const Vec<Self>& argv){
    //! @todo
    return (Vec<Self>){};
}

// -*-
Self Macro::call(const Vec<Self>& argv){
    //! @todo
    return nullptr;
}

// -*----------------------------------------------------------------*-
}//-*- end::namespace::eka                                          -*-
// -*----------------------------------------------------------------*-