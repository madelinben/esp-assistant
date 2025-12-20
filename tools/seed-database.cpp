/**
 * @file seed-database.cpp
 * @brief Cross-platform database seeding tool for ESP32 Assistant
 *
 * Compiles on Windows/Linux/macOS
 * Usage:
 *   seed-database --init                                    # Initialize schema
 *   seed-database --user admin --password pass123           # Create user
 *   seed-database --user-id 1 --app spotify --token XXX    # Add app credentials
 */

#include <iostream>
#include <string>
#include <cstring>
#include <ctime>
#include <vector>
#include <sstream>
#include <iomanip>

// SQLite3 header
#ifdef _WIN32
    #include <sqlite3.h>  // Use system SQLite on Windows
#else
    #include <sqlite3.h>
#endif

// Simple command-line argument parser
struct Args {
    bool init = false;
    bool createUser = false;
    bool addApp = false;
    bool listUsers = false;
    bool help = false;

    std::string username;
    std::string password;
    std::string displayName;
    int userId = 0;
    std::string appName;
    std::string credentialKey;
    std::string credentialValue;
    std::string credentialType = "api_token";
    std::string dbPath = "data/database/assistant.db";
    std::string schemaPath = "data/schema.sql";
};

// Colors for console output
#ifdef _WIN32
    #define COLOR_RESET   ""
    #define COLOR_RED     ""
    #define COLOR_GREEN   ""
    #define COLOR_YELLOW  ""
    #define COLOR_BLUE    ""
#else
    #define COLOR_RESET   "\033[0m"
    #define COLOR_RED     "\033[31m"
    #define COLOR_GREEN   "\033[32m"
    #define COLOR_YELLOW  "\033[33m"
    #define COLOR_BLUE    "\033[34m"
#endif

// Utility functions
void printSuccess(const std::string& msg) {
    std::cout << COLOR_GREEN << "✔ " << msg << COLOR_RESET << std::endl;
}

void printError(const std::string& msg) {
    std::cerr << COLOR_RED << "✖ " << msg << COLOR_RESET << std::endl;
}

void printWarning(const std::string& msg) {
    std::cout << COLOR_YELLOW << "⚠ " << msg << COLOR_RESET << std::endl;
}

void printInfo(const std::string& msg) {
    std::cout << COLOR_BLUE << "ℹ " << msg << COLOR_RESET << std::endl;
}

// Simple SHA256 hash (placeholder - use proper crypto in production)
std::string simpleHash(const std::string& input, const std::string& salt) {
    // This is a PLACEHOLDER - in production, use a proper crypto library
    // For now, just do a simple XOR-based hash for demonstration
    std::string combined = input + salt;
    unsigned long hash = 5381;
    for (char c : combined) {
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    }

    std::stringstream ss;
    ss << std::hex << std::setfill('0') << std::setw(16) << hash;
    return ss.str();
}

// Generate a simple salt
std::string generateSalt() {
    time_t now = time(nullptr);
    std::stringstream ss;
    ss << now << rand();
    return simpleHash(ss.str(), "salt");
}

// Simple Base64 encoding (placeholder encryption)
std::string base64Encode(const std::string& input) {
    static const char* base64_chars =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789+/";

    std::string ret;
    int i = 0;
    int j = 0;
    unsigned char char_array_3[3];
    unsigned char char_array_4[4];
    const unsigned char* bytes_to_encode = (const unsigned char*)input.c_str();
    int in_len = input.length();

    while (in_len--) {
        char_array_3[i++] = *(bytes_to_encode++);
        if (i == 3) {
            char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
            char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
            char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
            char_array_4[3] = char_array_3[2] & 0x3f;

            for(i = 0; i < 4; i++)
                ret += base64_chars[char_array_4[i]];
            i = 0;
        }
    }

    if (i) {
        for(j = i; j < 3; j++)
            char_array_3[j] = '\0';

        char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
        char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
        char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);

        for (j = 0; j < i + 1; j++)
            ret += base64_chars[char_array_4[j]];

        while((i++ < 3))
            ret += '=';
    }

    return ret;
}

