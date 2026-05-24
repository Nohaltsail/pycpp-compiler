#include "semantic.h"

#include <iostream>

namespace {
bool hasDecorator(const std::shared_ptr<FunctionDef>& func, const std::string& name) {
    for (const auto& decorator : func->decorators) {
        if (decorator == name) {
            return true;
        }
    }
    return false;
}

bool endsWith(const std::string& value, const std::string& suffix) {
    if (value.size() < suffix.size()) {
        return false;
    }
    return value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0;
}

std::string propertySetterTarget(const std::string& decorator) {
    const std::string suffix = ".setter";
    if (!endsWith(decorator, suffix)) {
        return "";
    }
    return decorator.substr(0, decorator.size() - suffix.size());
}

std::shared_ptr<FunctionDef> findMethodByName(const std::shared_ptr<ClassDef>& cls,
                                              const std::string& name) {
    for (const auto& method : cls->methods) {
        if (method->name == name) {
            return method;
        }
    }
    return nullptr;
}

bool containsReturnStmt(const StmtPtr& stmt) {
    if (!stmt) {
        return false;
    }
    if (std::dynamic_pointer_cast<ReturnStmt>(stmt)) {
        return true;
    }
    if (auto block = std::dynamic_pointer_cast<BlockStmt>(stmt)) {
        for (const auto& nested : block->statements) {
            if (containsReturnStmt(nested)) {
                return true;
            }
        }
        return false;
    }
    if (auto ifStmt = std::dynamic_pointer_cast<IfStmt>(stmt)) {
        return containsReturnStmt(ifStmt->thenBranch) || containsReturnStmt(ifStmt->elseBranch);
    }
    if (auto whileStmt = std::dynamic_pointer_cast<WhileStmt>(stmt)) {
        return containsReturnStmt(whileStmt->body);
    }
    if (auto forStmt = std::dynamic_pointer_cast<ForLoopStmt>(stmt)) {
        return containsReturnStmt(forStmt->body);
    }
    if (auto tryStmt = std::dynamic_pointer_cast<TryExceptStmt>(stmt)) {
        return containsReturnStmt(tryStmt->tryBody) || containsReturnStmt(tryStmt->exceptBody) ||
               containsReturnStmt(tryStmt->finallyBody);
    }
    if (auto withStmt = std::dynamic_pointer_cast<WithStmt>(stmt)) {
        return containsReturnStmt(withStmt->body);
    }
    return false;
}

bool isTypeMatch(Type expected, Type actual) {
    if (expected == Type::UNKNOWN || actual == Type::UNKNOWN) {
        return true;
    }
    return expected == actual;
}

bool isNumericType(Type t) {
    return t == Type::INT || t == Type::FLOAT;
}

bool tupleContainsCompatibleType(const std::shared_ptr<GenericType>& tupleGeneric, Type needle) {
    if (!tupleGeneric || tupleGeneric->baseType != Type::TUPLE) {
        return true;
    }
    if (tupleGeneric->typeArgs.empty()) {
        return true;
    }
    for (Type elementType : tupleGeneric->typeArgs) {
        if (elementType == Type::UNKNOWN || needle == Type::UNKNOWN ||
            isTypeMatch(elementType, needle)) {
            return true;
        }
    }
    return false;
}

bool isSupportedOpenMode(const std::string& mode) {
    return mode == "r" || mode == "w" || mode == "a" || mode == "x" || mode == "r+" ||
           mode == "w+" || mode == "a+" || mode == "x+";
}

bool isBuiltinModuleName(const std::string& name) {
    return name == "json" || name == "re" || name == "os" || name == "path";
}

bool isJsonScalarType(Type t) {
    return t == Type::STRING || t == Type::INT || t == Type::FLOAT || t == Type::BOOL ||
           t == Type::LIST || t == Type::OPTIONAL;
}

bool isJsonPrimitiveScalar(Type t) {
    return t == Type::STRING || t == Type::INT || t == Type::FLOAT || t == Type::BOOL;
}

bool isJsonListElementType(Type t) {
    return t == Type::STRING || t == Type::INT || t == Type::FLOAT || t == Type::BOOL;
}

std::shared_ptr<GenericType> getNestedTypeArg(const std::shared_ptr<GenericType>& genericType,
                                              size_t index) {
    if (!genericType || index >= genericType->nestedTypeArgs.size()) {
        return nullptr;
    }
    return genericType->nestedTypeArgs[index];
}

bool tryAnnotateJsonLoadsTypedValue(const ExprPtr& expr,
                                    const std::shared_ptr<GenericType>& targetGeneric,
                                    std::string* error) {
    auto methodCall = std::dynamic_pointer_cast<MethodCallExpr>(expr);
    if (!methodCall) {
        return false;
    }
    auto moduleVar = std::dynamic_pointer_cast<VariableExpr>(methodCall->target);
    if (!moduleVar || moduleVar->name != "json" || methodCall->methodName != "loads") {
        return false;
    }

    if (!targetGeneric || targetGeneric->baseType != Type::DICT ||
        targetGeneric->typeArgs.size() != 2) {
        if (error)
            *error = "Typed json.loads target must be annotated as dict[str, T]";
        return true;
    }
    if (targetGeneric->typeArgs[0] != Type::STRING) {
        if (error)
            *error = "Typed json.loads target key type must be str";
        return true;
    }

    Type valueType = targetGeneric->typeArgs[1];
    if (!isJsonScalarType(valueType)) {
        if (error)
            *error = "Typed json.loads target value type must be "
                     "str/int/float/bool/list[str|int|float|bool]/Optional";
        return true;
    }

    methodCall->elementType = valueType;
    methodCall->optionalElementType = Type::UNKNOWN;
    methodCall->jsonValueGenericType = nullptr;
    if (valueType == Type::LIST) {
        auto listGeneric = getNestedTypeArg(targetGeneric, 1);
        if (!listGeneric || listGeneric->baseType != Type::LIST ||
            listGeneric->typeArgs.size() != 1 || !isJsonListElementType(listGeneric->typeArgs[0])) {
            if (error)
                *error = "Typed json.loads list target value type must be list[str/int/float/bool]";
            return true;
        }
        methodCall->jsonValueGenericType = listGeneric;
    } else if (valueType == Type::OPTIONAL) {
        auto optionalGeneric = getNestedTypeArg(targetGeneric, 1);
        if (!optionalGeneric || optionalGeneric->baseType != Type::OPTIONAL ||
            optionalGeneric->typeArgs.size() != 1) {
            if (error)
                *error = "Typed json.loads Optional target must be Optional[T]";
            return true;
        }
        Type optionalInnerType = optionalGeneric->typeArgs[0];
        if (isJsonPrimitiveScalar(optionalInnerType)) {
            methodCall->optionalElementType = optionalInnerType;
        } else if (optionalInnerType == Type::LIST) {
            auto listGeneric = getNestedTypeArg(optionalGeneric, 0);
            if (!listGeneric || listGeneric->baseType != Type::LIST ||
                listGeneric->typeArgs.size() != 1 ||
                !isJsonListElementType(listGeneric->typeArgs[0])) {
                if (error)
                    *error = "Typed json.loads Optional target inner type must be "
                             "str/int/float/bool or list[str/int/float/bool]";
                return true;
            }
            methodCall->optionalElementType = Type::LIST;
        } else {
            if (error)
                *error = "Typed json.loads Optional target inner type must be str/int/float/bool "
                         "or list[str/int/float/bool]";
            return true;
        }
        methodCall->jsonValueGenericType = optionalGeneric;
    } else {
        methodCall->jsonValueGenericType = getNestedTypeArg(targetGeneric, 1);
    }

    if (error)
        error->clear();
    return true;
}

bool isGenericArgCompatible(const std::shared_ptr<GenericType>& expectedGeneric, Type expectedBase,
                            const std::shared_ptr<GenericType>& actualGeneric, Type actualType) {
    if (!expectedGeneric) {
        return isTypeMatch(expectedBase, actualType);
    }

    if (expectedGeneric->baseType == Type::OPTIONAL) {
        Type expectedInnerType =
            expectedGeneric->typeArgs.empty() ? Type::UNKNOWN : expectedGeneric->typeArgs[0];
        auto expectedInnerGeneric = getNestedTypeArg(expectedGeneric, 0);

        if (actualType == Type::NONE) {
            return true;
        }

        if (actualType == Type::OPTIONAL) {
            if (!actualGeneric) {
                return true;
            }
            if (actualGeneric->baseType != Type::OPTIONAL) {
                return false;
            }
            if (expectedInnerGeneric) {
                auto actualInnerGeneric = getNestedTypeArg(actualGeneric, 0);
                if (!actualInnerGeneric) {
                    return false;
                }
                return isGenericArgCompatible(expectedInnerGeneric, expectedInnerType,
                                              actualInnerGeneric, actualInnerGeneric->baseType);
            }
            if (!actualGeneric->typeArgs.empty()) {
                return isTypeMatch(expectedInnerType, actualGeneric->typeArgs[0]);
            }
            return true;
        }

        if (actualType != expectedInnerType && actualType != Type::UNKNOWN) {
            return false;
        }

        if (expectedInnerGeneric) {
            if (!actualGeneric) {
                return false;
            }
            return isGenericArgCompatible(expectedInnerGeneric, expectedInnerType, actualGeneric,
                                          actualType);
        }
        return true;
    }

    if (!isTypeMatch(expectedGeneric->baseType, actualType)) {
        return false;
    }

    if (!actualGeneric) {
        return true;
    }
    if (actualGeneric->baseType != expectedGeneric->baseType) {
        return false;
    }
    if (actualGeneric->typeArgs.size() != expectedGeneric->typeArgs.size()) {
        return false;
    }
    for (size_t i = 0; i < expectedGeneric->typeArgs.size(); ++i) {
        if (!isTypeMatch(expectedGeneric->typeArgs[i], actualGeneric->typeArgs[i])) {
            return false;
        }

        auto expectedNested = getNestedTypeArg(expectedGeneric, i);
        if (expectedNested) {
            auto actualNested = getNestedTypeArg(actualGeneric, i);
            if (!actualNested) {
                return false;
            }
            if (!isGenericArgCompatible(expectedNested, expectedNested->baseType, actualNested,
                                        actualNested->baseType)) {
                return false;
            }
        }
    }
    return true;
}

std::string formatTypeWithGeneric(Type baseType, const std::shared_ptr<GenericType>& genericType) {
    if (!genericType) {
        return typeToString(baseType);
    }

    std::string result = typeToString(genericType->baseType);
    if (!genericType->typeArgs.empty()) {
        result += "[";
        for (size_t i = 0; i < genericType->typeArgs.size(); ++i) {
            if (i > 0) {
                result += ", ";
            }
            auto nestedArg = getNestedTypeArg(genericType, i);
            if (nestedArg) {
                result += formatTypeWithGeneric(nestedArg->baseType, nestedArg);
            } else {
                result += typeToString(genericType->typeArgs[i]);
            }
        }
        result += "]";
    }
    return result;
}
} // namespace

void SemanticAnalyzer::analyze(const std::shared_ptr<Program>& program) {
    scopes.clear();
    importedBuiltinModules.clear();
    builtinAliasToModule.clear();
    classTable.clear();
    functionTable.clear();
    functionScopeIndices.clear();
    globalDirectiveStack.clear();
    nonlocalDirectiveStack.clear();
    localDirectiveStack.clear();
    enterScope();

    for (const auto& imp : program->imports) {
        if (imp.type == ImportType::SIMPLE && isBuiltinModuleName(imp.module)) {
            importedBuiltinModules.insert(imp.module);
            if (!imp.items.empty() && !imp.items[0].alias.empty()) {
                builtinAliasToModule[imp.items[0].alias] = imp.module;
            }
        }
    }

    // 第一遍：注册所有类定义
    for (auto& cls : program->classes) {
        if (classTable.find(cls->name) != classTable.end()) {
            throw SemanticError("Redefinition of class: " + cls->name);
        }
        classTable[cls->name] = cls;

        Symbol sym(cls->name, Type::UNKNOWN, false, true);
        declare(sym);
    }

    // 第二遍：注册所有函数签名
    for (auto& func : program->functions) {
        functionTable[func->name] = func;
        Symbol sym(func->name, Type::VOID, true);
        sym.returnType = func->returnType;
        sym.returnGenericType = func->returnGenericType;
        sym.isAsync = func->isAsync;
        for (auto& p : func->params) {
            if (p.isVarArgs) {
                sym.hasVarArgs = true;
                sym.varArgsElementType = p.paramType;
            } else if (p.isKwArgs) {
                sym.hasKwArgs = true;
                sym.kwArgsValueType = p.paramType;
            } else {
                sym.paramTypes.push_back(p.paramType);
                sym.paramGenericTypes.push_back(p.genericType);
                sym.paramNames.push_back(p.name);
            }
        }
        declare(sym);
    }

    // 第三遍：分析类方法
    for (auto& cls : program->classes) {
        analyzeClass(cls);
    }

    // 第四遍：分析函数体
    for (auto& func : program->functions) {
        analyzeFunction(func);
    }

    // 检查 main 函数
    if (!lookup("main")) {
        throw SemanticError("No 'main' function defined");
    }

    exitScope();
}

void SemanticAnalyzer::enterScope() {
    scopes.emplace_back();
}

void SemanticAnalyzer::exitScope() {
    scopes.pop_back();
}

void SemanticAnalyzer::declare(const Symbol& sym) {
    if (!scopes.empty()) {
        auto& scope = scopes.back();
        if (scope.find(sym.name) != scope.end()) {
            throw SemanticError("Redeclaration of symbol: " + sym.name);
        }
        scope[sym.name] = sym;
    }
}

Symbol* SemanticAnalyzer::declareInScope(const Symbol& sym, size_t scopeIndex) {
    if (scopeIndex >= scopes.size()) {
        return nullptr;
    }
    auto& scope = scopes[scopeIndex];
    auto it = scope.find(sym.name);
    if (it != scope.end()) {
        throw SemanticError("Redeclaration of symbol: " + sym.name);
    }
    auto inserted = scope.emplace(sym.name, sym);
    return &(inserted.first->second);
}

Symbol* SemanticAnalyzer::lookup(const std::string& name) {
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
        auto found = it->find(name);
        if (found != it->end()) {
            return &(found->second);
        }
    }
    return nullptr;
}

Symbol* SemanticAnalyzer::lookupInScopeRange(const std::string& name, size_t start,
                                             size_t endInclusive) {
    if (scopes.empty() || start >= scopes.size()) {
        return nullptr;
    }
    if (endInclusive >= scopes.size()) {
        endInclusive = scopes.size() - 1;
    }
    if (start > endInclusive) {
        return nullptr;
    }
    for (size_t i = endInclusive + 1; i-- > start;) {
        auto found = scopes[i].find(name);
        if (found != scopes[i].end()) {
            return &(found->second);
        }
        if (i == start)
            break;
    }
    return nullptr;
}

Symbol* SemanticAnalyzer::lookupVariableWithDirectives(const std::string& name) {
    if (functionScopeIndices.empty()) {
        return lookup(name);
    }

    const auto& globals = globalDirectiveStack.back();
    const auto& nonlocals = nonlocalDirectiveStack.back();
    const auto& locals = localDirectiveStack.back();
    size_t functionScope = functionScopeIndices.back();

    if (globals.find(name) != globals.end()) {
        auto found = scopes[0].find(name);
        return found == scopes[0].end() ? nullptr : &(found->second);
    }

    if (nonlocals.find(name) != nonlocals.end()) {
        if (functionScope == 0)
            return nullptr;
        return lookupInScopeRange(name, 1, functionScope - 1);
    }

    if (locals.find(name) != locals.end()) {
        return lookupInScopeRange(name, functionScope, scopes.size() - 1);
    }

    return lookup(name);
}

Symbol* SemanticAnalyzer::lookupAssignmentTarget(const std::string& name, bool* forceGlobal,
                                                 bool* forceLocal, bool* forceNonlocal,
                                                 size_t* nonlocalScopeIndex) {
    if (forceGlobal)
        *forceGlobal = false;
    if (forceLocal)
        *forceLocal = false;
    if (forceNonlocal)
        *forceNonlocal = false;
    if (nonlocalScopeIndex)
        *nonlocalScopeIndex = 0;

    if (functionScopeIndices.empty()) {
        return lookup(name);
    }

    const auto& globals = globalDirectiveStack.back();
    const auto& nonlocals = nonlocalDirectiveStack.back();
    const auto& locals = localDirectiveStack.back();
    size_t functionScope = functionScopeIndices.back();

    if (globals.find(name) != globals.end()) {
        if (forceGlobal)
            *forceGlobal = true;
        auto found = scopes[0].find(name);
        return found == scopes[0].end() ? nullptr : &(found->second);
    }

    if (nonlocals.find(name) != nonlocals.end()) {
        if (forceNonlocal)
            *forceNonlocal = true;
        if (functionScope == 0)
            return nullptr;
        for (size_t i = functionScope; i-- > 1;) {
            auto found = scopes[i].find(name);
            if (found != scopes[i].end()) {
                if (nonlocalScopeIndex)
                    *nonlocalScopeIndex = i;
                return &(found->second);
            }
        }
        return nullptr;
    }

    if (locals.find(name) != locals.end()) {
        if (forceLocal)
            *forceLocal = true;
        return lookupInScopeRange(name, functionScope, scopes.size() - 1);
    }

    return lookup(name);
}

bool SemanticAnalyzer::eraseSymbolInScope(size_t scopeIndex, const std::string& name) {
    if (scopeIndex >= scopes.size()) {
        return false;
    }
    return scopes[scopeIndex].erase(name) > 0;
}

