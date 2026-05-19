// McpServerEngine tests.
//
// Covers: listTools/listResources, project metadata resource, component search
// tool, electrical validate tool, diagnostics summary tool, unknown tool/resource
// errors, path traversal rejection, absolute-path rejection, and invalid JSON
// input rejection.  All I/O uses real temp directories.

#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include <nexussim/mcp/McpSafetyPolicy.hpp>
#include <nexussim/mcp/McpServerEngine.hpp>
#include <nexussim/mcp/McpTypes.hpp>

namespace {

namespace fs = std::filesystem;
using namespace nexussim::mcp;

// ── Test infrastructure ───────────────────────────────────────────────────────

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

struct TempGuard {
    fs::path path;
    explicit TempGuard(const std::string& suffix) {
        path = fs::temp_directory_path() /
               ("nexussim_mcptest_" + suffix + "_" + std::to_string(std::rand()));
        fs::create_directories(path);
    }
    ~TempGuard() {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
};

void writeFile(const fs::path& p, const std::string& content) {
    fs::create_directories(p.parent_path());
    std::ofstream f(p);
    f << content;
}

// Create the minimal on-disk layout that ProjectEngine::openProject expects.
void makeMinimalProject(const fs::path& root) {
    fs::create_directories(root / "hardware");
    fs::create_directories(root / "physical");
    fs::create_directories(root / "simulation");
    fs::create_directories(root / "firmware");
    fs::create_directories(root / "components");
    fs::create_directories(root / "plugins");

    writeFile(root / "nexus.project.json", R"({
        "schemaVersion": "0.1.0",
        "project": {
            "id": "mcp-test-proj",
            "name": "MCP Test Project",
            "version": "0.1.0",
            "description": "Test project for MCP engine",
            "author": "Test",
            "createdAt": "2026-01-01T00:00:00Z",
            "modifiedAt": "2026-01-01T00:00:00Z"
        }
    })");

    // Minimal schematic (empty components/nets).
    writeFile(root / "hardware" / "schematic.json", R"({
        "schemaVersion": "0.1.0",
        "components": [],
        "nets": []
    })");

    // Minimal topology.
    writeFile(root / "hardware" / "topology.json", R"({
        "schemaVersion": "0.1.0",
        "nodes": [],
        "connections": []
    })");

    // Minimal physical layout.
    writeFile(root / "physical" / "physical-layout.json", R"({
        "schemaVersion": "0.1.0",
        "zones": [],
        "placements": []
    })");

    // Minimal diagnostics.
    writeFile(root / "simulation" / "diagnostics.json", R"({
        "schemaVersion": "0.1.0",
        "diagnostics": []
    })");
}

// ── Test 1: listTools returns exactly 9 tools ─────────────────────────────────

void testListTools() {
    const std::string testName = "listTools returns 9 tools";
    McpServerEngine engine;

    const auto tools = engine.listTools();
    EXPECT(tools.size() == 9);

    // Check specific tool names.
    auto hasName = [&](const std::string& n) {
        return std::any_of(tools.begin(), tools.end(),
                           [&](const McpToolDefinition& t) { return t.name == n; });
    };
    EXPECT(hasName("nexussim.project.get_metadata"));
    EXPECT(hasName("nexussim.components.search"));
    EXPECT(hasName("nexussim.components.get"));
    EXPECT(hasName("nexussim.electrical.validate"));
    EXPECT(hasName("nexussim.power.analyze"));
    EXPECT(hasName("nexussim.physical.validate"));
    EXPECT(hasName("nexussim.diagnostics.summary"));
    EXPECT(hasName("nexussim.project.validate"));
    EXPECT(hasName("nexussim.diagnostics.clear"));

    // Every tool must have a non-empty description and input schema.
    for (const auto& t : tools) {
        EXPECT(!t.description.empty());
        EXPECT(!t.inputSchema.empty());
    }

    pass(testName);
}

