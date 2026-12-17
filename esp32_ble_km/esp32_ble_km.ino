/*
 * ESP32 BLE Keyboard + Mouse Composite HID (Serial Controlled)
 *
 * Borrowed / depended open-source projects:
 * - Mystfit/ESP32-BLE-CompositeHID (MIT): https://github.com/Mystfit/ESP32-BLE-CompositeHID
 * - h2zero/NimBLE-Arduino (Apache-2.0): https://github.com/h2zero/NimBLE-Arduino
 * - tomstewart89/Callback (MIT): https://github.com/tomstewart89/Callback
 */

#include <Arduino.h>
#include <BleCompositeHID.h>
#include <KeyboardDevice.h>
#include <MouseDevice.h>
#include <NimBLEDevice.h>

static constexpr uint16_t BLE_APPEARANCE_HID_KEYBOARD = 0x03C1;

static BleCompositeHID compositeHID("ESP32-KM", "ESP32-DIY", 100);
static KeyboardDevice* keyboard = nullptr;
static MouseDevice* mouse = nullptr;
static bool lastConnected = false;
static String cmdBuffer;

struct AsciiKey {
    uint8_t code;
    uint8_t modifier;
};

static void printHelp();
static void handleCommand(String line);
static bool mapAsciiToHid(char ch, AsciiKey& out);
static bool mapKeyName(const String& token, uint8_t& outCode);
static void tapKey(uint8_t keyCode, uint8_t modifier = 0);
static void typeText(const String& text);
static void tapMediaKey(uint32_t mediaKey);
static void moveMouse(int dx, int dy);
static void scrollMouse(int dy);
static void clickMouse(uint8_t button);

void setup() {
    Serial.begin(115200);
    delay(300);

    KeyboardConfiguration keyboardConfig;
    keyboardConfig.setAutoReport(false);
    keyboardConfig.setUseMediaKeys(true);
    keyboard = new KeyboardDevice(keyboardConfig);

    MouseConfiguration mouseConfig;
    mouseConfig.setAutoReport(false);
    mouse = new MouseDevice(mouseConfig);

    compositeHID.addDevice(keyboard);
    compositeHID.addDevice(mouse);

    // iOS Settings -> Bluetooth reliably displays and pairs BLE HID peripherals using standard Keyboard appearance (0x03C1).
    BLEHostConfiguration hostConfig;
    hostConfig.setHidType(BLE_APPEARANCE_HID_KEYBOARD);
    compositeHID.begin(hostConfig);

    Serial.println();
    Serial.println("[ESP32-KM] Ready. BLE advertising as 'ESP32-KM'.");
    printHelp();
}

void loop() {
    bool connected = compositeHID.isConnected();
    if (connected != lastConnected) {
        lastConnected = connected;
        Serial.println(connected ? "[ESP32-KM] BLE CONNECTED" : "[ESP32-KM] BLE DISCONNECTED (advertising)");
    }

    while (Serial.available() > 0) {
        char c = static_cast<char>(Serial.read());
        if (c == '\r') {
            continue;
        }
        if (c == '\n') {
            String line = cmdBuffer;
            cmdBuffer = "";
            line.trim();
            if (line.length() > 0) {
                handleCommand(line);
            }
        } else if (cmdBuffer.length() < 256) {
            cmdBuffer += c;
        }
    }

    delay(10);
}

static void printHelp() {
    Serial.println("Commands (115200 baud, newline terminated):");
    Serial.println("  status           - Show BLE connection status");
    Serial.println("  type <text>      - Type ASCII text");
    Serial.println("  enter|bs|tab|esc|space");
    Serial.println("  home|spotlight   - iOS Cmd+H / Cmd+Space");
    Serial.println("  cmd|ctrl <key>   - Modifier + key combo (e.g. cmd a, ctrl space)");
    Serial.println("  vol+|vol-|play   - Media keys");
    Serial.println("  move <dx> <dy>   - Move mouse cursor");
    Serial.println("  scroll <dy>      - Vertical mouse scroll");
    Serial.println("  click|rclick     - Left / right mouse click");
    Serial.println("  unpair           - Delete all BLE bonds and reboot");
    Serial.println("  help             - Show this help");
}

