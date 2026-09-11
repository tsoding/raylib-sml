// Generator of SML bindings for Raylib, built on C++26 static reflection (P2996).
//
// Instead of parsing raylib.h as text, we include it into a namespace of its own
// and ask the compiler for the list of declarations. Type matching is therefore
// reflection identity (type_of(p) == ^^int) rather than string comparison, and
// struct marshalling is derived from nonstatic_data_members_of, so the field
// order can never drift from the C header.
//
// Requires GCC >= 16: g++ -std=c++26 -freflection

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <format>
#include <meta>
#include <string>
#include <string_view>
#include <vector>

// raylib.h includes <stdarg.h>, and a system header pulled into a namespace would
// break. Including it here first makes the one inside the namespace a no-op.
#include <stdarg.h>

namespace raylib {
#include <raylib.h>
}

namespace m = std ::meta;
namespace r = std ::ranges;

using std ::string;
using std ::string_view;

// ---------------------------------------------------------------- utilities

consteval void replace_all(string& s, string_view from, string_view to) {
    for(string::size_type i = 0; (i = s.find(from, i)) != string::npos; i += to.size())
        s.replace(i, from.size(), to);
}

consteval const char* intern(string_view s) {
    return std::define_static_string(string(s));
}

consteval const char* cat(string_view a, string_view b) {
    string s(a);
    s += b;
    return std::define_static_string(s);
}

// Spelling of a type, promoted to static storage so it survives into run time.
consteval const char* display_of(m::info t) {
    string name(display_string_of(t));
    // `raylib::` is an artifact of including raylib.h into a namespace of its own.
    replace_all(name, "raylib::", "");
    // Function pointers render as `void (*)(int)`, and SML comments nest, so a
    // stray `(*` inside `(* ... *)` would swallow the rest of the file.
    replace_all(name, "(*", "( *");
    replace_all(name, "*)", "* )");
    return std::define_static_string(name);
}

// ------------------------------------------------------------ type classifier

enum Repr {
    R_Unsupported,
    R_Void,
    R_Scalar,    // passes through a single mosml immediate or boxed double
    R_Color,     // Color packed into an int, kept for source compatibility
    R_Tuple,     // all-scalar struct <-> SML tuple
    R_Box,       // struct holding pointers <-> opaque Abstract_tag block
    R_PtrInOut,  // non-const T* -> T goes in, updated T comes back out
    R_PtrArray,  // const T* -> SML vector, copied to a temporary C array
    R_PtrHandle, // raw address kept opaque, for buffers raylib owns
};

struct TypeInfo {
    Repr repr          = R_Unsupported;
    const char* c_type = nullptr; // spelling to use in generated C
    const char* sml    = nullptr; // SML type expression
    const char* to_c   = nullptr; // value -> C
    const char* to_val = nullptr; // C -> value
    // Pointers additionally carry their pointee, used by R_PtrInOut/R_PtrArray.
    const char* elem_c      = nullptr;
    const char* elem_sml    = nullptr;
    const char* elem_to_c   = nullptr;
    const char* elem_to_val = nullptr;
};

// Everything that crosses the boundary as a single mosml immediate or boxed
// double. value_info, plain_field and the pointer types all read this one table,
// so a type can never be known to one of them and unknown to another.
struct ScalarMap {
    m::info type;
    Repr repr;
    const char* c_type;
    const char* sml;
    const char* to_c;
    const char* to_val;
};

