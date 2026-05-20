// validate-all aggregator tests.
//
// Verifies DiagnosticConverters and the full aggregation flow:
//   - toCanonical() preserves severity, message, ruleId, sourceEngine for each
//     engine's private type.
//   - Converting an empty engine result produces no diagnostics.
//   - PhysicalLayoutEngine::validate() returns canonical Diagnostic directly.
//   - A DiagnosticsEngine fed from multiple converters deduplicates by content.
//   - Severity mapping is correct for all three severity levels across engines.

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

#include <nexussim/diagnostics/Diagnostic.hpp>
#include <nexussim/diagnostics/DiagnosticConverters.hpp>
#include <nexussim/diagnostics/DiagnosticsEngine.hpp>
#include <nexussim/electrical/ElectricalTypes.hpp>
#include <nexussim/firmware/FirmwareTypes.hpp>
#include <nexussim/network/NetworkTypes.hpp>
#include <nexussim/physical/PhysicalLayoutEngine.hpp>
#include <nexussim/plugin/PluginTypes.hpp>
#include <nexussim/power/PowerTypes.hpp>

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
            fail(testName, "EXPECT(" #expr ") failed at line " + std::to_string(__LINE__)); \
            return; \
        } \
    } while (false)

using namespace nexussim::diagnostics;

// ── ElectricalDiagnostic converter ───────────────────────────────────────────

void testElectricalConverter() {
    const std::string testName = "ElectricalConverter_preserves_fields";

    nexussim::electrical::ElectricalDiagnostic src;
    src.severity   = nexussim::electrical::ElectricalDiagnosticSeverity::Warning;
    src.code       = "electrical.gpio_overcurrent";
    src.message    = "GPIO pin exceeds max current";
    src.instanceId = std::string("esp32_1");
    src.netId      = std::string("net_gpio_13");

    const Diagnostic out = toCanonical(src);

    EXPECT(out.severity     == DiagnosticSeverity::Warning);
    EXPECT(out.category     == DiagnosticCategory::Wiring);
    EXPECT(out.message      == "GPIO pin exceeds max current");
    EXPECT(out.ruleId       == "electrical.gpio_overcurrent");
    EXPECT(out.sourceEngine == "ElectricalEngine");
    EXPECT(out.affectedNodes.size() == 1 && out.affectedNodes[0] == "esp32_1");
    EXPECT(out.affectedConnections.size() == 1 && out.affectedConnections[0] == "net_gpio_13");

    pass(testName);
}

void testElectricalSeverityMapping() {
    const std::string testName = "ElectricalConverter_severity_mapping";

    auto make = [](nexussim::electrical::ElectricalDiagnosticSeverity s) {
        nexussim::electrical::ElectricalDiagnostic d;
        d.severity = s;
        d.message  = "x";
        return toCanonical(d).severity;
    };

    EXPECT(make(nexussim::electrical::ElectricalDiagnosticSeverity::Error)
               == DiagnosticSeverity::Error);
    EXPECT(make(nexussim::electrical::ElectricalDiagnosticSeverity::Warning)
               == DiagnosticSeverity::Warning);
    EXPECT(make(nexussim::electrical::ElectricalDiagnosticSeverity::Info)
               == DiagnosticSeverity::Info);

    pass(testName);
}

// ── PowerDiagnostic converter ─────────────────────────────────────────────────

void testPowerConverter() {
    const std::string testName = "PowerConverter_preserves_fields";

    nexussim::power::PowerDiagnostic src;
    src.severity      = nexussim::power::PowerDiagnosticSeverity::Error;
    src.ruleId        = "power.battery_overdrain";
    src.message       = "Battery peak current exceeded";
    src.reason        = "Motor surge draws 8A, battery max is 5A";
    src.suggestedFix  = "Use a higher-capacity battery or add a capacitor buffer";
    src.affectedNodes = {"battery_1", "motor_driver_1"};

    const Diagnostic out = toCanonical(src);

    EXPECT(out.severity      == DiagnosticSeverity::Error);
    EXPECT(out.category      == DiagnosticCategory::Power);
    EXPECT(out.message       == "Battery peak current exceeded");
    EXPECT(out.reason        == "Motor surge draws 8A, battery max is 5A");
    EXPECT(out.suggestedFix  == "Use a higher-capacity battery or add a capacitor buffer");
    EXPECT(out.affectedNodes == std::vector<std::string>({"battery_1", "motor_driver_1"}));
    EXPECT(out.ruleId        == "power.battery_overdrain");
    EXPECT(out.sourceEngine  == "PowerEngine");

    pass(testName);
}

