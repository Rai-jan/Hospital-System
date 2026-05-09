#pragma warning(disable : 4996)
#pragma warning(disable : 4275)   // suppress: non dll-interface class used as base (sf::Exception)
#define _CRT_SECURE_NO_WARNINGS

#include <SFML/Graphics.hpp>
#include<SFML/Audio.hpp>
#include <cstring>
#include <cstdio>
#include <cmath>
#include <ctime>

#include "Types.h"
#include "Utility.h"
#include "FileHandler.h"
#include "FileNotFoundException.h"
#include "InsufficientFundsException.h"
#include "InvalidInputException.h"
#include "SlotUnavailableException.h"
#include "Storage.h"
#include "Patient.h"
#include "Doctor.h"
#include "Appointment.h"
#include "Bill.h"
#include "Prescription.h"
#include "Admin.h"
#include "Validator.h"
#include "PatientMenu.h"
#include "DoctorMenu.h"


namespace C {
    const sf::Color BG{ 0x15, 0x1B, 0x54, 0xFF };
    const sf::Color PANEL{ 0x1A, 0x24, 0x6E, 0xFF };
    const sf::Color PANEL2{ 0x0F, 0x14, 0x3C, 0xFF };
    const sf::Color ACCENT{ 0x4A, 0x90, 0xD9, 0xFF };
    const sf::Color ACCENT2{ 0x5E, 0x35, 0xB1, 0xFF };
    const sf::Color SUCCESS{ 0x27, 0xAE, 0x60, 0xFF };
    const sf::Color DANGER{ 0xE7, 0x4C, 0x3C, 0xFF };
    const sf::Color WARN{ 0xF3, 0x9C, 0x12, 0xFF };
    const sf::Color TEXT{ 0xEC, 0xF0, 0xF1, 0xFF };
    const sf::Color SUBTEXT{ 0x95, 0xA5, 0xA6, 0xFF };
    const sf::Color INPUTBG{ 0x0D, 0x12, 0x40, 0xFF };
    const sf::Color INPUTBDR{ 0x2C, 0x3E, 0x80, 0xFF };
    const sf::Color INPUTACT{ 0x4A, 0x90, 0xD9, 0xFF };
    const sf::Color BTN_PAT{ 0x27, 0x6B, 0xBE, 0xFF };
    const sf::Color BTN_DOC{ 0x16, 0xA0, 0x85, 0xFF };
    const sf::Color BTN_ADM{ 0x8E, 0x44, 0xAD, 0xFF };
    const sf::Color BTN_EXIT{ 0xC0, 0x39, 0x2B, 0xFF };
    const sf::Color CARD{ 0x1E, 0x2D, 0x7A, 0xFF };
    const sf::Color ROWEVEN{ 0x16, 0x20, 0x5C, 0xFF };
    const sf::Color ROWODD{ 0x1A, 0x27, 0x6B, 0xFF };
    const sf::Color SCROLLBAR{ 0x2C, 0x3E, 0x80, 0xFF };
    const sf::Color DIVIDER{ 0x2C, 0x3E, 0x80, 0x80 };
}

// ============================================================
//  Tiny helpers ? geometry
// ============================================================
static sf::RectangleShape makeRect(float x, float y, float w, float h,
    sf::Color fill,
    float outline = 0.f,
    sf::Color outlineCol = C::INPUTBDR,
    float radius = 0.f)
{
    sf::RectangleShape r({ w, h });
    r.setPosition({ x, y });
    r.setFillColor(fill);
    if (outline > 0.f) { r.setOutlineThickness(outline); r.setOutlineColor(outlineCol); }
    return r;
}

// Rounded rectangle via ConvexShape (8-segment approximation)
static sf::ConvexShape makeRoundedRect(float x, float y, float w, float h,
    float r, sf::Color fill)
{
    const int segs = 6;
    sf::ConvexShape shape;
    shape.setPointCount(4 * segs);
    float cx[4] = { x + w - r, x + r,   x + r,   x + w - r };
    float cy[4] = { y + r,   y + r,   y + h - r, y + h - r };
    float a0[4] = { -90.f, 180.f,  90.f,   0.f };
    int idx = 0;
    for (int c = 0; c < 4; ++c) {
        for (int s = 0; s < segs; ++s) {
            float ang = (a0[c] + s * 90.f / (segs - 1)) * 3.14159265f / 180.f;
            shape.setPoint(idx++, { cx[c] + r * std::cos(ang),
                                   cy[c] + r * std::sin(ang) });
        }
    }
    shape.setFillColor(fill);
    return shape;
}

// ============================================================
//  UIButton
// ============================================================
struct UIButton {
    sf::RectangleShape       body;
    std::optional<sf::Text>  label;   // optional so struct is default-constructible
    sf::Color                normal{}, hover{}, pressed{};
    bool                     isHovered = false;
    bool                     isPressed = false;

    void init(float x, float y, float w, float h,
        const sf::String& txt, const sf::Font& font,
        unsigned charSize,
        sf::Color n, sf::Color hv, sf::Color pr)
    {
        normal = n; hover = hv; pressed = pr;
        body = makeRect(x, y, w, h, n, 1.5f, sf::Color(255, 255, 255, 40));
        label.emplace(font, txt, charSize);
        label->setFillColor(C::TEXT);
        // Centre text
        sf::FloatRect tb = label->getLocalBounds();
        label->setOrigin({ tb.position.x + tb.size.x / 2.f,
                          tb.position.y + tb.size.y / 2.f });
        label->setPosition({ x + w / 2.f, y + h / 2.f });
    }

    void update(sf::Vector2f mouse, bool /*clicked*/) {
        sf::FloatRect b = body.getGlobalBounds();
        isHovered = b.contains(mouse);
        body.setFillColor(isHovered ? hover : normal);
    }

    void draw(sf::RenderWindow& win) {
        win.draw(body);
        if (label) win.draw(*label);
    }

    bool wasClicked(sf::Vector2f mouse, const sf::Event& ev) const {
        if (const auto* mb = ev.getIf<sf::Event::MouseButtonReleased>()) {
            if (mb->button == sf::Mouse::Button::Left)
                return body.getGlobalBounds().contains(mouse);
        }
        return false;
    }
};

// ============================================================
//  UITextInput  ? single-line text box
// ============================================================
struct UITextInput {
    sf::RectangleShape      body;
    std::optional<sf::Text> display;   // optional — sf::Text has no default ctor in SFML 3
    sf::RectangleShape      cursor;
    bool                    active = false;
    bool                    isPass = false;
    char                    buf[256] = {};
    int                     len = 0;
    sf::Clock               blinkClk;
    bool                    cursorVis = true;

    void init(float x, float y, float w, float h,
        const sf::Font& font, unsigned sz, bool password = false)
    {
        isPass = password;
        body = makeRect(x, y, w, h, C::INPUTBG, 1.5f, C::INPUTBDR);
        display.emplace(font, sf::String(""), sz);
        display->setFillColor(C::TEXT);
        display->setPosition({ x + 10.f, y + h / 2.f - sz / 2.f - 2.f });
        cursor = makeRect(x + 10.f, y + 6.f, 2.f, h - 12.f, C::ACCENT);
    }

    void handleEvent(const sf::Event& ev) {
        if (!active || !display) return;
        if (const auto* ke = ev.getIf<sf::Event::KeyPressed>()) {
            if (ke->code == sf::Keyboard::Key::Backspace && len > 0)
                buf[--len] = '\0';
        }
        if (const auto* te = ev.getIf<sf::Event::TextEntered>()) {
            uint32_t ch = te->unicode;
            if (ch >= 32 && ch < 127 && len < 254) {
                buf[len++] = static_cast<char>(ch);
                buf[len] = '\0';
            }
        }
        // Build shown string
        if (isPass) {
            char masked[256] = {};
            for (int i = 0; i < len; ++i) masked[i] = '*';
            display->setString(masked);
        }
        else {
            display->setString(buf);
        }
        // Clamp display to box width
        sf::FloatRect tb = display->getGlobalBounds();
        float maxW = body.getSize().x - 20.f;
        if (tb.size.x > maxW) {
            // Show tail
            sf::String s = display->getString();
            while (display->getGlobalBounds().size.x > maxW && s.getSize() > 0) {
                s.erase(0);
                display->setString(s);
            }
        }
        // Move cursor
        float cx = display->getGlobalBounds().position.x + display->getGlobalBounds().size.x;
        cursor.setPosition({ cx + 2.f, cursor.getPosition().y });
    }

    void onClick(sf::Vector2f mouse) {
        active = body.getGlobalBounds().contains(mouse);
        body.setOutlineColor(active ? C::INPUTACT : C::INPUTBDR);
    }

    void clear() {
        len = 0; buf[0] = '\0';
        if (display) display->setString("");
        cursor.setPosition({ body.getPosition().x + 10.f, cursor.getPosition().y });
    }

    void draw(sf::RenderWindow& win) {
        win.draw(body);
        if (display) win.draw(*display);
        if (active) {
            if (blinkClk.getElapsedTime().asSeconds() > 0.5f) {
                cursorVis = !cursorVis;
                blinkClk.restart();
            }
            if (cursorVis) win.draw(cursor);
        }
    }

    const char* getText() const { return buf; }
};

// ============================================================
//  ScrollableList  ? shows lines of text with scroll
// ============================================================
struct ScrollableList {
    float x, y, w, h;
    unsigned fontSize;
    const sf::Font* font;
    // lines stored as fixed char arrays
    static const int MAX_LINES = 512;
    char lines[MAX_LINES][300];
    sf::Color lineColors[MAX_LINES];
    int count = 0;
    float scroll = 0.f;   // pixels scrolled
    float lineH;

    void init(float _x, float _y, float _w, float _h,
        const sf::Font& f, unsigned sz)
    {
        x = _x; y = _y; w = _w; h = _h; font = &f; fontSize = sz;
        lineH = static_cast<float>(sz) + 8.f;
    }

    void clear() { count = 0; scroll = 0.f; }

    void addLine(const char* txt, sf::Color col = C::TEXT) {
        if (count >= MAX_LINES) return;
        int i = 0;
        for (; txt[i] && i < 299; ++i) lines[count][i] = txt[i];
        lines[count][i] = '\0';
        lineColors[count] = col;
        ++count;
    }

    void handleScroll(float delta) {
        float total = count * lineH;
        float maxScroll = total > h ? total - h : 0.f;
        scroll -= delta * 30.f;
        if (scroll < 0.f) scroll = 0.f;
        if (scroll > maxScroll) scroll = maxScroll;
    }

    void draw(sf::RenderWindow& win) {
        // Clip via a view
        sf::View clip;
        clip.setViewport(sf::FloatRect(
            { x / win.getSize().x, y / win.getSize().y },
            { w / win.getSize().x, h / win.getSize().y }));
        clip.setSize({ w, h });
        clip.setCenter({ w / 2.f, h / 2.f + scroll });
        sf::View old = win.getView();
        win.setView(clip);

        for (int i = 0; i < count; ++i) {
            // Row background
            sf::RectangleShape row({ w, lineH - 2.f });
            row.setPosition({ 0.f, i * lineH });
            row.setFillColor(i % 2 == 0 ? C::ROWEVEN : C::ROWODD);
            win.draw(row);
            sf::Text t(*font, lines[i], fontSize);
            t.setFillColor(lineColors[i]);
            t.setPosition({ 8.f, i * lineH + 2.f });
            win.draw(t);
        }
        win.setView(old);

        // Scrollbar
        float total = count * lineH;
        if (total > h) {
            float barH = (h / total) * h;
            float barY = y + (scroll / total) * h;
            sf::RectangleShape bar({ 6.f, barH });
            bar.setPosition({ x + w - 8.f, barY });
            bar.setFillColor(C::SCROLLBAR);
            win.draw(bar);
        }
    }
};

// ============================================================
//  MessageBox  ? modal overlay
// ============================================================
struct MessageBox {
    bool visible = false;
    char title[80] = {};
    char body[400] = {};
    sf::Color titleCol = C::TEXT;
    sf::Clock timer;
    float duration = 0.f;  // 0 = manual dismiss

    void show(const char* t, const char* b,
        sf::Color tc = C::TEXT, float dur = 0.f)
    {
        int i = 0;
        for (; t[i] && i < 79; i++) title[i] = t[i]; title[i] = '\0';
        i = 0;
        for (; b[i] && i < 399; i++) body[i] = b[i]; body[i] = '\0';
        titleCol = tc; visible = true; duration = dur; timer.restart();
    }

    void update() {
        if (visible && duration > 0.f &&
            timer.getElapsedTime().asSeconds() > duration)
            visible = false;
    }

    void draw(sf::RenderWindow& win, const sf::Font& font) {
        if (!visible) return;
        // Dim background
        sf::RectangleShape dim({ (float)win.getSize().x,(float)win.getSize().y });
        dim.setFillColor({ 0,0,0,160 });
        win.draw(dim);
        float bw = 480.f, bh = 200.f;
        float bx = (win.getSize().x - bw) / 2.f, by = (win.getSize().y - bh) / 2.f;
        auto panel = makeRect(bx, by, bw, bh, C::PANEL, 2.f, C::ACCENT);
        win.draw(panel);
        sf::Text tt(font, title, 20);
        tt.setFillColor(titleCol);
        sf::FloatRect tb = tt.getLocalBounds();
        tt.setOrigin({ tb.position.x + tb.size.x / 2.f, tb.position.y + tb.size.y / 2.f });
        tt.setPosition({ bx + bw / 2.f, by + 36.f });
        win.draw(tt);
        // Divider
        auto div = makeRect(bx + 20.f, by + 58.f, bw - 40.f, 1.f, C::DIVIDER);
        win.draw(div);
        sf::Text bt(font, body, 15);
        bt.setFillColor(C::TEXT);
        bt.setPosition({ bx + 20.f, by + 70.f });
        bt.setLineSpacing(1.4f);
        win.draw(bt);
        // Dismiss hint
        sf::Text hint(font, "Click anywhere to dismiss", 12);
        hint.setFillColor(C::SUBTEXT);
        sf::FloatRect hb = hint.getLocalBounds();
        hint.setOrigin({ hb.position.x + hb.size.x / 2.f,hb.position.y + hb.size.y / 2.f });
        hint.setPosition({ bx + bw / 2.f, by + bh - 22.f });
        win.draw(hint);
    }
};

