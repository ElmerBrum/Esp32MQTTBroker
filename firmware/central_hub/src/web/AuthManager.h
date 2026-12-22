#pragma once

#include <Arduino.h>
#include <array>
#include <cstddef>
#include <cstdint>

#include "../../config.h"

class AuthManager {
public:
    AuthManager(const char* username, const char* password);

    bool validateCredentials(const String& username, const String& password) const;
    String createSession();
    bool isAuthenticated(const String& cookieHeader) const;
    void revokeSession(const String& cookieHeader);

private:
    struct SessionSlot {
        String token;
        uint32_t createdAtMs = 0;
        bool active = false;
    };

    String username_;
    String password_;
    std::array<SessionSlot, HubAuthConfig::MAX_SESSIONS> sessions_;

    static String generateToken();
    static String extractCookieToken(const String& cookieHeader);
    static bool constantTimeEquals(const String& lhs, const String& rhs);
    static bool isSlotExpired(const SessionSlot& slot, uint32_t nowMs);
};