bool SemanticAnalyzer::eraseVariableWithDirectives(const std::string& name) {
    if (functionScopeIndices.empty()) {
        for (size_t i = scopes.size(); i-- > 0;) {
            if (eraseSymbolInScope(i, name))
                return true;
        }
        return false;
    }

    const auto& globals = globalDirectiveStack.back();
    const auto& nonlocals = nonlocalDirectiveStack.back();
    const auto& locals = localDirectiveStack.back();
    size_t functionScope = functionScopeIndices.back();

    if (globals.find(name) != globals.end()) {
        return eraseSymbolInScope(0, name);
    }

    if (nonlocals.find(name) != nonlocals.end()) {
        if (functionScope == 0)
            return false;
        for (size_t i = functionScope; i-- > 1;) {
            if (eraseSymbolInScope(i, name))
                return true;
        }
        return false;
    }

    if (locals.find(name) != locals.end()) {
        for (size_t i = scopes.size(); i-- > functionScope;) {
            if (eraseSymbolInScope(i, name))
                return true;
        }
        return false;
    }

    for (size_t i = scopes.size(); i-- > 0;) {
        if (eraseSymbolInScope(i, name))
            return true;
    }
    return false;
}

void SemanticAnalyzer::analyzeFunction(const std::shared_ptr<FunctionDef>& func,
                                       const std::string& className) {
    enterScope();
    functionScopeIndices.push_back(scopes.size() - 1);
    globalDirectiveStack.emplace_back();
    nonlocalDirectiveStack.emplace_back();
    localDirectiveStack.emplace_back();

    for (const auto& decorator : func->decorators) {
        if (decorator == "staticmethod") {
            if (className.empty()) {
                throw SemanticError("'@staticmethod' is only allowed on class methods");
            }
            continue;
        }
        if (decorator == "classmethod") {
            if (className.empty()) {
                throw SemanticError("'@classmethod' is only allowed on class methods");
            }
            continue;
        }
        if (decorator == "property") {
            if (className.empty()) {
                throw SemanticError("'@property' is only allowed on class methods");
            }
            continue;
        }
        std::string setterTarget = propertySetterTarget(decorator);
        if (!setterTarget.empty()) {
            if (className.empty()) {
                throw SemanticError("'@" + decorator + "' is only allowed on class methods");
            }
            continue;
        }
        if (decorator.find('.') != std::string::npos) {
            throw SemanticError("Unsupported decorator '@" + decorator + "'");
        }

        Symbol* decoratorSym = lookup(decorator);
        if (!decoratorSym || !decoratorSym->isFunction) {
            throw SemanticError("Decorator '@" + decorator + "' on function '" + func->name +
                                "' is not a function");
        }
        if (decoratorSym->paramTypes.size() != 1) {
            throw SemanticError("Decorator '@" + decorator + "' must take exactly one argument");
        }

        Type decoratedReturnType =
            func->returnType == Type::UNKNOWN ? Type::VOID : func->returnType;
        if (decoratedReturnType == Type::VOID) {
            throw SemanticError("Decorator '@" + decorator + "' requires decorated function '" +
                                func->name + "' to have a non-void return type");
        }

        Type inputType = decoratorSym->paramTypes[0];
        if (inputType != Type::UNKNOWN && inputType != decoratedReturnType) {
            throw SemanticError("Decorator '@" + decorator + "' input type mismatch on function '" +
                                func->name + "'");
        }

        if (decoratorSym->returnType != Type::UNKNOWN &&
            decoratorSym->returnType != decoratedReturnType) {
            throw SemanticError("Decorator '@" + decorator +
                                "' return type mismatch on function '" + func->name + "'");
        }
    }

    Type funcReturnType = func->returnType;
    if (funcReturnType == Type::UNKNOWN) {
        funcReturnType = Type::VOID;
    }
    Type prevReturnType = currentReturnType;
    auto prevReturnGenericType = currentReturnGenericType;
    bool prevIsAsync = currentFunctionIsAsync;
    bool prevHasYield = currentFunctionHasYield;
    Type prevYieldType = currentYieldElementType;
    currentFunctionIsAsync = func->isAsync;
    currentFunctionHasYield = false;
    currentYieldElementType = Type::UNKNOWN;
    currentReturnType = funcReturnType;
    currentReturnGenericType = func->returnGenericType;

    for (auto& p : func->params) {
        if (p.isVarArgs) {
            Type elemType = p.paramType == Type::UNKNOWN ? Type::INT : p.paramType;
            auto listType = std::make_shared<GenericType>(Type::LIST, std::vector<Type>{elemType});
            Symbol sym{p.name, Type::LIST, false, false, false, listType, ""};
            declare(sym);
            continue;
        }
        if (p.isKwArgs) {
            Type valueType = p.paramType == Type::UNKNOWN ? Type::INT : p.paramType;
            auto dictType = std::make_shared<GenericType>(
                Type::DICT, std::vector<Type>{Type::STRING, valueType});
            Symbol sym{p.name, Type::DICT, false, false, false, dictType, ""};
            declare(sym);
            continue;
        }

        Type paramType = p.paramType;
        bool isSelfParam = (!className.empty() && p.name == "self");
        bool isClsParam = (!className.empty() && func->isClassMethod && p.name == "cls");
        if (paramType == Type::UNKNOWN) {
            if (isSelfParam || isClsParam) {
                paramType = Type::UNKNOWN;
            } else if (func->name == "__init__") {
                paramType = Type::INT;
            } else {
                throw SemanticError("Cannot infer type for parameter '" + p.name + "'");
            }
        }
        Symbol sym{p.name,
                   paramType,
                   false,
                   false,
                   (isSelfParam || isClsParam),
                   p.genericType,
                   (isSelfParam || isClsParam) ? className : ""};
        declare(sym);
    }

    analyzeStmt(func->body);

    if (currentFunctionHasYield) {
        if (func->name == "__init__") {
            throw SemanticError("'yield' is not allowed inside __init__");
        }
        if (func->name == "main") {
            throw SemanticError("'yield' is not allowed inside main");
        }
        if (func->returnType != Type::VOID && func->returnType != Type::UNKNOWN &&
            func->returnType != Type::LIST) {
            throw SemanticError("Generator function '" + func->name +
                                "' must have return type list or no annotation");
        }
        func->isGenerator = true;
        if (currentYieldElementType == Type::UNKNOWN) {
            currentYieldElementType = Type::INT;
        }
        func->yieldElementType = currentYieldElementType;
        func->returnType = Type::LIST;
        func->returnGenericType =
            std::make_shared<GenericType>(Type::LIST, std::vector<Type>{currentYieldElementType});
        if (Symbol* fnSym = lookup(func->name)) {
            fnSym->returnType = Type::LIST;
            fnSym->returnGenericType = func->returnGenericType;
        }
    } else {
        func->isGenerator = false;
        func->yieldElementType = Type::UNKNOWN;
    }

    currentReturnType = prevReturnType;
    currentReturnGenericType = prevReturnGenericType;
    currentFunctionIsAsync = prevIsAsync;
    currentFunctionHasYield = prevHasYield;
    currentYieldElementType = prevYieldType;
    functionScopeIndices.pop_back();
    globalDirectiveStack.pop_back();
    nonlocalDirectiveStack.pop_back();
    localDirectiveStack.pop_back();
    exitScope();
}

void SemanticAnalyzer::analyzeClass(const std::shared_ptr<ClassDef>& cls) {
    // 如果使用继承，验证基类存在
    if (!cls->baseClass.empty()) {
        if (classTable.find(cls->baseClass) == classTable.end()) {
            throw SemanticError("Base class '" + cls->baseClass + "' not found for class '" +
                                cls->name + "'");
        }
    }

    enterScope();

    for (auto& attr : cls->attributes) {
        if (attr.paramType == Type::UNKNOWN) {
            throw SemanticError("Cannot infer type for class attribute '" + attr.name + "'");
        }
        Symbol sym{attr.name, attr.paramType, false, false};
        declare(sym);
    }

    for (auto& method : cls->methods) {
        // 检查静态方法不包含 'self' 参数
        if (method->isStatic && !method->params.empty() && method->params[0].name == "self") {
            throw SemanticError("Static method '" + method->name + "' in class '" + cls->name +
                                "' should not have 'self' parameter");
        }
        if (method->isClassMethod) {
            if (method->params.empty() || method->params[0].name != "cls") {
                throw SemanticError("Class method '" + method->name + "' in class '" + cls->name +
                                    "' must have 'cls' as first parameter");
            }
        }
        bool isProperty = hasDecorator(method, "property");
        std::string setterTarget;
        for (const auto& decorator : method->decorators) {
            std::string parsedTarget = propertySetterTarget(decorator);
            if (!parsedTarget.empty()) {
                setterTarget = parsedTarget;
                break;
            }
        }
        if (isProperty) {
            if (method->isStatic || method->isClassMethod) {
                throw SemanticError("Property '" + method->name + "' in class '" + cls->name +
                                    "' cannot be static/classmethod");
            }
            if (method->params.size() != 1 || method->params[0].name != "self") {
                throw SemanticError("Property '" + method->name + "' in class '" + cls->name +
                                    "' must have only 'self' parameter");
            }
            if (method->returnType == Type::VOID) {
                throw SemanticError("Property '" + method->name + "' in class '" + cls->name +
                                    "' must return a value");
            }
        }
        if (!setterTarget.empty()) {
            if (method->isStatic || method->isClassMethod) {
                throw SemanticError("Property setter '" + method->name + "' in class '" +
                                    cls->name + "' cannot be static/classmethod");
            }
            if (method->params.size() != 2 || method->params[0].name != "self") {
                throw SemanticError("Property setter '" + method->name + "' in class '" +
                                    cls->name + "' must have parameters (self, value)");
            }
            if (method->returnType != Type::VOID) {
                throw SemanticError("Property setter '" + method->name + "' in class '" +
                                    cls->name + "' must return void");
            }
            if (setterTarget != method->name) {
                throw SemanticError("Decorator '@" + setterTarget +
                                    ".setter' must decorate method '" + setterTarget + "'");
            }

            bool getterFound = false;
            for (const auto& other : cls->methods) {
                if (other->name == setterTarget && hasDecorator(other, "property")) {
                    getterFound = true;
                    break;
                }
            }
            if (!getterFound) {
                throw SemanticError("Property setter '" + method->name +
                                    "' has no matching '@property' getter in class '" + cls->name +
                                    "'");
            }
        }
        analyzeFunction(method, cls->name);
    }

    exitScope();
}