// ============================================================
//  getTimestamp helper
// ============================================================
static void getTimestamp(char* buf) {
    time_t t = time(0);
    tm* now = localtime(&t);
    int y = now->tm_year + 1900, mo = now->tm_mon + 1, d = now->tm_mday;
    int h = now->tm_hour, mi = now->tm_min, s = now->tm_sec;
    buf[0] = '0' + y / 1000; buf[1] = '0' + (y / 100) % 10;
    buf[2] = '0' + (y / 10) % 10; buf[3] = '0' + y % 10; buf[4] = '-';
    buf[5] = '0' + mo / 10; buf[6] = '0' + mo % 10; buf[7] = '-';
    buf[8] = '0' + d / 10;  buf[9] = '0' + d % 10;  buf[10] = ' ';
    buf[11] = '0' + h / 10; buf[12] = '0' + h % 10; buf[13] = ':';
    buf[14] = '0' + mi / 10; buf[15] = '0' + mi % 10; buf[16] = ':';
    buf[17] = '0' + s / 10; buf[18] = '0' + s % 10; buf[19] = '\0';
}

// ============================================================
//  Screen enum
// ============================================================
enum class Screen {
    SPLASH,
    ROLE_SELECT,
    PATIENT_LOGIN,
    DOCTOR_LOGIN,
    ADMIN_LOGIN,
    PATIENT_MENU,
    DOCTOR_MENU,
    ADMIN_MENU,
    // Sub-screens (patient)
    PAT_BOOK,
    PAT_CANCEL,
    PAT_VIEW_APPT,
    PAT_RECORDS,
    PAT_BILLS,
    PAT_PAY,
    PAT_TOPUP,
    // Sub-screens (doctor)
    DOC_TODAY,
    DOC_MARK_COMPLETE,
    DOC_MARK_NOSHOW,
    DOC_PRESCRIPTION,
    DOC_HISTORY,
    // Sub-screens (admin)
    ADM_ADD_DOC,
    ADM_REM_DOC,
    ADM_ADD_PAT,
    ADM_REM_PAT,
    ADM_VIEW_PAT,
    ADM_VIEW_DOC,
    ADM_VIEW_APPT,
    ADM_UNPAID,
    ADM_DISCHARGE,
    ADM_SECLOG,
    ADM_REPORT
};
static const char* TIME_SLOTS[8] = { "09:00","10:00","11:00","12:00","13:00","14:00","15:00","16:00" };

// ============================================================
//  Application  ? owns all state, no globals
// ============================================================
class Application {
    // ---- Window ----
    sf::RenderWindow window;
    sf::Font         fontReg;
    sf::Font         fontBold;

    // ---- Game state ----
    Screen           screen = Screen::SPLASH;
    Screen           prevScreen = Screen::ROLE_SELECT;
    float            splashTime = 0.f;
    sf::Clock        clock;
    float            animT = 0.f;

    // ---- In-memory stores ----
    Storage<Patient>      patients;
    Storage<Doctor>       doctors;
    Storage<Appointment>  appointments;
    Storage<Bill>         bills;
    Storage<Prescription> prescriptions;

    // ---- Logged-in user ----
    Patient* curPatient = nullptr;
    Doctor* curDoctor = nullptr;
    bool     isAdmin = false;

    // ---- Login fail counters ----
    int patFail = 0, docFail = 0, admFail = 0;
    bool patLocked = false, docLocked = false, admLocked = false;

    // ---- UI elements ----
    UITextInput idInput;
    UITextInput passInput;
    UITextInput input1, input2, input3, input4, input5;  // multi-field forms
    UIButton    btn1, btn2, btn3, btn4, btn5, btnBack;
    ScrollableList listView;
    MessageBox  msgBox;

    // ---- Sub-screen state ----
    // Booking
    char     bookSpec[51] = {};
    int      bookDoctorId = -1;
    char     bookDate[11] = {};
    char     bookSlot[6] = {};
    int      bookStep = 0;   // 0=spec 1=docId 2=date 3=slot
    // Cancel
    int      cancelApptId = -1;
    // Pay
    int      payBillId = -1;
    // TopUp
    // Doctor sub
    int      docApptId = -1;
    int      docPatId = -1;
    // Admin sub
    int      admTargetId = -1;

    // ---- Pulse animation for splash ----
    sf::Clock pulseClk;

    // ================================================================
    //  Drawing helpers
    // ================================================================
    void drawBackground() {
        window.clear(C::BG);
        // Subtle grid lines
        for (int i = 0; i < 30; ++i) {
            float x = i * 40.f;
            sf::RectangleShape l({ 1.f, (float)window.getSize().y });
            l.setPosition({ x, 0.f });
            l.setFillColor({ 255,255,255,8 });
            window.draw(l);
        }
        for (int i = 0; i < 30; ++i) {
            float y = i * 40.f;
            sf::RectangleShape l({ (float)window.getSize().x, 1.f });
            l.setPosition({ 0.f, y });
            l.setFillColor({ 255,255,255,8 });
            window.draw(l);
        }
    }

    void drawHeader(const char* title, const char* subtitle = nullptr) {
        // Top bar
        auto bar = makeRect(0.f, 0.f, (float)window.getSize().x, 72.f, C::PANEL2);
        window.draw(bar);
        auto accent = makeRect(0.f, 70.f, (float)window.getSize().x, 3.f, C::ACCENT);
        window.draw(accent);

        // Logo mark
        auto mark = makeRect(18.f, 14.f, 44.f, 44.f, C::ACCENT);
        window.draw(mark);
        sf::Text cross(fontBold, "+", 30);
        cross.setFillColor(C::TEXT);
        cross.setPosition({ 25.f, 15.f });
        window.draw(cross);

        sf::Text t(fontBold, title, 22);
        t.setFillColor(C::TEXT);
        t.setPosition({ 74.f, 12.f });
        window.draw(t);
        if (subtitle) {
            sf::Text s(fontReg, subtitle, 13);
            s.setFillColor(C::SUBTEXT);
            s.setPosition({ 74.f, 42.f });
            window.draw(s);
        }
        // Date/time top-right
        char ts[24]; getTimestamp(ts);
        sf::Text dt(fontReg, ts, 12);
        dt.setFillColor(C::SUBTEXT);
        sf::FloatRect db = dt.getLocalBounds();
        dt.setPosition({ (float)window.getSize().x - db.size.x - 16.f, 28.f });
        window.draw(dt);
    }

    void drawSectionTitle(const char* txt, float y) {
        sf::Text t(fontBold, txt, 18);
        t.setFillColor(C::ACCENT);
        t.setPosition({ 40.f, y });
        window.draw(t);
        auto line = makeRect(40.f, y + 26.f, 700.f, 2.f, C::DIVIDER);
        window.draw(line);
    }

    UIButton makeBtn(float x, float y, float w, float h,
        const char* lbl, sf::Color col) {
        UIButton b;
        sf::Color hov = { static_cast<uint8_t>(std::min(255,col.r + 30)),
                         static_cast<uint8_t>(std::min(255,col.g + 30)),
                         static_cast<uint8_t>(std::min(255,col.b + 30)), 255 };
        sf::Color prs = { static_cast<uint8_t>(col.r > 30 ? col.r - 30 : 0),
                         static_cast<uint8_t>(col.g > 30 ? col.g - 30 : 0),
                         static_cast<uint8_t>(col.b > 30 ? col.b - 30 : 0), 255 };
        b.init(x, y, w, h, lbl, fontBold, 15, col, hov, prs);
        return b;
    }

    void drawLabel(const char* txt, float x, float y, unsigned sz = 14,
        sf::Color col = C::SUBTEXT)
    {
        sf::Text t(fontReg, txt, sz);
        t.setFillColor(col);
        t.setPosition({ x, y });
        window.draw(t);
    }

    void drawCard(float x, float y, float w, float h) {
        auto c = makeRect(x, y, w, h, C::CARD, 1.f, C::INPUTBDR);
        window.draw(c);
    }

    // ================================================================
    //  SPLASH
    // ================================================================
    void drawSplash() {
        drawBackground();
        float W = (float)window.getSize().x;
        float H = (float)window.getSize().y;
        float t = splashTime;

        // Pulsing circle
        float pulse = 1.f + 0.06f * std::sin(t * 2.5f);
        sf::CircleShape ring(120.f * pulse);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(2.f);
        ring.setOutlineColor({ 0x4A,0x90,0xD9, 80 });
        ring.setOrigin({ 120.f * pulse, 120.f * pulse });
        ring.setPosition({ W / 2.f, H / 2.f - 60.f });
        window.draw(ring);

        sf::CircleShape ring2(160.f * pulse);
        ring2.setFillColor(sf::Color::Transparent);
        ring2.setOutlineThickness(1.f);
        ring2.setOutlineColor({ 0x4A,0x90,0xD9, 40 });
        ring2.setOrigin({ 160.f * pulse, 160.f * pulse });
        ring2.setPosition({ W / 2.f, H / 2.f - 60.f });
        window.draw(ring2);

        // Cross icon
        float cross = 70.f;
        auto hbar = makeRect(W / 2.f - cross / 2.f, H / 2.f - 80.f - 14.f, cross, 28.f, C::ACCENT);
        auto vbar = makeRect(W / 2.f - 14.f, H / 2.f - 80.f - cross / 2.f, 28.f, cross, C::ACCENT);
        window.draw(hbar); window.draw(vbar);

        // Title
        float alpha = std::min(1.f, t / 0.8f);
        sf::Text title(fontBold, "MediCore", 52);
        title.setFillColor({ 0xEC,0xF0,0xF1, (uint8_t)(alpha * 255) });
        sf::FloatRect tb = title.getLocalBounds();
        title.setOrigin({ tb.position.x + tb.size.x / 2.f, tb.position.y + tb.size.y / 2.f });
        title.setPosition({ W / 2.f, H / 2.f + 10.f });
        window.draw(title);

        sf::Text sub(fontReg, "Hospital Management System", 20);
        sub.setFillColor({ 0x95,0xA5,0xA6,(uint8_t)(alpha * 255) });
        sf::FloatRect sb = sub.getLocalBounds();
        sub.setOrigin({ sb.position.x + sb.size.x / 2.f, sb.position.y + sb.size.y / 2.f });
        sub.setPosition({ W / 2.f, H / 2.f + 58.f });
        window.draw(sub);

        // Loading dots
        if (t > 1.2f) {
            for (int i = 0; i < 3; ++i) {
                float phase = std::sin(t * 3.f - i * 0.6f);
                float yOff = phase * 4.f;
                sf::CircleShape dot(5.f);
                dot.setFillColor(C::ACCENT);
                dot.setPosition({ W / 2.f - 20.f + i * 20.f, H / 2.f + 110.f + yOff });
                window.draw(dot);
            }
        }
    }

    // ================================================================
    //  ROLE SELECT
    // ================================================================
    void setupRoleSelect() {
        float W = (float)window.getSize().x;
        float cx = W / 2.f;

        btn1 = makeBtn(cx - 160.f, 200.f, 320.f, 70.f, "  Patient Login", C::BTN_PAT);
        btn2 = makeBtn(cx - 160.f, 295.f, 320.f, 70.f, "  Doctor Login", C::BTN_DOC);
        btn3 = makeBtn(cx - 160.f, 390.f, 320.f, 70.f, "  Admin Login", C::BTN_ADM);
        btn4 = makeBtn(cx - 160.f, 490.f, 320.f, 55.f, "Exit", C::BTN_EXIT);
    }

    void drawRoleSelect(sf::Vector2f mouse) {
        drawBackground();
        drawHeader("MediCore HMS", "Select your role to continue");

        float W = (float)window.getSize().x;
        float cx = W / 2.f;

        // Central card
        drawCard(cx - 220.f, 150.f, 440.f, 430.f);

        sf::Text welcome(fontBold, "Welcome", 28);
        welcome.setFillColor(C::TEXT);
        sf::FloatRect wb = welcome.getLocalBounds();
        welcome.setOrigin({ wb.position.x + wb.size.x / 2.f, 0.f });
        welcome.setPosition({ cx, 162.f });
        window.draw(welcome);

        sf::Text sub(fontReg, "Choose how you'd like to log in", 14);
        sub.setFillColor(C::SUBTEXT);
        sf::FloatRect sb = sub.getLocalBounds();
        sub.setOrigin({ sb.position.x + sb.size.x / 2.f, 0.f });
        sub.setPosition({ cx, 196.f });
        window.draw(sub);

        // Icons beside buttons (simple shapes)
        // Patient icon
        sf::CircleShape ic1(12.f);
        ic1.setFillColor({ 255,255,255,40 });
        ic1.setPosition({ cx - 140.f, 214.f });
        window.draw(ic1);

        btn1.update(mouse, false); btn1.draw(window);
        btn2.update(mouse, false); btn2.draw(window);
        btn3.update(mouse, false); btn3.draw(window);
        btn4.update(mouse, false); btn4.draw(window);

        // Footer
        sf::Text ver(fontReg, "MediCore v1.0  |  OOP Spring 2026", 11);
        ver.setFillColor(C::SUBTEXT);
        sf::FloatRect vb = ver.getLocalBounds();
        ver.setOrigin({ vb.position.x + vb.size.x / 2.f,0.f });
        ver.setPosition({ cx, (float)window.getSize().y - 28.f });
        window.draw(ver);
    }

