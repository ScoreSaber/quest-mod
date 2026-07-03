#!/usr/bin/env bun

// generates the c++ codecs for the ludus live protocol from the platform repo
// protos (scoresaber/live/v1/*.proto). mirrors the pc mod's protobuf-net
// generated layer (src/Features/Live/Protocol/Generated/*.cs): one hpp/cpp
// pair per proto file, pascalcase members, proto3 presence semantics
// (defaults skipped on encode, unknown fields skipped on decode), oneofs as
// std::variant with a field-number case enum.
//
// supported proto subset (all the live protos need): scalar fields, enums,
// singular/repeated messages, repeated strings, packed repeated varints,
// proto3 `optional` scalars, one oneof per message. no maps, no nesting.
//
// usage: bun tools/proto/generate-live-proto.mjs --proto-dir <dir>

import { mkdir, readFile, readdir, writeFile } from "node:fs/promises";
import path from "node:path";

const SCALARS = new Map([
  ["string", { cpp: "std::string", wire: "string" }],
  ["bytes", { cpp: "std::vector<uint8_t>", wire: "bytes" }],
  ["bool", { cpp: "bool", wire: "varint" }],
  ["uint32", { cpp: "uint32_t", wire: "varint" }],
  ["uint64", { cpp: "uint64_t", wire: "varint" }],
  ["int32", { cpp: "int32_t", wire: "varint" }],
  ["int64", { cpp: "int64_t", wire: "varint" }],
  ["float", { cpp: "float", wire: "fixed32" }],
  ["double", { cpp: "double", wire: "fixed64" }],
]);

const options = parseOptions(process.argv.slice(2));
const protoDir = options["proto-dir"];
if (!protoDir) {
  throw new Error("--proto-dir is required");
}
const repoRoot = options["repo-root"] ?? path.resolve(import.meta.dirname, "../..");

const protoNames = (await readdir(protoDir)).filter((name) => name.endsWith(".proto")).sort();
const files = [];
for (const name of protoNames) {
  files.push(parseProtoFile(await readFile(path.join(protoDir, name), "utf8"), name));
}

const registry = new Map();
for (const file of files) {
  for (const en of file.enums) registry.set(en.name, "enum");
  for (const message of file.messages) registry.set(message.name, "message");
}

const includeDir = path.join(repoRoot, "include/Features/Live/Protocol/Generated");
const srcDir = path.join(repoRoot, "src/Features/Live/Protocol/Generated");
await mkdir(includeDir, { recursive: true });
await mkdir(srcDir, { recursive: true });

for (const file of files) {
  const base = pascalize(path.basename(file.name, ".proto"));
  const { hpp, cpp } = emitFile(file, base);
  await writeFile(path.join(includeDir, `${base}.hpp`), hpp);
  await writeFile(path.join(srcDir, `${base}.cpp`), cpp);
  console.log(`generated ${base}.hpp / ${base}.cpp from ${file.name}`);
}

function parseOptions(args) {
  const parsed = {};
  for (let i = 0; i < args.length; i++) {
    const key = args[i];
    const value = args[++i];
    if (!key?.startsWith("--") || value == null) {
      throw new Error(`Invalid argument near ${key ?? ""}`);
    }
    parsed[key.slice(2)] = value;
  }
  return parsed;
}

