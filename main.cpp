#include "codegen.h"
#include "lexer.h"
#include "parser.h"
#include "semantic.h"

#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_set>

std::string readFile(const std::string& path);

// 前向声明
std::shared_ptr<Program> loadProgram(const std::string& filePath,
                                     std::unordered_set<std::string>& loaded);

std::string getDirectory(const std::string& path) {
    size_t lastSlash = path.find_last_of("/\\");
    if (lastSlash == std::string::npos)
        return "";
    return path.substr(0, lastSlash + 1);
}

std::string resolvePath(const std::string& baseDir, const std::string& importPath) {
    if (importPath.empty())
        return importPath;
    if (importPath.find_first_of("/\\") != std::string::npos) {
        // 已包含路径分隔符，视为相对于基目录的路径
        return baseDir + importPath;
    }
    return baseDir + importPath;
}

bool isBuiltinModule(const std::string& module) {
    return module == "json" || module == "re" || module == "os" || module == "path";
}

std::shared_ptr<Program> loadProgram(const std::string& filePath,
                                     std::unordered_set<std::string>& loaded) {
    std::string absPath = filePath;
    // 简单规范化：移除 ./ 前缀
    if (absPath.size() >= 2 && absPath[0] == '.' && (absPath[1] == '/' || absPath[1] == '\\')) {
        absPath = absPath.substr(2);
    }

    if (loaded.find(absPath) != loaded.end()) {
        // 已加载，返回空程序以避免重复
        return std::make_shared<Program>();
    }
    loaded.insert(absPath);

    std::string source = readFile(absPath);
    Lexer lexer(source);
    std::vector<Token> tokens = lexer.tokenize();
    Parser parser(tokens);
    auto program = parser.parse();

    std::string baseDir = getDirectory(absPath);

    // 递归加载导入
    for (const auto& importDecl : program->imports) {
        if (isBuiltinModule(importDecl.module)) {
            continue;
        }

        // 将模块名转换为文件路径
        std::string modulePath = resolvePath(baseDir, importDecl.module + ".py");

        // 加载导入的模块
        auto imported = loadProgram(modulePath, loaded);

        // FROM_STAR 导入：添加所有函数
        // FROM_ITEMS 导入：仅添加指定的函数
        // SIMPLE 导入：添加所有函数（带可选别名）
        std::vector<std::shared_ptr<FunctionDef>> functionsToAdd;

        if (importDecl.type == ImportType::FROM_STAR) {
            // 导入模块中的所有函数
            for (auto& func : imported->functions) {
                functionsToAdd.push_back(func);
            }
        } else if (importDecl.type == ImportType::FROM_ITEMS) {
            // 仅导入指定的项
            for (const auto& item : importDecl.items) {
                for (auto& func : imported->functions) {
                    if (func->name == item.name) {
                        // 创建函数的副本（可能带别名）
                        if (!item.alias.empty()) {
                            auto funcCopy = std::make_shared<FunctionDef>(
                                item.alias, func->params, func->returnType, func->body, false,
                                false, std::vector<std::string>{}, func->returnGenericType);
                            funcCopy->isAsync = func->isAsync;
                            funcCopy->isGenerator = func->isGenerator;
                            funcCopy->yieldElementType = func->yieldElementType;
                            functionsToAdd.push_back(funcCopy);
                        } else {
                            functionsToAdd.push_back(func);
                        }
                        break;
                    }
                }
            }
        } else if (importDecl.type == ImportType::SIMPLE) {
            // 导入模块中的所有函数（模块可能有别名）
            std::string prefix =
                importDecl.items.empty() ? importDecl.module : importDecl.items[0].alias;
            if (prefix.empty()) {
                prefix = importDecl.module;
            }
            for (auto& func : imported->functions) {
                // 在函数名前添加模块名（或别名）
                auto funcCopy = std::make_shared<FunctionDef>(
                    prefix + "_" + func->name, func->params, func->returnType, func->body, false,
                    false, std::vector<std::string>{}, func->returnGenericType);
                funcCopy->isAsync = func->isAsync;
                funcCopy->isGenerator = func->isGenerator;
                funcCopy->yieldElementType = func->yieldElementType;
                functionsToAdd.push_back(funcCopy);
            }
        }

        // 合并导入的函数
        program->functions.insert(program->functions.begin(), functionsToAdd.begin(),
                                  functionsToAdd.end());
    }

    return program;
}

