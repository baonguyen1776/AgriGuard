#include "controllers/BuzzerController.h"

#include <cmath>
#include <cstring>

#include "AppConfig.h"
#include "cJSON.h"

namespace {
bool isPositiveInteger(const cJSON* value, double maximum) {
    return cJSON_IsNumber(value) && std::isfinite(value->valuedouble) &&
           value->valuedouble > 0 && value->valuedouble <= maximum &&
           std::floor(value->valuedouble) == value->valuedouble;
}
}  // namespace

BuzzerController::BuzzerController(BuzzerActuator& buzzer, uint32_t maxDurationMs)
    : buzzer_(buzzer), maxDurationMs_(maxDurationMs) {}

BuzzerController::CommandResult BuzzerController::handleCommand(
    const uint8_t* payload, size_t length, uint64_t nowEpochMs, uint32_t nowMs, uint64_t* issuedAtMs) {
    if (issuedAtMs) *issuedAtMs = 0;
    if (!payload || length == 0 || length > AppConfig::Mqtt::kMaxPayloadBytes ||
        std::memchr(payload, '\0', length)) {
        return CommandResult::Invalid;
    }
    char json[AppConfig::Mqtt::kMaxPayloadBytes + 1];
    std::memcpy(json, payload, length);
    json[length] = '\0';
    // Escaped NUL would truncate cJSON's C strings (e.g. ON\u0000bad).
    if (std::strstr(json, "\\u0000")) return CommandResult::Invalid;
    cJSON* root = cJSON_ParseWithLengthOpts(json, length + 1, nullptr, true);
    if (!root) return CommandResult::Invalid;

    const cJSON* action = cJSON_GetObjectItemCaseSensitive(root, "action");
    const cJSON* issued = cJSON_GetObjectItemCaseSensitive(root, "issuedAtMs");
    const cJSON* ttl = cJSON_GetObjectItemCaseSensitive(root, "ttlMs");
    int fields = 0;
    for (const cJSON* item = root->child; item; item = item->next) ++fields;
    // Exactly three known fields also rejects duplicate keys and ambiguous commands.
    const bool valid = cJSON_IsObject(root) && fields == 3 && cJSON_IsString(action) &&
        (std::strcmp(action->valuestring, "ON") == 0 ||
         std::strcmp(action->valuestring, "OFF") == 0) &&
        isPositiveInteger(issued, 9007199254740991.0) &&
        isPositiveInteger(ttl, AppConfig::Mqtt::kMaxCommandTtlMs);
    if (!valid) {
        cJSON_Delete(root);
        return CommandResult::Invalid;
    }
    const bool on = std::strcmp(action->valuestring, "ON") == 0;
    const uint64_t issuedMs = static_cast<uint64_t>(issued->valuedouble);
    if (issuedAtMs) *issuedAtMs = issuedMs;
    const uint64_t ttlMs = static_cast<uint64_t>(ttl->valuedouble);
    cJSON_Delete(root);

    if (nowEpochMs < AppConfig::Mqtt::kEarliestEpochMs) {
        // OFF vẫn cho phép dừng còi khi chưa đồng bộ NTP; ON bị từ chối.
        if (on) return CommandResult::TimeNotSynced;
    } else {
        if (issuedMs > nowEpochMs + AppConfig::Mqtt::kClockSkewToleranceMs) {
            return CommandResult::Invalid;
        }
        if (nowEpochMs >= issuedMs && nowEpochMs - issuedMs >= ttlMs) {
            return CommandResult::Expired;
        }
    }
    return applyCommand(on, nowMs) ? CommandResult::Accepted : CommandResult::Invalid;
}

const char* BuzzerController::commandReason(CommandResult result) {
    switch (result) {
        case CommandResult::Accepted: return "CMD_ACCEPTED";
        case CommandResult::Expired: return "CMD_EXPIRED";
        case CommandResult::TimeNotSynced: return "TIME_NOT_SYNCED";
        default: return "CMD_INVALID";
    }
}

bool BuzzerController::applyCommand(bool turnOn, uint32_t nowMs) {
    if (!turnOn) {
        buzzer_.setOn(false);
        return true;
    }
    // ON lặp không kéo dài chu kỳ đang kêu.
    if (buzzer_.isOn()) {
        return true;
    }
    buzzer_.setOn(true);
    if (!buzzer_.isOn()) {
        return false;
    }
    startedAtMs_ = nowMs;
    return true;
}

bool BuzzerController::update(uint32_t nowMs) {
    if (!buzzer_.isOn()) {
        return false;
    }
    if ((nowMs - startedAtMs_) >= maxDurationMs_) {
        buzzer_.setOn(false);
        return true;
    }
    return false;
}