// Generate IV (initialization vector)
std::string generateIV() {
    std::stringstream ss;
    for (int i = 0; i < 32; i++) {
        ss << std::hex << (rand() % 16);
    }
    return ss.str();
}

// Read entire file into string
std::string readFile(const std::string& path) {
    FILE* file = fopen(path.c_str(), "r");
    if (!file) {
        return "";
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);

    std::string content(size, '\0');
    fread(&content[0], 1, size, file);
    fclose(file);

    return content;
}

// Execute SQL from file
bool executeSQLFile(sqlite3* db, const std::string& path) {
    std::string sql = readFile(path);
    if (sql.empty()) {
        printError("Could not read schema file: " + path);
        return false;
    }

    char* errMsg = nullptr;
    int rc = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);

    if (rc != SQLITE_OK) {
        printError("SQL error: " + std::string(errMsg));
        sqlite3_free(errMsg);
        return false;
    }

    return true;
}

// Initialize database with schema
bool initDatabase(const Args& args) {
    printInfo("Initializing database: " + args.dbPath);

    // Create directory if needed
    #ifdef _WIN32
        system(("mkdir data\\database 2>nul").c_str());
    #else
        system("mkdir -p data/database 2>/dev/null");
    #endif

    sqlite3* db;
    int rc = sqlite3_open(args.dbPath.c_str(), &db);

    if (rc != SQLITE_OK) {
        printError("Cannot open database: " + std::string(sqlite3_errmsg(db)));
        return false;
    }

    // Execute schema
    if (!executeSQLFile(db, args.schemaPath)) {
        sqlite3_close(db);
        return false;
    }

    sqlite3_close(db);
    printSuccess("Database initialized successfully!");
    return true;
}

// Create a user
bool createUser(const Args& args) {
    if (args.username.empty() || args.password.empty()) {
        printError("Username and password are required!");
        return false;
    }

    printInfo("Creating user: " + args.username);

    sqlite3* db;
    int rc = sqlite3_open(args.dbPath.c_str(), &db);

    if (rc != SQLITE_OK) {
        printError("Cannot open database: " + std::string(sqlite3_errmsg(db)));
        return false;
    }

    // Generate salt and hash password
    std::string salt = generateSalt();
    std::string passwordHash = simpleHash(args.password, salt);
    std::string displayName = args.displayName.empty() ? args.username : args.displayName;
    time_t now = time(nullptr);

    // Insert user
    std::string sql = "INSERT INTO users (username, password_hash, password_salt, display_name, created_at, is_active) "
                      "VALUES (?, ?, ?, ?, ?, 1);";

    sqlite3_stmt* stmt;
    rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        printError("SQL prepare error: " + std::string(sqlite3_errmsg(db)));
        sqlite3_close(db);
        return false;
    }

    sqlite3_bind_text(stmt, 1, args.username.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, passwordHash.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, salt.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, displayName.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 5, now);

    rc = sqlite3_step(stmt);

    if (rc != SQLITE_DONE) {
        printError("Failed to create user: " + std::string(sqlite3_errmsg(db)));
        sqlite3_finalize(stmt);
        sqlite3_close(db);
        return false;
    }

    int userId = sqlite3_last_insert_rowid(db);
    sqlite3_finalize(stmt);

    // Enable default apps (settings)
    sql = "INSERT INTO user_apps (user_id, app_id, is_enabled, display_order, added_at) "
          "VALUES (?, (SELECT id FROM apps WHERE app_name='settings'), 1, 0, ?);";

    sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
    sqlite3_bind_int(stmt, 1, userId);
    sqlite3_bind_int64(stmt, 2, now);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    sqlite3_close(db);

    printSuccess("User created successfully!");
    printInfo("User ID: " + std::to_string(userId));
    printInfo("Username: " + args.username);

    return true;
}