void SemanticAnalyzer::analyzeStmt(const StmtPtr& stmt) {
    if (auto block = std::dynamic_pointer_cast<BlockStmt>(stmt)) {
        enterScope();
        for (auto& s : block->statements) {
            analyzeStmt(s);
        }
        exitScope();
    } else if (auto nestedFuncStmt = std::dynamic_pointer_cast<NestedFunctionDefStmt>(stmt)) {
        auto nested = nestedFuncStmt->function;
        if (!nested->decorators.empty()) {
            throw SemanticError("Decorators on nested functions are not supported yet: " +
                                nested->name);
        }

        Symbol sym(nested->name, Type::VOID, true);
        sym.returnType = nested->returnType;
        sym.returnGenericType = nested->returnGenericType;
        sym.isAsync = nested->isAsync;
        for (auto& p : nested->params) {
            if (p.isVarArgs) {
                sym.hasVarArgs = true;
                sym.varArgsElementType = p.paramType;
            } else if (p.isKwArgs) {
                sym.hasKwArgs = true;
                sym.kwArgsValueType = p.paramType;
            } else {
                sym.paramTypes.push_back(p.paramType);
                sym.paramGenericTypes.push_back(p.genericType);
                sym.paramNames.push_back(p.name);
            }
        }
        declare(sym);
        analyzeFunction(nested);
    } else if (auto varDecl = std::dynamic_pointer_cast<VarDeclStmt>(stmt)) {
        Type initType = analyzeExpr(varDecl->initializer);
        Type declaredType = varDecl->varType;
        if (!varDecl->genericType) {
            varDecl->genericType = inferExprGenericType(varDecl->initializer);
        }
        std::shared_ptr<GenericType> genericType = varDecl->genericType;

        if (auto lambdaExpr = std::dynamic_pointer_cast<LambdaExpr>(varDecl->initializer)) {
            if (declaredType != Type::UNKNOWN) {
                throw SemanticError("Lambda variable '" + varDecl->name +
                                    "' cannot use non-function type annotation");
            }
            Symbol lambdaSym(varDecl->name, Type::UNKNOWN, true);
            lambdaSym.paramTypes = lambdaExpr->paramTypes;
            lambdaSym.paramGenericTypes = lambdaExpr->paramGenericTypes;
            lambdaSym.paramNames = lambdaExpr->params;
            lambdaSym.returnType = lambdaExpr->returnType;
            declare(lambdaSym);
            return;
        }

        std::string jsonLoadsError;
        bool handledJsonLoads =
            tryAnnotateJsonLoadsTypedValue(varDecl->initializer, genericType, &jsonLoadsError);
        if ((declaredType == Type::DICT || (genericType && genericType->baseType == Type::DICT)) &&
            handledJsonLoads && !jsonLoadsError.empty()) {
            throw SemanticError(jsonLoadsError);
        }

        if (declaredType == Type::UNKNOWN) {
            declaredType = initType;
        }

        bool typeCompatible = (declaredType == initType) || (declaredType == Type::UNKNOWN);

        if (genericType) {
            auto initGenericType = inferExprGenericType(varDecl->initializer);
            typeCompatible =
                isGenericArgCompatible(genericType, declaredType, initGenericType, initType);
        } else if (declaredType == Type::OPTIONAL && initType == Type::NONE) {
            typeCompatible = true;
        }

        if (!typeCompatible) {
            throw SemanticError("Type mismatch in variable declaration of '" + varDecl->name +
                                "': expected " + typeToString(declaredType) + ", got " +
                                typeToString(initType));
        }

        if (initType == Type::UNKNOWN && declaredType == Type::UNKNOWN) {
            throw SemanticError("Cannot infer type for variable '" + varDecl->name + "'");
        }

        declare(Symbol{varDecl->name, declaredType == Type::OPTIONAL ? declaredType : initType,
                       false, false, isObject(varDecl->initializer), genericType,
                       inferObjectClassName(varDecl->initializer)});
    } else if (auto assign = std::dynamic_pointer_cast<AssignStmt>(stmt)) {
        size_t dotPos = assign->name.find('.');
        if (dotPos != std::string::npos) {
            std::string objectName = assign->name.substr(0, dotPos);
            std::string memberName = assign->name.substr(dotPos + 1);
            Type valType = analyzeExpr(assign->value);

            std::string className;
            if (Symbol* objSym = lookup(objectName)) {
                className = objSym->objectClassName;
            }
            if (className.empty() && classTable.find(objectName) != classTable.end()) {
                className = objectName;
            }

            if (!className.empty()) {
                auto clsIt = classTable.find(className);
                if (clsIt != classTable.end()) {
                    std::shared_ptr<FunctionDef> propertyGetter = nullptr;
                    std::shared_ptr<FunctionDef> propertySetter = nullptr;

                    for (const auto& method : clsIt->second->methods) {
                        if (method->name != memberName) {
                            continue;
                        }
                        if (hasDecorator(method, "property")) {
                            propertyGetter = method;
                        }
                        std::string expectedSetter = memberName + ".setter";
                        if (hasDecorator(method, expectedSetter)) {
                            propertySetter = method;
                        }
                    }

                    if (propertyGetter) {
                        if (!propertySetter) {
                            throw SemanticError("Property '" + memberName + "' in class '" +
                                                className + "' is read-only");
                        }

                        Type expectedType = propertySetter->params[1].paramType;
                        if (expectedType != Type::UNKNOWN && valType != expectedType) {
                            throw SemanticError("Type mismatch in assignment to property '" +
                                                memberName + "' of class '" + className + "'");
                        }

                        assign->isPropertySetter = true;
                        assign->propertySetterName = propertySetter->name;
                        return;
                    }
                }
            }
        }

        bool forceGlobal = false;
        bool forceLocal = false;
        bool forceNonlocal = false;
        size_t nonlocalScopeIndex = 0;
        Symbol* sym = lookupAssignmentTarget(assign->name, &forceGlobal, &forceLocal,
                                             &forceNonlocal, &nonlocalScopeIndex);
        if (!sym) {
            Type valType = analyzeExpr(assign->value);
            bool valIsObject = isObject(assign->value);
            if (auto lambdaExpr = std::dynamic_pointer_cast<LambdaExpr>(assign->value)) {
                Symbol lambdaSym(assign->name, Type::UNKNOWN, true);
                lambdaSym.paramTypes = lambdaExpr->paramTypes;
                lambdaSym.paramGenericTypes = lambdaExpr->paramGenericTypes;
                lambdaSym.paramNames = lambdaExpr->params;
                lambdaSym.returnType = lambdaExpr->returnType;
                if (forceGlobal) {
                    sym = declareInScope(lambdaSym, 0);
                } else if (forceNonlocal) {
                    throw SemanticError("nonlocal variable '" + assign->name +
                                        "' must exist before assignment");
                } else if (forceLocal) {
                    sym = declareInScope(lambdaSym, functionScopeIndices.back());
                } else {
                    declare(lambdaSym);
                }
                return;
            }
            if (valType == Type::UNKNOWN && !valIsObject) {
                throw SemanticError("Cannot infer type for variable '" + assign->name + "'");
            }
            Symbol newSym{assign->name,
                          valType,
                          false,
                          false,
                          valIsObject,
                          nullptr,
                          inferObjectClassName(assign->value)};
            if (forceGlobal) {
                sym = declareInScope(newSym, 0);
            } else if (forceNonlocal) {
                throw SemanticError("nonlocal variable '" + assign->name +
                                    "' must exist before assignment");
            } else if (forceLocal) {
                sym = declareInScope(newSym, functionScopeIndices.back());
            } else {
                declare(newSym);
            }
        } else {
            if (sym->isFunction) {
                throw SemanticError("Cannot assign to function: " + assign->name);
            }

            std::string jsonLoadsError;
            bool handledJsonLoads =
                tryAnnotateJsonLoadsTypedValue(assign->value, sym->genericType, &jsonLoadsError);
            if (handledJsonLoads && !jsonLoadsError.empty()) {
                throw SemanticError(jsonLoadsError);
            }

            Type valType = analyzeExpr(assign->value);
            auto valGenericType = inferExprGenericType(assign->value);
            bool valIsObject = isObject(assign->value);

            bool typeCompatible = (valType == sym->type) ||
                                  (sym->type == Type::OPTIONAL && valType == Type::NONE) ||
                                  (sym->type == Type::NONE && valType == Type::NONE);
            if (sym->genericType) {
                typeCompatible =
                    isGenericArgCompatible(sym->genericType, sym->type, valGenericType, valType);
            }

            if (!typeCompatible || valIsObject != sym->isObject) {
                throw SemanticError("Type mismatch in assignment to '" + assign->name +
                                    "': expected " + typeToString(sym->type) + ", got " +
                                    typeToString(valType));
            }
        }
    } else if (auto ifStmt = std::dynamic_pointer_cast<IfStmt>(stmt)) {
        Type condType = analyzeExpr(ifStmt->condition);
        if (condType != Type::BOOL) {
            throw SemanticError("If condition must be boolean, got " + typeToString(condType));
        }
        analyzeStmt(ifStmt->thenBranch);
        if (ifStmt->elseBranch) {
            analyzeStmt(ifStmt->elseBranch);
        }
    } else if (auto whileStmt = std::dynamic_pointer_cast<WhileStmt>(stmt)) {
        Type condType = analyzeExpr(whileStmt->condition);
        if (condType != Type::BOOL) {
            throw SemanticError("While condition must be boolean, got " + typeToString(condType));
        }
        loopDepth++;
        analyzeStmt(whileStmt->body);
        loopDepth--;
    } else if (auto forStmt = std::dynamic_pointer_cast<ForLoopStmt>(stmt)) {
        if (auto zipCall = std::dynamic_pointer_cast<CallExpr>(forStmt->iterable)) {
            if (zipCall->funcName == "zip") {
                if (!zipCall->keywordArgs.empty()) {
                    throw SemanticError("zip() does not support keyword arguments");
                }
                if (zipCall->args.size() != 2) {
                    throw SemanticError("zip() expects exactly 2 arguments");
                }
                if (forStmt->varNames.size() != 2) {
                    throw SemanticError("For loop over zip requires exactly 2 variables, got " +
                                        std::to_string(forStmt->varNames.size()));
                }

                Type leftType = analyzeExpr(zipCall->args[0]);
                Type rightType = analyzeExpr(zipCall->args[1]);
                if (leftType != Type::LIST || rightType != Type::LIST) {
                    throw SemanticError("zip() arguments must be lists");
                }

                auto inferListElemType = [&](const ExprPtr& listExpr) -> Type {
                    if (auto listLit = std::dynamic_pointer_cast<ListLiteral>(listExpr)) {
                        return listLit->elementType == Type::UNKNOWN ? Type::INT
                                                                     : listLit->elementType;
                    }
                    if (auto varExpr = std::dynamic_pointer_cast<VariableExpr>(listExpr)) {
                        Symbol* listSym = lookup(varExpr->name);
                        if (listSym && listSym->genericType &&
                            listSym->genericType->baseType == Type::LIST &&
                            !listSym->genericType->typeArgs.empty()) {
                            return listSym->genericType->typeArgs[0];
                        }
                    }
                    return Type::INT;
                };

                Type leftElemType = inferListElemType(zipCall->args[0]);
                Type rightElemType = inferListElemType(zipCall->args[1]);

                enterScope();
                declare(Symbol{forStmt->varNames[0], leftElemType, false});
                declare(Symbol{forStmt->varNames[1], rightElemType, false});
                loopDepth++;
                analyzeStmt(forStmt->body);
                loopDepth--;
                exitScope();
                return;
            }
        }

        Type iterType = analyzeExpr(forStmt->iterable);

        enterScope();

        if (auto rangeExpr = std::dynamic_pointer_cast<RangeExpr>(forStmt->iterable)) {
            if (forStmt->varNames.size() != 1) {
                throw SemanticError("For loop over range requires exactly 1 variable, got " +
                                    std::to_string(forStmt->varNames.size()));
            }
            declare(Symbol{forStmt->varNames[0], Type::INT, false});
        } else if (auto enumExpr = std::dynamic_pointer_cast<EnumerateExpr>(forStmt->iterable)) {
            if (forStmt->varNames.size() != 2) {
                throw SemanticError("For loop over enumerate requires exactly 2 variables, got " +
                                    std::to_string(forStmt->varNames.size()));
            }
            declare(Symbol{forStmt->varNames[0], Type::INT, false});
            Type valueType = Type::INT;
            if (auto listLit = std::dynamic_pointer_cast<ListLiteral>(enumExpr->iterable)) {
                if (listLit->elementType != Type::UNKNOWN) {
                    valueType = listLit->elementType;
                }
            }
            declare(Symbol{forStmt->varNames[1], valueType, false});
        } else {
            if (forStmt->varNames.size() != 1) {
                throw SemanticError("For loop requires exactly 1 variable, got " +
                                    std::to_string(forStmt->varNames.size()));
            }

            if (iterType == Type::LIST) {
                Type elemType = Type::INT;
                if (auto listLit = std::dynamic_pointer_cast<ListLiteral>(forStmt->iterable)) {
                    if (listLit->elementType != Type::UNKNOWN) {
                        elemType = listLit->elementType;
                    }
                }
                declare(Symbol{forStmt->varNames[0], elemType, false});
            } else if (iterType == Type::DICT) {
                Type keyType = Type::INT;
                if (auto dictLit = std::dynamic_pointer_cast<DictLiteral>(forStmt->iterable)) {
                    if (dictLit->keyType != Type::UNKNOWN) {
                        keyType = dictLit->keyType;
                    }
                } else if (auto dictComp = std::dynamic_pointer_cast<DictComprehensionExpr>(
                               forStmt->iterable)) {
                    if (dictComp->keyType != Type::UNKNOWN) {
                        keyType = dictComp->keyType;
                    }
                } else if (auto varExpr =
                               std::dynamic_pointer_cast<VariableExpr>(forStmt->iterable)) {
                    Symbol* iterSym = lookup(varExpr->name);
                    if (iterSym && iterSym->genericType &&
                        iterSym->genericType->baseType == Type::DICT &&
                        !iterSym->genericType->typeArgs.empty()) {
                        keyType = iterSym->genericType->typeArgs[0];
                    }
                }
                declare(Symbol{forStmt->varNames[0], keyType, false});
            } else {
                throw SemanticError("For loop iterable must be a list or dict, got " +
                                    typeToString(iterType));
            }
        }

        loopDepth++;
        analyzeStmt(forStmt->body);
        loopDepth--;
        exitScope();
    } else if (auto ret = std::dynamic_pointer_cast<ReturnStmt>(stmt)) {
        if (currentFunctionHasYield && ret->value) {
            throw SemanticError("Generator function cannot use 'return' with a value");
        }
        if (ret->value) {
            std::string jsonLoadsError;
            bool handledJsonLoads = tryAnnotateJsonLoadsTypedValue(
                ret->value, currentReturnGenericType, &jsonLoadsError);
            if (handledJsonLoads && !jsonLoadsError.empty()) {
                throw SemanticError(jsonLoadsError);
            }

            Type valType = analyzeExpr(ret->value);
            auto valGenericType = inferExprGenericType(ret->value);
            if (currentReturnType == Type::UNKNOWN) {
                currentReturnType = valType;
                currentReturnGenericType = valGenericType;
            } else {
                bool returnCompatible =
                    currentReturnGenericType
                        ? isGenericArgCompatible(currentReturnGenericType, currentReturnType,
                                                 valGenericType, valType)
                        : (valType == currentReturnType);
                if (!returnCompatible) {
                    throw SemanticError(
                        "Return type mismatch: expected " +
                        formatTypeWithGeneric(currentReturnType, currentReturnGenericType) +
                        ", got " + formatTypeWithGeneric(valType, valGenericType));
                }
            }
        } else {
            if (currentReturnType != Type::VOID && currentReturnType != Type::UNKNOWN) {
                throw SemanticError(
                    "Expected return value of type " +
                    formatTypeWithGeneric(currentReturnType, currentReturnGenericType));
            }
        }
    } else if (auto yieldStmt = std::dynamic_pointer_cast<YieldStmt>(stmt)) {
        Type yieldType = analyzeExpr(yieldStmt->value);
        if (currentYieldElementType == Type::UNKNOWN) {
            currentYieldElementType = yieldType;
        } else if (yieldType != Type::UNKNOWN && currentYieldElementType != yieldType) {
            throw SemanticError("All 'yield' expressions in a function must have the same type");
        }
        currentFunctionHasYield = true;
    } else if (auto exprStmt = std::dynamic_pointer_cast<ExprStmt>(stmt)) {
        analyzeExpr(exprStmt->expr);
    } else if (auto printStmt = std::dynamic_pointer_cast<PrintStmt>(stmt)) {
        analyzeExpr(printStmt->value);
    } else if (auto tryStmt = std::dynamic_pointer_cast<TryExceptStmt>(stmt)) {
        if (tryStmt->finallyBody && containsReturnStmt(tryStmt->finallyBody)) {
            throw SemanticError("'return' inside 'finally' is not supported yet");
        }
        analyzeStmt(tryStmt->tryBody);
        if (tryStmt->exceptBody) {
            enterScope();
            if (!tryStmt->exceptionVar.empty()) {
                Symbol excSym{tryStmt->exceptionVar, Type::UNKNOWN, false, false};
                declare(excSym);
            }
            analyzeStmt(tryStmt->exceptBody);
            exitScope();
        }
        if (tryStmt->finallyBody) {
            analyzeStmt(tryStmt->finallyBody);
        }
    } else if (auto withStmt = std::dynamic_pointer_cast<WithStmt>(stmt)) {
        analyzeExpr(withStmt->contextExpr);

        std::string className = inferObjectClassName(withStmt->contextExpr);
        if (className.empty()) {
            throw SemanticError("'with' expression must evaluate to a class instance");
        }

        if (className == "__pycpp_file") {
            enterScope();
            if (!withStmt->alias.empty()) {
                declare(Symbol{withStmt->alias, Type::UNKNOWN, false, false, true, nullptr,
                               "__pycpp_file"});
            }
            analyzeStmt(withStmt->body);
            exitScope();
            return;
        }

        auto clsIt = classTable.find(className);
        if (clsIt == classTable.end()) {
            throw SemanticError("Class definition not found for with-expression: " + className);
        }

        auto enterMethod = findMethodByName(clsIt->second, "__enter__");
        if (!enterMethod || enterMethod->isStatic || enterMethod->isClassMethod ||
            enterMethod->params.empty() || enterMethod->params[0].name != "self" ||
            enterMethod->params.size() != 1) {
            throw SemanticError("Class '" + className +
                                "' used in 'with' must define '__enter__(self)'");
        }

        auto exitMethod = findMethodByName(clsIt->second, "__exit__");
        if (!exitMethod || exitMethod->isStatic || exitMethod->isClassMethod ||
            exitMethod->params.empty() || exitMethod->params[0].name != "self" ||
            exitMethod->params.size() != 1) {
            throw SemanticError("Class '" + className +
                                "' used in 'with' must define '__exit__(self)'");
        }

        enterScope();
        if (!withStmt->alias.empty()) {
            Type aliasType = enterMethod->returnType;
            if (aliasType == Type::VOID) {
                throw SemanticError("'with ... as' requires '__enter__' to return a value");
            }

            bool aliasIsObject = (aliasType == Type::UNKNOWN);
            std::string aliasClassName = aliasIsObject ? className : "";
            declare(Symbol{withStmt->alias, aliasType, false, false, aliasIsObject, nullptr,
                           aliasClassName});
        }
        analyzeStmt(withStmt->body);
        exitScope();
    } else if (auto raiseStmt = std::dynamic_pointer_cast<RaiseStmt>(stmt)) {
        if (raiseStmt->exception) {
            analyzeExpr(raiseStmt->exception);
        }
    } else if (auto globalStmt = std::dynamic_pointer_cast<GlobalStmt>(stmt)) {
        if (functionScopeIndices.empty()) {
            throw SemanticError("'global' can only be used inside a function");
        }
        auto& globals = globalDirectiveStack.back();
        auto& nonlocals = nonlocalDirectiveStack.back();
        auto& locals = localDirectiveStack.back();
        for (const auto& name : globalStmt->names) {
            if (nonlocals.find(name) != nonlocals.end()) {
                throw SemanticError("Name '" + name + "' cannot be both nonlocal and global");
            }
            if (locals.find(name) != locals.end()) {
                throw SemanticError("Name '" + name + "' cannot be both local and global");
            }
            globals.insert(name);
        }
    } else if (auto nonlocalStmt = std::dynamic_pointer_cast<NonlocalStmt>(stmt)) {
        if (functionScopeIndices.size() < 2) {
            throw SemanticError("'nonlocal' requires an enclosing function scope");
        }
        auto& globals = globalDirectiveStack.back();
        auto& nonlocals = nonlocalDirectiveStack.back();
        auto& locals = localDirectiveStack.back();
        size_t functionScope = functionScopeIndices.back();
        for (const auto& name : nonlocalStmt->names) {
            if (globals.find(name) != globals.end()) {
                throw SemanticError("Name '" + name + "' cannot be both global and nonlocal");
            }
            if (locals.find(name) != locals.end()) {
                throw SemanticError("Name '" + name + "' cannot be both local and nonlocal");
            }
            bool found = false;
            for (size_t i = functionScope; i-- > 1;) {
                if (scopes[i].find(name) != scopes[i].end()) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                throw SemanticError("No binding for nonlocal '" + name +
                                    "' found in enclosing scopes");
            }
            nonlocals.insert(name);
        }
    } else if (auto localStmt = std::dynamic_pointer_cast<LocalStmt>(stmt)) {
        if (functionScopeIndices.empty()) {
            throw SemanticError("'local' can only be used inside a function");
        }
        auto& globals = globalDirectiveStack.back();
        auto& nonlocals = nonlocalDirectiveStack.back();
        auto& locals = localDirectiveStack.back();
        for (const auto& name : localStmt->names) {
            if (globals.find(name) != globals.end()) {
                throw SemanticError("Name '" + name + "' cannot be both global and local");
            }
            if (nonlocals.find(name) != nonlocals.end()) {
                throw SemanticError("Name '" + name + "' cannot be both nonlocal and local");
            }
            locals.insert(name);
        }
    } else if (auto delStmt = std::dynamic_pointer_cast<DelStmt>(stmt)) {
        for (const auto& name : delStmt->names) {
            if (!eraseVariableWithDirectives(name)) {
                throw SemanticError("Cannot delete undefined name: " + name);
            }
        }
    } else if (auto assertStmt = std::dynamic_pointer_cast<AssertStmt>(stmt)) {
        Type condType = analyzeExpr(assertStmt->condition);
        if (condType != Type::BOOL) {
            throw SemanticError("assert condition must be boolean, got " + typeToString(condType));
        }
        if (assertStmt->message) {
            analyzeExpr(assertStmt->message);
        }
    } else if (auto passStmt = std::dynamic_pointer_cast<PassStmt>(stmt)) {
    } else if (auto breakStmt = std::dynamic_pointer_cast<BreakStmt>(stmt)) {
        if (loopDepth == 0) {
            throw SemanticError("'break' statement can only be used inside a loop");
        }
    } else if (auto continueStmt = std::dynamic_pointer_cast<ContinueStmt>(stmt)) {
        if (loopDepth == 0) {
            throw SemanticError("'continue' statement can only be used inside a loop");
        }
    }
}

std::shared_ptr<GenericType> SemanticAnalyzer::inferExprGenericType(const ExprPtr& expr) {
    if (!expr) {
        return nullptr;
    }

    if (auto var = std::dynamic_pointer_cast<VariableExpr>(expr)) {
        if (auto* sym = lookupVariableWithDirectives(var->name)) {
            return sym->genericType;
        }
        return nullptr;
    }
    if (auto call = std::dynamic_pointer_cast<CallExpr>(expr)) {
        if (auto* sym = lookup(call->funcName)) {
            if (sym->isFunction) {
                return sym->returnGenericType;
            }
        }
    }
    if (auto binOp = std::dynamic_pointer_cast<BinaryOpExpr>(expr)) {
        if (binOp->op == "|") {
            Type leftType = binOp->left ? binOp->left->exprType : Type::UNKNOWN;
            if (leftType == Type::DICT || leftType == Type::SET) {
                return inferExprGenericType(binOp->left);
            }
        }
    }
    if (auto methodCall = std::dynamic_pointer_cast<MethodCallExpr>(expr)) {
        if (auto moduleVar = std::dynamic_pointer_cast<VariableExpr>(methodCall->target)) {
            std::string builtinModule = resolveBuiltinModuleName(moduleVar->name);
            if (builtinModule == "json" && methodCall->methodName == "loads") {
                Type valueType = isJsonScalarType(methodCall->elementType) ? methodCall->elementType
                                                                           : Type::STRING;
                if (valueType == Type::OPTIONAL) {
                    std::shared_ptr<GenericType> optionalGeneric;
                    if (methodCall->jsonValueGenericType &&
                        methodCall->jsonValueGenericType->baseType == Type::OPTIONAL) {
                        optionalGeneric = methodCall->jsonValueGenericType;
                    } else {
                        Type optionalInner = isJsonPrimitiveScalar(methodCall->optionalElementType)
                                                 ? methodCall->optionalElementType
                                                 : Type::INT;
                        optionalGeneric = std::make_shared<GenericType>(
                            Type::OPTIONAL, std::vector<Type>{optionalInner});
                    }
                    return std::make_shared<GenericType>(
                        Type::DICT, std::vector<Type>{Type::STRING, Type::OPTIONAL},
                        std::vector<std::shared_ptr<GenericType>>{nullptr, optionalGeneric});
                }
                if (valueType == Type::LIST && methodCall->jsonValueGenericType &&
                    methodCall->jsonValueGenericType->baseType == Type::LIST) {
                    return std::make_shared<GenericType>(
                        Type::DICT, std::vector<Type>{Type::STRING, Type::LIST},
                        std::vector<std::shared_ptr<GenericType>>{
                            nullptr, methodCall->jsonValueGenericType});
                }
                return std::make_shared<GenericType>(Type::DICT,
                                                     std::vector<Type>{Type::STRING, valueType});
            }
        }

        std::string className = inferObjectClassName(methodCall->target);
        if (auto classRef = std::dynamic_pointer_cast<VariableExpr>(methodCall->target)) {
            auto clsIt = classTable.find(classRef->name);
            if (clsIt != classTable.end()) {
                className = classRef->name;
            }
        }
        if (!className.empty()) {
            auto clsIt = classTable.find(className);
            if (clsIt != classTable.end()) {
                auto calledMethod = findMethodByName(clsIt->second, methodCall->methodName);
                if (calledMethod) {
                    return calledMethod->returnGenericType;
                }
            }
        }

        Type targetType = methodCall->target ? methodCall->target->exprType : Type::UNKNOWN;
        auto targetGeneric = inferExprGenericType(methodCall->target);
        if (targetType == Type::LIST && methodCall->methodName == "copy") {
            return targetGeneric;
        }
        if (targetType == Type::SET && methodCall->methodName == "union") {
            return targetGeneric;
        }
    }
    if (auto listLit = std::dynamic_pointer_cast<ListLiteral>(expr)) {
        return std::make_shared<GenericType>(Type::LIST, std::vector<Type>{listLit->elementType});
    }
    if (auto tupleLit = std::dynamic_pointer_cast<TupleLiteral>(expr)) {
        return std::make_shared<GenericType>(Type::TUPLE, tupleLit->elementTypes);
    }
    if (auto setLit = std::dynamic_pointer_cast<SetLiteral>(expr)) {
        return std::make_shared<GenericType>(Type::SET, std::vector<Type>{setLit->elementType});
    }
    if (auto dictLit = std::dynamic_pointer_cast<DictLiteral>(expr)) {
        return std::make_shared<GenericType>(
            Type::DICT, std::vector<Type>{dictLit->keyType, dictLit->valueType});
    }
    return nullptr;
}