    // ================================================================
    //  LOGIN  (shared layout for patient / doctor / admin)
    // ================================================================
    void setupLogin(const char* role) {
        float W = (float)window.getSize().x;
        float cx = W / 2.f;
        float top = 200.f;

        if (strEqual(role, "admin")) {
            // Admin only needs password
            passInput.init(cx - 160.f, top + 80.f, 320.f, 42.f, fontReg, 15, true);
            btn1 = makeBtn(cx - 160.f, top + 148.f, 320.f, 48.f, "Login", C::BTN_ADM);
        }
        else {
            idInput.init(cx - 160.f, top + 80.f, 320.f, 42.f, fontReg, 15, false);
            passInput.init(cx - 160.f, top + 158.f, 320.f, 42.f, fontReg, 15, true);
            btn1 = makeBtn(cx - 160.f, top + 226.f, 320.f, 48.f, "Login",
                strEqual(role, "patient") ? C::BTN_PAT : C::BTN_DOC);
        }
        btnBack = makeBtn(cx - 160.f, top + 296.f, 320.f, 38.f, "Back", C::PANEL);
        idInput.clear();
        passInput.clear();
    }

    void drawLogin(const char* role, sf::Color accent,
        int failCount, bool locked,
        sf::Vector2f mouse)
    {
        drawBackground();
        char subtitle[80];
        int i = 0; const char* src = "Login as ";
        for (; src[i]; i++) subtitle[i] = src[i];
        for (int j = 0; role[j]; j++, i++) subtitle[i] = role[j];
        subtitle[i] = '\0';
        drawHeader("MediCore HMS", subtitle);

        float W = (float)window.getSize().x;
        float cx = W / 2.f;
        float top = 200.f;

        drawCard(cx - 220.f, top - 20.f, 440.f, 380.f);

        sf::Text title(fontBold, role, 26);
        title.setFillColor(accent);
        sf::FloatRect tb = title.getLocalBounds();
        title.setOrigin({ tb.position.x + tb.size.x / 2.f,0.f });
        title.setPosition({ cx, top - 4.f });
        window.draw(title);

        if (locked) {
            drawLabel("Account locked. Contact admin.", cx - 160.f, top + 50.f, 14, C::DANGER);
        }
        else {
            bool isAdmin = strEqual(role, "Admin");
            if (!isAdmin) {
                drawLabel("ID", cx - 160.f, top + 62.f, 13, C::SUBTEXT);
                idInput.draw(window);
                drawLabel("Password", cx - 160.f, top + 140.f, 13, C::SUBTEXT);
            }
            else {
                drawLabel("Password", cx - 160.f, top + 62.f, 13, C::SUBTEXT);
            }
            passInput.draw(window);

            if (failCount > 0) {
                char fb[60] = "Invalid credentials. Attempts remaining: ";
                char n[4];  n[0] = '0' + (3 - failCount); n[1] = '\0';
                int k = 0; while (fb[k]) k++;
                fb[k++] = n[0]; fb[k] = '\0';
                drawLabel(fb, cx - 160.f, top + 216.f, 13, C::WARN);
            }
            btn1.update(mouse, false); btn1.draw(window);
        }
        btnBack.update(mouse, false); btnBack.draw(window);
    }

    // ================================================================
    //  PATIENT MENU
    // ================================================================
    void setupPatientMenu() {
        float W = (float)window.getSize().x;
        float cx = W / 2.f;
        float col1 = cx - 340.f, col2 = cx + 10.f;
        float row1 = 170.f, row2 = 260.f, row3 = 350.f, row4 = 440.f;
        float bw = 310.f, bh = 68.f;

        btn1 = makeBtn(col1, row1, bw, bh, "Book Appointment", C::BTN_PAT);
        btn2 = makeBtn(col2, row1, bw, bh, "Cancel Appointment", { 0xE6,0x7E,0x22,255 });
        btn3 = makeBtn(col1, row2, bw, bh, "View Appointments", C::BTN_DOC);
        btn4 = makeBtn(col2, row2, bw, bh, "Medical Records", C::ACCENT2);
        btn5 = makeBtn(col1, row3, bw, bh, "View Bills", { 0x17,0x5B,0x8E,255 });

        UIButton tmp = makeBtn(col2, row3, bw, bh, "Pay Bill", { 0x27,0xAE,0x60,255 });
        btn5 = makeBtn(col1, row3, bw, bh, "View Bills", { 0x17,0x5B,0x8E,255 });
        // We'll store extra buttons in input fields' tab ? just reuse draw
        input1.init(0.f, 0.f, 1.f, 1.f, fontReg, 1); // dummy
    }

    void drawPatientMenu(sf::Vector2f mouse) {
        drawBackground();
        char subtitle[80] = "Welcome, ";
        int i = 9;
        if (curPatient) {
            const char* n = curPatient->getName();
            for (int j = 0; n[j] && i < 78; j++, i++) subtitle[i] = n[j];
        }
        subtitle[i] = '\0';
        drawHeader("MediCore HMS", subtitle);

        float W = (float)window.getSize().x;
        float cx = W / 2.f;

        // Balance card
        char balStr[60] = "Balance: PKR ";
        if (curPatient) {
            const char* b = LongLongToCChar(curPatient->getBalance());
            int k = 13; for (int j = 0; b[j]; j++, k++) balStr[k] = b[j]; balStr[k] = '\0';
        }
        drawCard(cx - 340.f, 100.f, 680.f, 52.f);
        drawLabel(balStr, cx - 320.f, 116.f, 16, C::SUCCESS);

        float col1 = cx - 340.f, col2 = cx + 10.f;
        float row1 = 170.f, row2 = 260.f, row3 = 350.f, row4 = 440.f;
        float bw = 310.f, bh = 68.f;

        UIButton b1 = makeBtn(col1, row1, bw, bh, "1. Book Appointment", C::BTN_PAT);
        UIButton b2 = makeBtn(col2, row1, bw, bh, "2. Cancel Appointment", { 0xE6,0x7E,0x22,255 });
        UIButton b3 = makeBtn(col1, row2, bw, bh, "3. View Appointments", C::BTN_DOC);
        UIButton b4 = makeBtn(col2, row2, bw, bh, "4. Medical Records", C::ACCENT2);
        UIButton b5 = makeBtn(col1, row3, bw, bh, "5. View Bills", { 0x17,0x5B,0x8E,255 });
        UIButton b6 = makeBtn(col2, row3, bw, bh, "6. Pay Bill", { 0x27,0xAE,0x60,255 });
        UIButton b7 = makeBtn(col1, row4, bw, bh, "7. Top Up Balance", { 0xF3,0x9C,0x12,255 });
        UIButton b8 = makeBtn(col2, row4, bw, bh, "8. Logout", C::BTN_EXIT);

        b1.update(mouse, false); b1.draw(window);
        b2.update(mouse, false); b2.draw(window);
        b3.update(mouse, false); b3.draw(window);
        b4.update(mouse, false); b4.draw(window);
        b5.update(mouse, false); b5.draw(window);
        b6.update(mouse, false); b6.draw(window);
        b7.update(mouse, false); b7.draw(window);
        b8.update(mouse, false); b8.draw(window);

        // Store for event handling
        btn1 = b1; btn2 = b2; btn3 = b3; btn4 = b4; btn5 = b5;
        // btn6..8 handled in event via click pos
        // We'll tag them differently ? see handlePatientMenuClick
    }

    // ================================================================
    //  DOCTOR MENU
    // ================================================================
    void drawDoctorMenu(sf::Vector2f mouse) {
        drawBackground();
        char subtitle[80] = "Dr. ";
        int i = 4;
        if (curDoctor) { const char* n = curDoctor->getName(); for (int j = 0; n[j] && i < 78; j++, i++) subtitle[i] = n[j]; }
        subtitle[i] = '\0';
        drawHeader("MediCore HMS", subtitle);

        float W = (float)window.getSize().x, cx = W / 2.f;
        float col1 = cx - 340.f, col2 = cx + 10.f;
        float row1 = 160.f, row2 = 260.f, row3 = 360.f;
        float bw = 310.f, bh = 78.f;

        // Spec card
        char spec[80] = "Specialization: ";
        if (curDoctor) { int k = 16; const char* s = curDoctor->getSpecialization(); for (int j = 0; s[j] && k < 78; j++, k++) spec[k] = s[j]; spec[k] = '\0'; }
        drawCard(cx - 340.f, 100.f, 680.f, 44.f);
        drawLabel(spec, cx - 320.f, 112.f, 15, C::ACCENT);

        UIButton b1 = makeBtn(col1, row1, bw, bh, "1. Today's Appointments", C::BTN_PAT);
        UIButton b2 = makeBtn(col2, row1, bw, bh, "2. Mark Complete", C::BTN_DOC);
        UIButton b3 = makeBtn(col1, row2, bw, bh, "3. Mark No-Show", { 0xE6,0x7E,0x22,255 });
        UIButton b4 = makeBtn(col2, row2, bw, bh, "4. Write Prescription", C::ACCENT2);
        UIButton b5 = makeBtn(col1, row3, bw, bh, "5. Patient Medical History", { 0x17,0x5B,0x8E,255 });
        UIButton b6 = makeBtn(col2, row3, bw, bh, "6. Logout", C::BTN_EXIT);

        b1.update(mouse, false); b1.draw(window);
        b2.update(mouse, false); b2.draw(window);
        b3.update(mouse, false); b3.draw(window);
        b4.update(mouse, false); b4.draw(window);
        b5.update(mouse, false); b5.draw(window);
        b6.update(mouse, false); b6.draw(window);
        btn1 = b1; btn2 = b2; btn3 = b3; btn4 = b4; btn5 = b5;
    }

    // ================================================================
    //  ADMIN MENU
    // ================================================================
    void drawAdminMenu(sf::Vector2f mouse) {
        drawBackground();
        drawHeader("MediCore HMS", "Admin Panel");

        float W = (float)window.getSize().x, cx = W / 2.f;
        float bw = 200.f, bh = 54.f, gap = 14.f;
        float startX = cx - 330.f, startY = 120.f;

        struct { const char* lbl; sf::Color col; } items[12] = {
            {"1. Add Doctor",       C::BTN_DOC},
            {"2. Remove Doctor",    C::DANGER},
            {"3. Add Patient",      C::BTN_PAT},
            {"4. Remove Patient",   C::DANGER},
            {"5. View All Patients",C::BTN_PAT},
            {"6. View All Doctors", C::BTN_DOC},
            {"7. All Appointments", C::ACCENT},
            {"8. Unpaid Bills",     {0xF3,0x9C,0x12,255}},
            {"9. Discharge Patient",C::ACCENT2},
            {"10. Security Log",    {0x7F,0x8C,0x8D,255}},
            {"11. Daily Report",    C::BTN_DOC},
            {"12. Logout",          C::BTN_EXIT}
        };

        UIButton btns[12];
        for (int i = 0; i < 12; i++) {
            int col = i % 3, row = i / 3;
            float x = startX + col * (bw + gap), y = startY + row * (bh + gap);
            btns[i] = makeBtn(x, y, bw, bh, items[i].lbl, items[i].col);
            btns[i].update(mouse, false);
            btns[i].draw(window);
        }
        btn1 = btns[0]; btn2 = btns[1]; btn3 = btns[2]; btn4 = btns[3];
        btn5 = btns[4];
        // Store the rest for event via bounds
    }

    // ================================================================
    //  GENERIC FORM  (1-4 fields + submit + back)
    // ================================================================
    void setupForm(const char* l1, const char* l2, const char* l3, const char* l4,
        bool p1, bool p2, bool p3, bool p4)
    {
        float cx = (float)window.getSize().x / 2.f;
        float top = 160.f, fh = 42.f, gap = 72.f;
        int fields = 0;
        if (l1[0]) { input1.init(cx - 200.f, top + fields * gap + 22.f, 400.f, fh, fontReg, 15, p1); input1.clear(); fields++; }
        if (l2[0]) { input2.init(cx - 200.f, top + fields * gap + 22.f, 400.f, fh, fontReg, 15, p2); input2.clear(); fields++; }
        if (l3[0]) { input3.init(cx - 200.f, top + fields * gap + 22.f, 400.f, fh, fontReg, 15, p3); input3.clear(); fields++; }
        if (l4[0]) { input4.init(cx - 200.f, top + fields * gap + 22.f, 400.f, fh, fontReg, 15, p4); input4.clear(); fields++; }
        btn1 = makeBtn(cx - 200.f, top + fields * gap + 36.f, 190.f, 46.f, "Submit", C::BTN_DOC);
        btnBack = makeBtn(cx + 10.f, top + fields * gap + 36.f, 190.f, 46.f, "Back", C::PANEL);
    }

    void drawForm(const char* screenTitle,
        const char* l1, const char* l2, const char* l3, const char* l4,
        sf::Vector2f mouse)
    {
        drawBackground();
        drawHeader("MediCore HMS", screenTitle);
        drawSectionTitle(screenTitle, 90.f);

        float cx = (float)window.getSize().x / 2.f;
        float top = 160.f, gap = 72.f;
        const char* labels[] = { l1,l2,l3,l4 };
        UITextInput* inps[] = { &input1,&input2,&input3,&input4 };
        for (int i = 0, f = 0; i < 4; i++) {
            if (!labels[i][0]) continue;
            drawLabel(labels[i], cx - 200.f, top + f * gap + 4.f, 13, C::SUBTEXT);
            inps[i]->draw(window);
            f++;
        }
        btn1.update(mouse, false); btn1.draw(window);
        btnBack.update(mouse, false); btnBack.draw(window);
    }

    // ================================================================
    //  LIST VIEW screen
    // ================================================================
    void drawListScreen(const char* title, sf::Vector2f mouse) {
        drawBackground();
        drawHeader("MediCore HMS", title);
        drawSectionTitle(title, 90.f);
        // Panel behind list
        auto panel = makeRect(30.f, 130.f, (float)window.getSize().x - 60.f,
            (float)window.getSize().y - 190.f, C::PANEL, 1.f, C::INPUTBDR);
        window.draw(panel);
        listView.draw(window);
        btnBack.update(mouse, false); btnBack.draw(window);
    }

