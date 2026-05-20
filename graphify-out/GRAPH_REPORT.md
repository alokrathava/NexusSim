# Graph Report - daemon  (2026-05-19)

## Corpus Check
- 86 files · ~139,233 words
- Verdict: corpus is large enough that graph structure adds value.

## Summary
- 967 nodes · 3528 edges · 44 communities detected
- Extraction: 58% EXTRACTED · 42% INFERRED · 0% AMBIGUOUS · INFERRED: 1472 edges (avg confidence: 0.8)
- Token cost: 0 input · 0 output

## Community Hubs (Navigation)
- [[_COMMUNITY_Daemon Third Party Nlohmann Json Hpp|Daemon Third Party Nlohmann Json Hpp]]
- [[_COMMUNITY_Json End|Json End]]
- [[_COMMUNITY_Json Empty|Json Empty]]
- [[_COMMUNITY_Json String|Json String]]
- [[_COMMUNITY_Json Count|Json Count]]
- [[_COMMUNITY_Simulationruntime Loadproject|Simulationruntime Loadproject]]
- [[_COMMUNITY_Daemon Tests Engine Api Tests Cpp|Daemon Tests Engine Api Tests Cpp]]
- [[_COMMUNITY_Main Nexussimdaemonmain|Main Nexussimdaemonmain]]
- [[_COMMUNITY_Daemon Src Simulation Simulationruntime|Daemon Src Simulation Simulationruntime ]]
- [[_COMMUNITY_Importexportengine Exportprojectarchive|Importexportengine Exportprojectarchive]]
- [[_COMMUNITY_Daemon Src Firmware Firmwareengine Cpp|Daemon Src Firmware Firmwareengine Cpp]]
- [[_COMMUNITY_Json Find|Json Find]]
- [[_COMMUNITY_Daemon Tests Network Engine Tests Cpp|Daemon Tests Network Engine Tests Cpp]]
- [[_COMMUNITY_Daemon Tests Plugin Engine Tests Cpp|Daemon Tests Plugin Engine Tests Cpp]]
- [[_COMMUNITY_Powergraph Load|Powergraph Load]]
- [[_COMMUNITY_Daemon Include Nexussim Simulation Simul|Daemon Include Nexussim Simulation Simul]]
- [[_COMMUNITY_Daemon Src Inference Codehardwareinferen|Daemon Src Inference Codehardwareinferen]]
- [[_COMMUNITY_Daemon Src Power Poweranalyzer Cpp|Daemon Src Power Poweranalyzer Cpp]]
- [[_COMMUNITY_Daemon Src Simulation Simulationruntimee|Daemon Src Simulation Simulationruntimee]]
- [[_COMMUNITY_Daemon Src Thermal Thermalcoolingengine|Daemon Src Thermal Thermalcoolingengine ]]
- [[_COMMUNITY_Result Result|Result Result]]
- [[_COMMUNITY_Daemon Include Nexussim Firmware Firmwar|Daemon Include Nexussim Firmware Firmwar]]
- [[_COMMUNITY_Importexportengine Importexportengine|Importexportengine Importexportengine]]
- [[_COMMUNITY_Mcpserverengine Mcpserverengine|Mcpserverengine Mcpserverengine]]
- [[_COMMUNITY_Networkengine Networkengine|Networkengine Networkengine]]
- [[_COMMUNITY_Pluginengine Pluginengine|Pluginengine Pluginengine]]
- [[_COMMUNITY_Daemon Include Nexussim Electrical Elect|Daemon Include Nexussim Electrical Elect]]
- [[_COMMUNITY_Daemon Include Nexussim Electrical Elect|Daemon Include Nexussim Electrical Elect]]
- [[_COMMUNITY_Daemon Include Nexussim Electrical Schem|Daemon Include Nexussim Electrical Schem]]
- [[_COMMUNITY_Daemon Include Nexussim Plugin Plugintyp|Daemon Include Nexussim Plugin Plugintyp]]
- [[_COMMUNITY_Daemon Include Nexussim Power Poweranaly|Daemon Include Nexussim Power Poweranaly]]
- [[_COMMUNITY_Daemon Include Nexussim Power Powergraph|Daemon Include Nexussim Power Powergraph]]
- [[_COMMUNITY_Daemon Include Nexussim Power Powervalid|Daemon Include Nexussim Power Powervalid]]
- [[_COMMUNITY_Daemon Smoke Test Main|Daemon Smoke Test Main]]
- [[_COMMUNITY_Daemon Include Nexussim Version Hpp|Daemon Include Nexussim Version Hpp]]
- [[_COMMUNITY_Daemon Include Nexussim Core Enginestatu|Daemon Include Nexussim Core Enginestatu]]
- [[_COMMUNITY_Daemon Include Nexussim Diagnostics Diag|Daemon Include Nexussim Diagnostics Diag]]
- [[_COMMUNITY_Daemon Include Nexussim Electrical Elect|Daemon Include Nexussim Electrical Elect]]
- [[_COMMUNITY_Daemon Include Nexussim Importexport Imp|Daemon Include Nexussim Importexport Imp]]
- [[_COMMUNITY_Daemon Include Nexussim Mcp Mcpsafetypol|Daemon Include Nexussim Mcp Mcpsafetypol]]
- [[_COMMUNITY_Daemon Include Nexussim Mcp Mcptypes Hpp|Daemon Include Nexussim Mcp Mcptypes Hpp]]
- [[_COMMUNITY_Daemon Include Nexussim Power Powertypes|Daemon Include Nexussim Power Powertypes]]
- [[_COMMUNITY_Cpp Daemon|Cpp Daemon]]
- [[_COMMUNITY_Validatealltests Testphysicallayoutretur|Validatealltests Testphysicallayoutretur]]