constexpr ScalarMap SCALARS[]{
    {^^void,           R_Void,   "void",           "unit",   "NA",         "NA"         },
    {^^int,            R_Scalar, "int",            "int",    "Int_val",    "Val_int"    },
    {^^unsigned int,   R_Scalar, "unsigned int",   "int",    "Int_val",    "Val_int"    },
    {^^char,           R_Scalar, "char",           "int",    "Int_val",    "Val_int"    },
    {^^unsigned char,  R_Scalar, "unsigned char",  "int",    "Int_val",    "Val_int"    },
    {^^short,          R_Scalar, "short",          "int",    "Int_val",    "Val_int"    },
    {^^unsigned short, R_Scalar, "unsigned short", "int",    "Int_val",    "Val_int"    },
    {^^long,           R_Scalar, "long",           "int",    "Int_val",    "Val_int"    },
    {^^unsigned long,  R_Scalar, "unsigned long",  "int",    "Int_val",    "Val_int"    },
    {^^float,          R_Scalar, "float",          "real",   "Double_val", "copy_double"},
    {^^double,         R_Scalar, "double",         "real",   "Double_val", "copy_double"},
    {^^bool,           R_Scalar, "bool",           "bool",   "Bool_val",   "Val_bool"   },
    {^^const char*,    R_Scalar, "const char *",   "string", "String_val", "Val_string" },
};

consteval bool plain_struct(m::info t, int depth);

// A field keeps a struct transparent only if it is itself a scalar or another
// transparent struct. Arrays and pointers force the whole struct to be opaque:
// a char[32] would otherwise turn into a 32-tuple, which helps nobody.
consteval bool plain_field(m::info t, int depth) {
    t = dealias(t);
    if(is_enum_type(t)) return true;
    // is_arithmetic_type rules out void, pointers and arrays in one go; the table
    // lookup then insists we actually know how to convert this particular number.
    if(is_arithmetic_type(t)) return r::contains(SCALARS, t, &ScalarMap::type);
    if(is_class_type(t)) return plain_struct(t, depth + 1);
    return false;
}

consteval bool plain_struct(m::info t, int depth) {
    if(depth > 6 || !is_complete_type(t)) return false;
    for(auto f: nonstatic_data_members_of(t, m::access_context::unchecked()))
        if(!plain_field(type_of(f), depth)) return false;
    return true;
}

consteval TypeInfo value_info(m::info t) {
    // dealias both sides: ^^raylib::Color is the typedef, type_of(param) is the class
    t = dealias(t);

    if(auto e = r::find(SCALARS, t, &ScalarMap::type); e != r::end(SCALARS))
        return {e->repr, e->c_type, e->sml, e->to_c, e->to_val};
    if(is_enum_type(t)) return {R_Scalar, display_of(t), "int", "Int_val", "Val_int"};

    if(t == dealias(^^raylib::Color))
        return {R_Color, "Color", "int", "Color_of_value", "Val_color"};

    if(is_class_type(t) && is_complete_type(t)) {
        const char* name = intern(identifier_of(t));
        return {plain_struct(t, 0) ? R_Tuple : R_Box, name, name,
            cat(name, "_val"), cat("Val_", name)};
    }

    return {};
}

// One opaque SML type per pointee, so an Image* cannot be handed to a function
// expecting an int*. Anything exotic (pointer to pointer, function pointer)
// degrades to a bare address.
struct PtrMap {
    m::info pointee;
    const char* name;
};

// The pointer types that are not raylib structs. emit_scalar_ptr_types walks this
// same array, so a name used here always has a definition emitted for it.
constexpr PtrMap PTR_NAMES[]{
    {^^void,           "PtrVoid"  },
    {^^char,           "PtrChar"  },
    {^^unsigned char,  "PtrUChar" },
    {^^int,            "PtrInt"   },
    {^^unsigned int,   "PtrUInt"  },
    {^^short,          "PtrShort" },
    {^^unsigned short, "PtrUShort"},
    {^^float,          "PtrFloat" },
    {^^double,         "PtrDouble"},
    {^^const char*,    "PtrStr"   },
};

consteval const char* ptr_type_name(m::info pointee) {
    pointee = dealias(remove_const(dealias(pointee)));
    if(auto e = r::find(PTR_NAMES, pointee, &PtrMap::pointee); e != r::end(PTR_NAMES))
        return e->name;
    if(is_class_type(pointee) && is_complete_type(pointee))
        return cat("Ptr", identifier_of(pointee));
    return "PtrVoid";
}