Type SemanticAnalyzer::analyzeExpr(const ExprPtr& expr) {
    if (auto lit = std::dynamic_pointer_cast<IntLiteral>(expr)) {
        if (lit->exprType == Type::NONE)
            return Type::NONE;
        return Type::INT;
    }
    if (auto lit = std::dynamic_pointer_cast<FloatLiteral>(expr)) {
        return Type::FLOAT;
    }
    if (auto lit = std::dynamic_pointer_cast<BoolLiteral>(expr)) {
        return Type::BOOL;
    }
    if (auto lit = std::dynamic_pointer_cast<StringLiteral>(expr)) {
        return Type::STRING;
    }
    if (auto var = std::dynamic_pointer_cast<VariableExpr>(expr)) {
        Symbol* sym = lookupVariableWithDirectives(var->name);
        if (!sym) {
            throw SemanticError("Undefined variable: " + var->name);
        }
        if (sym->isFunction) {
            throw SemanticError("Cannot use function as value: " + var->name);
        }
        var->exprType = sym->genericType ? sym->genericType->baseType : sym->type;
        return var->exprType;
    }
    if (auto binOp = std::dynamic_pointer_cast<BinaryOpExpr>(expr)) {
        Type left = analyzeExpr(binOp->left);
        Type right = analyzeExpr(binOp->right);

        if (binOp->op == "|") {
            if (left == Type::DICT && right == Type::DICT) {
                auto leftGeneric = inferExprGenericType(binOp->left);
                auto rightGeneric = inferExprGenericType(binOp->right);
                if (leftGeneric && rightGeneric && leftGeneric->baseType == Type::DICT &&
                    rightGeneric->baseType == Type::DICT && leftGeneric->typeArgs.size() == 2 &&
                    rightGeneric->typeArgs.size() == 2) {
                    if (!isTypeMatch(leftGeneric->typeArgs[0], rightGeneric->typeArgs[0]) ||
                        !isTypeMatch(leftGeneric->typeArgs[1], rightGeneric->typeArgs[1])) {
                        throw SemanticError("dict '|' requires compatible key/value types");
                    }
                }
                binOp->exprType = Type::DICT;
                return Type::DICT;
            }
            if (left == Type::SET && right == Type::SET) {
                auto leftGeneric = inferExprGenericType(binOp->left);
                auto rightGeneric = inferExprGenericType(binOp->right);
                if (leftGeneric && rightGeneric && leftGeneric->baseType == Type::SET &&
                    rightGeneric->baseType == Type::SET && !leftGeneric->typeArgs.empty() &&
                    !rightGeneric->typeArgs.empty() &&
                    !isTypeMatch(leftGeneric->typeArgs[0], rightGeneric->typeArgs[0])) {
                    throw SemanticError("set '|' requires compatible element types");
                }
                binOp->exprType = Type::SET;
                return Type::SET;
            }
            throw SemanticError("Operator '|' only supports dict|dict or set|set");
        }

        if (binOp->op == "==" || binOp->op == "!=" || binOp->op == "is" || binOp->op == "is not") {
            bool typeCompatible = (left == right) || (left == Type::NONE || right == Type::NONE) ||
                                  (left == Type::OPTIONAL && right == Type::NONE) ||
                                  (right == Type::OPTIONAL && left == Type::NONE);
            if (!typeCompatible) {
                throw SemanticError("Cannot compare different types");
            }
            binOp->exprType = Type::BOOL;
            return Type::BOOL;
        }

        if (binOp->op == "in" || binOp->op == "not in") {
            auto rightGeneric = inferExprGenericType(binOp->right);
            bool supported = false;
            if (right == Type::STRING) {
                supported = (left == Type::STRING || left == Type::UNKNOWN);
            } else if (right == Type::LIST || right == Type::SET) {
                Type elemType = Type::UNKNOWN;
                if (rightGeneric && !rightGeneric->typeArgs.empty()) {
                    elemType = rightGeneric->typeArgs[0];
                }
                supported = (elemType == Type::UNKNOWN || left == Type::UNKNOWN ||
                             isTypeMatch(elemType, left));
            } else if (right == Type::DICT) {
                Type keyType = Type::UNKNOWN;
                if (rightGeneric && rightGeneric->typeArgs.size() == 2) {
                    keyType = rightGeneric->typeArgs[0];
                }
                supported = (keyType == Type::UNKNOWN || left == Type::UNKNOWN ||
                             isTypeMatch(keyType, left));
            } else if (right == Type::TUPLE) {
                supported = tupleContainsCompatibleType(rightGeneric, left);
            } else if (right == Type::UNKNOWN) {
                supported = true;
            }
            if (!supported) {
                throw SemanticError("Membership operator requires a compatible iterable/container");
            }
            binOp->exprType = Type::BOOL;
            return Type::BOOL;
        }

        if (binOp->op == "and" || binOp->op == "or") {
            if (left != Type::BOOL || right != Type::BOOL) {
                throw SemanticError("Logical operators require boolean operands");
            }
            binOp->exprType = Type::BOOL;
            return Type::BOOL;
        }

        if (binOp->op == "<" || binOp->op == ">" || binOp->op == "<=" || binOp->op == ">=") {
            if ((left != Type::INT && left != Type::FLOAT) ||
                (right != Type::INT && right != Type::FLOAT)) {
                throw SemanticError("Comparison operators require numeric operands");
            }
            binOp->exprType = Type::BOOL;
            return Type::BOOL;
        }

        if (binOp->op == "//") {
            if (!isNumericType(left) || !isNumericType(right)) {
                throw SemanticError("Floor division requires numeric operands");
            }
            binOp->exprType = (left == Type::INT && right == Type::INT) ? Type::INT : Type::FLOAT;
            return binOp->exprType;
        }

        if (binOp->op == "**") {
            if (!isNumericType(left) || !isNumericType(right)) {
                throw SemanticError("Power requires numeric operands");
            }
            binOp->exprType = (left == Type::INT && right == Type::INT) ? Type::INT : Type::FLOAT;
            return binOp->exprType;
        }

        // 算术运算符
        if ((binOp->op == "+" || binOp->op == "-" || binOp->op == "*" || binOp->op == "/" ||
             binOp->op == "%") &&
            left == Type::INT && right == Type::INT) {
            binOp->exprType = Type::INT;
            return Type::INT;
        }
        if ((binOp->op == "+" || binOp->op == "-" || binOp->op == "*" || binOp->op == "/" ||
             binOp->op == "%") &&
            (left == Type::INT || left == Type::FLOAT) &&
            (right == Type::INT || right == Type::FLOAT)) {
            binOp->exprType = Type::FLOAT;
            return Type::FLOAT;
        }
        throw SemanticError("Type mismatch in binary expression: " + typeToString(left) + " " +
                            binOp->op + " " + typeToString(right));
    }
    if (auto unOp = std::dynamic_pointer_cast<UnaryOpExpr>(expr)) {
        if (unOp->op == "await") {
            if (!currentFunctionIsAsync) {
                throw SemanticError("'await' is only allowed inside async functions");
            }

            auto callExpr = std::dynamic_pointer_cast<CallExpr>(unOp->operand);
            if (!callExpr) {
                throw SemanticError("'await' currently requires an async function call expression");
            }
            Symbol* awaitedSym = lookup(callExpr->funcName);
            if (!awaitedSym || !awaitedSym->isFunction || !awaitedSym->isAsync) {
                throw SemanticError("'await' requires a call to an async function: " +
                                    callExpr->funcName);
            }

            bool prevAwaitOperand = analyzingAwaitOperand;
            analyzingAwaitOperand = true;
            Type awaitedType = analyzeExpr(unOp->operand);
            analyzingAwaitOperand = prevAwaitOperand;
            unOp->exprType = awaitedType;
            return awaitedType;
        }

        Type operand = analyzeExpr(unOp->operand);
        if (unOp->op == "not") {
            if (operand != Type::BOOL) {
                throw SemanticError("'not' requires boolean operand");
            }
            unOp->exprType = Type::BOOL;
            return Type::BOOL;
        }
        if (unOp->op == "-") {
            if (operand != Type::INT && operand != Type::FLOAT) {
                throw SemanticError("Unary minus requires numeric operand");
            }
            unOp->exprType = operand;
            return operand;
        }
    }
    if (auto lambda = std::dynamic_pointer_cast<LambdaExpr>(expr)) {
        enterScope();
        if (lambda->paramTypes.size() != lambda->params.size()) {
            lambda->paramTypes.assign(lambda->params.size(), Type::UNKNOWN);
        }
        if (lambda->paramGenericTypes.size() != lambda->params.size()) {
            lambda->paramGenericTypes.assign(lambda->params.size(), nullptr);
        }
        for (size_t i = 0; i < lambda->params.size(); ++i) {
            Type paramType = lambda->paramTypes[i];
            if (paramType == Type::UNKNOWN) {
                paramType = Type::INT;
                lambda->paramTypes[i] = paramType;
            }
            declare(Symbol{lambda->params[i], paramType, false, false, false,
                           lambda->paramGenericTypes[i]});
        }
        Type bodyType = analyzeExpr(lambda->body);
        exitScope();
        lambda->returnType = bodyType;
        lambda->exprType = Type::UNKNOWN;
        return Type::UNKNOWN;
    }
    if (auto call = std::dynamic_pointer_cast<CallExpr>(expr)) {
        if (call->funcName == "len") {
            if (!call->keywordArgs.empty()) {
                throw SemanticError("len() does not support keyword arguments");
            }
            if (call->args.size() != 1) {
                throw SemanticError("len() expects exactly 1 argument");
            }
            Type argType = analyzeExpr(call->args[0]);
            if (argType != Type::LIST && argType != Type::STRING) {
                throw SemanticError("len() argument must be list or str, got " +
                                    typeToString(argType));
            }
            call->exprType = Type::INT;
            return Type::INT;
        }

        if (call->funcName == "open") {
            if (call->args.size() > 2) {
                throw SemanticError("open() expects at most 2 positional arguments");
            }

            ExprPtr pathExpr = (call->args.size() >= 1) ? call->args[0] : nullptr;
            ExprPtr modeExpr = (call->args.size() >= 2) ? call->args[1] : nullptr;
            ExprPtr encodingExpr = nullptr;
            bool hasPathKeyword = false;

            for (const auto& kw : call->keywordArgs) {
                if (kw.first == "path" || kw.first == "file") {
                    if (pathExpr || hasPathKeyword) {
                        throw SemanticError("open() got multiple values for path");
                    }
                    pathExpr = kw.second;
                    hasPathKeyword = true;
                } else if (kw.first == "mode") {
                    if (modeExpr) {
                        throw SemanticError("open() got multiple values for mode");
                    }
                    modeExpr = kw.second;
                } else if (kw.first == "encoding") {
                    if (encodingExpr) {
                        throw SemanticError("open() got multiple values for encoding");
                    }
                    encodingExpr = kw.second;
                } else {
                    throw SemanticError("open() got an unexpected keyword argument '" + kw.first +
                                        "'");
                }
            }

            if (!pathExpr) {
                throw SemanticError("open() missing required argument: path");
            }

            Type pathType = analyzeExpr(pathExpr);
            if (pathType != Type::STRING) {
                throw SemanticError("open() path must be str, got " + typeToString(pathType));
            }

            if (modeExpr) {
                Type modeType = analyzeExpr(modeExpr);
                if (modeType != Type::STRING) {
                    throw SemanticError("open() mode must be str, got " + typeToString(modeType));
                }
                if (auto modeLit = std::dynamic_pointer_cast<StringLiteral>(modeExpr)) {
                    if (!isSupportedOpenMode(modeLit->value)) {
                        throw SemanticError(
                            "open() mode must be 'r', 'w', 'a', 'x', 'r+', 'w+', 'a+', or 'x+'");
                    }
                }
            }

            if (encodingExpr) {
                Type encodingType = analyzeExpr(encodingExpr);
                if (encodingType != Type::STRING) {
                    throw SemanticError("open() encoding must be str, got " +
                                        typeToString(encodingType));
                }
            }

            call->exprType = Type::UNKNOWN;
            return Type::UNKNOWN;
        }

        if (call->funcName == "sum") {
            if (!call->keywordArgs.empty()) {
                throw SemanticError("sum() does not support keyword arguments");
            }
            if (call->args.size() != 1) {
                throw SemanticError("sum() expects exactly 1 argument");
            }
            Type argType = analyzeExpr(call->args[0]);
            if (argType != Type::LIST) {
                throw SemanticError("sum() argument must be list, got " + typeToString(argType));
            }

            Type elemType = Type::UNKNOWN;
            if (auto listLit = std::dynamic_pointer_cast<ListLiteral>(call->args[0])) {
                elemType = listLit->elementType;
            } else if (auto varExpr = std::dynamic_pointer_cast<VariableExpr>(call->args[0])) {
                if (Symbol* listSym = lookup(varExpr->name)) {
                    if (listSym->genericType && listSym->genericType->baseType == Type::LIST &&
                        !listSym->genericType->typeArgs.empty()) {
                        elemType = listSym->genericType->typeArgs[0];
                    }
                }
            }
            if (elemType == Type::UNKNOWN) {
                elemType = Type::INT;
            }
            if (elemType != Type::INT && elemType != Type::FLOAT) {
                throw SemanticError("sum() list element type must be int or float, got " +
                                    typeToString(elemType));
            }
            call->exprType = elemType;
            return elemType;
        }

        if (call->funcName == "min" || call->funcName == "max") {
            if (!call->keywordArgs.empty()) {
                throw SemanticError(call->funcName + "() does not support keyword arguments");
            }
            if (call->args.size() != 1) {
                throw SemanticError(call->funcName + "() expects exactly 1 argument");
            }
            Type argType = analyzeExpr(call->args[0]);
            if (argType == Type::STRING) {
                call->exprType = Type::STRING;
                return Type::STRING;
            }
            if (argType != Type::LIST) {
                throw SemanticError(call->funcName + "() argument must be list or str, got " +
                                    typeToString(argType));
            }

            Type elemType = Type::UNKNOWN;
            if (auto listLit = std::dynamic_pointer_cast<ListLiteral>(call->args[0])) {
                elemType = listLit->elementType;
            } else if (auto varExpr = std::dynamic_pointer_cast<VariableExpr>(call->args[0])) {
                if (Symbol* listSym = lookup(varExpr->name)) {
                    if (listSym->genericType && listSym->genericType->baseType == Type::LIST &&
                        !listSym->genericType->typeArgs.empty()) {
                        elemType = listSym->genericType->typeArgs[0];
                    }
                }
            }
            if (elemType == Type::UNKNOWN) {
                elemType = Type::INT;
            }
            if (elemType != Type::INT && elemType != Type::FLOAT && elemType != Type::STRING) {
                throw SemanticError(call->funcName +
                                    "() list element type must be int, float, or str, got " +
                                    typeToString(elemType));
            }
            call->exprType = elemType;
            return elemType;
        }

        if (call->funcName == "abs") {
            if (!call->keywordArgs.empty()) {
                throw SemanticError("abs() does not support keyword arguments");
            }
            if (call->args.size() != 1) {
                throw SemanticError("abs() expects exactly 1 argument");
            }

            Type argType = analyzeExpr(call->args[0]);
            if (argType != Type::INT && argType != Type::FLOAT) {
                throw SemanticError("abs() argument must be int or float, got " +
                                    typeToString(argType));
            }
            call->exprType = argType;
            return argType;
        }

        if (call->funcName == "round") {
            if (!call->keywordArgs.empty()) {
                throw SemanticError("round() does not support keyword arguments");
            }
            if (call->args.size() != 1 && call->args.size() != 2) {
                throw SemanticError("round() expects 1 or 2 arguments");
            }

            Type argType = analyzeExpr(call->args[0]);
            if (argType != Type::INT && argType != Type::FLOAT) {
                throw SemanticError("round() argument must be int or float, got " +
                                    typeToString(argType));
            }
            if (call->args.size() == 2) {
                Type ndigitsType = analyzeExpr(call->args[1]);
                if (ndigitsType != Type::INT) {
                    throw SemanticError("round() ndigits must be int, got " +
                                        typeToString(ndigitsType));
                }
                call->exprType = argType;
                return argType;
            }

            call->exprType = Type::INT;
            return Type::INT;
        }

        if (call->funcName == "reversed") {
            if (!call->keywordArgs.empty()) {
                throw SemanticError("reversed() does not support keyword arguments");
            }
            if (call->args.size() != 1) {
                throw SemanticError("reversed() expects exactly 1 argument");
            }

            Type argType = analyzeExpr(call->args[0]);
            if (argType == Type::STRING) {
                call->exprType = Type::STRING;
                return Type::STRING;
            }
            if (argType != Type::LIST) {
                throw SemanticError("reversed() argument must be list or str, got " +
                                    typeToString(argType));
            }
            call->exprType = Type::LIST;
            return Type::LIST;
        }

        if (call->funcName == "sorted") {
            if (!call->keywordArgs.empty()) {
                throw SemanticError("sorted() does not support keyword arguments");
            }
            if (call->args.size() != 1) {
                throw SemanticError("sorted() expects exactly 1 argument");
            }

            Type argType = analyzeExpr(call->args[0]);
            if (argType != Type::LIST) {
                throw SemanticError("sorted() argument must be list, got " + typeToString(argType));
            }

            Type elemType = Type::UNKNOWN;
            if (auto listLit = std::dynamic_pointer_cast<ListLiteral>(call->args[0])) {
                elemType = listLit->elementType;
            } else if (auto varExpr = std::dynamic_pointer_cast<VariableExpr>(call->args[0])) {
                if (Symbol* listSym = lookup(varExpr->name)) {
                    if (listSym->genericType && listSym->genericType->baseType == Type::LIST &&
                        !listSym->genericType->typeArgs.empty()) {
                        elemType = listSym->genericType->typeArgs[0];
                    }
                }
            }
            if (elemType == Type::UNKNOWN) {
                elemType = Type::INT;
            }
            if (elemType != Type::INT && elemType != Type::FLOAT && elemType != Type::STRING) {
                throw SemanticError("sorted() list element type must be int, float, or str, got " +
                                    typeToString(elemType));
            }

            call->exprType = Type::LIST;
            return Type::LIST;
        }

        if (call->funcName == "any" || call->funcName == "all") {
            if (!call->keywordArgs.empty()) {
                throw SemanticError(call->funcName + "() does not support keyword arguments");
            }
            if (call->args.size() != 1) {
                throw SemanticError(call->funcName + "() expects exactly 1 argument");
            }

            Type argType = analyzeExpr(call->args[0]);
            if (argType != Type::LIST) {
                throw SemanticError(call->funcName + "() argument must be list, got " +
                                    typeToString(argType));
            }

            Type elemType = Type::UNKNOWN;
            if (auto listLit = std::dynamic_pointer_cast<ListLiteral>(call->args[0])) {
                elemType = listLit->elementType;
            } else if (auto varExpr = std::dynamic_pointer_cast<VariableExpr>(call->args[0])) {
                if (Symbol* listSym = lookup(varExpr->name)) {
                    if (listSym->genericType && listSym->genericType->baseType == Type::LIST &&
                        !listSym->genericType->typeArgs.empty()) {
                        elemType = listSym->genericType->typeArgs[0];
                    }
                }
            }
            if (elemType == Type::UNKNOWN) {
                elemType = Type::BOOL;
            }
            if (elemType != Type::BOOL) {
                throw SemanticError(call->funcName + "() list element type must be bool, got " +
                                    typeToString(elemType));
            }

            call->exprType = Type::BOOL;
            return Type::BOOL;
        }

        if (call->funcName == "list" || call->funcName == "set" || call->funcName == "dict" ||
            call->funcName == "tuple") {
            if (!call->keywordArgs.empty()) {
                throw SemanticError(call->funcName + "() does not support keyword arguments");
            }
            if (call->args.size() != 0) {
                throw SemanticError(call->funcName + "() takes no arguments");
            }
            Type containerType;
            if (call->funcName == "list")
                containerType = Type::LIST;
            else if (call->funcName == "set")
                containerType = Type::SET;
            else if (call->funcName == "dict")
                containerType = Type::DICT;
            else
                containerType = Type::TUPLE;

            call->exprType = containerType;
            return containerType;
        }

        Symbol* sym = lookup(call->funcName);
        if (!sym) {
            throw SemanticError("Undefined function or class: " + call->funcName);
        }
        if (sym->isClass) {
            auto it = classTable.find(call->funcName);
            if (it == classTable.end()) {
                throw SemanticError("Class definition not found: " + call->funcName);
            }
            auto cls = it->second;
            auto initMethod = findMethodByName(cls, "__init__");
            if (!initMethod) {
                throw SemanticError("Class '" + call->funcName + "' must have __init__ method");
            }

            size_t offset = 0;
            if (!initMethod->params.empty() && initMethod->params[0].name == "self") {
                offset = 1;
            }

            std::vector<Param> fixedParams;
            const Param* varArgsParam = nullptr;
            const Param* kwArgsParam = nullptr;
            for (size_t i = offset; i < initMethod->params.size(); ++i) {
                const auto& p = initMethod->params[i];
                if (p.isVarArgs) {
                    varArgsParam = &p;
                } else if (p.isKwArgs) {
                    kwArgsParam = &p;
                } else {
                    fixedParams.push_back(p);
                }
            }

            std::vector<bool> assigned(fixedParams.size(), false);
            for (size_t i = 0; i < call->args.size(); ++i) {
                Type argType = analyzeExpr(call->args[i]);
                if (i < fixedParams.size()) {
                    Type expectedType = fixedParams[i].paramType;
                    std::string jsonLoadsError;
                    bool handledJsonLoads = tryAnnotateJsonLoadsTypedValue(
                        call->args[i], fixedParams[i].genericType, &jsonLoadsError);
                    if (handledJsonLoads && !jsonLoadsError.empty()) {
                        throw SemanticError(jsonLoadsError);
                    }
                    auto argGeneric = inferExprGenericType(call->args[i]);
                    if (!isGenericArgCompatible(fixedParams[i].genericType, expectedType,
                                                argGeneric, argType)) {
                        throw SemanticError(
                            "Argument type mismatch in class construction of '" + call->funcName +
                            "': expected " +
                            formatTypeWithGeneric(expectedType, fixedParams[i].genericType) +
                            ", got " + formatTypeWithGeneric(argType, argGeneric));
                    }
                    assigned[i] = true;
                } else {
                    if (!varArgsParam) {
                        throw SemanticError("Too many positional arguments for class '" +
                                            call->funcName + "'");
                    }
                    if (varArgsParam->paramType != Type::UNKNOWN &&
                        argType != varArgsParam->paramType) {
                        auto argGeneric = inferExprGenericType(call->args[i]);
                        throw SemanticError(
                            "Var-arg type mismatch in class construction of '" + call->funcName +
                            "': expected " +
                            formatTypeWithGeneric(varArgsParam->paramType, nullptr) + ", got " +
                            formatTypeWithGeneric(argType, argGeneric));
                    }
                }
            }

            std::unordered_map<std::string, bool> seenKeyword;
            for (const auto& kw : call->keywordArgs) {
                if (seenKeyword[kw.first]) {
                    throw SemanticError("Duplicate keyword argument '" + kw.first +
                                        "' in class construction of '" + call->funcName + "'");
                }
                seenKeyword[kw.first] = true;

                Type kwType = analyzeExpr(kw.second);
                bool matchedFixed = false;
                for (size_t i = 0; i < fixedParams.size(); ++i) {
                    if (fixedParams[i].name != kw.first) {
                        continue;
                    }
                    if (i < call->args.size()) {
                        throw SemanticError("Multiple values for argument '" + kw.first +
                                            "' in class construction of '" + call->funcName + "'");
                    }

                    std::string jsonLoadsError;
                    bool handledJsonLoads = tryAnnotateJsonLoadsTypedValue(
                        kw.second, fixedParams[i].genericType, &jsonLoadsError);
                    if (handledJsonLoads && !jsonLoadsError.empty()) {
                        throw SemanticError(jsonLoadsError);
                    }
                    auto kwGeneric = inferExprGenericType(kw.second);
                    if (!isGenericArgCompatible(fixedParams[i].genericType,
                                                fixedParams[i].paramType, kwGeneric, kwType)) {
                        throw SemanticError("Keyword argument type mismatch for '" + kw.first +
                                            "' in class construction of '" + call->funcName +
                                            ": expected " +
                                            formatTypeWithGeneric(fixedParams[i].paramType,
                                                                  fixedParams[i].genericType) +
                                            ", got " + formatTypeWithGeneric(kwType, kwGeneric));
                    }
                    assigned[i] = true;
                    matchedFixed = true;
                    break;
                }

                if (!matchedFixed) {
                    if (!kwArgsParam) {
                        throw SemanticError("Unexpected keyword argument '" + kw.first +
                                            "' in class construction of '" + call->funcName + "'");
                    }
                    if (kwArgsParam->paramType != Type::UNKNOWN &&
                        kwType != kwArgsParam->paramType) {
                        auto kwGeneric = inferExprGenericType(kw.second);
                        throw SemanticError(
                            "Keyword var-arg type mismatch in class construction of '" +
                            call->funcName + "': expected " +
                            formatTypeWithGeneric(kwArgsParam->paramType, nullptr) + ", got " +
                            formatTypeWithGeneric(kwType, kwGeneric));
                    }
                }
            }

            for (size_t i = 0; i < assigned.size(); ++i) {
                if (!assigned[i]) {
                    throw SemanticError("Missing required argument '" + fixedParams[i].name +
                                        "' in class construction of '" + call->funcName + "'");
                }
            }
            call->exprType = Type::UNKNOWN;
            return Type::UNKNOWN;
        }
        if (!sym->isFunction) {
            throw SemanticError("Cannot call non-function: " + call->funcName);
        }

        std::vector<bool> assigned(sym->paramTypes.size(), false);
        for (size_t i = 0; i < call->args.size(); ++i) {
            Type argType = analyzeExpr(call->args[i]);
            if (i < sym->paramTypes.size()) {
                Type expectedType = sym->paramTypes[i];
                std::shared_ptr<GenericType> expectedGeneric = nullptr;
                if (i < sym->paramGenericTypes.size()) {
                    expectedGeneric = sym->paramGenericTypes[i];
                }

                std::string jsonLoadsError;
                bool handledJsonLoads =
                    tryAnnotateJsonLoadsTypedValue(call->args[i], expectedGeneric, &jsonLoadsError);
                if (handledJsonLoads && !jsonLoadsError.empty()) {
                    throw SemanticError(jsonLoadsError);
                }

                auto argGeneric = inferExprGenericType(call->args[i]);
                if (!isGenericArgCompatible(expectedGeneric, expectedType, argGeneric, argType)) {
                    throw SemanticError("Argument type mismatch in call to " + call->funcName +
                                        ": expected " +
                                        formatTypeWithGeneric(expectedType, expectedGeneric) +
                                        ", got " + formatTypeWithGeneric(argType, argGeneric));
                }
                assigned[i] = true;
            } else {
                if (!sym->hasVarArgs) {
                    throw SemanticError("Too many positional arguments for function " +
                                        call->funcName);
                }
                if (sym->varArgsElementType != Type::UNKNOWN &&
                    argType != sym->varArgsElementType) {
                    auto argGeneric = inferExprGenericType(call->args[i]);
                    throw SemanticError("Var-arg type mismatch in call to " + call->funcName +
                                        ": expected " +
                                        formatTypeWithGeneric(sym->varArgsElementType, nullptr) +
                                        ", got " + formatTypeWithGeneric(argType, argGeneric));
                }
            }
        }

        std::unordered_map<std::string, bool> seenKeyword;
        for (const auto& kw : call->keywordArgs) {
            if (seenKeyword[kw.first]) {
                throw SemanticError("Duplicate keyword argument '" + kw.first + "' in call to " +
                                    call->funcName);
            }
            seenKeyword[kw.first] = true;

            Type kwType = analyzeExpr(kw.second);
            bool matchedFixed = false;
            for (size_t i = 0; i < sym->paramNames.size(); ++i) {
                if (sym->paramNames[i] == kw.first) {
                    if (i < call->args.size()) {
                        throw SemanticError("Multiple values for argument '" + kw.first +
                                            "' in call to " + call->funcName);
                    }
                    Type expectedType = sym->paramTypes[i];
                    std::shared_ptr<GenericType> expectedGeneric = nullptr;
                    if (i < sym->paramGenericTypes.size()) {
                        expectedGeneric = sym->paramGenericTypes[i];
                    }

                    std::string jsonLoadsError;
                    bool handledJsonLoads =
                        tryAnnotateJsonLoadsTypedValue(kw.second, expectedGeneric, &jsonLoadsError);
                    if (handledJsonLoads && !jsonLoadsError.empty()) {
                        throw SemanticError(jsonLoadsError);
                    }

                    auto kwGeneric = inferExprGenericType(kw.second);
                    if (!isGenericArgCompatible(expectedGeneric, expectedType, kwGeneric, kwType)) {
                        throw SemanticError("Keyword argument type mismatch for '" + kw.first +
                                            "' in call to " + call->funcName + ": expected " +
                                            formatTypeWithGeneric(expectedType, expectedGeneric) +
                                            ", got " + formatTypeWithGeneric(kwType, kwGeneric));
                    }
                    assigned[i] = true;
                    matchedFixed = true;
                    break;
                }
            }

            if (!matchedFixed) {
                if (!sym->hasKwArgs) {
                    throw SemanticError("Unexpected keyword argument '" + kw.first +
                                        "' in call to " + call->funcName);
                }
                if (sym->kwArgsValueType != Type::UNKNOWN && kwType != sym->kwArgsValueType) {
                    auto kwGeneric = inferExprGenericType(kw.second);
                    throw SemanticError("Keyword var-arg type mismatch in call to " +
                                        call->funcName + ": expected " +
                                        formatTypeWithGeneric(sym->kwArgsValueType, nullptr) +
                                        ", got " + formatTypeWithGeneric(kwType, kwGeneric));
                }
            }
        }

        for (size_t i = 0; i < assigned.size(); ++i) {
            if (!assigned[i]) {
                throw SemanticError("Missing required argument '" + sym->paramNames[i] +
                                    "' in call to " + call->funcName);
            }
        }

        call->exprType = sym->returnType;
        return sym->returnType;
    }
    if (auto listLit = std::dynamic_pointer_cast<ListLiteral>(expr)) {
        Type elemType = Type::UNKNOWN;
        for (auto& elem : listLit->elements) {
            Type t = analyzeExpr(elem);
            if (elemType == Type::UNKNOWN) {
                elemType = t;
            } else if (t != Type::UNKNOWN && t != elemType) {
                throw SemanticError("All elements in list must have the same type");
            }
        }
        listLit->elementType = elemType;
        listLit->exprType = Type::LIST;
        return Type::LIST;
    }
    if (auto tupleLit = std::dynamic_pointer_cast<TupleLiteral>(expr)) {
        for (auto& elem : tupleLit->elements) {
            Type t = analyzeExpr(elem);
            tupleLit->elementTypes.push_back(t);
        }
        tupleLit->exprType = Type::TUPLE;
        return Type::TUPLE;
    }
    if (auto setLit = std::dynamic_pointer_cast<SetLiteral>(expr)) {
        Type elemType = Type::UNKNOWN;
        for (auto& elem : setLit->elements) {
            Type t = analyzeExpr(elem);
            if (elemType == Type::UNKNOWN) {
                elemType = t;
            } else if (t != Type::UNKNOWN && t != elemType) {
                throw SemanticError("All elements in set must have the same type");
            }
        }
        setLit->elementType = elemType;
        setLit->exprType = Type::SET;
        return Type::SET;
    }
    if (auto dictLit = std::dynamic_pointer_cast<DictLiteral>(expr)) {
        Type keyType = Type::UNKNOWN;
        Type valueType = Type::UNKNOWN;
        for (size_t i = 0; i < dictLit->keys.size(); ++i) {
            Type kt = analyzeExpr(dictLit->keys[i]);
            Type vt = analyzeExpr(dictLit->values[i]);
            if (keyType == Type::UNKNOWN) {
                keyType = kt;
            } else if (kt != Type::UNKNOWN && kt != keyType) {
                throw SemanticError("All keys in dict must have the same type");
            }
            if (valueType == Type::UNKNOWN) {
                valueType = vt;
            } else if (vt != Type::UNKNOWN && vt != valueType) {
                throw SemanticError("All values in dict must have the same type");
            }
        }
        dictLit->keyType = keyType;
        dictLit->valueType = valueType;
        dictLit->exprType = Type::DICT;
        return Type::DICT;
    }
    if (auto indexExpr = std::dynamic_pointer_cast<IndexExpr>(expr)) {
        Type targetType = analyzeExpr(indexExpr->target);
        Type indexType = analyzeExpr(indexExpr->index);

        if (targetType == Type::STRING) {
            if (indexType != Type::INT) {
                throw SemanticError("String slice index must be int");
            }
            indexExpr->exprType = Type::STRING;
            return Type::STRING;
        } else if (targetType == Type::LIST || targetType == Type::TUPLE) {
            if (indexType != Type::INT) {
                throw SemanticError("List/tuple index must be int");
            }
            if (targetType == Type::LIST) {
                indexExpr->exprType = targetType;
                return targetType;
            }
            throw SemanticError("Cannot index tuple directly");
        } else if (targetType == Type::DICT) {
            if (indexType != indexExpr->index->exprType) {
                throw SemanticError("Dict key type mismatch");
            }
            indexExpr->exprType = targetType;
            return targetType;
        }
        throw SemanticError("Cannot index type: " + typeToString(targetType));
    }
    if (auto sliceExpr = std::dynamic_pointer_cast<SliceExpr>(expr)) {
        Type targetType = analyzeExpr(sliceExpr->target);

        if (sliceExpr->start) {
            Type startType = analyzeExpr(sliceExpr->start);
            if (startType != Type::INT) {
                throw SemanticError("Slice start must be int");
            }
        }
        if (sliceExpr->stop) {
            Type stopType = analyzeExpr(sliceExpr->stop);
            if (stopType != Type::INT) {
                throw SemanticError("Slice stop must be int");
            }
        }
        if (sliceExpr->step) {
            Type stepType = analyzeExpr(sliceExpr->step);
            if (stepType != Type::INT) {
                throw SemanticError("Slice step must be int");
            }
        }

        if (targetType == Type::STRING) {
            sliceExpr->exprType = Type::STRING;
            return Type::STRING;
        } else if (targetType == Type::LIST) {
            sliceExpr->exprType = Type::LIST;
            return Type::LIST;
        } else {
            throw SemanticError("Cannot slice type: " + typeToString(targetType));
        }
    }
    if (auto methodCall = std::dynamic_pointer_cast<MethodCallExpr>(expr)) {
        auto isPathModuleTarget = [&](const ExprPtr& target) {
            if (auto moduleVar = std::dynamic_pointer_cast<VariableExpr>(target)) {
                std::string builtinModule = resolveBuiltinModuleName(moduleVar->name);
                if (builtinModule == "path")
                    return true;
                return false;
            }
            if (auto member = std::dynamic_pointer_cast<MemberAccessExpr>(target)) {
                if (member->member == "path") {
                    if (auto objVar = std::dynamic_pointer_cast<VariableExpr>(member->object)) {
                        std::string builtinModule = resolveBuiltinModuleName(objVar->name);
                        if (builtinModule == "os")
                            return true;
                    }
                }
            }
            return false;
        };

        if (auto moduleVar = std::dynamic_pointer_cast<VariableExpr>(methodCall->target)) {
            if (isBuiltinModuleName(moduleVar->name) &&
                importedBuiltinModules.find(moduleVar->name) == importedBuiltinModules.end()) {
                throw SemanticError("Module '" + moduleVar->name + "' is not imported");
            }
            std::string builtinModule = resolveBuiltinModuleName(moduleVar->name);
            if (builtinModule == "os") {
                if (methodCall->methodName == "listdir" || methodCall->methodName == "list_dir") {
                    if (methodCall->args.size() > 1) {
                        throw SemanticError("os." + methodCall->methodName +
                                            "() expects 0 or 1 arguments");
                    }
                    if (methodCall->args.size() == 1) {
                        Type argType = analyzeExpr(methodCall->args[0]);
                        if (argType != Type::STRING) {
                            throw SemanticError("os." + methodCall->methodName +
                                                "() path must be str, got " +
                                                typeToString(argType));
                        }
                    }
                    methodCall->elementType = Type::STRING;
                    methodCall->exprType = Type::LIST;
                    return Type::LIST;
                }
                if (methodCall->methodName == "makedirs") {
                    if (methodCall->args.size() < 1 || methodCall->args.size() > 2) {
                        throw SemanticError("os.makedirs() expects 1 or 2 arguments");
                    }
                    Type pathType = analyzeExpr(methodCall->args[0]);
                    if (pathType != Type::STRING) {
                        throw SemanticError("os.makedirs() path must be str, got " +
                                            typeToString(pathType));
                    }
                    if (methodCall->args.size() == 2) {
                        Type existOkType = analyzeExpr(methodCall->args[1]);
                        if (existOkType != Type::BOOL) {
                            throw SemanticError("os.makedirs() exist_ok must be bool, got " +
                                                typeToString(existOkType));
                        }
                    }
                    methodCall->exprType = Type::VOID;
                    return Type::VOID;
                }
                if (methodCall->methodName == "remove") {
                    if (methodCall->args.size() != 1) {
                        throw SemanticError("os.remove() expects exactly 1 argument");
                    }
                    Type pathType = analyzeExpr(methodCall->args[0]);
                    if (pathType != Type::STRING) {
                        throw SemanticError("os.remove() path must be str, got " +
                                            typeToString(pathType));
                    }
                    methodCall->exprType = Type::VOID;
                    return Type::VOID;
                }
                if (methodCall->methodName == "rename") {
                    if (methodCall->args.size() != 2) {
                        throw SemanticError("os.rename() expects exactly 2 arguments");
                    }
                    Type srcType = analyzeExpr(methodCall->args[0]);
                    Type dstType = analyzeExpr(methodCall->args[1]);
                    if (srcType != Type::STRING) {
                        throw SemanticError("os.rename() src must be str, got " +
                                            typeToString(srcType));
                    }
                    if (dstType != Type::STRING) {
                        throw SemanticError("os.rename() dst must be str, got " +
                                            typeToString(dstType));
                    }
                    methodCall->exprType = Type::VOID;
                    return Type::VOID;
                }
                if (methodCall->methodName == "stat") {
                    if (methodCall->args.size() != 1) {
                        throw SemanticError("os.stat() expects exactly 1 argument");
                    }
                    Type pathType = analyzeExpr(methodCall->args[0]);
                    if (pathType != Type::STRING) {
                        throw SemanticError("os.stat() path must be str, got " +
                                            typeToString(pathType));
                    }
                    methodCall->exprType = Type::DICT;
                    return Type::DICT;
                }
                if (methodCall->methodName == "getcwd") {
                    if (!methodCall->args.empty()) {
                        throw SemanticError("os.getcwd() expects 0 arguments");
                    }
                    methodCall->exprType = Type::STRING;
                    return Type::STRING;
                }
                if (methodCall->methodName == "chdir") {
                    if (methodCall->args.size() != 1) {
                        throw SemanticError("os.chdir() expects exactly 1 argument");
                    }
                    Type pathType = analyzeExpr(methodCall->args[0]);
                    if (pathType != Type::STRING) {
                        throw SemanticError("os.chdir() path must be str, got " +
                                            typeToString(pathType));
                    }
                    methodCall->exprType = Type::VOID;
                    return Type::VOID;
                }
            }

            if (builtinModule == "json") {
                if (methodCall->methodName == "dumps") {
                    if (methodCall->args.size() != 1) {
                        throw SemanticError("json.dumps() expects exactly 1 argument");
                    }
                    Type argType = analyzeExpr(methodCall->args[0]);
                    if (argType != Type::DICT) {
                        throw SemanticError(
                            "json.dumps() argument must be dict[str, scalar], got " +
                            typeToString(argType));
                    }

                    if (auto dictLit =
                            std::dynamic_pointer_cast<DictLiteral>(methodCall->args[0])) {
                        bool valueSupported =
                            (dictLit->valueType == Type::STRING ||
                             dictLit->valueType == Type::INT || dictLit->valueType == Type::FLOAT ||
                             dictLit->valueType == Type::BOOL);
                        if (dictLit->keyType != Type::STRING || !valueSupported) {
                            throw SemanticError("json.dumps() currently supports dict[str, "
                                                "str|int|float|bool] only");
                        }
                    } else if (auto varExpr =
                                   std::dynamic_pointer_cast<VariableExpr>(methodCall->args[0])) {
                        if (Symbol* dictSym = lookup(varExpr->name)) {
                            bool valueSupported = false;
                            if (dictSym->genericType &&
                                dictSym->genericType->baseType == Type::DICT &&
                                dictSym->genericType->typeArgs.size() == 2) {
                                Type valueType = dictSym->genericType->typeArgs[1];
                                valueSupported =
                                    (valueType == Type::STRING || valueType == Type::INT ||
                                     valueType == Type::FLOAT || valueType == Type::BOOL);
                            }
                            if (!dictSym->genericType ||
                                dictSym->genericType->baseType != Type::DICT ||
                                dictSym->genericType->typeArgs.size() != 2 ||
                                dictSym->genericType->typeArgs[0] != Type::STRING ||
                                !valueSupported) {
                                throw SemanticError("json.dumps() currently supports dict[str, "
                                                    "str|int|float|bool] only");
                            }
                        }
                    }

                    methodCall->exprType = Type::STRING;
                    return Type::STRING;
                }

                if (methodCall->methodName == "loads") {
                    if (methodCall->args.size() != 1) {
                        throw SemanticError("json.loads() expects exactly 1 argument");
                    }
                    Type argType = analyzeExpr(methodCall->args[0]);
                    if (argType != Type::STRING) {
                        throw SemanticError("json.loads() argument must be str, got " +
                                            typeToString(argType));
                    }
                    methodCall->exprType = Type::DICT;
                    return Type::DICT;
                }
            }

            if (builtinModule == "re") {
                auto expectStrArg = [&](size_t index, const std::string& label) {
                    Type argType = analyzeExpr(methodCall->args[index]);
                    if (argType != Type::STRING) {
                        throw SemanticError("re." + methodCall->methodName + "() " + label +
                                            " must be str, got " + typeToString(argType));
                    }
                };
                auto expectIntArg = [&](size_t index, const std::string& label) {
                    Type argType = analyzeExpr(methodCall->args[index]);
                    if (argType != Type::INT) {
                        throw SemanticError("re." + methodCall->methodName + "() " + label +
                                            " must be int, got " + typeToString(argType));
                    }
                };

                if (methodCall->methodName == "compile") {
                    if (methodCall->args.size() < 1 || methodCall->args.size() > 2) {
                        throw SemanticError("re.compile() expects 1 or 2 arguments");
                    }
                    expectStrArg(0, "pattern");
                    if (methodCall->args.size() == 2) {
                        expectIntArg(1, "flags");
                    }
                    methodCall->exprType = Type::UNKNOWN;
                    return Type::UNKNOWN;
                }

                if (methodCall->methodName == "match" || methodCall->methodName == "search" ||
                    methodCall->methodName == "fullmatch") {
                    if (methodCall->args.size() < 2 || methodCall->args.size() > 5) {
                        throw SemanticError("re." + methodCall->methodName +
                                            "() expects 2 to 5 arguments");
                    }
                    expectStrArg(0, "pattern");
                    expectStrArg(1, "string");
                    if (methodCall->args.size() >= 3) {
                        expectIntArg(2, "pos");
                    }
                    if (methodCall->args.size() >= 4) {
                        expectIntArg(3, "endpos");
                    }
                    if (methodCall->args.size() >= 5) {
                        expectIntArg(4, "flags");
                    }
                    methodCall->exprType = Type::UNKNOWN;
                    return Type::UNKNOWN;
                }

                if (methodCall->methodName == "findall" || methodCall->methodName == "split") {
                    if (methodCall->methodName == "split") {
                        if (methodCall->args.size() < 2 || methodCall->args.size() > 4) {
                            throw SemanticError("re.split() expects 2 to 4 arguments");
                        }
                    } else if (methodCall->args.size() < 2 || methodCall->args.size() > 5) {
                        throw SemanticError("re." + methodCall->methodName +
                                            "() expects 2 to 5 arguments");
                    }
                    expectStrArg(0, "pattern");
                    expectStrArg(1, "string");
                    if (methodCall->methodName == "split") {
                        if (methodCall->args.size() >= 3) {
                            expectIntArg(2, "maxsplit");
                        }
                        if (methodCall->args.size() >= 4) {
                            expectIntArg(3, "flags");
                        }
                    } else {
                        if (methodCall->args.size() >= 3) {
                            expectIntArg(2, "pos");
                        }
                        if (methodCall->args.size() >= 4) {
                            expectIntArg(3, "endpos");
                        }
                        if (methodCall->args.size() >= 5) {
                            expectIntArg(4, "flags");
                        }
                    }
                    methodCall->elementType = Type::STRING;
                    methodCall->exprType = Type::LIST;
                    return Type::LIST;
                }

                if (methodCall->methodName == "finditer") {
                    if (methodCall->args.size() < 2 || methodCall->args.size() > 5) {
                        throw SemanticError("re.finditer() expects 2 to 5 arguments");
                    }
                    expectStrArg(0, "pattern");
                    expectStrArg(1, "string");
                    if (methodCall->args.size() >= 3) {
                        expectIntArg(2, "pos");
                    }
                    if (methodCall->args.size() >= 4) {
                        expectIntArg(3, "endpos");
                    }
                    if (methodCall->args.size() >= 5) {
                        expectIntArg(4, "flags");
                    }
                    methodCall->exprType = Type::UNKNOWN;
                    return Type::UNKNOWN;
                }

                if (methodCall->methodName == "sub") {
                    if (methodCall->args.size() < 3 || methodCall->args.size() > 5) {
                        throw SemanticError("re.sub() expects 3 to 5 arguments");
                    }
                    expectStrArg(0, "pattern");
                    expectStrArg(1, "repl");
                    expectStrArg(2, "string");
                    if (methodCall->args.size() >= 4) {
                        expectIntArg(3, "count");
                    }
                    if (methodCall->args.size() >= 5) {
                        expectIntArg(4, "flags");
                    }
                    methodCall->exprType = Type::STRING;
                    return Type::STRING;
                }

                if (methodCall->methodName == "escape") {
                    if (methodCall->args.size() != 1) {
                        throw SemanticError("re.escape() expects exactly 1 argument");
                    }
                    expectStrArg(0, "string");
                    methodCall->exprType = Type::STRING;
                    return Type::STRING;
                }

                if (methodCall->methodName == "purge") {
                    if (!methodCall->args.empty()) {
                        throw SemanticError("re.purge() expects 0 arguments");
                    }
                    methodCall->exprType = Type::VOID;
                    return Type::VOID;
                }

                throw SemanticError("Unknown re method: " + methodCall->methodName);
            }
        }

        if (isPathModuleTarget(methodCall->target)) {
            const std::string pathModuleName = "os.path";
            auto expectOneStrArg = [&]() {
                if (methodCall->args.size() != 1) {
                    throw SemanticError(pathModuleName + "." + methodCall->methodName +
                                        "() expects exactly 1 argument");
                }
                Type argType = analyzeExpr(methodCall->args[0]);
                if (argType != Type::STRING) {
                    throw SemanticError(pathModuleName + "." + methodCall->methodName +
                                        "() path must be str, got " + typeToString(argType));
                }
            };

            if (methodCall->methodName == "join") {
                if (methodCall->args.empty()) {
                    throw SemanticError(pathModuleName + ".join() expects at least 1 argument");
                }
                for (size_t i = 0; i < methodCall->args.size(); ++i) {
                    Type argType = analyzeExpr(methodCall->args[i]);
                    if (argType != Type::STRING) {
                        throw SemanticError(pathModuleName + ".join() argument " +
                                            std::to_string(i + 1) + " must be str, got " +
                                            typeToString(argType));
                    }
                }
                methodCall->exprType = Type::STRING;
                return Type::STRING;
            }
            if (methodCall->methodName == "dirname" || methodCall->methodName == "basename" ||
                methodCall->methodName == "abspath" || methodCall->methodName == "normpath") {
                expectOneStrArg();
                methodCall->exprType = Type::STRING;
                return Type::STRING;
            }
            if (methodCall->methodName == "exists" || methodCall->methodName == "isfile" ||
                methodCall->methodName == "isdir" || methodCall->methodName == "isabs") {
                expectOneStrArg();
                methodCall->exprType = Type::BOOL;
                return Type::BOOL;
            }
            if (methodCall->methodName == "realpath") {
                expectOneStrArg();
                methodCall->exprType = Type::STRING;
                return Type::STRING;
            }
            if (methodCall->methodName == "relpath") {
                if (methodCall->args.empty() || methodCall->args.size() > 2) {
                    throw SemanticError(pathModuleName + ".relpath() expects 1 or 2 arguments");
                }
                for (size_t i = 0; i < methodCall->args.size(); ++i) {
                    Type argType = analyzeExpr(methodCall->args[i]);
                    if (argType != Type::STRING) {
                        throw SemanticError(pathModuleName + ".relpath() argument " +
                                            std::to_string(i + 1) + " must be str, got " +
                                            typeToString(argType));
                    }
                }
                methodCall->exprType = Type::STRING;
                return Type::STRING;
            }
            if (methodCall->methodName == "split" || methodCall->methodName == "splitext") {
                expectOneStrArg();
                methodCall->elementType = Type::STRING;
                methodCall->exprType = Type::LIST;
                return Type::LIST;
            }
            throw SemanticError(pathModuleName + " has no method " + methodCall->methodName);
        }

        Type targetType = analyzeExpr(methodCall->target);

        if (targetType == Type::STRING) {
            if (methodCall->methodName == "split") {
                for (auto& arg : methodCall->args) {
                    Type argType = analyzeExpr(arg);
                    if (argType != Type::STRING) {
                        throw SemanticError("split() argument must be string");
                    }
                }
                methodCall->elementType = Type::STRING;
                methodCall->exprType = Type::LIST;
                return Type::LIST;
            } else if (methodCall->methodName == "join") {
                if (methodCall->args.size() != 1) {
                    throw SemanticError("join() expects 1 argument");
                }
                Type argType = analyzeExpr(methodCall->args[0]);
                if (argType != Type::LIST) {
                    throw SemanticError("join() argument must be list");
                }
                methodCall->exprType = Type::STRING;
                return Type::STRING;
            } else if (methodCall->methodName == "strip") {
                methodCall->exprType = Type::STRING;
                return Type::STRING;
            } else {
                throw SemanticError("Unknown string method: " + methodCall->methodName);
            }
        } else if (targetType == Type::LIST) {
            Type listElementType = Type::UNKNOWN;
            auto listGeneric = inferExprGenericType(methodCall->target);
            if (listGeneric && listGeneric->baseType == Type::LIST &&
                !listGeneric->typeArgs.empty()) {
                listElementType = listGeneric->typeArgs[0];
            }

            auto ensureListElementCompatible = [&](const ExprPtr& argExpr,
                                                   const std::string& methodName) {
                Type argType = analyzeExpr(argExpr);
                if (listElementType != Type::UNKNOWN && argType != Type::UNKNOWN &&
                    argType != listElementType) {
                    throw SemanticError(methodName +
                                        "() argument type must match list element type");
                }
                return argType;
            };

            if (methodCall->methodName == "append") {
                if (methodCall->args.size() != 1) {
                    throw SemanticError("append() expects 1 argument");
                }
                ensureListElementCompatible(methodCall->args[0], "append");
                methodCall->exprType = Type::VOID;
                return Type::VOID;
            } else if (methodCall->methodName == "insert") {
                if (methodCall->args.size() != 2) {
                    throw SemanticError("insert() expects 2 arguments");
                }
                Type indexType = analyzeExpr(methodCall->args[0]);
                if (indexType != Type::INT) {
                    throw SemanticError("insert() first argument must be int");
                }
                ensureListElementCompatible(methodCall->args[1], "insert");
                methodCall->exprType = Type::VOID;
                return Type::VOID;
            } else if (methodCall->methodName == "extend") {
                if (methodCall->args.size() != 1) {
                    throw SemanticError("extend() expects 1 argument");
                }
                Type argType = analyzeExpr(methodCall->args[0]);
                if (argType != Type::LIST) {
                    throw SemanticError("extend() argument must be list");
                }
                auto argGeneric = inferExprGenericType(methodCall->args[0]);
                if (listElementType != Type::UNKNOWN && argGeneric &&
                    argGeneric->baseType == Type::LIST && !argGeneric->typeArgs.empty() &&
                    !isTypeMatch(listElementType, argGeneric->typeArgs[0])) {
                    throw SemanticError(
                        "extend() argument element type must match list element type");
                }
                methodCall->exprType = Type::VOID;
                return Type::VOID;
            } else if (methodCall->methodName == "pop") {
                if (methodCall->args.size() > 1) {
                    throw SemanticError("pop() expects 0 or 1 argument");
                }
                if (methodCall->args.size() == 1) {
                    Type indexType = analyzeExpr(methodCall->args[0]);
                    if (indexType != Type::INT) {
                        throw SemanticError("pop() index must be int");
                    }
                }
                methodCall->elementType =
                    (listElementType == Type::UNKNOWN) ? Type::INT : listElementType;
                methodCall->exprType = methodCall->elementType;
                return methodCall->exprType;
            } else if (methodCall->methodName == "remove") {
                if (methodCall->args.size() != 1) {
                    throw SemanticError("remove() expects 1 argument");
                }
                ensureListElementCompatible(methodCall->args[0], "remove");
                methodCall->exprType = Type::VOID;
                return Type::VOID;
            } else if (methodCall->methodName == "clear") {
                if (!methodCall->args.empty()) {
                    throw SemanticError("clear() expects 0 arguments");
                }
                methodCall->exprType = Type::VOID;
                return Type::VOID;
            } else if (methodCall->methodName == "index") {
                if (methodCall->args.size() != 1) {
                    throw SemanticError("index() expects 1 argument");
                }
                ensureListElementCompatible(methodCall->args[0], "index");
                methodCall->exprType = Type::INT;
                return Type::INT;
            } else if (methodCall->methodName == "count") {
                if (methodCall->args.size() != 1) {
                    throw SemanticError("count() expects 1 argument");
                }
                ensureListElementCompatible(methodCall->args[0], "count");
                methodCall->exprType = Type::INT;
                return Type::INT;
            } else if (methodCall->methodName == "reverse") {
                if (!methodCall->args.empty()) {
                    throw SemanticError("reverse() expects 0 arguments");
                }
                methodCall->exprType = Type::VOID;
                return Type::VOID;
            } else if (methodCall->methodName == "sort") {
                if (!methodCall->args.empty()) {
                    throw SemanticError("sort() expects 0 arguments");
                }
                if (listElementType != Type::UNKNOWN && listElementType != Type::INT &&
                    listElementType != Type::FLOAT && listElementType != Type::STRING &&
                    listElementType != Type::BOOL) {
                    throw SemanticError(
                        "sort() list element type must be int, float, bool, or str");
                }
                methodCall->exprType = Type::VOID;
                return Type::VOID;
            } else if (methodCall->methodName == "copy") {
                if (!methodCall->args.empty()) {
                    throw SemanticError("copy() expects 0 arguments");
                }
                methodCall->elementType =
                    (listElementType == Type::UNKNOWN) ? Type::INT : listElementType;
                methodCall->exprType = Type::LIST;
                return Type::LIST;
            } else {
                throw SemanticError("Unknown list method: " + methodCall->methodName);
            }
        } else if (targetType == Type::SET) {
            Type setElementType = Type::UNKNOWN;
            auto setGeneric = inferExprGenericType(methodCall->target);
            if (setGeneric && setGeneric->baseType == Type::SET && !setGeneric->typeArgs.empty()) {
                setElementType = setGeneric->typeArgs[0];
            }

            auto ensureSetElementCompatible = [&](const ExprPtr& argExpr,
                                                  const std::string& methodName) {
                Type argType = analyzeExpr(argExpr);
                if (setElementType != Type::UNKNOWN && argType != Type::UNKNOWN &&
                    !isTypeMatch(setElementType, argType)) {
                    throw SemanticError(methodName +
                                        "() argument type must match set element type");
                }
            };

            auto ensureSetArgCompatible = [&](const ExprPtr& argExpr,
                                              const std::string& methodName) {
                Type argType = analyzeExpr(argExpr);
                if (argType != Type::SET) {
                    throw SemanticError(methodName + "() argument must be set");
                }
                auto argGeneric = inferExprGenericType(argExpr);
                if (setElementType != Type::UNKNOWN && argGeneric &&
                    argGeneric->baseType == Type::SET && !argGeneric->typeArgs.empty() &&
                    !isTypeMatch(setElementType, argGeneric->typeArgs[0])) {
                    throw SemanticError(methodName +
                                        "() argument element type must match set element type");
                }
            };

            if (methodCall->methodName == "add") {
                if (methodCall->args.size() != 1) {
                    throw SemanticError("add() expects exactly 1 argument");
                }
                ensureSetElementCompatible(methodCall->args[0], "add");
                methodCall->exprType = Type::VOID;
                return Type::VOID;
            } else if (methodCall->methodName == "remove") {
                if (methodCall->args.size() != 1) {
                    throw SemanticError("remove() expects exactly 1 argument");
                }
                ensureSetElementCompatible(methodCall->args[0], "remove");
                methodCall->exprType = Type::VOID;
                return Type::VOID;
            } else if (methodCall->methodName == "union") {
                if (methodCall->args.empty()) {
                    throw SemanticError("union() expects at least 1 argument");
                }
                for (const auto& arg : methodCall->args) {
                    ensureSetArgCompatible(arg, "union");
                }
                methodCall->exprType = Type::SET;
                return Type::SET;
            } else if (methodCall->methodName == "update") {
                if (methodCall->args.empty()) {
                    throw SemanticError("update() expects at least 1 argument");
                }
                for (const auto& arg : methodCall->args) {
                    ensureSetArgCompatible(arg, "update");
                }
                methodCall->exprType = Type::VOID;
                return Type::VOID;
            } else {
                throw SemanticError("Unknown set method: " + methodCall->methodName);
            }
        } else if (targetType == Type::DICT) {
            if (methodCall->methodName == "get") {
                if (methodCall->args.size() != 1 && methodCall->args.size() != 2) {
                    throw SemanticError("get() expects 1 or 2 arguments");
                }
                Type keyType = analyzeExpr(methodCall->args[0]);
                if (methodCall->args.size() == 2) {
                    analyzeExpr(methodCall->args[1]);
                }
                methodCall->exprType = targetType;
                return targetType;
            } else if (methodCall->methodName == "pop") {
                if (methodCall->args.size() != 1 && methodCall->args.size() != 2) {
                    throw SemanticError("pop() expects 1 or 2 arguments");
                }
                Type keyType = analyzeExpr(methodCall->args[0]);

                Type dictValueType = Type::INT;
                auto targetGeneric = inferExprGenericType(methodCall->target);
                if (targetGeneric && targetGeneric->baseType == Type::DICT &&
                    targetGeneric->typeArgs.size() == 2) {
                    Type dictKeyType = targetGeneric->typeArgs[0];
                    dictValueType = targetGeneric->typeArgs[1];
                    if (dictKeyType != Type::UNKNOWN && keyType != Type::UNKNOWN &&
                        !isTypeMatch(dictKeyType, keyType)) {
                        throw SemanticError("pop() key type must match dict key type");
                    }
                }

                if (methodCall->args.size() == 2) {
                    Type defaultType = analyzeExpr(methodCall->args[1]);
                    if (dictValueType != Type::UNKNOWN && defaultType != Type::UNKNOWN &&
                        !isTypeMatch(dictValueType, defaultType)) {
                        throw SemanticError("pop() default value type must match dict value type");
                    }
                }

                methodCall->exprType = dictValueType;
                return methodCall->exprType;
            } else if (methodCall->methodName == "update") {
                if (methodCall->args.size() != 1) {
                    throw SemanticError("update() expects exactly 1 argument");
                }
                Type argType = analyzeExpr(methodCall->args[0]);
                if (argType != Type::DICT) {
                    throw SemanticError("update() argument must be dict");
                }
                auto targetGeneric = inferExprGenericType(methodCall->target);
                auto argGeneric = inferExprGenericType(methodCall->args[0]);
                if (targetGeneric && argGeneric && targetGeneric->baseType == Type::DICT &&
                    argGeneric->baseType == Type::DICT && targetGeneric->typeArgs.size() == 2 &&
                    argGeneric->typeArgs.size() == 2 &&
                    (!isTypeMatch(targetGeneric->typeArgs[0], argGeneric->typeArgs[0]) ||
                     !isTypeMatch(targetGeneric->typeArgs[1], argGeneric->typeArgs[1]))) {
                    throw SemanticError("update() argument key/value types must match dict type");
                }
                methodCall->exprType = Type::VOID;
                return Type::VOID;
            } else {
                throw SemanticError("Unknown dict method: " + methodCall->methodName);
            }
        } else if (targetType == Type::UNKNOWN) {
            bool classRefAccess = false;
            std::string className = inferObjectClassName(methodCall->target);
            if (auto classRef = std::dynamic_pointer_cast<VariableExpr>(methodCall->target)) {
                auto clsIt = classTable.find(classRef->name);
                if (clsIt != classTable.end()) {
                    className = classRef->name;
                    classRefAccess = true;
                }
            }

            if (className == "__pycpp_file") {
                if (methodCall->methodName == "truncate") {
                    if (methodCall->args.size() > 1) {
                        throw SemanticError("truncate() expects 0 or 1 argument");
                    }
                    if (methodCall->args.size() == 1) {
                        Type t = analyzeExpr(methodCall->args[0]);
                        if (t != Type::INT) {
                            throw SemanticError("truncate() size argument must be int, got " +
                                                typeToString(t));
                        }
                    }
                    methodCall->exprType = Type::INT;
                    return Type::INT;
                }
                if (methodCall->methodName == "readable" || methodCall->methodName == "writable" ||
                    methodCall->methodName == "seekable") {
                    if (!methodCall->args.empty()) {
                        throw SemanticError(methodCall->methodName + "() expects 0 arguments");
                    }
                    methodCall->exprType = Type::BOOL;
                    return Type::BOOL;
                }
                if (methodCall->methodName == "read") {
                    if (methodCall->args.size() > 1) {
                        throw SemanticError("read() expects 0 or 1 argument");
                    }
                    if (methodCall->args.size() == 1) {
                        Type t = analyzeExpr(methodCall->args[0]);
                        if (t != Type::INT) {
                            throw SemanticError("read() size argument must be int, got " +
                                                typeToString(t));
                        }
                    }
                    methodCall->exprType = Type::STRING;
                    return Type::STRING;
                }
                if (methodCall->methodName == "readline") {
                    if (methodCall->args.size() > 1) {
                        throw SemanticError("readline() expects 0 or 1 argument");
                    }
                    if (methodCall->args.size() == 1) {
                        Type t = analyzeExpr(methodCall->args[0]);
                        if (t != Type::INT) {
                            throw SemanticError("readline() size argument must be int, got " +
                                                typeToString(t));
                        }
                    }
                    methodCall->exprType = Type::STRING;
                    return Type::STRING;
                }
                if (methodCall->methodName == "readlines") {
                    if (!methodCall->args.empty()) {
                        throw SemanticError("readlines() expects 0 arguments");
                    }
                    methodCall->elementType = Type::STRING;
                    methodCall->exprType = Type::LIST;
                    return Type::LIST;
                }
                if (methodCall->methodName == "write") {
                    if (methodCall->args.size() != 1) {
                        throw SemanticError("write() expects 1 argument");
                    }
                    Type t = analyzeExpr(methodCall->args[0]);
                    if (t != Type::STRING) {
                        throw SemanticError("write() argument must be str, got " + typeToString(t));
                    }
                    methodCall->exprType = Type::VOID;
                    return Type::VOID;
                }
                if (methodCall->methodName == "writelines") {
                    if (methodCall->args.size() != 1) {
                        throw SemanticError("writelines() expects 1 argument");
                    }
                    Type t = analyzeExpr(methodCall->args[0]);
                    if (t != Type::LIST) {
                        throw SemanticError("writelines() argument must be list[str], got " +
                                            typeToString(t));
                    }
                    Type elemType = Type::UNKNOWN;
                    if (auto listLit =
                            std::dynamic_pointer_cast<ListLiteral>(methodCall->args[0])) {
                        elemType = listLit->elementType;
                    } else if (auto varExpr =
                                   std::dynamic_pointer_cast<VariableExpr>(methodCall->args[0])) {
                        if (Symbol* listSym = lookup(varExpr->name)) {
                            if (listSym->genericType &&
                                listSym->genericType->baseType == Type::LIST &&
                                !listSym->genericType->typeArgs.empty()) {
                                elemType = listSym->genericType->typeArgs[0];
                            }
                        }
                    }
                    if (elemType != Type::UNKNOWN && elemType != Type::STRING) {
                        throw SemanticError("writelines() argument must be list[str]");
                    }
                    methodCall->exprType = Type::VOID;
                    return Type::VOID;
                }
                if (methodCall->methodName == "flush") {
                    if (!methodCall->args.empty()) {
                        throw SemanticError("flush() expects 0 arguments");
                    }
                    methodCall->exprType = Type::VOID;
                    return Type::VOID;
                }
                if (methodCall->methodName == "seek") {
                    if (methodCall->args.size() != 1 && methodCall->args.size() != 2) {
                        throw SemanticError("seek() expects 1 or 2 arguments");
                    }
                    Type offType = analyzeExpr(methodCall->args[0]);
                    if (offType != Type::INT) {
                        throw SemanticError("seek() offset must be int, got " +
                                            typeToString(offType));
                    }
                    if (methodCall->args.size() == 2) {
                        Type whenceType = analyzeExpr(methodCall->args[1]);
                        if (whenceType != Type::INT) {
                            throw SemanticError("seek() whence must be int, got " +
                                                typeToString(whenceType));
                        }
                    }
                    methodCall->exprType = Type::VOID;
                    return Type::VOID;
                }
                if (methodCall->methodName == "tell") {
                    if (!methodCall->args.empty()) {
                        throw SemanticError("tell() expects 0 arguments");
                    }
                    methodCall->exprType = Type::INT;
                    return Type::INT;
                }
                if (methodCall->methodName == "close") {
                    if (!methodCall->args.empty()) {
                        throw SemanticError("close() expects 0 arguments");
                    }
                    methodCall->exprType = Type::VOID;
                    return Type::VOID;
                }
                throw SemanticError("Type file has no method " + methodCall->methodName);
            }

            if (className == "__pycpp_re_pattern") {
                auto expectStrArg = [&](size_t index, const std::string& label) {
                    Type argType = analyzeExpr(methodCall->args[index]);
                    if (argType != Type::STRING) {
                        throw SemanticError("Pattern." + methodCall->methodName + "() " + label +
                                            " must be str, got " + typeToString(argType));
                    }
                };
                auto expectIntArg = [&](size_t index, const std::string& label) {
                    Type argType = analyzeExpr(methodCall->args[index]);
                    if (argType != Type::INT) {
                        throw SemanticError("Pattern." + methodCall->methodName + "() " + label +
                                            " must be int, got " + typeToString(argType));
                    }
                };

                if (methodCall->methodName == "match" || methodCall->methodName == "search" ||
                    methodCall->methodName == "fullmatch") {
                    if (methodCall->args.size() < 1 || methodCall->args.size() > 3) {
                        throw SemanticError("Pattern." + methodCall->methodName +
                                            "() expects 1 to 3 arguments");
                    }
                    expectStrArg(0, "string");
                    if (methodCall->args.size() >= 2) {
                        expectIntArg(1, "pos");
                    }
                    if (methodCall->args.size() >= 3) {
                        expectIntArg(2, "endpos");
                    }
                    methodCall->exprType = Type::UNKNOWN;
                    return Type::UNKNOWN;
                }

                if (methodCall->methodName == "findall") {
                    if (methodCall->args.size() < 1 || methodCall->args.size() > 3) {
                        throw SemanticError("Pattern." + methodCall->methodName +
                                            "() expects 1 to 3 arguments");
                    }
                    expectStrArg(0, "string");
                    if (methodCall->args.size() >= 2) {
                        expectIntArg(1, "pos");
                    }
                    if (methodCall->args.size() >= 3) {
                        expectIntArg(2, "endpos");
                    }
                    methodCall->elementType = Type::STRING;
                    methodCall->exprType = Type::LIST;
                    return Type::LIST;
                }

                if (methodCall->methodName == "finditer") {
                    if (methodCall->args.size() < 1 || methodCall->args.size() > 3) {
                        throw SemanticError("Pattern.finditer() expects 1 to 3 arguments");
                    }
                    expectStrArg(0, "string");
                    if (methodCall->args.size() >= 2) {
                        expectIntArg(1, "pos");
                    }
                    if (methodCall->args.size() >= 3) {
                        expectIntArg(2, "endpos");
                    }
                    methodCall->exprType = Type::UNKNOWN;
                    return Type::UNKNOWN;
                }

                if (methodCall->methodName == "split") {
                    if (methodCall->args.size() < 1 || methodCall->args.size() > 2) {
                        throw SemanticError("Pattern.split() expects 1 or 2 arguments");
                    }
                    expectStrArg(0, "string");
                    if (methodCall->args.size() == 2) {
                        expectIntArg(1, "maxsplit");
                    }
                    methodCall->elementType = Type::STRING;
                    methodCall->exprType = Type::LIST;
                    return Type::LIST;
                }

                if (methodCall->methodName == "sub") {
                    if (methodCall->args.size() < 2 || methodCall->args.size() > 3) {
                        throw SemanticError("Pattern.sub() expects 2 or 3 arguments");
                    }
                    expectStrArg(0, "repl");
                    expectStrArg(1, "string");
                    if (methodCall->args.size() == 3) {
                        expectIntArg(2, "count");
                    }
                    methodCall->exprType = Type::STRING;
                    return Type::STRING;
                }

                throw SemanticError("Type Pattern has no method " + methodCall->methodName);
            }

            if (className == "__pycpp_re_match") {
                auto expectOptionalGroupArg = [&](const std::string& methodName) {
                    if (methodCall->args.size() > 1) {
                        throw SemanticError("Match." + methodName + "() expects 0 or 1 arguments");
                    }
                    if (methodCall->args.size() == 1) {
                        Type argType = analyzeExpr(methodCall->args[0]);
                        if (argType != Type::INT && argType != Type::STRING) {
                            throw SemanticError("Match." + methodName +
                                                "() group selector must be int or str, got " +
                                                typeToString(argType));
                        }
                    }
                };

                if (methodCall->methodName == "group") {
                    expectOptionalGroupArg("group");
                    methodCall->exprType = Type::STRING;
                    return Type::STRING;
                }
                if (methodCall->methodName == "groups") {
                    if (methodCall->args.size() > 1) {
                        throw SemanticError("Match.groups() expects 0 or 1 arguments");
                    }
                    if (methodCall->args.size() == 1) {
                        Type argType = analyzeExpr(methodCall->args[0]);
                        if (argType != Type::STRING) {
                            throw SemanticError("Match.groups() default must be str, got " +
                                                typeToString(argType));
                        }
                    }
                    methodCall->elementType = Type::STRING;
                    methodCall->exprType = Type::LIST;
                    return Type::LIST;
                }
                if (methodCall->methodName == "groupdict") {
                    if (methodCall->args.size() > 1) {
                        throw SemanticError("Match.groupdict() expects 0 or 1 arguments");
                    }
                    if (methodCall->args.size() == 1) {
                        Type argType = analyzeExpr(methodCall->args[0]);
                        if (argType != Type::STRING) {
                            throw SemanticError("Match.groupdict() default must be str, got " +
                                                typeToString(argType));
                        }
                    }
                    methodCall->exprType = Type::DICT;
                    return Type::DICT;
                }
                if (methodCall->methodName == "start" || methodCall->methodName == "end") {
                    expectOptionalGroupArg(methodCall->methodName);
                    methodCall->exprType = Type::INT;
                    return Type::INT;
                }
                if (methodCall->methodName == "span") {
                    expectOptionalGroupArg("span");
                    methodCall->exprType = Type::TUPLE;
                    return Type::TUPLE;
                }
                if (methodCall->methodName == "expand") {
                    if (methodCall->args.size() != 1) {
                        throw SemanticError("Match.expand() expects 1 argument");
                    }
                    Type argType = analyzeExpr(methodCall->args[0]);
                    if (argType != Type::STRING) {
                        throw SemanticError("Match.expand() template must be str, got " +
                                            typeToString(argType));
                    }
                    methodCall->exprType = Type::STRING;
                    return Type::STRING;
                }
                throw SemanticError("Type Match has no method " + methodCall->methodName);
            }

            if (className == "__pycpp_re_iter") {
                if (methodCall->methodName == "has_next") {
                    if (!methodCall->args.empty()) {
                        throw SemanticError("RegexIterator.has_next() expects 0 arguments");
                    }
                    methodCall->exprType = Type::BOOL;
                    return Type::BOOL;
                }
                if (methodCall->methodName == "next") {
                    if (!methodCall->args.empty()) {
                        throw SemanticError("RegexIterator.next() expects 0 arguments");
                    }
                    methodCall->exprType = Type::UNKNOWN;
                    return Type::UNKNOWN;
                }
                throw SemanticError("Type RegexIterator has no method " + methodCall->methodName);
            }

            if (!className.empty()) {
                auto clsIt = classTable.find(className);
                if (clsIt != classTable.end()) {
                    auto calledMethod = findMethodByName(clsIt->second, methodCall->methodName);
                    if (!calledMethod) {
                        throw SemanticError("Class '" + className + "' has no method '" +
                                            methodCall->methodName + "'");
                    }
                    if (classRefAccess && !calledMethod->isStatic && !calledMethod->isClassMethod) {
                        throw SemanticError("Method '" + methodCall->methodName + "' of class '" +
                                            className + "' is not callable on class");
                    }

                    size_t offset = 0;
                    if (!calledMethod->params.empty()) {
                        if (calledMethod->isClassMethod && calledMethod->params[0].name == "cls") {
                            offset = 1;
                        } else if (!calledMethod->isStatic &&
                                   calledMethod->params[0].name == "self") {
                            offset = 1;
                        }
                    }

                    size_t expectedArgs = calledMethod->params.size() >= offset
                                              ? calledMethod->params.size() - offset
                                              : 0;
                    if (methodCall->args.size() != expectedArgs) {
                        throw SemanticError("Argument count mismatch in method call to '" +
                                            className + "." + methodCall->methodName + "'");
                    }

                    for (size_t i = 0; i < methodCall->args.size(); ++i) {
                        Type argType = analyzeExpr(methodCall->args[i]);
                        Type expectedType = calledMethod->params[i + offset].paramType;
                        if (expectedType != Type::UNKNOWN && argType != expectedType) {
                            throw SemanticError("Argument type mismatch in method call to '" +
                                                className + "." + methodCall->methodName + "'");
                        }
                    }

                    methodCall->isClassCall =
                        classRefAccess && (calledMethod->isStatic || calledMethod->isClassMethod);
                    methodCall->exprType = calledMethod->returnType;
                    return calledMethod->returnType;
                }
            }
        }
        throw SemanticError("Type " + typeToString(targetType) + " has no method " +
                            methodCall->methodName);
    }
    if (auto rangeExpr = std::dynamic_pointer_cast<RangeExpr>(expr)) {
        Type startType = analyzeExpr(rangeExpr->start);
        Type endType = analyzeExpr(rangeExpr->end);
        if (startType != Type::INT) {
            throw SemanticError("range() start must be int, got " + typeToString(startType));
        }
        if (endType != Type::INT) {
            throw SemanticError("range() end must be int, got " + typeToString(endType));
        }
        if (rangeExpr->step) {
            Type stepType = analyzeExpr(rangeExpr->step);
            if (stepType != Type::INT) {
                throw SemanticError("range() step must be int, got " + typeToString(stepType));
            }
        }
        rangeExpr->exprType = Type::LIST;
        return Type::LIST;
    }
    if (auto enumExpr = std::dynamic_pointer_cast<EnumerateExpr>(expr)) {
        Type iterType = analyzeExpr(enumExpr->iterable);
        if (iterType != Type::LIST) {
            throw SemanticError("enumerate() iterable must be a list, got " +
                                typeToString(iterType));
        }
        enumExpr->exprType = Type::LIST;
        return Type::LIST;
    }
    if (auto newExpr = std::dynamic_pointer_cast<NewExpr>(expr)) {
        auto it = classTable.find(newExpr->className);
        if (it == classTable.end()) {
            throw SemanticError("Undefined class: " + newExpr->className);
        }
        newExpr->exprType = Type::UNKNOWN;
        return Type::UNKNOWN;
    }
    if (auto memberAccess = std::dynamic_pointer_cast<MemberAccessExpr>(expr)) {
        if (auto moduleVar = std::dynamic_pointer_cast<VariableExpr>(memberAccess->object)) {
            if (isBuiltinModuleName(moduleVar->name) &&
                importedBuiltinModules.find(moduleVar->name) == importedBuiltinModules.end()) {
                throw SemanticError("Module '" + moduleVar->name + "' is not imported");
            }
            std::string builtinModule = resolveBuiltinModuleName(moduleVar->name);
            if (builtinModule == "os") {
                if (memberAccess->member == "environ") {
                    memberAccess->exprType = Type::DICT;
                    return Type::DICT;
                }
            }
            if (builtinModule == "re") {
                if (memberAccess->member == "I" || memberAccess->member == "M" ||
                    memberAccess->member == "S" || memberAccess->member == "X" ||
                    memberAccess->member == "A" || memberAccess->member == "U" ||
                    memberAccess->member == "IGNORECASE" || memberAccess->member == "MULTILINE" ||
                    memberAccess->member == "DOTALL" || memberAccess->member == "VERBOSE" ||
                    memberAccess->member == "ASCII" || memberAccess->member == "UNICODE") {
                    memberAccess->exprType = Type::INT;
                    return Type::INT;
                }
                throw SemanticError("Unknown re constant: " + memberAccess->member);
            }
        }
        Type objType = analyzeExpr(memberAccess->object);
        if (objType != Type::UNKNOWN) {
            throw SemanticError("Cannot access member of non-object type");
        }

        std::string className;
        if (auto objVar = std::dynamic_pointer_cast<VariableExpr>(memberAccess->object)) {
            if (auto sym = lookup(objVar->name)) {
                className = sym->objectClassName;
            }
            if (className.empty()) {
                auto clsIt = classTable.find(objVar->name);
                if (clsIt != classTable.end()) {
                    className = objVar->name;
                }
            }
        }

        if (!className.empty()) {
            auto clsIt = classTable.find(className);
            if (clsIt != classTable.end()) {
                bool classRefAccess = false;
                if (auto objVar = std::dynamic_pointer_cast<VariableExpr>(memberAccess->object)) {
                    classRefAccess = (objVar->name == className);
                }
                for (const auto& method : clsIt->second->methods) {
                    if (method->name != memberAccess->member) {
                        continue;
                    }
                    bool isProperty = hasDecorator(method, "property");
                    if (!isProperty) {
                        continue;
                    }
                    if (isProperty && classRefAccess) {
                        throw SemanticError("Property '" + memberAccess->member +
                                            "' cannot be accessed on class '" + className + "'");
                    }
                    if (isProperty) {
                        memberAccess->isPropertyAccess = true;
                    }
                    memberAccess->exprType = method->returnType;
                    return memberAccess->exprType;
                }

                for (const auto& attr : clsIt->second->attributes) {
                    if (attr.name == memberAccess->member) {
                        memberAccess->exprType = attr.paramType;
                        return memberAccess->exprType;
                    }
                }
            }
        }

        memberAccess->exprType = Type::UNKNOWN;
        return Type::UNKNOWN;
    }
    if (auto listComp = std::dynamic_pointer_cast<ListComprehensionExpr>(expr)) {
        Type iterType = analyzeExpr(listComp->iterable);
        if (iterType != Type::LIST && iterType != Type::STRING) {
            throw SemanticError("List comprehension iterable must be list or string, got " +
                                typeToString(iterType));
        }

        Type loopVarType = Type::UNKNOWN;
        if (std::dynamic_pointer_cast<RangeExpr>(listComp->iterable)) {
            loopVarType = Type::INT;
        } else if (iterType == Type::STRING) {
            loopVarType = Type::STRING;
        } else if (auto listLit = std::dynamic_pointer_cast<ListLiteral>(listComp->iterable)) {
            loopVarType = listLit->elementType;
        } else if (auto varExpr = std::dynamic_pointer_cast<VariableExpr>(listComp->iterable)) {
            Symbol* iterSym = lookup(varExpr->name);
            if (iterSym && iterSym->genericType && iterSym->genericType->baseType == Type::LIST &&
                !iterSym->genericType->typeArgs.empty()) {
                loopVarType = iterSym->genericType->typeArgs[0];
            }
        } else if (auto methodCall =
                       std::dynamic_pointer_cast<MethodCallExpr>(listComp->iterable)) {
            loopVarType = methodCall->elementType;
        }

        enterScope();
        declare(Symbol{listComp->varName, loopVarType, false});
        Type outputType = analyzeExpr(listComp->outputExpr);
        exitScope();

        listComp->elementType = outputType;
        listComp->exprType = Type::LIST;
        return Type::LIST;
    }
    if (auto dictComp = std::dynamic_pointer_cast<DictComprehensionExpr>(expr)) {
        Type iterType = analyzeExpr(dictComp->iterable);
        if (iterType != Type::LIST && iterType != Type::STRING) {
            throw SemanticError("Dict comprehension iterable must be list or string, got " +
                                typeToString(iterType));
        }

        Type loopVarType = Type::UNKNOWN;
        if (std::dynamic_pointer_cast<RangeExpr>(dictComp->iterable)) {
            loopVarType = Type::INT;
        } else if (iterType == Type::STRING) {
            loopVarType = Type::STRING;
        } else if (auto listLit = std::dynamic_pointer_cast<ListLiteral>(dictComp->iterable)) {
            loopVarType = listLit->elementType;
        } else if (auto varExpr = std::dynamic_pointer_cast<VariableExpr>(dictComp->iterable)) {
            Symbol* iterSym = lookup(varExpr->name);
            if (iterSym && iterSym->genericType && iterSym->genericType->baseType == Type::LIST &&
                !iterSym->genericType->typeArgs.empty()) {
                loopVarType = iterSym->genericType->typeArgs[0];
            }
        } else if (auto methodCall =
                       std::dynamic_pointer_cast<MethodCallExpr>(dictComp->iterable)) {
            loopVarType = methodCall->elementType;
        }

        enterScope();
        declare(Symbol{dictComp->varName, loopVarType, false});
        Type keyType = analyzeExpr(dictComp->keyExpr);
        Type valueType = analyzeExpr(dictComp->valueExpr);
        exitScope();

        dictComp->keyType = keyType;
        dictComp->valueType = valueType;
        dictComp->exprType = Type::DICT;
        return Type::DICT;
    }

    return Type::UNKNOWN;
}