## God Nodes (most connected - your core abstractions)
1. `empty()` - 158 edges
2. `loadProject()` - 118 edges
3. `end()` - 118 edges
4. `push_back()` - 117 edges
5. `begin()` - 112 edges
6. `size()` - 107 edges
7. `string()` - 87 edges
8. `validate()` - 53 edges
9. `value()` - 48 edges
10. `find()` - 47 edges

## Surprising Connections (you probably didn't know these)
- `parseRuntimeJson()` --calls--> `simulationModelFromString()`  [INFERRED]
  daemon\src\simulation\SimulationRuntime.cpp → daemon\include\nexussim\simulation\RuntimeTypes.hpp
- `cmdFirmwareTargets()` --calls--> `listTargets()`  [INFERRED]
  daemon\src\main.cpp → daemon\src\firmware\FirmwareEngine.cpp
- `count()` --calls--> `size()`  [INFERRED]
  daemon\src\diagnostics\DiagnosticsEngine.cpp → daemon\third_party\nlohmann\json.hpp
- `addComponent()` --calls--> `addNode()`  [INFERRED]
  daemon\src\electrical\ElectricalEngine.cpp → daemon\src\network\NetworkEngine.cpp
- `save()` --calls--> `empty()`  [INFERRED]
  daemon\src\electrical\ElectricalEngine.cpp → daemon\third_party\nlohmann\json.hpp

## Hyperedges (group relationships)
- **validate-all Aggregation Pipeline** — diagnosticconverters_toCanonical, main_cmdValidateAll, cmakelists_DiagnosticsEngine_src [INFERRED 0.95]
- **nexussim_engine_core Static Library** — cmakelists_nexussim_engine_core, cmakelists_nexussim_daemon, cmakelists_validate_all_tests_target [EXTRACTED 1.00]
- **Per-Engine Converter Test Coverage** — validatealltests_testElectricalConverter, validatealltests_testPowerConverter, validatealltests_testFirmwareConverter [EXTRACTED 1.00]

## Communities

### Community 0 - "Daemon Third Party Nlohmann Json Hpp"
Cohesion: 0.03
Nodes (134): ComponentRegistryEngine(), loadFromDirectory(), loadProjectComponents(), makeDiag(), name(), parseAndValidate(), parseDefinition(), parseElectrical() (+126 more)

### Community 1 - "Json End"
Cohesion: 0.06
Nodes (101): TempGuard(), byCategory(), bySeverity(), clearByRule(), clearBySource(), countBySeverity(), report(), main() (+93 more)

### Community 2 - "Json Empty"
Cohesion: 0.08
Nodes (65): fileExists(), main(), pass(), scaffoldFirmware(), scaffoldProject(), scaffoldRuntime(), TempGuard(), testE2E_CreateRobotProject_ValidateAllEngines() (+57 more)

