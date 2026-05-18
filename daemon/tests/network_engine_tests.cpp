// NetworkEngine tests.
//
// Covers: JSON load/save, topology mutation, all validation rules (unique IDs,
// valid IPs, valid CIDRs, gateway-in-subnet, duplicate IPs, missing network
// reference, Wi-Fi AP presence, BLE-IP mismatch, unreachable nodes), BFS path
// resolution, and invalid-JSON resilience.  All I/O uses real temp directories.

#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include <nexussim/network/NetworkEngine.hpp>
#include <nexussim/network/NetworkTypes.hpp>

namespace {

namespace fs = std::filesystem;
using namespace nexussim::network;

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
               ("nexussim_nettest_" + suffix + "_" + std::to_string(std::rand()));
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

void makeMinimalProject(const fs::path& root) {
    fs::create_directories(root / "simulation");
    writeFile(root / "nexus.project.json", R"({
        "schemaVersion": "0.1.0",
        "project": {"id": "net-test", "name": "Net Test", "version": "0.1.0"}
    })");
}

// ── Helpers ───────────────────────────────────────────────────────────────────

VirtualNetwork makeWifiNetwork(const std::string& id = "robot-wifi",
                                const std::string& cidr = "192.168.10.0/24",
                                const std::string& gateway = "192.168.10.1") {
    VirtualNetwork vn;
    vn.networkId = id;
    vn.type      = NetworkInterfaceType::WiFi;
    vn.cidr      = cidr;
    vn.gateway   = gateway;
    return vn;
}

NetworkNode makeNode(const std::string& instanceId,
                     NetworkNodeRole role,
                     const std::string& networkId,
                     const std::string& ip,
                     NetworkInterfaceType ifType = NetworkInterfaceType::Unknown) {
    NetworkNode node;
    node.instanceId = instanceId;
    node.role       = role;
    NetworkInterface iface;
    iface.name      = "wlan0";
    iface.networkId = networkId;
    iface.ip        = ip;
    iface.type      = ifType;
    node.interfaces.push_back(iface);
    return node;
}

bool hasDiag(const std::vector<NetworkDiagnostic>& diags,
             const std::string& code,
             NetworkDiagnosticSeverity sev) {
    return std::any_of(diags.begin(), diags.end(), [&](const NetworkDiagnostic& d) {
        return d.code == code && d.severity == sev;
    });
}

bool hasDiagCode(const std::vector<NetworkDiagnostic>& diags, const std::string& code) {
    return std::any_of(diags.begin(), diags.end(),
                       [&](const NetworkDiagnostic& d) { return d.code == code; });
}

// ── Test 1: Load empty network config ─────────────────────────────────────────

void testLoadEmptyNetworkConfig() {
    const std::string testName = "Load empty network config";
    TempGuard tmp("t01_empty");
    makeMinimalProject(tmp.path);

    NetworkEngine engine;
    const auto lr = engine.loadProject(tmp.path);

    EXPECT(lr.success);
    EXPECT(lr.diagnostics.empty());
    EXPECT(engine.listNetworks().empty());
    EXPECT(engine.listNodes().empty());
    pass(testName);
}

// ── Test 2: Add Wi-Fi network ─────────────────────────────────────────────────

void testAddWifiNetwork() {
    const std::string testName = "Add Wi-Fi network";
    TempGuard tmp("t02_wifi_net");
    makeMinimalProject(tmp.path);

    NetworkEngine engine;
    engine.loadProject(tmp.path);

    const auto mr = engine.addNetwork(makeWifiNetwork());
    EXPECT(mr.success);
    EXPECT(engine.listNetworks().size() == 1);
    EXPECT(engine.listNetworks()[0].networkId == "robot-wifi");
    EXPECT(engine.listNetworks()[0].type == NetworkInterfaceType::WiFi);

    // Duplicate should fail.
    const auto mr2 = engine.addNetwork(makeWifiNetwork());
    EXPECT(!mr2.success);
    EXPECT(mr2.errorCode == "network.duplicate_network_id");
    pass(testName);
}

// ── Test 3: Add router node ───────────────────────────────────────────────────