    // ================================================================
    //  Logic helpers ? populate list views
    // ================================================================
    void populatePatientAppointments() {
        listView.clear();
        listView.addLine("ID   | Doctor              | Spec           | Date       | Time  | Status", C::ACCENT);
        if (!curPatient) return;
        int pid = curPatient->getId();
        // Collect matching
        Appointment* arr[512]; int cnt = 0;
        for (int i = 0; i < appointments.getCount(); i++) {
            Appointment* a = appointments.get(i);
            if (a->getPatientId() == pid) arr[cnt++] = a;
        }
        // Bubble sort by date asc
        for (int i = 0; i < cnt - 1; i++) for (int j = 0; j < cnt - i - 1; j++)
            if (compareDates(arr[j]->getDate(), arr[j + 1]->getDate()) > 0) {
                Appointment* t = arr[j]; arr[j] = arr[j + 1]; arr[j + 1] = t;
            }
        for (int i = 0; i < cnt; i++) {
            Appointment* a = arr[i];
            Doctor* d = doctors.findById(a->getDoctorId());
            char line[300];
            char idS[8]; int v = a->getAppointmentId(), k = 0;
            if (v == 0) { idS[k++] = '0'; }
            else { char tmp[8]; int d2 = 0; int vv = v; while (vv) { tmp[d2++] = '0' + vv % 10; vv /= 10; }for (int x = d2 - 1; x >= 0; x--)idS[k++] = tmp[x]; }
            idS[k] = '\0';
            const char* dn = d ? d->getName() : "Unknown";
            const char* sp = d ? d->getSpecialization() : "-";
            const char* st = Appointment::statusToStr(a->getStatus());
            snprintf(line, 300, "%-5s| %-20s| %-15s| %s | %s | %s",
                idS, dn, sp, a->getDate(), a->getTimeSlot(), st);
            sf::Color col = C::TEXT;
            if (a->getStatus() == COMPLETED) col = C::SUCCESS;
            else if (a->getStatus() == CANCELLED) col = C::DANGER;
            else if (a->getStatus() == NO_SHOW) col = C::WARN;
            listView.addLine(line, col);
        }
        if (cnt == 0) listView.addLine("No appointments found.", C::SUBTEXT);
    }

    void populatePatientBills() {
        listView.clear();
        listView.addLine("BillID | ApptID | Amount (PKR) | Status     | Date", C::ACCENT);
        if (!curPatient) return;
        int pid = curPatient->getId();
        long long total = 0;
        for (int i = 0; i < bills.getCount(); i++) {
            Bill* b = bills.get(i);
            if (b->getPatientId() != pid) continue;
            char line[200];
            snprintf(line, 200, "%-7d| %-7d| %-13.2f| %-11s| %s",
                b->getBillId(), b->getAppointmentId(), b->getAmount(),
                Bill::statusToStr(b->getStatus()), b->getDate());
            sf::Color col = C::TEXT;
            if (b->getStatus() == UNPAID) { col = C::WARN; total += (long long)b->getAmount(); }
            else if (b->getStatus() == PAID) col = C::SUCCESS;
            else col = C::SUBTEXT;
            listView.addLine(line, col);
        }
        char tot[80] = "Total outstanding: PKR ";
        const char* ts = LongLongToCChar((int)total);
        int k = 23; for (int j = 0; ts[j]; j++, k++) tot[k] = ts[j]; tot[k] = '\0';
        listView.addLine("", C::SUBTEXT);
        listView.addLine(tot, C::SUCCESS);
    }

    void populatePatientRecords() {
        listView.clear();
        listView.addLine("Date       | Doctor              | Medicines                        | Notes", C::ACCENT);
        if (!curPatient) return;
        int pid = curPatient->getId();
        Prescription* arr[512]; int cnt = 0;
        for (int i = 0; i < prescriptions.getCount(); i++) {
            Prescription* p = prescriptions.get(i);
            if (p->getPatientId() == pid) arr[cnt++] = p;
        }
        // sort desc
        for (int i = 0; i < cnt - 1; i++) for (int j = 0; j < cnt - i - 1; j++)
            if (compareDates(arr[j]->getDate(), arr[j + 1]->getDate()) < 0) {
                Prescription* t = arr[j]; arr[j] = arr[j + 1]; arr[j + 1] = t;
            }
        for (int i = 0; i < cnt; i++) {
            Prescription* p = arr[i];
            Doctor* d = doctors.findById(p->getDoctorId());
            char line[300];
            snprintf(line, 300, "%s | %-20s| %-33s| %s",
                p->getDate(), d ? d->getName() : "Unknown",
                p->getMedication(), p->getNotes());
            listView.addLine(line, C::TEXT);
        }
        if (cnt == 0) listView.addLine("No medical records found.", C::SUBTEXT);
    }

    void populateDoctorToday() {
        listView.clear();
        listView.addLine("ApptID | Patient             | Time  | Status", C::ACCENT);
        if (!curDoctor) return;
        char today[11]; getTodayDate(today);
        int did = curDoctor->getId();
        Appointment* arr[512]; int cnt = 0;
        for (int i = 0; i < appointments.getCount(); i++) {
            Appointment* a = appointments.get(i);
            if (a->getDoctorId() == did && strEqual(a->getDate(), today))
                arr[cnt++] = a;
        }
        // sort by slot
        for (int i = 0; i < cnt - 1; i++) for (int j = 0; j < cnt - i - 1; j++) {
            const char* t1 = arr[j]->getTimeSlot(), * t2 = arr[j + 1]->getTimeSlot();
            bool sw = false;
            for (int k = 0; t1[k] && t2[k]; k++) { if (t1[k] > t2[k]) { sw = true; break; }if (t1[k] < t2[k])break; }
            if (sw) { Appointment* t = arr[j]; arr[j] = arr[j + 1]; arr[j + 1] = t; }
        }
        for (int i = 0; i < cnt; i++) {
            Appointment* a = arr[i];
            Patient* p = patients.findById(a->getPatientId());
            char line[200];
            snprintf(line, 200, "%-7d| %-20s| %s | %s",
                a->getAppointmentId(), p ? p->getName() : "Unknown",
                a->getTimeSlot(), Appointment::statusToStr(a->getStatus()));
            listView.addLine(line, C::TEXT);
        }
        if (cnt == 0) listView.addLine("No appointments scheduled for today.", C::SUBTEXT);
    }

    void populateAllPatients() {
        listView.clear();
        listView.addLine("ID    | Name                | Age | G | Contact     | Balance      | Unpaid", C::ACCENT);
        for (int i = 0; i < patients.getCount(); i++) {
            Patient* p = patients.get(i);
            int unpaid = 0;
            for (int j = 0; j < bills.getCount(); j++)
                if (bills.get(j)->getPatientId() == p->getId() &&
                    bills.get(j)->getStatus() == UNPAID) unpaid++;
            char line[300];
            snprintf(line, 300, "%-6d| %-20s| %-4d| %c | %-12s| %-13lld| %d",
                p->getId(), p->getName(), p->getAge(), p->getGender(),
                p->getContact(), p->getBalance(), unpaid);
            listView.addLine(line, unpaid > 0 ? C::WARN : C::TEXT);
        }
        if (patients.getCount() == 0) listView.addLine("No patients found.", C::SUBTEXT);
    }

    void populateAllDoctors() {
        listView.clear();
        listView.addLine("ID    | Name                | Specialization      | Contact     | Fee", C::ACCENT);
        for (int i = 0; i < doctors.getCount(); i++) {
            Doctor* d = doctors.get(i);
            char line[300];
            snprintf(line, 300, "%-6d| %-20s| %-20s| %-12s| %.2f",
                d->getId(), d->getName(), d->getSpecialization(),
                d->getContact(), d->getFee());
            listView.addLine(line, C::TEXT);
        }
        if (doctors.getCount() == 0) listView.addLine("No doctors found.", C::SUBTEXT);
    }

    void populateAllAppointments() {
        listView.clear();
        listView.addLine("ID    | Patient             | Doctor              | Date       | Time  | Status", C::ACCENT);
        Appointment* arr[512]; int cnt = 0;
        for (int i = 0; i < appointments.getCount(); i++) arr[cnt++] = appointments.get(i);
        for (int i = 0; i < cnt - 1; i++) for (int j = 0; j < cnt - i - 1; j++)
            if (compareDates(arr[j]->getDate(), arr[j + 1]->getDate()) < 0) {
                Appointment* t = arr[j]; arr[j] = arr[j + 1]; arr[j + 1] = t;
            }
        for (int i = 0; i < cnt; i++) {
            Appointment* a = arr[i];
            Patient* p = patients.findById(a->getPatientId());
            Doctor* d = doctors.findById(a->getDoctorId());
            char line[300];
            snprintf(line, 300, "%-6d| %-20s| %-20s| %s | %s | %s",
                a->getAppointmentId(), p ? p->getName() : "?", d ? d->getName() : "?",
                a->getDate(), a->getTimeSlot(), Appointment::statusToStr(a->getStatus()));
            sf::Color col = C::TEXT;
            if (a->getStatus() == COMPLETED) col = C::SUCCESS;
            else if (a->getStatus() == CANCELLED || a->getStatus() == NO_SHOW) col = C::SUBTEXT;
            listView.addLine(line, col);
        }
        if (cnt == 0) listView.addLine("No appointments found.", C::SUBTEXT);
    }

    void populateUnpaidBills() {
        listView.clear();
        listView.addLine("BillID | Patient             | Amount (PKR) | Date", C::ACCENT);
        char today[11]; getTodayDate(today);
        for (int i = 0; i < bills.getCount(); i++) {
            Bill* b = bills.get(i);
            if (b->getStatus() != UNPAID) continue;
            Patient* p = patients.findById(b->getPatientId());
            char line[300];
            bool overdue = daysBetween(b->getDate(), today) > 7;
            snprintf(line, 300, "%-7d| %-20s| %-13.2f| %s%s",
                b->getBillId(), p ? p->getName() : "?", b->getAmount(),
                b->getDate(), overdue ? " [OVERDUE]" : "");
            listView.addLine(line, overdue ? C::DANGER : C::WARN);
        }
    }

    void populateSecurityLog() {
        listView.clear();
        listView.addLine("Timestamp            | Role    | ID   | Result", C::ACCENT);
        std::ifstream f("security_log.txt");
        if (!f.is_open()) { listView.addLine("No security events logged.", C::SUBTEXT); return; }
        char line[300];
        while (f.getline(line, 300)) {
            if (line[0]) listView.addLine(line,
                contains(line, "LOCKED") ? C::DANGER : C::WARN);
        }
        f.close();
    }

    void populateDailyReport() {
        listView.clear();
        char today[11]; getTodayDate(today);
        char hdr[60] = "Daily Report for: ";
        int k = 18; for (int j = 0; today[j]; j++, k++) hdr[k] = today[j]; hdr[k] = '\0';
        listView.addLine(hdr, C::ACCENT);
        listView.addLine("", C::SUBTEXT);

        int tot = 0, pend = 0, comp = 0, ns = 0, canc = 0;
        float rev = 0.f;
        for (int i = 0; i < appointments.getCount(); i++) {
            Appointment* a = appointments.get(i);
            if (!strEqual(a->getDate(), today)) continue;
            tot++;
            switch (a->getStatus()) {
            case PENDING:   pend++; break;
            case COMPLETED: comp++; break;
            case NO_SHOW:   ns++;   break;
            case CANCELLED: canc++; break;
            }
        }
        for (int i = 0; i < bills.getCount(); i++) {
            Bill* b = bills.get(i);
            if (b->getStatus() == PAID && strEqual(b->getDate(), today)) rev += b->getAmount();
        }
        char line[200];
        snprintf(line, 200, "Total appointments today: %d  (Pending:%d  Completed:%d  No-show:%d  Cancelled:%d)",
            tot, pend, comp, ns, canc);
        listView.addLine(line, C::TEXT);
        snprintf(line, 200, "Revenue collected today (paid bills): PKR %.2f", rev);
        listView.addLine(line, C::SUCCESS);
        listView.addLine("", C::SUBTEXT);
        listView.addLine("Patients with outstanding unpaid bills:", C::ACCENT);
        for (int i = 0; i < patients.getCount(); i++) {
            Patient* p = patients.get(i);
            float owed = 0.f;
            for (int j = 0; j < bills.getCount(); j++) {
                Bill* b = bills.get(j);
                if (b->getPatientId() == p->getId() && b->getStatus() == UNPAID) owed += b->getAmount();
            }
            if (owed > 0.f) {
                snprintf(line, 200, "  %-25s  PKR %.2f", p->getName(), owed);
                listView.addLine(line, C::WARN);
            }
        }
        listView.addLine("", C::SUBTEXT);
        listView.addLine("Doctor-wise summary today:", C::ACCENT);
        for (int i = 0; i < doctors.getCount(); i++) {
            Doctor* d = doctors.get(i);
            int dc = 0, dp = 0, dn = 0;
            for (int j = 0; j < appointments.getCount(); j++) {
                Appointment* a = appointments.get(j);
                if (a->getDoctorId() != d->getId() || !strEqual(a->getDate(), today)) continue;
                if (a->getStatus() == COMPLETED) dc++;
                else if (a->getStatus() == PENDING) dp++;
                else if (a->getStatus() == NO_SHOW) dn++;
            }
            snprintf(line, 200, "  %-25s  Completed:%-3d  Pending:%-3d  No-show:%-3d",
                d->getName(), dc, dp, dn);
            listView.addLine(line, C::TEXT);
        }
    }

