#include <nexussim/mcp/McpServerEngine.hpp>
#include <nexussim/mcp/McpSafetyPolicy.hpp>
#include <nexussim/version.hpp>

#include <nexussim/diagnostics/DiagnosticsEngine.hpp>
#include <nexussim/electrical/ElectricalEngine.hpp>
#include <nexussim/electrical/ElectricalTypes.hpp>
#include <nexussim/physical/PhysicalLayoutEngine.hpp>
#include <nexussim/power/PowerEngine.hpp>
#include <nexussim/power/PowerTypes.hpp>
#include <nexussim/project/ProjectEngine.hpp>
#include <nexussim/registry/ComponentRegistryEngine.hpp>

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>

namespace nexussim::mcp {

namespace fs = std::filesystem;
using json   = nlohmann::json;

// ── File-scope helpers ────────────────────────────────────────────────────────

namespace {

constexpr std::size_t kMaxOutputBytes = 65536;  // 64 KiB

std::string capOutput(const std::string& s) {
    if (s.size() <= kMaxOutputBytes) return s;
    return s.substr(0, kMaxOutputBytes) + "\n[... output truncated at 64 KiB ...]";
}

// Locate builtin-components.json relative to CWD.
fs::path findDefaultRegistry() {
    for (const char* rel : {
             "registry/components/builtin-components.json",
             "../registry/components/builtin-components.json",
             "../../registry/components/builtin-components.json",
         }) {
        std::error_code ec;
        if (fs::exists(rel, ec)) return fs::path(rel);
    }
    return {};
}

// Read a JSON file from disk and return it as a resource result.
// Non-existent files return an empty-object note (not an error) so agents
// can distinguish "empty" from "broken".
McpResourceResult readJsonFileAsResource(const fs::path& path,
                                         const std::string& label) {
    McpResourceResult r;
    r.success  = true;
    r.mimeType = "application/json";

    std::error_code ec;
    if (!fs::exists(path, ec)) {
        r.content = "{\"note\":\"" + label + " file not found.\"}";
        return r;
    }

    std::ifstream f(path);
    if (!f.is_open()) {
        r.success      = false;
        r.errorCode    = "mcp.file_open_failed";
        r.errorMessage = "Cannot open: " + path.string();
        return r;
    }

    std::ostringstream ss;
    ss << f.rdbuf();
    r.content = capOutput(ss.str());
    return r;
}

registry::ComponentRegistryEngine loadDefaultRegistry() {
    registry::ComponentRegistryEngine engine;
    const auto p = findDefaultRegistry();
    if (!p.empty()) engine.loadFromFile(p);
    return engine;
}

} // namespace

// ── Engine identity ───────────────────────────────────────────────────────────

std::string McpServerEngine::name() const { return "McpServerEngine"; }

core::EngineStatus McpServerEngine::status() const {
    return {name(), core::EngineState::Ready, "0.1.0",
            "MCP bridge: exposes NexusSim project data to AI coding agents"};
}

// ── Project load ──────────────────────────────────────────────────────────────

McpLoadResult McpServerEngine::loadProject(const fs::path& projectRoot) {
    McpLoadResult result;

    if (projectRoot.empty()) {
        result.errorCode    = "mcp.empty_project_root";
        result.errorMessage = "Project root must not be empty.";
        return result;
    }

    std::error_code ec;
    if (!fs::exists(projectRoot, ec)) {
        result.errorCode    = "mcp.project_root_not_found";
        result.errorMessage = "Project root does not exist: " + projectRoot.string();
        return result;
    }

    projectRoot_ = projectRoot;
    loaded_      = true;
    result.success = true;
    return result;
}

// ── Tool / resource listings ──────────────────────────────────────────────────

std::vector<McpToolDefinition> McpServerEngine::listTools() const {
    return {
        {
            "nexussim.project.get_metadata",
            "Return the NexusSim project metadata (name, ID, version, author).",
            R"({"type":"object","properties":{},"additionalProperties":false})"
        },
        {
            "nexussim.components.search",
            "Search the component registry by category prefix, name substring, tag, or pin type.",
            R"({"type":"object","properties":{)"
            R"("categoryPrefix":{"type":"string"},)"
            R"("nameContains":{"type":"string"},)"
            R"("tag":{"type":"string"},)"
            R"("pinType":{"type":"string")},"additionalProperties":false})"
        },
        {
            "nexussim.components.get",
            "Get full details for a component definition by its ID.",
            R"({"type":"object","required":["componentId"],"properties":{)"
            R"("componentId":{"type":"string"}},"additionalProperties":false})"
        },
        {
            "nexussim.electrical.validate",
            "Run all electrical validation rules on the project schematic and return diagnostics.",
            R"({"type":"object","properties":{},"additionalProperties":false})"
        },
        {
            "nexussim.power.analyze",
            "Analyze power consumption, current draw, runtime estimates, and validate power architecture.",
            R"({"type":"object","properties":{},"additionalProperties":false})"
        },
        {
            "nexussim.physical.validate",
            "Run physical layout validation rules on the project physical-layout and return diagnostics.",
            R"({"type":"object","properties":{},"additionalProperties":false})"
        },
        {
            "nexussim.diagnostics.summary",
            "Return a severity-bucketed count of all saved diagnostics for the project.",
            R"({"type":"object","properties":{},"additionalProperties":false})"
        },
        {
            "nexussim.project.validate",
            "Validate the project directory structure and manifest on disk.",
            R"({"type":"object","properties":{},"additionalProperties":false})"
        },
        {
            "nexussim.diagnostics.clear",
            "Clear all saved diagnostics for the project. Safe mutation — audit-friendly.",
            R"({"type":"object","properties":{},"additionalProperties":false})"
        },
    };
}

std::vector<McpResourceDefinition> McpServerEngine::listResources() const {
    return {
        {
            "nexussim://project/metadata",
            "Project Metadata",
            "NexusSim project manifest: name, ID, version, author, timestamps.",
            "application/json"
        },
        {
            "nexussim://project/schematic",
            "Project Schematic",
            "Hardware schematic JSON: component instances and electrical nets.",
            "application/json"
        },
        {
            "nexussim://project/topology",
            "Hardware Topology",
            "Hardware graph topology JSON: nodes and connections.",
            "application/json"
        },
        {
            "nexussim://project/physical-layout",
            "Physical Layout",
            "Physical zone and placement layout JSON.",
            "application/json"
        },
        {
            "nexussim://project/diagnostics",
            "Project Diagnostics",
            "All saved diagnostics (errors, warnings, hints) across all engines.",
            "application/json"
        },
        {
            "nexussim://components/builtin",
            "Built-in Components",
            "All built-in NexusSim component definitions from the default registry.",
            "application/json"
        },
    };
}

// ── Error constructors ────────────────────────────────────────────────────────

McpToolResult McpServerEngine::toolError(const std::string& code,
                                          const std::string& msg) {
    McpToolResult r;
    r.success      = false;
    r.errorCode    = code;
    r.errorMessage = msg;
    return r;
}

McpResourceResult McpServerEngine::resourceError(const std::string& code,
                                                   const std::string& msg) {
    McpResourceResult r;
    r.success      = false;
    r.errorCode    = code;
    r.errorMessage = msg;
    return r;
}

// ── callTool dispatcher ───────────────────────────────────────────────────────

McpToolResult McpServerEngine::callTool(const McpToolCall& call) {
    if (!loaded_) {
        return toolError("mcp.not_loaded",
            "No project loaded. Call loadProject() first.");
    }

    // Validate input JSON structure before dispatching.
    const auto safety = McpSafetyPolicy::validateJsonInput(call.inputJson);
    if (!safety.safe) {
        return toolError(safety.violations[0].code, safety.violations[0].message);
    }

    if (call.name == "nexussim.project.get_metadata")
        return toolProjectGetMetadata(call.inputJson);
    if (call.name == "nexussim.components.search")
        return toolComponentsSearch(call.inputJson);
    if (call.name == "nexussim.components.get")
        return toolComponentsGet(call.inputJson);
    if (call.name == "nexussim.electrical.validate")
        return toolElectricalValidate(call.inputJson);
    if (call.name == "nexussim.power.analyze")
        return toolPowerAnalyze(call.inputJson);
    if (call.name == "nexussim.physical.validate")
        return toolPhysicalValidate(call.inputJson);
    if (call.name == "nexussim.diagnostics.summary")
        return toolDiagnosticsSummary(call.inputJson);
    if (call.name == "nexussim.project.validate")
        return toolProjectValidate(call.inputJson);
    if (call.name == "nexussim.diagnostics.clear")
        return toolDiagnosticsClear(call.inputJson);

    return toolError("mcp.unknown_tool",
        "Unknown tool: '" + call.name +
        "'. Call listTools() to see available tools.");
}

// ── readResource dispatcher ───────────────────────────────────────────────────

McpResourceResult McpServerEngine::readResource(const McpResourceRequest& request) {
    if (!loaded_) {
        return resourceError("mcp.not_loaded",
            "No project loaded. Call loadProject() first.");
    }

    if (request.uri == "nexussim://project/metadata")
        return resourceProjectMetadata();
    if (request.uri == "nexussim://project/schematic")
        return resourceProjectSchematic();
    if (request.uri == "nexussim://project/topology")
        return resourceProjectTopology();
    if (request.uri == "nexussim://project/physical-layout")
        return resourceProjectPhysicalLayout();
    if (request.uri == "nexussim://project/diagnostics")
        return resourceProjectDiagnostics();
    if (request.uri == "nexussim://components/builtin")
        return resourceComponentsBuiltin();

    return resourceError("mcp.unknown_resource",
        "Unknown resource URI: '" + request.uri +
        "'. Call listResources() to see available resources.");
}

// ── Tool implementations ──────────────────────────────────────────────────────

McpToolResult McpServerEngine::toolProjectGetMetadata(const std::string&) {
    project::ProjectEngine eng;
    const auto result = eng.openProject(projectRoot_);
    if (!result.success) {
        return toolError(result.errorCode, result.errorMessage);
    }
    const auto& m = *result.manifest;

    json out;
    out["projectRoot"]            = projectRoot_.string();
    out["schemaVersion"]          = m.schemaVersion;
    out["project"]["id"]          = m.project.id;
    out["project"]["name"]        = m.project.name;
    out["project"]["version"]     = m.project.version;
    out["project"]["description"] = m.project.description;
    out["project"]["author"]      = m.project.author;
    out["project"]["createdAt"]   = m.project.createdAt;
    out["project"]["modifiedAt"]  = m.project.modifiedAt;

    McpToolResult r;
    r.success = true;
    r.content = capOutput(out.dump(2));
    return r;
}

McpToolResult McpServerEngine::toolComponentsSearch(const std::string& inputJson) {
    registry::ComponentSearchQuery q;

    if (!inputJson.empty()) {
        try {
            const auto doc = json::parse(inputJson);
            if (doc.contains("categoryPrefix") && doc["categoryPrefix"].is_string())
                q.categoryPrefix = doc["categoryPrefix"].get<std::string>();
            if (doc.contains("nameContains") && doc["nameContains"].is_string())
                q.nameContains = doc["nameContains"].get<std::string>();
            if (doc.contains("tag") && doc["tag"].is_string())
                q.tag = doc["tag"].get<std::string>();
            if (doc.contains("pinType") && doc["pinType"].is_string())
                q.pinType = doc["pinType"].get<std::string>();
        } catch (const json::exception& e) {
            return toolError("mcp.invalid_input", e.what());
        }
    }

    auto engine = loadDefaultRegistry();
    const auto sr = engine.searchComponents(q);

    json arr = json::array();
    for (const auto& c : sr.components) {
        json cj;
        cj["id"]               = c.id;
        cj["name"]             = c.name;
        cj["category"]         = c.category;
        cj["description"]      = c.description;
        cj["simulationLevel"]  = c.simulationLevel;
        cj["validationStatus"] = c.validationStatus;
        arr.push_back(std::move(cj));
    }

    json out;
    out["totalCount"]  = sr.totalCount;
    out["components"]  = std::move(arr);

    McpToolResult r;
    r.success = true;
    r.content = capOutput(out.dump(2));
    return r;
}

McpToolResult McpServerEngine::toolComponentsGet(const std::string& inputJson) {
    if (inputJson.empty()) {
        return toolError("mcp.missing_input",
            "Input must contain a 'componentId' field.");
    }

    std::string componentId;
    try {
        const auto doc = json::parse(inputJson);
        if (!doc.contains("componentId") || !doc["componentId"].is_string()) {
            return toolError("mcp.missing_field",
                "Input must contain a string field 'componentId'.");
        }
        componentId = doc["componentId"].get<std::string>();
    } catch (const json::exception& e) {
        return toolError("mcp.invalid_input", e.what());
    }

    if (componentId.empty()) {
        return toolError("mcp.missing_field", "'componentId' must not be empty.");
    }

    auto engine = loadDefaultRegistry();
    const auto lr = engine.getComponentById(componentId);
    if (!lr.found) {
        return toolError("mcp.component_not_found", lr.errorMessage);
    }

    const auto& c = *lr.component;

    json pinsArr = json::array();
    for (const auto& p : c.pins) {
        json pj;
        pj["id"]         = p.id;
        pj["name"]       = p.name;
        pj["type"]       = p.type;
        pj["voltage"]    = p.voltage;
        pj["maxCurrent"] = p.maxCurrent;
        pinsArr.push_back(std::move(pj));
    }

    json out;
    out["id"]               = c.id;
    out["name"]             = c.name;
    out["category"]         = c.category;
    out["description"]      = c.description;
    out["simulationLevel"]  = c.simulationLevel;
    out["validationStatus"] = c.validationStatus;
    out["tags"]             = c.tags;
    out["pins"]             = std::move(pinsArr);
    out["electrical"]["operatingVoltage"] = c.electrical.operatingVoltage;
    out["electrical"]["maxCurrent"]       = c.electrical.maxCurrent;
    out["electrical"]["powerConsumption"] = c.electrical.powerConsumption;

    McpToolResult r;
    r.success = true;
    r.content = capOutput(out.dump(2));
    return r;
}

McpToolResult McpServerEngine::toolElectricalValidate(const std::string&) {
    electrical::ElectricalEngine engine;
    const auto lr = engine.loadProject(projectRoot_);
    if (!lr.success) {
        return toolError(lr.errorCode, lr.errorMessage);
    }

    const auto vr = engine.validate();

    bool hasErrors = false;
    json diagArr = json::array();
    for (const auto& d : vr.diagnostics) {
        if (d.severity == electrical::ElectricalDiagnosticSeverity::Error) {
            hasErrors = true;
        }
        const char* sevStr = [&]() -> const char* {
            switch (d.severity) {
                case electrical::ElectricalDiagnosticSeverity::Error:   return "error";
                case electrical::ElectricalDiagnosticSeverity::Warning: return "warning";
                case electrical::ElectricalDiagnosticSeverity::Info:    return "info";
            }
            return "info";
        }();
        json dj;
        dj["severity"] = sevStr;
        dj["code"]     = d.code;
        dj["message"]  = d.message;
        if (d.instanceId.has_value()) dj["instanceId"] = *d.instanceId;
        if (d.netId.has_value())      dj["netId"]      = *d.netId;
        diagArr.push_back(std::move(dj));
    }

    json out;
    out["diagnosticCount"] = vr.diagnostics.size();
    out["hasErrors"]       = hasErrors;
    out["diagnostics"]     = std::move(diagArr);

    McpToolResult r;
    r.success = true;
    r.content = capOutput(out.dump(2));
    return r;
}

McpToolResult McpServerEngine::toolPowerAnalyze(const std::string&) {
    auto registry = loadDefaultRegistry();
    power::PowerEngine engine(&registry);

    const auto lr = engine.loadProject(projectRoot_);
    if (!lr.success) {
        return toolError(lr.errorCode, lr.errorMessage);
    }

    const auto analysis = engine.analyze();
    const auto vr       = engine.validate();

    json diagArr = json::array();
    for (const auto& d : vr.diagnostics) {
        json dj;
        dj["severity"] = power::powerDiagnosticSeverityToString(d.severity);
        dj["code"]     = d.code;
        dj["message"]  = d.message;
        if (!d.reason.empty())       dj["reason"]      = d.reason;
        if (!d.suggestedFix.empty()) dj["suggestedFix"] = d.suggestedFix;
        diagArr.push_back(std::move(dj));
    }

    json out;
    out["typicalCurrentA"]         = analysis.typicalCurrentA;
    out["peakCurrentA"]            = analysis.peakCurrentA;
    out["estimatedRuntimeMinutes"] = analysis.estimatedRuntimeMinutes;
    out["diagnostics"]             = std::move(diagArr);

    McpToolResult r;
    r.success = true;
    r.content = capOutput(out.dump(2));
    return r;
}

McpToolResult McpServerEngine::toolPhysicalValidate(const std::string&) {
    const fs::path layoutPath =
        projectRoot_ / "physical" / "physical-layout.json";

    physical::PhysicalLayoutEngine engine;

    std::error_code ec;
    if (fs::exists(layoutPath, ec)) {
        std::ifstream f(layoutPath);
        if (f.is_open()) {
            try {
                const auto doc = json::parse(f);

                if (doc.contains("zones") && doc["zones"].is_array()) {
                    for (const auto& zj : doc["zones"]) {
                        physical::Zone z;
                        z.id          = zj.value("id", "");
                        z.name        = zj.value("name", "");
                        z.description = zj.value("description", "");
                        const auto l  = physical::parseLayer(zj.value("layer", "middle"));
                        if (l.has_value()) z.layer = *l;
                        if (!z.id.empty()) engine.addZone(std::move(z));
                    }
                }

                if (doc.contains("placements") && doc["placements"].is_array()) {
                    for (const auto& pj : doc["placements"]) {
                        physical::Placement p;
                        p.id                  = pj.value("id", "");
                        p.componentInstanceId = pj.value("componentInstanceId", "");
                        p.zoneId              = pj.value("zoneId", "");
                        const std::string roleStr = pj.value("role", "generic");
                        if      (roleStr == "battery")     p.role = physical::ComponentRole::Battery;
                        else if (roleStr == "wheel")       p.role = physical::ComponentRole::Wheel;
                        else if (roleStr == "motor")       p.role = physical::ComponentRole::Motor;
                        else if (roleStr == "heat_source") p.role = physical::ComponentRole::HeatSource;
                        else if (roleStr == "sensor")      p.role = physical::ComponentRole::Sensor;
                        if (!p.id.empty()) engine.addPlacement(std::move(p));
                    }
                }
            } catch (...) {
                // Malformed layout file: return empty diagnostics (not fatal).
            }
        }
    }

    const auto diags = engine.validate();

    json diagArr = json::array();
    for (const auto& d : diags) {
        json dj;
        dj["severity"]   = diagnostics::diagnosticSeverityToString(d.severity);
        dj["ruleId"]     = d.ruleId;
        dj["message"]    = d.message;
        if (!d.reason.empty())       dj["reason"]      = d.reason;
        if (!d.suggestedFix.empty()) dj["suggestedFix"] = d.suggestedFix;
        diagArr.push_back(std::move(dj));
    }

    json out;
    out["diagnosticCount"] = diags.size();
    out["diagnostics"]     = std::move(diagArr);

    McpToolResult r;
    r.success = true;
    r.content = capOutput(out.dump(2));
    return r;
}

McpToolResult McpServerEngine::toolDiagnosticsSummary(const std::string&) {
    diagnostics::DiagnosticsEngine engine;
    const auto lr = engine.loadProject(projectRoot_);
    if (!lr.success) {
        return toolError(lr.errorCode, lr.errorMessage);
    }

    const auto s = engine.summarize();

    json out;
    out["total"]       = s.total;
    out["fatal"]       = s.fatal;
    out["errors"]      = s.errors;
    out["warnings"]    = s.warnings;
    out["infos"]       = s.infos;
    out["hints"]       = s.hints;
    out["hasBlockers"] = s.hasBlockers;

    McpToolResult r;
    r.success = true;
    r.content = out.dump(2);
    return r;
}

McpToolResult McpServerEngine::toolProjectValidate(const std::string&) {
    project::ProjectEngine engine;
    const auto vr = engine.validateProject(projectRoot_);

    json out;
    out["valid"]    = vr.valid;
    out["errors"]   = vr.errors;
    out["warnings"] = vr.warnings;

    McpToolResult r;
    r.success = true;
    r.content = out.dump(2);
    return r;
}

McpToolResult McpServerEngine::toolDiagnosticsClear(const std::string&) {
    diagnostics::DiagnosticsEngine engine;
    const auto lr = engine.loadProject(projectRoot_);
    if (!lr.success) {
        return toolError(lr.errorCode, lr.errorMessage);
    }

    const auto before = engine.count();
    engine.clear();
    const auto sr = engine.save(projectRoot_);
    if (!sr.success) {
        return toolError(sr.errorCode, sr.errorMessage);
    }

    json out;
    out["cleared"] = before;

    McpToolResult r;
    r.success = true;
    r.content = out.dump(2);
    return r;
}

// ── Resource implementations ──────────────────────────────────────────────────

McpResourceResult McpServerEngine::resourceProjectMetadata() {
    project::ProjectEngine eng;
    const auto result = eng.openProject(projectRoot_);
    if (!result.success) {
        return resourceError(result.errorCode, result.errorMessage);
    }
    const auto& m = *result.manifest;

    json out;
    out["projectRoot"]            = projectRoot_.string();
    out["schemaVersion"]          = m.schemaVersion;
    out["project"]["id"]          = m.project.id;
    out["project"]["name"]        = m.project.name;
    out["project"]["version"]     = m.project.version;
    out["project"]["description"] = m.project.description;
    out["project"]["author"]      = m.project.author;
    out["project"]["createdAt"]   = m.project.createdAt;
    out["project"]["modifiedAt"]  = m.project.modifiedAt;

    McpResourceResult r;
    r.success  = true;
    r.mimeType = "application/json";
    r.content  = capOutput(out.dump(2));
    return r;
}

McpResourceResult McpServerEngine::resourceProjectSchematic() {
    return readJsonFileAsResource(
        projectRoot_ / "hardware" / "schematic.json", "schematic.json");
}

McpResourceResult McpServerEngine::resourceProjectTopology() {
    return readJsonFileAsResource(
        projectRoot_ / "hardware" / "topology.json", "topology.json");
}

McpResourceResult McpServerEngine::resourceProjectPhysicalLayout() {
    return readJsonFileAsResource(
        projectRoot_ / "physical" / "physical-layout.json",
        "physical-layout.json");
}

McpResourceResult McpServerEngine::resourceProjectDiagnostics() {
    diagnostics::DiagnosticsEngine engine;
    const auto lr = engine.loadProject(projectRoot_);
    if (!lr.success) {
        return resourceError(lr.errorCode, lr.errorMessage);
    }

    const auto sorted = engine.listAll();

    json arr = json::array();
    for (const auto& d : sorted) {
        json dj;
        dj["id"]           = d.id;
        dj["severity"]     = diagnostics::diagnosticSeverityToString(d.severity);
        dj["category"]     = diagnostics::diagnosticCategoryToString(d.category);
        dj["ruleId"]       = d.ruleId;
        dj["message"]      = d.message;
        dj["sourceEngine"] = d.sourceEngine;
        if (!d.reason.empty())       dj["reason"]      = d.reason;
        if (!d.suggestedFix.empty()) dj["suggestedFix"] = d.suggestedFix;
        arr.push_back(std::move(dj));
    }

    json out;
    out["count"]       = sorted.size();
    out["diagnostics"] = std::move(arr);

    McpResourceResult r;
    r.success  = true;
    r.mimeType = "application/json";
    r.content  = capOutput(out.dump(2));
    return r;
}

McpResourceResult McpServerEngine::resourceComponentsBuiltin() {
    auto engine = loadDefaultRegistry();
    const auto components = engine.listAllComponents();

    json arr = json::array();
    for (const auto& c : components) {
        json cj;
        cj["id"]               = c.id;
        cj["name"]             = c.name;
        cj["category"]         = c.category;
        cj["description"]      = c.description;
        cj["simulationLevel"]  = c.simulationLevel;
        cj["validationStatus"] = c.validationStatus;
        cj["tags"]             = c.tags;
        arr.push_back(std::move(cj));
    }

    json out;
    out["count"]      = components.size();
    out["components"] = std::move(arr);

    McpResourceResult r;
    r.success  = true;
    r.mimeType = "application/json";
    r.content  = capOutput(out.dump(2));
    return r;
}

} // namespace nexussim::mcp