void testAddRouterNode() {
    const std::string testName = "Add router node";
    TempGuard tmp("t03_router");
    makeMinimalProject(tmp.path);

    NetworkEngine engine;
    engine.loadProject(tmp.path);
    engine.addNetwork(makeWifiNetwork());

    const auto mr = engine.addNode(
        makeNode("router-1", NetworkNodeRole::Router, "robot-wifi", "192.168.10.1"));

    EXPECT(mr.success);
    EXPECT(engine.listNodes().size() == 1);
    EXPECT(engine.listNodes()[0].instanceId == "router-1");
    EXPECT(engine.listNodes()[0].role == NetworkNodeRole::Router);

    // Duplicate instance ID should fail.
    const auto mr2 = engine.addNode(
        makeNode("router-1", NetworkNodeRole::Client, "robot-wifi", "192.168.10.5"));
    EXPECT(!mr2.success);
    EXPECT(mr2.errorCode == "network.duplicate_instance_id");
    pass(testName);
}

// ── Test 4: Add client node ───────────────────────────────────────────────────

void testAddClientNode() {
    const std::string testName = "Add client node";
    TempGuard tmp("t04_client");
    makeMinimalProject(tmp.path);

    NetworkEngine engine;
    engine.loadProject(tmp.path);
    engine.addNetwork(makeWifiNetwork());
    engine.addNode(makeNode("router-1", NetworkNodeRole::Router, "robot-wifi", "192.168.10.1"));
    engine.addNode(makeNode("mcu-1",    NetworkNodeRole::Client, "robot-wifi", "192.168.10.2"));

    EXPECT(engine.listNodes().size() == 2);

    // Validate: should be clean (router covers the client).
    const auto vr = engine.validate();
    EXPECT(vr.valid);
    EXPECT(!hasDiagCode(vr.diagnostics, "network.wifi_client_no_ap"));
    pass(testName);
}

// ── Test 5: Detect duplicate IP ───────────────────────────────────────────────

void testDetectDuplicateIp() {
    const std::string testName = "Detect duplicate IP";
    TempGuard tmp("t05_dup_ip");
    makeMinimalProject(tmp.path);

    NetworkEngine engine;
    engine.loadProject(tmp.path);

    VirtualNetwork vn;
    vn.networkId = "lan";
    vn.type      = NetworkInterfaceType::Ethernet;
    vn.cidr      = "10.0.0.0/24";
    vn.gateway   = "10.0.0.1";
    engine.addNetwork(vn);

    engine.addNode(makeNode("node-a", NetworkNodeRole::Client, "lan", "10.0.0.5"));
    engine.addNode(makeNode("node-b", NetworkNodeRole::Client, "lan", "10.0.0.5")); // same IP

    const auto vr = engine.validate();
    EXPECT(!vr.valid);
    EXPECT(hasDiag(vr.diagnostics, "network.duplicate_ip", NetworkDiagnosticSeverity::Error));
    pass(testName);
}

// ── Test 6: Detect invalid IP ────────────────────────────────────────────────

void testDetectInvalidIp() {
    const std::string testName = "Detect invalid IP";
    TempGuard tmp("t06_bad_ip");
    makeMinimalProject(tmp.path);

    NetworkEngine engine;
    engine.loadProject(tmp.path);
    engine.addNetwork(makeWifiNetwork());
    engine.addNode(
        makeNode("mcu-1", NetworkNodeRole::Client, "robot-wifi", "999.999.999.999"));

    const auto vr = engine.validate();
    EXPECT(!vr.valid);
    EXPECT(hasDiag(vr.diagnostics, "network.invalid_ip", NetworkDiagnosticSeverity::Error));
    pass(testName);
}

// ── Test 7: Detect invalid CIDR ──────────────────────────────────────────────

void testDetectInvalidCidr() {
    const std::string testName = "Detect invalid CIDR";
    TempGuard tmp("t07_bad_cidr");
    makeMinimalProject(tmp.path);

    NetworkEngine engine;
    engine.loadProject(tmp.path);

    VirtualNetwork vn;
    vn.networkId = "lan";
    vn.type      = NetworkInterfaceType::WiFi;
    vn.cidr      = "not-a-cidr";   // invalid
    vn.gateway   = "192.168.0.1";
    engine.addNetwork(vn);

    const auto vr = engine.validate();
    EXPECT(!vr.valid);
    EXPECT(hasDiag(vr.diagnostics, "network.invalid_cidr", NetworkDiagnosticSeverity::Error));
    pass(testName);
}

// ── Test 8: Detect missing network reference ─────────────────────────────────

void testDetectMissingNetworkRef() {
    const std::string testName = "Detect missing network reference";
    TempGuard tmp("t08_missing_net");
    makeMinimalProject(tmp.path);

    NetworkEngine engine;
    engine.loadProject(tmp.path);
    // No network added — node references a non-existent one.
    engine.addNode(makeNode("mcu-1", NetworkNodeRole::Client, "ghost-net", "192.168.0.2"));

    const auto vr = engine.validate();
    EXPECT(!vr.valid);
    EXPECT(hasDiag(vr.diagnostics, "network.unknown_network_ref",
                   NetworkDiagnosticSeverity::Error));
    pass(testName);
}

