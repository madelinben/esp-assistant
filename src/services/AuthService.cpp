/**
 * @file AuthService.cpp
 * @brief Implementation of AuthService
 */

#include "services/AuthService.h"
#include "services/DatabaseService.h"
#include "config/Config.h"
#include "utils/CryptoUtils.h"

AuthService& AuthService::getInstance() {
    static AuthService instance;
    return instance;
}

AuthService::AuthService()
    : m_currentUser(nullptr)
    , m_isAuthenticated(false)
    , m_session() {
}

AuthService::~AuthService() {
    logout();
}

bool AuthService::init() {
    DEBUG_PRINTLN("[AuthService] Initializing...");

    // Ensure database is initialized
    if (!DatabaseService::getInstance().init()) {
        DEBUG_PRINTLN("[AuthService] ERROR: Database not initialized");
        return false;
    }

    DEBUG_PRINTLN("[AuthService] Initialized successfully");
    return true;
}

bool AuthService::login(int userId) {
    DEBUG_PRINTF("[AuthService] Attempting login for user ID: %d\n", userId);

    // Check if locked out
    if (isLocked(userId)) {
        DEBUG_PRINTF("[AuthService] User %d is locked out\n", userId);
        return false;
    }

    // Logout current user if any
    if (m_isAuthenticated) {
        logout();
    }

    // Get user from database
    User* user = DatabaseService::getInstance().getUserById(userId);
    if (!user) {
        DEBUG_PRINTF("[AuthService] ERROR: User not found: %d\n", userId);
        return false;
    }

    if (!user->isValid()) {
        DEBUG_PRINTF("[AuthService] ERROR: Invalid user: %d\n", userId);
        delete user;
        return false;
    }

    // Set current user
    m_currentUser = user;
    m_currentUser->setActive(true);
    m_isAuthenticated = true;

    // Start session
    m_session.start(userId);
    m_session.clearFailedAttempts();

    DEBUG_PRINTF("[AuthService] Login successful: %s (ID: %d)\n",
                 m_currentUser->getUsername().c_str(), userId);

    return true;
}

void AuthService::logout() {
    if (!m_isAuthenticated) {
        return;
    }

    DEBUG_PRINTLN("[AuthService] Logging out...");

    // End session
    m_session.end();

    if (m_currentUser) {
        m_currentUser->setActive(false);
        delete m_currentUser;
        m_currentUser = nullptr;
    }

    m_isAuthenticated = false;

    DEBUG_PRINTLN("[AuthService] Logout successful");
}

User* AuthService::getCurrentUser() {
    return m_currentUser;
}

bool AuthService::isAuthenticated() const {
    return m_isAuthenticated && m_currentUser != nullptr && m_session.isValid();
}

int AuthService::getCurrentUserId() const {
    if (m_isAuthenticated && m_currentUser) {
        return m_currentUser->getId();
    }
    return -1;
}

// ========================================
// PIN-based authentication
// ========================================

bool AuthService::validatePin(int userId, const char* pin) {
    DEBUG_PRINTF("[AuthService] Validating PIN for user %d\n", userId);

    // Check if locked out
    if (isLocked(userId)) {
        DEBUG_PRINTLN("[AuthService] User is locked out");
        return false;
    }

    // Get stored PIN hash and salt from database
    String storedHash = DatabaseService::getInstance().getUserPinHash(userId);
    String storedSalt = DatabaseService::getInstance().getUserPinSalt(userId);

    if (storedHash.isEmpty() || storedSalt.isEmpty()) {
        DEBUG_PRINTLN("[AuthService] No PIN configured for user");
        return false;
    }

    // Compare hashes
    if (compareHash(pin, storedHash.c_str(), storedSalt.c_str())) {
        DEBUG_PRINTLN("[AuthService] PIN validation successful");
        clearFailedAttempts(userId);
        return true;
    }

    // Record failed attempt
    recordFailedAttempt(userId);
    DEBUG_PRINTLN("[AuthService] PIN validation failed");
    return false;
}

bool AuthService::setPin(int userId, const char* pin) {
    DEBUG_PRINTF("[AuthService] Setting PIN for user %d\n", userId);

    // Validate PIN format (4 digits)
    if (strlen(pin) != PIN_LENGTH) {
        DEBUG_PRINTLN("[AuthService] Invalid PIN length");
        return false;
    }

    for (int i = 0; i < PIN_LENGTH; i++) {
        if (!isdigit(pin[i])) {
            DEBUG_PRINTLN("[AuthService] PIN must be digits only");
            return false;
        }
    }

    // Generate salt and hash
    String salt = generateSalt();
    String hash = hashPin(pin, salt.c_str());

    // Store in database
    bool success = DatabaseService::getInstance().setUserPin(userId, hash, salt);

    if (success) {
        DEBUG_PRINTLN("[AuthService] PIN set successfully");
    } else {
        DEBUG_PRINTLN("[AuthService] Failed to set PIN");
    }

    return success;
}

bool AuthService::hasPin(int userId) const {
    String hash = DatabaseService::getInstance().getUserPinHash(userId);
    return !hash.isEmpty();
}

// ========================================
// Lockout management
// ========================================

bool AuthService::isLocked(int userId) const {
    // For now, use session lockout state
    // TODO: Implement per-user lockout tracking if needed
    return m_session.isLocked();
}

int AuthService::getRemainingLockSeconds(int userId) const {
    return m_session.getRemainingLockSeconds();
}

void AuthService::recordFailedAttempt(int userId) {
    m_session.recordFailedAttempt();
}

void AuthService::clearFailedAttempts(int userId) {
    m_session.clearFailedAttempts();
}

// ========================================
// Session management
// ========================================

void AuthService::refreshSession() {
    m_session.refresh();
}

bool AuthService::isSessionExpired() const {
    return m_session.isExpired();
}

// ========================================
// PIN hashing helpers
// ========================================

String AuthService::hashPin(const char* pin, const char* salt) {
    // Use CryptoUtils for hashing
    return CryptoUtils::hashWithSalt(pin, salt);
}

String AuthService::generateSalt() {
    return CryptoUtils::generateSaltString(16);
}

bool AuthService::compareHash(const char* input, const char* storedHash, const char* salt) {
    String inputHash = hashPin(input, salt);

    DEBUG_PRINTF("[AuthService] Input PIN: '%s'\n", input);
    DEBUG_PRINTF("[AuthService] Salt: '%s'\n", salt);
    DEBUG_PRINTF("[AuthService] Computed hash: '%s'\n", inputHash.c_str());
    DEBUG_PRINTF("[AuthService] Stored hash:   '%s'\n", storedHash);
    DEBUG_PRINTF("[AuthService] Match: %s\n", inputHash.equals(storedHash) ? "YES" : "NO");

    return inputHash.equals(storedHash);
}