// Add app credential
bool addAppCredential(const Args& args) {
    if (args.userId <= 0 || args.appName.empty() || args.credentialKey.empty() || args.credentialValue.empty()) {
        printError("user-id, app, key, and value are required!");
        return false;
    }

    printInfo("Adding " + args.credentialKey + " for " + args.appName);

    sqlite3* db;
    int rc = sqlite3_open(args.dbPath.c_str(), &db);

    if (rc != SQLITE_OK) {
        printError("Cannot open database: " + std::string(sqlite3_errmsg(db)));
        return false;
    }

    // Get app ID
    std::string sql = "SELECT id FROM apps WHERE app_name=?;";
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, args.appName.c_str(), -1, SQLITE_TRANSIENT);

    int appId = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        appId = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);

    if (appId == 0) {
        printError("App not found: " + args.appName);
        sqlite3_close(db);
        return false;
    }

    // Encrypt value (Base64 placeholder)
    std::string encryptedValue = base64Encode(args.credentialValue);
    std::string iv = generateIV();
    time_t now = time(nullptr);

    // Insert or replace credential
    sql = "INSERT OR REPLACE INTO app_credentials "
          "(user_id, app_id, credential_type, credential_key, credential_value, encryption_iv, created_at, updated_at) "
          "VALUES (?, ?, ?, ?, ?, ?, ?, ?);";

    sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
    sqlite3_bind_int(stmt, 1, args.userId);
    sqlite3_bind_int(stmt, 2, appId);
    sqlite3_bind_text(stmt, 3, args.credentialType.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, args.credentialKey.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, encryptedValue.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, iv.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 7, now);
    sqlite3_bind_int64(stmt, 8, now);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        printError("Failed to add credential: " + std::string(sqlite3_errmsg(db)));
        sqlite3_close(db);
        return false;
    }

    // Enable app for user if not already
    sql = "INSERT OR IGNORE INTO user_apps (user_id, app_id, is_enabled, display_order, added_at) "
          "VALUES (?, ?, 1, (SELECT COALESCE(MAX(display_order), 0) + 1 FROM user_apps WHERE user_id=?), ?);";

    sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
    sqlite3_bind_int(stmt, 1, args.userId);
    sqlite3_bind_int(stmt, 2, appId);
    sqlite3_bind_int(stmt, 3, args.userId);
    sqlite3_bind_int64(stmt, 4, now);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    sqlite3_close(db);
    printSuccess("Credential added successfully!");

    return true;
}

// List all users
bool listUsers(const Args& args) {
    sqlite3* db;
    int rc = sqlite3_open(args.dbPath.c_str(), &db);

    if (rc != SQLITE_OK) {
        printError("Cannot open database: " + std::string(sqlite3_errmsg(db)));
        return false;
    }

    std::string sql = "SELECT id, username, display_name, created_at, is_active FROM users;";
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);

    std::cout << "\n" << COLOR_BLUE << "Users in database:" << COLOR_RESET << std::endl;
    std::cout << "──────────────────────────────────────────────" << std::endl;

    bool hasUsers = false;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        hasUsers = true;
        int id = sqlite3_column_int(stmt, 0);
        const char* username = (const char*)sqlite3_column_text(stmt, 1);
        const char* displayName = (const char*)sqlite3_column_text(stmt, 2);
        int64_t created = sqlite3_column_int64(stmt, 3);
        int isActive = sqlite3_column_int(stmt, 4);

        std::cout << COLOR_GREEN << "ID: " << id << COLOR_RESET << std::endl;
        std::cout << "  Username: " << username << std::endl;
        std::cout << "  Display Name: " << displayName << std::endl;
        std::cout << "  Active: " << (isActive ? "Yes" : "No") << std::endl;
        std::cout << "──────────────────────────────────────────────" << std::endl;
    }

    if (!hasUsers) {
        printWarning("No users found. Create one with: --user <username> --password <password>");
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);

    return true;
}

