// Generator of SML bindings for Raylib, built on C++26 static reflection (P2996).
//
// Instead of parsing raylib.h as text, we include it into a namespace of its own
// and ask the compiler for the list of declarations. Type matching is therefore
// reflection identity (type_of(p) == ^^int) rather than string comparison.
//
// Requires GCC >= 16: g++ -std=c++26 -freflection

#include <cstdio>
#include <cstring>
#include <format>
#include <meta>
#include <string>
#include <string_view>

// raylib.h includes <stdarg.h>, and a system header pulled into a namespace would
// break. Including it here first makes the one inside the namespace a no-op.
#include <stdarg.h>

namespace raylib {
#include <raylib.h>
}

namespace m = std::meta;

// How a C type crosses the Moscow ML boundary. A null sml means "unsupported";
// a null to_c/to_val means "known to us, but we cannot convert it yet".
// "NA" marks void, which needs no converter but must not disqualify a function.
struct Type {
    const char *c_type;
    const char *sml;
    const char *to_c;
    const char *to_val;
};

consteval Type type_of_c(m::info t)
{
    // dealias both sides: ^^raylib::Color is the typedef, type_of(param) is the class
    t = m::dealias(t);
    if (t == ^^void)                      return {"void",         "unit",   "NA",         "NA"};
    if (t == ^^int)                       return {"int",          "int",    "Int_val",    "Val_int"};
    if (t == ^^float)                     return {"float",        "real",   "Double_val", "copy_double"};
    if (t == ^^unsigned int)              return {"unsigned int", "word",   nullptr,      nullptr};
    if (t == ^^bool)                      return {"bool",         "bool",   "Bool_val",   "Val_bool"};
    if (t == ^^const char *)              return {"const char *", "string", "String_val", "Val_string"};
    if (t == m::dealias(^^raylib::Color)) return {"Color",        "int",    "Color_val",  "Val_color"};
    return {nullptr, nullptr, nullptr, nullptr};
}

consteval void replace_all(std::string &s, std::string_view from, std::string_view to)
{
    for (std::string::size_type i = 0; (i = s.find(from, i)) != std::string::npos; i += to.size())
        s.replace(i, from.size(), to);
}

// Spelling of a type we have no mapping for, promoted to static storage so it
// survives into run time.
consteval const char *display_of(m::info t)
{
    std::string name(m::display_string_of(t));
    // `raylib::` is an artifact of including raylib.h into a namespace of its own.
    replace_all(name, "raylib::", "");
    // Function pointers render as `void (*)(int)`, and SML comments nest, so a
    // stray `(*` inside `(* ... *)` would swallow the rest of the file.
    replace_all(name, "(*", "( *");
    replace_all(name, "*)", "* )");
    return std::define_static_string(name);
}

consteval bool supported(Type t)
{
    return t.sml != nullptr && t.to_c != nullptr && t.to_val != nullptr;
}

static const char *SML_HEADER =
    "open Dynlib;\n"
    "\n";

static const char *C_HEADER =
R"(#include <string.h>
#include "mlvalues.h"
#include "alloc.h"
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
    return Val_int(*(int*)&c);
}

static inline Color Color_val(value v)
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

)";

struct Output {
    std::string sml;
    std::string c;
    size_t generated = 0;
    size_t skipped = 0;
};

template<class E>
void emit_enum(Output &out, std::string_view name)
{
    out.sml += std::format("type {} = int\n", name);
    static constexpr auto values = std::define_static_array(m::enumerators_of(^^E));
    // extract<long long> refuses an enumerator (needs the exact type), so splice instead
    template for (constexpr auto e : values)
        out.sml += std::format("val {}: {} = {}\n", m::identifier_of(e), name, (long long)[:e:]);
    out.sml += "\n";
}

