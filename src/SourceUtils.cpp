#include "ckpa/SourceUtils.h"

namespace ckpa {

std::pair<unsigned, unsigned> SourceUtils::getLineColumn(const clang::SourceManager &sm,
                                                         clang::SourceLocation loc) {
  loc = sm.getSpellingLoc(loc);
  unsigned line = sm.getSpellingLineNumber(loc);
  unsigned column = sm.getSpellingColumnNumber(loc);
  return {line, column};
}

std::string SourceUtils::getSourceText(const clang::SourceManager &sm,
                                       const clang::LangOptions &langOpts,
                                       clang::SourceRange range) {
  if (range.isInvalid())
    return "";
  auto charRange = clang::Lexer::getAsCharRange(clang::CharSourceRange::getTokenRange(range), sm, langOpts);
  llvm::StringRef text = clang::Lexer::getSourceText(charRange, sm, langOpts);
  return std::string(text.trim().str());
}

std::string SourceUtils::getLineText(const clang::SourceManager &sm,
                                     clang::SourceLocation loc,
                                     unsigned maxLength) {
  loc = sm.getSpellingLoc(loc);
  auto lineNo = sm.getSpellingLineNumber(loc);
  auto fileID = sm.getFileID(loc);
  bool invalid = false;
  auto buffer = sm.getBufferData(fileID, &invalid);
  if (invalid)
    return "";

  const char *lineStart = buffer.data();
  unsigned currentLine = 1;
  for (const char *ptr = buffer.data(); *ptr != '\0'; ++ptr) {
    if (currentLine == lineNo) {
      lineStart = ptr;
      break;
    }
    if (*ptr == '\n')
      ++currentLine;
  }
  const char *lineEnd = lineStart;
  while (*lineEnd != '\0' && *lineEnd != '\n')
    ++lineEnd;
  auto text = std::string(lineStart, lineEnd);
  if (text.size() > maxLength)
    return text.substr(0, maxLength) + "...";
  return text;
}

std::string SourceUtils::escapeJson(const std::string &value) {
  std::string result;
  for (char c : value) {
    switch (c) {
    case '"': result += "\\\""; break;
    case '\\': result += "\\\\"; break;
    case '\b': result += "\\b"; break;
    case '\f': result += "\\f"; break;
    case '\n': result += "\\n"; break;
    case '\r': result += "\\r"; break;
    case '\t': result += "\\t"; break;
    default:
      if (static_cast<unsigned char>(c) < 0x20)
        result += "\\u00" + std::string(1, "0123456789ABCDEF"[(c >> 4) & 0xF]) + std::string(1, "0123456789ABCDEF"[c & 0xF]);
      else
        result += c;
    }
  }
  return result;
}

} // namespace ckpa