bool SemanticAnalyzer::isObject(const ExprPtr& expr) {
    if (auto newExpr = std::dynamic_pointer_cast<NewExpr>(expr)) {
        return true;
    }
    if (auto memberAccess = std::dynamic_pointer_cast<MemberAccessExpr>(expr)) {
        return isObject(memberAccess->object);
    }
    if (auto call = std::dynamic_pointer_cast<CallExpr>(expr)) {
        if (call->funcName == "open") {
            return true;
        }
        Symbol* sym = lookup(call->funcName);
        if (sym && sym->isClass) {
            return true;
        }
    }
    if (auto methodCall = std::dynamic_pointer_cast<MethodCallExpr>(expr)) {
        if (auto moduleVar = std::dynamic_pointer_cast<VariableExpr>(methodCall->target)) {
            std::string builtinModule = resolveBuiltinModuleName(moduleVar->name);
            if (builtinModule == "re" && methodCall->methodName == "compile") {
                return true;
            }
            if (builtinModule == "re" &&
                (methodCall->methodName == "match" || methodCall->methodName == "search" ||
                 methodCall->methodName == "fullmatch" || methodCall->methodName == "finditer")) {
                return true;
            }
        }
        std::string className = inferObjectClassName(methodCall->target);
        if (className == "__pycpp_re_pattern" &&
            (methodCall->methodName == "match" || methodCall->methodName == "search" ||
             methodCall->methodName == "fullmatch" || methodCall->methodName == "finditer")) {
            return true;
        }
        if (className == "__pycpp_re_iter" && methodCall->methodName == "next") {
            return true;
        }
    }
    return false;
}