    // ================================================================
    //  Event handling
    // ================================================================
    void handleEvent(const sf::Event& ev) {
        sf::Vector2i mi = sf::Mouse::getPosition(window);
        sf::Vector2f mouse = { (float)mi.x,(float)mi.y };
        bool clicked = ev.is<sf::Event::MouseButtonReleased>();

        // Always allow message box to eat a click
        if (msgBox.visible && clicked) { msgBox.visible = false; return; }

        // Text input routing
        if (screen == Screen::PATIENT_LOGIN || screen == Screen::DOCTOR_LOGIN) {
            idInput.handleEvent(ev); passInput.handleEvent(ev);
        }
        if (screen == Screen::ADMIN_LOGIN) passInput.handleEvent(ev);

        // Click routing on inputs
        if (clicked) {
            if (screen == Screen::PATIENT_LOGIN || screen == Screen::DOCTOR_LOGIN) {
                idInput.onClick(mouse); passInput.onClick(mouse);
            }
            if (screen == Screen::ADMIN_LOGIN) passInput.onClick(mouse);
            if (screen == Screen::PAT_BOOK || screen == Screen::PAT_CANCEL ||
                screen == Screen::PAT_PAY || screen == Screen::PAT_TOPUP ||
                screen == Screen::DOC_MARK_COMPLETE || screen == Screen::DOC_MARK_NOSHOW ||
                screen == Screen::DOC_PRESCRIPTION || screen == Screen::DOC_HISTORY ||
                screen == Screen::ADM_ADD_DOC || screen == Screen::ADM_ADD_PAT ||
                screen == Screen::ADM_REM_DOC || screen == Screen::ADM_REM_PAT ||
                screen == Screen::ADM_DISCHARGE) {
                input1.onClick(mouse); input2.onClick(mouse);
                input3.onClick(mouse); input4.onClick(mouse);
                input5.onClick(mouse);
            }
        }

        // Form text input events
        if (screen == Screen::PAT_BOOK || screen == Screen::PAT_CANCEL ||
            screen == Screen::PAT_PAY || screen == Screen::PAT_TOPUP ||
            screen == Screen::DOC_MARK_COMPLETE || screen == Screen::DOC_MARK_NOSHOW ||
            screen == Screen::DOC_PRESCRIPTION || screen == Screen::DOC_HISTORY ||
            screen == Screen::ADM_ADD_DOC || screen == Screen::ADM_ADD_PAT ||
            screen == Screen::ADM_REM_DOC || screen == Screen::ADM_REM_PAT ||
            screen == Screen::ADM_DISCHARGE) {
            input1.handleEvent(ev); input2.handleEvent(ev);
            input3.handleEvent(ev); input4.handleEvent(ev);
            input5.handleEvent(ev);
        }

        // Scroll
        if (const auto* sw = ev.getIf<sf::Event::MouseWheelScrolled>()) {
            if (screen == Screen::PAT_VIEW_APPT || screen == Screen::PAT_RECORDS ||
                screen == Screen::PAT_BILLS || screen == Screen::DOC_TODAY ||
                screen == Screen::DOC_HISTORY || screen == Screen::ADM_VIEW_PAT ||
                screen == Screen::ADM_VIEW_DOC || screen == Screen::ADM_VIEW_APPT ||
                screen == Screen::ADM_UNPAID || screen == Screen::ADM_SECLOG ||
                screen == Screen::ADM_REPORT)
                listView.handleScroll(sw->delta);
        }

        if (!clicked) return;

        // ---- SPLASH ----
        if (screen == Screen::SPLASH) { screen = Screen::ROLE_SELECT; setupRoleSelect(); return; }

        // ---- ROLE SELECT ----
        if (screen == Screen::ROLE_SELECT) {
            if (btn1.wasClicked(mouse, ev)) {
                patFail = 0; patLocked = false;
                setupLogin("patient"); screen = Screen::PATIENT_LOGIN;
            }
            else if (btn2.wasClicked(mouse, ev)) {
                docFail = 0; docLocked = false;
                setupLogin("doctor"); screen = Screen::DOCTOR_LOGIN;
            }
            else if (btn3.wasClicked(mouse, ev)) {
                admFail = 0; admLocked = false;
                setupLogin("admin"); screen = Screen::ADMIN_LOGIN;
            }
            else if (btn4.wasClicked(mouse, ev)) {
                window.close();
            }
            return;
        }

        // ---- PATIENT LOGIN ----
        if (screen == Screen::PATIENT_LOGIN) {
            if (btnBack.wasClicked(mouse, ev)) { screen = Screen::ROLE_SELECT; setupRoleSelect(); return; }
            if (btn1.wasClicked(mouse, ev)) {
                if (patLocked) { msgBox.show("Locked", "Account locked. Contact admin.", C::DANGER, 3.f); return; }
                int id = CharToInt(idInput.getText());
                Patient* p = patients.findById(id);
                if (p && p->checkPassword(passInput.getText())) {
                    // Reload all stores fresh on login
                    appointments.clear();  FileHandler::loadAppointments(appointments);
                    bills.clear();         FileHandler::loadBills(bills);
                    prescriptions.clear(); FileHandler::loadPrescriptions(prescriptions);
                    doctors.clear();       FileHandler::loadDoctors(doctors);
                    patients.clear();      FileHandler::loadPatients(patients);
                    // Re-fetch patient pointer after reload
                    curPatient = patients.findById(id);
                    screen = Screen::PATIENT_MENU;
                }
                else {
                    patFail++;
                    if (patFail >= 3) {
                        patLocked = true;
                        char ts[20]; getTimestamp(ts);
                        FileHandler::AddSecurityLog(ts, "Patient", id, "LOCKED");
                        msgBox.show("Locked", "Account locked. Contact admin.", C::DANGER, 0.f);
                    }
                    else {
                        char m[60] = "Invalid credentials. Attempts remaining: ";
                        int k = 41; m[k] = '0' + (3 - patFail); m[k + 1] = '\0';
                        msgBox.show("Login Failed", m, C::WARN, 2.f);
                    }
                }
            }
            return;
        }

        // ---- DOCTOR LOGIN ----
        if (screen == Screen::DOCTOR_LOGIN) {
            if (btnBack.wasClicked(mouse, ev)) { screen = Screen::ROLE_SELECT; setupRoleSelect(); return; }
            if (btn1.wasClicked(mouse, ev)) {
                if (docLocked) { msgBox.show("Locked", "Account locked. Contact admin.", C::DANGER, 3.f); return; }
                int id = CharToInt(idInput.getText());
                Doctor* d = doctors.findById(id);
                if (d && d->checkPassword(passInput.getText())) {
                    curDoctor = d;
                    // Reload all stores fresh so doctor sees up-to-date appointments
                    appointments.clear();  FileHandler::loadAppointments(appointments);
                    bills.clear();         FileHandler::loadBills(bills);
                    prescriptions.clear(); FileHandler::loadPrescriptions(prescriptions);
                    patients.clear();      FileHandler::loadPatients(patients);
                    screen = Screen::DOCTOR_MENU;
                }
                else {
                    docFail++;
                    if (docFail >= 3) {
                        docLocked = true;
                        char ts[20]; getTimestamp(ts);
                        FileHandler::AddSecurityLog(ts, "Doctor", id, "LOCKED");
                        msgBox.show("Locked", "Account locked. Contact admin.", C::DANGER, 0.f);
                    }
                    else {
                        char m[60] = "Invalid credentials. Attempts remaining: ";
                        int k = 41; m[k] = '0' + (3 - docFail); m[k + 1] = '\0';
                        msgBox.show("Login Failed", m, C::WARN, 2.f);
                    }
                }
            }
            return;
        }

        // ---- ADMIN LOGIN ----
        if (screen == Screen::ADMIN_LOGIN) {
            if (btnBack.wasClicked(mouse, ev)) { screen = Screen::ROLE_SELECT; setupRoleSelect(); return; }
            if (btn1.wasClicked(mouse, ev)) {
                if (admLocked) { msgBox.show("Locked", "Account locked. Contact admin.", C::DANGER, 3.f); return; }
                if (Admin::authenticate(passInput.getText())) {
                    isAdmin = true; screen = Screen::ADMIN_MENU;
                }
                else {
                    admFail++;
                    if (admFail >= 3) {
                        admLocked = true;
                        char ts[20]; getTimestamp(ts);
                        FileHandler::AddSecurityLog(ts, "Admin", 0, "LOCKED");
                        msgBox.show("Locked", "Account locked. Contact admin.", C::DANGER, 0.f);
                    }
                    else {
                        char m[60] = "Invalid credentials. Attempts remaining: ";
                        int k = 41; m[k] = '0' + (3 - admFail); m[k + 1] = '\0';
                        msgBox.show("Login Failed", m, C::WARN, 2.f);
                    }
                }
            }
            return;
        }

        // ---- PATIENT MENU ----
        if (screen == Screen::PATIENT_MENU) {
            float W = (float)window.getSize().x, cx = W / 2.f;
            float col1 = cx - 340.f, col2 = cx + 10.f;
            float row1 = 170.f, row2 = 260.f, row3 = 350.f, row4 = 440.f;
            float bw = 310.f, bh = 68.f;
            auto inBounds = [&](float x, float y, float w, float h) {
                return mouse.x >= x && mouse.x <= x + w && mouse.y >= y && mouse.y <= y + h; };
            if (inBounds(col1, row1, bw, bh)) {
                bookStep = 0; input1.clear(); input2.clear(); input3.clear(); input4.clear();
                {
                    float cx2 = (float)window.getSize().x / 2.f;
                    float top2 = 160.f, fh = 42.f, gap2 = 62.f;
                    input1.init(cx2 - 200.f, top2 + 0 * gap2 + 22.f, 400.f, fh, fontReg, 15, false);
                    input2.init(cx2 - 200.f, top2 + 1 * gap2 + 22.f, 400.f, fh, fontReg, 15, false);
                    input3.init(cx2 - 200.f, top2 + 2 * gap2 + 22.f, 400.f, fh, fontReg, 15, false);
                    input4.init(cx2 - 200.f, top2 + 3 * gap2 + 22.f, 400.f, fh, fontReg, 15, false);
                    // btn1/btnBack are repositioned dynamically in drawFrame, no need to set here
                }
                screen = Screen::PAT_BOOK;
            }
            else if (inBounds(col2, row1, bw, bh)) {
                input1.clear();
                setupForm("Appointment ID to cancel", "", "", "", false, false, false, false);
                screen = Screen::PAT_CANCEL;
            }
            else if (inBounds(col1, row2, bw, bh)) {
                populatePatientAppointments();
                listView.init(34.f, 134.f, (float)window.getSize().x - 68.f,
                    (float)window.getSize().y - 200.f, fontReg, 13);
                populatePatientAppointments();
                btnBack = makeBtn(30.f, (float)window.getSize().y - 56.f, 160.f, 40.f, "Back", C::PANEL);
                screen = Screen::PAT_VIEW_APPT;
            }
            else if (inBounds(col2, row2, bw, bh)) {
                listView.init(34.f, 134.f, (float)window.getSize().x - 68.f,
                    (float)window.getSize().y - 200.f, fontReg, 13);
                populatePatientRecords();
                btnBack = makeBtn(30.f, (float)window.getSize().y - 56.f, 160.f, 40.f, "Back", C::PANEL);
                screen = Screen::PAT_RECORDS;
            }
            else if (inBounds(col1, row3, bw, bh)) {
                listView.init(34.f, 134.f, (float)window.getSize().x - 68.f,
                    (float)window.getSize().y - 200.f, fontReg, 13);
                populatePatientBills();
                btnBack = makeBtn(30.f, (float)window.getSize().y - 56.f, 160.f, 40.f, "Back", C::PANEL);
                screen = Screen::PAT_BILLS;
            }
            else if (inBounds(col2, row3, bw, bh)) {
                input1.clear();
                setupForm("Bill ID to pay", "", "", "", false, false, false, false);
                screen = Screen::PAT_PAY;
            }
            else if (inBounds(col1, row4, bw, bh)) {
                input1.clear();
                setupForm("Amount to add (PKR)", "", "", "", false, false, false, false);
                screen = Screen::PAT_TOPUP;
            }
            else if (inBounds(col2, row4, bw, bh)) {
                curPatient = nullptr; screen = Screen::ROLE_SELECT; setupRoleSelect();
            }
            return;
        }

        // ---- PAT_BOOK ----
        if (screen == Screen::PAT_BOOK) {
            if (btnBack.wasClicked(mouse, ev)) { screen = Screen::PATIENT_MENU; return; }
            if (btn1.wasClicked(mouse, ev)) {
                const char* spec = input1.getText();
                const char* didS = input2.getText();
                const char* date = input3.getText();
                const char* slot = input4.getText();
                if (!spec[0] || !didS[0] || !date[0] || !slot[0]) {
                    msgBox.show("Error", "Please fill all fields.", C::WARN, 2.f); return;
                }
                // Show matching doctors first
                bool foundDoc = false;
                for (int i = 0; i < doctors.getCount(); i++) {
                    char dl[51]; toLowerStr(dl, doctors.get(i)->getSpecialization());
                    char sl[51]; toLowerStr(sl, spec);
                    if (strEqual(dl, sl)) { foundDoc = true; break; }
                }
                if (!foundDoc) { msgBox.show("Not Found", "No doctors available for that specialization.", C::WARN, 2.5f); return; }
                int did = CharToInt(didS);
                Doctor* d = doctors.findById(did);
                if (!d) { msgBox.show("Error", "Doctor not found.", C::WARN, 2.f); return; }
                // Validate date
                if (!Validator::validateDate(date)) {
                    msgBox.show("Invalid", "Invalid date. Use format DD-MM-YYYY.", C::WARN, 2.f); return;
                }
                // Validate slot
                bool slotOK = false;
                for (int i = 0; i < 8; i++) if (strEqual(slot, TIME_SLOTS[i])) { slotOK = true; break; }
                if (!slotOK) { msgBox.show("Invalid", "Invalid time slot.", C::WARN, 2.f); return; }
                // Check slot availability
                try {
                    for (int i = 0; i < appointments.getCount(); i++) {
                        Appointment* a = appointments.get(i);
                        if (a->getDoctorId() == did && strEqual(a->getDate(), date) &&
                            strEqual(a->getTimeSlot(), slot) && a->getStatus() != CANCELLED)
                            throw SlotUnavailableException("That time slot is already taken.");
                    }
                }
                catch (SlotUnavailableException& e) {
                    msgBox.show("Slot Taken", e.what(), C::WARN, 3.f); return;
                }
                // Book — create appointment and unpaid bill; patient pays via "Pay Bill"
                int newId = FileHandler::getMaxId(APPOINTMENT) + 1;
                int billId = FileHandler::getMaxId(BILL) + 1;
                char today[11]; getTodayDate(today);
                FileHandler::AddAppointment(newId, curPatient->getId(), did, date, slot, "pending");
                FileHandler::AddBill(billId, curPatient->getId(), newId, d->getFee(), "unpaid", today);
                // Reload
                appointments.clear(); FileHandler::loadAppointments(appointments);
                bills.clear();        FileHandler::loadBills(bills);
                char m[80]; snprintf(m, 80, "Appointment booked! ID: %d  |  Bill ID: %d  (pay via Pay Bill)", newId, billId);
                msgBox.show("Success", m, C::SUCCESS, 4.f);
                screen = Screen::PATIENT_MENU;
            }
            return;
        }

        // ---- PAT_CANCEL ----
        if (screen == Screen::PAT_CANCEL) {
            if (btnBack.wasClicked(mouse, ev)) { screen = Screen::PATIENT_MENU; return; }
            if (btn1.wasClicked(mouse, ev)) {
                int aid = CharToInt(input1.getText());
                Appointment* a = appointments.findById(aid);
                if (!a || a->getPatientId() != curPatient->getId() || a->getStatus() != PENDING) {
                    msgBox.show("Error", "Invalid appointment ID.", C::WARN, 2.f); return;
                }
                a->setStatus(CANCELLED);
                FileHandler::saveAppointments(appointments);
                // Cancel the corresponding unpaid bill (no refund needed — was never charged)
                bool billCancelled = false;
                for (int i = 0; i < bills.getCount(); i++) {
                    Bill* b = bills.get(i);
                    if (b->getAppointmentId() == aid && b->getStatus() == UNPAID) {
                        b->setStatus(BILL_CANCELLED);
                        billCancelled = true;
                        break;
                    }
                }
                FileHandler::saveBills(bills);
                msgBox.show("Cancelled", billCancelled
                    ? "Appointment cancelled. Bill has been voided."
                    : "Appointment cancelled.", C::SUCCESS, 3.f);
                screen = Screen::PATIENT_MENU;
            }
            return;
        }

        // ---- PAT_PAY ----
        if (screen == Screen::PAT_PAY) {
            if (btnBack.wasClicked(mouse, ev)) { screen = Screen::PATIENT_MENU; return; }
            if (btn1.wasClicked(mouse, ev)) {
                int bid = CharToInt(input1.getText());
                Bill* b = bills.findById(bid);
                if (!b || b->getPatientId() != curPatient->getId() || b->getStatus() != UNPAID) {
                    msgBox.show("Error", "Invalid bill ID.", C::WARN, 2.f); return;
                }
                try {
                    if (curPatient->getBalance() < (long long)b->getAmount())
                        throw InsufficientFundsException("Insufficient balance to pay this bill.");
                }
                catch (InsufficientFundsException& e) {
                    msgBox.show("Insufficient Funds", e.what(), C::DANGER, 3.f); return;
                }
                *curPatient -= (long long)b->getAmount();
                b->setStatus(PAID);
                FileHandler::savePatients(patients);
                FileHandler::saveBills(bills);
                char m[80]; snprintf(m, 80, "Bill paid. Remaining balance: PKR %lld", curPatient->getBalance());
                msgBox.show("Success", m, C::SUCCESS, 3.f);
                screen = Screen::PATIENT_MENU;
            }
            return;
        }

        // ---- PAT_TOPUP ----
        if (screen == Screen::PAT_TOPUP) {
            if (btnBack.wasClicked(mouse, ev)) { screen = Screen::PATIENT_MENU; return; }
            if (btn1.wasClicked(mouse, ev)) {
                long long amt = CharToLongLong(input1.getText());
                try {
                    if (amt <= 0) throw InvalidInputException("Amount must be positive.");
                }
                catch (InvalidInputException& e) {
                    msgBox.show("Invalid", e.what(), C::WARN, 2.f); return;
                }
                *curPatient += amt;
                FileHandler::savePatients(patients);
                char m[80]; snprintf(m, 80, "Balance updated. New balance: PKR %lld", curPatient->getBalance());
                msgBox.show("Success", m, C::SUCCESS, 3.f);
                screen = Screen::PATIENT_MENU;
            }
            return;
        }

        // ---- LIST-VIEW BACK ----
        if (screen == Screen::PAT_VIEW_APPT || screen == Screen::PAT_RECORDS ||
            screen == Screen::PAT_BILLS || screen == Screen::DOC_TODAY ||
            screen == Screen::ADM_VIEW_PAT || screen == Screen::ADM_VIEW_DOC ||
            screen == Screen::ADM_VIEW_APPT || screen == Screen::ADM_UNPAID ||
            screen == Screen::ADM_SECLOG || screen == Screen::ADM_REPORT) {
            if (btnBack.wasClicked(mouse, ev)) {
                screen = (curPatient ? Screen::PATIENT_MENU :
                    curDoctor ? Screen::DOCTOR_MENU : Screen::ADMIN_MENU);
            }
            return;
        }

        // ---- DOCTOR MENU ----
        if (screen == Screen::DOCTOR_MENU) {
            float W = (float)window.getSize().x, cx = W / 2.f;
            float col1 = cx - 340.f, col2 = cx + 10.f;
            float row1 = 160.f, row2 = 260.f, row3 = 360.f;
            float bw = 310.f, bh = 78.f;
            auto inBounds = [&](float x, float y, float w, float h) {
                return mouse.x >= x && mouse.x <= x + w && mouse.y >= y && mouse.y <= y + h; };
            if (inBounds(col1, row1, bw, bh)) {
                // Always reload from disk so newly booked appointments are visible
                appointments.clear(); FileHandler::loadAppointments(appointments);
                listView.init(34.f, 134.f, (float)window.getSize().x - 68.f,
                    (float)window.getSize().y - 200.f, fontReg, 13);
                populateDoctorToday();
                btnBack = makeBtn(30.f, (float)window.getSize().y - 56.f, 160.f, 40.f, "Back", C::PANEL);
                screen = Screen::DOC_TODAY;
            }
            else if (inBounds(col2, row1, bw, bh)) {
                input1.clear();
                setupForm("Appointment ID to mark complete", "", "", "", false, false, false, false);
                screen = Screen::DOC_MARK_COMPLETE;
            }
            else if (inBounds(col1, row2, bw, bh)) {
                input1.clear();
                setupForm("Appointment ID to mark no-show", "", "", "", false, false, false, false);
                screen = Screen::DOC_MARK_NOSHOW;
            }
            else if (inBounds(col2, row2, bw, bh)) {
                input1.clear(); input2.clear(); input3.clear();
                setupForm("Appointment ID", "Medicines (med Dose;med Dose)", "Notes", "", false, false, false, false);
                screen = Screen::DOC_PRESCRIPTION;
            }
            else if (inBounds(col1, row3, bw, bh)) {
                input1.clear();
                setupForm("Patient ID", "", "", "", false, false, false, false);
                screen = Screen::DOC_HISTORY;
            }
            else if (inBounds(col2, row3, bw, bh)) {
                curDoctor = nullptr; screen = Screen::ROLE_SELECT; setupRoleSelect();
            }
            return;
        }

        // ---- DOC_MARK_COMPLETE ----
        if (screen == Screen::DOC_MARK_COMPLETE) {
            if (btnBack.wasClicked(mouse, ev)) { screen = Screen::DOCTOR_MENU; return; }
            if (btn1.wasClicked(mouse, ev)) {
                int aid = CharToInt(input1.getText());
                char today[11]; getTodayDate(today);
                Appointment* a = appointments.findById(aid);
                if (!a || a->getDoctorId() != curDoctor->getId() ||
                    a->getStatus() != PENDING || !strEqual(a->getDate(), today)) {
                    msgBox.show("Error", "Invalid appointment ID.", C::WARN, 2.f); return;
                }
                a->setStatus(COMPLETED);
                FileHandler::saveAppointments(appointments);
                msgBox.show("Done", "Appointment marked as completed.", C::SUCCESS, 2.f);
                screen = Screen::DOCTOR_MENU;
            }
            return;
        }

        // ---- DOC_MARK_NOSHOW ----
        if (screen == Screen::DOC_MARK_NOSHOW) {
            if (btnBack.wasClicked(mouse, ev)) { screen = Screen::DOCTOR_MENU; return; }
            if (btn1.wasClicked(mouse, ev)) {
                int aid = CharToInt(input1.getText());
                char today[11]; getTodayDate(today);
                Appointment* a = appointments.findById(aid);
                if (!a || a->getDoctorId() != curDoctor->getId() ||
                    a->getStatus() != PENDING || !strEqual(a->getDate(), today)) {
                    msgBox.show("Error", "Invalid appointment ID.", C::WARN, 2.f); return;
                }
                a->setStatus(NO_SHOW);
                FileHandler::saveAppointments(appointments);
                for (int i = 0; i < bills.getCount(); i++) {
                    Bill* b = bills.get(i);
                    if (b->getAppointmentId() == aid && b->getStatus() == UNPAID) {
                        b->setStatus(BILL_CANCELLED); break;
                    }
                }
                FileHandler::saveBills(bills);
                msgBox.show("Done", "Appointment marked as no-show.", C::WARN, 2.f);
                screen = Screen::DOCTOR_MENU;
            }
            return;
        }

        // ---- DOC_PRESCRIPTION ----
        if (screen == Screen::DOC_PRESCRIPTION) {
            if (btnBack.wasClicked(mouse, ev)) { screen = Screen::DOCTOR_MENU; return; }
            if (btn1.wasClicked(mouse, ev)) {
                int aid = CharToInt(input1.getText());
                const char* meds = input2.getText();
                const char* notes = input3.getText();
                Appointment* a = appointments.findById(aid);
                if (!a || a->getDoctorId() != curDoctor->getId() || a->getStatus() != COMPLETED) {
                    msgBox.show("Error", "Invalid appointment ID or not completed.", C::WARN, 2.f); return;
                }
                // Check duplicate
                for (int i = 0; i < prescriptions.getCount(); i++)
                    if (prescriptions.get(i)->getAppointmentId() == aid) {
                        msgBox.show("Error", "Prescription already written for this appointment.", C::WARN, 2.f); return;
                    }
                int pid = FileHandler::getMaxId(PRESCRIPTION) + 1;
                char today[11]; getTodayDate(today);
                FileHandler::AddPrescription(pid, aid, a->getPatientId(), curDoctor->getId(), today, meds, notes);
                prescriptions.clear(); FileHandler::loadPrescriptions(prescriptions);
                msgBox.show("Saved", "Prescription saved.", C::SUCCESS, 2.f);
                screen = Screen::DOCTOR_MENU;
            }
            return;
        }

        // ---- DOC_HISTORY ----
        if (screen == Screen::DOC_HISTORY) {
            if (btnBack.wasClicked(mouse, ev)) { screen = Screen::DOCTOR_MENU; return; }
            if (btn1.wasClicked(mouse, ev)) {
                int pid = CharToInt(input1.getText());
                Patient* p = patients.findById(pid);
                if (!p) { msgBox.show("Error", "Patient not found.", C::WARN, 2.f); return; }
                // Check has completed appt with this doc
                bool access = false;
                for (int i = 0; i < appointments.getCount(); i++) {
                    Appointment* a = appointments.get(i);
                    if (a->getPatientId() == pid && a->getDoctorId() == curDoctor->getId() &&
                        a->getStatus() == COMPLETED) {
                        access = true; break;
                    }
                }
                if (!access) { msgBox.show("Access Denied", "You can only view records of your own patients.", C::DANGER, 3.f); return; }
                listView.init(34.f, 134.f, (float)window.getSize().x - 68.f,
                    (float)window.getSize().y - 200.f, fontReg, 13);
                listView.clear();
                listView.addLine("Date       | Medicines                        | Notes", C::ACCENT);
                Prescription* arr[512]; int cnt = 0;
                for (int i = 0; i < prescriptions.getCount(); i++) {
                    Prescription* pr = prescriptions.get(i);
                    if (pr->getPatientId() == pid && pr->getDoctorId() == curDoctor->getId())
                        arr[cnt++] = pr;
                }
                for (int i = 0; i < cnt - 1; i++) for (int j = 0; j < cnt - i - 1; j++)
                    if (compareDates(arr[j]->getDate(), arr[j + 1]->getDate()) < 0) {
                        Prescription* t = arr[j]; arr[j] = arr[j + 1]; arr[j + 1] = t;
                    }
                for (int i = 0; i < cnt; i++) {
                    char line[300];
                    snprintf(line, 300, "%s | %-33s| %s", arr[i]->getDate(), arr[i]->getMedication(), arr[i]->getNotes());
                    listView.addLine(line, C::TEXT);
                }
                if (cnt == 0) listView.addLine("No records found.", C::SUBTEXT);
                btnBack = makeBtn(30.f, (float)window.getSize().y - 56.f, 160.f, 40.f, "Back", C::PANEL);
                screen = Screen::DOC_TODAY; // reuse list screen
            }
            return;
        }

        // ---- ADMIN MENU ----
        if (screen == Screen::ADMIN_MENU) {
            float W = (float)window.getSize().x, cx = W / 2.f;
            float bw = 200.f, bh = 54.f, gap = 14.f;
            float sx = cx - 330.f, sy = 120.f;
            auto inBounds = [&](int idx)->bool {
                int col = idx % 3, row = idx / 3;
                float x = sx + col * (bw + gap), y = sy + row * (bh + gap);
                return mouse.x >= x && mouse.x <= x + bw && mouse.y >= y && mouse.y <= y + bh; };
            if (inBounds(0)) {
                setupForm("Name", "Specialization", "Contact (11 digits)", "Password (min 6 chars)", false, false, false, false);
                input5.init((float)window.getSize().x / 2.f - 200.f,
                    160.f + 4 * 72.f + 22.f - 72.f * 1, // below field 4
                    400.f, 42.f, fontReg, 15, false);
                // We'll use input5 for fee in add doctor
                input5.clear();
                // Re-init properly: 5 fields means we adjust
                float cx2 = (float)window.getSize().x / 2.f;
                float top = 160.f, fh = 42.f, gap2 = 68.f;
                input1.init(cx2 - 200.f, top + 0 * gap2 + 22.f, 400.f, fh, fontReg, 15, false); input1.clear();
                input2.init(cx2 - 200.f, top + 1 * gap2 + 22.f, 400.f, fh, fontReg, 15, false); input2.clear();
                input3.init(cx2 - 200.f, top + 2 * gap2 + 22.f, 400.f, fh, fontReg, 15, false); input3.clear();
                input4.init(cx2 - 200.f, top + 3 * gap2 + 22.f, 400.f, fh, fontReg, 15, true); input4.clear();
                input5.init(cx2 - 200.f, top + 4 * gap2 + 22.f, 400.f, fh, fontReg, 15, false); input5.clear();
                btn1 = makeBtn(cx2 - 200.f, top + 5 * gap2 + 36.f, 190.f, 46.f, "Submit", C::BTN_DOC);
                btnBack = makeBtn(cx2 + 10.f, top + 5 * gap2 + 36.f, 190.f, 46.f, "Back", C::PANEL);
                screen = Screen::ADM_ADD_DOC;
            }
            else if (inBounds(1)) {
                input1.clear();
                setupForm("Doctor ID to remove", "", "", "", false, false, false, false);
                screen = Screen::ADM_REM_DOC;
            }
            else if (inBounds(2)) {
                float cx2 = (float)window.getSize().x / 2.f;
                float top = 160.f, fh = 42.f, gap2 = 68.f;
                input1.init(cx2 - 200.f, top + 0 * gap2 + 22.f, 400.f, fh, fontReg, 15, false); input1.clear();
                input2.init(cx2 - 200.f, top + 1 * gap2 + 22.f, 400.f, fh, fontReg, 15, false); input2.clear();
                input3.init(cx2 - 200.f, top + 2 * gap2 + 22.f, 400.f, fh, fontReg, 15, false); input3.clear();
                input4.init(cx2 - 200.f, top + 3 * gap2 + 22.f, 400.f, fh, fontReg, 15, true); input4.clear();
                input5.init(cx2 - 200.f, top + 4 * gap2 + 22.f, 400.f, fh, fontReg, 15, false); input5.clear();
                btn1 = makeBtn(cx2 - 200.f, top + 5 * gap2 + 36.f, 190.f, 46.f, "Submit", C::BTN_PAT);
                btnBack = makeBtn(cx2 + 10.f, top + 5 * gap2 + 36.f, 190.f, 46.f, "Back", C::PANEL);
                screen = Screen::ADM_ADD_PAT;
            }
            else if (inBounds(3)) {
                input1.clear();
                setupForm("Patient ID to remove", "", "", "", false, false, false, false);
                screen = Screen::ADM_REM_PAT;
            }
            else if (inBounds(4)) {
                listView.init(34.f, 134.f, (float)window.getSize().x - 68.f,
                    (float)window.getSize().y - 200.f, fontReg, 13);
                populateAllPatients();
                btnBack = makeBtn(30.f, (float)window.getSize().y - 56.f, 160.f, 40.f, "Back", C::PANEL);
                screen = Screen::ADM_VIEW_PAT;
            }
            else if (inBounds(5)) {
                listView.init(34.f, 134.f, (float)window.getSize().x - 68.f,
                    (float)window.getSize().y - 200.f, fontReg, 13);
                populateAllDoctors();
                btnBack = makeBtn(30.f, (float)window.getSize().y - 56.f, 160.f, 40.f, "Back", C::PANEL);
                screen = Screen::ADM_VIEW_DOC;
            }
            else if (inBounds(6)) {
                listView.init(34.f, 134.f, (float)window.getSize().x - 68.f,
                    (float)window.getSize().y - 200.f, fontReg, 13);
                populateAllAppointments();
                btnBack = makeBtn(30.f, (float)window.getSize().y - 56.f, 160.f, 40.f, "Back", C::PANEL);
                screen = Screen::ADM_VIEW_APPT;
            }
            else if (inBounds(7)) {
                listView.init(34.f, 134.f, (float)window.getSize().x - 68.f,
                    (float)window.getSize().y - 200.f, fontReg, 13);
                populateUnpaidBills();
                btnBack = makeBtn(30.f, (float)window.getSize().y - 56.f, 160.f, 40.f, "Back", C::PANEL);
                screen = Screen::ADM_UNPAID;
            }
            else if (inBounds(8)) {
                input1.clear();
                setupForm("Patient ID to discharge", "", "", "", false, false, false, false);
                screen = Screen::ADM_DISCHARGE;
            }
            else if (inBounds(9)) {
                listView.init(34.f, 134.f, (float)window.getSize().x - 68.f,
                    (float)window.getSize().y - 200.f, fontReg, 13);
                populateSecurityLog();
                btnBack = makeBtn(30.f, (float)window.getSize().y - 56.f, 160.f, 40.f, "Back", C::PANEL);
                screen = Screen::ADM_SECLOG;
            }
            else if (inBounds(10)) {
                listView.init(34.f, 134.f, (float)window.getSize().x - 68.f,
                    (float)window.getSize().y - 200.f, fontReg, 13);
                populateDailyReport();
                btnBack = makeBtn(30.f, (float)window.getSize().y - 56.f, 160.f, 40.f, "Back", C::PANEL);
                screen = Screen::ADM_REPORT;
            }
            else if (inBounds(11)) {
                isAdmin = false; screen = Screen::ROLE_SELECT; setupRoleSelect();
            }
            return;
        }

        // ---- ADM_ADD_DOC ----
        if (screen == Screen::ADM_ADD_DOC) {
            if (btnBack.wasClicked(mouse, ev)) { screen = Screen::ADMIN_MENU; return; }
            if (btn1.wasClicked(mouse, ev)) {
                const char* name = input1.getText();
                const char* spec = input2.getText();
                const char* cont = input3.getText();
                const char* pass = input4.getText();
                const char* feeS = input5.getText();
                if (!name[0] || !spec[0] || !cont[0] || !pass[0] || !feeS[0]) {
                    msgBox.show("Error", "Fill all fields.", C::WARN, 2.f); return;
                }
                if (!Validator::validateContact(cont)) {
                    msgBox.show("Error", "Contact must be exactly 11 digits.", C::WARN, 2.f); return;
                }
                if (getLength(pass) < 6) {
                    msgBox.show("Error", "Password must be at least 6 characters.", C::WARN, 2.f); return;
                }
                float fee = CharToFloat(feeS);
                if (fee <= 0.f) {
                    msgBox.show("Error", "Fee must be a positive number.", C::WARN, 2.f); return;
                }
                int newId = FileHandler::getMaxId(DOCTOR) + 1;
                FileHandler::AddDoctor(newId, name, spec, cont, pass, fee);
                doctors.clear(); FileHandler::loadDoctors(doctors);
                char m[60]; snprintf(m, 60, "Doctor added. ID: %d", newId);
                msgBox.show("Success", m, C::SUCCESS, 3.f);
                screen = Screen::ADMIN_MENU;
            }
            return;
        }

        // ---- ADM_REM_DOC ----
        if (screen == Screen::ADM_REM_DOC) {
            if (btnBack.wasClicked(mouse, ev)) { screen = Screen::ADMIN_MENU; return; }
            if (btn1.wasClicked(mouse, ev)) {
                int did = CharToInt(input1.getText());
                Doctor* d = doctors.findById(did);
                if (!d) { msgBox.show("Error", "Doctor not found.", C::WARN, 2.f); return; }
                for (int i = 0; i < appointments.getCount(); i++) {
                    Appointment* a = appointments.get(i);
                    if (a->getDoctorId() == did && a->getStatus() == PENDING) {
                        msgBox.show("Error", "Cannot remove doctor with pending appointments.", C::WARN, 3.f); return;
                    }
                }
                doctors.deleteById(did);
                FileHandler::saveDoctors(doctors);
                msgBox.show("Done", "Doctor removed.", C::SUCCESS, 2.f);
                screen = Screen::ADMIN_MENU;
            }
            return;
        }

        // ---- ADM_ADD_PAT ----
        if (screen == Screen::ADM_ADD_PAT) {
            if (btnBack.wasClicked(mouse, ev)) { screen = Screen::ADMIN_MENU; return; }
            if (btn1.wasClicked(mouse, ev)) {
                // input1=name, input2=age+gender "28 M", input3=contact,
                // input4=password, input5=balance
                const char* name = input1.getText();
                const char* ageG = input2.getText(); // "28 M"
                const char* cont = input3.getText();
                const char* pass = input4.getText();
                const char* balS = input5.getText();
                if (!name[0] || !ageG[0] || !cont[0] || !pass[0] || !balS[0]) {
                    msgBox.show("Error", "Fill all fields.", C::WARN, 2.f); return;
                }
                // parse age and gender from "28 M"
                int age = CharToInt(ageG);
                char gen = 'M';
                for (int i = 0; ageG[i]; i++) if (ageG[i] == 'F' || ageG[i] == 'f') gen = 'F';
                if (age <= 0) { msgBox.show("Error", "Invalid age.", C::WARN, 2.f); return; }
                if (!Validator::validateContact(cont)) {
                    msgBox.show("Error", "Contact must be exactly 11 digits.", C::WARN, 2.f); return;
                }
                if (getLength(pass) < 6) {
                    msgBox.show("Error", "Password must be at least 6 characters.", C::WARN, 2.f); return;
                }
                long long bal = CharToLongLong(balS);
                if (bal < 0) { msgBox.show("Error", "Balance must be non-negative.", C::WARN, 2.f); return; }
                int newId = FileHandler::getMaxId(PATIENT) + 1;
                FileHandler::AddPatient(newId, name, age, gen, cont, pass, bal);
                patients.clear(); FileHandler::loadPatients(patients);
                char m[60]; snprintf(m, 60, "Patient added. ID: %d", newId);
                msgBox.show("Success", m, C::SUCCESS, 3.f);
                screen = Screen::ADMIN_MENU;
            }
            return;
        }

        // ---- ADM_REM_PAT ----
        if (screen == Screen::ADM_REM_PAT) {
            if (btnBack.wasClicked(mouse, ev)) { screen = Screen::ADMIN_MENU; return; }
            if (btn1.wasClicked(mouse, ev)) {
                int pid = CharToInt(input1.getText());
                Patient* p = patients.findById(pid);
                if (!p) { msgBox.show("Error", "Patient not found.", C::WARN, 2.f); return; }
                for (int i = 0; i < appointments.getCount(); i++)
                    if (appointments.get(i)->getPatientId() == pid &&
                        appointments.get(i)->getStatus() == PENDING) {
                        msgBox.show("Error", "Cannot remove patient with pending appointments.", C::WARN, 3.f); return;
                    }
                for (int i = 0; i < bills.getCount(); i++)
                    if (bills.get(i)->getPatientId() == pid &&
                        bills.get(i)->getStatus() == UNPAID) {
                        msgBox.show("Error", "Cannot remove patient with unpaid bills.", C::WARN, 3.f); return;
                    }
                patients.deleteById(pid);
                FileHandler::savePatients(patients);
                // cascade
                for (int i = appointments.getCount() - 1; i >= 0; i--)
                    if (appointments.get(i)->getPatientId() == pid) appointments.deleteAt(i);
                FileHandler::saveAppointments(appointments);
                for (int i = bills.getCount() - 1; i >= 0; i--)
                    if (bills.get(i)->getPatientId() == pid) bills.deleteAt(i);
                FileHandler::saveBills(bills);
                for (int i = prescriptions.getCount() - 1; i >= 0; i--)
                    if (prescriptions.get(i)->getPatientId() == pid) prescriptions.deleteAt(i);
                FileHandler::savePrescriptions(prescriptions);
                msgBox.show("Done", "Patient removed successfully.", C::SUCCESS, 2.f);
                screen = Screen::ADMIN_MENU;
            }
            return;
        }

        // ---- ADM_DISCHARGE ----
        if (screen == Screen::ADM_DISCHARGE) {
            if (btnBack.wasClicked(mouse, ev)) { screen = Screen::ADMIN_MENU; return; }
            if (btn1.wasClicked(mouse, ev)) {
                int pid = CharToInt(input1.getText());
                Patient* p = patients.findById(pid);
                if (!p) { msgBox.show("Error", "Patient not found.", C::WARN, 2.f); return; }
                for (int i = 0; i < bills.getCount(); i++)
                    if (bills.get(i)->getPatientId() == pid && bills.get(i)->getStatus() == UNPAID) {
                        msgBox.show("Error", "Cannot discharge patient with unpaid bills.", C::WARN, 3.f); return;
                    }
                for (int i = 0; i < appointments.getCount(); i++)
                    if (appointments.get(i)->getPatientId() == pid &&
                        appointments.get(i)->getStatus() == PENDING) {
                        msgBox.show("Error", "Cannot discharge patient with pending appointments.", C::WARN, 3.f); return;
                    }
                // Archive
                FileHandler::AddDischargedPatient(p->getId(), p->getName(), p->getAge(),
                    p->getGender(), p->getContact(), "", p->getBalance());
                // Remove
                patients.deleteById(pid);
                FileHandler::savePatients(patients);
                for (int i = appointments.getCount() - 1; i >= 0; i--)
                    if (appointments.get(i)->getPatientId() == pid) appointments.deleteAt(i);
                FileHandler::saveAppointments(appointments);
                for (int i = bills.getCount() - 1; i >= 0; i--)
                    if (bills.get(i)->getPatientId() == pid) bills.deleteAt(i);
                FileHandler::saveBills(bills);
                for (int i = prescriptions.getCount() - 1; i >= 0; i--)
                    if (prescriptions.get(i)->getPatientId() == pid) prescriptions.deleteAt(i);
                FileHandler::savePrescriptions(prescriptions);
                msgBox.show("Done", "Patient discharged and archived successfully.", C::SUCCESS, 3.f);
                screen = Screen::ADMIN_MENU;
            }
            return;
        }
    }