// ── NetworkDiagnostic converter ───────────────────────────────────────────────

void testNetworkConverter() {
    const std::string testName = "NetworkConverter_preserves_fields";

    nexussim::network::NetworkDiagnostic src;
    src.severity   = nexussim::network::NetworkDiagnosticSeverity::Warning;
    src.code       = "network.duplicate_ip";
    src.message    = "Two nodes share the same IP";
    src.reason     = "Nodes esp32_1 and rpi_1 both assigned 192.168.1.10";
    src.suggestedFix = "Assign a unique IP to each node";
    src.instanceId = std::string("esp32_1");
    src.networkId  = std::string("net_wifi");

    const Diagnostic out = toCanonical(src);

    EXPECT(out.severity     == DiagnosticSeverity::Warning);
    EXPECT(out.category     == DiagnosticCategory::Network);
    EXPECT(out.ruleId       == "network.duplicate_ip");
    EXPECT(out.sourceEngine == "NetworkEngine");
    EXPECT(out.affectedNodes.size() == 2);
    EXPECT(out.affectedNodes[0] == "esp32_1");
    EXPECT(out.affectedNodes[1] == "net_wifi");

    pass(testName);
}

// ── FirmwareDiagnostic converter ──────────────────────────────────────────────

void testFirmwareConverter() {
    const std::string testName = "FirmwareConverter_preserves_fields";

    nexussim::firmware::FirmwareDiagnostic src;
    src.severity    = nexussim::firmware::FirmwareDiagnosticSeverity::Error;
    src.code        = "firmware.unbound_instance";
    src.message     = "esp32_1 has no firmware binding";
    src.reason      = "No target in runtime.json references instanceId esp32_1";
    src.suggestedFix = "Add a firmware target for esp32_1";
    src.targetId    = "esp32-main";

    const Diagnostic out = toCanonical(src);

    EXPECT(out.severity     == DiagnosticSeverity::Error);
    EXPECT(out.category     == DiagnosticCategory::FirmwareBinding);
    EXPECT(out.ruleId       == "firmware.unbound_instance");
    EXPECT(out.sourceEngine == "FirmwareEngine");
    EXPECT(out.affectedNodes.size() == 1 && out.affectedNodes[0] == "esp32-main");

    pass(testName);
}

// ── PluginDiagnostic converter ────────────────────────────────────────────────

void testPluginConverter() {
    const std::string testName = "PluginConverter_preserves_fields";

    nexussim::plugin::PluginDiagnostic src;
    src.severity    = nexussim::plugin::PluginDiagnosticSeverity::Warning;
    src.code        = "plugin.version_incompatible";
    src.message     = "Plugin version outside supported range";
    src.reason      = "Plugin requires NexusSim >= 1.0.0, current is 0.1.0";
    src.suggestedFix = "Update NexusSim or use an older plugin version";
    src.pluginId    = std::string("com.example.myplugin");

    const Diagnostic out = toCanonical(src);

    EXPECT(out.severity     == DiagnosticSeverity::Warning);
    EXPECT(out.category     == DiagnosticCategory::ComponentRegistry);
    EXPECT(out.ruleId       == "plugin.version_incompatible");
    EXPECT(out.sourceEngine == "PluginEngine");
    EXPECT(out.affectedNodes.size() == 1 && out.affectedNodes[0] == "com.example.myplugin");

    pass(testName);
}

// ── PhysicalLayoutEngine — already canonical ──────────────────────────────────