consteval TypeInfo type_info(m::info t) {
    t = dealias(t);

    // value_info goes first: `const char *` is a pointer too, but it is a string,
    // not an array of chars. Only what it cannot place falls through to pointers.
    TypeInfo v = value_info(t);
    if(v.repr != R_Unsupported) return v;
    if(!is_pointer_type(t)) return {};

    m::info pointee = dealias(remove_pointer(t));

    // Callbacks need a trampoline and GC roots, which is a separate job. Calling
    // them an opaque address would claim support that SML cannot actually use.
    if(is_function_type(remove_const(pointee))) return {};
    const bool pointee_is_const = is_const(pointee);
    TypeInfo elem               = value_info(remove_const(pointee));
    const char* pname           = ptr_type_name(pointee);

    TypeInfo r{};
    r.c_type = display_of(t);
    r.sml    = pname;
    r.to_c   = cat(pname, "_val");
    r.to_val = cat("Val_", pname);

    // A pointee we cannot marshal by value is only ever an address.
    if(elem.repr == R_Unsupported || elem.repr == R_Void) {
        r.repr = R_PtrHandle;
        return r;
    }

    r.elem_c      = elem.c_type;
    r.elem_sml    = elem.sml;
    r.elem_to_c   = elem.to_c;
    r.elem_to_val = elem.to_val;
    r.repr        = pointee_is_const ? R_PtrArray : R_PtrInOut;
    return r;
}

// Where the const rule guesses wrong. These are non-const T* parameters that
// are really arrays, buffers owned by raylib, or pointers raylib stores away --
// treating any of them as in-out would corrupt memory or leak.
struct Override {
    const char* fn;
    int param;
};
constexpr Override OVERRIDES[]{
    {"SetWindowIcons",         0}, // array of icons, not one image
    {"UnloadRandomSequence",   0}, // frees a raylib-owned buffer
    {"UnloadFileData",         0},
    {"UnloadFileText",         0},
    {"SaveFileText",           1}, // NUL-terminated input buffer
    {"ComputeCRC32",           0}, // input byte buffer
    {"ComputeMD5",             0},
    {"ComputeSHA1",            0},
    {"SetAutomationEventList", 0}, // raylib keeps the pointer after the call
    {"UnloadImageColors",      0},
    {"UnloadImagePalette",     0},
    {"ImageDrawTriangleFan",   1}, // vertex array
    {"ImageDrawTriangleStrip", 1},
    {"LoadFontEx",             2}, // codepoint array
    {"LoadFontFromMemory",     4},
    {"LoadFontData",           3},
    {"UnloadFontData",         0},
    {"UnloadUTF8",             0},
    {"UnloadCodepoints",       0},
    {"TextCopy",               0}, // caller-provided output buffer
    {"TextAppend",             0},
    {"UnloadModelAnimations",  0},
    {"UnloadWaveSamples",      0},
};

consteval int param_index(m::info F, m::info p) {
    auto ps = parameters_of(F);
    for(size_t i = 0; i < ps.size(); ++i)
        if(ps[i] == p) return (int)i;
    return -1;
}

consteval TypeInfo param_info(m::info F, m::info p) {
    TypeInfo t = type_info(type_of(p));
    if(t.repr != R_PtrInOut && t.repr != R_PtrArray) return t;
    string_view fn = identifier_of(F);
    int idx        = param_index(F, p);
    for(const Override& o: OVERRIDES)
        if(fn == o.fn && idx == o.param) {
            t.repr = R_PtrHandle;
            return t;
        }
    return t;
}

// A returned pointer can only ever be an address: there is nothing to write back.
consteval TypeInfo return_info(m::info F) {
    TypeInfo t = type_info(return_type_of(F));
    if(t.repr == R_PtrInOut || t.repr == R_PtrArray) t.repr = R_PtrHandle;
    return t;
}

consteval bool supported(TypeInfo t) { return t.repr != R_Unsupported; }

