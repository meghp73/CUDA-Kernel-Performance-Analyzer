#pragma once

#include <string>
#include "clang/AST/ASTContext.h"
#include "clang/Basic/SourceManager.h"
#include "clang/Lex/Lexer.h"

namespace ckpa {

class SourceUtils {
public:
  static std::pair<unsigned, unsigned> getLineColumn(const clang::SourceManager &sm,
                                                     clang::SourceLocation loc);
  static std::string getSourceText(const clang::SourceManager &sm,
                                   const clang::LangOptions &langOpts,
                                   clang::SourceRange range);
  static std::string getLineText(const clang::SourceManager &sm,
                                 clang::SourceLocation loc,
                                 unsigned maxLength = 200);
  static std::string escapeJson(const std::string &value);
};

} // namespace ckpa