### Community 3 - "Json String"
Cohesion: 0.12
Nodes (59): testProjectEngineDefaultManifestIsValid(), testProjectEngineEnsureWorkspaceDirs(), testProjectEngineValidationRejectsBadId(), testProjectEngineValidationRejectsBadSchema(), testProjectEngineValidationRejectsEmptyName(), string(), value(), cmdCreateProject() (+51 more)

### Community 4 - "Json Count"
Cohesion: 0.1
Nodes (48): toCanonical(), toSeverity(), main(), pass(), testAddDiagnosticsMultiple(), testClearBySourceRemovesOnly(), testContentDeduplication(), testFatalSeverityBlocksSimulation() (+40 more)

### Community 5 - "Simulationruntime Loadproject"
Cohesion: 0.12
Nodes (51): listAllComponents(), size(), cmdAnalyzePower(), cmdBuildFirmware(), cmdClearDiagnostics(), cmdDetectFirmware(), cmdDiagnostics(), cmdDiagnosticsSummary() (+43 more)

### Community 6 - "Daemon Tests Engine Api Tests Cpp"
Cohesion: 0.07
Nodes (45): checkLogicVoltageMismatch(), ElectricalPowerEngine(), linearRegulatorLoss(), name(), power(), setNodeElectrical(), status(), validate() (+37 more)

### Community 7 - "Main Nexussimdaemonmain"
Cohesion: 0.05
Nodes (52): DiagnosticsEngine (source), ElectricalEngine (source), FirmwareEngine (source), HardwareGraphEngine (source), ImportExportEngine (source), McpServerEngine (source), NetworkEngine (source), PhysicalLayoutEngine (source) (+44 more)

### Community 8 - "Daemon Src Simulation Simulationruntime "
Cohesion: 0.14
Nodes (38): runtimeStateToString(), simulationModelFromString(), main(), makeMinimalProject(), makeRuntimeJson(), pass(), testButtonInjectionUpdatesState(), testGpioHighPropagatesThroughNet() (+30 more)

### Community 9 - "Importexportengine Exportprojectarchive"
Cohesion: 0.1
Nodes (39): main(), testDiagnostic(), testEngineError(), testEngineStatus(), testResult(), diagnosticCategoryToString(), diagnosticSeverityToString(), save() (+31 more)

### Community 10 - "Daemon Src Firmware Firmwareengine Cpp"
Cohesion: 0.12
Nodes (39): jsonPath(), main(), makeMinimalProject(), makeRuntimeWithTarget(), pass(), testArtifactPathSafety(), testBuildCommandNoUnsafeConcat(), testDetectArduinoSketch() (+31 more)

### Community 11 - "Json Find"
Cohesion: 0.16
Nodes (38): main(), tempDir(), testBuiltInsUnaffectedByProjectLoad(), testComponentLookupById(), testDuplicateIdDetection(), testInvalidSchemaMalformedJson(), testLoadBuiltInRegistry(), testLoadProjectLocalRegistry() (+30 more)

### Community 12 - "Daemon Tests Network Engine Tests Cpp"
Cohesion: 0.19
Nodes (34): hasDiag(), hasDiagCode(), main(), makeMinimalProject(), makeNode(), makeWifiNetwork(), pass(), testAddClientNode() (+26 more)

### Community 13 - "Daemon Tests Plugin Engine Tests Cpp"
Cohesion: 0.19
Nodes (30): hasDiagCode(), main(), makeMinimalProject(), pass(), testCollectComponentContribution(), testDetectDuplicatePluginId(), testDetectIncompatibleVersion(), testDetectInvalidManifestJson() (+22 more)

### Community 14 - "Powergraph Load"
Cohesion: 0.17
Nodes (16): analyze(), generateReport(), loadProject(), name(), powerDiagnosticSeverityToString(), PowerEngine(), status(), validate() (+8 more)

### Community 15 - "Daemon Include Nexussim Simulation Simul"
Cohesion: 0.33
Nodes (4): ComponentRegistryEngine, ElectricalEngine, FirmwareEngine, SimulationRuntime

### Community 16 - "Daemon Src Inference Codehardwareinferen"
Cohesion: 0.5
Nodes (3): CodeHardwareInferenceEngine(), name(), status()

### Community 17 - "Daemon Src Power Poweranalyzer Cpp"
Cohesion: 0.7
Nodes (4): analyze(), estimateRuntime(), sumPeakCurrent(), sumTypicalCurrent()