// `value` is a mosml typedef and `result`/`args` are our own locals, so a raylib
// parameter carrying any of those names has to be renamed in the generated C.
// Built as one array because a `template for` counter is not itself constexpr.
template <m::info F>
consteval std::array<const char*, parameters_of(F).size()> c_param_names() {
    std::array<const char*, parameters_of(F).size()> names{};
    size_t i = 0;
    for(m::info p: parameters_of(F)) {
        string n = has_identifier(p) ? string(identifier_of(p))
                                     : ("a" + std::to_string(i));
        if(n == "value" || n == "result" || n == "args") n += "_";
        names[i++] = std::define_static_string(n);
    }
    return names;
}

// ------------------------------------------------------------------- headers

static const char* SML_HEADER = "open Dynlib;\n"
                                "\n";

static const char* C_HEADER =
    R"(#include <stdlib.h>
#include <string.h>
#include "mlvalues.h"
#include "alloc.h"
#include "memory.h"
#include "raylib.h"

static inline value Val_string(const char *s)
{
    int len = strlen(s);
    value res = alloc_string(len);
    bcopy(s, &Byte(res, 0), len);
    return res;
}

static inline value Val_color(Color c)
{
    /* Unsigned on purpose: a mosml int is 63-bit, so 0xFF3020E0 round-trips as
       the same positive literal the caller wrote instead of coming back negative. */
    return Val_int(*(unsigned int*)&c);
}

/* Not named Color_val: mosml's gc.h already defines that as a macro for reading
   a heap block's GC colour, and Is_white_val() and friends expand to it. */
static inline Color Color_of_value(value v)
{
    int c = Int_val(v);
    return *(Color*)&c;
}

static inline value Val_double(double x)
{
    value res = alloc_string(8);
    Store_double_val(res, x);
    return res;
}

/* Opaque structs travel as raw bytes in a no-scan block. Abstract_tag keeps the
   GC from walking the payload, which would otherwise look like garbage pointers. */
static inline value Val_opaque(const void *src, size_t n)
{
    value b = alloc((n + sizeof(value) - 1) / sizeof(value), Abstract_tag);
    memcpy(Bp_val(b), src, n);
    return b;
}

/* Raw addresses for buffers raylib allocates and expects back verbatim. Copying
   them into SML values would make the matching Unload* call impossible. */
static inline value Val_ptr(const void *p)
{
    value b = alloc(1, Abstract_tag);
    *(const void **)Bp_val(b) = p;
    return b;
}

#define Ptr_val(v) (*(void **)Bp_val(v))

)";

struct Output {
    string sml;
    string c;
    size_t generated = 0;
    size_t skipped   = 0;
};

// --------------------------------------------------------------------- enums

template <class E>
void emit_enum(Output& out, string_view name) {
    out.sml += std::format("type {} = int\n", name);
    static constexpr auto values = std::define_static_array(enumerators_of(^^E));
    // extract<long long> refuses an enumerator (needs the exact type), so splice instead
    template for(constexpr auto e: values)
        out.sml
        += std::format("val {}: {} = {}\n", identifier_of(e), name, (long long) [:e:]);
    out.sml += "\n";
}

// ------------------------------------------------------------------- structs

static void emit_ptr_type(Output& out, string_view name, string_view elem_c,
    string_view elem_sml, string_view elem_to_val);

template <class S>
string sml_tuple_of() {
    static constexpr auto fields = std::define_static_array(nonstatic_data_members_of(^^S, m::access_context::unchecked()));
    string s;
    bool first = true;
    template for(constexpr auto f: fields) {
        if(!first) s += " * ";
        first = false;
        s += type_info(type_of(f)).sml;
    }
    return s;
}

