#include "codegen.h"

#include <cctype>
#include <cmath>
#include <iomanip>
#include <iostream>

namespace {
bool isJsonScalarType(Type t) {
    return t == Type::STRING || t == Type::INT || t == Type::FLOAT || t == Type::BOOL ||
           t == Type::LIST || t == Type::OPTIONAL;
}

std::string jsonListTypeToCpp(const std::shared_ptr<GenericType>& listGeneric) {
    if (listGeneric && listGeneric->baseType == Type::LIST && !listGeneric->typeArgs.empty()) {
        switch (listGeneric->typeArgs[0]) {
            case Type::STRING:
                return "std::vector<std::string>";
            case Type::INT:
                return "std::vector<int>";
            case Type::FLOAT:
                return "std::vector<float>";
            case Type::BOOL:
                return "std::vector<bool>";
            default:
                break;
        }
    }
    return "std::vector<int>";
}

std::string jsonScalarTypeToCpp(Type t) {
    if (t == Type::OPTIONAL) {
        return "std::optional<int>";
    }
    switch (t) {
        case Type::INT:
            return "int";
        case Type::FLOAT:
            return "float";
        case Type::BOOL:
            return "bool";
        case Type::STRING:
            return "std::string";
        default:
            return "std::string";
    }
}

std::string jsonScalarTypeToCpp(Type t, Type optionalInnerType,
                                const std::shared_ptr<GenericType>& nestedValueGeneric = nullptr) {
    if (t == Type::LIST) {
        return jsonListTypeToCpp(nestedValueGeneric);
    }

    if (t != Type::OPTIONAL) {
        return jsonScalarTypeToCpp(t);
    }

    if (optionalInnerType == Type::LIST) {
        return "std::optional<" + jsonListTypeToCpp(nestedValueGeneric) + ">";
    }

    switch (optionalInnerType) {
        case Type::STRING:
            return "std::optional<std::string>";
        case Type::FLOAT:
            return "std::optional<float>";
        case Type::BOOL:
            return "std::optional<bool>";
        case Type::INT:
        default:
            return "std::optional<int>";
    }
}
} // namespace

std::string CodeGenerator::generate(const std::shared_ptr<Program>& program) {
    header.str("");
    body.str("");
    indentLevel = 0;
    tempVarCounter = 0;
    functionTable.clear();
    ctorParamTable.clear();
    lambdaParamTable.clear();
    builtinAliasToModule.clear();
    globalVars.clear();
    globalDirectiveStack.clear();
    nonlocalDirectiveStack.clear();
    localDirectiveStack.clear();
    genProgram(program);
    return header.str() + "\n" + body.str();
}

std::string CodeGenerator::resolveBuiltinModuleName(const std::string& symbol) const {
    auto it = builtinAliasToModule.find(symbol);
    if (it != builtinAliasToModule.end()) {
        return it->second;
    }
    if (symbol == "json" || symbol == "re" || symbol == "os" || symbol == "path") {
        return symbol;
    }
    return "";
}

void CodeGenerator::emitHeader(const std::string& line) {
    header << line << "\n";
}

void CodeGenerator::emit(const std::string& line) {
    body << indent() << line << "\n";
}

std::string CodeGenerator::indent() {
    return std::string(indentLevel * 4, ' ');
}

bool CodeGenerator::isVarDeclared(const std::string& name) {
    for (auto it = varScopes.rbegin(); it != varScopes.rend(); ++it) {
        if (it->find(name) != it->end()) {
            return true;
        }
    }
    return false;
}

bool CodeGenerator::isVarDeclaredInCurrentScope(const std::string& name) {
    if (varScopes.empty()) {
        return false;
    }
    return varScopes.back().find(name) != varScopes.back().end();
}

void CodeGenerator::declareVar(const std::string& name, Type type) {
    if (!varScopes.empty()) {
        varScopes.back()[name] = type;
    }
}

void CodeGenerator::enterVarScope() {
    varScopes.emplace_back();
}

void CodeGenerator::exitVarScope() {
    if (!varScopes.empty()) {
        varScopes.pop_back();
    }
}

std::string CodeGenerator::typeToCpp(Type t) {
    switch (t) {
        case Type::INT:
            return "int";
        case Type::FLOAT:
            return "float";
        case Type::BOOL:
            return "bool";
        case Type::STRING:
            return "std::string";
        case Type::VOID:
            return "void";
        case Type::LIST:
            return "std::vector";
        case Type::TUPLE:
            return "std::tuple";
        case Type::SET:
            return "std::unordered_set";
        case Type::DICT:
            return "std::map";
        case Type::NONE:
            return "std::nullopt";
        case Type::OPTIONAL:
            return "std::optional";
        default:
            return "auto";
    }
}

std::string CodeGenerator::containerTypeToCpp(Type baseType, const std::vector<Type>& typeArgs) {
    std::string result = typeToCpp(baseType);

    if (!typeArgs.empty()) {
        result += "<";
        for (size_t i = 0; i < typeArgs.size(); ++i) {
            if (i > 0)
                result += ", ";
            if (typeArgs[i] == Type::OPTIONAL) {
                // Optional 在泛型容器位置默认为 Optional[int]
                result += "std::optional<int>";
            } else {
                result += typeToCpp(typeArgs[i]);
            }
        }
        result += ">";
    }
    return result;
}

std::string CodeGenerator::genericTypeToCpp(const std::shared_ptr<GenericType>& genericType) {
    if (!genericType) {
        return "auto";
    }

    if (genericType->baseType == Type::OPTIONAL) {
        Type innerType = Type::INT;
        if (!genericType->typeArgs.empty()) {
            innerType = genericType->typeArgs[0];
        }
        if (!genericType->nestedTypeArgs.empty() && genericType->nestedTypeArgs[0]) {
            return "std::optional<" + genericTypeToCpp(genericType->nestedTypeArgs[0]) + ">";
        }
        return "std::optional<" + typeToCpp(innerType) + ">";
    }

    std::string result = typeToCpp(genericType->baseType);
    if (!genericType->typeArgs.empty()) {
        result += "<";
        for (size_t i = 0; i < genericType->typeArgs.size(); ++i) {
            if (i > 0)
                result += ", ";
            if (i < genericType->nestedTypeArgs.size() && genericType->nestedTypeArgs[i]) {
                result += genericTypeToCpp(genericType->nestedTypeArgs[i]);
            } else if (genericType->typeArgs[i] == Type::OPTIONAL) {
                result += "std::optional<int>";
            } else {
                result += typeToCpp(genericType->typeArgs[i]);
            }
        }
        result += ">";
    }
    return result;
}

std::string CodeGenerator::paramTypeToCpp(const Param& param) {
    Type paramType = param.paramType;
    if (paramType == Type::UNKNOWN) {
        paramType = Type::INT;
    }
    if (param.isVarArgs) {
        return "std::vector<" + typeToCpp(paramType) + ">";
    }
    if (param.isKwArgs) {
        return "std::map<std::string, " + typeToCpp(paramType) + ">";
    }
    if (param.genericType && !param.genericType->typeArgs.empty()) {
        return genericTypeToCpp(param.genericType);
    }
    return typeToCpp(paramType);
}

std::string CodeGenerator::functionReturnTypeToCpp(const std::shared_ptr<FunctionDef>& func) {
    if (func->name == "main") {
        return "int";
    }
    if (func->isGenerator) {
        Type generatorElemType =
            func->yieldElementType == Type::UNKNOWN ? Type::INT : func->yieldElementType;
        return containerTypeToCpp(Type::LIST, {generatorElemType});
    }

    Type cppReturnType = func->returnType;
    if (cppReturnType == Type::UNKNOWN) {
        cppReturnType = Type::VOID;
    }
    if (func->returnGenericType && !func->returnGenericType->typeArgs.empty()) {
        return genericTypeToCpp(func->returnGenericType);
    }
    return typeToCpp(cppReturnType);
}

std::string CodeGenerator::escapeString(const std::string& s) {
    std::string result = "\"";
    for (char c : s) {
        switch (c) {
            case '\\':
                result += "\\\\";
                break;
            case '"':
                result += "\\\"";
                break;
            case '\n':
                result += "\\n";
                break;
            case '\t':
                result += "\\t";
                break;
            default:
                result += c;
                break;
        }
    }
    result += "\"";
    return result;
}

