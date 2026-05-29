#include "ckpa/JsonReporter.h"
#include "ckpa/SourceUtils.h"
#include <algorithm>
#include <sstream>

namespace ckpa {

static std::string quote(const std::string &value) {
  return std::string("\"") + SourceUtils::escapeJson(value) + "\"";
}

static const char *sarifLevel(Severity severity) {
  switch (severity) {
  case Severity::Info:
    return "note";
  case Severity::Warning:
    return "warning";
  case Severity::Error:
    return "error";
  }
  return "none";
}

static std::string renderKernelJson(const KernelInfo &kernel) {
  std::ostringstream out;
  out << "{";
  out << "\"name\":" << quote(kernel.name) << ",";
  out << "\"line\":" << kernel.line << ",";
  out << "\"kind\":" << quote(kernel.kind) << ",";
  out << "\"paramCount\":" << kernel.paramCount << ",";
  out << "\"usesThreadIdx\":" << (kernel.usesThreadIdx ? "true" : "false") << ",";
  out << "\"usesBlockIdx\":" << (kernel.usesBlockIdx ? "true" : "false") << ",";
  out << "\"usesSharedMemory\":" << (kernel.usesSharedMemory ? "true" : "false") << ",";
  out << "\"usesSyncthreads\":" << (kernel.usesSyncthreads ? "true" : "false") << ",";
  out << "\"loopCount\":" << kernel.loopCount << ",";
  out << "\"branchCount\":" << kernel.branchCount << ",";
  out << "\"arrayAccessCount\":" << kernel.arrayAccessCount;
  out << "}";
  return out.str();
}

static std::string renderLaunchJson(const LaunchInfo &launch) {
  std::ostringstream out;
  out << "{";
  out << "\"kernel\":" << quote(launch.kernelName) << ",";
  out << "\"line\":" << launch.line << ",";
  out << "\"grid\":" << quote(launch.gridExpr) << ",";
  out << "\"block\":" << quote(launch.blockExpr) << ",";
  if (!launch.sharedMemExpr.empty())
    out << "\"sharedMem\":" << quote(launch.sharedMemExpr) << ",";
  if (!launch.streamExpr.empty())
    out << "\"stream\":" << quote(launch.streamExpr) << ",";
  out << "\"argCount\":" << launch.argCount;
  out << "}";
  return out.str();
}

static std::string renderDiagnosticJson(const Diagnostic &diag) {
  std::ostringstream out;
  out << "{";
  out << "\"code\":" << quote(diag.code) << ",";
  out << "\"severity\":" << quote(severityName(diag.severity)) << ",";
  out << "\"line\":" << diag.line << ",";
  out << "\"column\":" << diag.column << ",";
  out << "\"message\":" << quote(diag.message) << ",";
  if (!diag.suggestion.empty())
    out << "\"suggestion\":" << quote(diag.suggestion) << ",";
  if (!diag.snippet.empty())
    out << "\"snippet\":" << quote(diag.snippet) << ",";
  out << "\"file\":" << quote(diag.file);
  out << "}";
  return out.str();
}

std::string JsonReporter::render(const AnalyzerResult &result) {
  std::ostringstream out;
  out << "{";
  out << "\"file\":" << quote(result.kernels.empty() ? std::string() : result.kernels.front().file) << ",";

  auto kernels = result.kernels;
  std::sort(kernels.begin(), kernels.end(), [](const KernelInfo &a, const KernelInfo &b) {
    return a.file < b.file || (a.file == b.file && a.line < b.line);
  });
  out << "\"kernels\":[";
  for (size_t i = 0; i < kernels.size(); ++i) {
    out << renderKernelJson(kernels[i]);
    if (i + 1 < kernels.size())
      out << ",";
  }
  out << "],";

  auto launches = result.launches;
  std::sort(launches.begin(), launches.end(), [](const LaunchInfo &a, const LaunchInfo &b) {
    return a.file < b.file || (a.file == b.file && a.line < b.line);
  });
  out << "\"launches\":[";
  for (size_t i = 0; i < launches.size(); ++i) {
    out << renderLaunchJson(launches[i]);
    if (i + 1 < launches.size())
      out << ",";
  }
  out << "],";

  auto diagnostics = result.diagnostics;
  std::sort(diagnostics.begin(), diagnostics.end(), [](const Diagnostic &a, const Diagnostic &b) {
    return a.file < b.file || (a.file == b.file && (a.line < b.line || (a.line == b.line && a.column < b.column)));
  });
  out << "\"diagnostics\":[";
  for (size_t i = 0; i < diagnostics.size(); ++i) {
    out << renderDiagnosticJson(diagnostics[i]);
    if (i + 1 < diagnostics.size())
      out << ",";
  }
  out << "]";
  out << "}";
  return out.str();
}

std::string JsonReporter::renderSarif(const AnalyzerResult &result) {
  std::ostringstream out;
  out << "{\"$schema\":\"https://schemastore.azurewebsites.net/schemas/json/sarif-2.1.0-rtm.5.json\",";
  out << "\"version\":\"2.1.0\",";
  out << "\"runs\":[{";
  out << "\"tool\":{\"driver\":{\"name\":\"ckpa\",\"informationUri\":\"https://github.com/example/cuda-kernel-performance-analyzer\"}},";
  out << "\"results\": [";
  for (size_t i = 0; i < result.diagnostics.size(); ++i) {
    const auto &diag = result.diagnostics[i];
    out << "{";
    out << "\"ruleId\":" << quote(diag.code) << ",";
    out << "\"level\":" << quote(sarifLevel(diag.severity)) << ",";
    out << "\"message\":{\"text\":" << quote(diag.message) << "}";
    out << ",\"locations\":[{\"physicalLocation\":{\"artifactLocation\":{\"uri\":" << quote(diag.file) << "},\"region\":{\"startLine\":" << diag.line << ",\"startColumn\":" << diag.column << "}}}]";
    if (!diag.suggestion.empty())
      out << ",\"properties\":{\"suggestion\":" << quote(diag.suggestion) << "}";
    out << "}";
    if (i + 1 < result.diagnostics.size())
      out << ",";
  }
  out << "]}]";
  out << "}";
  return out.str();
}
