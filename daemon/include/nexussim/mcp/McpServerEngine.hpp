#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/mcp/McpTypes.hpp>

#include <filesystem>
#include <string>
#include <vector>

namespace nexussim::mcp {

// Authoritative MCP Server Engine for NexusSim.
//
// Exposes safe, read-only (and controlled mutation) tools and resources to AI
// coding agents via the Model Context Protocol.  Transport is intentionally
// out of scope — this engine produces and consumes JSON strings that the
// transport layer can wrap in the MCP wire format.
//
// All tool inputs are JSON-validated.  Path safety is enforced via
// McpSafetyPolicy: no request can escape the loaded project root.
// No raw shell execution.  No plugin code execution.
//
// Architecture position:
//   AI Agent → MCP Bridge → McpServerEngine → McpSafetyPolicy
//   McpServerEngine → ProjectEngine / ComponentRegistryEngine /
//                     ElectricalEngine / PowerEngine /
//                     PhysicalLayoutEngine / DiagnosticsEngine
//
// Usage:
//   1. loadProject(root)   — bind the engine to a project root on disk.
//   2. listTools()         — enumerate available tools (MCP tools/list).
//   3. listResources()     — enumerate available resources (MCP resources/list).
//   4. callTool(call)      — dispatch a tool invocation (MCP tools/call).
//   5. readResource(req)   — read a project resource (MCP resources/read).
class McpServerEngine {
public:
    McpServerEngine() = default;

    std::string        name()   const;
    core::EngineStatus status() const;

    // Bind to a project root.  Must be called before callTool / readResource.
    // Returns an error if the root does not exist or is empty.
    McpLoadResult loadProject(const std::filesystem::path& projectRoot);

    // Return all registered tool definitions (name, description, inputSchema).
    std::vector<McpToolDefinition>     listTools()     const;

    // Return all registered resource definitions (uri, name, mimeType).
    std::vector<McpResourceDefinition> listResources() const;

    // Dispatch a named tool call.  Input JSON is validated before dispatch.
    // Returns McpToolResult::success=false with a structured error on any
    // violation: unknown tool, invalid JSON, engine error.
    McpToolResult callTool(const McpToolCall& call);

    // Read a named resource by URI.
    // Returns McpResourceResult::success=false with a structured error if the
    // URI is unknown or the underlying read fails.
    McpResourceResult readResource(const McpResourceRequest& request);

private:
    std::filesystem::path projectRoot_;
    bool                  loaded_{false};

    // ── Shorthand error constructors ──────────────────────────────────────────
    static McpToolResult     toolError(const std::string& code, const std::string& msg);
    static McpResourceResult resourceError(const std::string& code, const std::string& msg);

    // ── Tool handlers ─────────────────────────────────────────────────────────
    McpToolResult toolProjectGetMetadata(const std::string& inputJson);
    McpToolResult toolComponentsSearch(const std::string& inputJson);
    McpToolResult toolComponentsGet(const std::string& inputJson);
    McpToolResult toolElectricalValidate(const std::string& inputJson);
    McpToolResult toolPowerAnalyze(const std::string& inputJson);
    McpToolResult toolPhysicalValidate(const std::string& inputJson);
    McpToolResult toolDiagnosticsSummary(const std::string& inputJson);
    McpToolResult toolProjectValidate(const std::string& inputJson);
    McpToolResult toolDiagnosticsClear(const std::string& inputJson);

    // ── Resource handlers ─────────────────────────────────────────────────────
    McpResourceResult resourceProjectMetadata();
    McpResourceResult resourceProjectSchematic();
    McpResourceResult resourceProjectTopology();
    McpResourceResult resourceProjectPhysicalLayout();
    McpResourceResult resourceProjectDiagnostics();
    McpResourceResult resourceComponentsBuiltin();
};

} // namespace nexussim::mcp
