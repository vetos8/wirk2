import { readFile, readdir, mkdir, writeFile } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildGbaC } from 'romdev-platform-gba';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const srcDir = path.join(root, 'src');
const outDir = path.join(root, 'dist');
const sources = {};
const headers = {};

for (const name of await readdir(srcDir)) {
  const file = path.join(srcDir, name);
  if (name.endsWith('.c')) sources[name] = await readFile(file, 'utf8');
  if (name.endsWith('.h')) headers[name] = await readFile(file, 'utf8');
}

if (!sources['main.c']) throw new Error('src/main.c is missing');

const result = await buildGbaC({
  sources,
  headers,
  runtime: 'libtonc',
  cc1Options: [
    '-O2',
    '-mthumb',
    '-mthumb-interwork',
    '-ffunction-sections',
    '-fdata-sections',
    '-Wall',
    '-Wextra',
    '-Wno-unused-parameter',
  ],
});

if (!result.ok || !result.binary) {
  console.error(result.log || 'GBA build failed');
  process.exit(1);
}

await mkdir(outDir, { recursive: true });
const output = path.join(outDir, 'cats-vs-dogs.gba');
await writeFile(output, result.binary);
if (result.symbols) await writeFile(path.join(outDir, 'cats-vs-dogs.map'), result.symbols);
console.log(`Built ${path.relative(root, output)} (${result.binary.length} bytes)`);
if (result.log?.includes('warning:')) console.log(result.log);