// ── Test 2: listResources returns exactly 6 resources ────────────────────────

void testListResources() {
    const std::string testName = "listResources returns 6 resources";
    McpServerEngine engine;

    const auto resources = engine.listResources();
    EXPECT(resources.size() == 6);

    auto hasUri = [&](const std::string& u) {
        return std::any_of(resources.begin(), resources.end(),
                           [&](const McpResourceDefinition& r) { return r.uri == u; });
    };
    EXPECT(hasUri("nexussim://project/metadata"));
    EXPECT(hasUri("nexussim://project/schematic"));
    EXPECT(hasUri("nexussim://project/topology"));
    EXPECT(hasUri("nexussim://project/physical-layout"));
    EXPECT(hasUri("nexussim://project/diagnostics"));
    EXPECT(hasUri("nexussim://components/builtin"));

    for (const auto& res : resources) {
        EXPECT(!res.name.empty());
        EXPECT(!res.description.empty());
        EXPECT(res.mimeType == "application/json");
    }

    pass(testName);
}

// ── Test 3: Read project metadata resource ────────────────────────────────────

void testReadProjectMetadata() {
    const std::string testName = "Read project metadata resource";
    TempGuard tmp("t03_meta");
    makeMinimalProject(tmp.path);

    McpServerEngine engine;
    const auto lr = engine.loadProject(tmp.path);
    EXPECT(lr.success);

    const auto result = engine.readResource({"nexussim://project/metadata"});
    EXPECT(result.success);
    EXPECT(!result.content.empty());
    EXPECT(result.errorCode.empty());
    EXPECT(result.mimeType == "application/json");

    // Content must mention the project name.
    EXPECT(result.content.find("MCP Test Project") != std::string::npos);

    pass(testName);
}

// ── Test 4: Search components tool ───────────────────────────────────────────

void testSearchComponents() {
    const std::string testName = "Search components tool";
    TempGuard tmp("t04_search");
    makeMinimalProject(tmp.path);

    McpServerEngine engine;
    EXPECT(engine.loadProject(tmp.path).success);

    // Empty query — returns all available components (may be 0 if no registry).
    McpToolCall call;
    call.name      = "nexussim.components.search";
    call.inputJson = "{}";

    const auto result = engine.callTool(call);
    EXPECT(result.success);
    EXPECT(result.errorCode.empty());
    // Content must be valid JSON with a totalCount field.
    EXPECT(result.content.find("totalCount") != std::string::npos);

    pass(testName);
}

// ── Test 5: Electrical validate tool ─────────────────────────────────────────

void testElectricalValidate() {
    const std::string testName = "Electrical validate tool";
    TempGuard tmp("t05_electrical");
    makeMinimalProject(tmp.path);

    McpServerEngine engine;
    EXPECT(engine.loadProject(tmp.path).success);

    McpToolCall call;
    call.name      = "nexussim.electrical.validate";
    call.inputJson = "{}";

    const auto result = engine.callTool(call);
    EXPECT(result.success);
    EXPECT(result.errorCode.empty());
    // Empty schematic → 0 diagnostics.
    EXPECT(result.content.find("diagnosticCount") != std::string::npos);

    pass(testName);
}

// ── Test 6: Diagnostics summary tool ─────────────────────────────────────────

void testDiagnosticsSummary() {
    const std::string testName = "Diagnostics summary tool";
    TempGuard tmp("t06_diag");
    makeMinimalProject(tmp.path);

    McpServerEngine engine;
    EXPECT(engine.loadProject(tmp.path).success);

    McpToolCall call;
    call.name      = "nexussim.diagnostics.summary";
    call.inputJson = "{}";

    const auto result = engine.callTool(call);
    EXPECT(result.success);
    EXPECT(result.content.find("total") != std::string::npos);
    EXPECT(result.content.find("hasBlockers") != std::string::npos);

    pass(testName);
}

// ── Test 7: Unknown tool returns structured error ─────────────────────────────