static void handleCommand(String line) {
    if (line.equalsIgnoreCase("help")) {
        printHelp();
        return;
    }
    if (line.equalsIgnoreCase("status")) {
        Serial.println(compositeHID.isConnected() ? "STATUS: CONNECTED" : "STATUS: ADVERTISING");
        return;
    }
    if (line.equalsIgnoreCase("unpair")) {
        NimBLEDevice::deleteAllBonds();
        Serial.println("OK: all bonds deleted, rebooting");
        Serial.flush();
        delay(200);
        ESP.restart();
        return;
    }
    if (!compositeHID.isConnected()) {
        Serial.println("ERR: BLE not connected yet. Pair 'ESP32-KM' on iPhone first.");
        return;
    }

    if (line.startsWith("type ") || line.startsWith("TYPE ")) {
        String text = line.substring(5);
        typeText(text);
        Serial.print("OK: typed ");
        Serial.println(text);
        return;
    }
    if (line.equalsIgnoreCase("enter")) {
        tapKey(KEY_ENTER);
        Serial.println("OK: enter");
        return;
    }
    if (line.equalsIgnoreCase("bs")) {
        tapKey(KEY_BACKSPACE);
        Serial.println("OK: backspace");
        return;
    }
    if (line.equalsIgnoreCase("tab")) {
        tapKey(KEY_TAB);
        Serial.println("OK: tab");
        return;
    }
    if (line.equalsIgnoreCase("esc")) {
        tapKey(KEY_ESC);
        Serial.println("OK: esc");
        return;
    }
    if (line.equalsIgnoreCase("space")) {
        tapKey(KEY_SPACE);
        Serial.println("OK: space");
        return;
    }
    if (line.equalsIgnoreCase("home")) {
        tapKey(KEY_H, KEY_MOD_LMETA);
        Serial.println("OK: home (Cmd+H)");
        return;
    }
    if (line.equalsIgnoreCase("spotlight")) {
        tapKey(KEY_SPACE, KEY_MOD_LMETA);
        Serial.println("OK: spotlight (Cmd+Space)");
        return;
    }
    if (line.startsWith("cmd ") || line.startsWith("CMD ")) {
        String token = line.substring(4);
        token.trim();
        uint8_t keyCode = 0;
        if (mapKeyName(token, keyCode)) {
            tapKey(keyCode, KEY_MOD_LMETA);
            Serial.print("OK: cmd+");
            Serial.println(token);
        } else {
            Serial.println("ERR: usage: cmd <a-z|0-9|space|enter|tab|esc|bs>");
        }
        return;
    }
    if (line.startsWith("ctrl ") || line.startsWith("CTRL ")) {
        String token = line.substring(5);
        token.trim();
        uint8_t keyCode = 0;
        if (mapKeyName(token, keyCode)) {
            tapKey(keyCode, KEY_MOD_LCTRL);
            Serial.print("OK: ctrl+");
            Serial.println(token);
        } else {
            Serial.println("ERR: usage: ctrl <a-z|0-9|space|enter|tab|esc|bs>");
        }
        return;
    }
    if (line.equalsIgnoreCase("vol+")) {
        tapMediaKey(KEY_MEDIA_VOLUMEUP);
        Serial.println("OK: vol+");
        return;
    }
    if (line.equalsIgnoreCase("vol-")) {
        tapMediaKey(KEY_MEDIA_VOLUMEDOWN);
        Serial.println("OK: vol-");
        return;
    }
    if (line.equalsIgnoreCase("play")) {
        tapMediaKey(KEY_MEDIA_PLAYPAUSE);
        Serial.println("OK: play");
        return;
    }
    if (line.equalsIgnoreCase("click")) {
        clickMouse(MOUSE_LOGICAL_LEFT_BUTTON);
        Serial.println("OK: left click");
        return;
    }
    if (line.equalsIgnoreCase("rclick")) {
        clickMouse(MOUSE_LOGICAL_RIGHT_BUTTON);
        Serial.println("OK: right click");
        return;
    }
    if (line.startsWith("move ") || line.startsWith("MOVE ")) {
        int dx = 0;
        int dy = 0;
        if (sscanf(line.c_str() + 5, "%d %d", &dx, &dy) == 2) {
            moveMouse(dx, dy);
            Serial.printf("OK: move %d %d\n", dx, dy);
        } else {
            Serial.println("ERR: usage: move <dx> <dy>");
        }
        return;
    }
    if (line.startsWith("scroll ") || line.startsWith("SCROLL ")) {
        int dy = 0;
        if (sscanf(line.c_str() + 7, "%d", &dy) == 1) {
            scrollMouse(dy);
            Serial.printf("OK: scroll %d\n", dy);
        } else {
            Serial.println("ERR: usage: scroll <dy>");
        }
        return;
    }

    Serial.print("ERR: unknown command: ");
    Serial.println(line);
}

