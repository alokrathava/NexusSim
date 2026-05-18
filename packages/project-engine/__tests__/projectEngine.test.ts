/**
 * Project Engine Tests
 */

import * as test from "node:test";
import * as assert from "node:assert";
import * as path from "path";
import * as fs from "fs";
import * as os from "os";
import {
  createProject,
  openProject,
  saveProject,
  resolveProjectPaths,
  validateProjectManifest,
  createDefaultProjectManifest,
  ProjectEngineError,
  sanitizeProjectName,
  type NexusProjectManifest,
  type ProjectWorkspace,
} from "../src/index";

async function createTempDir(): Promise<string> {
  return fs.promises.mkdtemp(path.join(os.tmpdir(), "nexussim-test-"));
}

async function cleanupDir(dir: string): Promise<void> {
  try {
    await fs.promises.rm(dir, { recursive: true, force: true });
  } catch {
  }
}

test("createDefaultProjectManifest creates valid manifest", () => {
  const manifest = createDefaultProjectManifest("Test Project");

  assert.strictEqual(manifest.schemaVersion, "0.1.0");
  assert.strictEqual(manifest.project.name, "Test Project");
  assert.strictEqual(manifest.project.version, "0.1.0");
  assert.strictEqual(manifest.simulation.defaultScenario, "default");
  assert.deepStrictEqual(manifest.hardwareGraph.nodes, []);
  assert.deepStrictEqual(manifest.hardwareGraph.connections, []);
  assert.deepStrictEqual(manifest.physicalLayout.zones, []);
  assert.deepStrictEqual(manifest.physicalLayout.placements, []);

  assert(manifest.project.id);
  assert(manifest.project.createdAt);
  assert(manifest.project.modifiedAt);
});

test("createDefaultProjectManifest uses custom projectId", () => {
  const manifest = createDefaultProjectManifest("Test", "custom-id");
  assert.strictEqual(manifest.project.id, "custom-id");
});

test("resolveProjectPaths returns correct paths", () => {
  const workspace = resolveProjectPaths("/my/project/path");

  assert.strictEqual(
    workspace.rootDir,
    path.normalize(path.resolve("/my/project/path"))
  );
  assert(workspace.manifestPath.endsWith("nexus.project.json"));
  assert(workspace.hardwareDir.endsWith("hardware"));
  assert(workspace.physicalDir.endsWith("physical"));
  assert(workspace.firmwareDir.endsWith("firmware"));
  assert(workspace.simulationDir.endsWith("simulation"));
  assert(workspace.componentsDir.endsWith("components"));
  assert(workspace.logsDir.endsWith("logs"));
  assert(workspace.nexussimDir.endsWith(".nexussim"));
  assert(workspace.cacheDir.endsWith("cache"));
});

test("resolveProjectPaths throws on invalid input", () => {
  assert.throws(
    () => resolveProjectPaths(""),
    (err) => {
      assert(err instanceof ProjectEngineError);
      assert.strictEqual(err.code, "INVALID_PROJECT_DIRECTORY");
      return true;
    }
  );
});

test("validateProjectManifest accepts valid manifest", () => {
  const manifest = createDefaultProjectManifest("Test Project");
  const result = validateProjectManifest(manifest);

  assert.strictEqual(result.valid, true);
  assert.strictEqual(result.problems.length, 0);
});

test("validateProjectManifest rejects non-object", () => {
  const result = validateProjectManifest("not an object");

  assert.strictEqual(result.valid, false);
  assert(result.problems.length > 0);
  assert.strictEqual(result.problems[0].path, "$");
});

test("validateProjectManifest rejects missing schemaVersion", () => {
  const manifest = createDefaultProjectManifest("Test");
  const invalid = { ...manifest, schemaVersion: "" };

  const result = validateProjectManifest(invalid);
  assert.strictEqual(result.valid, false);
  assert(result.problems.some((p) => p.path === "$.schemaVersion"));
});

test("validateProjectManifest rejects invalid semver", () => {
  const manifest = createDefaultProjectManifest("Test");
  const invalid = { ...manifest, schemaVersion: "not-semver" };

  const result = validateProjectManifest(invalid);
  assert.strictEqual(result.valid, false);
});