void testUnknownToolError() {
    const std::string testName = "Unknown tool returns structured error";
    TempGuard tmp("t07_unknown_tool");
    makeMinimalProject(tmp.path);

    McpServerEngine engine;
    EXPECT(engine.loadProject(tmp.path).success);

    McpToolCall call;
    call.name      = "nexussim.does.not.exist";
    call.inputJson = "{}";

    const auto result = engine.callTool(call);
    EXPECT(!result.success);
    EXPECT(result.errorCode == "mcp.unknown_tool");
    EXPECT(!result.errorMessage.empty());

    pass(testName);
}

// ── Test 8: Unknown resource returns structured error ─────────────────────────

void testUnknownResourceError() {
    const std::string testName = "Unknown resource returns structured error";
    TempGuard tmp("t08_unknown_resource");
    makeMinimalProject(tmp.path);

    McpServerEngine engine;
    EXPECT(engine.loadProject(tmp.path).success);

    const auto result = engine.readResource({"nexussim://does/not/exist"});
    EXPECT(!result.success);
    EXPECT(result.errorCode == "mcp.unknown_resource");
    EXPECT(!result.errorMessage.empty());

    pass(testName);
}

// ── Test 9: Safety policy rejects path traversal ─────────────────────────────

void testRejectPathTraversal() {
    const std::string testName = "Safety policy rejects path traversal";
    TempGuard tmp("t09_traversal");
    makeMinimalProject(tmp.path);

    // Relative path that tries to escape the project root.
    const auto result = McpSafetyPolicy::checkPathSafety(
        tmp.path,
        fs::path("../../etc/sensitive"));

    EXPECT(!result.safe);
    EXPECT(!result.violations.empty());
    EXPECT(result.violations[0].code == "mcp.safety.path_traversal");

    pass(testName);
}

// ── Test 10: Safety policy rejects absolute path outside root ─────────────────

void testRejectUnsafeAbsolutePath() {
    const std::string testName = "Safety policy rejects absolute path outside root";
    TempGuard tmp("t10_abs_path");
    makeMinimalProject(tmp.path);

    // An absolute path that is definitely outside the temp project root.
    fs::path outsidePath;
#ifdef _WIN32
    outsidePath = "C:\\Windows\\System32\\drivers\\etc\\hosts";
#else
    outsidePath = "/etc/passwd";
#endif

    const auto result = McpSafetyPolicy::checkPathSafety(tmp.path, outsidePath);

    EXPECT(!result.safe);
    EXPECT(!result.violations.empty());
    EXPECT(result.violations[0].code == "mcp.safety.absolute_path_outside_root");

    pass(testName);
}

// ── Test 11: Invalid JSON input returns structured error ──────────────────────

void testInvalidJsonInput() {
    const std::string testName = "Invalid JSON input returns structured error";
    TempGuard tmp("t11_bad_json");
    makeMinimalProject(tmp.path);

    McpServerEngine engine;
    EXPECT(engine.loadProject(tmp.path).success);

    McpToolCall call;
    call.name      = "nexussim.diagnostics.summary";
    call.inputJson = "this is not valid json at all";

    const auto result = engine.callTool(call);
    EXPECT(!result.success);
    EXPECT(result.errorCode == "mcp.safety.invalid_json");
    EXPECT(!result.errorMessage.empty());

    pass(testName);
}

} // namespace

int main() {
    std::srand(42);

    testListTools();
    testListResources();
    testReadProjectMetadata();
    testSearchComponents();
    testElectricalValidate();
    testDiagnosticsSummary();
    testUnknownToolError();
    testUnknownResourceError();
    testRejectPathTraversal();
    testRejectUnsafeAbsolutePath();
    testInvalidJsonInput();

    std::cout << "\nResults: " << gPassed << " passed, " << gFailed << " failed.\n";
    return gFailed > 0 ? 1 : 0;
}