std::string SemanticAnalyzer::inferObjectClassName(const ExprPtr& expr) {
    if (!expr) {
        return "";
    }
    if (auto newExpr = std::dynamic_pointer_cast<NewExpr>(expr)) {
        return newExpr->className;
    }
    if (auto call = std::dynamic_pointer_cast<CallExpr>(expr)) {
        if (call->funcName == "open") {
            return "__pycpp_file";
        }
        Symbol* sym = lookup(call->funcName);
        if (sym && sym->isClass) {
            return call->funcName;
        }
    }
    if (auto var = std::dynamic_pointer_cast<VariableExpr>(expr)) {
        Symbol* sym = lookup(var->name);
        if (sym && sym->isObject) {
            return sym->objectClassName;
        }
    }
    if (auto methodCall = std::dynamic_pointer_cast<MethodCallExpr>(expr)) {
        if (auto moduleVar = std::dynamic_pointer_cast<VariableExpr>(methodCall->target)) {
            std::string builtinModule = resolveBuiltinModuleName(moduleVar->name);
            if (builtinModule == "re" && methodCall->methodName == "compile") {
                return "__pycpp_re_pattern";
            }
            if (builtinModule == "re" &&
                (methodCall->methodName == "match" || methodCall->methodName == "search" ||
                 methodCall->methodName == "fullmatch")) {
                return "__pycpp_re_match";
            }
            if (builtinModule == "re" && methodCall->methodName == "finditer") {
                return "__pycpp_re_iter";
            }
        }
        std::string targetClass = inferObjectClassName(methodCall->target);
        if (targetClass == "__pycpp_re_pattern" &&
            (methodCall->methodName == "match" || methodCall->methodName == "search" ||
             methodCall->methodName == "fullmatch")) {
            return "__pycpp_re_match";
        }
        if (targetClass == "__pycpp_re_pattern" && methodCall->methodName == "finditer") {
            return "__pycpp_re_iter";
        }
        if (targetClass == "__pycpp_re_iter" && methodCall->methodName == "next") {
            return "__pycpp_re_match";
        }
    }
    return "";
}

std::string SemanticAnalyzer::resolveBuiltinModuleName(const std::string& symbol) const {
    auto it = builtinAliasToModule.find(symbol);
    if (it != builtinAliasToModule.end()) {
        return it->second;
    }
    if (isBuiltinModuleName(symbol) &&
        importedBuiltinModules.find(symbol) != importedBuiltinModules.end()) {
        return symbol;
    }
    return "";
}