static bool mapAsciiToHid(char ch, AsciiKey& out) {
    out.modifier = 0;
    if (ch >= 'a' && ch <= 'z') {
        out.code = KEY_A + static_cast<uint8_t>(ch - 'a');
        return true;
    }
    if (ch >= 'A' && ch <= 'Z') {
        out.code = KEY_A + static_cast<uint8_t>(ch - 'A');
        out.modifier = KEY_MOD_LSHIFT;
        return true;
    }
    if (ch >= '1' && ch <= '9') {
        out.code = KEY_1 + static_cast<uint8_t>(ch - '1');
        return true;
    }
    switch (ch) {
        case '0': out.code = KEY_0; return true;
        case ' ': out.code = KEY_SPACE; return true;
        case '\t': out.code = KEY_TAB; return true;
        case '-': out.code = KEY_MINUS; return true;
        case '_': out.code = KEY_MINUS; out.modifier = KEY_MOD_LSHIFT; return true;
        case '=': out.code = KEY_EQUAL; return true;
        case '+': out.code = KEY_EQUAL; out.modifier = KEY_MOD_LSHIFT; return true;
        case '[': out.code = KEY_LEFTBRACE; return true;
        case '{': out.code = KEY_LEFTBRACE; out.modifier = KEY_MOD_LSHIFT; return true;
        case ']': out.code = KEY_RIGHTBRACE; return true;
        case '}': out.code = KEY_RIGHTBRACE; out.modifier = KEY_MOD_LSHIFT; return true;
        case '\\': out.code = KEY_BACKSLASH; return true;
        case '|': out.code = KEY_BACKSLASH; out.modifier = KEY_MOD_LSHIFT; return true;
        case ';': out.code = KEY_SEMICOLON; return true;
        case ':': out.code = KEY_SEMICOLON; out.modifier = KEY_MOD_LSHIFT; return true;
        case '\'': out.code = KEY_APOSTROPHE; return true;
        case '"': out.code = KEY_APOSTROPHE; out.modifier = KEY_MOD_LSHIFT; return true;
        case '`': out.code = KEY_GRAVE; return true;
        case '~': out.code = KEY_GRAVE; out.modifier = KEY_MOD_LSHIFT; return true;
        case ',': out.code = KEY_COMMA; return true;
        case '<': out.code = KEY_COMMA; out.modifier = KEY_MOD_LSHIFT; return true;
        case '.': out.code = KEY_DOT; return true;
        case '>': out.code = KEY_DOT; out.modifier = KEY_MOD_LSHIFT; return true;
        case '/': out.code = KEY_SLASH; return true;
        case '?': out.code = KEY_SLASH; out.modifier = KEY_MOD_LSHIFT; return true;
        case '!': out.code = KEY_1; out.modifier = KEY_MOD_LSHIFT; return true;
        case '@': out.code = KEY_2; out.modifier = KEY_MOD_LSHIFT; return true;
        case '#': out.code = KEY_3; out.modifier = KEY_MOD_LSHIFT; return true;
        case '$': out.code = KEY_4; out.modifier = KEY_MOD_LSHIFT; return true;
        case '%': out.code = KEY_5; out.modifier = KEY_MOD_LSHIFT; return true;
        case '^': out.code = KEY_6; out.modifier = KEY_MOD_LSHIFT; return true;
        case '&': out.code = KEY_7; out.modifier = KEY_MOD_LSHIFT; return true;
        case '*': out.code = KEY_8; out.modifier = KEY_MOD_LSHIFT; return true;
        case '(': out.code = KEY_9; out.modifier = KEY_MOD_LSHIFT; return true;
        case ')': out.code = KEY_0; out.modifier = KEY_MOD_LSHIFT; return true;
        default: return false;
    }
}