// Print help
void printHelp() {
    std::cout << "\n" << COLOR_BLUE << "ESP32 Assistant Database Seeding Tool" << COLOR_RESET << std::endl;
    std::cout << "====================================\n" << std::endl;

    std::cout << COLOR_GREEN << "Initialize Database:" << COLOR_RESET << std::endl;
    std::cout << "  seed-database --init\n" << std::endl;

    std::cout << COLOR_GREEN << "Create User:" << COLOR_RESET << std::endl;
    std::cout << "  seed-database --user <username> --password <password>" << std::endl;
    std::cout << "  seed-database --user admin --password SecurePass123 --display-name \"Admin User\"\n" << std::endl;

    std::cout << COLOR_GREEN << "Add App Credential:" << COLOR_RESET << std::endl;
    std::cout << "  seed-database --user-id <id> --app <app_name> --key <key> --value <value>" << std::endl;
    std::cout << "  seed-database --user-id 1 --app spotify --key client_id --value YOUR_CLIENT_ID" << std::endl;
    std::cout << "  seed-database --user-id 1 --app slack --key bot_token --value xoxb-YOUR_TOKEN\n" << std::endl;

    std::cout << COLOR_GREEN << "List Users:" << COLOR_RESET << std::endl;
    std::cout << "  seed-database --list-users\n" << std::endl;

    std::cout << COLOR_GREEN << "Available Apps:" << COLOR_RESET << std::endl;
    std::cout << "  • spotify      (keys: client_id, client_secret, access_token, refresh_token)" << std::endl;
    std::cout << "  • slack        (keys: bot_token, user_token, app_token, signing_secret)" << std::endl;
    std::cout << "  • home_assistant (keys: access_token, server_url)" << std::endl;
    std::cout << "  • weather      (keys: api_key)" << std::endl;
    std::cout << "  • calendar     (keys: api_key, access_token)\n" << std::endl;

    std::cout << COLOR_YELLOW << "Note:" << COLOR_RESET << " Encryption is currently Base64 (placeholder)." << std::endl;
    std::cout << "      Implement proper AES-256-CBC encryption before production use.\n" << std::endl;
}

// Parse command-line arguments
Args parseArgs(int argc, char* argv[]) {
    Args args;

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];

        if (arg == "--init") {
            args.init = true;
        } else if (arg == "--user" && i + 1 < argc) {
            args.createUser = true;
            args.username = argv[++i];
        } else if (arg == "--password" && i + 1 < argc) {
            args.password = argv[++i];
        } else if (arg == "--display-name" && i + 1 < argc) {
            args.displayName = argv[++i];
        } else if (arg == "--user-id" && i + 1 < argc) {
            args.addApp = true;
            args.userId = std::stoi(argv[++i]);
        } else if (arg == "--app" && i + 1 < argc) {
            args.appName = argv[++i];
        } else if (arg == "--key" && i + 1 < argc) {
            args.credentialKey = argv[++i];
        } else if (arg == "--value" && i + 1 < argc) {
            args.credentialValue = argv[++i];
        } else if (arg == "--type" && i + 1 < argc) {
            args.credentialType = argv[++i];
        } else if (arg == "--db" && i + 1 < argc) {
            args.dbPath = argv[++i];
        } else if (arg == "--schema" && i + 1 < argc) {
            args.schemaPath = argv[++i];
        } else if (arg == "--list-users") {
            args.listUsers = true;
        } else if (arg == "--help" || arg == "-h") {
            args.help = true;
        }
    }

    return args;
}

// Main function
int main(int argc, char* argv[]) {
    srand(time(nullptr));

    if (argc < 2) {
        printHelp();
        return 0;
    }

    Args args = parseArgs(argc, argv);

    if (args.help) {
        printHelp();
        return 0;
    }

    if (args.init) {
        return initDatabase(args) ? 0 : 1;
    }

    if (args.createUser) {
        return createUser(args) ? 0 : 1;
    }

    if (args.addApp) {
        return addAppCredential(args) ? 0 : 1;
    }

    if (args.listUsers) {
        return listUsers(args) ? 0 : 1;
    }

    printError("No action specified. Use --help for usage information.");
    return 1;
}
