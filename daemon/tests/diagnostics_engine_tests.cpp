#include <nexussim/diagnostics/DiagnosticsEngine.hpp>

#include <cassert>
#include <filesystem>
#include <iostream>
#include <string>

using namespace nexussim::diagnostics;

// ── Test infrastructure ───────────────────────────────────────────────────────

namespace {

int gPassed = 0;
int gFailed = 0;

void pass(const std::string& name) {
  std::cout << "[PASS] " << name << "\n";
  ++gPassed;
}

void fail(const std::string& name, const std::string& why) {
  std::cerr << "[FAIL] " << name << ": " << why << "\n";
  ++gFailed;
}

#define EXPECT(expr) \
  do { \
    if (!(expr)) { \
      fail(testName, "EXPECT(" #expr ") at line " + std::to_string(__LINE__)); \
      return; \
    } \
  } while (false)

struct TempGuard {
  std::filesystem::path path;
  explicit TempGuard(const std::string& suffix) {
    path = std::filesystem::temp_directory_path() /
           ("nexussim_diagtest_" + suffix + "_" + std::to_string(std::rand()));
    std::filesystem::create_directories(path);
  }
  ~TempGuard() {
    std::error_code ec;
    std::filesystem::remove_all(path, ec);
  }
};

} // namespace

// ── Tests ─────────────────────────────────────────────────────────────────────

static void testNormalizesRuleId() {
  const std::string testName = "AddDiagnosticNormalizesRuleId";
  DiagnosticsEngine engine;

  Diagnostic d;
  d.message = "Something went wrong";
  // ruleId intentionally left empty
  const auto result = engine.addDiagnostic(d);

  EXPECT(result.added);
  EXPECT(!result.assignedId.empty());
  const auto found = engine.findById(result.assignedId);
  EXPECT(found.has_value());
  EXPECT(found->ruleId == "UNKNOWN_DIAGNOSTIC");
  pass(testName);
}

static void testNormalizesSourceEngine() {
  const std::string testName = "AddDiagnosticNormalizesSourceEngine";
  DiagnosticsEngine engine;

  Diagnostic d;
  d.message = "No source engine set";
  d.ruleId  = "SOME_RULE";
  // sourceEngine intentionally left empty
  const auto result = engine.addDiagnostic(d);

  EXPECT(result.added);
  const auto found = engine.findById(result.assignedId);
  EXPECT(found.has_value());
  EXPECT(found->sourceEngine == "UnknownEngine");
  pass(testName);
}

static void testGeneratesId() {
  const std::string testName = "AddDiagnosticGeneratesId";
  DiagnosticsEngine engine;

  Diagnostic d;
  d.message      = "Missing power source";
  d.ruleId       = "POWER_MISSING_SOURCE";
  d.sourceEngine = "PowerEngine";
  // id intentionally left empty — engine must fill it
  const auto result = engine.addDiagnostic(d);

  EXPECT(result.added);
  EXPECT(!result.assignedId.empty());
  EXPECT(result.assignedId.substr(0, 5) == "diag-");
  pass(testName);
}

static void testContentDeduplication() {
  const std::string testName = "AddDiagnosticContentDedup";
  DiagnosticsEngine engine;

  Diagnostic d1;
  d1.message      = "Duplicate message";
  d1.ruleId       = "TEST_RULE";
  d1.sourceEngine = "TestEngine";

  Diagnostic d2 = d1;  // identical content

  const auto r1 = engine.addDiagnostic(d1);
  const auto r2 = engine.addDiagnostic(d2);

  EXPECT(r1.added);
  EXPECT(!r2.added);
  EXPECT(r1.assignedId == r2.assignedId);
  EXPECT(engine.count() == 1);
  pass(testName);
}

static void testFatalSeverityBlocksSimulation() {
  const std::string testName = "FatalSeverityBlocksSimulation";
  DiagnosticsEngine engine;

  // No diagnostics → no blockers
  EXPECT(!engine.hasErrors());

  Diagnostic d;
  d.message      = "Critical hardware failure";
  d.severity     = DiagnosticSeverity::Fatal;
  d.ruleId       = "HW_FATAL";
  d.sourceEngine = "HardwareEngine";
  engine.addDiagnostic(d);

  EXPECT(engine.hasErrors());
  const auto summary = engine.summarize();
  EXPECT(summary.fatal == 1);
  EXPECT(summary.hasBlockers);
  pass(testName);
}

static void testListAllSortedBySeverity() {
  const std::string testName = "ListAllSortedBySeverity";
  DiagnosticsEngine engine;

  // Add in reverse order: Hint, Info, Warning, Error, Fatal
  auto make = [](DiagnosticSeverity sev, const std::string& msg) {
    Diagnostic d;
    d.severity     = sev;
    d.message      = msg;
    d.ruleId       = "RULE_" + msg;
    d.sourceEngine = "TestEngine";
    return d;
  };
  engine.addDiagnostic(make(DiagnosticSeverity::Hint,    "hint-msg"));
  engine.addDiagnostic(make(DiagnosticSeverity::Info,    "info-msg"));
  engine.addDiagnostic(make(DiagnosticSeverity::Warning, "warn-msg"));
  engine.addDiagnostic(make(DiagnosticSeverity::Error,   "error-msg"));
  engine.addDiagnostic(make(DiagnosticSeverity::Fatal,   "fatal-msg"));

  const auto sorted = engine.listAll();
  EXPECT(sorted.size() == 5);
  EXPECT(sorted[0].severity == DiagnosticSeverity::Fatal);
  EXPECT(sorted[1].severity == DiagnosticSeverity::Error);
  EXPECT(sorted[2].severity == DiagnosticSeverity::Warning);
  EXPECT(sorted[3].severity == DiagnosticSeverity::Info);
  EXPECT(sorted[4].severity == DiagnosticSeverity::Hint);
  pass(testName);
}

static void testClearBySourceRemovesOnly() {
  const std::string testName = "ClearBySourceRemovesOnly";
  DiagnosticsEngine engine;

  auto add = [&](const std::string& src, const std::string& msg) {
    Diagnostic d;
    d.message      = msg;
    d.ruleId       = "RULE";
    d.sourceEngine = src;
    engine.addDiagnostic(d);
  };
  add("EngineA", "msg from A");
  add("EngineB", "msg from B 1");
  add("EngineB", "msg from B 2");

  EXPECT(engine.count() == 3);

  const auto cr = engine.clearBySource("EngineB");
  EXPECT(cr.removed == 2);
  EXPECT(engine.count() == 1);
  EXPECT(engine.diagnostics()[0].sourceEngine == "EngineA");
  pass(testName);
}

static void testSummarizeCountsCorrect() {
  const std::string testName = "SummarizeCountsCorrect";
  DiagnosticsEngine engine;

  auto add = [&](DiagnosticSeverity sev, const std::string& key) {
    Diagnostic d;
    d.severity     = sev;
    d.message      = "msg-" + key;
    d.ruleId       = "RULE_" + key;
    d.sourceEngine = "Engine";
    engine.addDiagnostic(d);
  };
  add(DiagnosticSeverity::Fatal,   "f1");
  add(DiagnosticSeverity::Fatal,   "f2");
  add(DiagnosticSeverity::Error,   "e1");
  add(DiagnosticSeverity::Warning, "w1");
  add(DiagnosticSeverity::Warning, "w2");
  add(DiagnosticSeverity::Warning, "w3");
  add(DiagnosticSeverity::Info,    "i1");
  add(DiagnosticSeverity::Hint,    "h1");

  const auto s = engine.summarize();
  EXPECT(s.total    == 8);
  EXPECT(s.fatal    == 2);
  EXPECT(s.errors   == 1);
  EXPECT(s.warnings == 3);
  EXPECT(s.infos    == 1);
  EXPECT(s.hints    == 1);
  EXPECT(s.hasBlockers);
  pass(testName);
}

static void testSaveAndLoadProject() {
  const std::string testName = "SaveAndLoadProject";
  TempGuard tmp("save_load");

  DiagnosticsEngine engine;
  {
    Diagnostic d;
    d.message      = "Rail overloaded";
    d.ruleId       = "POWER_RAIL_OVERLOAD";
    d.sourceEngine = "PowerEngine";
    d.severity     = DiagnosticSeverity::Error;
    d.reason       = "Peak draw exceeds rail capacity";
    d.suggestedFix = "Reduce load or add a higher-capacity regulator";
    d.affectedNodes.push_back("motor_1");
    engine.addDiagnostic(d);
  }
  {
    Diagnostic d;
    d.message      = "Motor surge risk";
    d.ruleId       = "POWER_MOTOR_SURGE_RISK";
    d.sourceEngine = "PowerEngine";
    d.severity     = DiagnosticSeverity::Warning;
    engine.addDiagnostic(d);
  }

  const auto saveResult = engine.save(tmp.path);
  EXPECT(saveResult.success);
  EXPECT(std::filesystem::exists(saveResult.savedPath));

  DiagnosticsEngine loaded;
  const auto loadResult = loaded.loadProject(tmp.path);
  EXPECT(loadResult.success);
  EXPECT(loadResult.loadedCount == 2);
  EXPECT(loaded.count() == 2);

  const auto summary = loaded.summarize();
  EXPECT(summary.errors   == 1);
  EXPECT(summary.warnings == 1);

  // Verify content round-tripped
  const auto found = loaded.findById(engine.diagnostics()[0].id);
  EXPECT(found.has_value());
  EXPECT(found->ruleId == "POWER_RAIL_OVERLOAD");
  EXPECT(found->sourceEngine == "PowerEngine");
  EXPECT(found->affectedNodes.size() == 1);
  EXPECT(found->affectedNodes[0] == "motor_1");
  pass(testName);
}

static void testAddDiagnosticsMultiple() {
  const std::string testName = "AddDiagnosticsMultiple";
  DiagnosticsEngine engine;

  std::vector<Diagnostic> batch;
  for (int i = 0; i < 5; ++i) {
    Diagnostic d;
    d.message      = "msg-" + std::to_string(i);
    d.ruleId       = "RULE_" + std::to_string(i);
    d.sourceEngine = "BatchEngine";
    batch.push_back(d);
  }
  // Add a duplicate of batch[0] — should be deduplicated
  batch.push_back(batch[0]);

  const auto added = engine.addDiagnostics(std::move(batch));
  EXPECT(added == 5);    // 5 unique, 1 duplicate not added
  EXPECT(engine.count() == 5);
  pass(testName);
}

static void testLoadProjectMissingFile() {
  const std::string testName = "LoadProjectMissingFile";
  TempGuard tmp("missing_file");

  DiagnosticsEngine engine;
  const auto result = engine.loadProject(tmp.path);
  // Missing file is not an error — project simply has no saved diagnostics
  EXPECT(result.success);
  EXPECT(result.loadedCount == 0);
  EXPECT(engine.count() == 0);
  pass(testName);
}

// ── Entry point ───────────────────────────────────────────────────────────────

int main() {
  std::srand(42);

  testNormalizesRuleId();
  testNormalizesSourceEngine();
  testGeneratesId();
  testContentDeduplication();
  testFatalSeverityBlocksSimulation();
  testListAllSortedBySeverity();
  testClearBySourceRemovesOnly();
  testSummarizeCountsCorrect();
  testSaveAndLoadProject();
  testAddDiagnosticsMultiple();
  testLoadProjectMissingFile();

  std::cout << "\n" << gPassed << " passed, " << gFailed << " failed\n";
  return gFailed > 0 ? 1 : 0;
}
