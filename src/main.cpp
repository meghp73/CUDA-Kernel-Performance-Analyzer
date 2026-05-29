#include "ckpa/Analyzer.h"
#include "ckpa/JsonReporter.h"
#include "ckpa/TextReporter.h"

#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

static void printUsage(const char *progName) {
  std::cout << "Usage: " << progName << " <source.cu> [options] -- [compiler args]\n";
  std::cout << "Options:\n";
  std::cout << "  --format=text|json|sarif\n";
  std::cout << "  --checks=all|launch|memory|sync|occupancy\n";
  std::cout << "  --build-path=<path> or -p <path>\n";
  std::cout << "  --help\n";
  std::cout << "Example:\n";
  std::cout << "  ckpa examples/vector_add.cu --format=text -- --cuda-gpu-arch=sm_80 -std=c++17\n";
}

static std::set<std::string> expandChecks(const std::string &value) {
  std::set<std::string> enabled;
  if (value.empty() || value == "all") {
    enabled.insert("all");
    return enabled;
  }
  size_t start = 0;
  while (start < value.size()) {
    auto end = value.find(',', start);
    if (end == std::string::npos) end = value.size();
    auto token = value.substr(start, end - start);
    enabled.insert(token);
    start = end + 1;
  }
  return enabled;
}

static bool shouldEmitCode(const std::string &code, const std::set<std::string> &checks) {
  if (checks.count("all") > 0) {
    return true;
  }
  const std::map<std::string, std::set<std::string>> buckets = {
      {"launch", {"CKPA008", "CKPA009", "CKPA010"}},
      {"memory", {"CKPA005", "CKPA007"}},
      {"sync", {"CKPA005", "CKPA006", "CKPA010"}},
      {"occupancy", {"CKPA008", "CKPA009"}},
      {"kernel", {"CKPA001", "CKPA002", "CKPA003", "CKPA004"}},
  };
  for (auto &entry : buckets) {
    if (checks.count(entry.first) && entry.second.count(code)) {
      return true;
    }
  }
  return false;
}

int main(int argc, char **argv) {
  if (argc < 2) {
    printUsage(argv[0]);
    return 1;
  }

  std::vector<std::string> sources;
  std::vector<std::string> compileArgs;
  std::string format = "text";
  std::string checks = "all";
  std::string buildPath;
  bool sawDashDash = false;

  for (int index = 1; index < argc; ++index) {
    std::string arg = argv[index];
    if (sawDashDash) {
      compileArgs.push_back(arg);
      continue;
    }
    if (arg == "--") {
      sawDashDash = true;
      continue;
    }
    if (arg == "--help" || arg == "-h") {
      printUsage(argv[0]);
      return 0;
    }
    if (arg.rfind("--format=", 0) == 0) {
      format = arg.substr(9);
      continue;
    }
    if (arg == "--format" && index + 1 < argc) {
      format = argv[++index];
      continue;
    }
    if (arg.rfind("--checks=", 0) == 0) {
      checks = arg.substr(9);
      continue;
    }
    if (arg == "--checks" && index + 1 < argc) {
      checks = argv[++index];
      continue;
    }
    if (arg.rfind("--build-path=", 0) == 0) {
      buildPath = arg.substr(13);
      continue;
    }
    if (arg == "--build-path" && index + 1 < argc) {
      buildPath = argv[++index];
      continue;
    }
    if (arg == "-p" && index + 1 < argc) {
      buildPath = argv[++index];
      continue;
    }
    if (arg.rfind("-", 0) == 0) {
      std::cerr << "Unknown option: " << arg << "\n";
      printUsage(argv[0]);
      return 1;
    }
    sources.push_back(arg);
  }

  if (sources.empty()) {
    std::cerr << "No source files provided.\n";
    printUsage(argv[0]);
    return 1;
  }

  Analyzer analyzer(sources, compileArgs, buildPath);
  AnalyzerResult result;
  if (!analyzer.analyze(result)) {
    return 1;
  }

  std::set<std::string> enabledChecks = expandChecks(checks);
  if (enabledChecks.count("all") == 0) {
    AnalyzerResult filteredResult;
    filteredResult.kernels = result.kernels;
    filteredResult.launches = result.launches;
    for (auto &diag : result.diagnostics) {
      if (shouldEmitCode(diag.code, enabledChecks)) {
        filteredResult.diagnostics.push_back(diag);
      }
    }
    result = std::move(filteredResult);
  }

  if (format == "json") {
    std::cout << JsonReporter::render(result);
  } else if (format == "sarif") {
    std::cout << JsonReporter::renderSarif(result);
  } else {
    std::cout << TextReporter::render(result);
  }

  return 0;
}
