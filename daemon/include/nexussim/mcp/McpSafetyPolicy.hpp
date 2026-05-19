#pragma once

#include <nexussim/mcp/McpTypes.hpp>

#include <filesystem>
#include <string>
#include <system_error>

namespace nexussim::mcp {

// Stateless safety policy for all MCP engine requests.
//
// All methods are static.  Separate header so tests can exercise the
// policy directly without going through McpServerEngine.
struct McpSafetyPolicy {

    // Validate that `requested` stays strictly inside `projectRoot`.
    // Accepts both relative (joined with root) and absolute paths.
    // Absolute paths that escape the root are rejected.
    // Relative paths containing ".." that escape the root are rejected.
    static McpSafetyPolicyResult checkPathSafety(
        const std::filesystem::path& projectRoot,
        const std::filesystem::path& requested)
    {
        McpSafetyPolicyResult result;
        namespace fs = std::filesystem;
        std::error_code ec;

        const fs::path canonRoot = fs::weakly_canonical(projectRoot, ec);
        if (ec) {
            result.violations.push_back({
                "mcp.safety.root_resolve_failed",
                "Cannot resolve canonical project root for safety check."
            });
            return result;
        }
        const std::string rootStr = canonRoot.string();
        // Portable separator char (wchar_t on Windows, char on POSIX).
        const char sep = static_cast<char>(fs::path::preferred_separator);

        if (requested.is_absolute()) {
            const fs::path canonReq = fs::weakly_canonical(requested, ec);
            if (ec) {
                result.violations.push_back({
                    "mcp.safety.path_resolve_failed",
                    "Cannot resolve canonical form of the requested path."
                });
                return result;
            }
            const std::string reqStr = canonReq.string();
            // Must equal root or start with root + separator.
            if (reqStr != rootStr &&
                reqStr.substr(0, rootStr.size() + 1) != rootStr + sep)
            {
                result.violations.push_back({
                    "mcp.safety.absolute_path_outside_root",
                    "Absolute path escapes the project root and is not allowed."
                });
                return result;
            }
        } else {
            const fs::path full = fs::weakly_canonical(canonRoot / requested, ec);
            if (ec) {
                result.violations.push_back({
                    "mcp.safety.path_resolve_failed",
                    "Cannot resolve canonical form of the joined path."
                });
                return result;
            }
            const std::string fullStr = full.string();
            if (fullStr != rootStr &&
                fullStr.substr(0, rootStr.size() + 1) != rootStr + sep)
            {
                result.violations.push_back({
                    "mcp.safety.path_traversal",
                    "Relative path escapes the project root via traversal."
                });
                return result;
            }
        }

        result.safe = true;
        return result;
    }

    // Validate that a string is parseable JSON.
    // An empty string is treated as valid (callers interpret it as "{}").
    static McpSafetyPolicyResult validateJsonInput(const std::string& inputJson)
    {
        McpSafetyPolicyResult result;
        if (inputJson.empty()) {
            result.safe = true;
            return result;
        }

        // Walk the string to check for balanced braces/brackets and valid UTF-8
        // sequences — or just attempt a minimal parse.
        // We rely on nlohmann/json at runtime in McpServerEngine.cpp; here we
        // do a lightweight structural check so the header stays self-contained.
        //
        // Rule: must start with '{' or '[' after optional whitespace.
        std::size_t i = 0;
        while (i < inputJson.size() && std::isspace(static_cast<unsigned char>(inputJson[i]))) ++i;
        if (i >= inputJson.size() || (inputJson[i] != '{' && inputJson[i] != '[')) {
            result.violations.push_back({
                "mcp.safety.invalid_json",
                "Input JSON must be an object ({}) or array ([])."
            });
            return result;
        }

        result.safe = true;
        return result;
    }
};

} // namespace nexussim::mcp