void CodeGenerator::genProgram(const std::shared_ptr<Program>& program) {
    for (const auto& imp : program->imports) {
        if (imp.type == ImportType::SIMPLE &&
            (imp.module == "json" || imp.module == "re" || imp.module == "os" ||
             imp.module == "path") &&
            !imp.items.empty() && !imp.items[0].alias.empty()) {
            builtinAliasToModule[imp.items[0].alias] = imp.module;
        }
    }

    emitHeader("#include <iostream>");
    emitHeader("#include <string>");
    emitHeader("#include <vector>");
    emitHeader("#include <tuple>");
    emitHeader("#include <unordered_set>");
    emitHeader("#include <map>");
    emitHeader("#include <fstream>");
    emitHeader("#include <filesystem>");
    emitHeader("#include <stdexcept>");
    emitHeader("#include <sstream>");
    emitHeader("#include <optional>");
    emitHeader("#include <type_traits>");
    emitHeader("#include <utility>");
    emitHeader("#include <algorithm>");
    emitHeader("#include <numeric>");
    emitHeader("#include <cmath>");
    emitHeader("#include <cctype>");
    emitHeader("#define PCRE2_CODE_UNIT_WIDTH 8");
    emitHeader("#include <pcre2.h>");
    emitHeader("");
    emitHeader("template <typename F>");
    emitHeader("class FinallyGuard {");
    emitHeader("public:");
    emitHeader("    explicit FinallyGuard(F fn) : func(std::move(fn)), active(true) {}");
    emitHeader("    FinallyGuard(const FinallyGuard&) = delete;");
    emitHeader("    FinallyGuard& operator=(const FinallyGuard&) = delete;");
    emitHeader("    FinallyGuard(FinallyGuard&& other) "
               "noexcept(std::is_nothrow_move_constructible<F>::value)");
    emitHeader(
        "        : func(std::move(other.func)), active(other.active) { other.active = false; }");
    emitHeader("    ~FinallyGuard() noexcept(false) { if (active) func(); }");
    emitHeader("    void dismiss() { active = false; }");
    emitHeader("private:");
    emitHeader("    F func;");
    emitHeader("    bool active;");
    emitHeader("};");
    emitHeader("");
    emitHeader("template <typename F>");
    emitHeader("FinallyGuard<F> make_finally(F fn) {");
    emitHeader("    return FinallyGuard<F>(std::move(fn));");
    emitHeader("}");
    emitHeader("");
    emitHeader(
        "std::vector<std::string> split(const std::string& s, const std::string& delimiter) {");
    emitHeader("    std::vector<std::string> tokens;");
    emitHeader("    size_t start = 0;");
    emitHeader("    size_t end = s.find(delimiter);");
    emitHeader("    while (end != std::string::npos) {");
    emitHeader("        tokens.push_back(s.substr(start, end - start));");
    emitHeader("        start = end + delimiter.length();");
    emitHeader("        end = s.find(delimiter, start);");
    emitHeader("    }");
    emitHeader("    tokens.push_back(s.substr(start));");
    emitHeader("    return tokens;");
    emitHeader("}");
    emitHeader("");
    emitHeader("std::string join(const std::string& s, const std::vector<std::string>& v) {");
    emitHeader("    std::string result;");
    emitHeader("    for (size_t i = 0; i < v.size(); ++i) {");
    emitHeader("        if (i > 0) result += s;");
    emitHeader("        result += v[i];");
    emitHeader("    }");
    emitHeader("    return result;");
    emitHeader("}");
    emitHeader("");
    emitHeader("std::string strip(const std::string& s) {");
    emitHeader("    size_t start = s.find_first_not_of(\" \\t\\n\\r\");");
    emitHeader("    if (start == std::string::npos) return \"\";");
    emitHeader("    size_t end = s.find_last_not_of(\" \\t\\n\\r\");");
    emitHeader("    return s.substr(start, end - start + 1);");
    emitHeader("}");
    emitHeader("");
    emitHeader("std::string slice_string(const std::string& s, int start, int stop, int step) {");
    emitHeader("    if (step == 0) return s;");
    emitHeader("    int len = s.length();");
    emitHeader("    if (start < 0) start = len + start;");
    emitHeader("    if (start < 0) start = 0;");
    emitHeader("    if (stop < 0) stop = len + stop;");
    emitHeader("    if (stop < 0) stop = 0;");
    emitHeader("    if (start > len) start = len;");
    emitHeader("    if (stop > len) stop = len;");
    emitHeader("    std::string result;");
    emitHeader("    if (step > 0) {");
    emitHeader("        for (int i = start; i < stop; i += step) result += s[i];");
    emitHeader("    } else {");
    emitHeader("        for (int i = start; i > stop; i += step) result += s[i];");
    emitHeader("    }");
    emitHeader("    return result;");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T>");
    emitHeader(
        "std::vector<T> slice_vector(const std::vector<T>& v, int start, int stop, int step) {");
    emitHeader("    if (step == 0) return v;");
    emitHeader("    int len = v.size();");
    emitHeader("    if (start < 0) start = len + start;");
    emitHeader("    if (start < 0) start = 0;");
    emitHeader("    if (stop < 0) stop = len + stop;");
    emitHeader("    if (stop < 0) stop = 0;");
    emitHeader("    if (start > len) start = len;");
    emitHeader("    if (stop > len) stop = len;");
    emitHeader("    std::vector<T> result;");
    emitHeader("    if (step > 0) {");
    emitHeader("        for (int i = start; i < stop; i += step) result.push_back(v[i]);");
    emitHeader("    } else {");
    emitHeader("        for (int i = start; i > stop; i += step) result.push_back(v[i]);");
    emitHeader("    }");
    emitHeader("    return result;");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T>");
    emitHeader("std::string optional_to_string(const std::optional<T>& opt) {");
    emitHeader("    if (opt.has_value()) {");
    emitHeader("        std::ostringstream oss;");
    emitHeader("        oss << opt.value();");
    emitHeader("        return oss.str();");
    emitHeader("    }");
    emitHeader("    return \"None\";");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <typename T>");
    emitHeader("inline bool pycpp_is_none(const T&) { return false; }");
    emitHeader("");
    emitHeader("inline bool pycpp_is_none(const std::nullopt_t&) { return true; }");
    emitHeader("");
    emitHeader("template <typename T>");
    emitHeader("inline bool pycpp_is_none(const std::optional<T>& v) { return !v.has_value(); }");
    emitHeader("");
    emitHeader("template<typename T, typename U>");
    emitHeader("bool pycpp_contains(const std::vector<T>& v, const U& value) {");
    emitHeader("    return std::find(v.begin(), v.end(), value) != v.end();");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T, typename U>");
    emitHeader("bool pycpp_contains(const std::unordered_set<T>& s, const U& value) {");
    emitHeader("    return s.find(value) != s.end();");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename K, typename V, typename U>");
    emitHeader("bool pycpp_contains(const std::map<K, V>& m, const U& key) {");
    emitHeader("    return m.find(key) != m.end();");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline bool pycpp_contains(const std::string& s, const std::string& needle) {");
    emitHeader("    return s.find(needle) != std::string::npos;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline bool pycpp_contains(const std::string& s, const char* needle) {");
    emitHeader("    return s.find(needle) != std::string::npos;");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename... Ts, typename U>");
    emitHeader("bool pycpp_contains(const std::tuple<Ts...>& t, const U& value) {");
    emitHeader("    bool found = false;");
    emitHeader("    std::apply([&](const auto&... elems) { ((found = found || (elems == value)), "
               "...); }, t);");
    emitHeader("    return found;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline int pycpp_floor_div_int(int a, int b) {");
    emitHeader("    return static_cast<int>(std::floor(static_cast<double>(a) / "
               "static_cast<double>(b)));");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline double pycpp_floor_div_double(double a, double b) {");
    emitHeader("    return std::floor(a / b);");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline int pycpp_int_pow(int base, int exp) {");
    emitHeader("    if (exp < 0) return static_cast<int>(std::pow(static_cast<double>(base), "
               "static_cast<double>(exp)));");
    emitHeader("    int result = 1;");
    emitHeader("    while (exp > 0) { if (exp & 1) result *= base; base *= base; exp >>= 1; }");
    emitHeader("    return result;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline double pycpp_pow_double(double base, double exp) {");
    emitHeader("    return std::pow(base, exp);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T>");
    emitHeader("T pycpp_sum(const std::vector<T>& v) {");
    emitHeader("    return std::accumulate(v.begin(), v.end(), T{});");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T>");
    emitHeader("T pycpp_min_list(const std::vector<T>& v) {");
    emitHeader("    if (v.empty()) throw std::runtime_error(\"min() arg is an empty sequence\");");
    emitHeader("    return *std::min_element(v.begin(), v.end());");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T>");
    emitHeader("T pycpp_max_list(const std::vector<T>& v) {");
    emitHeader("    if (v.empty()) throw std::runtime_error(\"max() arg is an empty sequence\");");
    emitHeader("    return *std::max_element(v.begin(), v.end());");
    emitHeader("}");
    emitHeader("");
    emitHeader("std::string pycpp_min_string(const std::string& s) {");
    emitHeader("    if (s.empty()) throw std::runtime_error(\"min() arg is an empty sequence\");");
    emitHeader("    return std::string(1, *std::min_element(s.begin(), s.end()));");
    emitHeader("}");
    emitHeader("");
    emitHeader("std::string pycpp_max_string(const std::string& s) {");
    emitHeader("    if (s.empty()) throw std::runtime_error(\"max() arg is an empty sequence\");");
    emitHeader("    return std::string(1, *std::max_element(s.begin(), s.end()));");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T>");
    emitHeader("std::vector<T> pycpp_sorted_list(const std::vector<T>& v) {");
    emitHeader("    std::vector<T> out = v;");
    emitHeader("    std::sort(out.begin(), out.end());");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T>");
    emitHeader("std::vector<T> pycpp_reversed_list(const std::vector<T>& v) {");
    emitHeader("    std::vector<T> out = v;");
    emitHeader("    std::reverse(out.begin(), out.end());");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename K, typename V>");
    emitHeader(
        "std::map<K, V> pycpp_dict_union(const std::map<K, V>& lhs, const std::map<K, V>& rhs) {");
    emitHeader("    std::map<K, V> out = lhs;");
    emitHeader("    for (const auto& kv : rhs) out[kv.first] = kv.second;");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename K, typename V>");
    emitHeader("void pycpp_dict_update(std::map<K, V>& target, const std::map<K, V>& other) {");
    emitHeader("    for (const auto& kv : other) target[kv.first] = kv.second;");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T, typename... Sets>");
    emitHeader("std::unordered_set<T> pycpp_set_union(const std::unordered_set<T>& first, const "
               "Sets&... sets) {");
    emitHeader("    std::unordered_set<T> out = first;");
    emitHeader("    (out.insert(sets.begin(), sets.end()), ...);");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T, typename... Sets>");
    emitHeader("void pycpp_set_update(std::unordered_set<T>& target, const Sets&... sets) {");
    emitHeader("    (target.insert(sets.begin(), sets.end()), ...);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T>");
    emitHeader("void pycpp_set_remove(std::unordered_set<T>& target, const T& value) {");
    emitHeader("    if (target.erase(value) == 0) throw std::runtime_error(\"set.remove(x): x not "
               "in set\");");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename K, typename V>");
    emitHeader("V pycpp_dict_pop(std::map<K, V>& m, const K& key) {");
    emitHeader("    auto it = m.find(key);");
    emitHeader(
        "    if (it == m.end()) throw std::runtime_error(\"dict.pop(key): key not found\");");
    emitHeader("    V out = it->second;");
    emitHeader("    m.erase(it);");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename K, typename V>");
    emitHeader("V pycpp_dict_pop(std::map<K, V>& m, const K& key, const V& defaultValue) {");
    emitHeader("    auto it = m.find(key);");
    emitHeader("    if (it == m.end()) return defaultValue;");
    emitHeader("    V out = it->second;");
    emitHeader("    m.erase(it);");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename V>");
    emitHeader("V pycpp_dict_pop(std::map<std::string, V>& m, const char* key) {");
    emitHeader("    return pycpp_dict_pop(m, std::string(key));");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename V>");
    emitHeader(
        "V pycpp_dict_pop(std::map<std::string, V>& m, const char* key, const V& defaultValue) {");
    emitHeader("    return pycpp_dict_pop(m, std::string(key), defaultValue);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T>");
    emitHeader("void pycpp_list_extend(std::vector<T>& target, const std::vector<T>& other) {");
    emitHeader("    target.insert(target.end(), other.begin(), other.end());");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T>");
    emitHeader("T pycpp_list_pop(std::vector<T>& v) {");
    emitHeader("    if (v.empty()) throw std::runtime_error(\"pop from empty list\");");
    emitHeader("    T value = v.back();");
    emitHeader("    v.pop_back();");
    emitHeader("    return value;");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T>");
    emitHeader("T pycpp_list_pop(std::vector<T>& v, int index) {");
    emitHeader("    if (v.empty()) throw std::runtime_error(\"pop from empty list\");");
    emitHeader("    int n = static_cast<int>(v.size());");
    emitHeader("    if (index < 0) index += n;");
    emitHeader(
        "    if (index < 0 || index >= n) throw std::runtime_error(\"pop index out of range\");");
    emitHeader("    T value = v[static_cast<size_t>(index)];");
    emitHeader("    v.erase(v.begin() + index);");
    emitHeader("    return value;");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T>");
    emitHeader("void pycpp_list_remove(std::vector<T>& v, const T& value) {");
    emitHeader("    auto it = std::find(v.begin(), v.end(), value);");
    emitHeader(
        "    if (it == v.end()) throw std::runtime_error(\"list.remove(x): x not in list\");");
    emitHeader("    v.erase(it);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T>");
    emitHeader("int pycpp_list_index(const std::vector<T>& v, const T& value) {");
    emitHeader("    auto it = std::find(v.begin(), v.end(), value);");
    emitHeader(
        "    if (it == v.end()) throw std::runtime_error(\"list.index(x): x not in list\");");
    emitHeader("    return static_cast<int>(std::distance(v.begin(), it));");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T>");
    emitHeader("int pycpp_list_count(const std::vector<T>& v, const T& value) {");
    emitHeader("    return static_cast<int>(std::count(v.begin(), v.end(), value));");
    emitHeader("}");
    emitHeader("");
    emitHeader("template<typename T>");
    emitHeader("std::vector<T> pycpp_list_copy(const std::vector<T>& v) {");
    emitHeader("    return v;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline double pycpp_round_value(double value, int ndigits) {");
    emitHeader("    double scale = std::pow(10.0, ndigits);");
    emitHeader("    return std::round(value * scale) / scale;");
    emitHeader("}");
    emitHeader("");
    emitHeader("std::string pycpp_reversed_string(const std::string& s) {");
    emitHeader("    std::string out = s;");
    emitHeader("    std::reverse(out.begin(), out.end());");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("class PycppFile {");
    emitHeader("public:");
    emitHeader("    std::fstream stream;");
    emitHeader("    std::string path;");
    emitHeader("    bool canRead;");
    emitHeader("    bool canWrite;");
    emitHeader("    bool closed;");
    emitHeader("    PycppFile(const std::string& path, const std::string& mode = \"r\") {");
    emitHeader("        this->path = path;");
    emitHeader("        std::ios::openmode openMode = std::ios::in;");
    emitHeader("        canRead = false;");
    emitHeader("        canWrite = false;");
    emitHeader("        closed = false;");
    emitHeader("        if (mode == \"r\") {");
    emitHeader("            openMode = std::ios::in;");
    emitHeader("            canRead = true;");
    emitHeader("        } else if (mode == \"w\") {");
    emitHeader("            openMode = std::ios::out | std::ios::trunc;");
    emitHeader("            canWrite = true;");
    emitHeader("        } else if (mode == \"a\") {");
    emitHeader("            openMode = std::ios::out | std::ios::app;");
    emitHeader("            canWrite = true;");
    emitHeader("        } else if (mode == \"x\") {");
    emitHeader("            std::ifstream existing(path);");
    emitHeader("            if (existing.good()) throw std::runtime_error(\"File exists\");");
    emitHeader("            openMode = std::ios::out | std::ios::trunc;");
    emitHeader("            canWrite = true;");
    emitHeader("        } else if (mode == \"r+\") {");
    emitHeader("            openMode = std::ios::in | std::ios::out;");
    emitHeader("            canRead = true;");
    emitHeader("            canWrite = true;");
    emitHeader("        } else if (mode == \"w+\") {");
    emitHeader("            openMode = std::ios::in | std::ios::out | std::ios::trunc;");
    emitHeader("            canRead = true;");
    emitHeader("            canWrite = true;");
    emitHeader("        } else if (mode == \"a+\") {");
    emitHeader("            openMode = std::ios::in | std::ios::out | std::ios::app;");
    emitHeader("            canRead = true;");
    emitHeader("            canWrite = true;");
    emitHeader("        } else if (mode == \"x+\") {");
    emitHeader("            std::ifstream existing(path);");
    emitHeader("            if (existing.good()) throw std::runtime_error(\"File exists\");");
    emitHeader("            openMode = std::ios::in | std::ios::out | std::ios::trunc;");
    emitHeader("            canRead = true;");
    emitHeader("            canWrite = true;");
    emitHeader("        } else {");
    emitHeader("            throw std::runtime_error(\"open() mode must be 'r', 'w', 'a', 'x', "
               "'r+', 'w+', 'a+', or 'x+'\");");
    emitHeader("        }");
    emitHeader("        stream.open(path, openMode);");
    emitHeader("        if (!stream.is_open()) {");
    emitHeader("            throw std::runtime_error(\"Failed to open file\");");
    emitHeader("        }");
    emitHeader("    }");
    emitHeader("    void ensure_open() const {");
    emitHeader("        if (closed || !stream.is_open()) throw std::runtime_error(\"I/O operation "
               "on closed file\");");
    emitHeader("    }");
    emitHeader("    void prepare_for_read() {");
    emitHeader("        ensure_open();");
    emitHeader("        if (!canRead) throw std::runtime_error(\"File not open for reading\");");
    emitHeader("        if (canWrite) stream.flush();");
    emitHeader("    }");
    emitHeader("    void prepare_for_write() {");
    emitHeader("        ensure_open();");
    emitHeader("        if (!canWrite) throw std::runtime_error(\"File not open for writing\");");
    emitHeader("    }");
    emitHeader("    PycppFile& __enter__() { return *this; }");
    emitHeader("    void __exit__() { close(); }");
    emitHeader("    std::string read(int size = -1) {");
    emitHeader("        prepare_for_read();");
    emitHeader("        if (size == 0) return \"\";");
    emitHeader("        if (size > 0) {");
    emitHeader("            std::string out(static_cast<size_t>(size), '\\0');");
    emitHeader("            stream.read(&out[0], static_cast<std::streamsize>(size));");
    emitHeader("            out.resize(static_cast<size_t>(stream.gcount()));");
    emitHeader("            return out;");
    emitHeader("        }");
    emitHeader("        std::ostringstream oss;");
    emitHeader("        oss << stream.rdbuf();");
    emitHeader("        return oss.str();");
    emitHeader("    }");
    emitHeader("    std::string readline(int size = -1) {");
    emitHeader("        prepare_for_read();");
    emitHeader("        if (size == 0) return \"\";");
    emitHeader("        std::string line;");
    emitHeader("        char ch = 0;");
    emitHeader(
        "        while ((size < 0 || static_cast<int>(line.size()) < size) && stream.get(ch)) {");
    emitHeader("            line.push_back(ch);");
    emitHeader("            if (ch == '\\n') break;");
    emitHeader("        }");
    emitHeader("        return line;");
    emitHeader("    }");
    emitHeader("    std::vector<std::string> readlines() {");
    emitHeader("        prepare_for_read();");
    emitHeader("        std::vector<std::string> lines;");
    emitHeader("        while (true) {");
    emitHeader("            std::string line = readline();");
    emitHeader("            if (line.empty()) break;");
    emitHeader("            lines.push_back(line);");
    emitHeader("        }");
    emitHeader("        return lines;");
    emitHeader("    }");
    emitHeader("    int truncate(int size = -1) {");
    emitHeader("        ensure_open();");
    emitHeader("        if (!canWrite) throw std::runtime_error(\"File not open for writing\");");
    emitHeader("        if (canWrite) stream.flush();");
    emitHeader("        stream.clear();");
    emitHeader("        int targetSize = size;");
    emitHeader("        if (targetSize < 0) {");
    emitHeader("            if (canRead) {");
    emitHeader("                std::streampos pos = stream.tellg();");
    emitHeader("                if (pos == static_cast<std::streampos>(-1)) pos = stream.tellp();");
    emitHeader("                if (pos == static_cast<std::streampos>(-1)) throw "
               "std::runtime_error(\"Unable to determine file position\");");
    emitHeader("                targetSize = static_cast<int>(pos);");
    emitHeader("            } else {");
    emitHeader("                std::streampos pos = stream.tellp();");
    emitHeader("                if (pos == static_cast<std::streampos>(-1)) throw "
               "std::runtime_error(\"Unable to determine file position\");");
    emitHeader("                targetSize = static_cast<int>(pos);");
    emitHeader("            }");
    emitHeader("        }");
    emitHeader("        if (targetSize < 0) targetSize = 0;");
    emitHeader(
        "        std::filesystem::resize_file(path, static_cast<std::uintmax_t>(targetSize));");
    emitHeader("        if (canRead) stream.seekg(0, std::ios::cur);");
    emitHeader("        if (canWrite) stream.seekp(0, std::ios::cur);");
    emitHeader("        return targetSize;");
    emitHeader("    }");
    emitHeader("    bool readable() const {");
    emitHeader("        ensure_open();");
    emitHeader("        return canRead;");
    emitHeader("    }");
    emitHeader("    bool writable() const {");
    emitHeader("        ensure_open();");
    emitHeader("        return canWrite;");
    emitHeader("    }");
    emitHeader("    bool seekable() const {");
    emitHeader("        ensure_open();");
    emitHeader("        return true;");
    emitHeader("    }");
    emitHeader("    void write(const std::string& s) {");
    emitHeader("        prepare_for_write();");
    emitHeader("        stream << s;");
    emitHeader("    }");
    emitHeader("    void writelines(const std::vector<std::string>& lines) {");
    emitHeader("        prepare_for_write();");
    emitHeader("        for (const auto& line : lines) stream << line;");
    emitHeader("    }");
    emitHeader("    void flush() {");
    emitHeader("        prepare_for_write();");
    emitHeader("        stream.flush();");
    emitHeader("    }");
    emitHeader("    void seek(int offset, int whence = 0) {");
    emitHeader("        ensure_open();");
    emitHeader("        if (canWrite) stream.flush();");
    emitHeader("        stream.clear();");
    emitHeader("        std::ios::seekdir dir = std::ios::beg;");
    emitHeader("        if (whence == 0) dir = std::ios::beg;");
    emitHeader("        else if (whence == 1) dir = std::ios::cur;");
    emitHeader("        else if (whence == 2) dir = std::ios::end;");
    emitHeader("        else throw std::runtime_error(\"seek() whence must be 0, 1, or 2\");");
    emitHeader("        if (canRead) stream.seekg(static_cast<std::streamoff>(offset), dir);");
    emitHeader("        if (canWrite) stream.seekp(static_cast<std::streamoff>(offset), dir);");
    emitHeader("        if (stream.fail()) throw std::runtime_error(\"seek() failed\");");
    emitHeader("    }");
    emitHeader("    int tell() {");
    emitHeader("        ensure_open();");
    emitHeader("        if (canWrite) stream.flush();");
    emitHeader("        stream.clear();");
    emitHeader("        if (canRead) {");
    emitHeader("            std::streampos pos = stream.tellg();");
    emitHeader(
        "            if (pos != static_cast<std::streampos>(-1)) return static_cast<int>(pos);");
    emitHeader("        }");
    emitHeader("        if (canWrite) {");
    emitHeader("            std::streampos pos = stream.tellp();");
    emitHeader(
        "            if (pos != static_cast<std::streampos>(-1)) return static_cast<int>(pos);");
    emitHeader("        }");
    emitHeader("        throw std::runtime_error(\"Unable to determine file position\");");
    emitHeader("    }");
    emitHeader("    void close() {");
    emitHeader("        if (stream.is_open()) stream.close();");
    emitHeader("        closed = true;");
    emitHeader("    }");
    emitHeader("};");
    emitHeader("");
    emitHeader(
        "inline PycppFile pycpp_open(const std::string& path, const std::string& mode = \"r\") {");
    emitHeader("    return PycppFile(path, mode);");
    emitHeader("}");
    emitHeader("");
    emitHeader(
        "inline std::vector<std::string> pycpp_os_listdir(const std::string& path = \".\") {");
    emitHeader("    std::vector<std::string> out;");
    emitHeader("    std::filesystem::path p(path);");
    emitHeader("    if (!std::filesystem::exists(p)) throw std::runtime_error(\"No such file or "
               "directory\");");
    emitHeader("    if (!std::filesystem::is_directory(p)) throw std::runtime_error(\"Not a "
               "directory\");");
    emitHeader("    for (const auto& entry : std::filesystem::directory_iterator(p)) {");
    emitHeader("        out.push_back(entry.path().filename().string());");
    emitHeader("    }");
    emitHeader("    std::sort(out.begin(), out.end());");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline void pycpp_os_makedirs(const std::string& path, bool exist_ok = false) {");
    emitHeader("    std::filesystem::path p(path);");
    emitHeader("    if (std::filesystem::exists(p)) {");
    emitHeader("        if (!exist_ok) throw std::runtime_error(\"File exists\");");
    emitHeader("        return;");
    emitHeader("    }");
    emitHeader("    std::filesystem::create_directories(p);");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline void pycpp_os_remove(const std::string& path) {");
    emitHeader("    if (!std::filesystem::remove(std::filesystem::path(path))) {");
    emitHeader("        throw std::runtime_error(\"No such file or directory\");");
    emitHeader("    }");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline void pycpp_os_rename(const std::string& src, const std::string& dst) {");
    emitHeader(
        "    std::filesystem::rename(std::filesystem::path(src), std::filesystem::path(dst));");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::map<std::string, int> pycpp_os_stat(const std::string& path) {");
    emitHeader("    std::filesystem::path p(path);");
    emitHeader("    if (!std::filesystem::exists(p)) throw std::runtime_error(\"No such file or "
               "directory\");");
    emitHeader("    std::map<std::string, int> out;");
    emitHeader("    out[\"is_file\"] = std::filesystem::is_regular_file(p) ? 1 : 0;");
    emitHeader("    out[\"is_dir\"] = std::filesystem::is_directory(p) ? 1 : 0;");
    emitHeader("    out[\"size\"] = std::filesystem::is_regular_file(p) ? "
               "static_cast<int>(std::filesystem::file_size(p)) : 0;");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::map<std::string, std::string> pycpp_os_environ() {");
    emitHeader("    std::map<std::string, std::string> out;");
    emitHeader("#ifdef _WIN32");
    emitHeader("    extern char** _environ;");
    emitHeader("    char** env = _environ;");
    emitHeader("#else");
    emitHeader("    extern char** environ;");
    emitHeader("    char** env = environ;");
    emitHeader("#endif");
    emitHeader("    if (!env) return out;");
    emitHeader("    for (char** e = env; *e != nullptr; ++e) {");
    emitHeader("        std::string kv(*e);");
    emitHeader("        size_t pos = kv.find('=');");
    emitHeader("        if (pos == std::string::npos) continue;");
    emitHeader("        out[kv.substr(0, pos)] = kv.substr(pos + 1);");
    emitHeader("    }");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::string pycpp_os_getcwd() {");
    emitHeader("    return std::filesystem::current_path().string();");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline void pycpp_os_chdir(const std::string& path) {");
    emitHeader("    std::filesystem::current_path(std::filesystem::path(path));");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::string pycpp_path_join(const std::vector<std::string>& parts) {");
    emitHeader("    if (parts.empty()) throw std::runtime_error(\"path.join() expects at least 1 "
               "argument\");");
    emitHeader("    std::filesystem::path out(parts[0]);");
    emitHeader("    for (size_t i = 1; i < parts.size(); ++i) {");
    emitHeader("        out /= std::filesystem::path(parts[i]);");
    emitHeader("    }");
    emitHeader("    return out.make_preferred().string();");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::string pycpp_path_dirname(const std::string& p) {");
    emitHeader("    return std::filesystem::path(p).parent_path().string();");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::string pycpp_path_basename(const std::string& p) {");
    emitHeader("    return std::filesystem::path(p).filename().string();");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::string pycpp_path_abspath(const std::string& p) {");
    emitHeader("    return std::filesystem::absolute(std::filesystem::path(p)).string();");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::string pycpp_path_normpath(const std::string& p) {");
    emitHeader("    return std::filesystem::path(p).lexically_normal().string();");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline bool pycpp_path_exists(const std::string& p) {");
    emitHeader("    return std::filesystem::exists(std::filesystem::path(p));");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline bool pycpp_path_isfile(const std::string& p) {");
    emitHeader("    return std::filesystem::is_regular_file(std::filesystem::path(p));");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline bool pycpp_path_isdir(const std::string& p) {");
    emitHeader("    return std::filesystem::is_directory(std::filesystem::path(p));");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::string pycpp_path_realpath(const std::string& p) {");
    emitHeader("    return std::filesystem::weakly_canonical(std::filesystem::path(p)).string();");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::string pycpp_path_relpath(const std::string& p, const std::string& "
               "start = \"\") {");
    emitHeader(
        "    std::filesystem::path target = std::filesystem::absolute(std::filesystem::path(p));");
    emitHeader("    std::filesystem::path base = start.empty() ? std::filesystem::current_path() : "
               "std::filesystem::absolute(std::filesystem::path(start));");
    emitHeader("    return std::filesystem::relative(target, base).string();");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline bool pycpp_path_isabs(const std::string& p) {");
    emitHeader("    return std::filesystem::path(p).is_absolute();");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::vector<std::string> pycpp_path_split(const std::string& p) {");
    emitHeader("    std::filesystem::path pp(p);");
    emitHeader(
        "    return std::vector<std::string>{pp.parent_path().string(), pp.filename().string()};");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::vector<std::string> pycpp_path_splitext(const std::string& p) {");
    emitHeader("    std::filesystem::path pp(p);");
    emitHeader(
        "    std::string ext = pp.has_extension() ? pp.extension().string() : std::string();");
    emitHeader("    std::string root = pp.has_extension() ? pp.replace_extension(\"\").string() : "
               "pp.string();");
    emitHeader("    return std::vector<std::string>{root, ext};");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::string pycpp_json_escape(const std::string& s) {");
    emitHeader("    std::string out;");
    emitHeader("    out.reserve(s.size());");
    emitHeader("    for (char c : s) {");
    emitHeader("        if (c == '\\\\' || c == '\"') out.push_back('\\\\');");
    emitHeader("        out.push_back(c);");
    emitHeader("    }");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::string pycpp_json_value_to_json(const std::string& v) {");
    emitHeader("    return std::string(\"\\\"\") + pycpp_json_escape(v) + \"\\\"\";");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::string pycpp_json_value_to_json(bool v) {");
    emitHeader("    return v ? \"true\" : \"false\";");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <typename T>");
    emitHeader("inline std::string pycpp_json_value_to_json(const T& v) {");
    emitHeader("    std::ostringstream oss;");
    emitHeader("    oss << v;");
    emitHeader("    return oss.str();");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <typename V>");
    emitHeader("inline std::string pycpp_json_dumps_map(const std::map<std::string, V>& m) {");
    emitHeader("    std::ostringstream oss;");
    emitHeader("    oss << '{';");
    emitHeader("    bool first = true;");
    emitHeader("    for (const auto& kv : m) {");
    emitHeader("        if (!first) oss << ',';");
    emitHeader("        first = false;");
    emitHeader("        oss << '\"' << pycpp_json_escape(kv.first) << '\"' << ':' << "
               "pycpp_json_value_to_json(kv.second);");
    emitHeader("    }");
    emitHeader("    oss << '}';");
    emitHeader("    return oss.str();");
    emitHeader("}");
    emitHeader("");
    emitHeader(
        "inline std::map<std::string, std::string> pycpp_json_loads_map(const std::string& s) {");
    emitHeader("    std::map<std::string, std::string> out;");
    emitHeader("    size_t i = 0;");
    emitHeader("    auto skipWs = [&]() { while (i < s.size() && std::isspace(static_cast<unsigned "
               "char>(s[i]))) ++i; }; ");
    emitHeader("    auto parseQuoted = [&]() -> std::string {");
    emitHeader("        if (i >= s.size() || s[i] != '\"') throw std::runtime_error(\"Invalid JSON "
               "string\");");
    emitHeader("        ++i;");
    emitHeader("        std::string v;");
    emitHeader("        while (i < s.size()) {");
    emitHeader("            char c = s[i++];");
    emitHeader("            if (c == '\\\\') {");
    emitHeader(
        "                if (i >= s.size()) throw std::runtime_error(\"Invalid JSON escape\");");
    emitHeader("                v.push_back(s[i++]);");
    emitHeader("            } else if (c == '\"') {");
    emitHeader("                return v;");
    emitHeader("            } else {");
    emitHeader("                v.push_back(c);");
    emitHeader("            }");
    emitHeader("        }");
    emitHeader("        throw std::runtime_error(\"Unterminated JSON string\");");
    emitHeader("    }; ");
    emitHeader("    auto parseBareToken = [&]() -> std::string {");
    emitHeader("        size_t start = i;");
    emitHeader("        while (i < s.size() && s[i] != ',' && s[i] != '}') ++i;");
    emitHeader("        size_t end = i;");
    emitHeader("        while (end > start && std::isspace(static_cast<unsigned char>(s[end - "
               "1]))) --end;");
    emitHeader("        if (end <= start) throw std::runtime_error(\"Invalid JSON value\");");
    emitHeader("        return s.substr(start, end - start);");
    emitHeader("    }; ");
    emitHeader("    auto parseBracketToken = [&](char openCh, char closeCh) -> std::string {");
    emitHeader("        size_t start = i;");
    emitHeader("        int depth = 0;");
    emitHeader("        while (i < s.size()) {");
    emitHeader("            char c = s[i++];");
    emitHeader("            if (c == '\\\"') {");
    emitHeader("                while (i < s.size()) {");
    emitHeader("                    char q = s[i++];");
    emitHeader("                    if (q == '\\\\') {");
    emitHeader("                        if (i >= s.size()) throw std::runtime_error(\"Invalid JSON "
               "escape\");");
    emitHeader("                        ++i;");
    emitHeader("                    } else if (q == '\\\"') {");
    emitHeader("                        break;");
    emitHeader("                    }");
    emitHeader("                }");
    emitHeader("                continue;");
    emitHeader("            }");
    emitHeader("            if (c == openCh) ++depth;");
    emitHeader("            if (c == closeCh) {");
    emitHeader("                --depth;");
    emitHeader("                if (depth == 0) {");
    emitHeader("                    return s.substr(start, i - start);");
    emitHeader("                }");
    emitHeader("            }");
    emitHeader("        }");
    emitHeader("        throw std::runtime_error(\"Unterminated JSON container value\");");
    emitHeader("    }; ");
    emitHeader("    skipWs();");
    emitHeader("    if (i >= s.size() || s[i] != '{') throw std::runtime_error(\"JSON object must "
               "start with '{'\");");
    emitHeader("    ++i; skipWs();");
    emitHeader("    if (i < s.size() && s[i] == '}') return out;");
    emitHeader("    while (i < s.size()) {");
    emitHeader("        skipWs();");
    emitHeader("        std::string key = parseQuoted();");
    emitHeader("        skipWs();");
    emitHeader("        if (i >= s.size() || s[i] != ':') throw std::runtime_error(\"Expected ':' "
               "in JSON object\");");
    emitHeader("        ++i; skipWs();");
    emitHeader("        std::string value;");
    emitHeader("        if (i < s.size() && s[i] == '\"') {");
    emitHeader("            value = parseQuoted();");
    emitHeader("        } else if (i < s.size() && s[i] == '[') {");
    emitHeader("            value = parseBracketToken('[', ']');");
    emitHeader("        } else if (i < s.size() && s[i] == '{') {");
    emitHeader("            value = parseBracketToken('{', '}');");
    emitHeader("        } else {");
    emitHeader("            value = parseBareToken();");
    emitHeader("        }");
    emitHeader("        out[key] = value;");
    emitHeader("        skipWs();");
    emitHeader("        if (i < s.size() && s[i] == ',') { ++i; continue; }");
    emitHeader("        if (i < s.size() && s[i] == '}') return out;");
    emitHeader("        throw std::runtime_error(\"Expected ',' or '}' in JSON object\");");
    emitHeader("    }");
    emitHeader("    throw std::runtime_error(\"Unterminated JSON object\");");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <typename T>");
    emitHeader("inline T pycpp_json_parse_scalar(const std::string& token);");
    emitHeader("");
    emitHeader("template <>");
    emitHeader(
        "inline std::string pycpp_json_parse_scalar<std::string>(const std::string& token) {");
    emitHeader("    return token;");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <>");
    emitHeader("inline int pycpp_json_parse_scalar<int>(const std::string& token) {");
    emitHeader("    size_t idx = 0;");
    emitHeader("    int v = std::stoi(token, &idx);");
    emitHeader("    if (idx != token.size()) throw std::runtime_error(\"Invalid int in JSON\");");
    emitHeader("    return v;");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <>");
    emitHeader("inline float pycpp_json_parse_scalar<float>(const std::string& token) {");
    emitHeader("    size_t idx = 0;");
    emitHeader("    float v = std::stof(token, &idx);");
    emitHeader("    if (idx != token.size()) throw std::runtime_error(\"Invalid float in JSON\");");
    emitHeader("    return v;");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <>");
    emitHeader("inline bool pycpp_json_parse_scalar<bool>(const std::string& token) {");
    emitHeader("    if (token == \"true\") return true;");
    emitHeader("    if (token == \"false\") return false;");
    emitHeader("    throw std::runtime_error(\"Invalid bool in JSON\");");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <>");
    emitHeader("inline std::optional<int> pycpp_json_parse_scalar<std::optional<int>>(const "
               "std::string& token) {");
    emitHeader("    if (token == \"null\") return std::nullopt;");
    emitHeader("    return pycpp_json_parse_scalar<int>(token);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <>");
    emitHeader("inline std::optional<float> pycpp_json_parse_scalar<std::optional<float>>(const "
               "std::string& token) {");
    emitHeader("    if (token == \"null\") return std::nullopt;");
    emitHeader("    return pycpp_json_parse_scalar<float>(token);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <>");
    emitHeader("inline std::optional<bool> pycpp_json_parse_scalar<std::optional<bool>>(const "
               "std::string& token) {");
    emitHeader("    if (token == \"null\") return std::nullopt;");
    emitHeader("    return pycpp_json_parse_scalar<bool>(token);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <>");
    emitHeader("inline std::optional<std::string> "
               "pycpp_json_parse_scalar<std::optional<std::string>>(const std::string& token) {");
    emitHeader("    if (token == \"null\") return std::nullopt;");
    emitHeader("    return pycpp_json_parse_scalar<std::string>(token);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <typename ElemT>");
    emitHeader(
        "inline std::vector<ElemT> pycpp_json_parse_list_scalar(const std::string& token) {");
    emitHeader("    size_t i = 0;");
    emitHeader("    auto skipWs = [&]() { while (i < token.size() && "
               "std::isspace(static_cast<unsigned char>(token[i]))) ++i; }; ");
    emitHeader("    auto parseQuoted = [&]() -> std::string {");
    emitHeader("        if (i >= token.size() || token[i] != '\\\"') throw "
               "std::runtime_error(\"Invalid JSON string in array\");");
    emitHeader("        ++i;");
    emitHeader("        std::string v;");
    emitHeader("        while (i < token.size()) {");
    emitHeader("            char c = token[i++];");
    emitHeader("            if (c == '\\\\') {");
    emitHeader("                if (i >= token.size()) throw std::runtime_error(\"Invalid JSON "
               "escape in array\");");
    emitHeader("                v.push_back(token[i++]);");
    emitHeader("            } else if (c == '\\\"') {");
    emitHeader("                return v;");
    emitHeader("            } else {");
    emitHeader("                v.push_back(c);");
    emitHeader("            }");
    emitHeader("        }");
    emitHeader("        throw std::runtime_error(\"Unterminated JSON string in array\");");
    emitHeader("    }; ");
    emitHeader("    auto parseBare = [&]() -> std::string {");
    emitHeader("        size_t start = i;");
    emitHeader("        while (i < token.size() && token[i] != ',' && token[i] != ']') ++i;");
    emitHeader("        size_t end = i;");
    emitHeader("        while (end > start && std::isspace(static_cast<unsigned char>(token[end - "
               "1]))) --end;");
    emitHeader("        if (end <= start) throw std::runtime_error(\"Invalid JSON array value\");");
    emitHeader("        return token.substr(start, end - start);");
    emitHeader("    }; ");
    emitHeader("    std::vector<ElemT> out;");
    emitHeader("    skipWs();");
    emitHeader("    if (i >= token.size() || token[i] != '[') throw std::runtime_error(\"JSON "
               "array must start with '['\");");
    emitHeader("    ++i; skipWs();");
    emitHeader("    if (i < token.size() && token[i] == ']') return out;");
    emitHeader("    while (i < token.size()) {");
    emitHeader("        skipWs();");
    emitHeader("        std::string elem = (i < token.size() && token[i] == '\\\"') ? "
               "parseQuoted() : parseBare();");
    emitHeader("        out.push_back(pycpp_json_parse_scalar<ElemT>(elem));");
    emitHeader("        skipWs();");
    emitHeader("        if (i < token.size() && token[i] == ',') { ++i; continue; }");
    emitHeader("        if (i < token.size() && token[i] == ']') { ++i; break; }");
    emitHeader("        throw std::runtime_error(\"Expected ',' or ']' in JSON array\");");
    emitHeader("    }");
    emitHeader("    skipWs();");
    emitHeader("    if (i != token.size()) throw std::runtime_error(\"Invalid trailing data in "
               "JSON array\");");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <>");
    emitHeader("inline std::vector<int> pycpp_json_parse_scalar<std::vector<int>>(const "
               "std::string& token) {");
    emitHeader("    return pycpp_json_parse_list_scalar<int>(token);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <>");
    emitHeader("inline std::vector<float> pycpp_json_parse_scalar<std::vector<float>>(const "
               "std::string& token) {");
    emitHeader("    return pycpp_json_parse_list_scalar<float>(token);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <>");
    emitHeader("inline std::vector<bool> pycpp_json_parse_scalar<std::vector<bool>>(const "
               "std::string& token) {");
    emitHeader("    return pycpp_json_parse_list_scalar<bool>(token);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <>");
    emitHeader("inline std::vector<std::string> "
               "pycpp_json_parse_scalar<std::vector<std::string>>(const std::string& token) {");
    emitHeader("    return pycpp_json_parse_list_scalar<std::string>(token);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <>");
    emitHeader(
        "inline std::optional<std::vector<int>> "
        "pycpp_json_parse_scalar<std::optional<std::vector<int>>>(const std::string& token) {");
    emitHeader("    if (token == \"null\") return std::nullopt;");
    emitHeader("    return pycpp_json_parse_scalar<std::vector<int>>(token);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <>");
    emitHeader(
        "inline std::optional<std::vector<float>> "
        "pycpp_json_parse_scalar<std::optional<std::vector<float>>>(const std::string& token) {");
    emitHeader("    if (token == \"null\") return std::nullopt;");
    emitHeader("    return pycpp_json_parse_scalar<std::vector<float>>(token);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <>");
    emitHeader(
        "inline std::optional<std::vector<bool>> "
        "pycpp_json_parse_scalar<std::optional<std::vector<bool>>>(const std::string& token) {");
    emitHeader("    if (token == \"null\") return std::nullopt;");
    emitHeader("    return pycpp_json_parse_scalar<std::vector<bool>>(token);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <>");
    emitHeader("inline std::optional<std::vector<std::string>> "
               "pycpp_json_parse_scalar<std::optional<std::vector<std::string>>>(const "
               "std::string& token) {");
    emitHeader("    if (token == \"null\") return std::nullopt;");
    emitHeader("    return pycpp_json_parse_scalar<std::vector<std::string>>(token);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <typename T>");
    emitHeader(
        "inline std::map<std::string, T> pycpp_json_loads_map_typed(const std::string& s) {");
    emitHeader("    auto raw = pycpp_json_loads_map(s);");
    emitHeader("    std::map<std::string, T> out;");
    emitHeader("    for (const auto& kv : raw) {");
    emitHeader("        out[kv.first] = pycpp_json_parse_scalar<T>(kv.second);");
    emitHeader("    }");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline uint32_t pycpp_re_translate_flags(int flags) {");
    emitHeader("    uint32_t options = 0;");
    emitHeader("    bool asciiOnly = (flags & 256) != 0;");
    emitHeader("    bool unicodeMode = (flags & 512) != 0;");
    emitHeader("    if (flags & 2) options |= PCRE2_CASELESS;");
    emitHeader("    if (flags & 8) options |= PCRE2_MULTILINE;");
    emitHeader("    if (flags & 16) options |= PCRE2_DOTALL;");
    emitHeader("    if (flags & 32) options |= PCRE2_EXTENDED;");
    emitHeader("    if (unicodeMode && !asciiOnly) options |= (PCRE2_UTF | PCRE2_UCP);");
    emitHeader("    return options;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline pcre2_code* pycpp_re_compile(const std::string& pattern, int flags = 0) {");
    emitHeader("    int errorCode = 0;");
    emitHeader("    PCRE2_SIZE errorOffset = 0;");
    emitHeader("    pcre2_code* code = pcre2_compile(");
    emitHeader("        reinterpret_cast<PCRE2_SPTR>(pattern.c_str()),");
    emitHeader("        pattern.size(),");
    emitHeader("        pycpp_re_translate_flags(flags),");
    emitHeader("        &errorCode,");
    emitHeader("        &errorOffset,");
    emitHeader("        nullptr");
    emitHeader("    );");
    emitHeader("    if (!code) {");
    emitHeader("        throw std::runtime_error(\"Invalid regex pattern at offset \" + "
               "std::to_string(static_cast<size_t>(errorOffset))); ");
    emitHeader("    }");
    emitHeader("    return code;");
    emitHeader("}");
    emitHeader("");
    emitHeader("static const int pycpp_re_I = 2;");
    emitHeader("static const int pycpp_re_M = 8;");
    emitHeader("static const int pycpp_re_S = 16;");
    emitHeader("static const int pycpp_re_X = 32;");
    emitHeader("static const int pycpp_re_A = 256;");
    emitHeader("static const int pycpp_re_U = 512;");
    emitHeader("");
    emitHeader("inline bool pycpp_re_match_common(const std::string& pattern, const std::string& "
               "text, bool requireStart, bool requireEnd) {");
    emitHeader("    pcre2_code* re = pycpp_re_compile(pattern);");
    emitHeader(
        "    pcre2_match_data* matchData = pcre2_match_data_create_from_pattern(re, nullptr);");
    emitHeader("    int rc = pcre2_match(");
    emitHeader("        re,");
    emitHeader("        reinterpret_cast<PCRE2_SPTR>(text.c_str()),");
    emitHeader("        text.size(),");
    emitHeader("        0,");
    emitHeader("        0,");
    emitHeader("        matchData,");
    emitHeader("        nullptr");
    emitHeader("    );");
    emitHeader("    if (rc < 0) {");
    emitHeader("        pcre2_match_data_free(matchData);");
    emitHeader("        pcre2_code_free(re);");
    emitHeader("        if (rc == PCRE2_ERROR_NOMATCH) return false;");
    emitHeader("        throw std::runtime_error(\"Regex match error\");");
    emitHeader("    }");
    emitHeader("    PCRE2_SIZE* ovector = pcre2_get_ovector_pointer(matchData);");
    emitHeader("    bool ok = true;");
    emitHeader("    if (requireStart && ovector[0] != 0) ok = false;");
    emitHeader("    if (requireEnd && ovector[1] != text.size()) ok = false;");
    emitHeader("    pcre2_match_data_free(matchData);");
    emitHeader("    pcre2_code_free(re);");
    emitHeader("    return ok;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline bool pycpp_re_match(const std::string& pattern, const std::string& text) {");
    emitHeader("    return pycpp_re_match_common(pattern, text, true, false);");
    emitHeader("}");
    emitHeader("");
    emitHeader(
        "inline bool pycpp_re_search(const std::string& pattern, const std::string& text) {");
    emitHeader("    return pycpp_re_match_common(pattern, text, false, false);");
    emitHeader("}");
    emitHeader("");
    emitHeader(
        "inline bool pycpp_re_fullmatch(const std::string& pattern, const std::string& text) {");
    emitHeader("    return pycpp_re_match_common(pattern, text, true, true);");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::pair<size_t, size_t> pycpp_re_normalize_bounds(const std::string& "
               "text, int pos, int endpos) {");
    emitHeader("    size_t n = text.size();");
    emitHeader("    long long start = pos < 0 ? 0 : static_cast<long long>(pos);");
    emitHeader("    if (start > static_cast<long long>(n)) start = static_cast<long long>(n);");
    emitHeader("    long long stop = endpos < 0 ? static_cast<long long>(n) : static_cast<long "
               "long>(endpos);");
    emitHeader("    if (stop < 0) stop = 0;");
    emitHeader("    if (stop > static_cast<long long>(n)) stop = static_cast<long long>(n);");
    emitHeader("    if (stop < start) stop = start;");
    emitHeader("    return {static_cast<size_t>(start), static_cast<size_t>(stop)};");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline bool pycpp_re_match_ex(const std::string& pattern, const std::string& text, "
               "int pos, int endpos) {");
    emitHeader("    auto bounds = pycpp_re_normalize_bounds(text, pos, endpos);");
    emitHeader("    return pycpp_re_match(pattern, text.substr(bounds.first, bounds.second - "
               "bounds.first));");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline bool pycpp_re_search_ex(const std::string& pattern, const std::string& "
               "text, int pos, int endpos) {");
    emitHeader("    auto bounds = pycpp_re_normalize_bounds(text, pos, endpos);");
    emitHeader("    return pycpp_re_search(pattern, text.substr(bounds.first, bounds.second - "
               "bounds.first));");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline bool pycpp_re_fullmatch_ex(const std::string& pattern, const std::string& "
               "text, int pos, int endpos) {");
    emitHeader("    auto bounds = pycpp_re_normalize_bounds(text, pos, endpos);");
    emitHeader("    return pycpp_re_fullmatch(pattern, text.substr(bounds.first, bounds.second - "
               "bounds.first));");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::vector<std::string> pycpp_re_findall(const std::string& pattern, const "
               "std::string& text, int flags = 0) {");
    emitHeader("    std::vector<std::string> out;");
    emitHeader("    pcre2_code* re = pycpp_re_compile(pattern, flags);");
    emitHeader(
        "    pcre2_match_data* matchData = pcre2_match_data_create_from_pattern(re, nullptr);");
    emitHeader("    PCRE2_SIZE offset = 0;");
    emitHeader("    while (offset <= text.size()) {");
    emitHeader("        int rc = pcre2_match(");
    emitHeader("            re,");
    emitHeader("            reinterpret_cast<PCRE2_SPTR>(text.c_str()),");
    emitHeader("            text.size(),");
    emitHeader("            offset,");
    emitHeader("            0,");
    emitHeader("            matchData,");
    emitHeader("            nullptr");
    emitHeader("        );");
    emitHeader("        if (rc == PCRE2_ERROR_NOMATCH) break;");
    emitHeader("        if (rc < 0) {");
    emitHeader("            pcre2_match_data_free(matchData);");
    emitHeader("            pcre2_code_free(re);");
    emitHeader("            throw std::runtime_error(\"Regex findall error\");");
    emitHeader("        }");
    emitHeader("        PCRE2_SIZE* ovector = pcre2_get_ovector_pointer(matchData);");
    emitHeader("        PCRE2_SIZE start = ovector[0];");
    emitHeader("        PCRE2_SIZE end = ovector[1];");
    emitHeader("        out.push_back(text.substr(static_cast<size_t>(start), "
               "static_cast<size_t>(end - start)));");
    emitHeader("        if (end == start) {");
    emitHeader("            ++offset;");
    emitHeader("        } else {");
    emitHeader("            offset = end;");
    emitHeader("        }");
    emitHeader("    }");
    emitHeader("    pcre2_match_data_free(matchData);");
    emitHeader("    pcre2_code_free(re);");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::vector<std::string> pycpp_re_findall_ex(const std::string& pattern, "
               "const std::string& text, int pos, int endpos, int flags = 0) {");
    emitHeader("    auto bounds = pycpp_re_normalize_bounds(text, pos, endpos);");
    emitHeader("    return pycpp_re_findall(pattern, text.substr(bounds.first, bounds.second - "
               "bounds.first), flags);");
    emitHeader("}");
    emitHeader("");
    emitHeader("template <typename AppendGroupByIndex, typename ResolveNamedGroup>");
    emitHeader("inline std::string pycpp_re_expand_template_common(const std::string& templ,");
    emitHeader("                                                   AppendGroupByIndex "
               "appendGroupByIndex,");
    emitHeader("                                                   ResolveNamedGroup "
               "resolveNamedGroup) {");
    emitHeader("    std::string out;");
    emitHeader("    for (size_t i = 0; i < templ.size(); ++i) {");
    emitHeader("        char c = templ[i];");
    emitHeader("        if (c != '\\\\' || i + 1 >= templ.size()) {");
    emitHeader("            out.push_back(c);");
    emitHeader("            continue;");
    emitHeader("        }");
    emitHeader("        char next = templ[++i];");
    emitHeader("        if (next == '\\\\') {");
    emitHeader("            out.push_back('\\\\');");
    emitHeader("            continue;");
    emitHeader("        }");
    emitHeader("        if (std::isdigit(static_cast<unsigned char>(next))) {");
    emitHeader("            int groupIndex = static_cast<int>(next - '0');");
    emitHeader("            while (i + 1 < templ.size() && std::isdigit(static_cast<unsigned "
               "char>(templ[i + 1]))) {");
    emitHeader(
        "                groupIndex = groupIndex * 10 + static_cast<int>(templ[++i] - '0');");
    emitHeader("            }");
    emitHeader("            appendGroupByIndex(groupIndex, out);");
    emitHeader("            continue;");
    emitHeader("        }");
    emitHeader("        if (next == 'g' && i + 1 < templ.size() && templ[i + 1] == '<') {");
    emitHeader("            i += 2;");
    emitHeader("            std::string key;");
    emitHeader("            while (i < templ.size() && templ[i] != '>') { key.push_back(templ[i]); "
               "++i; }");
    emitHeader("            if (i >= templ.size()) throw std::runtime_error(\"Invalid \\\\g<> "
               "reference in replacement\");");
    emitHeader("            if (key.empty()) throw std::runtime_error(\"Invalid \\\\g<> reference "
               "in replacement\");");
    emitHeader("            bool numeric = true;");
    emitHeader("            for (char kc : key) numeric = numeric && "
               "std::isdigit(static_cast<unsigned char>(kc));");
    emitHeader("            int groupIndex = numeric ? std::stoi(key) : resolveNamedGroup(key);");
    emitHeader("            appendGroupByIndex(groupIndex, out);");
    emitHeader("            continue;");
    emitHeader("        }");
    emitHeader("        out.push_back(next);");
    emitHeader("    }");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::string pycpp_re_expand_replacement(const std::string& repl, const "
               "std::string& text,");
    emitHeader("                                                pcre2_code* re,");
    emitHeader("                                                const PCRE2_SIZE* ovector, size_t "
               "pairCount) {");
    emitHeader("    auto appendGroupByIndex = [&](int groupIndex, std::string& out) {");
    emitHeader("        if (groupIndex < 0 || static_cast<size_t>(groupIndex) >= pairCount) {");
    emitHeader("            throw std::runtime_error(\"Invalid group reference in replacement\");");
    emitHeader("        }");
    emitHeader("        PCRE2_SIZE start = ovector[static_cast<size_t>(groupIndex) * 2];");
    emitHeader("        PCRE2_SIZE end = ovector[static_cast<size_t>(groupIndex) * 2 + 1];");
    emitHeader("        if (start != PCRE2_UNSET && end != PCRE2_UNSET) {");
    emitHeader("            out.append(text.substr(static_cast<size_t>(start), "
               "static_cast<size_t>(end - start)));");
    emitHeader("        }");
    emitHeader("    };");
    emitHeader("    auto resolveNamedGroup = [&](const std::string& key) -> int {");
    emitHeader("        int num = pcre2_substring_number_from_name(re, "
               "reinterpret_cast<PCRE2_SPTR>(key.c_str()));");
    emitHeader(
        "        if (num <= 0) throw std::runtime_error(\"Unknown named group in replacement\");");
    emitHeader("        return num;");
    emitHeader("    };");
    emitHeader(
        "    return pycpp_re_expand_template_common(repl, appendGroupByIndex, resolveNamedGroup);");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::string pycpp_re_sub_ex(const std::string& pattern, const std::string& "
               "repl, const std::string& text, int count, int flags = 0) {");
    emitHeader("    std::string out;");
    emitHeader("    pcre2_code* re = pycpp_re_compile(pattern, flags);");
    emitHeader(
        "    pcre2_match_data* matchData = pcre2_match_data_create_from_pattern(re, nullptr);");
    emitHeader("    PCRE2_SIZE offset = 0;");
    emitHeader("    PCRE2_SIZE last = 0;");
    emitHeader("    int replaced = 0;");
    emitHeader("    while (offset <= text.size()) {");
    emitHeader("        if (count > 0 && replaced >= count) break;");
    emitHeader("        int rc = pcre2_match(");
    emitHeader("            re,");
    emitHeader("            reinterpret_cast<PCRE2_SPTR>(text.c_str()),");
    emitHeader("            text.size(),");
    emitHeader("            offset,");
    emitHeader("            0,");
    emitHeader("            matchData,");
    emitHeader("            nullptr");
    emitHeader("        );");
    emitHeader("        if (rc == PCRE2_ERROR_NOMATCH) break;");
    emitHeader("        if (rc < 0) {");
    emitHeader("            pcre2_match_data_free(matchData);");
    emitHeader("            pcre2_code_free(re);");
    emitHeader("            throw std::runtime_error(\"Regex sub error\");");
    emitHeader("        }");
    emitHeader("        PCRE2_SIZE* ovector = pcre2_get_ovector_pointer(matchData);");
    emitHeader("        PCRE2_SIZE start = ovector[0];");
    emitHeader("        PCRE2_SIZE end = ovector[1];");
    emitHeader("        out.append(text.substr(static_cast<size_t>(last), "
               "static_cast<size_t>(start - last)));");
    emitHeader("        out.append(pycpp_re_expand_replacement(repl, text, re, ovector,");
    emitHeader("                                               "
               "static_cast<size_t>(pcre2_get_ovector_count(matchData))));");
    emitHeader("        ++replaced;");
    emitHeader("        last = end;");
    emitHeader("        if (end == start) {");
    emitHeader("            if (offset < text.size()) {");
    emitHeader("                out.push_back(text[static_cast<size_t>(offset)]);");
    emitHeader("                ++offset;");
    emitHeader("                last = offset;");
    emitHeader("            } else {");
    emitHeader("                break;");
    emitHeader("            }");
    emitHeader("        } else {");
    emitHeader("            offset = end;");
    emitHeader("        }");
    emitHeader("    }");
    emitHeader("    out.append(text.substr(static_cast<size_t>(last)));");
    emitHeader("    pcre2_match_data_free(matchData);");
    emitHeader("    pcre2_code_free(re);");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::string pycpp_re_sub(const std::string& pattern, const std::string& "
               "repl, const std::string& text) {");
    emitHeader("    return pycpp_re_sub_ex(pattern, repl, text, 0, 0);");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::vector<std::string> pycpp_re_split_ex(const std::string& pattern, "
               "const std::string& text, int maxsplit, int flags = 0) {");
    emitHeader("    std::vector<std::string> out;");
    emitHeader("    pcre2_code* re = pycpp_re_compile(pattern, flags);");
    emitHeader(
        "    pcre2_match_data* matchData = pcre2_match_data_create_from_pattern(re, nullptr);");
    emitHeader("    PCRE2_SIZE offset = 0;");
    emitHeader("    PCRE2_SIZE last = 0;");
    emitHeader("    int splits = 0;");
    emitHeader("    while (offset <= text.size()) {");
    emitHeader("        if (maxsplit > 0 && splits >= maxsplit) break;");
    emitHeader("        int rc = pcre2_match(");
    emitHeader("            re,");
    emitHeader("            reinterpret_cast<PCRE2_SPTR>(text.c_str()),");
    emitHeader("            text.size(),");
    emitHeader("            offset,");
    emitHeader("            0,");
    emitHeader("            matchData,");
    emitHeader("            nullptr");
    emitHeader("        );");
    emitHeader("        if (rc == PCRE2_ERROR_NOMATCH) break;");
    emitHeader("        if (rc < 0) {");
    emitHeader("            pcre2_match_data_free(matchData);");
    emitHeader("            pcre2_code_free(re);");
    emitHeader("            throw std::runtime_error(\"Regex split error\");");
    emitHeader("        }");
    emitHeader("        PCRE2_SIZE* ovector = pcre2_get_ovector_pointer(matchData);");
    emitHeader("        PCRE2_SIZE start = ovector[0];");
    emitHeader("        PCRE2_SIZE end = ovector[1];");
    emitHeader("        out.push_back(text.substr(static_cast<size_t>(last), "
               "static_cast<size_t>(start - last)));");
    emitHeader("        ++splits;");
    emitHeader("        last = end;");
    emitHeader("        if (end == start) {");
    emitHeader("            if (offset < text.size()) {");
    emitHeader("                ++offset;");
    emitHeader("            } else {");
    emitHeader("                break;");
    emitHeader("            }");
    emitHeader("        } else {");
    emitHeader("            offset = end;");
    emitHeader("        }");
    emitHeader("    }");
    emitHeader("    out.push_back(text.substr(static_cast<size_t>(last)));");
    emitHeader("    pcre2_match_data_free(matchData);");
    emitHeader("    pcre2_code_free(re);");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline std::vector<std::string> pycpp_re_split(const std::string& pattern, const "
               "std::string& text) {");
    emitHeader("    return pycpp_re_split_ex(pattern, text, 0, 0);");
    emitHeader("}");
    emitHeader("");

    emitHeader("inline std::string pycpp_re_escape(const std::string& s) {");
    emitHeader("    std::string out;");
    emitHeader("    out.reserve(s.size() * 2);");
    emitHeader("    for (char c : s) {");
    emitHeader("        unsigned char uc = static_cast<unsigned char>(c);");
    emitHeader("        if (std::isalnum(uc) || c == '_') {");
    emitHeader("            out.push_back(c);");
    emitHeader("        } else {");
    emitHeader("            out.push_back('\\\\');");
    emitHeader("            out.push_back(c);");
    emitHeader("        }");
    emitHeader("    }");
    emitHeader("    return out;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline void pycpp_re_purge() {");
    emitHeader("}");
    emitHeader("");
    emitHeader("struct pycpp_re_match_t {");
    emitHeader("    bool matched;");
    emitHeader("    std::string subject;");
    emitHeader("    std::vector<std::pair<int, int>> spans;");
    emitHeader("    std::map<std::string, int> groupIndexByName;");
    emitHeader("    std::string group(int index = 0) const {");
    emitHeader("        if (!matched) return \"\";");
    emitHeader("        if (index < 0 || static_cast<size_t>(index) >= spans.size()) throw "
               "std::runtime_error(\"Invalid group index\");");
    emitHeader("        int s = spans[static_cast<size_t>(index)].first;");
    emitHeader("        int e = spans[static_cast<size_t>(index)].second;");
    emitHeader("        if (s < 0 || e < 0 || e < s) return \"\";");
    emitHeader(
        "        return subject.substr(static_cast<size_t>(s), static_cast<size_t>(e - s));");
    emitHeader("    }");
    emitHeader("    std::string group(const std::string& name) const {");
    emitHeader("        auto it = groupIndexByName.find(name);");
    emitHeader("        if (it == groupIndexByName.end()) throw std::runtime_error(\"Unknown group "
               "name\");");
    emitHeader("        return group(it->second);");
    emitHeader("    }");
    emitHeader(
        "    std::vector<std::string> groups(const std::string& defaultValue = \"\") const {");
    emitHeader("        std::vector<std::string> out;");
    emitHeader("        if (!matched) return out;");
    emitHeader("        for (size_t i = 1; i < spans.size(); ++i) {");
    emitHeader("            int s = spans[i].first;");
    emitHeader("            int e = spans[i].second;");
    emitHeader("            if (s < 0 || e < 0 || e < s) out.push_back(defaultValue);");
    emitHeader("            else out.push_back(subject.substr(static_cast<size_t>(s), "
               "static_cast<size_t>(e - s)));");
    emitHeader("        }");
    emitHeader("        return out;");
    emitHeader("    }");
    emitHeader("    std::string expand(const std::string& templ) const {");
    emitHeader("        if (!matched) return \"\";");
    emitHeader("        auto appendGroupByIndex = [&](int index, std::string& out) {");
    emitHeader("            if (index < 0 || static_cast<size_t>(index) >= spans.size()) {");
    emitHeader(
        "                throw std::runtime_error(\"Invalid group reference in replacement\");");
    emitHeader("            }");
    emitHeader("            int s = spans[static_cast<size_t>(index)].first;");
    emitHeader("            int e = spans[static_cast<size_t>(index)].second;");
    emitHeader("            if (s < 0 || e < 0 || e < s) return;");
    emitHeader("            out.append(subject.substr(static_cast<size_t>(s), "
               "static_cast<size_t>(e - s)));");
    emitHeader("        };");
    emitHeader("        auto resolveNamedGroup = [&](const std::string& key) -> int {");
    emitHeader("            auto it = groupIndexByName.find(key);");
    emitHeader("            if (it == groupIndexByName.end()) throw std::runtime_error(\"Unknown "
               "named group in replacement\");");
    emitHeader("            return it->second;");
    emitHeader("        };");
    emitHeader("        return pycpp_re_expand_template_common(templ, appendGroupByIndex, "
               "resolveNamedGroup);");
    emitHeader("    }");
    emitHeader("    int start(int index = 0) const {");
    emitHeader("        if (!matched) return -1;");
    emitHeader("        if (index < 0 || static_cast<size_t>(index) >= spans.size()) throw "
               "std::runtime_error(\"Invalid group index\");");
    emitHeader("        return spans[static_cast<size_t>(index)].first;");
    emitHeader("    }");
    emitHeader("    int end(int index = 0) const {");
    emitHeader("        if (!matched) return -1;");
    emitHeader("        if (index < 0 || static_cast<size_t>(index) >= spans.size()) throw "
               "std::runtime_error(\"Invalid group index\");");
    emitHeader("        return spans[static_cast<size_t>(index)].second;");
    emitHeader("    }");
    emitHeader("    std::tuple<int, int> span(int index = 0) const {");
    emitHeader("        return std::make_tuple(start(index), end(index));");
    emitHeader("    }");
    emitHeader("    int start(const std::string& name) const {");
    emitHeader("        auto it = groupIndexByName.find(name);");
    emitHeader("        if (it == groupIndexByName.end()) throw std::runtime_error(\"Unknown group "
               "name\");");
    emitHeader("        return start(it->second);");
    emitHeader("    }");
    emitHeader("    int end(const std::string& name) const {");
    emitHeader("        auto it = groupIndexByName.find(name);");
    emitHeader("        if (it == groupIndexByName.end()) throw std::runtime_error(\"Unknown group "
               "name\");");
    emitHeader("        return end(it->second);");
    emitHeader("    }");
    emitHeader("    std::tuple<int, int> span(const std::string& name) const {");
    emitHeader("        auto it = groupIndexByName.find(name);");
    emitHeader("        if (it == groupIndexByName.end()) throw std::runtime_error(\"Unknown group "
               "name\");");
    emitHeader("        return span(it->second);");
    emitHeader("    }");
    emitHeader("    std::map<std::string, std::string> groupdict(const std::string& defaultValue = "
               "\"\") const {");
    emitHeader("        std::map<std::string, std::string> out;");
    emitHeader("        for (const auto& kv : groupIndexByName) {");
    emitHeader("            int idx = kv.second;");
    emitHeader(
        "            if (!matched || idx < 0 || static_cast<size_t>(idx) >= spans.size()) {");
    emitHeader("                out[kv.first] = defaultValue;");
    emitHeader("                continue;");
    emitHeader("            }");
    emitHeader("            int s = spans[static_cast<size_t>(idx)].first;");
    emitHeader("            int e = spans[static_cast<size_t>(idx)].second;");
    emitHeader("            if (s < 0 || e < 0 || e < s) out[kv.first] = defaultValue;");
    emitHeader("            else out[kv.first] = subject.substr(static_cast<size_t>(s), "
               "static_cast<size_t>(e - s));");
    emitHeader("        }");
    emitHeader("        return out;");
    emitHeader("    }");
    emitHeader("};");
    emitHeader("");
    emitHeader("struct pycpp_re_iter_t {");
    emitHeader("    std::vector<pycpp_re_match_t> items;");
    emitHeader("    size_t index;");
    emitHeader("    pycpp_re_iter_t() : index(0) {}");
    emitHeader("    bool has_next() const { return index < items.size(); }");
    emitHeader("    pycpp_re_match_t next() {");
    emitHeader("        if (!has_next()) return pycpp_re_match_t{false, std::string(), {}, {}};");
    emitHeader("        return items[index++];");
    emitHeader("    }");
    emitHeader("};");
    emitHeader("");
    emitHeader("inline bool pycpp_is_none(const pycpp_re_match_t& m) { return !m.matched; }");
    emitHeader("");
    emitHeader("inline pycpp_re_match_t pycpp_re_nomatch(const std::string& text) {");
    emitHeader("    pycpp_re_match_t m;");
    emitHeader("    m.matched = false;");
    emitHeader("    m.subject = text;");
    emitHeader("    return m;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline pycpp_re_match_t pycpp_re_match_object(const std::string& pattern, const "
               "std::string& text,");
    emitHeader("                                            bool requireStart, bool requireEnd, "
               "int pos = 0, int endpos = -1, int flags = 0) {");
    emitHeader("    auto bounds = pycpp_re_normalize_bounds(text, pos, endpos);");
    emitHeader("    size_t base = bounds.first;");
    emitHeader("    std::string window = text.substr(bounds.first, bounds.second - bounds.first);");
    emitHeader("    pcre2_code* re = pycpp_re_compile(pattern, flags);");
    emitHeader(
        "    pcre2_match_data* matchData = pcre2_match_data_create_from_pattern(re, nullptr);");
    emitHeader("    int rc = pcre2_match(re, reinterpret_cast<PCRE2_SPTR>(window.c_str()), "
               "window.size(), 0, 0, matchData, nullptr);");
    emitHeader("    if (rc < 0) {");
    emitHeader("        pcre2_match_data_free(matchData);");
    emitHeader("        pcre2_code_free(re);");
    emitHeader("        if (rc == PCRE2_ERROR_NOMATCH) return pycpp_re_nomatch(text);");
    emitHeader("        throw std::runtime_error(\"Regex match error\");");
    emitHeader("    }");
    emitHeader("    PCRE2_SIZE* ovector = pcre2_get_ovector_pointer(matchData);");
    emitHeader("    if ((requireStart && ovector[0] != 0) || (requireEnd && ovector[1] != "
               "window.size())) {");
    emitHeader("        pcre2_match_data_free(matchData);");
    emitHeader("        pcre2_code_free(re);");
    emitHeader("        return pycpp_re_nomatch(text);");
    emitHeader("    }");
    emitHeader("    size_t count = static_cast<size_t>(pcre2_get_ovector_count(matchData));");
    emitHeader("    pycpp_re_match_t m;");
    emitHeader("    m.matched = true;");
    emitHeader("    m.subject = text;");
    emitHeader("    m.spans.resize(count, std::make_pair(-1, -1));");
    emitHeader("    for (size_t i = 0; i < count; ++i) {");
    emitHeader("        PCRE2_SIZE s = ovector[i * 2];");
    emitHeader("        PCRE2_SIZE e = ovector[i * 2 + 1];");
    emitHeader("        if (s == PCRE2_UNSET || e == PCRE2_UNSET) {");
    emitHeader("            m.spans[i] = std::make_pair(-1, -1);");
    emitHeader("        } else {");
    emitHeader("            m.spans[i] = std::make_pair(static_cast<int>(base + s), "
               "static_cast<int>(base + e));");
    emitHeader("        }");
    emitHeader("    }");
    emitHeader("    uint32_t nameCount = 0;");
    emitHeader("    uint32_t nameEntrySize = 0;");
    emitHeader("    PCRE2_SPTR nameTable = nullptr;");
    emitHeader("    (void)pcre2_pattern_info(re, PCRE2_INFO_NAMECOUNT, &nameCount);");
    emitHeader("    (void)pcre2_pattern_info(re, PCRE2_INFO_NAMEENTRYSIZE, &nameEntrySize);");
    emitHeader("    (void)pcre2_pattern_info(re, PCRE2_INFO_NAMETABLE, &nameTable);");
    emitHeader("    for (uint32_t i = 0; i < nameCount; ++i) {");
    emitHeader("        PCRE2_SPTR entry = nameTable + i * nameEntrySize;");
    emitHeader(
        "        int groupNum = (static_cast<int>(entry[0]) << 8) | static_cast<int>(entry[1]);");
    emitHeader("        std::string name(reinterpret_cast<const char*>(entry + 2));");
    emitHeader("        m.groupIndexByName[name] = groupNum;");
    emitHeader("    }");
    emitHeader("    pcre2_match_data_free(matchData);");
    emitHeader("    pcre2_code_free(re);");
    emitHeader("    return m;");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline pycpp_re_match_t pycpp_re_module_match(const std::string& pattern, const "
               "std::string& s, int pos = 0, int endpos = -1, int flags = 0) {");
    emitHeader("    return pycpp_re_match_object(pattern, s, true, false, pos, endpos, flags);");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline pycpp_re_match_t pycpp_re_module_search(const std::string& pattern, const "
               "std::string& s, int pos = 0, int endpos = -1, int flags = 0) {");
    emitHeader("    return pycpp_re_match_object(pattern, s, false, false, pos, endpos, flags);");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline pycpp_re_match_t pycpp_re_module_fullmatch(const std::string& pattern, "
               "const std::string& s, int pos = 0, int endpos = -1, int flags = 0) {");
    emitHeader("    return pycpp_re_match_object(pattern, s, true, true, pos, endpos, flags);");
    emitHeader("}");
    emitHeader("");
    emitHeader("inline pycpp_re_iter_t pycpp_re_module_finditer(const std::string& pattern, const "
               "std::string& s, int pos = 0, int endpos = -1, int flags = 0) {");
    emitHeader("    pycpp_re_iter_t it;");
    emitHeader("    auto bounds = pycpp_re_normalize_bounds(s, pos, endpos);");
    emitHeader("    std::string window = s.substr(bounds.first, bounds.second - bounds.first);");
    emitHeader("    pcre2_code* re = pycpp_re_compile(pattern, flags);");
    emitHeader(
        "    pcre2_match_data* matchData = pcre2_match_data_create_from_pattern(re, nullptr);");
    emitHeader("    PCRE2_SIZE offset = 0;");
    emitHeader("    while (offset <= window.size()) {");
    emitHeader("        int rc = pcre2_match(re, reinterpret_cast<PCRE2_SPTR>(window.c_str()), "
               "window.size(), offset, 0, matchData, nullptr);");
    emitHeader("        if (rc == PCRE2_ERROR_NOMATCH) break;");
    emitHeader("        if (rc < 0) { pcre2_match_data_free(matchData); pcre2_code_free(re); throw "
               "std::runtime_error(\"Regex finditer error\"); }");
    emitHeader("        PCRE2_SIZE* ovector = pcre2_get_ovector_pointer(matchData);");
    emitHeader("        pycpp_re_match_t m;");
    emitHeader("        m.matched = true;");
    emitHeader("        m.subject = s;");
    emitHeader("        size_t count = static_cast<size_t>(pcre2_get_ovector_count(matchData));");
    emitHeader("        m.spans.resize(count, std::make_pair(-1, -1));");
    emitHeader("        for (size_t i = 0; i < count; ++i) {");
    emitHeader("            PCRE2_SIZE ms = ovector[i * 2];");
    emitHeader("            PCRE2_SIZE me = ovector[i * 2 + 1];");
    emitHeader("            if (ms != PCRE2_UNSET && me != PCRE2_UNSET) m.spans[i] = "
               "std::make_pair(static_cast<int>(bounds.first + ms), static_cast<int>(bounds.first "
               "+ me));");
    emitHeader("        }");
    emitHeader("        uint32_t nameCount = 0;");
    emitHeader("        uint32_t nameEntrySize = 0;");
    emitHeader("        PCRE2_SPTR nameTable = nullptr;");
    emitHeader("        (void)pcre2_pattern_info(re, PCRE2_INFO_NAMECOUNT, &nameCount);");
    emitHeader("        (void)pcre2_pattern_info(re, PCRE2_INFO_NAMEENTRYSIZE, &nameEntrySize);");
    emitHeader("        (void)pcre2_pattern_info(re, PCRE2_INFO_NAMETABLE, &nameTable);");
    emitHeader("        for (uint32_t i = 0; i < nameCount; ++i) {");
    emitHeader("            PCRE2_SPTR entry = nameTable + i * nameEntrySize;");
    emitHeader("            int groupNum = (static_cast<int>(entry[0]) << 8) | "
               "static_cast<int>(entry[1]);");
    emitHeader("            std::string name(reinterpret_cast<const char*>(entry + 2));");
    emitHeader("            m.groupIndexByName[name] = groupNum;");
    emitHeader("        }");
    emitHeader("        it.items.push_back(m);");
    emitHeader("        if (ovector[1] == ovector[0]) { if (offset < window.size()) ++offset; else "
               "break; } else offset = ovector[1];");
    emitHeader("    }");
    emitHeader("    pcre2_match_data_free(matchData);");
    emitHeader("    pcre2_code_free(re);");
    emitHeader("    return it;");
    emitHeader("}");
    emitHeader("");
    emitHeader("struct pycpp_re_pattern_t {");
    emitHeader("    std::string pattern;");
    emitHeader("    int flags;");
    emitHeader("    explicit pycpp_re_pattern_t(std::string p = \"\", int f = 0) : "
               "pattern(std::move(p)), flags(f) {}");
    emitHeader(
        "    pycpp_re_match_t match(const std::string& s, int pos = 0, int endpos = -1) const {");
    emitHeader(
        "        return pycpp_re_match_object(pattern, s, true, false, pos, endpos, flags);");
    emitHeader("    }");
    emitHeader(
        "    pycpp_re_match_t search(const std::string& s, int pos = 0, int endpos = -1) const {");
    emitHeader(
        "        return pycpp_re_match_object(pattern, s, false, false, pos, endpos, flags);");
    emitHeader("    }");
    emitHeader("    pycpp_re_match_t fullmatch(const std::string& s, int pos = 0, int endpos = -1) "
               "const {");
    emitHeader("        return pycpp_re_match_object(pattern, s, true, true, pos, endpos, flags);");
    emitHeader("    }");
    emitHeader("    std::vector<std::string> findall(const std::string& s, int pos = 0, int endpos "
               "= -1) const {");
    emitHeader("        return pycpp_re_findall_ex(pattern, s, pos, endpos, flags);");
    emitHeader("    }");
    emitHeader(
        "    pycpp_re_iter_t finditer(const std::string& s, int pos = 0, int endpos = -1) const {");
    emitHeader("        return pycpp_re_module_finditer(pattern, s, pos, endpos, flags);");
    emitHeader("    }");
    emitHeader(
        "    std::vector<std::string> split(const std::string& s, int maxsplit = 0) const {");
    emitHeader("        return pycpp_re_split_ex(pattern, s, maxsplit, flags);");
    emitHeader("    }");
    emitHeader("    std::string sub(const std::string& repl, const std::string& s, int count = 0) "
               "const {");
    emitHeader("        return pycpp_re_sub_ex(pattern, repl, s, count, flags);");
    emitHeader("    }");
    emitHeader("};");
    emitHeader("");
    emitHeader("inline pycpp_re_pattern_t pycpp_re_compile_pattern(const std::string& pattern, int "
               "flags = 0) {");
    emitHeader("    return pycpp_re_pattern_t(pattern, flags);");
    emitHeader("}");
    emitHeader("");
    emitHeader("bool pycpp_any_list_bool(const std::vector<bool>& v) {");
    emitHeader("    for (bool x : v) if (x) return true;");
    emitHeader("    return false;");
    emitHeader("}");
    emitHeader("");
    emitHeader("bool pycpp_all_list_bool(const std::vector<bool>& v) {");
    emitHeader("    for (bool x : v) if (!x) return false;");
    emitHeader("    return true;");
    emitHeader("}");
    emitHeader("");

    for (auto& cls : program->classes) {
        emitHeader("class " + cls->name + ";");
    }
    emitHeader("");

    for (auto& func : program->functions) {
        functionTable[func->name] = func;
    }

    for (auto& cls : program->classes) {
        for (auto& method : cls->methods) {
            if (method->name == "__init__") {
                ctorParamTable[cls->name] = method->params;
                break;
            }
        }
    }

    for (auto& func : program->functions) {
        std::string returnTypeStr = functionReturnTypeToCpp(func);
        std::string sig = returnTypeStr + " " + func->name + "(";
        for (size_t i = 0; i < func->params.size(); ++i) {
            if (i > 0)
                sig += ", ";
            sig += paramTypeToCpp(func->params[i]) + " " + func->params[i].name;
        }
        sig += ");";
        emitHeader(sig);
    }
    emitHeader("");

    for (auto& cls : program->classes) {
        genClass(cls);
        body << "\n";
    }

    for (auto& func : program->functions) {
        genFunction(func);
        body << "\n";
    }
}

void CodeGenerator::genClass(const std::shared_ptr<ClassDef>& cls) {
    // 生成带继承的类声明
    std::string classDecl = "class " + cls->name;
    if (!cls->baseClass.empty()) {
        classDecl += " : public " + cls->baseClass;
    }
    classDecl += " {";
    emit(classDecl);
    indentLevel++;

    // 按访问级别分离属性
    bool hasPrivate = false, hasProtected = false, hasPublic = false;
    for (auto& attr : cls->attributes) {
        if (attr.accessLevel == AccessLevel::PRIVATE)
            hasPrivate = true;
        else if (attr.accessLevel == AccessLevel::PROTECTED)
            hasProtected = true;
        else
            hasPublic = true;
    }

    // 输出 private 部分
    if (hasPrivate) {
        emit("private:");
        for (auto& attr : cls->attributes) {
            if (attr.accessLevel == AccessLevel::PRIVATE) {
                Type attrType = attr.paramType;
                if (attrType == Type::UNKNOWN) {
                    attrType = Type::INT;
                }
                emit(typeToCpp(attrType) + " " + attr.name + ";");
            }
        }
    }

    // 输出 protected 部分
    if (hasProtected) {
        emit("protected:");
        for (auto& attr : cls->attributes) {
            if (attr.accessLevel == AccessLevel::PROTECTED) {
                Type attrType = attr.paramType;
                if (attrType == Type::UNKNOWN) {
                    attrType = Type::INT;
                }
                emit(typeToCpp(attrType) + " " + attr.name + ";");
            }
        }
    }

    // 输出 public 部分
    emit("public:");
    for (auto& attr : cls->attributes) {
        if (attr.accessLevel == AccessLevel::PUBLIC) {
            Type attrType = attr.paramType;
            if (attrType == Type::UNKNOWN) {
                attrType = Type::INT;
            }
            emit(typeToCpp(attrType) + " " + attr.name + ";");
        }
    }

    // 分离构造函数和其他方法
    std::vector<std::shared_ptr<FunctionDef>> constructors;
    std::vector<std::shared_ptr<FunctionDef>> otherMethods;

    for (auto& method : cls->methods) {
        if (method->name == "__init__") {
            constructors.push_back(method);
        } else {
            otherMethods.push_back(method);
        }
    }

    // 先输出构造函数（在 public 部分）
    for (auto& ctor : constructors) {
        genFunction(ctor, cls->name);
        body << "\n";
    }

    // 输出其他方法
    for (auto& method : otherMethods) {
        genFunction(method, cls->name);
        body << "\n";
    }

    indentLevel--;
    emit("};");
}

void CodeGenerator::genFunction(const std::shared_ptr<FunctionDef>& func,
                                const std::string& className) {
    enterVarScope();
    globalDirectiveStack.emplace_back();
    nonlocalDirectiveStack.emplace_back();
    localDirectiveStack.emplace_back();

    for (const auto& p : func->params) {
        if (p.name == "self" || p.name == "cls") {
            continue;
        }
        Type t = p.paramType == Type::UNKNOWN ? Type::INT : p.paramType;
        declareVar(p.name, t);
    }

    bool prevGeneratorState = currentFunctionIsGenerator;
    std::string prevGeneratorVarName = currentGeneratorVarName;
    currentFunctionIsGenerator = false;
    currentGeneratorVarName.clear();

    bool isConstructor = (func->name == "__init__" && !className.empty());

    if (isConstructor) {
        std::string sig = className + "(";

        size_t startIdx = 0;
        if (func->params.size() > 0 && func->params[0].name == "self") {
            startIdx = 1;
        }

        for (size_t i = startIdx; i < func->params.size(); ++i) {
            if (i > startIdx)
                sig += ", ";
            sig += paramTypeToCpp(func->params[i]) + " " + func->params[i].name;
        }
        sig += ") {";
        emit(sig);
        indentLevel++;
        genStmt(func->body);
        indentLevel--;
        emit("}");
    } else {
        Type generatorElemType =
            func->yieldElementType == Type::UNKNOWN ? Type::INT : func->yieldElementType;
        size_t startIdx = 0;
        if (!className.empty() && func->params.size() > 0 &&
            (func->params[0].name == "self" ||
             (func->isClassMethod && func->params[0].name == "cls"))) {
            startIdx = 1;
        }

        std::string returnTypeStr = functionReturnTypeToCpp(func);

        std::string paramList;
        for (size_t i = startIdx; i < func->params.size(); ++i) {
            if (i > startIdx)
                paramList += ", ";
            paramList += paramTypeToCpp(func->params[i]) + " " + func->params[i].name;
        }

        std::vector<std::string> customDecorators;
        for (const auto& decorator : func->decorators) {
            bool isSetterDecorator = (decorator.size() > 7 &&
                                      decorator.compare(decorator.size() - 7, 7, ".setter") == 0);
            if (decorator != "staticmethod" && decorator != "classmethod" &&
                decorator != "property" && !isSetterDecorator) {
                customDecorators.push_back(decorator);
            }
        }

        std::string staticPrefix = func->isStatic ? "static " : "";

        if (customDecorators.empty()) {
            std::string sig =
                staticPrefix + returnTypeStr + " " + func->name + "(" + paramList + ") {";
            emit(sig);
            indentLevel++;
            if (func->isGenerator) {
                currentFunctionIsGenerator = true;
                currentGeneratorVarName = "__pycpp_yield_values";
                emit(containerTypeToCpp(Type::LIST, {generatorElemType}) + " " +
                     currentGeneratorVarName + ";");
            }
            genStmt(func->body);
            if (func->isGenerator) {
                emit("return " + currentGeneratorVarName + ";");
            } else if (func->name == "main") {
                emit("return 0;");
            }
            indentLevel--;
            emit("}");
        } else {
            std::string originalName = "__pycpp_orig_" + func->name;

            std::string originalSig =
                staticPrefix + returnTypeStr + " " + originalName + "(" + paramList + ") {";
            emit(originalSig);
            indentLevel++;
            if (func->isGenerator) {
                currentFunctionIsGenerator = true;
                currentGeneratorVarName = "__pycpp_yield_values";
                emit(containerTypeToCpp(Type::LIST, {generatorElemType}) + " " +
                     currentGeneratorVarName + ";");
            }
            genStmt(func->body);
            if (func->isGenerator) {
                emit("return " + currentGeneratorVarName + ";");
            }
            indentLevel--;
            emit("}");

            std::string wrapperSig =
                staticPrefix + returnTypeStr + " " + func->name + "(" + paramList + ") {";
            emit(wrapperSig);
            indentLevel++;

            std::string argList;
            for (size_t i = startIdx; i < func->params.size(); ++i) {
                if (i > startIdx)
                    argList += ", ";
                argList += func->params[i].name;
            }

            std::string callExpr = originalName + "(" + argList + ")";
            for (auto it = customDecorators.rbegin(); it != customDecorators.rend(); ++it) {
                callExpr = *it + "(" + callExpr + ")";
            }

            if (func->returnType == Type::VOID && !func->returnGenericType && !func->isGenerator &&
                func->name != "main") {
                emit(callExpr + ";");
            } else {
                emit("return " + callExpr + ";");
            }

            indentLevel--;
            emit("}");
        }
    }
    currentFunctionIsGenerator = prevGeneratorState;
    currentGeneratorVarName = prevGeneratorVarName;
    globalDirectiveStack.pop_back();
    nonlocalDirectiveStack.pop_back();
    localDirectiveStack.pop_back();
    exitVarScope();
}

void CodeGenerator::genStmt(const StmtPtr& stmt) {
    if (auto block = std::dynamic_pointer_cast<BlockStmt>(stmt)) {
        for (auto& s : block->statements) {
            genStmt(s);
        }
    } else if (auto nestedFuncStmt = std::dynamic_pointer_cast<NestedFunctionDefStmt>(stmt)) {
        auto func = nestedFuncStmt->function;
        Type generatorElemType =
            func->yieldElementType == Type::UNKNOWN ? Type::INT : func->yieldElementType;
        std::string returnTypeStr = functionReturnTypeToCpp(func);

        std::string paramList;
        for (size_t i = 0; i < func->params.size(); ++i) {
            if (i > 0)
                paramList += ", ";
            paramList += paramTypeToCpp(func->params[i]) + " " + func->params[i].name;
        }

        body << indent() << "auto " << func->name << " = [&](" << paramList << ") -> "
             << returnTypeStr << " {\n";
        indentLevel++;

        enterVarScope();
        globalDirectiveStack.emplace_back();
        nonlocalDirectiveStack.emplace_back();
        localDirectiveStack.emplace_back();
        for (const auto& p : func->params) {
            Type t = p.paramType == Type::UNKNOWN ? Type::INT : p.paramType;
            declareVar(p.name, t);
        }

        bool prevGeneratorState = currentFunctionIsGenerator;
        std::string prevGeneratorVarName = currentGeneratorVarName;
        currentFunctionIsGenerator = func->isGenerator;
        currentGeneratorVarName = "__pycpp_yield_values";
        if (func->isGenerator) {
            emit(containerTypeToCpp(Type::LIST, {generatorElemType}) + " " +
                 currentGeneratorVarName + ";");
        }

        genStmt(func->body);
        if (func->isGenerator) {
            emit("return " + currentGeneratorVarName + ";");
        }

        currentFunctionIsGenerator = prevGeneratorState;
        currentGeneratorVarName = prevGeneratorVarName;

        globalDirectiveStack.pop_back();
        nonlocalDirectiveStack.pop_back();
        localDirectiveStack.pop_back();
        exitVarScope();

        indentLevel--;
        emit("};");
    } else if (auto varDecl = std::dynamic_pointer_cast<VarDeclStmt>(stmt)) {
        Type actualType = varDecl->varType;
        if (actualType == Type::UNKNOWN) {
            actualType = varDecl->initializer->exprType;
        }

        std::string typeStr;
        if (varDecl->genericType) {
            typeStr = genericTypeToCpp(varDecl->genericType);
        } else if (actualType == Type::OPTIONAL) {
            typeStr = "std::optional<int>";
        } else if (actualType == Type::NONE) {
            typeStr = "auto";
        } else if (actualType == Type::LIST) {
            if (auto listLit = std::dynamic_pointer_cast<ListLiteral>(varDecl->initializer)) {
                typeStr = containerTypeToCpp(Type::LIST, {listLit->elementType});
            } else if (auto listComp =
                           std::dynamic_pointer_cast<ListComprehensionExpr>(varDecl->initializer)) {
                Type elemType =
                    listComp->elementType == Type::UNKNOWN ? Type::INT : listComp->elementType;
                typeStr = containerTypeToCpp(Type::LIST, {elemType});
            } else if (auto methodCall =
                           std::dynamic_pointer_cast<MethodCallExpr>(varDecl->initializer)) {
                typeStr = containerTypeToCpp(Type::LIST, {methodCall->elementType});
            } else {
                typeStr = "auto";
            }
        } else if (actualType == Type::TUPLE) {
            if (auto tupleLit = std::dynamic_pointer_cast<TupleLiteral>(varDecl->initializer)) {
                typeStr = containerTypeToCpp(Type::TUPLE, tupleLit->elementTypes);
            } else {
                typeStr = "std::tuple";
            }
        } else if (actualType == Type::SET) {
            if (auto setLit = std::dynamic_pointer_cast<SetLiteral>(varDecl->initializer)) {
                typeStr = containerTypeToCpp(Type::SET, {setLit->elementType});
            } else {
                typeStr = "auto";
            }
        } else if (actualType == Type::DICT) {
            if (auto dictLit = std::dynamic_pointer_cast<DictLiteral>(varDecl->initializer)) {
                typeStr = containerTypeToCpp(Type::DICT, {dictLit->keyType, dictLit->valueType});
            } else if (auto dictComp =
                           std::dynamic_pointer_cast<DictComprehensionExpr>(varDecl->initializer)) {
                Type keyType = dictComp->keyType == Type::UNKNOWN ? Type::INT : dictComp->keyType;
                Type valueType =
                    dictComp->valueType == Type::UNKNOWN ? Type::INT : dictComp->valueType;
                typeStr = containerTypeToCpp(Type::DICT, {keyType, valueType});
            } else {
                typeStr = "auto";
            }
        } else {
            typeStr = typeToCpp(actualType);
        }

        std::string line = typeStr + " " + varDecl->name + " = ";
        body << indent() << line;

        bool emittedTypedJsonLoads = false;
        if (varDecl->genericType && varDecl->genericType->baseType == Type::DICT &&
            varDecl->genericType->typeArgs.size() == 2 &&
            varDecl->genericType->typeArgs[0] == Type::STRING) {
            if (auto jsonLoads = std::dynamic_pointer_cast<MethodCallExpr>(varDecl->initializer)) {
                if (auto moduleVar = std::dynamic_pointer_cast<VariableExpr>(jsonLoads->target)) {
                    if (resolveBuiltinModuleName(moduleVar->name) == "json" &&
                        jsonLoads->methodName == "loads" && !jsonLoads->args.empty()) {
                        Type valueType = varDecl->genericType->typeArgs[1];
                        if (isJsonScalarType(valueType)) {
                            Type optionalInnerType = Type::INT;
                            std::shared_ptr<GenericType> nestedValueGeneric = nullptr;
                            if (valueType == Type::LIST &&
                                varDecl->genericType->nestedTypeArgs.size() > 1) {
                                nestedValueGeneric = varDecl->genericType->nestedTypeArgs[1];
                            }
                            if (valueType == Type::OPTIONAL &&
                                varDecl->genericType->nestedTypeArgs.size() > 1 &&
                                varDecl->genericType->nestedTypeArgs[1] &&
                                varDecl->genericType->nestedTypeArgs[1]->baseType ==
                                    Type::OPTIONAL &&
                                !varDecl->genericType->nestedTypeArgs[1]->typeArgs.empty()) {
                                optionalInnerType =
                                    varDecl->genericType->nestedTypeArgs[1]->typeArgs[0];
                                if (!varDecl->genericType->nestedTypeArgs[1]
                                         ->nestedTypeArgs.empty()) {
                                    nestedValueGeneric =
                                        varDecl->genericType->nestedTypeArgs[1]->nestedTypeArgs[0];
                                }
                            }
                            body << "pycpp_json_loads_map_typed<"
                                 << jsonScalarTypeToCpp(valueType, optionalInnerType,
                                                        nestedValueGeneric)
                                 << ">(";
                            genExpr(jsonLoads->args[0]);
                            body << ")";
                            emittedTypedJsonLoads = true;
                        }
                    }
                }
            }
        }

        if (!emittedTypedJsonLoads) {
            genExpr(varDecl->initializer);
        }
        body << ";\n";
        declareVar(varDecl->name, actualType);

        if (auto lambdaExpr = std::dynamic_pointer_cast<LambdaExpr>(varDecl->initializer)) {
            lambdaParamTable[varDecl->name] = lambdaExpr->params;
        } else {
            lambdaParamTable.erase(varDecl->name);
        }
    } else if (auto assign = std::dynamic_pointer_cast<AssignStmt>(stmt)) {
        if (assign->isPropertySetter) {
            size_t dotPos = assign->name.find('.');
            std::string objectName = assign->name.substr(0, dotPos);
            if (objectName == "self") {
                body << indent() << assign->propertySetterName << "(";
            } else {
                body << indent() << objectName << "." << assign->propertySetterName << "(";
            }
            genExpr(assign->value);
            body << ");\n";
            return;
        }

        if (assign->name.find('.') != std::string::npos) {
            std::string target = assign->name;
            if (target.rfind("self.", 0) == 0) {
                target = target.substr(5);
            }
            body << indent() << target << " = ";
            genExpr(assign->value);
            body << ";\n";
            return;
        }

        if (auto lambdaExpr = std::dynamic_pointer_cast<LambdaExpr>(assign->value)) {
            lambdaParamTable[assign->name] = lambdaExpr->params;
        } else {
            lambdaParamTable.erase(assign->name);
        }

        Type valType = assign->value->exprType;

        bool forceGlobal =
            !globalDirectiveStack.empty() &&
            globalDirectiveStack.back().find(assign->name) != globalDirectiveStack.back().end();
        bool forceNonlocal =
            !nonlocalDirectiveStack.empty() &&
            nonlocalDirectiveStack.back().find(assign->name) != nonlocalDirectiveStack.back().end();
        bool forceLocal =
            !localDirectiveStack.empty() &&
            localDirectiveStack.back().find(assign->name) != localDirectiveStack.back().end();

        bool declared = false;
        if (forceLocal) {
            declared = isVarDeclaredInCurrentScope(assign->name);
        } else if (forceGlobal || forceNonlocal) {
            declared = isVarDeclared(assign->name);
        } else {
            declared = isVarDeclared(assign->name);
        }

        if (forceGlobal) {
            auto it = globalVars.find(assign->name);
            if (it == globalVars.end()) {
                globalVars[assign->name] = valType;
                emitHeader(typeToCpp(valType) + " " + assign->name + ";");
            }
            body << indent() << assign->name << " = ";
            genExpr(assign->value);
            body << ";\n";
            return;
        }

        if (forceNonlocal && !declared) {
            body << indent() << assign->name << " = ";
            genExpr(assign->value);
            body << ";\n";
            return;
        }

        if (!declared) {
            std::string typeStr;
            if (valType == Type::LIST) {
                if (auto listLit = std::dynamic_pointer_cast<ListLiteral>(assign->value)) {
                    typeStr = containerTypeToCpp(Type::LIST, {listLit->elementType});
                } else if (auto listComp =
                               std::dynamic_pointer_cast<ListComprehensionExpr>(assign->value)) {
                    Type elemType =
                        listComp->elementType == Type::UNKNOWN ? Type::INT : listComp->elementType;
                    typeStr = containerTypeToCpp(Type::LIST, {elemType});
                } else if (auto methodCall =
                               std::dynamic_pointer_cast<MethodCallExpr>(assign->value)) {
                    typeStr = containerTypeToCpp(Type::LIST, {methodCall->elementType});
                } else {
                    typeStr = "auto";
                }
            } else if (valType == Type::TUPLE) {
                if (auto tupleLit = std::dynamic_pointer_cast<TupleLiteral>(assign->value)) {
                    typeStr = containerTypeToCpp(Type::TUPLE, tupleLit->elementTypes);
                } else {
                    typeStr = "std::tuple";
                }
            } else if (valType == Type::SET) {
                if (auto setLit = std::dynamic_pointer_cast<SetLiteral>(assign->value)) {
                    typeStr = containerTypeToCpp(Type::SET, {setLit->elementType});
                } else {
                    typeStr = "auto";
                }
            } else if (valType == Type::DICT) {
                if (auto dictLit = std::dynamic_pointer_cast<DictLiteral>(assign->value)) {
                    typeStr =
                        containerTypeToCpp(Type::DICT, {dictLit->keyType, dictLit->valueType});
                } else if (auto dictComp =
                               std::dynamic_pointer_cast<DictComprehensionExpr>(assign->value)) {
                    Type keyType =
                        dictComp->keyType == Type::UNKNOWN ? Type::INT : dictComp->keyType;
                    Type valueType =
                        dictComp->valueType == Type::UNKNOWN ? Type::INT : dictComp->valueType;
                    typeStr = containerTypeToCpp(Type::DICT, {keyType, valueType});
                } else {
                    typeStr = "auto";
                }
            } else {
                typeStr = typeToCpp(valType);
            }

            declareVar(assign->name, valType);
            std::string line = typeStr + " " + assign->name + " = ";
            body << indent() << line;
            genExpr(assign->value);
            body << ";\n";
        } else {
            body << indent() << assign->name + " = ";
            genExpr(assign->value);
            body << ";\n";
        }
    } else if (auto ifStmt = std::dynamic_pointer_cast<IfStmt>(stmt)) {
        body << indent() << "if (";
        genExpr(ifStmt->condition);
        body << ") {\n";
        indentLevel++;
        genStmt(ifStmt->thenBranch);
        indentLevel--;

        if (ifStmt->elseBranch) {
            auto nestedIf = std::dynamic_pointer_cast<IfStmt>(ifStmt->elseBranch);
            if (nestedIf) {
                genIfChain(nestedIf);
            } else {
                emit("} else {");
                indentLevel++;
                genStmt(ifStmt->elseBranch);
                indentLevel--;
                emit("}");
            }
        } else {
            emit("}");
        }
    } else if (auto whileStmt = std::dynamic_pointer_cast<WhileStmt>(stmt)) {
        body << indent() << "while (";
        genExpr(whileStmt->condition);
        body << ") {\n";
        indentLevel++;
        genStmt(whileStmt->body);
        indentLevel--;
        emit("}");
    } else if (auto forStmt = std::dynamic_pointer_cast<ForLoopStmt>(stmt)) {
        if (auto zipCall = std::dynamic_pointer_cast<CallExpr>(forStmt->iterable)) {
            if (zipCall->funcName == "zip" && zipCall->args.size() == 2 &&
                forStmt->varNames.size() == 2) {
                std::string leftName = "__zip_left_" + std::to_string(tempVarCounter++);
                std::string rightName = "__zip_right_" + std::to_string(tempVarCounter++);
                std::string sizeName = "__zip_size_" + std::to_string(tempVarCounter++);
                std::string idxName = "__zip_i_" + std::to_string(tempVarCounter++);

                body << indent() << "auto " << leftName << " = ";
                genExpr(zipCall->args[0]);
                body << ";\n";
                body << indent() << "auto " << rightName << " = ";
                genExpr(zipCall->args[1]);
                body << ";\n";
                body << indent() << "size_t " << sizeName << " = std::min(" << leftName
                     << ".size(), " << rightName << ".size());\n";
                body << indent() << "for (size_t " << idxName << " = 0; " << idxName << " < "
                     << sizeName << "; ++" << idxName << ") {\n";
                indentLevel++;
                body << indent() << "auto " << forStmt->varNames[0] << " = " << leftName << "["
                     << idxName << "];\n";
                body << indent() << "auto " << forStmt->varNames[1] << " = " << rightName << "["
                     << idxName << "];\n";
                genStmt(forStmt->body);
                indentLevel--;
                emit("}");
                return;
            }
        }

        if (auto rangeExpr = std::dynamic_pointer_cast<RangeExpr>(forStmt->iterable)) {
            std::string varName = forStmt->varNames[0];
            body << indent() << "for (int " << varName << " = ";
            genExpr(rangeExpr->start);
            body << "; " << varName << " < ";
            genExpr(rangeExpr->end);
            if (rangeExpr->step) {
                body << "; " << varName << " += ";
                genExpr(rangeExpr->step);
            } else {
                body << "; ++" << varName;
            }
            body << ") {\n";
            indentLevel++;
            genStmt(forStmt->body);
            indentLevel--;
            emit("}");
        } else if (auto enumExpr = std::dynamic_pointer_cast<EnumerateExpr>(forStmt->iterable)) {
            std::string indexVar = forStmt->varNames[0];
            std::string valueVar = forStmt->varNames[1];
            body << indent() << "for (size_t " << indexVar << " = 0; " << indexVar << " < ";
            genExpr(enumExpr->iterable);
            body << ".size(); ++" << indexVar << ") {\n";
            indentLevel++;
            body << indent() << "auto " << valueVar << " = ";
            genExpr(enumExpr->iterable);
            body << "[" << indexVar << "];\n";
            genStmt(forStmt->body);
            indentLevel--;
            emit("}");
        } else {
            if (forStmt->varNames.size() != 1) {
                throw std::runtime_error("For loop over list requires exactly 1 variable");
            }

            if (forStmt->iterable->exprType == Type::DICT) {
                std::string keyVar = forStmt->varNames[0];
                std::string kvVar = "__kv_" + keyVar;
                body << indent() << "for (const auto& " << kvVar << " : ";
                genExpr(forStmt->iterable);
                body << ") {\n";
                indentLevel++;
                body << indent() << "auto " << keyVar << " = " << kvVar << ".first;\n";
                genStmt(forStmt->body);
                indentLevel--;
                emit("}");
            } else {
                body << indent() << "for (auto " << forStmt->varNames[0] << " : ";
                genExpr(forStmt->iterable);
                body << ") {\n";
                indentLevel++;
                genStmt(forStmt->body);
                indentLevel--;
                emit("}");
            }
        }
    } else if (auto ret = std::dynamic_pointer_cast<ReturnStmt>(stmt)) {
        if (currentFunctionIsGenerator) {
            emit("return " + currentGeneratorVarName + ";");
        } else if (ret->value) {
            body << indent() << "return ";
            genExpr(ret->value);
            body << ";\n";
        } else {
            emit("return;");
        }
    } else if (auto yieldStmt = std::dynamic_pointer_cast<YieldStmt>(stmt)) {
        if (!currentFunctionIsGenerator) {
            throw std::runtime_error("Yield statement encountered outside generator function");
        }
        body << indent() << currentGeneratorVarName << ".push_back(";
        genExpr(yieldStmt->value);
        body << ");\n";
    } else if (auto exprStmt = std::dynamic_pointer_cast<ExprStmt>(stmt)) {
        body << indent();
        genExpr(exprStmt->expr);
        body << ";\n";
    } else if (auto printStmt = std::dynamic_pointer_cast<PrintStmt>(stmt)) {
        body << indent() << "std::cout << ";
        if (printStmt->value->exprType == Type::NONE) {
            body << "\"None\"";
        } else if (printStmt->value->exprType == Type::OPTIONAL) {
            body << "optional_to_string(";
            genExpr(printStmt->value);
            body << ")";
        } else {
            genExpr(printStmt->value);
        }
        body << " << std::endl;\n";
    } else if (auto tryStmt = std::dynamic_pointer_cast<TryExceptStmt>(stmt)) {
        if (tryStmt->finallyBody) {
            std::string guardName = "__finally_guard_" + std::to_string(tempVarCounter++);
            emit("{");
            indentLevel++;
            body << indent() << "auto " << guardName << " = make_finally([&]() {\n";
            indentLevel++;
            genStmt(tryStmt->finallyBody);
            indentLevel--;
            body << indent() << "});\n";

            if (tryStmt->exceptBody) {
                std::string exceptionVar =
                    tryStmt->exceptionVar.empty() ? "__pycpp_exc" : tryStmt->exceptionVar;
                body << indent() << "try {\n";
                indentLevel++;
                genStmt(tryStmt->tryBody);
                indentLevel--;
                body << indent() << "} catch (const std::exception& " << exceptionVar << ") {\n";
                indentLevel++;
                genStmt(tryStmt->exceptBody);
                indentLevel--;
                body << indent() << "}\n";
            } else {
                body << indent() << "try {\n";
                indentLevel++;
                genStmt(tryStmt->tryBody);
                indentLevel--;
                body << indent() << "} catch (...) {\n";
                indentLevel++;
                emit(guardName + ".dismiss();");
                genStmt(tryStmt->finallyBody);
                emit("throw;");
                indentLevel--;
                body << indent() << "}\n";
            }

            indentLevel--;
            emit("}");
        } else {
            std::string exceptionVar =
                tryStmt->exceptionVar.empty() ? "__pycpp_exc" : tryStmt->exceptionVar;
            emit("try {");
            indentLevel++;
            genStmt(tryStmt->tryBody);
            indentLevel--;
            emit("} catch (const std::exception& " + exceptionVar + ") {");
            indentLevel++;
            if (tryStmt->exceptBody) {
                genStmt(tryStmt->exceptBody);
            }
            indentLevel--;
            emit("}");
        }
    } else if (auto withStmt = std::dynamic_pointer_cast<WithStmt>(stmt)) {
        std::string managerName = "__with_mgr_" + std::to_string(tempVarCounter++);
        std::string guardName = "__with_guard_" + std::to_string(tempVarCounter++);
        emit("{");
        indentLevel++;
        enterVarScope();

        body << indent() << "auto " << managerName << " = ";
        genExpr(withStmt->contextExpr);
        body << ";\n";
        declareVar(managerName, Type::UNKNOWN);

        if (!withStmt->alias.empty()) {
            body << indent() << "auto&& " << withStmt->alias << " = " << managerName
                 << ".__enter__();\n";
            declareVar(withStmt->alias, Type::UNKNOWN);
        } else {
            body << indent() << managerName << ".__enter__();\n";
        }

        body << indent() << "auto " << guardName << " = make_finally([&]() {\n";
        indentLevel++;
        body << indent() << managerName << ".__exit__();\n";
        indentLevel--;
        body << indent() << "});\n";

        body << indent() << "try {\n";
        indentLevel++;
        genStmt(withStmt->body);
        indentLevel--;
        body << indent() << "} catch (...) {\n";
        indentLevel++;
        emit(guardName + ".dismiss();");
        body << indent() << managerName << ".__exit__();\n";
        emit("throw;");
        indentLevel--;
        body << indent() << "}\n";

        exitVarScope();
        indentLevel--;
        emit("}");
    } else if (auto raiseStmt = std::dynamic_pointer_cast<RaiseStmt>(stmt)) {
        body << indent() << "throw ";
        if (raiseStmt->exception) {
            if (raiseStmt->exception->exprType == Type::STRING) {
                body << "std::runtime_error(";
                genExpr(raiseStmt->exception);
                body << ")";
            } else if (raiseStmt->exception->exprType == Type::INT ||
                       raiseStmt->exception->exprType == Type::FLOAT ||
                       raiseStmt->exception->exprType == Type::BOOL) {
                body << "std::runtime_error(std::to_string(";
                genExpr(raiseStmt->exception);
                body << "))";
            } else {
                body << "std::runtime_error(\"Error\")";
            }
        } else {
            body << "std::runtime_error(\"Error\")";
        }
        body << ";\n";
    } else if (auto assertStmt = std::dynamic_pointer_cast<AssertStmt>(stmt)) {
        body << indent() << "if (!(";
        genExpr(assertStmt->condition);
        body << ")) { throw std::runtime_error(";
        if (assertStmt->message) {
            if (assertStmt->message->exprType == Type::STRING) {
                genExpr(assertStmt->message);
            } else if (assertStmt->message->exprType == Type::INT ||
                       assertStmt->message->exprType == Type::FLOAT ||
                       assertStmt->message->exprType == Type::BOOL) {
                body << "std::to_string(";
                genExpr(assertStmt->message);
                body << ")";
            } else {
                genExpr(assertStmt->message);
            }
        } else {
            body << "\"AssertionError\"";
        }
        body << "); }\n";
    } else if (auto globalStmt = std::dynamic_pointer_cast<GlobalStmt>(stmt)) {
        if (!globalDirectiveStack.empty()) {
            for (const auto& name : globalStmt->names) {
                globalDirectiveStack.back().insert(name);
                localDirectiveStack.back().erase(name);
                nonlocalDirectiveStack.back().erase(name);
            }
        }
    } else if (auto nonlocalStmt = std::dynamic_pointer_cast<NonlocalStmt>(stmt)) {
        if (!nonlocalDirectiveStack.empty()) {
            for (const auto& name : nonlocalStmt->names) {
                nonlocalDirectiveStack.back().insert(name);
                localDirectiveStack.back().erase(name);
                globalDirectiveStack.back().erase(name);
            }
        }
    } else if (auto localStmt = std::dynamic_pointer_cast<LocalStmt>(stmt)) {
        if (!localDirectiveStack.empty()) {
            for (const auto& name : localStmt->names) {
                localDirectiveStack.back().insert(name);
                globalDirectiveStack.back().erase(name);
                nonlocalDirectiveStack.back().erase(name);
            }
        }
    } else if (auto delStmt = std::dynamic_pointer_cast<DelStmt>(stmt)) {
        (void)delStmt;
    } else if (auto passStmt = std::dynamic_pointer_cast<PassStmt>(stmt)) {
    } else if (auto breakStmt = std::dynamic_pointer_cast<BreakStmt>(stmt)) {
        emit("break;");
    } else if (auto continueStmt = std::dynamic_pointer_cast<ContinueStmt>(stmt)) {
        emit("continue;");
    }
}

void CodeGenerator::genExpr(const ExprPtr& expr) {
    if (auto lit = std::dynamic_pointer_cast<IntLiteral>(expr)) {
        if (lit->exprType == Type::NONE) {
            body << "std::nullopt";
        } else {
            body << lit->value;
        }
    } else if (auto lit = std::dynamic_pointer_cast<FloatLiteral>(expr)) {
        body << std::fixed << std::setprecision(6) << lit->value;
    } else if (auto lit = std::dynamic_pointer_cast<BoolLiteral>(expr)) {
        body << (lit->value ? "true" : "false");
    } else if (auto lit = std::dynamic_pointer_cast<StringLiteral>(expr)) {
        body << escapeString(lit->value);
    } else if (auto var = std::dynamic_pointer_cast<VariableExpr>(expr)) {
        if (var->name == "self") {
            body << "(*this)";
        } else {
            body << var->name;
        }
    } else if (auto listLit = std::dynamic_pointer_cast<ListLiteral>(expr)) {
        Type elemType = listLit->elementType == Type::UNKNOWN ? Type::INT : listLit->elementType;
        body << "std::vector<" << typeToCpp(elemType) << ">{";
        for (size_t i = 0; i < listLit->elements.size(); ++i) {
            if (i > 0)
                body << ", ";
            genExpr(listLit->elements[i]);
        }
        body << "}";
    } else if (auto binOp = std::dynamic_pointer_cast<BinaryOpExpr>(expr)) {
        std::string op = binOp->op;
        if (op == "in" || op == "not in") {
            body << (op == "not in" ? "!" : "") << "pycpp_contains(";
            genExpr(binOp->right);
            body << ", ";
            genExpr(binOp->left);
            body << ")";
            return;
        }
        if (op == "is" || op == "is not") {
            if ((binOp->left && binOp->left->exprType == Type::NONE) ||
                (binOp->right && binOp->right->exprType == Type::NONE)) {
                const ExprPtr& other = (binOp->left && binOp->left->exprType == Type::NONE)
                                           ? binOp->right
                                           : binOp->left;
                if (op == "is") {
                    body << "pycpp_is_none(";
                    genExpr(other);
                    body << ")";
                } else {
                    body << "(!pycpp_is_none(";
                    genExpr(other);
                    body << "))";
                }
                return;
            }
            op = (op == "is") ? "==" : "!=";
        }
        if ((op == "==" || op == "!=") &&
            ((binOp->left && binOp->left->exprType == Type::NONE) ||
             (binOp->right && binOp->right->exprType == Type::NONE))) {
            const ExprPtr& other =
                (binOp->left && binOp->left->exprType == Type::NONE) ? binOp->right : binOp->left;
            if (op == "==") {
                body << "pycpp_is_none(";
                genExpr(other);
                body << ")";
            } else {
                body << "(!pycpp_is_none(";
                genExpr(other);
                body << "))";
            }
            return;
        }
        if (op == "|" && binOp->exprType == Type::DICT) {
            body << "pycpp_dict_union(";
            genExpr(binOp->left);
            body << ", ";
            genExpr(binOp->right);
            body << ")";
            return;
        }
        if (op == "|" && binOp->exprType == Type::SET) {
            body << "pycpp_set_union(";
            genExpr(binOp->left);
            body << ", ";
            genExpr(binOp->right);
            body << ")";
            return;
        }
        if (op == "and")
            op = "&&";
        else if (op == "or")
            op = "||";
        else if (op == "==")
            op = "==";
        else if (op == "!=")
            op = "!=";
        else if (op == "<")
            op = "<";
        else if (op == ">")
            op = ">";
        else if (op == "<=")
            op = "<=";
        else if (op == ">=")
            op = ">=";
        else if (op == "//") {
            if (binOp->exprType == Type::INT) {
                body << "pycpp_floor_div_int(";
                genExpr(binOp->left);
                body << ", ";
                genExpr(binOp->right);
                body << ")";
            } else {
                body << "pycpp_floor_div_double(static_cast<double>(";
                genExpr(binOp->left);
                body << "), static_cast<double>(";
                genExpr(binOp->right);
                body << "))";
            }
            return;
        } else if (op == "**") {
            if (binOp->exprType == Type::INT) {
                body << "pycpp_int_pow(";
                genExpr(binOp->left);
                body << ", ";
                genExpr(binOp->right);
                body << ")";
            } else {
                body << "pycpp_pow_double(static_cast<double>(";
                genExpr(binOp->left);
                body << "), static_cast<double>(";
                genExpr(binOp->right);
                body << "))";
            }
            return;
        }

        body << "(";
        genExpr(binOp->left);
        body << " " << op << " ";
        genExpr(binOp->right);
        body << ")";
    } else if (auto unOp = std::dynamic_pointer_cast<UnaryOpExpr>(expr)) {
        std::string op = unOp->op;
        if (op == "not")
            op = "!";
        if (op == "await") {
            body << "(";
            genExpr(unOp->operand);
            body << ")";
        } else {
            body << "(" << op;
            genExpr(unOp->operand);
            body << ")";
        }
    } else if (auto lambda = std::dynamic_pointer_cast<LambdaExpr>(expr)) {
        body << "[=](";
        for (size_t i = 0; i < lambda->params.size(); ++i) {
            if (i > 0)
                body << ", ";
            Type paramType = Type::INT;
            if (i < lambda->paramTypes.size() && lambda->paramTypes[i] != Type::UNKNOWN) {
                paramType = lambda->paramTypes[i];
            }

            std::string paramTypeCpp;
            if (i < lambda->paramGenericTypes.size() && lambda->paramGenericTypes[i]) {
                paramTypeCpp = containerTypeToCpp(lambda->paramGenericTypes[i]->baseType,
                                                  lambda->paramGenericTypes[i]->typeArgs);
            } else if (paramType == Type::LIST) {
                paramTypeCpp = containerTypeToCpp(Type::LIST, {Type::INT});
            } else if (paramType == Type::SET) {
                paramTypeCpp = containerTypeToCpp(Type::SET, {Type::INT});
            } else if (paramType == Type::DICT) {
                paramTypeCpp = containerTypeToCpp(Type::DICT, {Type::STRING, Type::INT});
            } else if (paramType == Type::OPTIONAL) {
                paramTypeCpp = "std::optional<int>";
            } else {
                paramTypeCpp = typeToCpp(paramType);
            }

            body << paramTypeCpp << " " << lambda->params[i];
        }
        body << ") { return ";
        genExpr(lambda->body);
        body << "; }";
    } else if (auto call = std::dynamic_pointer_cast<CallExpr>(expr)) {
        if (call->funcName == "len") {
            body << "static_cast<int>(";
            genExpr(call->args[0]);
            body << ".size())";
        } else if (call->funcName == "open") {
            ExprPtr pathExpr = call->args.empty() ? nullptr : call->args[0];
            ExprPtr modeExpr = (call->args.size() >= 2) ? call->args[1] : nullptr;
            for (const auto& kw : call->keywordArgs) {
                if ((kw.first == "path" || kw.first == "file") && !pathExpr) {
                    pathExpr = kw.second;
                } else if (kw.first == "mode" && !modeExpr) {
                    modeExpr = kw.second;
                }
            }
            body << "pycpp_open(";
            if (pathExpr) {
                genExpr(pathExpr);
            } else {
                body << "\"\"";
            }
            if (modeExpr) {
                body << ", ";
                genExpr(modeExpr);
            } else {
                body << ", \"r\"";
            }
            body << ")";
        } else if (call->funcName == "abs") {
            body << "std::abs(";
            genExpr(call->args[0]);
            body << ")";
        } else if (call->funcName == "round") {
            if (call->args.size() == 1) {
                body << "static_cast<int>(std::lround(";
                genExpr(call->args[0]);
                body << "))";
            } else {
                if (call->exprType == Type::INT) {
                    body << "static_cast<int>(pycpp_round_value(static_cast<double>(";
                    genExpr(call->args[0]);
                    body << "), ";
                    genExpr(call->args[1]);
                    body << "))";
                } else {
                    body << "pycpp_round_value(static_cast<double>(";
                    genExpr(call->args[0]);
                    body << "), ";
                    genExpr(call->args[1]);
                    body << ")";
                }
            }
        } else if (call->funcName == "sum") {
            body << "pycpp_sum(";
            genExpr(call->args[0]);
            body << ")";
        } else if (call->funcName == "min") {
            if (call->args[0]->exprType == Type::STRING) {
                body << "pycpp_min_string(";
            } else {
                body << "pycpp_min_list(";
            }
            genExpr(call->args[0]);
            body << ")";
        } else if (call->funcName == "max") {
            if (call->args[0]->exprType == Type::STRING) {
                body << "pycpp_max_string(";
            } else {
                body << "pycpp_max_list(";
            }
            genExpr(call->args[0]);
            body << ")";
        } else if (call->funcName == "sorted") {
            body << "pycpp_sorted_list(";
            genExpr(call->args[0]);
            body << ")";
        } else if (call->funcName == "reversed") {
            if (call->args[0]->exprType == Type::STRING) {
                body << "pycpp_reversed_string(";
            } else {
                body << "pycpp_reversed_list(";
            }
            genExpr(call->args[0]);
            body << ")";
        } else if (call->funcName == "any") {
            body << "pycpp_any_list_bool(";
            genExpr(call->args[0]);
            body << ")";
        } else if (call->funcName == "all") {
            body << "pycpp_all_list_bool(";
            genExpr(call->args[0]);
            body << ")";
        } else if (call->funcName == "list" || call->funcName == "set" ||
                   call->funcName == "dict" || call->funcName == "tuple") {
            if (call->funcName == "list") {
                body << "std::vector<int>()";
            } else if (call->funcName == "set") {
                body << "std::unordered_set<int>()";
            } else if (call->funcName == "dict") {
                body << "std::map<int, int>()";
            } else {
                body << "std::tuple()";
            }
        } else {
            body << call->funcName << "(";
            auto ctorIt = ctorParamTable.find(call->funcName);
            auto fnIt = functionTable.find(call->funcName);
            if (ctorIt != ctorParamTable.end()) {
                const auto& ctorParams = ctorIt->second;
                size_t offset = (!ctorParams.empty() && ctorParams[0].name == "self") ? 1 : 0;

                std::vector<Param> fixedParams;
                const Param* varArgsParam = nullptr;
                const Param* kwArgsParam = nullptr;
                for (size_t i = offset; i < ctorParams.size(); ++i) {
                    const auto& p = ctorParams[i];
                    if (p.isVarArgs) {
                        varArgsParam = &p;
                    } else if (p.isKwArgs) {
                        kwArgsParam = &p;
                    } else {
                        fixedParams.push_back(p);
                    }
                }

                std::vector<bool> usedKeywords(call->keywordArgs.size(), false);
                size_t posIdx = 0;
                bool firstArg = true;

                for (const auto& p : fixedParams) {
                    if (!firstArg)
                        body << ", ";
                    firstArg = false;

                    if (posIdx < call->args.size()) {
                        genExpr(call->args[posIdx++]);
                    } else {
                        bool matched = false;
                        for (size_t i = 0; i < call->keywordArgs.size(); ++i) {
                            if (!usedKeywords[i] && call->keywordArgs[i].first == p.name) {
                                genExpr(call->keywordArgs[i].second);
                                usedKeywords[i] = true;
                                matched = true;
                                break;
                            }
                        }
                        if (!matched) {
                            body << "0";
                        }
                    }
                }

                if (varArgsParam) {
                    if (!firstArg)
                        body << ", ";
                    firstArg = false;
                    Type elemType = varArgsParam->paramType == Type::UNKNOWN
                                        ? Type::INT
                                        : varArgsParam->paramType;
                    body << "std::vector<" << typeToCpp(elemType) << ">{";
                    bool firstVar = true;
                    while (posIdx < call->args.size()) {
                        if (!firstVar)
                            body << ", ";
                        firstVar = false;
                        genExpr(call->args[posIdx++]);
                    }
                    body << "}";
                }

                if (kwArgsParam) {
                    if (!firstArg)
                        body << ", ";
                    Type valueType = kwArgsParam->paramType == Type::UNKNOWN
                                         ? Type::INT
                                         : kwArgsParam->paramType;
                    body << "std::map<std::string, " << typeToCpp(valueType) << ">{";
                    bool firstKw = true;
                    for (size_t i = 0; i < call->keywordArgs.size(); ++i) {
                        if (usedKeywords[i])
                            continue;
                        if (!firstKw)
                            body << ", ";
                        firstKw = false;
                        body << "{" << escapeString(call->keywordArgs[i].first) << ", ";
                        genExpr(call->keywordArgs[i].second);
                        body << "}";
                    }
                    body << "}";
                }
            } else if (fnIt == functionTable.end()) {
                auto lambdaIt = lambdaParamTable.find(call->funcName);
                if (lambdaIt != lambdaParamTable.end() && !call->keywordArgs.empty()) {
                    const auto& orderedParams = lambdaIt->second;
                    bool first = true;
                    for (size_t i = 0; i < orderedParams.size(); ++i) {
                        if (!first)
                            body << ", ";
                        first = false;
                        if (i < call->args.size()) {
                            genExpr(call->args[i]);
                            continue;
                        }

                        bool matched = false;
                        for (const auto& kw : call->keywordArgs) {
                            if (kw.first == orderedParams[i]) {
                                genExpr(kw.second);
                                matched = true;
                                break;
                            }
                        }
                        if (!matched) {
                            body << "0";
                        }
                    }
                } else {
                    for (size_t i = 0; i < call->args.size(); ++i) {
                        if (i > 0)
                            body << ", ";
                        genExpr(call->args[i]);
                    }
                }
            } else {
                const auto& fn = fnIt->second;
                std::vector<Param> fixedParams;
                const Param* varArgsParam = nullptr;
                const Param* kwArgsParam = nullptr;
                for (const auto& p : fn->params) {
                    if (p.isVarArgs) {
                        varArgsParam = &p;
                    } else if (p.isKwArgs) {
                        kwArgsParam = &p;
                    } else {
                        fixedParams.push_back(p);
                    }
                }

                std::vector<bool> usedKeywords(call->keywordArgs.size(), false);
                size_t posIdx = 0;
                bool firstArg = true;

                for (const auto& p : fixedParams) {
                    if (!firstArg)
                        body << ", ";
                    firstArg = false;

                    if (posIdx < call->args.size()) {
                        genExpr(call->args[posIdx++]);
                    } else {
                        bool matched = false;
                        for (size_t i = 0; i < call->keywordArgs.size(); ++i) {
                            if (!usedKeywords[i] && call->keywordArgs[i].first == p.name) {
                                genExpr(call->keywordArgs[i].second);
                                usedKeywords[i] = true;
                                matched = true;
                                break;
                            }
                        }
                        if (!matched) {
                            body << "0";
                        }
                    }
                }

                if (varArgsParam) {
                    if (!firstArg)
                        body << ", ";
                    firstArg = false;
                    Type elemType = varArgsParam->paramType == Type::UNKNOWN
                                        ? Type::INT
                                        : varArgsParam->paramType;
                    body << "std::vector<" << typeToCpp(elemType) << ">{";
                    bool firstVar = true;
                    while (posIdx < call->args.size()) {
                        if (!firstVar)
                            body << ", ";
                        firstVar = false;
                        genExpr(call->args[posIdx++]);
                    }
                    body << "}";
                }

                if (kwArgsParam) {
                    if (!firstArg)
                        body << ", ";
                    Type valueType = kwArgsParam->paramType == Type::UNKNOWN
                                         ? Type::INT
                                         : kwArgsParam->paramType;
                    body << "std::map<std::string, " << typeToCpp(valueType) << ">{";
                    bool firstKw = true;
                    for (size_t i = 0; i < call->keywordArgs.size(); ++i) {
                        if (usedKeywords[i])
                            continue;
                        if (!firstKw)
                            body << ", ";
                        firstKw = false;
                        body << "{" << escapeString(call->keywordArgs[i].first) << ", ";
                        genExpr(call->keywordArgs[i].second);
                        body << "}";
                    }
                    body << "}";
                }
            }
            body << ")";
        }
    } else if (auto tupleLit = std::dynamic_pointer_cast<TupleLiteral>(expr)) {
        body << "std::make_tuple(";
        for (size_t i = 0; i < tupleLit->elements.size(); ++i) {
            if (i > 0)
                body << ", ";
            genExpr(tupleLit->elements[i]);
        }
        body << ")";
    } else if (auto setLit = std::dynamic_pointer_cast<SetLiteral>(expr)) {
        std::string elemTypeCpp = typeToCpp(setLit->elementType);
        body << "std::unordered_set<" << elemTypeCpp << ">{";
        for (size_t i = 0; i < setLit->elements.size(); ++i) {
            if (i > 0)
                body << ", ";
            genExpr(setLit->elements[i]);
        }
        body << "}";
    } else if (auto dictLit = std::dynamic_pointer_cast<DictLiteral>(expr)) {
        std::string keyTypeCpp = typeToCpp(dictLit->keyType);
        std::string valueTypeCpp = typeToCpp(dictLit->valueType);
        body << "std::map<" << keyTypeCpp << ", " << valueTypeCpp << ">{";
        for (size_t i = 0; i < dictLit->keys.size(); ++i) {
            if (i > 0)
                body << ", ";
            body << "{";
            genExpr(dictLit->keys[i]);
            body << ", ";
            genExpr(dictLit->values[i]);
            body << "}";
        }
        body << "}";
    } else if (auto newExpr = std::dynamic_pointer_cast<NewExpr>(expr)) {
        body << newExpr->className << "(";
        for (size_t i = 0; i < newExpr->args.size(); ++i) {
            if (i > 0)
                body << ", ";
            genExpr(newExpr->args[i]);
        }
        body << ")";
    } else if (auto memberAccess = std::dynamic_pointer_cast<MemberAccessExpr>(expr)) {
        if (auto moduleVar = std::dynamic_pointer_cast<VariableExpr>(memberAccess->object)) {
            std::string builtinModule = resolveBuiltinModuleName(moduleVar->name);
            if (builtinModule == "re") {
                if (memberAccess->member == "I" || memberAccess->member == "IGNORECASE") {
                    body << "pycpp_re_I";
                    return;
                }
                if (memberAccess->member == "M" || memberAccess->member == "MULTILINE") {
                    body << "pycpp_re_M";
                    return;
                }
                if (memberAccess->member == "S" || memberAccess->member == "DOTALL") {
                    body << "pycpp_re_S";
                    return;
                }
                if (memberAccess->member == "X" || memberAccess->member == "VERBOSE") {
                    body << "pycpp_re_X";
                    return;
                }
                if (memberAccess->member == "A" || memberAccess->member == "ASCII") {
                    body << "pycpp_re_A";
                    return;
                }
                if (memberAccess->member == "U" || memberAccess->member == "UNICODE") {
                    body << "pycpp_re_U";
                    return;
                }
            }
            if (builtinModule == "os") {
                if (memberAccess->member == "environ") {
                    body << "pycpp_os_environ()";
                    return;
                }
            }
        }
        genExpr(memberAccess->object);
        if (memberAccess->isPropertyAccess) {
            body << "." << memberAccess->member << "()";
        } else {
            body << "." << memberAccess->member;
        }
    } else if (auto listComp = std::dynamic_pointer_cast<ListComprehensionExpr>(expr)) {
        Type elemType = listComp->elementType == Type::UNKNOWN ? Type::INT : listComp->elementType;
        std::string elemTypeCpp = typeToCpp(elemType);
        body << "([&]() {\n";
        indentLevel++;
        body << indent() << "std::vector<" << elemTypeCpp << "> temp;\n";
        body << indent() << "for (auto " << listComp->varName << " : ";
        genExpr(listComp->iterable);
        body << ") {\n";
        indentLevel++;
        body << indent() << "temp.push_back(";
        genExpr(listComp->outputExpr);
        body << ");\n";
        indentLevel--;
        body << indent() << "}\n";
        body << indent() << "return temp;\n";
        indentLevel--;
        body << indent() << "})()";
    } else if (auto dictComp = std::dynamic_pointer_cast<DictComprehensionExpr>(expr)) {
        Type keyType = dictComp->keyType == Type::UNKNOWN ? Type::INT : dictComp->keyType;
        Type valueType = dictComp->valueType == Type::UNKNOWN ? Type::INT : dictComp->valueType;
        std::string keyTypeCpp = typeToCpp(keyType);
        std::string valueTypeCpp = typeToCpp(valueType);
        body << "([&]() {\n";
        indentLevel++;
        body << indent() << "std::map<" << keyTypeCpp << ", " << valueTypeCpp << "> temp;\n";
        body << indent() << "for (auto " << dictComp->varName << " : ";
        genExpr(dictComp->iterable);
        body << ") {\n";
        indentLevel++;
        body << indent() << "temp[";
        genExpr(dictComp->keyExpr);
        body << "] = ";
        genExpr(dictComp->valueExpr);
        body << ";\n";
        indentLevel--;
        body << indent() << "}\n";
        body << indent() << "return temp;\n";
        indentLevel--;
        body << indent() << "})()";
    } else if (auto rangeExpr = std::dynamic_pointer_cast<RangeExpr>(expr)) {
        body << "([&]() {\n";
        indentLevel++;
        body << indent() << "std::vector<int> __range;\n";
        body << indent() << "for (int __i = ";
        genExpr(rangeExpr->start);
        body << "; __i < ";
        genExpr(rangeExpr->end);
        body << "; __i += ";
        if (rangeExpr->step) {
            genExpr(rangeExpr->step);
        } else {
            body << "1";
        }
        body << ") {\n";
        indentLevel++;
        body << indent() << "__range.push_back(__i);\n";
        indentLevel--;
        body << indent() << "}\n";
        body << indent() << "return __range;\n";
        indentLevel--;
        body << indent() << "})()";
    } else if (auto indexExpr = std::dynamic_pointer_cast<IndexExpr>(expr)) {
        Type targetType = indexExpr->target->exprType;
        if (targetType == Type::STRING) {
            genExpr(indexExpr->target);
            body << ".substr(";
            genExpr(indexExpr->index);
            body << ")";
        } else if (targetType == Type::LIST || targetType == Type::TUPLE) {
            genExpr(indexExpr->target);
            body << "[";
            genExpr(indexExpr->index);
            body << "]";
        } else if (targetType == Type::DICT) {
            genExpr(indexExpr->target);
            body << "[";
            genExpr(indexExpr->index);
            body << "]";
        } else {
            genExpr(indexExpr->target);
            body << "[";
            genExpr(indexExpr->index);
            body << "]";
        }
    } else if (auto sliceExpr = std::dynamic_pointer_cast<SliceExpr>(expr)) {
        Type targetType = sliceExpr->target->exprType;
        if (targetType == Type::STRING) {
            body << "slice_string(";
            genExpr(sliceExpr->target);
            body << ", ";
            if (sliceExpr->start) {
                genExpr(sliceExpr->start);
            } else {
                body << "0";
            }
            body << ", ";
            if (sliceExpr->stop) {
                genExpr(sliceExpr->stop);
            } else {
                body << "2147483647";
            }
            body << ", ";
            if (sliceExpr->step) {
                genExpr(sliceExpr->step);
            } else {
                body << "1";
            }
            body << ")";
        } else if (targetType == Type::LIST) {
            body << "slice_vector(";
            genExpr(sliceExpr->target);
            body << ", ";
            if (sliceExpr->start) {
                genExpr(sliceExpr->start);
            } else {
                body << "0";
            }
            body << ", ";
            if (sliceExpr->stop) {
                genExpr(sliceExpr->stop);
            } else {
                body << "2147483647";
            }
            body << ", ";
            if (sliceExpr->step) {
                genExpr(sliceExpr->step);
            } else {
                body << "1";
            }
            body << ")";
        }
    } else if (auto methodCall = std::dynamic_pointer_cast<MethodCallExpr>(expr)) {
        if (auto moduleVar = std::dynamic_pointer_cast<VariableExpr>(methodCall->target)) {
            std::string builtinModule = resolveBuiltinModuleName(moduleVar->name);
            if (builtinModule == "os") {
                if (methodCall->methodName == "listdir" || methodCall->methodName == "list_dir") {
                    body << "pycpp_os_listdir(";
                    if (!methodCall->args.empty()) {
                        genExpr(methodCall->args[0]);
                    } else {
                        body << "\".\"";
                    }
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "makedirs") {
                    body << "pycpp_os_makedirs(";
                    genExpr(methodCall->args[0]);
                    if (methodCall->args.size() == 2) {
                        body << ", ";
                        genExpr(methodCall->args[1]);
                    } else {
                        body << ", false";
                    }
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "remove") {
                    body << "pycpp_os_remove(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "rename") {
                    body << "pycpp_os_rename(";
                    genExpr(methodCall->args[0]);
                    body << ", ";
                    genExpr(methodCall->args[1]);
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "stat") {
                    body << "pycpp_os_stat(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "getcwd") {
                    body << "pycpp_os_getcwd()";
                    return;
                }
                if (methodCall->methodName == "chdir") {
                    body << "pycpp_os_chdir(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
            }
            if (builtinModule == "path") {
                if (methodCall->methodName == "join") {
                    body << "pycpp_path_join(std::vector<std::string>{";
                    for (size_t i = 0; i < methodCall->args.size(); ++i) {
                        if (i > 0)
                            body << ", ";
                        genExpr(methodCall->args[i]);
                    }
                    body << "})";
                    return;
                }
                if (methodCall->methodName == "dirname") {
                    body << "pycpp_path_dirname(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "basename") {
                    body << "pycpp_path_basename(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "abspath") {
                    body << "pycpp_path_abspath(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "normpath") {
                    body << "pycpp_path_normpath(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "split") {
                    body << "pycpp_path_split(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "splitext") {
                    body << "pycpp_path_splitext(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "exists") {
                    body << "pycpp_path_exists(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "isfile") {
                    body << "pycpp_path_isfile(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "isdir") {
                    body << "pycpp_path_isdir(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "realpath") {
                    body << "pycpp_path_realpath(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "relpath") {
                    body << "pycpp_path_relpath(";
                    genExpr(methodCall->args[0]);
                    if (methodCall->args.size() >= 2) {
                        body << ", ";
                        genExpr(methodCall->args[1]);
                    } else {
                        body << ", \"\"";
                    }
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "isabs") {
                    body << "pycpp_path_isabs(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
            }
            if (builtinModule == "json") {
                if (methodCall->methodName == "dumps") {
                    body << "pycpp_json_dumps_map(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "loads") {
                    Type typedValue = isJsonScalarType(methodCall->elementType)
                                          ? methodCall->elementType
                                          : Type::STRING;
                    Type optionalInnerType = methodCall->optionalElementType;
                    std::shared_ptr<GenericType> nestedValueGeneric = nullptr;
                    if (typedValue == Type::LIST && methodCall->jsonValueGenericType &&
                        methodCall->jsonValueGenericType->baseType == Type::LIST) {
                        nestedValueGeneric = methodCall->jsonValueGenericType;
                    }
                    if (typedValue == Type::OPTIONAL && methodCall->jsonValueGenericType &&
                        methodCall->jsonValueGenericType->baseType == Type::OPTIONAL &&
                        !methodCall->jsonValueGenericType->nestedTypeArgs.empty()) {
                        nestedValueGeneric = methodCall->jsonValueGenericType->nestedTypeArgs[0];
                    }
                    body << "pycpp_json_loads_map_typed<"
                         << jsonScalarTypeToCpp(typedValue, optionalInnerType, nestedValueGeneric)
                         << ">(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
            }
            if (builtinModule == "re") {
                if (methodCall->methodName == "compile") {
                    body << "pycpp_re_compile_pattern(";
                    genExpr(methodCall->args[0]);
                    if (methodCall->args.size() >= 2) {
                        body << ", ";
                        genExpr(methodCall->args[1]);
                    }
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "match") {
                    if (methodCall->args.size() >= 3) {
                        body << "pycpp_re_module_match(";
                        genExpr(methodCall->args[0]);
                        body << ", ";
                        genExpr(methodCall->args[1]);
                        body << ", ";
                        genExpr(methodCall->args[2]);
                        body << ", ";
                        if (methodCall->args.size() >= 4) {
                            genExpr(methodCall->args[3]);
                        } else {
                            body << "-1";
                        }
                        body << ", ";
                        if (methodCall->args.size() >= 5) {
                            genExpr(methodCall->args[4]);
                        } else {
                            body << "0";
                        }
                        body << ")";
                    } else {
                        body << "pycpp_re_module_match(";
                        genExpr(methodCall->args[0]);
                        body << ", ";
                        genExpr(methodCall->args[1]);
                        body << ", 0, -1, 0";
                        body << ")";
                    }
                    return;
                }
                if (methodCall->methodName == "search") {
                    if (methodCall->args.size() >= 3) {
                        body << "pycpp_re_module_search(";
                        genExpr(methodCall->args[0]);
                        body << ", ";
                        genExpr(methodCall->args[1]);
                        body << ", ";
                        genExpr(methodCall->args[2]);
                        body << ", ";
                        if (methodCall->args.size() >= 4) {
                            genExpr(methodCall->args[3]);
                        } else {
                            body << "-1";
                        }
                        body << ", ";
                        if (methodCall->args.size() >= 5) {
                            genExpr(methodCall->args[4]);
                        } else {
                            body << "0";
                        }
                        body << ")";
                    } else {
                        body << "pycpp_re_module_search(";
                        genExpr(methodCall->args[0]);
                        body << ", ";
                        genExpr(methodCall->args[1]);
                        body << ", 0, -1, 0";
                        body << ")";
                    }
                    return;
                }
                if (methodCall->methodName == "fullmatch") {
                    if (methodCall->args.size() >= 3) {
                        body << "pycpp_re_module_fullmatch(";
                        genExpr(methodCall->args[0]);
                        body << ", ";
                        genExpr(methodCall->args[1]);
                        body << ", ";
                        genExpr(methodCall->args[2]);
                        body << ", ";
                        if (methodCall->args.size() >= 4) {
                            genExpr(methodCall->args[3]);
                        } else {
                            body << "-1";
                        }
                        body << ", ";
                        if (methodCall->args.size() >= 5) {
                            genExpr(methodCall->args[4]);
                        } else {
                            body << "0";
                        }
                        body << ")";
                    } else {
                        body << "pycpp_re_module_fullmatch(";
                        genExpr(methodCall->args[0]);
                        body << ", ";
                        genExpr(methodCall->args[1]);
                        body << ", 0, -1, 0";
                        body << ")";
                    }
                    return;
                }
                if (methodCall->methodName == "findall") {
                    if (methodCall->args.size() >= 3) {
                        body << "pycpp_re_findall_ex(";
                        genExpr(methodCall->args[0]);
                        body << ", ";
                        genExpr(methodCall->args[1]);
                        body << ", ";
                        genExpr(methodCall->args[2]);
                        body << ", ";
                        if (methodCall->args.size() >= 4) {
                            genExpr(methodCall->args[3]);
                        } else {
                            body << "-1";
                        }
                        body << ", ";
                        if (methodCall->args.size() >= 5) {
                            genExpr(methodCall->args[4]);
                        } else {
                            body << "0";
                        }
                        body << ")";
                    } else {
                        body << "pycpp_re_findall(";
                        genExpr(methodCall->args[0]);
                        body << ", ";
                        genExpr(methodCall->args[1]);
                        body << ", 0";
                        body << ")";
                    }
                    return;
                }
                if (methodCall->methodName == "finditer") {
                    if (methodCall->args.size() >= 3) {
                        body << "pycpp_re_module_finditer(";
                        genExpr(methodCall->args[0]);
                        body << ", ";
                        genExpr(methodCall->args[1]);
                        body << ", ";
                        genExpr(methodCall->args[2]);
                        body << ", ";
                        if (methodCall->args.size() >= 4) {
                            genExpr(methodCall->args[3]);
                        } else {
                            body << "-1";
                        }
                        body << ", ";
                        if (methodCall->args.size() >= 5) {
                            genExpr(methodCall->args[4]);
                        } else {
                            body << "0";
                        }
                        body << ")";
                    } else {
                        body << "pycpp_re_module_finditer(";
                        genExpr(methodCall->args[0]);
                        body << ", ";
                        genExpr(methodCall->args[1]);
                        body << ", 0, -1, 0";
                        body << ")";
                    }
                    return;
                }
                if (methodCall->methodName == "sub") {
                    if (methodCall->args.size() >= 4) {
                        body << "pycpp_re_sub_ex(";
                        genExpr(methodCall->args[0]);
                        body << ", ";
                        genExpr(methodCall->args[1]);
                        body << ", ";
                        genExpr(methodCall->args[2]);
                        body << ", ";
                        genExpr(methodCall->args[3]);
                        body << ", ";
                        if (methodCall->args.size() >= 5) {
                            genExpr(methodCall->args[4]);
                        } else {
                            body << "0";
                        }
                        body << ")";
                    } else {
                        body << "pycpp_re_sub(";
                        genExpr(methodCall->args[0]);
                        body << ", ";
                        genExpr(methodCall->args[1]);
                        body << ", ";
                        genExpr(methodCall->args[2]);
                        body << ")";
                    }
                    return;
                }
                if (methodCall->methodName == "split") {
                    if (methodCall->args.size() >= 3) {
                        body << "pycpp_re_split_ex(";
                        genExpr(methodCall->args[0]);
                        body << ", ";
                        genExpr(methodCall->args[1]);
                        body << ", ";
                        genExpr(methodCall->args[2]);
                        body << ", ";
                        if (methodCall->args.size() >= 4) {
                            genExpr(methodCall->args[3]);
                        } else {
                            body << "0";
                        }
                        body << ")";
                    } else {
                        body << "pycpp_re_split(";
                        genExpr(methodCall->args[0]);
                        body << ", ";
                        genExpr(methodCall->args[1]);
                        body << ")";
                    }
                    return;
                }
                if (methodCall->methodName == "escape") {
                    body << "pycpp_re_escape(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                    return;
                }
                if (methodCall->methodName == "purge") {
                    body << "pycpp_re_purge()";
                    return;
                }
            }
        }

        if (auto modulePath = std::dynamic_pointer_cast<MemberAccessExpr>(methodCall->target)) {
            if (modulePath->member == "path") {
                if (auto osVar = std::dynamic_pointer_cast<VariableExpr>(modulePath->object)) {
                    std::string builtinModule = resolveBuiltinModuleName(osVar->name);
                    if (builtinModule == "os") {
                        if (methodCall->methodName == "join") {
                            body << "pycpp_path_join(std::vector<std::string>{";
                            for (size_t i = 0; i < methodCall->args.size(); ++i) {
                                if (i > 0)
                                    body << ", ";
                                genExpr(methodCall->args[i]);
                            }
                            body << "})";
                            return;
                        }
                        if (methodCall->methodName == "dirname") {
                            body << "pycpp_path_dirname(";
                            genExpr(methodCall->args[0]);
                            body << ")";
                            return;
                        }
                        if (methodCall->methodName == "basename") {
                            body << "pycpp_path_basename(";
                            genExpr(methodCall->args[0]);
                            body << ")";
                            return;
                        }
                        if (methodCall->methodName == "abspath") {
                            body << "pycpp_path_abspath(";
                            genExpr(methodCall->args[0]);
                            body << ")";
                            return;
                        }
                        if (methodCall->methodName == "normpath") {
                            body << "pycpp_path_normpath(";
                            genExpr(methodCall->args[0]);
                            body << ")";
                            return;
                        }
                        if (methodCall->methodName == "split") {
                            body << "pycpp_path_split(";
                            genExpr(methodCall->args[0]);
                            body << ")";
                            return;
                        }
                        if (methodCall->methodName == "splitext") {
                            body << "pycpp_path_splitext(";
                            genExpr(methodCall->args[0]);
                            body << ")";
                            return;
                        }
                        if (methodCall->methodName == "exists") {
                            body << "pycpp_path_exists(";
                            genExpr(methodCall->args[0]);
                            body << ")";
                            return;
                        }
                        if (methodCall->methodName == "isfile") {
                            body << "pycpp_path_isfile(";
                            genExpr(methodCall->args[0]);
                            body << ")";
                            return;
                        }
                        if (methodCall->methodName == "isdir") {
                            body << "pycpp_path_isdir(";
                            genExpr(methodCall->args[0]);
                            body << ")";
                            return;
                        }
                        if (methodCall->methodName == "realpath") {
                            body << "pycpp_path_realpath(";
                            genExpr(methodCall->args[0]);
                            body << ")";
                            return;
                        }
                        if (methodCall->methodName == "relpath") {
                            body << "pycpp_path_relpath(";
                            genExpr(methodCall->args[0]);
                            if (methodCall->args.size() >= 2) {
                                body << ", ";
                                genExpr(methodCall->args[1]);
                            } else {
                                body << ", \"\"";
                            }
                            body << ")";
                            return;
                        }
                        if (methodCall->methodName == "isabs") {
                            body << "pycpp_path_isabs(";
                            genExpr(methodCall->args[0]);
                            body << ")";
                            return;
                        }
                    }
                }
            }
        }

        Type targetType = methodCall->target->exprType;

        if (targetType == Type::LIST) {
            if (methodCall->methodName == "extend") {
                body << "pycpp_list_extend(";
                genExpr(methodCall->target);
                body << ", ";
                genExpr(methodCall->args[0]);
                body << ")";
                return;
            }
            if (methodCall->methodName == "pop") {
                body << "pycpp_list_pop(";
                genExpr(methodCall->target);
                if (!methodCall->args.empty()) {
                    body << ", ";
                    genExpr(methodCall->args[0]);
                }
                body << ")";
                return;
            }
            if (methodCall->methodName == "remove") {
                body << "pycpp_list_remove(";
                genExpr(methodCall->target);
                body << ", ";
                genExpr(methodCall->args[0]);
                body << ")";
                return;
            }
            if (methodCall->methodName == "index") {
                body << "pycpp_list_index(";
                genExpr(methodCall->target);
                body << ", ";
                genExpr(methodCall->args[0]);
                body << ")";
                return;
            }
            if (methodCall->methodName == "count") {
                body << "pycpp_list_count(";
                genExpr(methodCall->target);
                body << ", ";
                genExpr(methodCall->args[0]);
                body << ")";
                return;
            }
            if (methodCall->methodName == "reverse") {
                body << "std::reverse(";
                genExpr(methodCall->target);
                body << ".begin(), ";
                genExpr(methodCall->target);
                body << ".end())";
                return;
            }
            if (methodCall->methodName == "sort") {
                body << "std::sort(";
                genExpr(methodCall->target);
                body << ".begin(), ";
                genExpr(methodCall->target);
                body << ".end())";
                return;
            }
            if (methodCall->methodName == "copy") {
                body << "pycpp_list_copy(";
                genExpr(methodCall->target);
                body << ")";
                return;
            }
        }
        if (targetType == Type::SET &&
            (methodCall->methodName == "union" || methodCall->methodName == "update")) {
            body << (methodCall->methodName == "union" ? "pycpp_set_union(" : "pycpp_set_update(");
            genExpr(methodCall->target);
            for (const auto& arg : methodCall->args) {
                body << ", ";
                genExpr(arg);
            }
            body << ")";
            return;
        }
        if (targetType == Type::SET && methodCall->methodName == "add") {
            genExpr(methodCall->target);
            body << ".insert(";
            genExpr(methodCall->args[0]);
            body << ")";
            return;
        }
        if (targetType == Type::SET && methodCall->methodName == "remove") {
            body << "pycpp_set_remove(";
            genExpr(methodCall->target);
            body << ", ";
            genExpr(methodCall->args[0]);
            body << ")";
            return;
        }
        if (targetType == Type::DICT && methodCall->methodName == "update") {
            body << "pycpp_dict_update(";
            genExpr(methodCall->target);
            body << ", ";
            genExpr(methodCall->args[0]);
            body << ")";
            return;
        }
        if (targetType == Type::DICT && methodCall->methodName == "pop") {
            body << "pycpp_dict_pop(";
            genExpr(methodCall->target);
            body << ", ";
            genExpr(methodCall->args[0]);
            if (methodCall->args.size() >= 2) {
                body << ", ";
                genExpr(methodCall->args[1]);
            }
            body << ")";
            return;
        }

        if (targetType == Type::STRING) {
            if (methodCall->methodName == "split") {
                body << "split(";
                genExpr(methodCall->target);
                if (methodCall->args.size() > 0) {
                    body << ", ";
                    genExpr(methodCall->args[0]);
                }
                body << ")";
            } else if (methodCall->methodName == "join") {
                body << "join(";
                genExpr(methodCall->target);
                body << ", ";
                genExpr(methodCall->args[0]);
                body << ")";
            } else if (methodCall->methodName == "strip") {
                body << "strip(";
                genExpr(methodCall->target);
                body << ")";
            } else {
                genExpr(methodCall->target);
                body << "." << methodCall->methodName << "(";
                for (size_t i = 0; i < methodCall->args.size(); ++i) {
                    if (i > 0)
                        body << ", ";
                    genExpr(methodCall->args[i]);
                }
                body << ")";
            }
        } else {
            genExpr(methodCall->target);
            body << (methodCall->isClassCall ? "::" : ".");
            if (targetType == Type::LIST) {
                if (methodCall->methodName == "append") {
                    body << "push_back(";
                    genExpr(methodCall->args[0]);
                    body << ")";
                } else if (methodCall->methodName == "insert") {
                    body << "insert(";
                    body << "begin() + ";
                    genExpr(methodCall->args[0]);
                    body << ", ";
                    genExpr(methodCall->args[1]);
                    body << ")";
                } else if (methodCall->methodName == "clear") {
                    body << "clear()";
                } else {
                    body << methodCall->methodName << "(";
                    for (size_t i = 0; i < methodCall->args.size(); ++i) {
                        if (i > 0)
                            body << ", ";
                        genExpr(methodCall->args[i]);
                    }
                    body << ")";
                }
            } else if (targetType == Type::SET) {
                body << methodCall->methodName << "(";
                for (size_t i = 0; i < methodCall->args.size(); ++i) {
                    if (i > 0)
                        body << ", ";
                    genExpr(methodCall->args[i]);
                }
                body << ")";
            } else if (targetType == Type::DICT) {
                if (methodCall->methodName == "get") {
                    body << "count(";
                    genExpr(methodCall->args[0]);
                    body << ") ? ";
                    genExpr(methodCall->target);
                    body << "[";
                    genExpr(methodCall->args[0]);
                    body << "] : ";
                    if (methodCall->args.size() >= 2) {
                        genExpr(methodCall->args[1]);
                    } else {
                        body << "0";
                    }
                } else {
                    body << methodCall->methodName << "(";
                    for (size_t i = 0; i < methodCall->args.size(); ++i) {
                        if (i > 0)
                            body << ", ";
                        genExpr(methodCall->args[i]);
                    }
                    body << ")";
                }
            } else {
                if (targetType == Type::UNKNOWN) {
                    genExpr(methodCall->target);
                    body << "." << methodCall->methodName << "(";
                    for (size_t i = 0; i < methodCall->args.size(); ++i) {
                        if (i > 0)
                            body << ", ";
                        genExpr(methodCall->args[i]);
                    }
                    body << ")";
                    return;
                }
                body << methodCall->methodName << "(";
                for (size_t i = 0; i < methodCall->args.size(); ++i) {
                    if (i > 0)
                        body << ", ";
                    genExpr(methodCall->args[i]);
                }
                body << ")";
            }
        }
    }
}

void CodeGenerator::genIfChain(const std::shared_ptr<IfStmt>& ifStmt) {
    body << indent() << "} else if (";
    genExpr(ifStmt->condition);
    body << ") {\n";
    indentLevel++;
    genStmt(ifStmt->thenBranch);
    indentLevel--;

    if (ifStmt->elseBranch) {
        auto nestedIf = std::dynamic_pointer_cast<IfStmt>(ifStmt->elseBranch);
        if (nestedIf) {
            genIfChain(nestedIf);
        } else {
            emit("} else {");
            indentLevel++;
            genStmt(ifStmt->elseBranch);
            indentLevel--;
            emit("}");
        }
    } else {
        emit("}");
    }
}