void printUsage(const char* program) {
    std::cerr << "Usage: " << program << " <command> [options] <file.py\n";
    std::cerr << "Commands:\n";
    std::cerr << "  lex       Tokenize the source file and print tokens\n";
    std::cerr << "  parse     Parse the source file and print AST info\n";
    std::cerr << "  check     Run semantic analysis\n";
    std::cerr << "  compile   Compile to C++ and print to stdout\n";
    std::cerr << "  build     Compile to C++ and write to output.cpp\n";
}

std::string readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        std::cerr << "Error: Cannot open file " << path << "\n";
        exit(1);
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        printUsage(argv[0]);
        return 1;
    }

    std::string command = argv[1];
    std::string inputFile;
    std::string outputFile = "output.cpp";

    // 简单的参数解析
    for (int i = 2; i < argc; ++i) {
        if (std::strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            outputFile = argv[i + 1];
            i++;
        } else {
            inputFile = argv[i];
        }
    }

    if (inputFile.empty()) {
        std::cerr << "Error: No input file specified\n";
        printUsage(argv[0]);
        return 1;
    }

    try {
        std::unordered_set<std::string> loaded;
        auto program = loadProgram(inputFile, loaded);

        if (command == "lex") {
            // lex 命令：只词法分析主文件，不处理导入
            std::string source = readFile(inputFile);
            Lexer lexer(source);
            std::vector<Token> tokens = lexer.tokenize();
            for (const auto& tok : tokens) {
                std::cout << tokenTypeToString(tok.type);
                if (tok.type == TokenType::INT_LITERAL || tok.type == TokenType::FLOAT_LITERAL ||
                    tok.type == TokenType::STRING_LITERAL || tok.type == TokenType::IDENTIFIER) {
                    std::cout << "(" << tok.text << ")";
                }
                std::cout << " ";
            }
            std::cout << "\n";
            return 0;
        }

        if (command == "parse") {
            std::cout << "Parsed " << program->functions.size() << " function(s)\n";
            if (!program->imports.empty()) {
                std::cout << "Imports:\n";
                for (auto& imp : program->imports) {
                    if (imp.type == ImportType::SIMPLE) {
                        std::string alias = imp.items.empty() ? "" : " as " + imp.items[0].alias;
                        std::cout << "  import " << imp.module << alias << "\n";
                    } else if (imp.type == ImportType::FROM_ITEMS) {
                        std::cout << "  from " << imp.module << " import ";
                        for (size_t i = 0; i < imp.items.size(); ++i) {
                            if (i > 0)
                                std::cout << ", ";
                            std::cout << imp.items[i].name;
                            if (!imp.items[i].alias.empty()) {
                                std::cout << " as " << imp.items[i].alias;
                            }
                        }
                        std::cout << "\n";
                    } else if (imp.type == ImportType::FROM_STAR) {
                        std::cout << "  from " << imp.module << " import *\n";
                    }
                }
            }
            for (auto& func : program->functions) {
                std::cout << "  Function: " << func->name << " -> "
                          << typeToString(func->returnType) << "\n";
            }
            return 0;
        }

        // 语义分析
        SemanticAnalyzer semantic;
        semantic.analyze(program);

        if (command == "check") {
            std::cout << "Semantic analysis passed!\n";
            return 0;
        }

        // 代码生成
        CodeGenerator codegen;
        std::string cppCode = codegen.generate(program);

        if (command == "compile") {
            std::cout << cppCode;
            return 0;
        }

        if (command == "build") {
            std::ofstream out(outputFile);
            if (!out) {
                std::cerr << "Error: Cannot write to " << outputFile << "\n";
                return 1;
            }
            out << cppCode;
            std::cout << "Successfully generated " << outputFile << "\n";
            return 0;
        }

        std::cerr << "Unknown command: " << command << "\n";
        printUsage(argv[0]);
        return 1;

    } catch (const LexerError& e) {
        std::cerr << "Lexer error: " << e.what() << "\n";
        return 1;
    } catch (const ParseError& e) {
        std::cerr << "Parse error: " << e.what() << "\n";
        return 1;
    } catch (const SemanticError& e) {
        std::cerr << "Semantic error: " << e.what() << "\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
