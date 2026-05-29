#include "ckpa/Matchers.h"
#include "ckpa/SourceUtils.h"
#include "clang/AST/DeclRefExpr.h"
#include "clang/AST/Expr.h"
#include "clang/AST/ExprCXX.h"
#include "clang/AST/ASTContext.h"

namespace ckpa {
namespace matchers {

bool isCudaThreadBuiltin(const clang::DeclRefExpr *declRef) {
  if (!declRef)
    return false;
  if (auto *decl = declRef->getDecl()) {
    auto name = decl->getNameAsString();
    return name == "threadIdx" || name == "blockIdx" || name == "blockDim" || name == "gridDim";
  }
  return false;
}

std::string getExpressionString(const clang::Expr *expr, const clang::ASTContext &context) {
  if (!expr)
    return "";
  return SourceUtils::getSourceText(context.getSourceManager(), context.getLangOpts(), expr->getSourceRange());
}

} // namespace matchers
} // namespace ckpa