template <class S>
void emit_struct(Output& out, string_view name) {
    static constexpr auto fields = std::define_static_array(nonstatic_data_members_of(^^S, m::access_context::unchecked()));
    constexpr size_t n           = nonstatic_data_members_of(^^S, m::access_context::unchecked()).size();

    if constexpr(plain_struct(^^S, 0)) {
        out.sml += std::format("type {} = {}\n", name, sml_tuple_of<S>());

        out.c += std::format("static inline {} {}_val(value v)\n{{\n    {} r;\n", name, name, name);
        {
            int i = 0;
            template for(constexpr auto f: fields) {
                constexpr TypeInfo ti = type_info(type_of(f));
                if constexpr(ti.repr == R_Scalar)
                    out.c += std::format("    r.{} = ({}){}(Field(v, {}));\n",
                        identifier_of(f), ti.c_type, ti.to_c, i);
                else
                    out.c += std::format("    r.{} = {}(Field(v, {}));\n",
                        identifier_of(f), ti.to_c, i);
                i++;
            }
        }
        out.c += "    return r;\n}\n\n";

        // Every field is built before the tuple, so the only allocation after
        // alloc_tuple is none at all -- the fresh block cannot move under us.
        out.c += std::format("static inline value Val_{}({} s)\n{{\n", name, name);
        out.c += std::format("    value res;\n    Push_roots(r, {});\n", n);
        {
            int i = 0;
            template for(constexpr auto f: fields) {
                constexpr TypeInfo ti = type_info(type_of(f));
                out.c += std::format("    r[{}] = {}(s.{});\n", i, ti.to_val, identifier_of(f));
                i++;
            }
        }
        out.c += std::format("    res = alloc_tuple({});\n", n);
        for(size_t i = 0; i < n; ++i)
            out.c += std::format("    Field(res, {}) = r[{}];\n", i, i);
        out.c += "    Pop_roots();\n    return res;\n}\n\n";
    } else {
        out.sml += std::format("abstype {} = {}__ of unit with end\n", name, name);

        out.c += std::format(
            "static inline {} {}_val(value v)\n{{\n    {} r;\n"
            "    memcpy(&r, Bp_val(v), sizeof r);\n    return r;\n}}\n\n",
            name, name, name);
        out.c += std::format(
            "static inline value Val_{}({} s)\n{{\n    return Val_opaque(&s, sizeof s);\n}}\n\n",
            name, name);
    }

    emit_ptr_type(out, string("Ptr") + string(name), name, name,
        string("Val_") + string(name));
}

// A pointer type is opaque on the SML side; _get and _isNull are the only way
// to look inside, which keeps ownership explicit.
static void emit_ptr_type(Output& out, string_view name, string_view elem_c,
    string_view elem_sml, string_view elem_to_val) {
    out.sml += std::format("abstype {} = {}__ of unit with end\n", name, name);
    out.sml += std::format(
        "val {}_isNull: {} -> bool = app1 (dlsym dlh \"raylib_{}_isNull\")\n", name, name, name);

    out.c += std::format(
        "static inline {} *{}_val(value v) {{ return ({} *)Ptr_val(v); }}\n"
        "static inline value Val_{}({} *p) {{ return Val_ptr(p); }}\n"
        "value raylib_{}_isNull(value p) {{ return Val_bool(Ptr_val(p) == NULL); }}\n",
        elem_c, name, elem_c, name, elem_c, name);

    if(!elem_sml.empty()) {
        out.sml += std::format(
            "val {}_get: {} -> int -> {} = app2 (dlsym dlh \"raylib_{}_get\")\n",
            name, name, elem_sml, name);
        out.c += std::format(
            "value raylib_{}_get(value p, value i) {{ return {}((({} *)Ptr_val(p))[Int_val(i)]); }}\n",
            name, elem_to_val, elem_c);
    }
    out.c += "\n";
}