template<m::info F>
void emit_function(Output &out)
{
    static constexpr auto params = std::define_static_array(m::parameters_of(F));
    constexpr size_t param_count = m::parameters_of(F).size();
    constexpr Type ret = type_of_c(m::return_type_of(F));
    constexpr std::string_view name = m::identifier_of(F);

    // A trailing ... is invisible in parameters_of, so look at the function type.
    constexpr bool variadic =
        std::string_view(display_of(m::type_of(F))).contains("...");

    // Dynlib only offers app1..app5.
    bool skip = variadic || param_count > 5 || !supported(ret);
    template for (constexpr auto p : params) {
        if constexpr (!supported(type_of_c(m::type_of(p)))) skip = true;
    }

    if (skip) out.skipped += 1; else out.generated += 1;

    // SML
    {
        if (skip) out.sml += "(* ";
        out.sml += std::format("val {}: ", name);
        if constexpr (param_count == 0) {
            out.sml += "unit";
        } else {
            bool first = true;
            template for (constexpr auto p : params) {
                if (!first) out.sml += " -> ";
                first = false;
                constexpr Type t = type_of_c(m::type_of(p));
                if constexpr (t.sml == nullptr)
                    out.sml += std::format("UNKNOWN[{}]", display_of(m::type_of(p)));
                else
                    out.sml += t.sml;
            }
        }
        if constexpr (ret.sml == nullptr)
            out.sml += std::format(" -> UNKNOWN[{}]", display_of(m::return_type_of(F)));
        else
            out.sml += std::format(" -> {}", ret.sml);
        out.sml += std::format(" = app{} (dlsym dlh \"raylib_{}\")",
                               param_count == 0 ? 1 : param_count, name);
        if (skip) out.sml += " *)";
        out.sml += "\n";
    }

    // C
    {
        if (skip) out.c += "/*\n";
        out.c += std::format("value raylib_{}(", name);
        if constexpr (param_count == 0) {
            out.c += "value unit";
        } else {
            bool first = true;
            template for (constexpr auto p : params) {
                if (!first) out.c += ", ";
                first = false;
                out.c += std::format("value {}", m::identifier_of(p));
            }
        }
        out.c += ")\n{\n";

        if constexpr (m::dealias(m::return_type_of(F)) != ^^void)
            out.c += std::format("    {} result = ",
                                 ret.c_type ? ret.c_type : display_of(m::return_type_of(F)));
        else
            out.c += "    ";

        out.c += std::format("{}(", name);
        {
            [[maybe_unused]] bool first = true;
            template for (constexpr auto p : params) {
                if (!first) out.c += ", ";
                first = false;
                constexpr Type t = type_of_c(m::type_of(p));
                out.c += std::format("{}({})", t.to_c ? t.to_c : "UNKNOWN",
                                     m::identifier_of(p));
            }
        }
        out.c += ");\n";

        if constexpr (m::dealias(m::return_type_of(F)) != ^^void)
            out.c += std::format("    return {}(result);\n", ret.to_val ? ret.to_val : "UNKNOWN");
        else
            out.c += "    return Val_unit;\n";

        out.c += "}\n";
        if (skip) out.c += "*/\n";
        out.c += "\n";
    }
}

static void usage(const char *program)
{
    std::printf("usage: %s [-o <output.sml>] [--dll <path to libmraylib.so>]\n", program);
}

int main(int argc, char **argv)
{
    const char *out_path = "raylib.sml";
    const char *dll_name = "./libmraylib.so";

    for (int i = 1; i < argc; ++i) {
        std::string_view arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            usage(argv[0]);
            return 0;
        } else if (arg == "-o" || arg == "--dll") {
            if (i + 1 >= argc) {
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

    static constexpr auto members =
        std::define_static_array(m::members_of(^^raylib, m::access_context::current()));

    // Enums first, then functions, matching the layout of the previous generator.
    template for (constexpr auto r : members) {
        if constexpr (m::is_type_alias(r) && m::is_enum_type(m::dealias(r)))
            emit_enum<typename [:m::dealias(r):]>(out, m::identifier_of(r));
    }
    template for (constexpr auto r : members) {
        if constexpr (m::is_function(r)) emit_function<r>(out);
    }

    std::string c_path = std::string(out_path) + ".c";

    FILE *sml_file = std::fopen(out_path, "wt");
    if (sml_file == nullptr) {
        std::fprintf(stderr, "ERROR: could not open %s: %s\n", out_path, std::strerror(errno));
        return 1;
    }
    std::fwrite(out.sml.data(), 1, out.sml.size(), sml_file);
    std::fclose(sml_file);

    FILE *c_file = std::fopen(c_path.c_str(), "wt");
    if (c_file == nullptr) {
        std::fprintf(stderr, "ERROR: could not open %s: %s\n", c_path.c_str(), std::strerror(errno));
        return 1;
    }
    std::fwrite(out.c.data(), 1, out.c.size(), c_file);
    std::fclose(c_file);

    size_t total = out.generated + out.skipped;
    std::printf("generated function %zu/%zu (%zu%%)\n",
                out.generated, total, total ? out.generated*100/total : 0);
    return 0;
}
