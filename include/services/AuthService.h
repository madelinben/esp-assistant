/**
 * @file AuthService.h
 * @brief Authentication service - MVC Service Layer
 * 
 * Manages user authentication, session management, and multi-user support.
 * Part of MVC architecture - Service layer.
 */

#ifndef AUTH_SERVICE_H
#define AUTH_SERVICE_H

#include <Arduino.h>
#include "models/User.h"
#include "models/UserSession.h"

/**
 * @class AuthService
 * @brief Singleton service for user authentication
 * 
 * Features:
 * - User login/logout
 * - PIN-based authentication
 * - Session management with timeout
 * - Lockout after failed attempts
 * - Multi-user support
 */
class AuthService {
public:
    /**
     * @brief Get singleton instance
     */
    static AuthService& getInstance();

    /**
     * @brief Initialize authentication service
     * @return true if successful
     */
    bool init();

    // ========================================
    // Session-based login (existing)
    // ========================================
    
    /**
     * @brief Login user by ID (session-based, no PIN)
     * @param userId User ID
     * @return true if successful
     */
    bool login(int userId);

    /**
     * @brief Logout current user
     */
    void logout();

    /**
     * @brief Get current logged-in user
     * @return Pointer to current user or nullptr
     */
    User* getCurrentUser();

    /**
     * @brief Check if user is authenticated
     * @return true if user is logged in
     */
    bool isAuthenticated() const;

    /**
     * @brief Get current user ID
     * @return User ID or -1 if not authenticated
     */
    int getCurrentUserId() const;

    // ========================================
    // PIN-based authentication (new)
    // ========================================
    
    /**
     * @brief Validate user PIN
     * @param userId User ID
     * @param pin 4-digit PIN string
     * @return true if PIN is correct
     */
    bool validatePin(int userId, const char* pin);
    
    /**
     * @brief Set user PIN
     * @param userId User ID
     * @param pin 4-digit PIN string
     * @return true if successful
     */
    bool setPin(int userId, const char* pin);
    
    /**
     * @brief Check if user has a PIN set
     * @param userId User ID
     * @return true if user has PIN configured
     */
    bool hasPin(int userId) const;
    
    // ========================================
    // Lockout management
    // ========================================
    
    /**
     * @brief Check if user is locked out
     * @param userId User ID
     * @return true if locked out
     */
    bool isLocked(int userId) const;
    
    /**
     * @brief Get remaining lockout seconds
     * @param userId User ID
     * @return Seconds remaining, 0 if not locked
     */
    int getRemainingLockSeconds(int userId) const;
    
    /**
     * @brief Record a failed PIN attempt
     * @param userId User ID
     */
    void recordFailedAttempt(int userId);
    
    /**
     * @brief Clear failed attempts for user
     * @param userId User ID
     */
    void clearFailedAttempts(int userId);
    
    // ========================================
    // Session management
    // ========================================
    
    /**
     * @brief Get current session
     * @return Reference to session object
     */
    UserSession& getSession() { return m_session; }
    
    /**
     * @brief Refresh session activity timestamp
     */
    void refreshSession();
    
    /**
     * @brief Check if session has expired
     * @return true if expired
     */
    bool isSessionExpired() const;

private:
    AuthService();
    ~AuthService();
    AuthService(const AuthService&) = delete;
    AuthService& operator=(const AuthService&) = delete;

    // PIN hashing helpers
    String hashPin(const char* pin, const char* salt);
    String generateSalt();
    bool compareHash(const char* input, const char* storedHash, const char* salt);

    User* m_currentUser;
    bool m_isAuthenticated;
    UserSession m_session;
};

#endif // AUTH_SERVICE_H


