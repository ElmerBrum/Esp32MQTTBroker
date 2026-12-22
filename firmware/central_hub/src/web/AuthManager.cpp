#include "AuthManager.h"

#include <esp_random.h>

namespace {

constexpr uint32_t SESSION_TTL_MS = HubAuthConfig::SESSION_TTL_SECONDS * 1000UL;
constexpr size_t TOKEN_HEX_LENGTH = 32;

}  // namespace

AuthManager::AuthManager(const char* username, const char* password)
    : username_(username != nullptr ? username : ""),
      password_(password != nullptr ? password : "") {}

bool AuthManager::validateCredentials(const String& username, const String& password) const {
    return constantTimeEquals(username, username_) && constantTimeEquals(password, password_);
}

String AuthManager::createSession() {
    const uint32_t nowMs = millis();
    size_t targetIndex = 0;
    bool foundFreeOrExpired = false;

    for (size_t i = 0; i < sessions_.size(); ++i) {
        if (!sessions_[i].active || isSlotExpired(sessions_[i], nowMs)) {
            targetIndex = i;
            foundFreeOrExpired = true;
            break;
        }
    }

    if (!foundFreeOrExpired) {
        uint32_t maxAgeMs = 0;
        for (size_t i = 0; i < sessions_.size(); ++i) {
            const uint32_t ageMs = static_cast<uint32_t>(nowMs - sessions_[i].createdAtMs);
            if (ageMs >= maxAgeMs) {
                maxAgeMs = ageMs;
                targetIndex = i;
            }
        }
    }

    const String token = generateToken();
    sessions_[targetIndex].token = token;
    sessions_[targetIndex].createdAtMs = nowMs;
    sessions_[targetIndex].active = true;
    return token;
}

bool AuthManager::isAuthenticated(const String& cookieHeader) const {
    const String token = extractCookieToken(cookieHeader);
    if (token.length() != TOKEN_HEX_LENGTH) {
        return false;
    }

    const uint32_t nowMs = millis();
    for (const SessionSlot& slot : sessions_) {
        if (!slot.active || isSlotExpired(slot, nowMs)) {
            continue;
        }
        if (constantTimeEquals(slot.token, token)) {
            return true;
        }
    }

    return false;
}

void AuthManager::revokeSession(const String& cookieHeader) {
    const String token = extractCookieToken(cookieHeader);
    if (token.isEmpty()) {
        return;
    }

    for (SessionSlot& slot : sessions_) {
        if (slot.active && constantTimeEquals(slot.token, token)) {
            slot.active = false;
            slot.token = "";
            slot.createdAtMs = 0;
        }
    }
}

String AuthManager::generateToken() {
    static constexpr char HEX_CHARS[] = "0123456789abcdef";
    char buffer[TOKEN_HEX_LENGTH + 1];
    size_t pos = 0;

    for (size_t i = 0; i < 4; ++i) {
        const uint32_t randomWord = esp_random();
        for (int shift = 28; shift >= 0; shift -= 4) {
            buffer[pos++] = HEX_CHARS[(randomWord >> shift) & 0x0FU];
        }
    }

    buffer[TOKEN_HEX_LENGTH] = '\0';
    return String(buffer);
}

String AuthManager::extractCookieToken(const String& cookieHeader) {
    if (cookieHeader.isEmpty()) {
        return "";
    }

    const String targetName(HubAuthConfig::SESSION_COOKIE_NAME);
    int start = 0;
    const int headerLen = static_cast<int>(cookieHeader.length());

    while (start < headerLen) {
        int semi = cookieHeader.indexOf(';', start);
        if (semi < 0) {
            semi = headerLen;
        }

        String pair = cookieHeader.substring(start, semi);
        pair.trim();

        const int eq = pair.indexOf('=');
        if (eq > 0) {
            String key = pair.substring(0, eq);
            key.trim();
            if (key == targetName) {
                String value = pair.substring(eq + 1);
                value.trim();
                return value;
            }
        }

        start = semi + 1;
    }

    return "";
}

bool AuthManager::constantTimeEquals(const String& lhs, const String& rhs) {
    if (lhs.length() != rhs.length()) {
        return false;
    }

    uint8_t diff = 0;
    const size_t len = static_cast<size_t>(lhs.length());
    for (size_t i = 0; i < len; ++i) {
        diff |= static_cast<uint8_t>(lhs.charAt(i)) ^ static_cast<uint8_t>(rhs.charAt(i));
    }

    return diff == 0;
}

bool AuthManager::isSlotExpired(const SessionSlot& slot, uint32_t nowMs) {
    return static_cast<uint32_t>(nowMs - slot.createdAtMs) >= SESSION_TTL_MS;
}
