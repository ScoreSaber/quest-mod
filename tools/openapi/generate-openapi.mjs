#!/usr/bin/env bun

import { mkdir, readFile, writeFile } from "node:fs/promises";
import path from "node:path";

const operations = [
  operation("/api/v2/game/auth", "post", "AuthenticateGame", "GameAuthenticateRequest", "GameAuthenticateResponse", "201"),
  operation("/api/v2/game/official-builds", "post", "RegisterOfficialBuild", "GameOfficialBuildRequest", "GameOfficialBuildResponse", "201"),
  operation("/api/v2/game/upload", "post", "UploadScore", "GameUploadRequest", "GameUploadResponse"),
  operation("/api/v2/leaderboards/hash/{hash}/{mode}/{difficulty}", "get", "GetLeaderboard", null, "LeaderboardResponse"),
  operation("/api/v2/leaderboards/hash/{hash}/{mode}/{difficulty}/scores", "get", "GetLeaderboardScores", null, "LeaderboardScoresResponse", null, true),
  operation("/api/v2/maps/{id}", "get", "GetMapById", null, "MapDetailsResponse"),
  operation("/api/v2/maps/hash/{hash}", "get", "GetMapByHash", null, "MapDetailsResponse"),
  operation("/api/v2/players", "get", "GetPlayers", null, "PlayerListResponse", null, true),
  operation("/api/v2/players/{id}", "get", "GetPlayer", null, "PlayerProfileResponse"),
  operation("/api/v2/players/{id}/basic", "get", "GetPlayerBasic", null, "PlayerBasicProfileResponse"),
  operation("/api/v2/players/{id}/scores", "get", "GetPlayerScores", null, "PlayerScoresResponse"),
  operation("/api/v2/players/{id}/history", "get", "GetPlayerHistory", null, "PlayerHistoryEntry"),
  operation("/api/v2/players/{id}/global-history", "get", "GetGlobalPlayerHistory", null, "GlobalPlayerHistoryEntry"),
  operation("/api/v2/realms", "get", "GetRealms", null, "RealmSummary"),
  operation("/api/v2/realms/{id}", "get", "GetRealm", null, "RealmDetailsResponse"),
  operation("/api/v2/live/player/tournaments", "get", "ListLivePlayerTournaments", null, "LivePlayerTournamentSummary", null, true),
  operation("/api/v2/live/player/tournaments/{tournamentId}/rooms", "get", "ListLivePlayerRooms", null, "LivePlayerRoomSummary", null, true),
  operation("/api/v2/live/player/tournaments/{tournamentId}/rooms/{matchId}", "get", "GetLivePlayerRoom", null, "LivePlayerRoomDetails", null, true),
  operation("/api/v2/live/player/rooms/by-invite-code/{inviteCode}", "get", "GetLivePlayerRoomByInviteCode", null, "LivePlayerRoomDetails", null, true),
  operation("/api/v2/scores/{id}/stats", "get", "GetScoreStats", null, "ScoreStatsResponse"),
  operation("/api/v2/scores/{id}/replay", "get", "DownloadReplay", null, null),
];

const [, , command, ...args] = process.argv;
const options = parseOptions(args);

switch (command) {
  case "preprocess":
    await preprocess(options);
    break;
  case "generate-cpp":
    await generateCpp(options);
    break;
  default:
    throw new Error(`Unknown command: ${command ?? ""}`);
}

