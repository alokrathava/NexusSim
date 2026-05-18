#include <cassert>
#include <cstring>
#include <string>

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/core/Error.hpp>
#include <nexussim/core/Result.hpp>
#include <nexussim/diagnostics/Diagnostic.hpp>

namespace {

void testEngineStatus() {
  using namespace nexussim::core;

  EngineStatus s{
      .name    = "Test",
      .state   = EngineState::Ready,
      .version = "0.1.0",
      .message = "ok"
  };

  assert(s.name == "Test");
  assert(s.state == EngineState::Ready);
  assert(std::strcmp(engineStateToString(EngineState::NotInitialized), "not_initialized") == 0);
  assert(std::strcmp(engineStateToString(EngineState::Ready),          "ready") == 0);
  assert(std::strcmp(engineStateToString(EngineState::Running),        "running") == 0);
  assert(std::strcmp(engineStateToString(EngineState::Failed),         "failed") == 0);
}

void testResult() {
  using namespace nexussim::core;

  auto ok = Result<int>::ok(42);
  assert(ok.isOk());
  assert(!ok.isErr());
  assert(ok.value() == 42);

  auto err = Result<int>::err("E_TEST", "boom");
  assert(err.isErr());
  assert(!err.isOk());
  assert(err.error().code == "E_TEST");
  assert(err.error().message == "boom");
}

void testEngineError() {
  using namespace nexussim::core;

  try {
    throw EngineError("E_FOO", "something failed");
  } catch (const EngineError& e) {
    assert(e.code() == "E_FOO");
    assert(e.message() == "something failed");
    assert(std::string(e.what()) == "something failed");
  }
}

void testDiagnostic() {
  using namespace nexussim::diagnostics;

  Diagnostic d{
      .id       = "p-1",
      .severity = DiagnosticSeverity::Warning,
      .category = DiagnosticCategory::Power,
      .message  = "test"
  };

  assert(d.id == "p-1");
  assert(d.severity == DiagnosticSeverity::Warning);
  assert(d.category == DiagnosticCategory::Power);

  assert(std::strcmp(diagnosticSeverityToString(DiagnosticSeverity::Error),   "error") == 0);
  assert(std::strcmp(diagnosticSeverityToString(DiagnosticSeverity::Warning), "warning") == 0);
  assert(std::strcmp(diagnosticSeverityToString(DiagnosticSeverity::Info),    "info") == 0);
  assert(std::strcmp(diagnosticSeverityToString(DiagnosticSeverity::Hint),    "hint") == 0);

  assert(std::strcmp(diagnosticCategoryToString(DiagnosticCategory::Power),          "power") == 0);
  assert(std::strcmp(diagnosticCategoryToString(DiagnosticCategory::PhysicalLayout), "physical_layout") == 0);
  assert(std::strcmp(diagnosticCategoryToString(DiagnosticCategory::FirmwareBinding),"firmware_binding") == 0);
}

} // namespace

int main() {
  testEngineStatus();
  testResult();
  testEngineError();
  testDiagnostic();
  return 0;
}