static void emit_scalar_ptr_types(Output& out) {
    template for(constexpr PtrMap e: PTR_NAMES) {
        // PtrMap holds an m::info, so the whole entry is consteval-only: the name
        // has to be pulled into its own constant before it can be used at run time.
        constexpr const char* nm = e.name;
        constexpr TypeInfo vi    = value_info(e.pointee);
        // void has nothing to read back, so it gets no _get helper
        emit_ptr_type(out, nm, vi.c_type, vi.repr == R_Void ? "" : vi.sml, vi.to_val);
    }
    // Color is handled as a packed int rather than a struct, so it is skipped by
    // the struct walk and needs its pointer type spelled out here.
    emit_ptr_type(out, "PtrColor", "Color", "int", "Val_color");

    // Reading a C string out of a char* buffer is common enough to deserve its own helper.
    out.sml += "val PtrChar_toString: PtrChar -> string = app1 (dlsym dlh \"raylib_PtrChar_toString\")\n";
    out.c += "value raylib_PtrChar_toString(value p) { return Val_string((const char *)Ptr_val(p)); }\n\n";
}

// ----------------------------------------------------------------- functions

template <m::info F>
void emit_function(Output& out) {
    static constexpr auto params = std::define_static_array(parameters_of(F));
    static constexpr auto pname  = c_param_names<F>();
    constexpr size_t param_count = parameters_of(F).size();
    constexpr TypeInfo ret       = return_info(F);
    constexpr string_view name   = identifier_of(F);

    // A trailing ... is invisible in parameters_of, so look at the function type.
    constexpr bool variadic = string_view(display_of(type_of(F))).contains("...");

    // Dynlib stops at app5, so anything longer is passed as one SML tuple.
    constexpr bool packed = param_count > 5;

    bool skip = variadic || !supported(ret);
    template for(constexpr auto p: params) {
        if constexpr(!supported(param_info(F, p))) skip = true;
    }

    if(skip) out.skipped += 1;
    else out.generated += 1;

    // The result is the C return value followed by every in-out parameter, in
    // declaration order. One output stays bare; several become a tuple.
    std::vector<string> outs;
    if constexpr(ret.repr != R_Void)
        outs.push_back(ret.repr == R_Unsupported
                ? std::format("UNKNOWN[{}]", display_of(return_type_of(F)))
                : string(ret.sml));
    template for(constexpr auto p: params) {
        constexpr TypeInfo ti = param_info(F, p);
        if constexpr(ti.repr == R_PtrInOut) outs.push_back(ti.elem_sml);
    }

    string ret_sml = "unit";
    if(outs.size() == 1) {
        ret_sml = outs[0];
    } else if(outs.size() > 1) {
        ret_sml = "(";
        for(size_t i = 0; i < outs.size(); ++i) ret_sml += (i ? " * " : "") + outs[i];
        ret_sml += ")";
    }

    // SML
    {
        if(skip) out.sml += "(* ";
        out.sml += std::format("val {}: ", name);
        if constexpr(param_count == 0) {
            out.sml += "unit";
        } else {
            if constexpr(packed) out.sml += "(";
            bool first = true;
            template for(constexpr auto p: params) {
                if(!first) out.sml += packed ? " * " : " -> ";
                first                 = false;
                constexpr TypeInfo ti = param_info(F, p);
                if constexpr(ti.repr == R_Unsupported)
                    out.sml += std::format("UNKNOWN[{}]", display_of(type_of(p)));
                else if constexpr(ti.repr == R_PtrInOut)
                    out.sml += ti.elem_sml;
                else if constexpr(ti.repr == R_PtrArray)
                    out.sml += std::format("{} vector", ti.elem_sml);
                else
                    out.sml += ti.sml;
            }
            if constexpr(packed) out.sml += ")";
        }
        out.sml += std::format(" -> {}", ret_sml);
        out.sml += std::format(" = app{} (dlsym dlh \"raylib_{}\")",
            (param_count == 0 || packed) ? 1 : param_count, name);
        if(skip) out.sml += " *)";
        out.sml += "\n";
    }

    // C
    {
        if(skip) out.c += "/*\n";
        out.c += std::format("value raylib_{}(", name);
        if constexpr(param_count == 0) {
            out.c += "value unit";
        } else if constexpr(packed) {
            out.c += "value args";
        } else {
            int i = 0;
            template for(constexpr auto p: params) {
                // names come from pname[]; touch p so the loop variable counts as used
                [[maybe_unused]] constexpr bool named = has_identifier(p);
                if(i) out.c += ", ";
                out.c += std::format("value {}", pname[i]);
                i++;
            }
        }
        out.c += ")\n{\n";

        auto arg_of = [&](int i) {
            return packed ? std::format("Field(args, {})", i) : string(pname[i]);
        };

        // Locals for anything that must exist at a real address during the call.
        {
            int i = 0;
            template for(constexpr auto p: params) {
                constexpr TypeInfo ti = param_info(F, p);
                if constexpr(ti.repr == R_PtrInOut) {
                    out.c += std::format("    {} io{} = {}({});\n",
                        ti.elem_c, i, ti.elem_to_c, arg_of(i));
                } else if constexpr(ti.repr == R_PtrArray) {
                    out.c += std::format("    mlsize_t n{} = Wosize_val({});\n", i, arg_of(i));
                    out.c += std::format("    {} *arr{} = n{} ? ({} *)malloc(n{} * sizeof({})) : NULL;\n",
                        ti.elem_c, i, i, ti.elem_c, i, ti.elem_c);
                    out.c += std::format("    {{ mlsize_t k; for (k = 0; k < n{}; k++) arr{}[k] = ", i, i);
                    if constexpr(value_info(remove_const(dealias(remove_pointer(dealias(type_of(p)))))).repr == R_Scalar)
                        out.c += std::format("({}){}(Field({}, k));", ti.elem_c, ti.elem_to_c, arg_of(i));
                    else
                        out.c += std::format("{}(Field({}, k));", ti.elem_to_c, arg_of(i));
                    out.c += " }\n";
                }
                i++;
            }
        }

        if constexpr(ret.repr == R_Void)
            out.c += "    ";
        else if constexpr(ret.c_type != nullptr)
            out.c += std::format("    {} result = ", ret.c_type);
        else
            out.c += std::format("    {} result = ", display_of(return_type_of(F)));

        out.c += std::format("{}(", name);
        {
            int i = 0;
            template for(constexpr auto p: params) {
                if(i) out.c += ", ";
                constexpr TypeInfo ti = param_info(F, p);
                if constexpr(ti.repr == R_Unsupported)
                    out.c += std::format("UNKNOWN({})", arg_of(i));
                else if constexpr(ti.repr == R_PtrInOut)
                    out.c += std::format("&io{}", i);
                else if constexpr(ti.repr == R_PtrArray)
                    out.c += std::format("arr{}", i);
                else if constexpr(ti.repr == R_Scalar)
                    out.c += std::format("({}){}({})", ti.c_type, ti.to_c, arg_of(i));
                else
                    out.c += std::format("{}({})", ti.to_c, arg_of(i));
                i++;
            }
            (void)i; // never read back when the parameter list is empty
        }
        out.c += ");\n";

        {
            int i = 0;
            template for(constexpr auto p: params) {
                constexpr TypeInfo ti = param_info(F, p);
                if constexpr(ti.repr == R_PtrArray) out.c += std::format("    free(arr{});\n", i);
                i++;
            }
        }

        // Return: nothing, one value, or a tuple built with every intermediate rooted.
        if(outs.empty()) {
            out.c += "    return Val_unit;\n";
        } else {
            std::vector<string> exprs;
            if constexpr(ret.repr != R_Void) {
                if constexpr(ret.to_val != nullptr)
                    exprs.push_back(std::format("{}(result)", ret.to_val));
                else
                    exprs.push_back("UNKNOWN(result)");
            }
            {
                int i = 0;
                template for(constexpr auto p: params) {
                    constexpr TypeInfo ti = param_info(F, p);
                    if constexpr(ti.repr == R_PtrInOut)
                        exprs.push_back(std::format("{}(io{})", ti.elem_to_val, i));
                    i++;
                }
            }
            if(exprs.size() == 1) {
                out.c += std::format("    return {};\n", exprs[0]);
            } else {
                out.c += std::format("    {{\n        value res;\n        Push_roots(r, {});\n",
                    exprs.size());
                for(size_t k = 0; k < exprs.size(); ++k)
                    out.c += std::format("        r[{}] = {};\n", k, exprs[k]);
                out.c += std::format("        res = alloc_tuple({});\n", exprs.size());
                for(size_t k = 0; k < exprs.size(); ++k)
                    out.c += std::format("        Field(res, {}) = r[{}];\n", k, k);
                out.c += "        Pop_roots();\n        return res;\n    }\n";
            }
        }

        out.c += "}\n";
        if(skip) out.c += "*/\n";
        out.c += "\n";
    }
}