### Community 18 - "Daemon Src Simulation Simulationruntimee"
Cohesion: 0.4
Nodes (1): SimulationRuntimeEngine()

### Community 19 - "Daemon Src Thermal Thermalcoolingengine "
Cohesion: 0.5
Nodes (3): name(), status(), ThermalCoolingEngine()

### Community 20 - "Result Result"
Cohesion: 0.67
Nodes (1): Result

### Community 21 - "Daemon Include Nexussim Firmware Firmwar"
Cohesion: 0.67
Nodes (0): 

### Community 22 - "Importexportengine Importexportengine"
Cohesion: 0.67
Nodes (1): ImportExportEngine

### Community 23 - "Mcpserverengine Mcpserverengine"
Cohesion: 0.67
Nodes (1): McpServerEngine

### Community 24 - "Networkengine Networkengine"
Cohesion: 0.67
Nodes (1): NetworkEngine

### Community 25 - "Pluginengine Pluginengine"
Cohesion: 0.67
Nodes (1): PluginEngine

### Community 26 - "Daemon Include Nexussim Electrical Elect"
Cohesion: 1.0
Nodes (1): ElectricalGraph

### Community 27 - "Daemon Include Nexussim Electrical Elect"
Cohesion: 1.0
Nodes (1): ElectricalValidator

### Community 28 - "Daemon Include Nexussim Electrical Schem"
Cohesion: 1.0
Nodes (1): SchematicStore

### Community 29 - "Daemon Include Nexussim Plugin Plugintyp"
Cohesion: 1.0
Nodes (0): 

### Community 30 - "Daemon Include Nexussim Power Poweranaly"
Cohesion: 1.0
Nodes (1): PowerAnalyzer

### Community 31 - "Daemon Include Nexussim Power Powergraph"
Cohesion: 1.0
Nodes (1): PowerGraph

### Community 32 - "Daemon Include Nexussim Power Powervalid"
Cohesion: 1.0
Nodes (1): PowerValidator

### Community 33 - "Daemon Smoke Test Main"
Cohesion: 1.0
Nodes (0): 

### Community 34 - "Daemon Include Nexussim Version Hpp"
Cohesion: 1.0
Nodes (0): 

### Community 35 - "Daemon Include Nexussim Core Enginestatu"
Cohesion: 1.0
Nodes (0): 

### Community 36 - "Daemon Include Nexussim Diagnostics Diag"
Cohesion: 1.0
Nodes (0): 

### Community 37 - "Daemon Include Nexussim Electrical Elect"
Cohesion: 1.0
Nodes (0): 

### Community 38 - "Daemon Include Nexussim Importexport Imp"
Cohesion: 1.0
Nodes (0): 

### Community 39 - "Daemon Include Nexussim Mcp Mcpsafetypol"
Cohesion: 1.0
Nodes (0): 

### Community 40 - "Daemon Include Nexussim Mcp Mcptypes Hpp"
Cohesion: 1.0
Nodes (0): 

### Community 41 - "Daemon Include Nexussim Power Powertypes"
Cohesion: 1.0
Nodes (0): 

### Community 42 - "Cpp Daemon"
Cohesion: 1.0
Nodes (1): C++ Simulation Daemon (nexussim_daemon)

### Community 43 - "Validatealltests Testphysicallayoutretur"
Cohesion: 1.0
Nodes (1): testPhysicalLayoutReturnsCanonical

## Knowledge Gaps
- **45 isolated node(s):** `ElectricalGraph`, `ElectricalValidator`, `SchematicStore`, `PowerAnalyzer`, `PowerGraph` (+40 more)
  These have ≤1 connection - possible missing edges or undocumented components.