static bool mapKeyName(const String& token, uint8_t& outCode) {
    if (token.equalsIgnoreCase("space")) { outCode = KEY_SPACE; return true; }
    if (token.equalsIgnoreCase("enter")) { outCode = KEY_ENTER; return true; }
    if (token.equalsIgnoreCase("tab")) { outCode = KEY_TAB; return true; }
    if (token.equalsIgnoreCase("esc")) { outCode = KEY_ESC; return true; }
    if (token.equalsIgnoreCase("bs")) { outCode = KEY_BACKSPACE; return true; }
    if (token.length() == 1) {
        char ch = token[0];
        if (ch >= 'A' && ch <= 'Z') {
            ch = static_cast<char>(ch - 'A' + 'a');
        }
        AsciiKey key{};
        if (mapAsciiToHid(ch, key) && key.modifier == 0) {
            outCode = key.code;
            return true;
        }
    }
    return false;
}

static void tapKey(uint8_t keyCode, uint8_t modifier) {
    if (modifier != 0) {
        keyboard->modifierKeyPress(modifier);
    }
    keyboard->keyPress(keyCode);
    keyboard->sendKeyReport();
    // Modifier combos (e.g. Cmd+Space on iOS) need slightly longer hold time to register reliably.
    delay(modifier != 0 ? 40 : 18);
    keyboard->keyRelease(keyCode);
    if (modifier != 0) {
        keyboard->modifierKeyRelease(modifier);
    }
    keyboard->sendKeyReport();
    delay(12);
}

static void typeText(const String& text) {
    for (size_t i = 0; i < text.length(); ++i) {
        AsciiKey key{};
        if (mapAsciiToHid(text[i], key)) {
            tapKey(key.code, key.modifier);
        }
    }
}

static void tapMediaKey(uint32_t mediaKey) {
    keyboard->mediaKeyPress(mediaKey);
    keyboard->sendMediaKeyReport();
    delay(25);
    keyboard->mediaKeyRelease(mediaKey);
    keyboard->sendMediaKeyReport();
    delay(15);
}

static void moveMouse(int dx, int dy) {
    while (dx != 0 || dy != 0) {
        int stepX = constrain(dx, -120, 120);
        int stepY = constrain(dy, -120, 120);
        mouse->mouseMove(static_cast<signed char>(stepX), static_cast<signed char>(stepY), 0, 0);
        mouse->sendMouseReport();
        dx -= stepX;
        dy -= stepY;
        delay(12);
    }
    // MouseDevice retains last delta fields across reports; zero them before later clicks.
    mouse->mouseMove(0, 0, 0, 0);
}

static void scrollMouse(int dy) {
    int step = constrain(dy, -120, 120);
    mouse->mouseMove(0, 0, 0, static_cast<signed char>(step));
    mouse->sendMouseReport();
    delay(15);
    mouse->mouseMove(0, 0, 0, 0);
}

static void clickMouse(uint8_t button) {
    // MouseDevice::mouseClick() is a no-op in CompositeHID v0.4.0; send press and release reports explicitly.
    mouse->mouseMove(0, 0, 0, 0);
    mouse->mousePress(button);
    mouse->sendMouseReport();
    delay(30);
    mouse->mouseRelease(button);
    mouse->sendMouseReport();
    delay(15);
}