function operation(path, method, operationId, requestSchemaName, responseSchemaName, successStatusCode = null, injectGameSessionHeaders = false) {
  return { path, method, operationId, requestSchemaName, responseSchemaName, successStatusCode, injectGameSessionHeaders };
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

async function readSource(input) {
  if (input.startsWith("http://") || input.startsWith("https://")) {
    const response = await fetch(input);
    if (!response.ok) {
      throw new Error(`Failed to fetch ${input}: ${response.status}`);
    }
    return await response.text();
  }
  return await readFile(input, "utf8");
}

async function preprocess(options) {
  const sourceJson = await readSource(options.input ?? "https://scoresaber.com/api/openapi.json");
  const document = JSON.parse(sourceJson);
  const components = {};
  const paths = {};

  for (const op of operations) {
    const sourceOperation = structuredClone(document.paths?.[op.path]?.[op.method]);
    if (!sourceOperation) {
      throw new Error(`Missing OpenAPI operation: ${op.method.toUpperCase()} ${op.path}`);
    }

    sourceOperation.operationId = op.operationId;
    sourceOperation.responses = buildResponses(sourceOperation, op, components);

    if (op.requestSchemaName) {
      promoteRequestBody(sourceOperation, op.requestSchemaName, components);
    }

    if (op.injectGameSessionHeaders) {
      injectGameSessionHeaders(sourceOperation);
    }

    paths[op.path] ??= {};
    paths[op.path][op.method] = sourceOperation;
  }

  document.paths = paths;
  document.components = { schemas: components };
  document.servers = [{ url: "/" }];

  await writeJson(options.output, document);
}

function buildResponses(sourceOperation, op, components) {
  const responses = {};
  for (const [status, response] of Object.entries(sourceOperation.responses ?? {})) {
    if (!status.startsWith("2")) {
      continue;
    }

    const responseObject = structuredClone(response);
    if (op.responseSchemaName) {
      promoteContentSchemas(responseObject, op.responseSchemaName, components);
    }

    responses[op.successStatusCode ?? status] = responseObject;
  }

  if (Object.keys(responses).length === 0) {
    throw new Error(`No success responses found for ${op.operationId}`);
  }
  return responses;
}

function promoteRequestBody(operation, schemaName, components) {
  if (operation.requestBody) {
    promoteContentSchemas(operation.requestBody, schemaName, components);
  }
}

function promoteContentSchemas(owner, schemaName, components) {
  const content = owner.content;
  if (!content) {
    return;
  }

  for (const mediaType of Object.values(content)) {
    if (mediaType?.schema) {
      mediaType.schema = promoteOperationSchema(mediaType.schema, schemaName, components);
    }
  }
}

function promoteOperationSchema(schema, schemaName, components) {
  if (schema?.type === "array" && schema.items) {
    const arraySchema = structuredClone(schema);
    arraySchema.items = promoteSchema(arraySchema.items, schemaName, components);
    return arraySchema;
  }

  return promoteSchema(schema, schemaName, components);
}

function promoteSchema(schema, schemaName, components) {
  if (!schema || typeof schema !== "object") {
    return structuredClone(schema);
  }

  if (schema.$ref) {
    return structuredClone(schema);
  }

  if (Array.isArray(schema.anyOf) || Array.isArray(schema.oneOf)) {
    const branches = schema.anyOf ?? schema.oneOf;
    const nonNull = branches.filter((b) => b && b.type !== "null");
    const hasNull = branches.some((b) => b && b.type === "null") || schema.nullable === true;
    if (nonNull.length === 1) {
      const resolved = promoteSchema(nonNull[0], schemaName, components);
      if (hasNull) {
        resolved.nullable = true;
      }
      return resolved;
    }
    const types = new Set(nonNull.map((b) => b.type).filter(Boolean));
    if (types.size === 1) {
      const [onlyType] = types;
      const merged = { type: onlyType };
      if (hasNull) {
        merged.nullable = true;
      }
      return merged;
    }
    const merged = { type: "string" };
    if (hasNull) {
      merged.nullable = true;
    }
    return merged;
  }

  if (Array.isArray(schema.type)) {
    const nonNull = schema.type.filter((t) => t !== "null");
    const cloned = structuredClone(schema);
    cloned.type = nonNull[0] ?? "string";
    if (schema.type.includes("null")) {
      cloned.nullable = true;
    }
    return promoteSchema(cloned, schemaName, components);
  }

  if (schema.type === "array") {
    const arraySchema = structuredClone(schema);
    if (arraySchema.items) {
      arraySchema.items = promoteSchema(arraySchema.items, `${schemaName}Item`, components);
    } else if (Array.isArray(arraySchema.prefixItems) && arraySchema.prefixItems.length > 0) {
      arraySchema.items = promoteSchema(arraySchema.prefixItems[0], `${schemaName}Item`, components);
      delete arraySchema.prefixItems;
    } else {
      arraySchema.items = { type: "number" };
    }
    return arraySchema;
  }

  if (schema.type !== "object" && !schema.properties) {
    return structuredClone(schema);
  }

  const component = structuredClone(schema);
  const nullable = component.nullable;
  delete component.nullable;

  if (component.properties) {
    for (const [propertyName, propertySchema] of Object.entries(component.properties)) {
      component.properties[propertyName] = promoteSchema(propertySchema, schemaName + toPascalCase(propertyName), components);
    }
  }

  if (component.items) {
    component.items = promoteSchema(component.items, `${schemaName}Item`, components);
  }

  components[schemaName] = component;

  const reference = { $ref: `#/components/schemas/${schemaName}` };
  if (nullable !== undefined) {
    reference.nullable = nullable;
  }
  return reference;
}

function injectGameSessionHeaders(operation) {
  operation.parameters ??= [];
  addHeaderParameter(operation.parameters, "x-session-id", "Game session ID from auth.");
  addHeaderParameter(operation.parameters, "x-session-key", "Game session key from auth.");
}

function addHeaderParameter(parameters, name, description) {
  if (parameters.some((parameter) => parameter.in === "header" && parameter.name === name)) {
    return;
  }

  parameters.push({
    name,
    in: "header",
    required: false,
    description,
    schema: { type: "string" },
  });
}

async function writeJson(file, value) {
  await mkdir(path.dirname(file), { recursive: true });
  await writeFile(file, `${JSON.stringify(value, null, 2)}\n`, "utf8");
}

async function generateCpp(options) {
  const document = JSON.parse(await readFile(options.input, "utf8"));
  const schemas = document.components?.schemas ?? {};
  const sortedSchemas = sortSchemas(schemas);
  const modelNames = new Set(sortedSchemas);

  await mkdir(path.dirname(options.header), { recursive: true });
  await mkdir(path.dirname(options.source), { recursive: true });

  await writeFile(options.header, renderHeader(schemas, sortedSchemas, modelNames), "utf8");
  await writeFile(options.source, renderSource(schemas, sortedSchemas, modelNames), "utf8");
}

function sortSchemas(schemas) {
  const names = Object.keys(schemas);
  const visited = new Set();
  const sorted = [];

  function visit(name) {
    if (visited.has(name)) {
      return;
    }
    visited.add(name);
    for (const dependency of dependenciesFor(schemas[name])) {
      if (schemas[dependency]) {
        visit(dependency);
      }
    }
    sorted.push(name);
  }

  for (const name of names) {
    visit(name);
  }
  return sorted;
}

function dependenciesFor(schema) {
  const dependencies = new Set();

  function walk(value) {
    if (!value || typeof value !== "object") {
      return;
    }
    if (value.$ref) {
      dependencies.add(refName(value.$ref));
    }
    if (value.items) {
      walk(value.items);
    }
    for (const child of Object.values(value.properties ?? {})) {
      walk(child);
    }
  }

  walk(schema);
  return dependencies;
}

function renderHeader(schemas, sortedSchemas, modelNames) {
  const structs = sortedSchemas.map((name) => renderStruct(name, schemas[name], modelNames)).join("\n");
  return `#pragma once

// generated by scripts/generate-openapi.sh. do not edit by hand.

#include <beatsaber-hook/shared/config/rapidjson-utils.hpp>

#include <exception>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ScoreSaber::Core::Api::Generated
{
    class ApiException : public std::exception
    {
      public:
        ApiException(std::string message, long statusCode, std::string response);

        const char* what() const noexcept override;

        std::string message;
        long statusCode = 0;
        std::string response;
    };

    enum class Pivot
    {
        Player,
        Friends,
    };

    enum class PlayerScope
    {
        Country,
        Region,
    };

    struct RequestHeaders
    {
        std::optional<std::string> sessionId;
        std::optional<std::string> sessionKey;
    };

${structs}
    std::string ToJson(const GameAuthenticateRequest& value);

    class ScoreSaberApiGeneratedClient
    {
      public:
        explicit ScoreSaberApiGeneratedClient(std::string baseUrl);

        GameAuthenticateResponse AuthenticateGame(const GameAuthenticateRequest& body);
        GameUploadResponse UploadScore(std::string sessionKey, std::string sessionId, const std::string& data, const std::vector<char>& replay,
                                       std::optional<std::string> uploadVersionHash = std::nullopt,
                                       std::optional<std::string> uploadSignature = std::nullopt,
                                       std::optional<std::string> replaySha256 = std::nullopt,
                                       std::optional<std::string> uploadNonce = std::nullopt,
                                       std::optional<std::string> uploadTimestamp = std::nullopt,
                                       std::optional<std::string> clientBuildId = std::nullopt,
                                       std::optional<std::string> uploadProtocol = std::nullopt);
        LeaderboardResponse GetLeaderboard(std::string hash, std::string mode, int difficulty, std::optional<int> realmId = std::nullopt);
        LeaderboardScoresResponse GetLeaderboardScores(std::string hash, std::string mode, int difficulty, std::optional<int> page = std::nullopt,
                                                       std::optional<int> limit = std::nullopt, std::optional<Pivot> pivot = std::nullopt,
                                                       std::optional<std::string> scope = std::nullopt, std::optional<std::string> hideNA = std::nullopt,
                                                       std::optional<int> realmId = std::nullopt, std::optional<std::string> includePlayerScore = std::nullopt,
                                                       RequestHeaders headers = {});
        MapDetailsResponse GetMapById(int id, std::optional<int> realmId = std::nullopt);
        MapDetailsResponse GetMapByHash(std::string hash, std::optional<int> realmId = std::nullopt);
        PlayerListResponse GetPlayers(std::optional<int> page = std::nullopt, std::optional<int> limit = std::nullopt,
                                      std::optional<std::string> countries = std::nullopt, std::optional<PlayerScope> scope = std::nullopt,
                                      std::optional<int> realmId = std::nullopt, std::optional<Pivot> pivot = std::nullopt,
                                      std::optional<std::string> search = std::nullopt, RequestHeaders headers = {});
        PlayerProfileResponse GetPlayer(std::string id, std::optional<int> realmId = std::nullopt);
        PlayerBasicProfileResponse GetPlayerBasic(std::string id, std::optional<int> realmId = std::nullopt);
        PlayerScoresResponse GetPlayerScores(std::string id, std::optional<int> page = std::nullopt, std::optional<int> limit = std::nullopt,
                                             std::optional<std::string> sort = std::nullopt, std::optional<std::string> search = std::nullopt,
                                             std::optional<std::string> personalBest = std::nullopt, std::optional<int> realmId = std::nullopt);
        std::vector<GlobalPlayerHistoryEntry> GetGlobalPlayerHistory(std::string id);
        std::vector<RealmSummary> GetRealms();
        RealmDetailsResponse GetRealm(int id);
        std::vector<LivePlayerTournamentSummary> ListLivePlayerTournaments(RequestHeaders headers = {});
        std::vector<LivePlayerRoomSummary> ListLivePlayerRooms(std::string tournamentId, RequestHeaders headers = {});
        LivePlayerRoomDetails GetLivePlayerRoom(std::string tournamentId, std::string matchId, RequestHeaders headers = {});
        LivePlayerRoomDetails GetLivePlayerRoomByInviteCode(std::string inviteCode, RequestHeaders headers = {});
        ScoreStatsResponse GetScoreStats(int id);
        std::vector<char> DownloadReplay(int id);

      private:
        std::string _baseUrl;
    };
} // namespace ScoreSaber::Core::Api::Generated
`;
}

function renderStruct(name, schema, modelNames) {
  const properties = Object.entries(schema.properties ?? {});
  const fields = properties.map(([propertyName, propertySchema]) => {
    const type = cppType(propertySchema, modelNames);
    return `        ${type} ${toFieldName(propertyName)}{};`;
  }).join("\n");

  return `    struct ${name}
    {
${fields}

        void Parse(const rapidjson::Value& value);
        static ${name} FromJson(std::string_view json);
    };
`;
}

function renderSource(schemas, sortedSchemas, modelNames) {
  const parseFunctions = sortedSchemas.map((name) => renderParseFunction(name, schemas[name], modelNames)).join("\n");
  return `#include "Core/Api/Generated/ScoreSaberApiGeneratedClient.hpp"

#include "Utils/WebUtils.hpp"

#include <beatsaber-hook/shared/rapidjson/include/rapidjson/stringbuffer.h>
#include <beatsaber-hook/shared/rapidjson/include/rapidjson/writer.h>

#include <sstream>
#include <utility>

namespace ScoreSaber::Core::Api::Generated
{
    namespace
    {
        constexpr long TimeoutSeconds = 10;

        const rapidjson::Value* FindMember(const rapidjson::Value& value, const char* name)
        {
            if (!value.IsObject())
                return nullptr;

            auto member = value.FindMember(name);
            if (member == value.MemberEnd())
                return nullptr;
            return &member->value;
        }

        std::string ReadString(const rapidjson::Value& value)
        {
            if (value.IsString())
                return value.GetString();
            return "";
        }

        int ReadInt(const rapidjson::Value& value)
        {
            if (value.IsInt())
                return value.GetInt();
            if (value.IsNumber())
                return static_cast<int>(value.GetDouble());
            return 0;
        }

        double ReadDouble(const rapidjson::Value& value)
        {
            if (value.IsNumber())
                return value.GetDouble();
            return 0.0;
        }

        bool ReadBool(const rapidjson::Value& value)
        {
            return value.IsBool() && value.GetBool();
        }

        rapidjson::Document ParseDocument(std::string_view json)
        {
            rapidjson::Document document;
            document.Parse(json.data(), json.size());
            if (document.HasParseError())
                throw ApiException("Failed to parse ScoreSaber API response", 0, std::string(json));
            return document;
        }

        std::string PivotValue(Pivot value)
        {
            return value == Pivot::Friends ? "friends" : "player";
        }

        std::string PlayerScopeValue(PlayerScope value)
        {
            return value == PlayerScope::Region ? "region" : "country";
        }

        std::string UrlEncode(std::string_view value)
        {
            static constexpr char Hex[] = "0123456789ABCDEF";
            std::string encoded;
            encoded.reserve(value.size());
            for (unsigned char c : value) {
                if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
                    encoded.push_back(static_cast<char>(c));
                } else {
                    encoded.push_back('%');
                    encoded.push_back(Hex[(c >> 4) & 0x0F]);
                    encoded.push_back(Hex[c & 0x0F]);
                }
            }
            return encoded;
        }

        void AddQuery(std::string& url, const std::string& name, const std::string& value)
        {
            url += url.find('?') == std::string::npos ? "?" : "&";
            url += name + "=" + UrlEncode(value);
        }

        void AddQuery(std::string& url, const std::string& name, int value)
        {
            AddQuery(url, name, std::to_string(value));
        }

        std::string TrimBaseUrl(std::string baseUrl)
        {
            while (!baseUrl.empty() && baseUrl.back() == '/')
                baseUrl.pop_back();
            return baseUrl;
        }

        void EnsureSuccess(long statusCode, const std::string& response, std::initializer_list<long> expected)
        {
            for (long status : expected) {
                if (statusCode == status)
                    return;
            }
            throw ApiException("Unexpected ScoreSaber API response", statusCode, response);
        }

        std::vector<std::string> HeaderStrings(const RequestHeaders& headers)
        {
            std::vector<std::string> values;
            if (headers.sessionId.has_value())
                values.push_back("x-session-id: " + headers.sessionId.value());
            if (headers.sessionKey.has_value())
                values.push_back("x-session-key: " + headers.sessionKey.value());
            return values;
        }

        template <typename T>
        T GetJson(const std::string& url, const RequestHeaders& headers = {})
        {
            auto [statusCode, response] = WebUtils::GetSync(url, TimeoutSeconds, HeaderStrings(headers));
            EnsureSuccess(statusCode, response, {200});
            return T::FromJson(response);
        }

        template <typename T>
        std::vector<T> GetJsonArray(const std::string& url, const RequestHeaders& headers = {})
        {
            auto [statusCode, response] = WebUtils::GetSync(url, TimeoutSeconds, HeaderStrings(headers));
            EnsureSuccess(statusCode, response, {200});
            rapidjson::Document document = ParseDocument(response);
            std::vector<T> values;
            if (!document.IsArray())
                return values;

            for (auto& item : document.GetArray()) {
                T value;
                value.Parse(item);
                values.push_back(std::move(value));
            }
            return values;
        }
    }

    ApiException::ApiException(std::string message, long statusCode, std::string response)
        : message(std::move(message)), statusCode(statusCode), response(std::move(response))
    {
    }

    const char* ApiException::what() const noexcept
    {
        return message.c_str();
    }

${parseFunctions}
    std::string ToJson(const GameAuthenticateRequest& value)
    {
        rapidjson::Document document;
        document.SetObject();
        auto& allocator = document.GetAllocator();
        document.AddMember("at", value.At, allocator);
        document.AddMember("playerId", rapidjson::Value(value.PlayerId.c_str(), allocator), allocator);
        document.AddMember("nonce", rapidjson::Value(value.Nonce.c_str(), allocator), allocator);
        document.AddMember("friends", rapidjson::Value(value.Friends.c_str(), allocator), allocator);
        document.AddMember("name", rapidjson::Value(value.Name.c_str(), allocator), allocator);
        if (!value.ClientBuildId.empty())
            document.AddMember("clientBuildId", rapidjson::Value(value.ClientBuildId.c_str(), allocator), allocator);
        if (value.UploadProtocolVersion != 0)
            document.AddMember("uploadProtocolVersion", value.UploadProtocolVersion, allocator);
        if (!value.PluginVersion.empty())
            document.AddMember("pluginVersion", rapidjson::Value(value.PluginVersion.c_str(), allocator), allocator);
        if (!value.GameVersion.empty())
            document.AddMember("gameVersion", rapidjson::Value(value.GameVersion.c_str(), allocator), allocator);
        if (!value.UploadVersionHash.empty())
            document.AddMember("uploadVersionHash", rapidjson::Value(value.UploadVersionHash.c_str(), allocator), allocator);
        if (!value.ClientKind.empty())
            document.AddMember("clientKind", rapidjson::Value(value.ClientKind.c_str(), allocator), allocator);
        if (!value.ClientProof.empty())
            document.AddMember("clientProof", rapidjson::Value(value.ClientProof.c_str(), allocator), allocator);
        if (!value.DevUploadToken.empty())
            document.AddMember("devUploadToken", rapidjson::Value(value.DevUploadToken.c_str(), allocator), allocator);
        if (!value.ArtifactSha256.empty())
            document.AddMember("artifactSha256", rapidjson::Value(value.ArtifactSha256.c_str(), allocator), allocator);

        rapidjson::StringBuffer buffer;
        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
        document.Accept(writer);
        return buffer.GetString();
    }

    ScoreSaberApiGeneratedClient::ScoreSaberApiGeneratedClient(std::string baseUrl)
        : _baseUrl(TrimBaseUrl(std::move(baseUrl)))
    {
    }

    GameAuthenticateResponse ScoreSaberApiGeneratedClient::AuthenticateGame(const GameAuthenticateRequest& body)
    {
        auto [statusCode, response] = WebUtils::PostJsonSync(_baseUrl + "/api/v2/game/auth", ToJson(body), TimeoutSeconds);
        EnsureSuccess(statusCode, response, {201});
        return GameAuthenticateResponse::FromJson(response);
    }

    GameUploadResponse ScoreSaberApiGeneratedClient::UploadScore(std::string sessionKey, std::string sessionId, const std::string& data, const std::vector<char>& replay,
                                                                 std::optional<std::string> uploadVersionHash,
                                                                 std::optional<std::string> uploadSignature,
                                                                 std::optional<std::string> replaySha256,
                                                                 std::optional<std::string> uploadNonce,
                                                                 std::optional<std::string> uploadTimestamp,
                                                                 std::optional<std::string> clientBuildId,
                                                                 std::optional<std::string> uploadProtocol)
    {
        std::vector<std::string> headers = {
            "x-session-key: " + sessionKey,
            "x-session-id: " + sessionId,
        };
        if (uploadVersionHash.has_value())
            headers.push_back("x-upload-version-hash: " + uploadVersionHash.value());
        if (uploadSignature.has_value())
            headers.push_back("x-upload-signature: " + uploadSignature.value());
        if (replaySha256.has_value())
            headers.push_back("x-replay-sha256: " + replaySha256.value());
        if (uploadNonce.has_value())
            headers.push_back("x-upload-nonce: " + uploadNonce.value());
        if (uploadTimestamp.has_value())
            headers.push_back("x-upload-timestamp: " + uploadTimestamp.value());
        if (clientBuildId.has_value())
            headers.push_back("x-client-build-id: " + clientBuildId.value());
        if (uploadProtocol.has_value())
            headers.push_back("x-upload-protocol: " + uploadProtocol.value());

        auto [statusCode, response] = WebUtils::PostWithReplaySync(_baseUrl + "/api/v2/game/upload", replay, data, 30, headers);
        EnsureSuccess(statusCode, response, {200});
        return GameUploadResponse::FromJson(response);
    }

    LeaderboardResponse ScoreSaberApiGeneratedClient::GetLeaderboard(std::string hash, std::string mode, int difficulty, std::optional<int> realmId)
    {
        std::string url = _baseUrl + "/api/v2/leaderboards/hash/" + hash + "/" + mode + "/" + std::to_string(difficulty);
        if (realmId.has_value())
            AddQuery(url, "realmId", realmId.value());
        return GetJson<LeaderboardResponse>(url);
    }

    LeaderboardScoresResponse ScoreSaberApiGeneratedClient::GetLeaderboardScores(std::string hash, std::string mode, int difficulty, std::optional<int> page,
                                                                                 std::optional<int> limit, std::optional<Pivot> pivot,
                                                                                 std::optional<std::string> scope, std::optional<std::string> hideNA,
                                                                                 std::optional<int> realmId, std::optional<std::string> includePlayerScore,
                                                                                 RequestHeaders headers)
    {
        std::string url = _baseUrl + "/api/v2/leaderboards/hash/" + hash + "/" + mode + "/" + std::to_string(difficulty) + "/scores";
        if (page.has_value())
            AddQuery(url, "page", page.value());
        if (limit.has_value())
            AddQuery(url, "limit", limit.value());
        if (pivot.has_value())
            AddQuery(url, "pivot", PivotValue(pivot.value()));
        if (scope.has_value())
            AddQuery(url, "scope", scope.value());
        if (hideNA.has_value())
            AddQuery(url, "hideNA", hideNA.value());
        if (realmId.has_value())
            AddQuery(url, "realmId", realmId.value());
        if (includePlayerScore.has_value())
            AddQuery(url, "includePlayerScore", includePlayerScore.value());
        return GetJson<LeaderboardScoresResponse>(url, headers);
    }

    MapDetailsResponse ScoreSaberApiGeneratedClient::GetMapById(int id, std::optional<int> realmId)
    {
        std::string url = _baseUrl + "/api/v2/maps/" + std::to_string(id);
        if (realmId.has_value())
            AddQuery(url, "realmId", realmId.value());
        return GetJson<MapDetailsResponse>(url);
    }

    MapDetailsResponse ScoreSaberApiGeneratedClient::GetMapByHash(std::string hash, std::optional<int> realmId)
    {
        std::string url = _baseUrl + "/api/v2/maps/hash/" + hash;
        if (realmId.has_value())
            AddQuery(url, "realmId", realmId.value());
        return GetJson<MapDetailsResponse>(url);
    }

    PlayerListResponse ScoreSaberApiGeneratedClient::GetPlayers(std::optional<int> page, std::optional<int> limit, std::optional<std::string> countries,
                                                                std::optional<PlayerScope> scope, std::optional<int> realmId, std::optional<Pivot> pivot,
                                                                std::optional<std::string> search, RequestHeaders headers)
    {
        std::string url = _baseUrl + "/api/v2/players";
        if (page.has_value())
            AddQuery(url, "page", page.value());
        if (limit.has_value())
            AddQuery(url, "limit", limit.value());
        if (countries.has_value())
            AddQuery(url, "countries", countries.value());
        if (scope.has_value())
            AddQuery(url, "scope", PlayerScopeValue(scope.value()));
        if (realmId.has_value())
            AddQuery(url, "realmId", realmId.value());
        if (pivot.has_value())
            AddQuery(url, "pivot", PivotValue(pivot.value()));
        if (search.has_value() && !search.value().empty())
            AddQuery(url, "search", search.value());
        return GetJson<PlayerListResponse>(url, headers);
    }

    PlayerProfileResponse ScoreSaberApiGeneratedClient::GetPlayer(std::string id, std::optional<int> realmId)
    {
        std::string url = _baseUrl + "/api/v2/players/" + id;
        if (realmId.has_value())
            AddQuery(url, "realmId", realmId.value());
        return GetJson<PlayerProfileResponse>(url);
    }

    PlayerBasicProfileResponse ScoreSaberApiGeneratedClient::GetPlayerBasic(std::string id, std::optional<int> realmId)
    {
        std::string url = _baseUrl + "/api/v2/players/" + id + "/basic";
        if (realmId.has_value())
            AddQuery(url, "realmId", realmId.value());
        return GetJson<PlayerBasicProfileResponse>(url);
    }

    PlayerScoresResponse ScoreSaberApiGeneratedClient::GetPlayerScores(std::string id, std::optional<int> page, std::optional<int> limit,
                                                                       std::optional<std::string> sort, std::optional<std::string> search,
                                                                       std::optional<std::string> personalBest, std::optional<int> realmId)
    {
        std::string url = _baseUrl + "/api/v2/players/" + id + "/scores";
        if (page.has_value())
            AddQuery(url, "page", page.value());
        if (limit.has_value())
            AddQuery(url, "limit", limit.value());
        if (sort.has_value() && !sort.value().empty())
            AddQuery(url, "sort", sort.value());
        if (search.has_value() && !search.value().empty())
            AddQuery(url, "search", search.value());
        if (personalBest.has_value() && !personalBest.value().empty())
            AddQuery(url, "personalBest", personalBest.value());
        if (realmId.has_value())
            AddQuery(url, "realmId", realmId.value());
        return GetJson<PlayerScoresResponse>(url);
    }

    std::vector<GlobalPlayerHistoryEntry> ScoreSaberApiGeneratedClient::GetGlobalPlayerHistory(std::string id)
    {
        return GetJsonArray<GlobalPlayerHistoryEntry>(_baseUrl + "/api/v2/players/" + id + "/global-history");
    }

    std::vector<RealmSummary> ScoreSaberApiGeneratedClient::GetRealms()
    {
        return GetJsonArray<RealmSummary>(_baseUrl + "/api/v2/realms");
    }

    RealmDetailsResponse ScoreSaberApiGeneratedClient::GetRealm(int id)
    {
        return GetJson<RealmDetailsResponse>(_baseUrl + "/api/v2/realms/" + std::to_string(id));
    }

    std::vector<LivePlayerTournamentSummary> ScoreSaberApiGeneratedClient::ListLivePlayerTournaments(RequestHeaders headers)
    {
        return GetJsonArray<LivePlayerTournamentSummary>(_baseUrl + "/api/v2/live/player/tournaments", headers);
    }

    std::vector<LivePlayerRoomSummary> ScoreSaberApiGeneratedClient::ListLivePlayerRooms(std::string tournamentId, RequestHeaders headers)
    {
        return GetJsonArray<LivePlayerRoomSummary>(_baseUrl + "/api/v2/live/player/tournaments/" + tournamentId + "/rooms", headers);
    }

    LivePlayerRoomDetails ScoreSaberApiGeneratedClient::GetLivePlayerRoom(std::string tournamentId, std::string matchId, RequestHeaders headers)
    {
        return GetJson<LivePlayerRoomDetails>(_baseUrl + "/api/v2/live/player/tournaments/" + tournamentId + "/rooms/" + matchId, headers);
    }

    LivePlayerRoomDetails ScoreSaberApiGeneratedClient::GetLivePlayerRoomByInviteCode(std::string inviteCode, RequestHeaders headers)
    {
        return GetJson<LivePlayerRoomDetails>(_baseUrl + "/api/v2/live/player/rooms/by-invite-code/" + inviteCode, headers);
    }

    ScoreStatsResponse ScoreSaberApiGeneratedClient::GetScoreStats(int id)
    {
        return GetJson<ScoreStatsResponse>(_baseUrl + "/api/v2/scores/" + std::to_string(id) + "/stats");
    }

    std::vector<char> ScoreSaberApiGeneratedClient::DownloadReplay(int id)
    {
        std::vector<char> replay;
        long statusCode = WebUtils::DownloadReplaySync(_baseUrl + "/api/v2/scores/" + std::to_string(id) + "/replay", replay, TimeoutSeconds);
        EnsureSuccess(statusCode, "", {200, 206});
        return replay;
    }
} // namespace ScoreSaber::Core::Api::Generated
`;
}

function renderParseFunction(name, schema, modelNames) {
  const lines = [];
  for (const [propertyName, propertySchema] of Object.entries(schema.properties ?? {})) {
    lines.push(...renderPropertyParse(propertyName, propertySchema, modelNames, `        `));
  }

  return `    ${name} ${name}::FromJson(std::string_view json)
    {
        rapidjson::Document document = ParseDocument(json);
        ${name} value;
        value.Parse(document);
        return value;
    }

    void ${name}::Parse(const rapidjson::Value& value)
    {
${lines.join("\n")}
    }
`;
}

function renderPropertyParse(propertyName, schema, modelNames, indent) {
  const fieldName = toFieldName(propertyName);
  const lines = [`${indent}if (const rapidjson::Value* member = FindMember(value, "${propertyName}")) {`];
  lines.push(...renderValueParse(schema, modelNames, "member", fieldName, `${indent}    `));
  lines.push(`${indent}}`);
  return lines;
}

function renderValueParse(schema, modelNames, valueExpression, targetExpression, indent) {
  const nullable = schema.nullable === true;
  const innerSchema = { ...schema };
  delete innerSchema.nullable;

  if (nullable) {
    const tempType = cppType(innerSchema, modelNames);
    const tempName = `parsed${targetExpression.replace(/[^a-zA-Z0-9]/g, "")}`;
    return [
      `${indent}if (!${valueExpression}->IsNull()) {`,
      `${indent}    ${tempType} ${tempName}{};`,
      ...renderAssignValue(innerSchema, modelNames, `${valueExpression}`, tempName, `${indent}    `),
      `${indent}    ${targetExpression} = std::move(${tempName});`,
      `${indent}}`,
    ];
  }

  return renderAssignValue(schema, modelNames, valueExpression, targetExpression, indent);
}

function renderAssignValue(schema, modelNames, valueExpression, targetExpression, indent) {
  if (schema.$ref) {
    return [
      `${indent}if (${valueExpression}->IsObject())`,
      `${indent}    ${targetExpression}.Parse(*${valueExpression});`,
    ];
  }

  if (schema.type === "array") {
    const elementType = cppType(schema.items, modelNames);
    return [
      `${indent}if (${valueExpression}->IsArray()) {`,
      `${indent}    ${targetExpression}.clear();`,
      `${indent}    for (auto& item : ${valueExpression}->GetArray()) {`,
      `${indent}        ${elementType} parsedItem{};`,
      ...renderAssignArrayItem(schema.items, modelNames, "item", "parsedItem", `${indent}        `),
      `${indent}        ${targetExpression}.push_back(std::move(parsedItem));`,
      `${indent}    }`,
      `${indent}}`,
    ];
  }

  switch (schema.type) {
    case "string":
      return [`${indent}${targetExpression} = ReadString(*${valueExpression});`];
    case "integer":
      return [`${indent}${targetExpression} = ReadInt(*${valueExpression});`];
    case "number":
      return [`${indent}${targetExpression} = ReadDouble(*${valueExpression});`];
    case "boolean":
      return [`${indent}${targetExpression} = ReadBool(*${valueExpression});`];
    default:
      return [`${indent}// unsupported schema for ${targetExpression}`];
  }
}

function renderAssignArrayItem(schema, modelNames, valueExpression, targetExpression, indent, depth = 0) {
  if (schema.nullable === true) {
    const innerSchema = { ...schema };
    delete innerSchema.nullable;
    const innerType = cppInnerType(innerSchema, modelNames);
    const tempName = `parsedOpt${depth}`;
    return [
      `${indent}if (!${valueExpression}.IsNull()) {`,
      `${indent}    ${innerType} ${tempName}{};`,
      ...renderAssignArrayItem(innerSchema, modelNames, valueExpression, tempName, `${indent}    `, depth + 1),
      `${indent}    ${targetExpression} = std::move(${tempName});`,
      `${indent}}`,
    ];
  }

  if (schema.$ref) {
    return [
      `${indent}if (${valueExpression}.IsObject())`,
      `${indent}    ${targetExpression}.Parse(${valueExpression});`,
    ];
  }

  if (schema.type === "array") {
    const nestedElementType = cppType(schema.items, modelNames);
    const iterName = `nestedItem${depth}`;
    const parsedName = `parsedNested${depth}`;
    return [
      `${indent}if (${valueExpression}.IsArray()) {`,
      `${indent}    for (auto& ${iterName} : ${valueExpression}.GetArray()) {`,
      `${indent}        ${nestedElementType} ${parsedName}{};`,
      ...renderAssignArrayItem(schema.items, modelNames, iterName, parsedName, `${indent}        `, depth + 1),
      `${indent}        ${targetExpression}.push_back(std::move(${parsedName}));`,
      `${indent}    }`,
      `${indent}}`,
    ];
  }

  switch (schema.type) {
    case "string":
      return [`${indent}${targetExpression} = ReadString(${valueExpression});`];
    case "integer":
      return [`${indent}${targetExpression} = ReadInt(${valueExpression});`];
    case "number":
      return [`${indent}${targetExpression} = ReadDouble(${valueExpression});`];
    case "boolean":
      return [`${indent}${targetExpression} = ReadBool(${valueExpression});`];
    default:
      return [`${indent}// unsupported array item schema`];
  }
}

function cppType(schema, modelNames) {
  const nullable = schema.nullable === true;
  const innerSchema = { ...schema };
  delete innerSchema.nullable;
  const innerType = cppInnerType(innerSchema, modelNames);
  return nullable ? `std::optional<${innerType}>` : innerType;
}

function cppInnerType(schema, modelNames) {
  if (schema.$ref) {
    return refName(schema.$ref);
  }

  if (schema.type === "array") {
    return `std::vector<${cppType(schema.items, modelNames)}>`;
  }

  switch (schema.type) {
    case "string":
      return "std::string";
    case "integer":
      return "int";
    case "number":
      return "double";
    case "boolean":
      return "bool";
    default:
      return "std::string";
  }
}

function refName(ref) {
  return ref.split("/").at(-1);
}

function toPascalCase(value) {
  if (value === "HMD" || value === "PP") {
    return value;
  }

  let result = value
    .replace(/[^a-zA-Z0-9]+/g, " ")
    .split(" ")
    .filter(Boolean)
    .map((part) => part.charAt(0).toUpperCase() + part.slice(1))
    .join("");

  result = result.charAt(0).toUpperCase() + result.slice(1);
  return fixAcronyms(result);
}

function toFieldName(value) {
  return toPascalCase(value);
}

function fixAcronyms(value) {
  return value
    .replace(/Hmd/g, "HMD")
    .replace(/Pp/g, "PP")
    .replace(/Bsid/g, "Bsid");
}