// ---------------------------------------------------------------------- main

static void usage(const char* program) {
    std::printf("usage: %s [-o <output.sml>] [--dll <path to libmraylib.so>]\n", program);
}

int main(int argc, char** argv) {
    const char* out_path = "raylib.sml";
    const char* dll_name = "./libmraylib.so";

    for(int i = 1; i < argc; ++i) {
        string_view arg = argv[i];
        if(arg == "-h" || arg == "--help") {
            usage(argv[0]);
            return 0;
        } else if(arg == "-o" || arg == "--dll") {
            if(i + 1 >= argc) {
                std::fprintf(stderr, "ERROR: %s requires an argument\n", argv[i]);
                return 1;
            }
            (arg == "-o" ? out_path : dll_name) = argv[++i];
        } else {
            std::fprintf(stderr, "ERROR: unknown argument `%s`\n", argv[i]);
            usage(argv[0]);
            return 1;
        }
    }

    Output out;
    out.sml += SML_HEADER;
    out.sml += std::format(
        "val dlh = dlopen {{ lib = \"{}\", flag = RTLD_LAZY, global = false }}\n\n", dll_name);
    out.c += C_HEADER;

    static constexpr auto members = std::define_static_array(members_of(^^raylib, m::access_context::current()));

    template for(constexpr auto r: members) {
        if constexpr(is_type_alias(r) && is_enum_type(dealias(r)))
            emit_enum<typename[:dealias(r):]>(out, identifier_of(r));
    }

    // Declaration order in raylib.h puts Vector3 before Camera3D, so the SML
    // type aliases come out already topologically sorted.
    out.sml += "\n";
    template for(constexpr auto r: members) {
        if constexpr(is_type(r) && !is_type_alias(r) && is_class_type(r) && is_complete_type(r) && dealias(r) != dealias(^^raylib::Color))
            emit_struct<typename[:r:]>(out, identifier_of(r));
    }
    emit_scalar_ptr_types(out);
    out.sml += "\n";

    template for(constexpr auto r: members) {
        if constexpr(is_function(r)) emit_function<r>(out);
    }

    string c_path = string(out_path) + ".c";

    FILE* sml_file = std::fopen(out_path, "wt");
    if(sml_file == nullptr) {
        std::fprintf(stderr, "ERROR: could not open %s: %s\n", out_path, std::strerror(errno));
        return 1;
    }
    std::fwrite(out.sml.data(), 1, out.sml.size(), sml_file);
    std::fclose(sml_file);

    FILE* c_file = std::fopen(c_path.c_str(), "wt");
    if(c_file == nullptr) {
        std::fprintf(stderr, "ERROR: could not open %s: %s\n", c_path.c_str(), std::strerror(errno));
        return 1;
    }
    std::fwrite(out.c.data(), 1, out.c.size(), c_file);
    std::fclose(c_file);

    size_t total = out.generated + out.skipped;
    std::printf("generated function %zu/%zu (%zu%%)\n",
        out.generated, total, total ? out.generated * 100 / total : 0);
    return 0;
}
