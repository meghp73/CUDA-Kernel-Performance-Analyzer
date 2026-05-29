#pragma once

#include <string>

namespace clang {
class DeclRefExpr;
class CallExpr;
class Expr;
class FunctionDecl;
class ASTContext;
}

namespace ckpa {

namespace matchers {

bool isCudaThreadBuiltin(const clang::DeclRefExpr *declRef);
std::string getExpressionString(const clang::Expr *expr, const clang::ASTContext &context);

} // namespace matchers

} // namespace ckpa