function parseProtoFile(text, fileName) {
  const lines = text
    .replace(/\/\*[\s\S]*?\*\//g, "")
    .split("\n")
    .map((line) => line.replace(/\/\/.*$/, "").trim())
    .filter(Boolean);

  const file = { name: fileName, imports: [], messages: [], enums: [] };
  let message = null;
  let en = null;
  let oneof = null;

  for (const line of lines) {
    let match;
    if ((match = line.match(/^import\s+"([^"]+)";$/))) {
      file.imports.push(match[1]);
      continue;
    }
    if (/^(syntax|package|option)\b/.test(line)) {
      continue;
    }
    if (!message && !en && (match = line.match(/^message\s+(\w+)\s*\{$/))) {
      message = { name: match[1], fields: [], oneofs: [] };
      continue;
    }
    if (!message && !en && (match = line.match(/^enum\s+(\w+)\s*\{$/))) {
      en = { name: match[1], values: [] };
      continue;
    }
    if (message && !oneof && (match = line.match(/^oneof\s+(\w+)\s*\{$/))) {
      oneof = { name: match[1], branches: [] };
      message.oneofs.push(oneof);
      continue;
    }
    if (line === "}") {
      if (oneof) oneof = null;
      else if (message) (file.messages.push(message), (message = null));
      else if (en) (file.enums.push(en), (en = null));
      else throw new Error(`${fileName}: unbalanced closing brace`);
      continue;
    }
    if (en && (match = line.match(/^([A-Z0-9_]+)\s*=\s*(\d+);$/))) {
      en.values.push({ name: match[1], number: Number(match[2]) });
      continue;
    }
    if (message && (match = line.match(/^(repeated\s+|optional\s+)?([\w.]+)\s+(\w+)\s*=\s*(\d+);$/))) {
      const field = {
        label: (match[1] ?? "").trim(),
        type: match[2],
        name: match[3],
        number: Number(match[4]),
      };
      if (oneof) {
        if (field.label) throw new Error(`${fileName}: labels inside oneof are unsupported`);
        oneof.branches.push(field);
      } else {
        message.fields.push(field);
      }
      continue;
    }
    throw new Error(`${fileName}: unhandled line: ${line}`);
  }

  return file;
}

function screaming(name) {
  return name.replace(/([a-z0-9])([A-Z])/g, "$1_$2").toUpperCase();
}

function pascalize(snake) {
  return snake
    .toLowerCase()
    .split("_")
    .map((part) => (part ? part[0].toUpperCase() + part.slice(1) : ""))
    .join("");
}

function enumValueName(en, value) {
  const prefix = `${screaming(en.name)}_`;
  return pascalize(value.name.startsWith(prefix) ? value.name.slice(prefix.length) : value.name);
}

function typeKind(type) {
  if (SCALARS.has(type)) return "scalar";
  const kind = registry.get(type);
  if (!kind) throw new Error(`unknown type ${type}`);
  return kind;
}

function sortMessages(messages) {
  const byName = new Map(messages.map((message) => [message.name, message]));
  const sorted = [];
  const done = new Set();
  const visiting = new Set();

  function visit(message) {
    if (done.has(message.name)) return;
    if (visiting.has(message.name)) throw new Error(`message cycle at ${message.name}`);
    visiting.add(message.name);
    for (const field of allFields(message)) {
      const dep = byName.get(field.type);
      if (dep && dep !== message) visit(dep);
    }
    visiting.delete(message.name);
    done.add(message.name);
    sorted.push(message);
  }

  for (const message of messages) visit(message);
  return sorted;
}

function allFields(message) {
  return [...message.fields, ...message.oneofs.flatMap((oneof) => oneof.branches)];
}

function oneofEnumName(message, oneof) {
  return `${message.name}${pascalize(oneof.name)}Case`;
}

function memberDecl(field) {
  const member = pascalize(field.name);
  const cpp = SCALARS.get(field.type)?.cpp ?? field.type;
  if (field.label === "repeated") return `std::vector<${cpp}> ${member}{};`;
  if (field.label === "optional" || typeKind(field.type) === "message") return `std::optional<${cpp}> ${member}{};`;
  return `${cpp} ${member}{};`;
}

function varintEncodeExpr(type, expr) {
  switch (type) {
    case "uint32":
      return `uint64_t(${expr})`;
    case "uint64":
      return expr;
    case "int32":
    case "int64":
      return `uint64_t(int64_t(${expr}))`;
    case "bool":
      return `uint64_t(${expr} ? 1 : 0)`;
    default:
      return `uint64_t(int32_t(${expr}))`; // enum
  }
}

function varintDecodeExpr(type, expr) {
  switch (type) {
    case "uint32":
      return `uint32_t(${expr})`;
    case "uint64":
      return expr;
    case "int32":
      return `int32_t(${expr})`;
    case "int64":
      return `int64_t(${expr})`;
    case "bool":
      return `${expr} != 0`;
    default:
      return `${type}(int32_t(${expr}))`; // enum
  }
}

function scalarWire(type) {
  return SCALARS.get(type)?.wire ?? "varint"; // enums travel as varints
}

function encodeScalarWrite(field, expr, indent) {
  const wire = scalarWire(field.type);
  switch (wire) {
    case "varint":
      return [`${indent}writer.WriteVarintField(${field.number}, ${varintEncodeExpr(field.type, expr)});`];
    case "fixed32":
      return [`${indent}writer.WriteFloatField(${field.number}, ${expr});`];
    case "fixed64":
      return [`${indent}writer.WriteDoubleField(${field.number}, ${expr});`];
    case "string":
      return [`${indent}writer.WriteStringField(${field.number}, ${expr});`];
    case "bytes":
      return [`${indent}writer.WriteBytesField(${field.number}, ${expr}.data(), ${expr}.size());`];
  }
}

function encodeSubMessage(field, expr, indent) {
  return [
    `${indent}Wire::ProtoWriter sub;`,
    `${indent}EncodeTo(${expr}, sub);`,
    `${indent}writer.WriteBytesField(${field.number}, sub.Buffer().data(), sub.Buffer().size());`,
  ];
}

function encodeField(field) {
  const member = `value.${pascalize(field.name)}`;
  const kind = typeKind(field.type);

  if (field.label === "repeated") {
    if (kind === "message") {
      return [
        `        for (const auto& item : ${member})`,
        "        {",
        ...encodeSubMessage(field, "item", "            "),
        "        }",
      ];
    }
    if (field.type === "string") {
      return [
        `        for (const auto& item : ${member})`,
        `            writer.WriteStringField(${field.number}, item);`,
      ];
    }
    if (scalarWire(field.type) === "varint") {
      return [
        `        if (!${member}.empty())`,
        "        {",
        "            Wire::ProtoWriter packed;",
        `            for (const auto& item : ${member})`,
        `                packed.WriteRawVarint(${varintEncodeExpr(field.type, "item")});`,
        `            writer.WriteBytesField(${field.number}, packed.Buffer().data(), packed.Buffer().size());`,
        "        }",
      ];
    }
    throw new Error(`unsupported repeated type ${field.type}`);
  }

  if (kind === "message") {
    return [
      `        if (${member}.has_value())`,
      "        {",
      ...encodeSubMessage(field, `*${member}`, "            "),
      "        }",
    ];
  }

  if (field.label === "optional") {
    return [
      `        if (${member}.has_value())`,
      ...encodeScalarWrite(field, `*${member}`, "            "),
    ];
  }

  const guard = {
    string: `!${member}.empty()`,
    bytes: `!${member}.empty()`,
    bool: member,
    float: `${member} != 0.0f`,
    double: `${member} != 0.0`,
  }[field.type] ?? (kind === "enum" ? `int32_t(${member}) != 0` : `${member} != 0`);

  return [`        if (${guard})`, ...encodeScalarWrite(field, member, "            ")];
}

function encodeOneof(message, oneof) {
  const member = `value.${pascalize(oneof.name)}`;
  const lines = [`        switch (${member}.index())`, "        {"];
  oneof.branches.forEach((branch, index) => {
    lines.push(
      `            case ${index + 1}:`,
      "            {",
      "                Wire::ProtoWriter sub;",
      `                EncodeTo(std::get<${branch.type}>(${member}), sub);`,
      `                writer.WriteBytesField(${branch.number}, sub.Buffer().data(), sub.Buffer().size());`,
      "                break;",
      "            }",
    );
  });
  lines.push("            default:", "                break;", "        }");
  return lines;
}

function decodeSubMessageInto(target, indent) {
  return [
    `${indent}const uint8_t* subData = nullptr;`,
    `${indent}size_t subSize = 0;`,
    `${indent}if (!reader.ReadLengthDelimited(subData, subSize))`,
    `${indent}    return false;`,
    `${indent}Wire::ProtoReader subReader(subData, subSize);`,
    `${indent}if (!DecodeFrom(${target}, subReader))`,
    `${indent}    return false;`,
  ];
}

function decodeFieldCase(field, target) {
  const member = target ?? `value.${pascalize(field.name)}`;
  const kind = typeKind(field.type);
  const lines = [`            case ${field.number}:`, "            {"];

  const skipTail = [
    "                else if (!reader.SkipField(wireType))",
    "                    return false;",
    "                break;",
    "            }",
  ];

  if (field.label === "repeated") {
    if (kind === "message") {
      lines.push("                if (wireType == 2)", "                {");
      lines.push(...decodeSubMessageInto(`${member}.emplace_back()`, "                    "));
      lines.push("                }");
      return [...lines, ...skipTail];
    }
    if (field.type === "string") {
      lines.push(
        "                if (wireType == 2)",
        "                {",
        "                    std::string parsed;",
        "                    if (!reader.ReadString(parsed))",
        "                        return false;",
        `                    ${member}.push_back(std::move(parsed));`,
        "                }",
      );
      return [...lines, ...skipTail];
    }
    // packed or unpacked repeated varints
    lines.push(
      "                if (wireType == 2)",
      "                {",
      "                    const uint8_t* subData = nullptr;",
      "                    size_t subSize = 0;",
      "                    if (!reader.ReadLengthDelimited(subData, subSize))",
      "                        return false;",
      "                    Wire::ProtoReader subReader(subData, subSize);",
      "                    while (!subReader.AtEnd())",
      "                    {",
      "                        uint64_t raw = 0;",
      "                        if (!subReader.ReadVarint(raw))",
      "                            return false;",
      `                        ${member}.push_back(${varintDecodeExpr(field.type, "raw")});`,
      "                    }",
      "                }",
      "                else if (wireType == 0)",
      "                {",
      "                    uint64_t raw = 0;",
      "                    if (!reader.ReadVarint(raw))",
      "                        return false;",
      `                    ${member}.push_back(${varintDecodeExpr(field.type, "raw")});`,
      "                }",
    );
    return [...lines, ...skipTail];
  }

  if (kind === "message") {
    lines.push("                if (wireType == 2)", "                {");
    lines.push(...decodeSubMessageInto(target ?? `${member}.emplace()`, "                    "));
    lines.push("                }");
    return [...lines, ...skipTail];
  }

  const wire = scalarWire(field.type);
  if (wire === "varint") {
    lines.push(
      "                if (wireType == 0)",
      "                {",
      "                    uint64_t raw = 0;",
      "                    if (!reader.ReadVarint(raw))",
      "                        return false;",
      `                    ${member} = ${varintDecodeExpr(field.type, "raw")};`,
      "                }",
    );
    return [...lines, ...skipTail];
  }
  if (wire === "fixed32") {
    lines.push(
      "                if (wireType == 5)",
      "                {",
      "                    uint32_t bits = 0;",
      "                    if (!reader.ReadFixed32(bits))",
      "                        return false;",
      "                    float parsed = 0.0f;",
      "                    std::memcpy(&parsed, &bits, sizeof(parsed));",
      `                    ${member} = parsed;`,
      "                }",
    );
    return [...lines, ...skipTail];
  }
  if (wire === "fixed64") {
    lines.push(
      "                if (wireType == 1)",
      "                {",
      "                    uint64_t bits = 0;",
      "                    if (!reader.ReadFixed64(bits))",
      "                        return false;",
      "                    double parsed = 0.0;",
      "                    std::memcpy(&parsed, &bits, sizeof(parsed));",
      `                    ${member} = parsed;`,
      "                }",
    );
    return [...lines, ...skipTail];
  }
  if (wire === "string") {
    lines.push(
      "                if (wireType == 2)",
      "                {",
      `                    if (!reader.ReadString(${member}))`,
      "                        return false;",
      "                }",
    );
    return [...lines, ...skipTail];
  }
  // bytes
  lines.push(
    "                if (wireType == 2)",
    "                {",
    `                    if (!reader.ReadBytes(${member}))`,
    "                        return false;",
    "                }",
  );
  return [...lines, ...skipTail];
}

function emitFile(file, base) {
  const messages = sortMessages(file.messages);
  const banner = `// generated by scripts/generate-live-proto.sh from scoresaber/live/v1/${file.name}. do not edit by hand.`;

  const fields = messages.flatMap(allFields);
  const needsOptional = fields.some(
    (field) => field.label === "optional" || (field.label !== "repeated" && typeKind(field.type) === "message"),
  );
  const needsVariant = messages.some((message) => message.oneofs.length > 0);
  const needsString = fields.some((field) => field.type === "string");
  const needsMemcpy = fields.some((field) => ["float", "double"].includes(field.type));

  const hpp = ["#pragma once", "", banner, "", '#include "Features/Live/Protocol/ProtoWire.hpp"'];
  const imports = file.imports
    .map((imported) => `#include "Features/Live/Protocol/Generated/${pascalize(path.basename(imported, ".proto"))}.hpp"`)
    .sort();
  if (imports.length) hpp.push("", ...imports);
  hpp.push("", "#include <cstdint>");
  if (needsOptional) hpp.push("#include <optional>");
  if (needsString) hpp.push("#include <string>");
  if (needsVariant) hpp.push("#include <variant>");
  hpp.push("#include <vector>", "", "namespace ScoreSaber::Live::V1", "{");

  const blocks = [];
  for (const en of file.enums) {
    const lines = [`    enum class ${en.name} : int32_t`, "    {"];
    for (const value of en.values) lines.push(`        ${enumValueName(en, value)} = ${value.number},`);
    lines.push("    };");
    blocks.push(lines.join("\n"));
  }

  for (const message of messages) {
    for (const oneof of message.oneofs) {
      const lines = [`    enum class ${oneofEnumName(message, oneof)} : int32_t`, "    {", "        None = 0,"];
      for (const branch of oneof.branches) lines.push(`        ${pascalize(branch.name)} = ${branch.number},`);
      lines.push("    };");
      blocks.push(lines.join("\n"));
    }

    const lines = [`    struct ${message.name}`, "    {"];
    for (const field of message.fields) lines.push(`        ${memberDecl(field)}`);
    for (const oneof of message.oneofs) {
      const variantTypes = ["std::monostate", ...oneof.branches.map((branch) => branch.type)];
      lines.push(`        std::variant<${variantTypes.join(", ")}> ${pascalize(oneof.name)}{};`);
    }
    for (const oneof of message.oneofs) {
      lines.push("", `        ${oneofEnumName(message, oneof)} ${pascalize(oneof.name)}Case() const;`);
    }
    lines.push("    };");
    blocks.push(lines.join("\n"));
  }

  const declarations = messages
    .map((message) =>
      [
        `    void EncodeTo(const ${message.name}& value, Wire::ProtoWriter& writer);`,
        `    bool DecodeFrom(${message.name}& value, Wire::ProtoReader& reader);`,
        `    std::vector<uint8_t> Serialize(const ${message.name}& value);`,
        `    bool Deserialize(${message.name}& value, const uint8_t* data, size_t size);`,
      ].join("\n"),
    )
    .join("\n\n");
  blocks.push(declarations);

  hpp.push(blocks.join("\n\n"));
  hpp.push("} // namespace ScoreSaber::Live::V1", "");

  const cpp = [banner, "", `#include "Features/Live/Protocol/Generated/${base}.hpp"`];
  if (needsMemcpy) cpp.push("", "#include <cstring>");
  cpp.push("", "namespace ScoreSaber::Live::V1", "{");

  const impls = [];
  for (const message of messages) {
    for (const oneof of message.oneofs) {
      const lines = [
        `    ${oneofEnumName(message, oneof)} ${message.name}::${pascalize(oneof.name)}Case() const`,
        "    {",
        `        switch (${pascalize(oneof.name)}.index())`,
        "        {",
      ];
      oneof.branches.forEach((branch, index) => {
        lines.push(`            case ${index + 1}:`, `                return ${oneofEnumName(message, oneof)}::${pascalize(branch.name)};`);
      });
      lines.push("            default:", `                return ${oneofEnumName(message, oneof)}::None;`, "        }", "    }");
      impls.push(lines.join("\n"));
    }

    const encode = [`    void EncodeTo(const ${message.name}& value, Wire::ProtoWriter& writer)`, "    {"];
    const encodeBody = [];
    for (const field of message.fields) encodeBody.push(encodeField(field).join("\n"));
    for (const oneof of message.oneofs) encodeBody.push(encodeOneof(message, oneof).join("\n"));
    encode.push(encodeBody.join("\n\n"), "    }");
    impls.push(encode.join("\n"));

    const decode = [
      `    bool DecodeFrom(${message.name}& value, Wire::ProtoReader& reader)`,
      "    {",
      "        uint32_t fieldNumber = 0;",
      "        uint32_t wireType = 0;",
      "        while (reader.ReadTag(fieldNumber, wireType))",
      "        {",
      "            switch (fieldNumber)",
      "            {",
    ];
    for (const field of message.fields) decode.push(decodeFieldCase(field, null).join("\n"));
    for (const oneof of message.oneofs) {
      for (const branch of oneof.branches) {
        decode.push(decodeFieldCase(branch, `value.${pascalize(oneof.name)}.emplace<${branch.type}>()`).join("\n"));
      }
    }
    decode.push(
      "            default:",
      "            {",
      "                if (!reader.SkipField(wireType))",
      "                    return false;",
      "                break;",
      "            }",
      "            }",
      "        }",
      "        return !reader.HasError();",
      "    }",
    );
    impls.push(decode.join("\n"));

    impls.push(
      [
        `    std::vector<uint8_t> Serialize(const ${message.name}& value)`,
        "    {",
        "        Wire::ProtoWriter writer;",
        "        EncodeTo(value, writer);",
        "        return writer.TakeBuffer();",
        "    }",
      ].join("\n"),
    );
    impls.push(
      [
        `    bool Deserialize(${message.name}& value, const uint8_t* data, size_t size)`,
        "    {",
        `        value = ${message.name}{};`,
        "        Wire::ProtoReader reader(data, size);",
        "        return DecodeFrom(value, reader);",
        "    }",
      ].join("\n"),
    );
  }

  cpp.push(impls.join("\n\n"));
  cpp.push("} // namespace ScoreSaber::Live::V1", "");

  return { hpp: hpp.join("\n"), cpp: cpp.join("\n") };
}