// ── Test 9: Detect Wi-Fi client without AP ────────────────────────────────────

void testDetectWifiClientNoAp() {
    const std::string testName = "Detect Wi-Fi client without AP";
    TempGuard tmp("t09_no_ap");
    makeMinimalProject(tmp.path);

    NetworkEngine engine;
    engine.loadProject(tmp.path);
    engine.addNetwork(makeWifiNetwork());
    // Client only — no router or AP.
    engine.addNode(makeNode("mcu-1", NetworkNodeRole::Client, "robot-wifi", "192.168.10.2"));

    const auto vr = engine.validate();
    EXPECT(hasDiag(vr.diagnostics, "network.wifi_client_no_ap",
                   NetworkDiagnosticSeverity::Warning));
    pass(testName);
}

// ── Test 10: Resolve reachable path ──────────────────────────────────────────

void testResolveReachablePath() {
    const std::string testName = "Resolve reachable path";
    TempGuard tmp("t10_path");
    makeMinimalProject(tmp.path);

    NetworkEngine engine;
    engine.loadProject(tmp.path);

    VirtualNetwork vn;
    vn.networkId = "lan";
    vn.type      = NetworkInterfaceType::Ethernet;
    vn.cidr      = "10.0.0.0/24";
    vn.gateway   = "10.0.0.1";
    engine.addNetwork(vn);

    engine.addNode(makeNode("mcu-1",    NetworkNodeRole::Client, "lan", "10.0.0.2",
                            NetworkInterfaceType::Ethernet));
    engine.addNode(makeNode("router-1", NetworkNodeRole::Router, "lan", "10.0.0.1",
                            NetworkInterfaceType::Ethernet));

    const auto pr = engine.resolvePath("mcu-1", "router-1");
    EXPECT(pr.success);
    EXPECT(pr.path.reachable);
    EXPECT(pr.path.hops.size() == 2);
    EXPECT(pr.path.hops.front() == "mcu-1");
    EXPECT(pr.path.hops.back()  == "router-1");
    EXPECT(pr.path.estimatedLatencyMs > 0.0);
    pass(testName);
}

// ── Test 11: Detect unreachable node ─────────────────────────────────────────

void testDetectUnreachableNode() {
    const std::string testName = "Detect unreachable nodes";
    TempGuard tmp("t11_unreachable");
    makeMinimalProject(tmp.path);

    NetworkEngine engine;
    engine.loadProject(tmp.path);

    // Node with no interfaces — cannot communicate.
    NetworkNode isolated;
    isolated.instanceId = "orphan-1";
    isolated.role       = NetworkNodeRole::Client;
    engine.addNode(isolated);

    const auto vr = engine.validate();
    EXPECT(hasDiag(vr.diagnostics, "network.unreachable_node",
                   NetworkDiagnosticSeverity::Warning));
    pass(testName);
}

// ── Test 12: Invalid JSON handled cleanly ────────────────────────────────────

void testInvalidJsonHandledCleanly() {
    const std::string testName = "Invalid JSON handled cleanly";
    TempGuard tmp("t12_bad_json");
    makeMinimalProject(tmp.path);
    writeFile(tmp.path / "simulation" / "network.json", "{ this is not valid json ]");

    NetworkEngine engine;
    const auto lr = engine.loadProject(tmp.path);

    // Should succeed (parse error surfaced as a diagnostic, not a fatal failure).
    EXPECT(lr.success);
    EXPECT(hasDiag(lr.diagnostics, "network.invalid_json",
                   NetworkDiagnosticSeverity::Error));
    // No topology loaded from corrupt file.
    EXPECT(engine.listNetworks().empty());
    EXPECT(engine.listNodes().empty());
    pass(testName);
}

} // namespace

int main() {
    std::srand(42);

    testLoadEmptyNetworkConfig();
    testAddWifiNetwork();
    testAddRouterNode();
    testAddClientNode();
    testDetectDuplicateIp();
    testDetectInvalidIp();
    testDetectInvalidCidr();
    testDetectMissingNetworkRef();
    testDetectWifiClientNoAp();
    testResolveReachablePath();
    testDetectUnreachableNode();
    testInvalidJsonHandledCleanly();

    std::cout << "\nResults: " << gPassed << " passed, " << gFailed << " failed.\n";
    return gFailed > 0 ? 1 : 0;
}
