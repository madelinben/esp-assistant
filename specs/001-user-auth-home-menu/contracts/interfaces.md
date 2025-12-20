# Interface Contracts: User Authentication & Home Menu

**Feature**: 001-user-auth-home-menu  
**Date**: 2025-12-20

## View Interfaces

### PageView (Base Class)

All page views implement this interface.

```cpp
class PageView {
public:
    virtual ~PageView() = default;
    
    // Lifecycle
    virtual void onEnter() = 0;      // Called when view becomes active
    virtual void onExit() = 0;       // Called when view is replaced
    
    // Frame loop
    virtual void update() = 0;       // Called each frame for logic
    virtual void render() = 0;       // Called each frame for drawing
    
    // Input
    virtual void handleTouch(TouchEvent event) = 0;
    
    // Identification
    virtual const char* getName() const = 0;
};
```

### LoginView

```cpp
class LoginView : public PageView {
public:
    LoginView();
    ~LoginView();
    
    void onEnter() override;
    void onExit() override;
    void update() override;
    void render() override;
    void handleTouch(TouchEvent event) override;
    const char* getName() const override { return "Login"; }
    
private:
    void loadUserProfile();
    void drawProfileImage();
    void drawUsername();
    void onProfileTapped();
    
    User* m_user;
    uint16_t* m_profileBitmap;  // Cached profile image
    bool m_useDefaultIcon;
};
```

### PinEntryView

```cpp
class PinEntryView : public PageView {
public:
    PinEntryView(int userId);
    ~PinEntryView();
    
    void onEnter() override;
    void onExit() override;
    void update() override;
    void render() override;
    void handleTouch(TouchEvent event) override;
    const char* getName() const override { return "PinEntry"; }
    
private:
    void drawNumberPad();
    void drawPinDots();
    void onDigitPressed(int digit);
    void onDeletePressed();
    void onConfirmPressed();
    void validatePin();
    void showError();
    void showSuccess();
    
    int m_userId;
    char m_enteredPin[5];  // 4 digits + null
    int m_pinLength;
    int m_failedAttempts;
    bool m_isLocked;
    unsigned long m_lockExpiry;
};
```

### HomeMenuView

```cpp
class HomeMenuView : public PageView {
public:
    HomeMenuView();
    ~HomeMenuView();
    
    void onEnter() override;
    void onExit() override;
    void update() override;
    void render() override;
    void handleTouch(TouchEvent event) override;
    const char* getName() const override { return "HomeMenu"; }
    
private:
    void loadUserApps();
    void loadAppIcons();
    void drawHexagonalGrid();
    void drawAppIcon(int index, int x, int y, int size);
    void onAppTapped(int appIndex);
    void handleDrag(int deltaX, int deltaY);
    void snapToNearestApp();
    Point getAppPosition(int index);
    int getAppAtPosition(int x, int y);
    
    std::vector<App*> m_apps;
    std::map<std::string, uint16_t*> m_iconCache;
    int m_centerAppIndex;
    float m_scrollOffsetX;
    float m_scrollOffsetY;
    bool m_isDragging;
    Point m_dragStart;
};
```

---

## Controller Interfaces

### AuthController

```cpp
class AuthController {
public:
    static AuthController& getInstance();
    
    // Authentication
    bool validatePin(int userId, const char* pin);
    bool isAuthenticated() const;
    int getAuthenticatedUserId() const;
    void logout();
    
    // Lockout
    bool isLocked(int userId) const;
    int getRemainingLockSeconds(int userId) const;
    void recordFailedAttempt(int userId);
    void clearFailedAttempts(int userId);
    
    // Session
    void startSession(int userId);
    void endSession();
    bool isSessionExpired() const;
    void refreshSession();
    
private:
    AuthController();
    UserSession m_session;
    static const int MAX_ATTEMPTS = 3;
    static const int LOCKOUT_SECONDS = 30;
};
```

### NavigationController (Extension)

```cpp
class NavigationController {
public:
    static NavigationController& getInstance();
    
    // Stack operations
    void push(PageView* view);
    void pop();
    void popToRoot();
    void replace(PageView* view);
    
    // Access
    PageView* current() const;
    int stackDepth() const;
    bool canGoBack() const;
    
    // Registration
    void setHomeView(PageView* home);
    void registerAppView(const char* appName, PageView* (*factory)());
    
    // Navigation
    void navigateTo(const char* route);
    void navigateToApp(const char* appName);
    void navigateBack();
    void navigateHome();
    
private:
    NavigationController();
    std::vector<PageView*> m_viewStack;
    PageView* m_homeView;
    std::map<std::string, PageView* (*)()> m_appFactories;
};
```

---

## Service Interfaces

### AuthService (Extension)

```cpp
class AuthService {
public:
    static AuthService& getInstance();
    
    // Existing methods
    bool login(int userId, const char* password);
    bool login(int userId);  // Session-based
    void logout();
    bool isLoggedIn() const;
    int getCurrentUserId() const;
    
    // New PIN methods
    bool validatePin(int userId, const char* pin);
    bool setPin(int userId, const char* pin);
    bool hasPin(int userId) const;
    
private:
    AuthService();
    
    // Hashing
    String hashPin(const char* pin, const char* salt);
    String generateSalt();
    bool compareHash(const char* input, const char* storedHash, const char* salt);
    
    int m_currentUserId;
    bool m_isLoggedIn;
};
```

---

## Touch Events

```cpp
enum class TouchEvent {
    NONE,
    TAP,
    DOUBLE_TAP,
    LONG_PRESS,
    DRAG_START,
    DRAG_MOVE,
    DRAG_END,
    SWIPE_UP,
    SWIPE_DOWN,
    SWIPE_LEFT,
    SWIPE_RIGHT
};

struct TouchPoint {
    int16_t x;
    int16_t y;
    bool isPressed;
    unsigned long timestamp;
};
```

---

## Constants

```cpp
// Display
#define SCREEN_WIDTH 360
#define SCREEN_HEIGHT 360
#define SCREEN_CENTER_X 180
#define SCREEN_CENTER_Y 180

// Home Menu Grid
#define CENTER_ICON_SIZE 80
#define RING1_ICON_SIZE 60
#define RING2_ICON_SIZE 50
#define RING1_RADIUS 90
#define RING2_RADIUS 160
#define RING1_COUNT 6
#define RING2_COUNT 12

// PIN Entry
#define PIN_LENGTH 4
#define MAX_PIN_ATTEMPTS 3
#define LOCKOUT_DURATION_MS 30000
#define PIN_DOT_RADIUS 10
#define PIN_DOT_SPACING 30
#define NUMBER_BUTTON_SIZE 60
#define NUMBER_BUTTON_SPACING 10

// Session
#define SESSION_TIMEOUT_MS 300000  // 5 minutes
```

