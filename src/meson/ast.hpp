#ifndef MESON_AST_HPP
#define MESON_AST_HPP

#include <memory>
#include <string>
#include <vector>

namespace meson {

class Build;
class Statement;
class Executable;
class Library;

class Visitor {
public:
    virtual ~Visitor() = default;
    virtual void visit(Build &node) = 0;
    virtual void visit(Statement &node) = 0;
    virtual void visit(Executable &node) = 0;
    virtual void visit(Library &node) = 0;
};

class Node {
public:
    virtual ~Node() = default;
    virtual void accept(Visitor &visitor) = 0;
};

struct KeywordArg {
    std::string key;
    std::string value;
};

class Statement : public Node {
public:
    explicit Statement(std::string statement_name);
    ~Statement() override;
    void accept(Visitor &visitor) override;

    std::string name;
    std::vector<std::string> args;
    std::vector<std::string> positional_args;
    std::vector<KeywordArg> keyword_args;
    std::string raw_text;
    int line = 1;
    int column = 1;
    int end_line = 1;
    int end_column = 1;
    std::string source_path;
    bool rewritten = false;
    std::string original_raw_text;
};

class Build : public Node {
public:
    ~Build() override;
    void accept(Visitor &visitor) override;

    std::vector<std::unique_ptr<Statement>> statements;
};

class Executable : public Statement {
public:
    Executable();
    void accept(Visitor &visitor) override;
};

enum class LibraryKind {
    StaticLibrary,
    SharedLibrary,
};

class Library : public Statement {
public:
    explicit Library(LibraryKind k);
    void accept(Visitor &visitor) override;

    LibraryKind kind;
};

} // namespace meson

#endif
