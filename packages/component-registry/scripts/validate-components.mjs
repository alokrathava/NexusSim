#!/usr/bin/env node

/**
 * Validate all component JSON files against component schema.
 *
 * This script:
 * 1. Discovers all component JSON files
 * 2. Validates required fields manually
 * 3. Reports errors and exits non-zero if invalid
 */

import fs from 'fs';
import path from 'path';
import { fileURLToPath } from 'url';

const __filename = fileURLToPath(import.meta.url);
const __dirname = path.dirname(__filename);
const COMPONENTS_DIR = path.join(__dirname, '..', 'components');

const REQUIRED_FIELDS = ['id', 'name', 'category', 'simulationLevel', 'pins', 'electrical', 'physical', 'validation'];

function validateComponent(filePath, data) {
  const errors = [];

  for (const field of REQUIRED_FIELDS) {
    if (!(field in data)) {
      errors.push(`Missing required field: ${field}`);
    }
  }

  if (typeof data.id !== 'string' || !data.id) {
    errors.push('Field "id" must be a non-empty string');
  }

  if (typeof data.name !== 'string' || !data.name) {
    errors.push('Field "name" must be a non-empty string');
  }

  if (typeof data.category !== 'string' || !data.category) {
    errors.push('Field "category" must be a non-empty string');
  }

  if (typeof data.pins !== 'object' || !Array.isArray(data.pins)) {
    errors.push('Field "pins" must be an array');
  }

  if (typeof data.validation !== 'object' || !data.validation) {
    errors.push('Field "validation" must be an object');
  }

  if (data.validation && !['official', 'community', 'experimental'].includes(data.validation.status)) {
    errors.push('Field "validation.status" must be one of: official, community, experimental');
  }

  return errors;
}

function discoverComponents(dir) {
  const components = [];
  if (!fs.existsSync(dir)) {
    return components;
  }

  function walk(currentPath) {
    const entries = fs.readdirSync(currentPath);
    for (const entry of entries) {
      const fullPath = path.join(currentPath, entry);
      const stat = fs.statSync(fullPath);

      if (stat.isDirectory()) {
        walk(fullPath);
      } else if (entry.endsWith('.json') && !entry.endsWith('.schema.json')) {
        components.push(fullPath);
      }
    }
  }

  walk(dir);
  return components;
}

function main() {
  const componentFiles = discoverComponents(COMPONENTS_DIR);

  if (componentFiles.length === 0) {
    console.log('ℹ️  No component files found to validate.');
    return 0;
  }

  let totalErrors = 0;
  let validCount = 0;

  for (const filePath of componentFiles) {
    try {
      const content = fs.readFileSync(filePath, 'utf-8');
      const data = JSON.parse(content);

      const errors = validateComponent(filePath, data);

      if (errors.length > 0) {
        console.error(`❌ ${filePath}`);
        for (const error of errors) {
          console.error(`   - ${error}`);
        }
        totalErrors += errors.length;
      } else {
        console.log(`✓ ${filePath}`);
        validCount++;
      }
    } catch (error) {
      console.error(`❌ ${filePath}`);
      console.error(`   - ${error.message}`);
      totalErrors++;
    }
  }

  console.log(`\nComponent validation complete: ${validCount} valid, ${totalErrors} errors`);

  return totalErrors > 0 ? 1 : 0;
}

process.exit(main());