- **Thin community `Daemon Include Nexussim Electrical Elect`** (2 nodes): `ElectricalGraph.hpp`, `ElectricalGraph`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Daemon Include Nexussim Electrical Elect`** (2 nodes): `ElectricalValidator.hpp`, `ElectricalValidator`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Daemon Include Nexussim Electrical Schem`** (2 nodes): `SchematicStore.hpp`, `SchematicStore`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Daemon Include Nexussim Plugin Plugintyp`** (2 nodes): `PluginTypes.hpp`, `pluginDiagSeverityToString()`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Daemon Include Nexussim Power Poweranaly`** (2 nodes): `PowerAnalyzer.hpp`, `PowerAnalyzer`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Daemon Include Nexussim Power Powergraph`** (2 nodes): `PowerGraph.hpp`, `PowerGraph`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Daemon Include Nexussim Power Powervalid`** (2 nodes): `PowerValidator.hpp`, `PowerValidator`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Daemon Smoke Test Main`** (2 nodes): `main()`, `daemon_smoke_test.cpp`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Daemon Include Nexussim Version Hpp`** (1 nodes): `version.hpp`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Daemon Include Nexussim Core Enginestatu`** (1 nodes): `EngineStatus.hpp`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Daemon Include Nexussim Diagnostics Diag`** (1 nodes): `Diagnostic.hpp`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Daemon Include Nexussim Electrical Elect`** (1 nodes): `ElectricalTypes.hpp`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Daemon Include Nexussim Importexport Imp`** (1 nodes): `ImportExportTypes.hpp`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Daemon Include Nexussim Mcp Mcpsafetypol`** (1 nodes): `McpSafetyPolicy.hpp`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Daemon Include Nexussim Mcp Mcptypes Hpp`** (1 nodes): `McpTypes.hpp`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Daemon Include Nexussim Power Powertypes`** (1 nodes): `PowerTypes.hpp`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Cpp Daemon`** (1 nodes): `C++ Simulation Daemon (nexussim_daemon)`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.
- **Thin community `Validatealltests Testphysicallayoutretur`** (1 nodes): `testPhysicalLayoutReturnsCanonical`
  Too small to be a meaningful cluster - may be noise or needs more connections extracted.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `empty()` connect `Json Empty` to `Daemon Third Party Nlohmann Json Hpp`, `Json End`, `Json String`, `Json Count`, `Simulationruntime Loadproject`, `Daemon Tests Engine Api Tests Cpp`, `Daemon Src Simulation Simulationruntime `, `Importexportengine Exportprojectarchive`, `Daemon Src Firmware Firmwareengine Cpp`, `Json Find`, `Daemon Tests Network Engine Tests Cpp`, `Daemon Tests Plugin Engine Tests Cpp`, `Powergraph Load`?**
  _High betweenness centrality (0.171) - this node is a cross-community bridge._
- **Why does `push_back()` connect `Daemon Third Party Nlohmann Json Hpp` to `Json End`, `Json Empty`, `Json String`, `Json Count`, `Simulationruntime Loadproject`, `Daemon Tests Engine Api Tests Cpp`, `Daemon Src Simulation Simulationruntime `, `Importexportengine Exportprojectarchive`, `Daemon Src Firmware Firmwareengine Cpp`, `Json Find`, `Daemon Tests Network Engine Tests Cpp`, `Daemon Tests Plugin Engine Tests Cpp`, `Powergraph Load`?**
  _High betweenness centrality (0.093) - this node is a cross-community bridge._
- **Why does `size()` connect `Simulationruntime Loadproject` to `Daemon Third Party Nlohmann Json Hpp`, `Json End`, `Json Empty`, `Json String`, `Json Count`, `Daemon Tests Engine Api Tests Cpp`, `Daemon Src Simulation Simulationruntime `, `Daemon Src Firmware Firmwareengine Cpp`, `Json Find`, `Daemon Tests Network Engine Tests Cpp`, `Daemon Tests Plugin Engine Tests Cpp`?**
  _High betweenness centrality (0.084) - this node is a cross-community bridge._
- **Are the 148 inferred relationships involving `empty()` (e.g. with `toCanonical()` and `printJsonResult()`) actually correct?**
  _`empty()` has 148 INFERRED edges - model-reasoned connections that need verification._
- **Are the 115 inferred relationships involving `loadProject()` (e.g. with `cmdValidateElectrical()` and `cmdListElectricalComponents()`) actually correct?**
  _`loadProject()` has 115 INFERRED edges - model-reasoned connections that need verification._
- **Are the 96 inferred relationships involving `end()` (e.g. with `addDiagnostic()` and `add()`) actually correct?**
  _`end()` has 96 INFERRED edges - model-reasoned connections that need verification._
- **Are the 95 inferred relationships involving `push_back()` (e.g. with `toCanonical()` and `cmdValidateProject()`) actually correct?**
  _`push_back()` has 95 INFERRED edges - model-reasoned connections that need verification._