test("validateProjectManifest rejects invalid project id", () => {
  const manifest = createDefaultProjectManifest("Test");
  const invalid = {
    ...manifest,
    project: {
      ...manifest.project,
      id: "Invalid-ID-With-Uppercase",
    },
  };

  const result = validateProjectManifest(invalid);
  assert.strictEqual(result.valid, false);
  assert(result.problems.some((p) => p.path === "$.project.id"));
});

test("validateProjectManifest rejects empty project name", () => {
  const manifest = createDefaultProjectManifest("Test");
  const invalid = {
    ...manifest,
    project: {
      ...manifest.project,
      name: "",
    },
  };

  const result = validateProjectManifest(invalid);
  assert.strictEqual(result.valid, false);
  assert(result.problems.some((p) => p.path === "$.project.name"));
});

test("sanitizeProjectName trims and limits length", () => {
  assert.strictEqual(sanitizeProjectName("  Test  "), "Test");
  assert.strictEqual(sanitizeProjectName(""), "");

  const long = "a".repeat(250);
  const sanitized = sanitizeProjectName(long);
  assert.strictEqual(sanitized.length, 200);
});

test("createProject creates project with correct structure", async () => {
  const tempDir = await createTempDir();
  const projectDir = path.join(tempDir, "test-project");

  try {
    const { workspace, manifest } = await createProject({
      name: "Test Project",
      directory: projectDir,
    });

    assert(await fs.promises.stat(workspace.hardwareDir));
    assert(await fs.promises.stat(workspace.physicalDir));
    assert(await fs.promises.stat(workspace.firmwareDir));
    assert(await fs.promises.stat(workspace.simulationDir));
    assert(await fs.promises.stat(workspace.componentsDir));
    assert(await fs.promises.stat(workspace.logsDir));
    assert(await fs.promises.stat(workspace.cacheDir));

    assert.strictEqual(manifest.project.name, "Test Project");
    assert.deepStrictEqual(manifest.hardwareGraph.nodes, []);
    assert.deepStrictEqual(manifest.hardwareGraph.connections, []);
  } finally {
    await cleanupDir(tempDir);
  }
});

test("createProject writes nexus.project.json", async () => {
  const tempDir = await createTempDir();
  const projectDir = path.join(tempDir, "test-project");

  try {
    const { workspace } = await createProject({
      name: "Test Project",
      directory: projectDir,
    });

    const content = await fs.promises.readFile(workspace.manifestPath, "utf-8");
    const json = JSON.parse(content);

    assert.strictEqual(json.project.name, "Test Project");
    assert.strictEqual(json.schemaVersion, "0.1.0");
  } finally {
    await cleanupDir(tempDir);
  }
});

test("createProject throws if already exists and overwrite is false", async () => {
  const tempDir = await createTempDir();
  const projectDir = path.join(tempDir, "test-project");

  try {
    await createProject({
      name: "Test Project",
      directory: projectDir,
    });

    assert.throws(
      async () => {
        await createProject({
          name: "Test Project",
          directory: projectDir,
          overwrite: false,
        });
      },
      (err) => {
        assert(err instanceof ProjectEngineError);
        assert.strictEqual(err.code, "PROJECT_ALREADY_EXISTS");
        return true;
      }
    );
  } finally {
    await cleanupDir(tempDir);
  }
});

test("createProject allows overwrite if flag is true", async () => {
  const tempDir = await createTempDir();
  const projectDir = path.join(tempDir, "test-project");

  try {
    const first = await createProject({
      name: "First",
      directory: projectDir,
    });

    const second = await createProject({
      name: "Second",
      directory: projectDir,
      overwrite: true,
    });

    assert.strictEqual(second.manifest.project.name, "Second");

    const content = await fs.promises.readFile(
      second.workspace.manifestPath,
      "utf-8"
    );
    const json = JSON.parse(content);
    assert.strictEqual(json.project.name, "Second");
  } finally {
    await cleanupDir(tempDir);
  }
});

test("createProject rejects empty name", async () => {
  const tempDir = await createTempDir();

  try {
    assert.throws(
      async () => {
        await createProject({
          name: "",
          directory: path.join(tempDir, "test"),
        });
      },
      (err) => {
        assert(err instanceof ProjectEngineError);
        assert.strictEqual(err.code, "INVALID_PROJECT_NAME");
        return true;
      }
    );
  } finally {
    await cleanupDir(tempDir);
  }
});

