#include "ast.hpp"

namespace meson {

Statement::Statement(std::string statement_name) : name(std::move(statement_name)) {}
Statement::~Statement() = default;
void Statement::accept(Visitor &visitor) { visitor.visit(*this); }

Build::~Build() = default;
void Build::accept(Visitor &visitor) { visitor.visit(*this); }

Executable::Executable() : Statement("executable") {}
void Executable::accept(Visitor &visitor) { visitor.visit(*this); }

Library::Library(LibraryKind k)
    : Statement(k == LibraryKind::StaticLibrary ? "static_library" : "shared_library"), kind(k) {}
void Library::accept(Visitor &visitor) { visitor.visit(*this); }

} // namespace meson
