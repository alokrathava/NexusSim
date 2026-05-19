#pragma once

#include <string>
#include <vector>

namespace nexussim::mcp {

// ─── Core protocol types ──────────────────────────────────────────────────────

struct McpToolDefinition {
    std::string name;
    std::string description;
    std::string inputSchema;  // JSON Schema string describing accepted parameters
};

struct McpResourceDefinition {
    std::string uri;
    std::string name;
    std::string description;
    std::string mimeType;
};

struct McpToolCall {
    std::string name;
    std::string inputJson;  // JSON object string with tool arguments (may be empty or "{}")
};

struct McpToolResult {
    bool        success{false};
    std::string content;       // JSON string on success
    std::string errorCode;
    std::string errorMessage;
};

struct McpResourceRequest {
    std::string uri;
};

struct McpResourceResult {
    bool        success{false};
    std::string content;                    // JSON or text content
    std::string mimeType{"application/json"};
    std::string errorCode;
    std::string errorMessage;
};

struct McpLoadResult {
    bool        success{false};
    std::string errorCode;
    std::string errorMessage;
};

// ─── Safety types ─────────────────────────────────────────────────────────────

struct McpSafetyViolation {
    std::string code;
    std::string message;
};

struct McpSafetyPolicyResult {
    bool                            safe{false};
    std::vector<McpSafetyViolation> violations;
};

} // namespace nexussim::mcp