    // ================================================================
    //  Draw  ?  routes to the right screen
    // ================================================================
    void drawFrame() {
        sf::Vector2i mi = sf::Mouse::getPosition(window);
        sf::Vector2f mouse = { (float)mi.x, (float)mi.y };

        switch (screen) {
        case Screen::SPLASH:
            drawSplash();
            break;
        case Screen::ROLE_SELECT:
            drawRoleSelect(mouse);
            break;
        case Screen::PATIENT_LOGIN:
            drawLogin("Patient", C::BTN_PAT, patFail, patLocked, mouse);
            break;
        case Screen::DOCTOR_LOGIN:
            drawLogin("Doctor", C::BTN_DOC, docFail, docLocked, mouse);
            break;
        case Screen::ADMIN_LOGIN:
            drawLogin("Admin", C::BTN_ADM, admFail, admLocked, mouse);
            break;
        case Screen::PATIENT_MENU:
            drawPatientMenu(mouse);
            break;
        case Screen::DOCTOR_MENU:
            drawDoctorMenu(mouse);
            break;
        case Screen::ADMIN_MENU:
            drawAdminMenu(mouse);
            break;
        case Screen::PAT_BOOK: {
            // Show specialization search results too
            drawBackground();
            drawHeader("MediCore HMS", "Book Appointment");
            drawSectionTitle("Book Appointment", 90.f);
            float cx = (float)window.getSize().x / 2.f;
            float top = 160.f, gap2 = 62.f;
            const char* labs[] = { "Specialization","Doctor ID","Date (DD-MM-YYYY)","Time Slot (09:00-16:00)" };
            UITextInput* inps[] = { &input1,&input2,&input3,&input4 };
            for (int i = 0; i < 4; i++) {
                drawLabel(labs[i], cx - 200.f, top + i * gap2 + 4.f, 13, C::SUBTEXT);
                inps[i]->draw(window);
            }

            // Doctor list panel — appears between fields and buttons
            float listY = top + 4 * gap2 + 4.f;
            float btnY = listY + 12.f;  // default: buttons right below fields

            if (getLength(input1.getText()) >= 3) {
                // Count matches first
                int matched = 0;
                for (int i = 0; i < doctors.getCount(); i++) {
                    char dl[51]; toLowerStr(dl, doctors.get(i)->getSpecialization());
                    char sl[51]; toLowerStr(sl, input1.getText());
                    if (strEqual(dl, sl)) matched++;
                }
                int shown_max = matched < 4 ? matched : 4;
                float cardH = 20.f + shown_max * 20.f + 8.f;

                // Card background so list is clearly distinct
                auto card = makeRect(cx - 204.f, listY, 408.f, cardH, C::CARD, 1.f, C::INPUTBDR);
                window.draw(card);
                drawLabel("Matching doctors:", cx - 196.f, listY + 4.f, 12, C::ACCENT);

                int shown = 0;
                for (int i = 0; i < doctors.getCount() && shown < 4; i++) {
                    Doctor* d = doctors.get(i);
                    char dl[51]; toLowerStr(dl, d->getSpecialization());
                    char sl[51]; toLowerStr(sl, input1.getText());
                    if (strEqual(dl, sl)) {
                        char line[120];
                        snprintf(line, 120, "ID:%-4d  %-22s  Fee: PKR %.0f",
                            d->getId(), d->getName(), d->getFee());
                        // Alternating row tint
                        auto row = makeRect(cx - 204.f, listY + 20.f + shown * 20.f,
                            408.f, 20.f,
                            shown % 2 == 0 ? C::ROWEVEN : C::ROWODD);
                        window.draw(row);
                        drawLabel(line, cx - 196.f, listY + 22.f + shown * 20.f, 12, C::TEXT);
                        shown++;
                    }
                }
                btnY = listY + cardH + 10.f;  // push buttons below the card
            }

            // Reposition buttons dynamically so they never overlap the list
            {
                sf::Color n = C::BTN_DOC;
                sf::Color hv = { static_cast<uint8_t>(std::min(255, n.r + 30)),
                                 static_cast<uint8_t>(std::min(255, n.g + 30)),
                                 static_cast<uint8_t>(std::min(255, n.b + 30)), 255 };
                sf::Color pr = { static_cast<uint8_t>(n.r > 30 ? n.r - 30 : 0),
                                 static_cast<uint8_t>(n.g > 30 ? n.g - 30 : 0),
                                 static_cast<uint8_t>(n.b > 30 ? n.b - 30 : 0), 255 };
                btn1.init(cx - 200.f, btnY, 190.f, 44.f, "Submit", fontBold, 15, n, hv, pr);
                sf::Color pn = C::PANEL;
                sf::Color phv = { static_cast<uint8_t>(std::min(255, pn.r + 30)),
                                  static_cast<uint8_t>(std::min(255, pn.g + 30)),
                                  static_cast<uint8_t>(std::min(255, pn.b + 30)), 255 };
                sf::Color ppr = { static_cast<uint8_t>(pn.r > 30 ? pn.r - 30 : 0),
                                  static_cast<uint8_t>(pn.g > 30 ? pn.g - 30 : 0),
                                  static_cast<uint8_t>(pn.b > 30 ? pn.b - 30 : 0), 255 };
                btnBack.init(cx + 10.f, btnY, 190.f, 44.f, "Back", fontBold, 15, pn, phv, ppr);
            }
            btn1.update(mouse, false);    btn1.draw(window);
            btnBack.update(mouse, false); btnBack.draw(window);
            break;
        }
        case Screen::PAT_CANCEL:
            drawForm("Cancel Appointment", "Appointment ID to cancel", "", "", "", mouse);
            break;
        case Screen::PAT_VIEW_APPT:
            drawListScreen("My Appointments", mouse);
            break;
        case Screen::PAT_RECORDS:
            drawListScreen("Medical Records", mouse);
            break;
        case Screen::PAT_BILLS:
            drawListScreen("My Bills", mouse);
            break;
        case Screen::PAT_PAY:
            drawForm("Pay Bill", "Bill ID to pay", "", "", "", mouse);
            break;
        case Screen::PAT_TOPUP:
            drawForm("Top Up Balance", "Amount to add (PKR)", "", "", "", mouse);
            break;
        case Screen::DOC_TODAY:
            drawListScreen("Today's Appointments / History", mouse);
            break;
        case Screen::DOC_MARK_COMPLETE:
            drawForm("Mark Appointment Complete", "Appointment ID", "", "", "", mouse);
            break;
        case Screen::DOC_MARK_NOSHOW:
            drawForm("Mark Appointment No-Show", "Appointment ID", "", "", "", mouse);
            break;
        case Screen::DOC_PRESCRIPTION: {
            drawBackground();
            drawHeader("MediCore HMS", "Write Prescription");
            drawSectionTitle("Write Prescription", 90.f);
            float cx = (float)window.getSize().x / 2.f;
            float top = 160.f, gap2 = 72.f;
            const char* labs[] = { "Appointment ID","Medicines (e.g. Paracetamol 500mg;Amox 250mg)","Notes (max 300 chars)" };
            UITextInput* inps[] = { &input1,&input2,&input3 };
            for (int i = 0; i < 3; i++) {
                drawLabel(labs[i], cx - 200.f, top + i * gap2 + 4.f, 13, C::SUBTEXT);
                inps[i]->draw(window);
            }
            btn1.update(mouse, false); btn1.draw(window);
            btnBack.update(mouse, false); btnBack.draw(window);
            break;
        }
        case Screen::DOC_HISTORY:
            drawForm("Patient Medical History", "Patient ID", "", "", "", mouse);
            break;
        case Screen::ADM_VIEW_PAT:
            drawListScreen("All Patients", mouse);
            break;
        case Screen::ADM_VIEW_DOC:
            drawListScreen("All Doctors", mouse);
            break;
        case Screen::ADM_VIEW_APPT:
            drawListScreen("All Appointments", mouse);
            break;
        case Screen::ADM_UNPAID:
            drawListScreen("Unpaid Bills", mouse);
            break;
        case Screen::ADM_SECLOG:
            drawListScreen("Security Log", mouse);
            break;
        case Screen::ADM_REPORT:
            drawListScreen("Daily Report", mouse);
            break;
        case Screen::ADM_ADD_DOC: {
            drawBackground();
            drawHeader("MediCore HMS", "Add Doctor");
            drawSectionTitle("Add Doctor", 90.f);
            float cx = (float)window.getSize().x / 2.f;
            float top = 160.f, gap2 = 68.f;
            const char* labs[] = { "Name","Specialization","Contact (11 digits)","Password (min 6)","Consultation Fee (PKR)" };
            UITextInput* inps[] = { &input1,&input2,&input3,&input4,&input5 };
            for (int i = 0; i < 5; i++) {
                drawLabel(labs[i], cx - 200.f, top + i * gap2 + 4.f, 13, C::SUBTEXT);
                inps[i]->draw(window);
            }
            btn1.update(mouse, false); btn1.draw(window);
            btnBack.update(mouse, false); btnBack.draw(window);
            break;
        }
        case Screen::ADM_REM_DOC:
            drawForm("Remove Doctor", "Doctor ID to remove", "", "", "", mouse);
            break;
        case Screen::ADM_ADD_PAT: {
            drawBackground();
            drawHeader("MediCore HMS", "Add Patient");
            drawSectionTitle("Add Patient", 90.f);
            float cx = (float)window.getSize().x / 2.f;
            float top = 160.f, gap2 = 68.f;
            const char* labs[] = { "Name","Age & Gender (e.g. 28 M)","Contact (11 digits)","Password (min 6)","Initial Balance (PKR)" };
            UITextInput* inps[] = { &input1,&input2,&input3,&input4,&input5 };
            for (int i = 0; i < 5; i++) {
                drawLabel(labs[i], cx - 200.f, top + i * gap2 + 4.f, 13, C::SUBTEXT);
                inps[i]->draw(window);
            }
            btn1.update(mouse, false); btn1.draw(window);
            btnBack.update(mouse, false); btnBack.draw(window);
            break;
        }
        case Screen::ADM_REM_PAT:
            drawForm("Remove Patient", "Patient ID to remove", "", "", "", mouse);
            break;
        case Screen::ADM_DISCHARGE:
            drawForm("Discharge Patient", "Patient ID to discharge", "", "", "", mouse);
            break;
        default:
            break;
        }

        // Always draw message box on top
        msgBox.update();
        msgBox.draw(window, fontBold);
    }

public:
    Application() : patients(128), doctors(64), appointments(512),
        bills(512), prescriptions(512)
    {
        window.create(sf::VideoMode({ 1000u, 720u }),
            "MediCore Hospital Management System",
            sf::Style::Titlebar | sf::Style::Close);
        window.setFramerateLimit(60);

        // Load fonts ? use system fallback if custom not found
        if (!fontBold.openFromFile("Special-bold.otf"))
            fontBold.openFromFile("C:/Windows/Fonts/arialbd.ttf");
        if (!fontReg.openFromFile("Special.otf"))
            fontReg.openFromFile("C:/Windows/Fonts/arial.ttf");

        // Init list view
        listView.init(34.f, 134.f, 932.f, 510.f, fontReg, 13);

        // Setup role-select buttons
        setupRoleSelect();

        // Load data
        try { FileHandler::loadPatients(patients); }
        catch (FileNotFoundException&) {}
        try { FileHandler::loadDoctors(doctors); }
        catch (FileNotFoundException&) {}
        try { FileHandler::loadAppointments(appointments); }
        catch (FileNotFoundException&) {}
        try { FileHandler::loadBills(bills); }
        catch (FileNotFoundException&) {}
        try { FileHandler::loadPrescriptions(prescriptions); }
        catch (FileNotFoundException&) {}
    }

    void run() {
        while (window.isOpen()) {
            float dt = clock.restart().asSeconds();
            animT += dt;
            if (screen == Screen::SPLASH) {
                splashTime += dt;
                if (splashTime > 3.0f) {
                    screen = Screen::ROLE_SELECT;
                    setupRoleSelect();
                }
            }

            while (const std::optional ev = window.pollEvent()) {
                if (ev->is<sf::Event::Closed>()) { window.close(); break; }
                handleEvent(*ev);
            }

            drawFrame();
            window.display();
        }
    }
};

//  main  ? no globals, single Application instance on stack

int main() {

    sf::Music music;

    // 2. Open an audio file (ogg, wav, or flac)
    if (!music.openFromFile("music.mp3")) {
        std::cout << "cannot open file" << std::endl;
    }

   
    music.setVolume(20.f);    // Reduce volume to 50%
    music.setLooping(true);   // Make it loop when it ends

    // 4. Play the music
    music.play();
    Application app;
    app.run();
    return 0;
}