test("openProject opens existing project", async () => {
  const tempDir = await createTempDir();
  const projectDir = path.join(tempDir, "test-project");

  try {
    const created = await createProject({
      name: "Test Project",
      directory: projectDir,
    });

    const opened = await openProject({
      directory: projectDir,
    });

    assert.strictEqual(opened.manifest.project.name, "Test Project");
    assert.strictEqual(
      opened.manifest.project.id,
      created.manifest.project.id
    );
    assert.deepStrictEqual(opened.workspace, created.workspace);
  } finally {
    await cleanupDir(tempDir);
  }
});

test("openProject throws if directory not found", async () => {
  assert.throws(
    async () => {
      await openProject({
        directory: "/nonexistent/directory/path",
      });
    },
    (err) => {
      assert(err instanceof ProjectEngineError);
      assert.strictEqual(err.code, "PROJECT_NOT_FOUND");
      return true;
    }
  );
});

test("openProject throws if manifest not found", async () => {
  const tempDir = await createTempDir();
  const projectDir = path.join(tempDir, "test-project");

  try {
    await fs.promises.mkdir(projectDir, { recursive: true });

    assert.throws(
      async () => {
        await openProject({
          directory: projectDir,
        });
      },
      (err) => {
        assert(err instanceof ProjectEngineError);
        assert.strictEqual(err.code, "MANIFEST_NOT_FOUND");
        return true;
      }
    );
  } finally {
    await cleanupDir(tempDir);
  }
});

test("openProject throws if manifest is invalid", async () => {
  const tempDir = await createTempDir();
  const projectDir = path.join(tempDir, "test-project");
  const manifestPath = path.join(projectDir, "nexus.project.json");

  try {
    await fs.promises.mkdir(projectDir, { recursive: true });
    await fs.promises.writeFile(manifestPath, '{"invalid": "data"}');

    assert.throws(
      async () => {
        await openProject({
          directory: projectDir,
        });
      },
      (err) => {
        assert(err instanceof ProjectEngineError);
        assert.strictEqual(err.code, "MANIFEST_VALIDATION_FAILED");
        return true;
      }
    );
  } finally {
    await cleanupDir(tempDir);
  }
});

test("saveProject updates modifiedAt timestamp", async () => {
  const tempDir = await createTempDir();
  const projectDir = path.join(tempDir, "test-project");

  try {
    const { manifest } = await createProject({
      name: "Test Project",
      directory: projectDir,
    });

    const originalTime = manifest.project.modifiedAt;

    await new Promise((resolve) => setTimeout(resolve, 10));

    await saveProject({
      directory: projectDir,
      manifest,
    });

    const reopened = await openProject({
      directory: projectDir,
    });

    assert(reopened.manifest.project.modifiedAt > originalTime);
  } finally {
    await cleanupDir(tempDir);
  }
});

test("saveProject throws on invalid manifest", async () => {
  const tempDir = await createTempDir();
  const projectDir = path.join(tempDir, "test-project");

  try {
    const { manifest } = await createProject({
      name: "Test Project",
      directory: projectDir,
    });

    const invalid = {
      ...manifest,
      schemaVersion: "",
    };

    assert.throws(
      async () => {
        await saveProject({
          directory: projectDir,
          manifest: invalid as NexusProjectManifest,
        });
      },
      (err) => {
        assert(err instanceof ProjectEngineError);
        assert.strictEqual(err.code, "MANIFEST_VALIDATION_FAILED");
        return true;
      }
    );
  } finally {
    await cleanupDir(tempDir);
  }
});

test("JSON output is pretty formatted with 2-space indent", async () => {
  const tempDir = await createTempDir();
  const projectDir = path.join(tempDir, "test-project");

  try {
    const { workspace } = await createProject({
      name: "Test Project",
      directory: projectDir,
    });

    const content = await fs.promises.readFile(workspace.manifestPath, "utf-8");

    assert(content.includes("  "));
    assert(content.includes("\n"));
    assert(!content.includes('"schemaVersion":"0.1.0"'));
  } finally {
    await cleanupDir(tempDir);
  }
});

test("manifest file can be read back and parsed", async () => {
  const tempDir = await createTempDir();
  const projectDir = path.join(tempDir, "test-project");

  try {
    const { workspace, manifest } = await createProject({
      name: "Test Project",
      directory: projectDir,
    });

    const content = await fs.promises.readFile(workspace.manifestPath, "utf-8");
    const parsed = JSON.parse(content);

    assert.deepStrictEqual(parsed, manifest);
  } finally {
    await cleanupDir(tempDir);
  }
});