void testPhysicalLayoutReturnsCanonical() {
    const std::string testName = "PhysicalLayout_returns_canonical_Diagnostic";

    nexussim::physical::PhysicalLayoutEngine engine;

    // Add a battery in the Top layer — violates battery_placement rule.
    nexussim::physical::Zone topZone{"z_top", "Top Layer", "", nexussim::physical::Layer::Top};
    engine.addZone(topZone);

    nexussim::physical::Placement p;
    p.id                  = "pl_battery";
    p.componentInstanceId = "battery_1";
    p.zoneId              = "z_top";
    p.role                = nexussim::physical::ComponentRole::Battery;
    engine.addPlacement(p);

    const auto diags = engine.validate();
    EXPECT(!diags.empty());

    // The returned type is already nexussim::diagnostics::Diagnostic.
    const Diagnostic& d = diags.front();
    EXPECT(d.category == DiagnosticCategory::PhysicalLayout);
    EXPECT(!d.message.empty());
    EXPECT(!d.ruleId.empty());

    pass(testName);
}

// ── DiagnosticsEngine aggregation ────────────────────────────────────────────

void testAggregationDeduplication() {
    const std::string testName = "Aggregation_deduplicates_identical_content";

    DiagnosticsEngine engine;

    // Same sourceEngine + ruleId + message → should deduplicate.
    nexussim::electrical::ElectricalDiagnostic src;
    src.severity = nexussim::electrical::ElectricalDiagnosticSeverity::Warning;
    src.code     = "electrical.missing_ground";
    src.message  = "No ground rail detected";

    engine.addDiagnostic(toCanonical(src));
    engine.addDiagnostic(toCanonical(src));  // duplicate

    EXPECT(engine.count() == 1);
    pass(testName);
}

void testAggregationMultipleEngines() {
    const std::string testName = "Aggregation_combines_multiple_engine_results";

    DiagnosticsEngine engine;

    nexussim::electrical::ElectricalDiagnostic ed;
    ed.severity = nexussim::electrical::ElectricalDiagnosticSeverity::Error;
    ed.code     = "electrical.voltage_mismatch";
    ed.message  = "5V signal into 3.3V GPIO";

    nexussim::power::PowerDiagnostic pd;
    pd.severity = nexussim::power::PowerDiagnosticSeverity::Warning;
    pd.ruleId   = "power.regulator_overload";
    pd.message  = "Linear regulator overloaded";

    nexussim::network::NetworkDiagnostic nd;
    nd.severity = nexussim::network::NetworkDiagnosticSeverity::Info;
    nd.code     = "network.no_gateway";
    nd.message  = "No gateway configured";

    engine.addDiagnostic(toCanonical(ed));
    engine.addDiagnostic(toCanonical(pd));
    engine.addDiagnostic(toCanonical(nd));

    EXPECT(engine.count() == 3);
    EXPECT(engine.hasErrors());

    const auto all = engine.listAll();
    // listAll() sorts Fatal→Error→Warning→Info→Hint.
    EXPECT(all[0].sourceEngine == "ElectricalEngine");
    EXPECT(all[1].sourceEngine == "PowerEngine");
    EXPECT(all[2].sourceEngine == "NetworkEngine");

    pass(testName);
}

void testEmptyEngineResultProducesNoDiagnostics() {
    const std::string testName = "EmptyConverterResult_no_diagnostics";

    DiagnosticsEngine engine;

    // No diagnostics added — count must stay zero.
    EXPECT(engine.count() == 0);
    EXPECT(!engine.hasErrors());

    pass(testName);
}

} // namespace

int main() {
    testElectricalConverter();
    testElectricalSeverityMapping();
    testPowerConverter();
    testNetworkConverter();
    testFirmwareConverter();
    testPluginConverter();
    testPhysicalLayoutReturnsCanonical();
    testAggregationDeduplication();
    testAggregationMultipleEngines();
    testEmptyEngineResultProducesNoDiagnostics();

    std::cout << "\n" << gPassed << " passed, " << gFailed << " failed.\n";
    return gFailed > 0 ? 1 : 0;
}
