# Feature Specification: User Authentication & Apple Watch Style Home Menu

**Feature Branch**: `001-user-auth-home-menu`  
**Created**: 2025-12-20  
**Status**: Draft  
**Input**: Implement user authentication with PIN and Apple Watch style home menu

## User Scenarios & Testing *(mandatory)*

### User Story 1 - View Login Screen (Priority: P1)

As a user, when the device boots and completes the display health check, I want to see a login screen showing my profile image and name so I know the device is ready for me to authenticate.

**Why this priority**: This is the entry point to the application - without a login screen, users cannot access any features.

**Independent Test**: Can be fully tested by booting the device and observing the login screen displays correctly with user image and name.

**Acceptance Scenarios**:

1. **Given** the device has completed the display health check, **When** the login screen loads, **Then** I see a circular profile image in the center of the screen
2. **Given** the login screen is displayed, **When** I look below the profile image, **Then** I see my username displayed
3. **Given** no user profile image exists, **When** the login screen loads, **Then** I see a default user avatar icon as fallback

---

### User Story 2 - Enter PIN Code (Priority: P1)

As a user, when I tap my profile image on the login screen, I want to see a PIN entry view where I can enter my 4-digit PIN code to authenticate.

**Why this priority**: PIN authentication is the security gate - users cannot access the home menu without completing this step.

**Independent Test**: Can be fully tested by tapping the profile image and entering a 4-digit PIN, verifying the input interface works correctly.

**Acceptance Scenarios**:

1. **Given** I am on the login screen, **When** I tap my profile image, **Then** a PIN entry view appears
2. **Given** the PIN entry view is displayed, **When** I tap number buttons, **Then** each digit appears as a filled dot (hiding the actual numbers for security)
3. **Given** I have entered 4 digits, **When** I tap the confirm button, **Then** the system validates my PIN
4. **Given** I enter an incorrect PIN, **When** validation fails, **Then** I see an error indication and can try again
5. **Given** I am entering a PIN, **When** I tap the delete/backspace button, **Then** the last entered digit is removed

---

### User Story 3 - Access Home Menu (Priority: P1)

As an authenticated user, when I enter the correct PIN, I want to see an Apple Watch style home menu with my apps displayed in a hexagonal grid so I can navigate to different app views.

**Why this priority**: The home menu is the central navigation hub - users need this to access any application functionality.

**Independent Test**: Can be fully tested by successfully authenticating and verifying the home menu displays with the correct app icons in the Apple Watch style layout.

**Acceptance Scenarios**:

1. **Given** I enter the correct PIN, **When** validation succeeds, **Then** I am taken to the home menu view
2. **Given** I am on the home menu, **When** I look at the screen, **Then** I see one app icon in the center with other app icons arranged in a hexagonal pattern around it
3. **Given** I am on the home menu, **When** I tap an app icon, **Then** I navigate to that app's view
4. **Given** I am in an app view, **When** I want to return home, **Then** I can navigate back to the home menu

---

### User Story 4 - Navigate Apps (Priority: P2)

As an authenticated user, I want to be able to scroll/drag the home menu to see more apps and tap any app to open it.

**Why this priority**: Enables full navigation once the core authentication and home menu are working.

**Independent Test**: Can be tested by dragging the home menu to shift the center app and tapping different apps to verify navigation works.

**Acceptance Scenarios**:

1. **Given** I am on the home menu, **When** I drag/swipe on the screen, **Then** the app icons shift and a different app becomes centered
2. **Given** multiple apps are available, **When** I drag the menu, **Then** the apps smoothly animate to their new positions
3. **Given** I tap an app icon, **When** the app view loads, **Then** I see the app's dedicated interface

---

### Edge Cases

- What happens when no users exist in the database? Show a "Setup" or "Create User" prompt.
- What happens when the user enters wrong PIN 3 times? Show a lockout message with cooldown timer.
- What happens when the user profile image file is missing or corrupted? Display the fallback user icon.
- What happens when an app icon SVG is missing? Display a generic app placeholder icon.
- What happens when the user is inactive for extended period? Return to lock screen (configurable timeout).

## Requirements *(mandatory)*

### Functional Requirements

**Login Screen:**
- **FR-001**: System MUST display a circular user profile image centered on the screen after health check completes
- **FR-002**: System MUST display the user's display name below the profile image
- **FR-003**: System MUST display a fallback user icon when no profile image exists
- **FR-004**: System MUST respond to tap events on the profile image to show PIN entry

**PIN Entry:**
- **FR-005**: System MUST display a PIN entry view with a number pad (0-9)
- **FR-006**: System MUST display 4 indicator dots showing PIN progress (empty vs filled)
- **FR-007**: System MUST mask entered digits for security (show dots, not numbers)
- **FR-008**: System MUST provide a delete/backspace button to correct mistakes
- **FR-009**: System MUST validate the entered PIN against the stored PIN hash
- **FR-010**: System MUST display error feedback for incorrect PIN attempts
- **FR-011**: System MUST navigate to home menu on successful PIN validation

**Home Menu:**
- **FR-012**: System MUST display apps in Apple Watch style hexagonal grid layout
- **FR-013**: System MUST show one app icon prominently in the center
- **FR-014**: System MUST arrange other app icons in a hexagonal pattern around the center
- **FR-015**: System MUST display each app as a circular icon with its SVG image
- **FR-016**: System MUST respond to tap events on app icons to navigate to app views
- **FR-017**: System MUST support drag/swipe gestures to scroll the app grid

**Data & Assets:**
- **FR-018**: System MUST store user PIN as a hashed value in the database
- **FR-019**: System MUST load app icons from the assets/icons/apps/ directory
- **FR-020**: System MUST provide fallback icons for missing app or user images
- **FR-021**: System MUST support navigation stack for moving between views

### Key Entities

- **User**: Represents a device user with id, username, display_name, profile_image_path, pin_hash, and authentication state
- **App**: Represents an installed application with id, app_name, display_name, icon_path, and enabled status
- **NavigationStack**: Manages the hierarchy of views for forward/back navigation
- **UserSession**: Tracks authentication state including user_id, authenticated timestamp, and session validity

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Users can view their profile and name on the login screen within 1 second of health check completion
- **SC-002**: Users can enter a 4-digit PIN in under 5 seconds with responsive touch feedback
- **SC-003**: PIN validation completes within 500ms of entering the 4th digit
- **SC-004**: Home menu displays all user apps within 1 second of successful authentication
- **SC-005**: App icons display correctly for 100% of apps that have valid SVG icons
- **SC-006**: Navigation between home menu and app views completes within 300ms
- **SC-007**: Users can successfully complete the full authentication flow on first attempt 95% of the time
- **SC-008**: Touch responsiveness maintains less than 100ms latency for all interactions

## Assumptions

- Users have been pre-configured in the database with PIN codes before using the device
- At least one user exists in the system for the login screen to display
- App SVG icons follow the 24×24 viewBox standard defined in the constitution
- The circular display (360×360) provides adequate space for the Apple Watch style layout
- PIN is stored as a salted hash using the same hashing algorithm as passwords
- Maximum of 10 apps displayed in the home menu hexagonal grid at once
