#pragma warning(disable : 4996)
#pragma warning(disable : 4275)   // suppress: non dll-interface class used as base (sf::Exception)
#define _CRT_SECURE_NO_WARNINGS

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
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


static sf::RectangleShape makeRect(float x, float y, float w, float h,
	sf::Color fill,
	float outline = 0.f,
	sf::Color outlineCol = C::INPUTBDR,
	float /*radius*/ = 0.f)
{
	sf::RectangleShape r({ w, h });
	r.setPosition({ x, y });
	r.setFillColor(fill);
	if (outline > 0.f) { r.setOutlineThickness(outline); r.setOutlineColor(outlineCol); }
	return r;
}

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


//  Draw a decorative glowing dot (small circle with a softer halo)

static void drawGlowDot(sf::RenderWindow& win, float x, float y, float r,
	sf::Color col, uint8_t haloAlpha = 30)
{
	sf::CircleShape halo(r * 2.2f);
	halo.setFillColor({ col.r, col.g, col.b, haloAlpha });
	halo.setOrigin({ r * 2.2f, r * 2.2f });
	halo.setPosition({ x, y });
	win.draw(halo);

	sf::CircleShape dot(r);
	dot.setFillColor(col);
	dot.setOrigin({ r, r });
	dot.setPosition({ x, y });
	win.draw(dot);
}

struct UIButton {
	sf::RectangleShape       body;
	sf::RectangleShape       topShine;
	std::optional<sf::Text>  label;
	sf::Color                normal{}, hover{}, pressed{};
	bool                     isHovered = false;
	bool                     isPressed = false;

	void init(float x, float y, float w, float h,
		const sf::String& txt, const sf::Font& font,
		unsigned charSize,
		sf::Color n, sf::Color hv, sf::Color pr)
	{
		normal = n; hover = hv; pressed = pr;
		body = makeRect(x, y, w, h, n, 1.5f, sf::Color(255, 255, 255, 45));

		topShine = makeRect(x + 2.f, y + 2.f, w - 4.f, h * 0.28f,
			{ 255, 255, 255, 18 });

		label.emplace(font, txt, charSize);
		label->setFillColor(C::TEXT);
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
		win.draw(topShine);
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

struct UITextInput {
	sf::RectangleShape      body;
	sf::RectangleShape      bottomAccent;
	std::optional<sf::Text> display;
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
		bottomAccent = makeRect(x + 1.f, y + h - 2.f, w - 2.f, 2.f, C::INPUTBDR);
		display.emplace(font, sf::String(""), sz);
		display->setFillColor(C::TEXT);
		display->setPosition({ x + 12.f, y + h / 2.f - sz / 2.f - 2.f });
		cursor = makeRect(x + 12.f, y + 6.f, 2.f, h - 12.f, C::ACCENT);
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
		if (isPass) {
			char masked[256] = {};
			for (int i = 0; i < len; ++i) masked[i] = '*';
			display->setString(masked);
		}
		else {
			display->setString(buf);
		}
		sf::FloatRect tb = display->getGlobalBounds();
		float maxW = body.getSize().x - 24.f;
		if (tb.size.x > maxW) {
			sf::String s = display->getString();
			while (display->getGlobalBounds().size.x > maxW && s.getSize() > 0) {
				s.erase(0); display->setString(s);
			}
		}
		float cx = display->getGlobalBounds().position.x + display->getGlobalBounds().size.x;
		cursor.setPosition({ cx + 2.f, cursor.getPosition().y });
	}

	void onClick(sf::Vector2f mouse) {
		active = body.getGlobalBounds().contains(mouse);
		sf::Color bdrCol = active ? C::INPUTACT : C::INPUTBDR;
		body.setOutlineColor(bdrCol);
		bottomAccent.setFillColor(active ? C::ACCENT : C::INPUTBDR);
	}

	void clear() {
		len = 0; buf[0] = '\0';
		if (display) display->setString("");
		cursor.setPosition({ body.getPosition().x + 12.f, cursor.getPosition().y });
	}

	void draw(sf::RenderWindow& win) {
		win.draw(body);
		win.draw(bottomAccent);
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

struct ScrollableList {
	float x, y, w, h;
	unsigned fontSize;
	const sf::Font* font;
	static const int MAX_LINES = 512;
	char lines[MAX_LINES][300];
	sf::Color lineColors[MAX_LINES];
	int count = 0;
	float scroll = 0.f;
	float lineH;

	void init(float _x, float _y, float _w, float _h,
		const sf::Font& f, unsigned sz)
	{
		x = _x; y = _y; w = _w; h = _h; font = &f; fontSize = sz;
		lineH = static_cast<float>(sz) + 10.f;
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
		sf::View clip;
		clip.setViewport(sf::FloatRect(
			{ x / win.getSize().x, y / win.getSize().y },
			{ w / win.getSize().x, h / win.getSize().y }));
		clip.setSize({ w, h });
		clip.setCenter({ w / 2.f, h / 2.f + scroll });
		sf::View old = win.getView();
		win.setView(clip);

		for (int i = 0; i < count; ++i) {

			sf::Color rowCol = (i == 0) ? sf::Color{ 0x1A, 0x28, 0x70, 0xFF }
			: (i % 2 == 0 ? C::ROWEVEN : C::ROWODD);
			sf::RectangleShape row({ w, lineH - 2.f });
			row.setPosition({ 0.f, i * lineH });
			row.setFillColor(rowCol);
			win.draw(row);

			if (i == 0) {
				sf::RectangleShape stripe({ 3.f, lineH - 2.f });
				stripe.setPosition({ 0.f, 0.f });
				stripe.setFillColor(C::ACCENT);
				win.draw(stripe);
			}

			sf::Text t(*font, lines[i], fontSize);
			t.setFillColor(lineColors[i]);
			t.setPosition({ 10.f, i * lineH + 3.f });
			win.draw(t);
		}
		win.setView(old);

		float total = count * lineH;
		if (total > h) {
			sf::RectangleShape track({ 6.f, h });
			track.setPosition({ x + w - 8.f, y });
			track.setFillColor({ 0x1A, 0x24, 0x6E, 0x80 });
			win.draw(track);

			float barH = (h / total) * h;
			float barY = y + (scroll / total) * h;
			sf::RectangleShape bar({ 6.f, barH });
			bar.setPosition({ x + w - 8.f, barY });
			bar.setFillColor(C::SCROLLBAR);
			win.draw(bar);
		}
	}
};

struct MessageBox {
	bool visible = false;
	char title[80] = {};
	char body[400] = {};
	sf::Color titleCol = C::TEXT;
	sf::Clock timer;
	float duration = 0.f;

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
		sf::RectangleShape dim({ (float)win.getSize().x, (float)win.getSize().y });
		dim.setFillColor({ 0, 0, 0, 175 });
		win.draw(dim);

		float bw = 500.f, bh = 210.f;
		float bx = (win.getSize().x - bw) / 2.f, by = (win.getSize().y - bh) / 2.f;

		auto shadow = makeRect(bx + 6.f, by + 6.f, bw, bh, { 0, 0, 0, 80 });
		win.draw(shadow);

		auto panel = makeRect(bx, by, bw, bh, C::PANEL, 2.f, C::ACCENT);
		win.draw(panel);

		auto topBar = makeRect(bx, by, bw, 5.f, titleCol);
		win.draw(topBar);

		sf::CircleShape corner(3.f);
		corner.setFillColor({ titleCol.r, titleCol.g, titleCol.b, 160 });
		corner.setPosition({ bx + 10.f, by + 12.f }); win.draw(corner);
		corner.setPosition({ bx + bw - 16.f, by + 12.f }); win.draw(corner);

		sf::Text tt(font, title, 20);
		tt.setFillColor(titleCol);
		sf::FloatRect tb = tt.getLocalBounds();
		tt.setOrigin({ tb.position.x + tb.size.x / 2.f, tb.position.y + tb.size.y / 2.f });
		tt.setPosition({ bx + bw / 2.f, by + 40.f });
		win.draw(tt);

		auto div = makeRect(bx + 30.f, by + 62.f, bw - 60.f, 1.f, C::DIVIDER);
		win.draw(div);

		sf::Text bt(font, body, 14);
		bt.setFillColor(C::TEXT);
		bt.setPosition({ bx + 24.f, by + 75.f });
		bt.setLineSpacing(1.5f);
		win.draw(bt);

		sf::Text hint(font, "Click anywhere to dismiss", 11);
		hint.setFillColor(C::SUBTEXT);
		sf::FloatRect hb = hint.getLocalBounds();
		hint.setOrigin({ hb.position.x + hb.size.x / 2.f, hb.position.y + hb.size.y / 2.f });
		hint.setPosition({ bx + bw / 2.f, by + bh - 20.f });
		win.draw(hint);
	}
};


//  getTimestamp helper

static void getTimestamp(char* buf) {
	time_t t = time(0);
	tm* now = localtime(&t);
	int y = now->tm_year + 1900, mo = now->tm_mon + 1, d = now->tm_mday;
	int h = now->tm_hour, mi = now->tm_min, s = now->tm_sec;
	buf[0] = '0' + y / 1000;   buf[1] = '0' + (y / 100) % 10;
	buf[2] = '0' + (y / 10) % 10; buf[3] = '0' + y % 10; buf[4] = '-';
	buf[5] = '0' + mo / 10;    buf[6] = '0' + mo % 10; buf[7] = '-';
	buf[8] = '0' + d / 10;     buf[9] = '0' + d % 10;  buf[10] = ' ';
	buf[11] = '0' + h / 10;     buf[12] = '0' + h % 10;  buf[13] = ':';
	buf[14] = '0' + mi / 10;    buf[15] = '0' + mi % 10; buf[16] = ':';
	buf[17] = '0' + s / 10;     buf[18] = '0' + s % 10;  buf[19] = '\0';
}

static const char* TIME_SLOTS[8] = { "09:00","10:00","11:00","12:00","13:00","14:00","15:00","16:00" };

//  Screen enum

enum class Screen {
	SPLASH,
	ROLE_SELECT,
	PATIENT_LOGIN,
	DOCTOR_LOGIN,
	ADMIN_LOGIN,
	PATIENT_MENU,
	DOCTOR_MENU,
	ADMIN_MENU,
	PAT_BOOK,
	PAT_CANCEL,
	PAT_VIEW_APPT,
	PAT_RECORDS,
	PAT_BILLS,
	PAT_PAY,
	PAT_TOPUP,
	DOC_TODAY,
	DOC_MARK_COMPLETE,
	DOC_MARK_NOSHOW,
	DOC_PRESCRIPTION,
	DOC_HISTORY,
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


class Application {
	//Window
	sf::RenderWindow window;
	sf::Font         fontReg;
	sf::Font         fontBold;

	// Game state 
	Screen           screen = Screen::SPLASH;
	Screen           prevScreen = Screen::ROLE_SELECT;
	float            splashTime = 0.f;
	sf::Clock        clock;
	float            animT = 0.f;

	// In-memory stores 
	Storage<Patient>      patients;
	Storage<Doctor>       doctors;
	Storage<Appointment>  appointments;
	Storage<Bill>         bills;
	Storage<Prescription> prescriptions;

	// Logged-in user 
	Patient* curPatient = nullptr;
	Doctor* curDoctor = nullptr;
	bool     isAdmin = false;

	// Login fail counters 
	int patFail = 0, docFail = 0, admFail = 0;
	bool patLocked = false, docLocked = false, admLocked = false;

	// UI elements 
	UITextInput idInput;
	UITextInput passInput;
	UITextInput input1, input2, input3, input4, input5;
	UIButton    btn1, btn2, btn3, btn4, btn5, btnBack;
	ScrollableList listView;
	MessageBox  msgBox;

	// Sub-screen state 
	char bookSpec[51] = {};
	int  bookDoctorId = -1;
	char bookDate[11] = {};
	char bookSlot[6] = {};
	int  bookStep = 0;
	int  cancelApptId = -1;
	int  payBillId = -1;
	int  docApptId = -1;
	int  docPatId = -1;
	int  admTargetId = -1;

	sf::Clock pulseClk;

	// Active sidebar item (-1 = none / show dashboard) 
	int activeAdminItem = -1;
	int activePatItem = -1;
	int activeDocItem = -1;

	// - Music -
	sf::Music music;

	int		musicIndex = 0;
	static const int MUSIC_COUNT = 5;
	void loadAndPlayMusic(int idx) {
		static const char* tracks[MUSIC_COUNT] = {
			"music.mp3", "music1.mp3", "music2.mp3", "music3.mp3" , "music4.mp3" ,
		};
		musicIndex = idx;
		music.stop();
		if (music.openFromFile(tracks[idx])) {
			music.setVolume(20.f);
			music.setLooping(true);
			music.play();
		}
	}
	const char* musicBtnLabel() const {
		static const char* labels[MUSIC_COUNT] = {
			"Music:Let Down", "Music:Man Without Love",
			"Music:Die with Smile", "Music:Angel's Thesis",
			"Music:Blood Stream"
		};
		return labels[musicIndex];
	}


	void drawBackground() {
		window.clear(C::BG);

		for (int i = 0; i < 26; ++i) {
			float x = i * 40.f;
			auto l = makeRect(x, 0.f, 1.f, (float)window.getSize().y, { 255,255,255,6 });
			window.draw(l);
		}
		for (int i = 0; i < 19; ++i) {
			float y = i * 40.f;
			auto l = makeRect(0.f, y, (float)window.getSize().x, 1.f, { 255,255,255,6 });
			window.draw(l);
		}

		float W = (float)window.getSize().x, H = (float)window.getSize().y;
		{
			float pulse = 0.5f + 0.5f * std::sin(animT * 0.4f);
			sf::CircleShape blob(200.f + pulse * 20.f);
			blob.setFillColor({ 0x4A, 0x90, 0xD9, 12 });
			blob.setOrigin({ blob.getRadius(), blob.getRadius() });
			blob.setPosition({ W * 0.12f, H * 0.25f });
			window.draw(blob);
		}
		{
			float pulse = 0.5f + 0.5f * std::sin(animT * 0.35f + 1.2f);
			sf::CircleShape blob(180.f + pulse * 15.f);
			blob.setFillColor({ 0x5E, 0x35, 0xB1, 10 });
			blob.setOrigin({ blob.getRadius(), blob.getRadius() });
			blob.setPosition({ W * 0.88f, H * 0.75f });
			window.draw(blob);
		}
		{
			sf::CircleShape blob(120.f);
			blob.setFillColor({ 0x27, 0xAE, 0x60, 8 });
			blob.setOrigin({ 120.f, 120.f });
			blob.setPosition({ W * 0.5f, H * 0.9f });
			window.draw(blob);
		}
	}

	void drawHeader(const char* title, const char* subtitle = nullptr) {
		float W = (float)window.getSize().x;

		auto bar = makeRect(0.f, 0.f, W, 74.f, C::PANEL2);
		window.draw(bar);

		auto accentDim = makeRect(0.f, 71.f, W, 5.f, { 0x2C, 0x3E, 0x80, 0xFF });
		window.draw(accentDim);
		auto accentBright = makeRect(0.f, 71.f, W, 2.f, C::ACCENT);
		window.draw(accentBright);

		{
			sf::CircleShape halo(28.f);
			halo.setFillColor({ 0x4A, 0x90, 0xD9, 25 });
			halo.setOrigin({ 28.f, 28.f });
			halo.setPosition({ 40.f, 37.f });
			window.draw(halo);
		}
		auto mark = makeRect(18.f, 16.f, 44.f, 44.f, C::ACCENT, 1.5f, { 255,255,255, 40 });
		window.draw(mark);
		sf::Text cross(fontBold, "+", 30);
		cross.setFillColor(C::TEXT);
		cross.setPosition({ 25.f, 16.f });
		window.draw(cross);

		sf::Text t(fontBold, title, 22);
		t.setFillColor(C::TEXT);
		t.setPosition({ 76.f, 11.f });
		window.draw(t);

		if (subtitle) {
			sf::Text s(fontReg, subtitle, 13);
			s.setFillColor(C::SUBTEXT);
			s.setPosition({ 76.f, 40.f });
			window.draw(s);
		}

		char ts[24]; getTimestamp(ts);
		sf::Text dt(fontReg, ts, 12);
		dt.setFillColor(C::SUBTEXT);
		sf::FloatRect db = dt.getLocalBounds();
		dt.setPosition({ W - db.size.x - 18.f, 30.f });
		window.draw(dt);
	}
	void drawSectionTitle(const char* txt, float y) {
		sf::Text t(fontBold, txt, 18);
		t.setFillColor(C::ACCENT);
		t.setPosition({ 40.f, y });
		window.draw(t);

		auto lineBase = makeRect(40.f, y + 27.f, 720.f, 2.f, C::DIVIDER);
		window.draw(lineBase);
		auto lineAccent = makeRect(40.f, y + 27.f, 120.f, 2.f, C::ACCENT);
		window.draw(lineAccent);
	}

	UIButton makeBtn(float x, float y, float w, float h,
		const char* lbl, sf::Color col)
	{
		UIButton b;
		sf::Color hov = { static_cast<uint8_t>(std::min(255, col.r + 35)),
						 static_cast<uint8_t>(std::min(255, col.g + 35)),
						 static_cast<uint8_t>(std::min(255, col.b + 35)), 255 };
		sf::Color prs = { static_cast<uint8_t>(col.r > 35 ? col.r - 35 : 0),
						 static_cast<uint8_t>(col.g > 35 ? col.g - 35 : 0),
						 static_cast<uint8_t>(col.b > 35 ? col.b - 35 : 0), 255 };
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
		auto shadow = makeRect(x + 4.f, y + 4.f, w, h, { 0, 0, 0, 55 });
		window.draw(shadow);

		auto c = makeRect(x, y, w, h, C::CARD, 1.f, C::INPUTBDR);
		window.draw(c);

		auto shine = makeRect(x + 1.f, y + 1.f, w - 2.f, 3.f, { 255, 255, 255, 12 });
		window.draw(shine);
	}

	static constexpr float SB_W = 262.f;

	void initInlineInputs(float panelW, float panelH_start, int fieldCount,
		bool p1 = false, bool p2 = false, bool p3 = false, bool p4 = false, bool p5 = false)
	{
		float cx = SB_W + panelW / 2.f;
		float top = panelH_start + 20.f;
		float gap = 68.f, fh = 42.f, fw = panelW - 80.f;
		float fx = cx - fw / 2.f;
		if (fieldCount >= 1) { input1.init(fx, top + 0 * gap + 22.f, fw, fh, fontReg, 14, p1); input1.clear(); }
		if (fieldCount >= 2) { input2.init(fx, top + 1 * gap + 22.f, fw, fh, fontReg, 14, p2); input2.clear(); }
		if (fieldCount >= 3) { input3.init(fx, top + 2 * gap + 22.f, fw, fh, fontReg, 14, p3); input3.clear(); }
		if (fieldCount >= 4) { input4.init(fx, top + 3 * gap + 22.f, fw, fh, fontReg, 14, p4); input4.clear(); }
		if (fieldCount >= 5) { input5.init(fx, top + 4 * gap + 22.f, fw, fh, fontReg, 14, p5); input5.clear(); }
		float btnY = top + fieldCount * gap + 36.f;
		sf::Color n = C::BTN_DOC;
		sf::Color hv = { static_cast<uint8_t>(std::min(255,n.r + 35)), static_cast<uint8_t>(std::min(255,n.g + 35)), static_cast<uint8_t>(std::min(255,n.b + 35)), 255 };
		sf::Color pr = { static_cast<uint8_t>(n.r > 35 ? n.r - 35 : 0), static_cast<uint8_t>(n.g > 35 ? n.g - 35 : 0), static_cast<uint8_t>(n.b > 35 ? n.b - 35 : 0), 255 };
		btn1.init(fx, btnY, fw / 2.f - 8.f, 46.f, "Submit", fontBold, 15, n, hv, pr);
		sf::Color pn = C::PANEL;
		sf::Color phv = { static_cast<uint8_t>(std::min(255,pn.r + 35)), static_cast<uint8_t>(std::min(255,pn.g + 35)), static_cast<uint8_t>(std::min(255,pn.b + 35)), 255 };
		sf::Color ppr = { static_cast<uint8_t>(pn.r > 35 ? pn.r - 35 : 0), static_cast<uint8_t>(pn.g > 35 ? pn.g - 35 : 0), static_cast<uint8_t>(pn.b > 35 ? pn.b - 35 : 0), 255 };
		btnBack.init(fx + fw / 2.f + 8.f, btnY, fw / 2.f - 8.f, 46.f, "Back", fontBold, 15, pn, phv, ppr);
	}

	void drawInlineForm(const char* title, const char** labels, int fieldCount,
		UITextInput** inps, sf::Color accentCol, sf::Vector2f mouse)
	{
		float W = (float)window.getSize().x;
		float panelW = W - SB_W;
		float cx = SB_W + panelW / 2.f;
		float gap = 68.f;
		float fw = panelW - 80.f;
		float fx = cx - fw / 2.f;

		sf::Text sTitle(fontBold, title, 18);
		sTitle.setFillColor(accentCol);
		sTitle.setPosition({ SB_W + 28.f, 88.f });
		window.draw(sTitle);
		auto ul1 = makeRect(SB_W + 28.f, 116.f, panelW - 56.f, 1.f, C::DIVIDER);
		window.draw(ul1);
		auto ul2 = makeRect(SB_W + 28.f, 116.f, 120.f, 2.f, accentCol);
		window.draw(ul2);

		float formTop = 164.f;

		float cardH = (formTop - 10.f - 124.f) + fieldCount * gap + 90.f;
		drawCard(fx - 12.f, 124.f, fw + 24.f, cardH);
		auto cardAccent = makeRect(fx - 12.f, 124.f, fw + 24.f, 3.f, accentCol);
		window.draw(cardAccent);

		for (int i = 0; i < fieldCount; i++) {
			drawLabel(labels[i], fx, formTop + i * gap + 4.f, 12, C::SUBTEXT);
			inps[i]->draw(window);
		}
		btn1.update(mouse, false);    btn1.draw(window);
		btnBack.update(mouse, false); btnBack.draw(window);
	}

	void drawInlineList(const char* title, sf::Color accentCol, sf::Vector2f mouse) {
		float W = (float)window.getSize().x;
		float H2 = (float)window.getSize().y;
		float panelW = W - SB_W;

		sf::Text sTitle(fontBold, title, 18);
		sTitle.setFillColor(accentCol);
		sTitle.setPosition({ SB_W + 28.f, 90.f });
		window.draw(sTitle);
		auto ul1 = makeRect(SB_W + 28.f, 118.f, panelW - 56.f, 1.f, C::DIVIDER);
		window.draw(ul1);
		auto ul2 = makeRect(SB_W + 28.f, 118.f, 120.f, 2.f, accentCol);
		window.draw(ul2);

		float listX = SB_W + 14.f, listY = 126.f;
		float listW = W - listX - 14.f, listH = H2 - listY - 56.f;

		listView.x = listX; listView.y = listY;
		listView.w = listW; listView.h = listH;

		auto shadow = makeRect(listX + 4.f, listY + 4.f, listW, listH, { 0,0,0,55 });
		window.draw(shadow);
		auto panel = makeRect(listX, listY, listW, listH, C::PANEL, 1.f, C::INPUTBDR);
		window.draw(panel);
		auto panTop = makeRect(listX, listY, listW, 3.f, accentCol);
		window.draw(panTop);

		listView.draw(window);
		btnBack.update(mouse, false); btnBack.draw(window);
	}


	void drawSplash() {
		drawBackground();
		float W = (float)window.getSize().x;
		float H = (float)window.getSize().y;
		float t = splashTime;

		for (int ring = 0; ring < 3; ++ring) {
			float baseR = 100.f + ring * 55.f;
			float pulse = 1.f + 0.05f * std::sin(t * 2.0f + ring * 1.1f);
			float r = baseR * pulse;
			sf::CircleShape c(r);
			c.setFillColor(sf::Color::Transparent);
			c.setOutlineThickness(1.5f - ring * 0.3f);
			uint8_t alpha = static_cast<uint8_t>(60 - ring * 16);
			c.setOutlineColor({ 0x4A, 0x90, 0xD9, alpha });
			c.setOrigin({ r, r });
			c.setPosition({ W / 2.f, H / 2.f - 65.f });
			window.draw(c);
		}

		float orbitR = 148.f + 4.f * std::sin(t * 1.2f);
		float orbitAng = t * 0.9f;
		float ox = W / 2.f + orbitR * std::cos(orbitAng);
		float oy = H / 2.f - 65.f + orbitR * std::sin(orbitAng);
		drawGlowDot(window, ox, oy, 5.f, C::ACCENT, 40);

		float orbitAng2 = -t * 0.55f + 1.6f;
		float ox2 = W / 2.f + (orbitR + 40.f) * std::cos(orbitAng2);
		float oy2 = H / 2.f - 65.f + (orbitR + 40.f) * std::sin(orbitAng2);
		drawGlowDot(window, ox2, oy2, 4.f, C::ACCENT2, 30);

		float cross = 68.f;
		auto hbarS = makeRect(W / 2.f - cross / 2.f + 3.f, H / 2.f - 80.f - 14.f + 3.f, cross, 28.f, { 0,0,0,60 });
		auto vbarS = makeRect(W / 2.f - 14.f + 3.f, H / 2.f - 80.f - cross / 2.f + 3.f, 28.f, cross, { 0,0,0,60 });
		window.draw(hbarS); window.draw(vbarS);
		auto hbar = makeRect(W / 2.f - cross / 2.f, H / 2.f - 80.f - 14.f, cross, 28.f, C::ACCENT);
		auto vbar = makeRect(W / 2.f - 14.f, H / 2.f - 80.f - cross / 2.f, 28.f, cross, C::ACCENT);
		window.draw(hbar); window.draw(vbar);
		auto hbarShine = makeRect(W / 2.f - cross / 2.f, H / 2.f - 80.f - 14.f, cross, 8.f, { 255,255,255,18 });
		window.draw(hbarShine);

		float alpha = std::min(1.f, t / 0.9f);

		if (alpha > 0.4f) {
			sf::RectangleShape glowBox({ 320.f, 60.f });
			glowBox.setFillColor({ 0x4A, 0x90, 0xD9, static_cast<uint8_t>(alpha * 18) });
			glowBox.setOrigin({ 160.f, 30.f });
			glowBox.setPosition({ W / 2.f, H / 2.f + 12.f });
			window.draw(glowBox);
		}

		sf::Text title(fontBold, "MediCore", 54);
		title.setFillColor({ 0xEC, 0xF0, 0xF1, static_cast<uint8_t>(alpha * 255) });
		sf::FloatRect tb = title.getLocalBounds();
		title.setOrigin({ tb.position.x + tb.size.x / 2.f, tb.position.y + tb.size.y / 2.f });
		title.setPosition({ W / 2.f, H / 2.f + 10.f });
		window.draw(title);

		sf::Text sub(fontReg, "Hospital Management System", 19);
		sub.setFillColor({ 0x95, 0xA5, 0xA6, static_cast<uint8_t>(alpha * 220) });
		sf::FloatRect sb = sub.getLocalBounds();
		sub.setOrigin({ sb.position.x + sb.size.x / 2.f, sb.position.y + sb.size.y / 2.f });
		sub.setPosition({ W / 2.f, H / 2.f + 58.f });
		window.draw(sub);

		if (alpha > 0.6f) {
			float lw = 200.f * std::min(1.f, (alpha - 0.6f) / 0.4f);
			auto lline = makeRect(W / 2.f - lw / 2.f, H / 2.f + 78.f, lw, 1.f,
				{ 0x4A, 0x90, 0xD9, static_cast<uint8_t>(alpha * 120) });
			window.draw(lline);
		}

		if (t > 1.2f) {
			for (int i = 0; i < 3; ++i) {
				float phase = std::sin(t * 3.2f - i * 0.65f);
				float yOff = phase * 5.f;
				sf::CircleShape dot(5.f);
				dot.setFillColor(C::ACCENT);
				dot.setOrigin({ 5.f, 5.f });
				dot.setPosition({ W / 2.f - 20.f + i * 20.f, H / 2.f + 112.f + yOff });
				window.draw(dot);
				sf::CircleShape halo(9.f);
				halo.setFillColor({ 0x4A, 0x90, 0xD9, 25 });
				halo.setOrigin({ 9.f, 9.f });
				halo.setPosition(dot.getPosition());
				window.draw(halo);
				window.draw(dot);
			}
		}

		if (t > 1.5f) {
			float hAlpha = std::min(1.f, (t - 1.5f) / 0.5f) * (0.6f + 0.4f * std::sin(t * 2.5f));
			sf::Text hint(fontReg, "Click anywhere to continue", 12);
			hint.setFillColor({ 0x95, 0xA5, 0xA6, static_cast<uint8_t>(hAlpha * 200) });
			sf::FloatRect hb = hint.getLocalBounds();
			hint.setOrigin({ hb.position.x + hb.size.x / 2.f, hb.position.y + hb.size.y / 2.f });
			hint.setPosition({ W / 2.f, H / 2.f + 148.f });
			window.draw(hint);
		}
	}


	//  ROLE SELECT

	void setupRoleSelect() {
		float sidebarX = 0.f;
		float startY = 160.f;
		float bw = 262.f, bh = 58.f;
		btn1 = makeBtn(sidebarX, startY, bw, bh, "Patient Login", C::BTN_PAT);
		btn2 = makeBtn(sidebarX, startY + bh, bw, bh, "Doctor Login", C::BTN_DOC);
		btn3 = makeBtn(sidebarX, startY + bh * 2, bw, bh, "Admin Login", C::BTN_ADM);
		btn4 = makeBtn(sidebarX, startY + bh * 3, bw, bh, "Exit", C::BTN_EXIT);
		btn5 = makeBtn(sidebarX, startY + bh * 4, bw, bh, musicBtnLabel(), { 0x1A, 0x78, 0x6E, 255 });
	}

	// Tracks which role-select button is "selected" for dimming
	int roleHovered = -1;

	void drawRoleSelect(sf::Vector2f mouse) {
		drawBackground();

		float W = (float)window.getSize().x;
		float H2 = (float)window.getSize().y;


		//  LEFT SIDEBAR  (classic website nav)

		const float sbW = 262.f;

		auto sidebar = makeRect(0.f, 0.f, sbW, H2, C::PANEL2);
		window.draw(sidebar);

		auto sbBorder = makeRect(sbW - 1.f, 0.f, 1.f, H2, C::INPUTBDR);
		window.draw(sbBorder);

		{
			sf::CircleShape halo(26.f);
			halo.setFillColor({ 0x4A, 0x90, 0xD9, 28 });
			halo.setOrigin({ 26.f, 26.f });
			halo.setPosition({ 46.f, 52.f });
			window.draw(halo);
		}
		auto mark = makeRect(24.f, 30.f, 44.f, 44.f, C::ACCENT, 1.5f, { 255,255,255, 40 });
		window.draw(mark);
		sf::Text crossLogo(fontBold, "+", 30);
		crossLogo.setFillColor(C::TEXT);
		crossLogo.setPosition({ 31.f, 30.f });
		window.draw(crossLogo);

		sf::Text appName(fontBold, "MediCore", 20);
		appName.setFillColor(C::TEXT);
		appName.setPosition({ 78.f, 34.f });
		window.draw(appName);
		sf::Text appSub(fontReg, "Hospital Management System", 9);
		appSub.setFillColor(C::SUBTEXT);
		appSub.setPosition({ 78.f, 60.f });
		window.draw(appSub);

		auto brandDiv = makeRect(0.f, 92.f, sbW - 1.f, 2.f, C::ACCENT);
		window.draw(brandDiv);

		sf::Text sectionLbl(fontReg, "SELECT ROLE", 9);
		sectionLbl.setFillColor(C::SUBTEXT);
		sectionLbl.setPosition({ 20.f, 106.f });
		window.draw(sectionLbl);


		//  Nav items ? separated by thin horizontal dividers, no boxes

		struct NavItem {
			const char* label;
			const char* sublabel;
			sf::Color   accentCol;
			UIButton* btn;
		};
		NavItem items[5] = {
			{ "Patient Login",  "Book & manage appointments", C::BTN_PAT,  &btn1 },
			{ "Doctor Login",   "View & update patient care", C::BTN_DOC,  &btn2 },
			{ "Admin Login",    "Full system administration", C::BTN_ADM,  &btn3 },
			{ "Exit",           "Close the application",      C::BTN_EXIT, &btn4 },
			{ musicBtnLabel(),  "Toggle background music",    { 0x1A, 0x78, 0x6E, 255 }, &btn5 },
		};

		const float navStartY = 128.f;
		const float itemH = 58.f;

		for (int i = 0; i < 5; ++i) {
			float by = navStartY + i * itemH;
			items[i].btn->init(0.f, by, sbW - 1.f, itemH,
				items[i].label, fontBold, 14,
				{ 0,0,0,0 }, { 0,0,0,0 }, { 0,0,0,0 });
			items[i].btn->update(mouse, false);
		}

		auto topDiv = makeRect(0.f, navStartY, sbW - 1.f, 1.f, C::DIVIDER);
		window.draw(topDiv);

		for (int i = 0; i < 5; ++i) {
			float by = navStartY + i * itemH;
			bool hov = items[i].btn->isHovered;

			if (hov) {
				sf::Color rowHl{ items[i].accentCol.r,
								 items[i].accentCol.g,
								 items[i].accentCol.b, 28 };
				auto rowBg = makeRect(0.f, by, sbW - 1.f, itemH, rowHl);
				window.draw(rowBg);

				auto stripe = makeRect(0.f, by, 3.f, itemH, items[i].accentCol);
				window.draw(stripe);
			}

			{
				sf::CircleShape dot(4.f);
				sf::Color dotCol = hov ? items[i].accentCol
					: sf::Color{ items[i].accentCol.r,
								 items[i].accentCol.g,
								 items[i].accentCol.b, 120 };
				dot.setFillColor(dotCol);
				dot.setOrigin({ 4.f, 4.f });
				dot.setPosition({ 18.f, by + itemH / 2.f });
				window.draw(dot);
			}

			sf::Text lbl(fontBold, items[i].label, 14);
			lbl.setFillColor(hov ? C::TEXT : sf::Color{ 0xC0, 0xCB, 0xD6, 0xFF });
			lbl.setPosition({ 30.f, by + 10.f });
			window.draw(lbl);

			sf::Text sub2(fontReg, items[i].sublabel, 10);
			sub2.setFillColor(C::SUBTEXT);
			sub2.setPosition({ 30.f, by + 32.f });
			window.draw(sub2);

			auto rowDiv = makeRect(0.f, by + itemH - 1.f, sbW - 1.f, 1.f, C::DIVIDER);
			window.draw(rowDiv);
		}

		sf::Text ver(fontReg, "v1.0  |  OOP Spring 2026", 9);
		ver.setFillColor(C::SUBTEXT);
		ver.setPosition({ 16.f, H2 - 26.f });
		window.draw(ver);


		//  RIGHT CONTENT PANEL

		float contentX = sbW;
		float contentW = W - contentX;
		float midX = contentX + contentW / 2.f;
		float midY = H2 / 2.f;

		{
			float pulse = 0.5f + 0.5f * std::sin(animT * 0.6f);
			float r = 140.f + pulse * 12.f;
			sf::CircleShape ring(r);
			ring.setFillColor(sf::Color::Transparent);
			ring.setOutlineThickness(1.f);
			ring.setOutlineColor({ 0x4A, 0x90, 0xD9, 18 });
			ring.setOrigin({ r, r });
			ring.setPosition({ midX, midY - 40.f });
			window.draw(ring);
		}

		{
			float cs = 60.f;
			auto hbarD = makeRect(midX - cs / 2.f, midY - 100.f - cs / 4.f, cs, cs / 2.f, { 0x4A, 0x90, 0xD9, 18 });
			auto vbarD = makeRect(midX - cs / 4.f, midY - 100.f - cs / 2.f, cs / 2.f, cs, { 0x4A, 0x90, 0xD9, 18 });
			window.draw(hbarD); window.draw(vbarD);
		}

		{
			const char* highlightedRole = "";
			for (int i = 0; i < 5; ++i)
				if (items[i].btn->isHovered) { highlightedRole = items[i].label; break; }

			sf::Text selLabel(fontBold,
				highlightedRole[0] ? highlightedRole : "Welcome Back",
				38);
			selLabel.setFillColor(C::TEXT);
			sf::FloatRect wb = selLabel.getLocalBounds();
			selLabel.setOrigin({ wb.position.x + wb.size.x / 2.f,
								 wb.position.y + wb.size.y / 2.f });
			selLabel.setPosition({ midX, midY - 20.f });
			window.draw(selLabel);
		}

		sf::Text hint(fontReg, "Select a role on the left to continue", 14);
		hint.setFillColor(C::SUBTEXT);
		sf::FloatRect hb2 = hint.getLocalBounds();
		hint.setOrigin({ hb2.position.x + hb2.size.x / 2.f, 0.f });
		hint.setPosition({ midX, midY + 28.f });
		window.draw(hint);

		float lw = 180.f + 30.f * std::sin(animT * 0.8f);
		auto acLine = makeRect(midX - lw / 2.f, midY + 56.f, lw, 2.f, { 0x4A, 0x90, 0xD9, 90 });
		window.draw(acLine);

		drawGlowDot(window, contentX + 50.f, 120.f, 4.f, C::ACCENT, 20);
		drawGlowDot(window, W - 40.f, H2 - 40.f, 3.f, C::ACCENT2, 20);
	}

	float H() { return (float)window.getSize().y; }


	//  LOGIN

	void setupLogin(const char* role) {
		float W = (float)window.getSize().x;
		float cx = W / 2.f;
		float top = 205.f;

		if (strEqual(role, "admin")) {
			passInput.init(cx - 165.f, top + 82.f, 330.f, 44.f, fontReg, 15, true);
			btn1 = makeBtn(cx - 165.f, top + 152.f, 330.f, 50.f, "Login", C::BTN_ADM);
		}
		else {
			idInput.init(cx - 165.f, top + 82.f, 330.f, 44.f, fontReg, 15, false);
			passInput.init(cx - 165.f, top + 162.f, 330.f, 44.f, fontReg, 15, true);
			btn1 = makeBtn(cx - 165.f, top + 232.f, 330.f, 50.f, "Login",
				strEqual(role, "patient") ? C::BTN_PAT : C::BTN_DOC);
		}
		btnBack = makeBtn(cx - 165.f, top + 300.f, 330.f, 38.f, "Back", C::PANEL);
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
		float top = 205.f;

		drawCard(cx - 225.f, top - 24.f, 450.f, 400.f);
		auto roleAccent = makeRect(cx - 225.f, top - 24.f, 450.f, 4.f, accent);
		window.draw(roleAccent);

		sf::Text title(fontBold, role, 26);
		title.setFillColor(accent);
		sf::FloatRect tb = title.getLocalBounds();
		title.setOrigin({ tb.position.x + tb.size.x / 2.f, 0.f });
		title.setPosition({ cx, top - 8.f });
		window.draw(title);

		if (locked) {
			drawLabel("Account locked. Contact admin.", cx - 165.f, top + 52.f, 14, C::DANGER);
		}
		else {
			bool isAdminRole = strEqual(role, "Admin");
			if (!isAdminRole) {
				drawLabel("ID", cx - 165.f, top + 64.f, 13, C::SUBTEXT);
				idInput.draw(window);
				drawLabel("Password", cx - 165.f, top + 144.f, 13, C::SUBTEXT);
			}
			else {
				drawLabel("Password", cx - 165.f, top + 64.f, 13, C::SUBTEXT);
			}
			passInput.draw(window);

			if (failCount > 0) {
				char fb[64] = "Invalid credentials. Attempts remaining: ";
				char n[4];  n[0] = '0' + (3 - failCount); n[1] = '\0';
				int k = 0; while (fb[k]) k++;
				fb[k++] = n[0]; fb[k] = '\0';
				drawLabel(fb, cx - 165.f, top + 220.f, 13, C::WARN);
			}
			btn1.update(mouse, false); btn1.draw(window);
		}
		btnBack.update(mouse, false); btnBack.draw(window);
	}


	//  PATIENT MENU

	void setupPatientMenu() {
		input1.init(0.f, 0.f, 1.f, 1.f, fontReg, 1);
	}

	void drawPatientMenu(sf::Vector2f mouse) {
		drawBackground();

		float W = (float)window.getSize().x;
		float H2 = (float)window.getSize().y;

		const float sbW = 262.f;
		auto sidebar = makeRect(0.f, 0.f, sbW, H2, C::PANEL2);
		window.draw(sidebar);
		auto sbBorder = makeRect(sbW - 1.f, 0.f, 1.f, H2, C::INPUTBDR);
		window.draw(sbBorder);

		{
			sf::CircleShape halo(26.f);
			halo.setFillColor({ 0x4A, 0x90, 0xD9, 28 });
			halo.setOrigin({ 26.f, 26.f });
			halo.setPosition({ 46.f, 36.f });
			window.draw(halo);
		}
		auto logoMark = makeRect(24.f, 14.f, 44.f, 44.f, C::ACCENT, 1.5f, { 255,255,255, 40 });
		window.draw(logoMark);
		sf::Text logoPlus(fontBold, "+", 30);
		logoPlus.setFillColor(C::TEXT);
		logoPlus.setPosition({ 31.f, 14.f });
		window.draw(logoPlus);
		sf::Text logoName(fontBold, "MediCore", 18);
		logoName.setFillColor(C::TEXT);
		logoName.setPosition({ 78.f, 16.f });
		window.draw(logoName);
		sf::Text logoSub(fontReg, "Patient Portal", 9);
		logoSub.setFillColor(C::BTN_PAT);
		logoSub.setPosition({ 78.f, 40.f });
		window.draw(logoSub);

		auto brandDiv = makeRect(0.f, 66.f, sbW - 1.f, 2.f, C::BTN_PAT);
		window.draw(brandDiv);

		if (curPatient) {
			sf::Text nameLabel(fontBold, curPatient->getName(), 13);
			nameLabel.setFillColor(C::TEXT);
			nameLabel.setPosition({ 14.f, 74.f });
			window.draw(nameLabel);
			char balStr[40] = "PKR ";
			const char* bv = LongLongToCChar(curPatient->getBalance());
			int k = 4; for (int j = 0; bv[j]; j++, k++) balStr[k] = bv[j]; balStr[k] = '\0';
			sf::Text balLabel(fontReg, balStr, 10);
			balLabel.setFillColor(C::SUCCESS);
			balLabel.setPosition({ 14.f, 93.f });
			window.draw(balLabel);
		}

		auto infoDiv = makeRect(0.f, 110.f, sbW - 1.f, 1.f, C::DIVIDER);
		window.draw(infoDiv);
		sf::Text menuSection(fontReg, "ACTIONS", 9);
		menuSection.setFillColor(C::SUBTEXT);
		menuSection.setPosition({ 14.f, 116.f });
		window.draw(menuSection);

		struct PatItem { const char* label; const char* sub; sf::Color col; } patItems[8] = {
			{ "Book Appointment",   "Schedule a new visit",       C::BTN_PAT },
			{ "Cancel Appointment", "Cancel a booked slot",       { 0xE6,0x7E,0x22,255 } },
			{ "View Appointments",  "See all your appointments",  C::BTN_DOC },
			{ "Medical Records",    "Your health history",        C::ACCENT2 },
			{ "View Bills",         "Check outstanding bills",    { 0x17,0x5B,0x8E,255 } },
			{ "Pay Bill",           "Settle a bill by ID",        { 0x27,0xAE,0x60,255 } },
			{ "Top Up Balance",     "Add funds to your account",  { 0xF3,0x9C,0x12,255 } },
			{ "Logout",             "End your session",           C::BTN_EXIT },
		};

		const float navStartY = 130.f;
		const float itemH = 52.f;

		UIButton sbtns[8];
		for (int i = 0; i < 8; ++i) {
			float by = navStartY + i * itemH;
			sbtns[i].init(0.f, by, sbW - 1.f, itemH, patItems[i].label, fontBold, 13,
				{ 0,0,0,0 }, { 0,0,0,0 }, { 0,0,0,0 });
			sbtns[i].update(mouse, false);
		}
		if (activePatItem == -1) {
			btn1 = sbtns[0]; btn2 = sbtns[1]; btn3 = sbtns[2];
			btn4 = sbtns[3]; btn5 = sbtns[4];
		}

		auto topDiv = makeRect(0.f, navStartY, sbW - 1.f, 1.f, C::DIVIDER);
		window.draw(topDiv);

		for (int i = 0; i < 8; ++i) {
			float by = navStartY + i * itemH;
			bool hov = sbtns[i].isHovered;
			if (hov) {
				sf::Color rowHl{ patItems[i].col.r, patItems[i].col.g, patItems[i].col.b, 28 };
				window.draw(makeRect(0.f, by, sbW - 1.f, itemH, rowHl));
				window.draw(makeRect(0.f, by, 3.f, itemH, patItems[i].col));
			}
			sf::CircleShape dot(3.5f);
			dot.setFillColor({ patItems[i].col.r, patItems[i].col.g, patItems[i].col.b,
							   (uint8_t)(hov ? 255 : 130) });
			dot.setOrigin({ 3.5f, 3.5f });
			dot.setPosition({ 14.f, by + itemH / 2.f });
			window.draw(dot);

			sf::Text lbl(fontBold, patItems[i].label, 13);
			lbl.setFillColor(hov ? C::TEXT : sf::Color{ 0xC0,0xCB,0xD6,0xFF });
			lbl.setPosition({ 26.f, by + 8.f });
			window.draw(lbl);

			sf::Text sub2(fontReg, patItems[i].sub, 10);
			sub2.setFillColor(C::SUBTEXT);
			sub2.setPosition({ 26.f, by + 28.f });
			window.draw(sub2);

			window.draw(makeRect(0.f, by + itemH - 1.f, sbW - 1.f, 1.f, C::DIVIDER));
		}

		sf::Text ver(fontReg, "v1.0  |  OOP Spring 2026", 9);
		ver.setFillColor(C::SUBTEXT);
		ver.setPosition({ 14.f, H2 - 22.f });
		window.draw(ver);

		float contentX = sbW;
		drawHeader("MediCore HMS", "Patient Dashboard");

		if (activePatItem >= 0 && activePatItem < 8) {
			float by2 = navStartY + activePatItem * itemH;
			sf::Color ac{ patItems[activePatItem].col.r, patItems[activePatItem].col.g, patItems[activePatItem].col.b, 60 };
			window.draw(makeRect(0.f, by2, sbW - 1.f, itemH, ac));
			window.draw(makeRect(0.f, by2, 4.f, itemH, patItems[activePatItem].col));
		}

		if (activePatItem == -1) {
			float tileW = W - contentX - 60.f;
			float tileH = 90.f;
			float tileX = contentX + 30.f;
			float tileY = 100.f;
			drawCard(tileX, tileY, tileW, tileH);
			window.draw(makeRect(tileX, tileY, 4.f, tileH, C::SUCCESS));
			sf::Text t1Lbl(fontReg, "Account Balance", 12);
			t1Lbl.setFillColor(C::SUBTEXT); t1Lbl.setPosition({ tileX + 16.f, tileY + 10.f });
			window.draw(t1Lbl);
			char balStr2[40] = "PKR ";
			if (curPatient) {
				const char* bv = LongLongToCChar(curPatient->getBalance());
				int k = 4; for (int j = 0; bv[j]; j++, k++) balStr2[k] = bv[j]; balStr2[k] = '\0';
			}
			sf::Text t1Val(fontBold, balStr2, 24);
			t1Val.setFillColor(C::SUCCESS); t1Val.setPosition({ tileX + 16.f, tileY + 36.f });
			window.draw(t1Val);
			sf::Text hintTitle(fontBold, "How to get started", 16);
			hintTitle.setFillColor(C::ACCENT);
			hintTitle.setPosition({ contentX + 30.f, tileY + tileH + 24.f });
			window.draw(hintTitle);
			window.draw(makeRect(contentX + 30.f, tileY + tileH + 46.f, W - contentX - 60.f, 1.f, C::DIVIDER));
			const char* tips[] = {
				"1.  Book Appointment  \x97  choose a specialization, pick a doctor, date & slot.",
				"2.  View Bills  \x97  check outstanding charges, then use Pay Bill to settle.",
				"3.  Medical Records  \x97  review your full diagnosis and prescription history.",
				"4.  Top Up Balance  \x97  add funds before paying any bills.",
			};
			for (int i = 0; i < 4; ++i) {
				sf::Text tip(fontReg, tips[i], 12);
				tip.setFillColor(C::TEXT);
				tip.setPosition({ contentX + 30.f, tileY + tileH + 56.f + i * 26.f });
				window.draw(tip);
			}
			sf::Text footHint(fontReg, "Select any item from the left panel to begin", 11);
			footHint.setFillColor(C::SUBTEXT);
			footHint.setPosition({ contentX + 30.f, H2 - 28.f });
			window.draw(footHint);
		}
		else if (activePatItem == 0) {
			float panelW = W - SB_W;
			float cx2 = SB_W + panelW / 2.f;
			float top = 148.f, gap2 = 64.f;
			const char* labs[] = { "Specialization", "Doctor ID", "Date (DD-MM-YYYY)", "Time Slot (09:00-16:00)" };
			UITextInput* inps[] = { &input1, &input2, &input3, &input4 };
			sf::Text sTitle(fontBold, "Book Appointment", 18);
			sTitle.setFillColor(C::BTN_PAT); sTitle.setPosition({ SB_W + 28.f, 90.f });
			window.draw(sTitle);
			window.draw(makeRect(SB_W + 28.f, 118.f, panelW - 56.f, 1.f, C::DIVIDER));
			window.draw(makeRect(SB_W + 28.f, 118.f, 130.f, 2.f, C::BTN_PAT));
			for (int i = 0; i < 4; i++) {
				drawLabel(labs[i], cx2 - 185.f, top + i * gap2 + 4.f, 12, C::SUBTEXT);
				inps[i]->draw(window);
			}
			float listY2 = top + 4 * gap2 + 4.f;
			float btnY = listY2 + 12.f;
			if (getLength(input1.getText()) >= 3) {
				int matched = 0;
				for (int i = 0; i < doctors.getCount(); i++) {
					char dl[51]; toLowerStr(dl, doctors.get(i)->getSpecialization());
					char sl[51]; toLowerStr(sl, input1.getText());
					if (strEqual(dl, sl)) matched++;
				}
				int shown_max = matched < 4 ? matched : 4;
				float cardH = 22.f + shown_max * 22.f + 8.f;
				window.draw(makeRect(cx2 - 187.f, listY2 + 3.f, 378.f, cardH, { 0,0,0,55 }));
				window.draw(makeRect(cx2 - 189.f, listY2, 378.f, cardH, C::CARD, 1.f, C::INPUTBDR));
				window.draw(makeRect(cx2 - 189.f, listY2, 378.f, 3.f, C::ACCENT));
				drawLabel("Matching doctors:", cx2 - 181.f, listY2 + 5.f, 12, C::ACCENT);
				int shown = 0;
				for (int i = 0; i < doctors.getCount() && shown < 4; i++) {
					Doctor* d = doctors.get(i);
					char dl[51]; toLowerStr(dl, d->getSpecialization());
					char sl[51]; toLowerStr(sl, input1.getText());
					if (strEqual(dl, sl)) {
						char line[120];
						snprintf(line, 120, "ID:%-4d  %-22s  Fee: PKR %.0f", d->getId(), d->getName(), d->getFee());
						window.draw(makeRect(cx2 - 189.f, listY2 + 22.f + shown * 22.f, 378.f, 22.f, shown % 2 == 0 ? C::ROWEVEN : C::ROWODD));
						drawLabel(line, cx2 - 181.f, listY2 + 24.f + shown * 22.f, 12, C::TEXT);
						shown++;
					}
				}
				btnY = listY2 + cardH + 12.f;
			}
			{
				sf::Color n = C::BTN_PAT;
				sf::Color hv = { static_cast<uint8_t>(std::min(255,n.r + 35)), static_cast<uint8_t>(std::min(255,n.g + 35)), static_cast<uint8_t>(std::min(255,n.b + 35)), 255 };
				sf::Color pr = { static_cast<uint8_t>(n.r > 35 ? n.r - 35 : 0), static_cast<uint8_t>(n.g > 35 ? n.g - 35 : 0), static_cast<uint8_t>(n.b > 35 ? n.b - 35 : 0), 255 };
				btn1.init(cx2 - 185.f, btnY, 178.f, 46.f, "Submit", fontBold, 15, n, hv, pr);
				sf::Color pn = C::PANEL;
				sf::Color phv = { static_cast<uint8_t>(std::min(255,pn.r + 35)), static_cast<uint8_t>(std::min(255,pn.g + 35)), static_cast<uint8_t>(std::min(255,pn.b + 35)), 255 };
				sf::Color ppr = { static_cast<uint8_t>(pn.r > 35 ? pn.r - 35 : 0), static_cast<uint8_t>(pn.g > 35 ? pn.g - 35 : 0), static_cast<uint8_t>(pn.b > 35 ? pn.b - 35 : 0), 255 };
				btnBack.init(cx2 + 7.f, btnY, 178.f, 46.f, "Back", fontBold, 15, pn, phv, ppr);
			}
			btn1.update(mouse, false); btn1.draw(window);
			btnBack.update(mouse, false); btnBack.draw(window);
		}
		else if (activePatItem == 1) {
			const char* labs[] = { "Appointment ID to cancel" };
			UITextInput* inps[] = { &input1 };
			drawInlineForm("Cancel Appointment", labs, 1, inps, sf::Color{ 0xE6,0x7E,0x22,255 }, mouse);
		}
		else if (activePatItem == 2) {
			drawInlineList("My Appointments", C::BTN_DOC, mouse);
		}
		else if (activePatItem == 3) {
			drawInlineList("Medical Records", C::ACCENT2, mouse);
		}
		else if (activePatItem == 4) {
			drawInlineList("My Bills", sf::Color{ 0x17,0x5B,0x8E,255 }, mouse);
		}
		else if (activePatItem == 5) {
			const char* labs[] = { "Bill ID to pay" };
			UITextInput* inps[] = { &input1 };
			drawInlineForm("Pay Bill", labs, 1, inps, sf::Color{ 0x27,0xAE,0x60,255 }, mouse);
		}
		else if (activePatItem == 6) {
			const char* labs[] = { "Amount to add (PKR)" };
			UITextInput* inps[] = { &input1 };
			drawInlineForm("Top Up Balance", labs, 1, inps, sf::Color{ 0xF3,0x9C,0x12,255 }, mouse);
		}
	}


	//  DOCTOR MENU

	void drawDoctorMenu(sf::Vector2f mouse) {
		drawBackground();

		float W = (float)window.getSize().x;
		float H2 = (float)window.getSize().y;

		const float sbW = 262.f;
		auto sidebar = makeRect(0.f, 0.f, sbW, H2, C::PANEL2);
		window.draw(sidebar);
		window.draw(makeRect(sbW - 1.f, 0.f, 1.f, H2, C::INPUTBDR));

		{
			sf::CircleShape halo(26.f);
			halo.setFillColor({ 0x16, 0xA0, 0x85, 28 });
			halo.setOrigin({ 26.f, 26.f });
			halo.setPosition({ 46.f, 36.f });
			window.draw(halo);
		}
		auto logoMark = makeRect(24.f, 14.f, 44.f, 44.f, C::BTN_DOC, 1.5f, { 255,255,255, 40 });
		window.draw(logoMark);
		sf::Text logoPlus(fontBold, "+", 30);
		logoPlus.setFillColor(C::TEXT);
		logoPlus.setPosition({ 31.f, 14.f });
		window.draw(logoPlus);
		sf::Text logoName(fontBold, "MediCore", 18);
		logoName.setFillColor(C::TEXT);
		logoName.setPosition({ 78.f, 16.f });
		window.draw(logoName);
		sf::Text logoSub(fontReg, "Doctor Portal", 9);
		logoSub.setFillColor(C::BTN_DOC);
		logoSub.setPosition({ 78.f, 40.f });
		window.draw(logoSub);

		window.draw(makeRect(0.f, 66.f, sbW - 1.f, 2.f, C::BTN_DOC));

		if (curDoctor) {
			char drName[84] = "Dr. ";
			int k = 4; const char* n2 = curDoctor->getName();
			for (int j = 0; n2[j] && k < 82; j++, k++) drName[k] = n2[j]; drName[k] = '\0';
			sf::Text nameLabel(fontBold, drName, 13);
			nameLabel.setFillColor(C::TEXT);
			nameLabel.setPosition({ 14.f, 74.f });
			window.draw(nameLabel);
			sf::Text specLabel(fontReg, curDoctor->getSpecialization(), 10);
			specLabel.setFillColor(C::BTN_DOC);
			specLabel.setPosition({ 14.f, 93.f });
			window.draw(specLabel);
		}

		window.draw(makeRect(0.f, 110.f, sbW - 1.f, 1.f, C::DIVIDER));
		sf::Text menuSection(fontReg, "ACTIONS", 9);
		menuSection.setFillColor(C::SUBTEXT);
		menuSection.setPosition({ 14.f, 116.f });
		window.draw(menuSection);

		struct DocItem { const char* label; const char* sub; sf::Color col; } docItems[6] = {
			{ "Today's Appointments",    "View today's schedule",          C::BTN_PAT },
			{ "Mark Complete",           "Close a finished appointment",   C::BTN_DOC },
			{ "Mark No-Show",            "Record a patient no-show",       { 0xE6,0x7E,0x22,255 } },
			{ "Write Prescription",      "Issue meds for a completed appt",C::ACCENT2 },
			{ "Patient Medical History", "Look up a patient's records",    { 0x17,0x5B,0x8E,255 } },
			{ "Logout",                  "End your session",               C::BTN_EXIT },
		};

		const float navStartY = 130.f;
		const float itemH = 58.f;

		UIButton sbtns[6];
		for (int i = 0; i < 6; ++i) {
			float by = navStartY + i * itemH;
			sbtns[i].init(0.f, by, sbW - 1.f, itemH, docItems[i].label, fontBold, 13,
				{ 0,0,0,0 }, { 0,0,0,0 }, { 0,0,0,0 });
			sbtns[i].update(mouse, false);
		}
		if (activeDocItem == -1) {
			btn1 = sbtns[0]; btn2 = sbtns[1]; btn3 = sbtns[2];
			btn4 = sbtns[3]; btn5 = sbtns[4];
		}

		window.draw(makeRect(0.f, navStartY, sbW - 1.f, 1.f, C::DIVIDER));
		for (int i = 0; i < 6; ++i) {
			float by = navStartY + i * itemH;
			bool hov = sbtns[i].isHovered;
			if (hov) {
				sf::Color hl{ docItems[i].col.r, docItems[i].col.g, docItems[i].col.b, 28 };
				window.draw(makeRect(0.f, by, sbW - 1.f, itemH, hl));
				window.draw(makeRect(0.f, by, 3.f, itemH, docItems[i].col));
			}
			sf::CircleShape dot(3.5f);
			dot.setFillColor({ docItems[i].col.r, docItems[i].col.g, docItems[i].col.b,
							   (uint8_t)(hov ? 255 : 130) });
			dot.setOrigin({ 3.5f, 3.5f });
			dot.setPosition({ 14.f, by + itemH / 2.f });
			window.draw(dot);

			sf::Text lbl(fontBold, docItems[i].label, 13);
			lbl.setFillColor(hov ? C::TEXT : sf::Color{ 0xC0,0xCB,0xD6,0xFF });
			lbl.setPosition({ 26.f, by + 10.f });
			window.draw(lbl);

			sf::Text sub2(fontReg, docItems[i].sub, 10);
			sub2.setFillColor(C::SUBTEXT);
			sub2.setPosition({ 26.f, by + 32.f });
			window.draw(sub2);

			window.draw(makeRect(0.f, by + itemH - 1.f, sbW - 1.f, 1.f, C::DIVIDER));
		}

		sf::Text ver(fontReg, "v1.0  |  OOP Spring 2026", 9);
		ver.setFillColor(C::SUBTEXT);
		ver.setPosition({ 14.f, H2 - 22.f });
		window.draw(ver);

		float contentX = sbW;
		drawHeader("MediCore HMS", "Doctor Dashboard");

		if (activeDocItem >= 0 && activeDocItem < 6) {
			int hlIdx = (activeDocItem == 5) ? 4 : activeDocItem;
			float by2 = navStartY + hlIdx * itemH;
			sf::Color ac{ docItems[hlIdx].col.r, docItems[hlIdx].col.g, docItems[hlIdx].col.b, 60 };
			window.draw(makeRect(0.f, by2, sbW - 1.f, itemH, ac));
			window.draw(makeRect(0.f, by2, 4.f, itemH, docItems[hlIdx].col));
		}

		if (activeDocItem == -1) {
			float tileW = W - contentX - 60.f;
			float tileH = 90.f;
			float tileX = contentX + 30.f;
			float tileY = 100.f;
			drawCard(tileX, tileY, tileW, tileH);
			window.draw(makeRect(tileX, tileY, 4.f, tileH, C::BTN_DOC));
			sf::Text t1Lbl(fontReg, "Consultation Fee", 12);
			t1Lbl.setFillColor(C::SUBTEXT); t1Lbl.setPosition({ tileX + 16.f, tileY + 10.f });
			window.draw(t1Lbl);
			char feeStr[40] = "PKR ";
			if (curDoctor) {
				int feei = (int)curDoctor->getFee();
				char tmp[20]; int ti = 0;
				if (feei == 0) { tmp[ti++] = '0'; }
				else { char rev[20]; int ri = 0; int vv = feei; while (vv) { rev[ri++] = '0' + vv % 10; vv /= 10; } for (int x = ri - 1; x >= 0; x--) tmp[ti++] = rev[x]; }
				tmp[ti] = '\0';
				int k = 4; for (int j = 0; tmp[j]; j++, k++) feeStr[k] = tmp[j]; feeStr[k] = '\0';
			}
			sf::Text t1Val(fontBold, feeStr, 24);
			t1Val.setFillColor(C::BTN_DOC); t1Val.setPosition({ tileX + 16.f, tileY + 36.f });
			window.draw(t1Val);
			sf::Text hintTitle(fontBold, "Clinical Workflow", 16);
			hintTitle.setFillColor(C::BTN_DOC); hintTitle.setPosition({ contentX + 30.f, tileY + tileH + 24.f });
			window.draw(hintTitle);
			window.draw(makeRect(contentX + 30.f, tileY + tileH + 46.f, W - contentX - 60.f, 1.f, C::DIVIDER));
			const char* tips[] = {
				"1.  Today\'s Appointments  \x97  see your full schedule for today.",
				"2.  Mark Complete / No-Show  \x97  update each appointment\'s status.",
				"3.  Write Prescription  \x97  only available for completed appointments.",
				"4.  Patient Medical History  \x97  look up any patient by their ID.",
			};
			for (int i = 0; i < 4; ++i) {
				sf::Text tip(fontReg, tips[i], 12);
				tip.setFillColor(C::TEXT);
				tip.setPosition({ contentX + 30.f, tileY + tileH + 56.f + i * 26.f });
				window.draw(tip);
			}
			sf::Text footHint(fontReg, "Select any item from the left panel to begin", 11);
			footHint.setFillColor(C::SUBTEXT); footHint.setPosition({ contentX + 30.f, H2 - 28.f });
			window.draw(footHint);
		}
		else if (activeDocItem == 0) {
			drawInlineList("Today\'s Appointments", C::BTN_PAT, mouse);
		}
		else if (activeDocItem == 1) {
			const char* labs[] = { "Appointment ID to mark complete" };
			UITextInput* inps[] = { &input1 };
			drawInlineForm("Mark Complete", labs, 1, inps, C::BTN_DOC, mouse);
		}
		else if (activeDocItem == 2) {
			const char* labs[] = { "Appointment ID to mark no-show" };
			UITextInput* inps[] = { &input1 };
			drawInlineForm("Mark No-Show", labs, 1, inps, sf::Color{ 0xE6,0x7E,0x22,255 }, mouse);
		}
		else if (activeDocItem == 3) {
			const char* labs[] = { "Appointment ID", "Medicines (med Dose;med Dose)", "Notes" };
			UITextInput* inps[] = { &input1, &input2, &input3 };
			drawInlineForm("Write Prescription", labs, 3, inps, C::ACCENT2, mouse);
		}
		else if (activeDocItem == 4) {
			const char* labs[] = { "Patient ID" };
			UITextInput* inps[] = { &input1 };
			drawInlineForm("Patient Medical History", labs, 1, inps, sf::Color{ 0x17,0x5B,0x8E,255 }, mouse);
		}
		else if (activeDocItem == 5) {
			drawInlineList("Patient Medical History", sf::Color{ 0x17,0x5B,0x8E,255 }, mouse);
		}
	}


	//  ADMIN MENU

	void drawAdminMenu(sf::Vector2f mouse) {
		drawBackground();

		float W = (float)window.getSize().x;
		float H2 = (float)window.getSize().y;

		const float sbW = 262.f;
		auto sidebar = makeRect(0.f, 0.f, sbW, H2, C::PANEL2);
		window.draw(sidebar);
		window.draw(makeRect(sbW - 1.f, 0.f, 1.f, H2, C::INPUTBDR));

		{
			sf::CircleShape halo(26.f);
			halo.setFillColor({ 0x8E, 0x44, 0xAD, 28 });
			halo.setOrigin({ 26.f, 26.f });
			halo.setPosition({ 46.f, 36.f });
			window.draw(halo);
		}
		auto logoMark = makeRect(24.f, 14.f, 44.f, 44.f, C::BTN_ADM, 1.5f, { 255,255,255, 40 });
		window.draw(logoMark);
		sf::Text logoPlus(fontBold, "+", 30);
		logoPlus.setFillColor(C::TEXT);
		logoPlus.setPosition({ 31.f, 14.f });
		window.draw(logoPlus);
		sf::Text logoName(fontBold, "MediCore", 18);
		logoName.setFillColor(C::TEXT);
		logoName.setPosition({ 78.f, 16.f });
		window.draw(logoName);
		sf::Text logoSub(fontReg, "Admin Panel", 9);
		logoSub.setFillColor(C::BTN_ADM);
		logoSub.setPosition({ 78.f, 40.f });
		window.draw(logoSub);

		window.draw(makeRect(0.f, 66.f, sbW - 1.f, 2.f, C::BTN_ADM));

		sf::Text adminLabel(fontBold, "Administrator", 13);
		adminLabel.setFillColor(C::TEXT);
		adminLabel.setPosition({ 14.f, 74.f });
		window.draw(adminLabel);
		sf::Text adminRole(fontReg, "Full system access", 10);
		adminRole.setFillColor(C::SUBTEXT);
		adminRole.setPosition({ 14.f, 93.f });
		window.draw(adminRole);

		window.draw(makeRect(0.f, 110.f, sbW - 1.f, 1.f, C::DIVIDER));
		sf::Text menuSection(fontReg, "ADMINISTRATION", 9);
		menuSection.setFillColor(C::SUBTEXT);
		menuSection.setPosition({ 14.f, 116.f });
		window.draw(menuSection);

		struct AdmItem { const char* label; const char* sub; sf::Color col; } admItems[12] = {
			{ "Add Doctor",          "Register a new doctor",         C::BTN_DOC },
			{ "Remove Doctor",       "Delete a doctor by ID",         C::DANGER },
			{ "Add Patient",         "Register a new patient",        C::BTN_PAT },
			{ "Remove Patient",      "Delete a patient by ID",        C::DANGER },
			{ "View All Patients",   "List every patient record",     C::BTN_PAT },
			{ "View All Doctors",    "List every doctor record",      C::BTN_DOC },
			{ "All Appointments",    "Full appointment registry",     C::ACCENT },
			{ "Unpaid Bills",        "Outstanding patient bills",     { 0xF3,0x9C,0x12,255 } },
			{ "Discharge Patient",   "Mark a patient as discharged",  C::ACCENT2 },
			{ "Security Log",        "Audit trail of actions",        { 0x7F,0x8C,0x8D,255 } },
			{ "Daily Report",        "Summary of today's activity",   C::BTN_DOC },
			{ "Logout",              "End your session",              C::BTN_EXIT },
		};

		const float navStartY = 130.f;
		const float itemH = 44.f;

		UIButton sbtns[12];
		for (int i = 0; i < 12; ++i) {
			float by = navStartY + i * itemH;
			sbtns[i].init(0.f, by, sbW - 1.f, itemH, admItems[i].label, fontBold, 12,
				{ 0,0,0,0 }, { 0,0,0,0 }, { 0,0,0,0 });
			sbtns[i].update(mouse, false);
		}
		if (activeAdminItem == -1) {
			btn1 = sbtns[0]; btn2 = sbtns[1]; btn3 = sbtns[2];
			btn4 = sbtns[3]; btn5 = sbtns[4];
		}

		window.draw(makeRect(0.f, navStartY, sbW - 1.f, 1.f, C::DIVIDER));
		for (int i = 0; i < 12; ++i) {
			float by = navStartY + i * itemH;
			bool hov = sbtns[i].isHovered;
			if (hov) {
				sf::Color hl{ admItems[i].col.r, admItems[i].col.g, admItems[i].col.b, 28 };
				window.draw(makeRect(0.f, by, sbW - 1.f, itemH, hl));
				window.draw(makeRect(0.f, by, 3.f, itemH, admItems[i].col));
			}
			sf::CircleShape dot(3.f);
			dot.setFillColor({ admItems[i].col.r, admItems[i].col.g, admItems[i].col.b,
							   (uint8_t)(hov ? 255 : 120) });
			dot.setOrigin({ 3.f, 3.f });
			dot.setPosition({ 13.f, by + itemH / 2.f });
			window.draw(dot);

			sf::Text lbl(fontBold, admItems[i].label, 12);
			lbl.setFillColor(hov ? C::TEXT : sf::Color{ 0xC0,0xCB,0xD6,0xFF });
			lbl.setPosition({ 24.f, by + 6.f });
			window.draw(lbl);

			sf::Text sub2(fontReg, admItems[i].sub, 9);
			sub2.setFillColor(C::SUBTEXT);
			sub2.setPosition({ 24.f, by + 26.f });
			window.draw(sub2);

			window.draw(makeRect(0.f, by + itemH - 1.f, sbW - 1.f, 1.f, C::DIVIDER));
		}

		float contentX = sbW;
		drawHeader("MediCore HMS", "System Administration");

		if (activeAdminItem >= 0 && activeAdminItem < 12) {
			float by2 = navStartY + activeAdminItem * itemH;
			sf::Color ac{ admItems[activeAdminItem].col.r, admItems[activeAdminItem].col.g, admItems[activeAdminItem].col.b, 60 };
			window.draw(makeRect(0.f, by2, sbW - 1.f, itemH, ac));
			window.draw(makeRect(0.f, by2, 4.f, itemH, admItems[activeAdminItem].col));
		}

		if (activeAdminItem == -1) {
			float tileW = (W - contentX - 80.f) / 2.f;
			float tileH = 94.f;
			float tileX1 = contentX + 20.f, tileX2 = contentX + 40.f + tileW;
			float tileY = 100.f;
			drawCard(tileX1, tileY, tileW, tileH);
			window.draw(makeRect(tileX1, tileY, 4.f, tileH, C::BTN_DOC));
			sf::Text t1Lbl(fontReg, "Doctors", 12); t1Lbl.setFillColor(C::SUBTEXT);
			t1Lbl.setPosition({ tileX1 + 16.f, tileY + 10.f }); window.draw(t1Lbl);
			sf::Text t1Val(fontBold, "Add or remove doctors\nfrom the system.", 13); t1Val.setFillColor(C::TEXT);
			t1Val.setPosition({ tileX1 + 16.f, tileY + 32.f }); window.draw(t1Val);
			drawCard(tileX2, tileY, tileW, tileH);
			window.draw(makeRect(tileX2, tileY, 4.f, tileH, C::BTN_PAT));
			sf::Text t2Lbl(fontReg, "Patients", 12); t2Lbl.setFillColor(C::SUBTEXT);
			t2Lbl.setPosition({ tileX2 + 16.f, tileY + 10.f }); window.draw(t2Lbl);
			sf::Text t2Val(fontBold, "Manage patient records\nand discharges.", 13); t2Val.setFillColor(C::TEXT);
			t2Val.setPosition({ tileX2 + 16.f, tileY + 32.f }); window.draw(t2Val);
			float tile2Y = tileY + tileH + 16.f;
			drawCard(tileX1, tile2Y, tileW, tileH);
			window.draw(makeRect(tileX1, tile2Y, 4.f, tileH, C::ACCENT));
			sf::Text t3Lbl(fontReg, "Reports & Logs", 12); t3Lbl.setFillColor(C::SUBTEXT);
			t3Lbl.setPosition({ tileX1 + 16.f, tile2Y + 10.f }); window.draw(t3Lbl);
			sf::Text t3Val(fontBold, "Daily report, security log\nand appointment history.", 13); t3Val.setFillColor(C::TEXT);
			t3Val.setPosition({ tileX1 + 16.f, tile2Y + 32.f }); window.draw(t3Val);
			drawCard(tileX2, tile2Y, tileW, tileH);
			window.draw(makeRect(tileX2, tile2Y, 4.f, tileH, C::WARN));
			sf::Text t4Lbl(fontReg, "Finance", 12); t4Lbl.setFillColor(C::SUBTEXT);
			t4Lbl.setPosition({ tileX2 + 16.f, tile2Y + 10.f }); window.draw(t4Lbl);
			sf::Text t4Val(fontBold, "View and track\nunpaid bills.", 13); t4Val.setFillColor(C::TEXT);
			t4Val.setPosition({ tileX2 + 16.f, tile2Y + 32.f }); window.draw(t4Val);
			sf::Text footHint(fontReg, "Select any item from the left panel to begin", 11);
			footHint.setFillColor(C::SUBTEXT); footHint.setPosition({ contentX + 20.f, H2 - 28.f });
			window.draw(footHint);
		}
		else if (activeAdminItem == 0) {
			const char* labs[] = { "Name", "Specialization", "Contact (11 digits)", "Password (min 6)", "Consultation Fee (PKR)" };
			UITextInput* inps[] = { &input1, &input2, &input3, &input4, &input5 };
			drawInlineForm("Add Doctor", labs, 5, inps, C::BTN_DOC, mouse);
		}
		else if (activeAdminItem == 1) {
			const char* labs[] = { "Doctor ID to remove" };
			UITextInput* inps[] = { &input1 };
			drawInlineForm("Remove Doctor", labs, 1, inps, C::DANGER, mouse);
		}
		else if (activeAdminItem == 2) {
			const char* labs[] = { "Name", "Age & Gender (e.g. 28 M)", "Contact (11 digits)", "Password (min 6)", "Initial Balance (PKR)" };
			UITextInput* inps[] = { &input1, &input2, &input3, &input4, &input5 };
			drawInlineForm("Add Patient", labs, 5, inps, C::BTN_PAT, mouse);
		}
		else if (activeAdminItem == 3) {
			const char* labs[] = { "Patient ID to remove" };
			UITextInput* inps[] = { &input1 };
			drawInlineForm("Remove Patient", labs, 1, inps, C::DANGER, mouse);
		}
		else if (activeAdminItem == 4) {
			drawInlineList("All Patients", C::BTN_PAT, mouse);
		}
		else if (activeAdminItem == 5) {
			drawInlineList("All Doctors", C::BTN_DOC, mouse);
		}
		else if (activeAdminItem == 6) {
			drawInlineList("All Appointments", C::ACCENT, mouse);
		}
		else if (activeAdminItem == 7) {
			drawInlineList("Unpaid Bills", sf::Color{ 0xF3,0x9C,0x12,255 }, mouse);
		}
		else if (activeAdminItem == 8) {
			const char* labs[] = { "Patient ID to discharge" };
			UITextInput* inps[] = { &input1 };
			drawInlineForm("Discharge Patient", labs, 1, inps, C::ACCENT2, mouse);
		}
		else if (activeAdminItem == 9) {
			drawInlineList("Security Log", sf::Color{ 0x7F,0x8C,0x8D,255 }, mouse);
		}
		else if (activeAdminItem == 10) {
			drawInlineList("Daily Report", C::BTN_DOC, mouse);
		}
	}


	//  GENERIC FORM

	void setupForm(const char* l1, const char* l2, const char* l3, const char* l4,
		bool p1, bool p2, bool p3, bool p4)
	{
		float cx = (float)window.getSize().x / 2.f;
		float top = 160.f, fh = 44.f, gap = 74.f;
		int fields = 0;
		if (l1[0]) { input1.init(cx - 205.f, top + fields * gap + 22.f, 410.f, fh, fontReg, 15, p1); input1.clear(); fields++; }
		if (l2[0]) { input2.init(cx - 205.f, top + fields * gap + 22.f, 410.f, fh, fontReg, 15, p2); input2.clear(); fields++; }
		if (l3[0]) { input3.init(cx - 205.f, top + fields * gap + 22.f, 410.f, fh, fontReg, 15, p3); input3.clear(); fields++; }
		if (l4[0]) { input4.init(cx - 205.f, top + fields * gap + 22.f, 410.f, fh, fontReg, 15, p4); input4.clear(); fields++; }
		btn1 = makeBtn(cx - 205.f, top + fields * gap + 38.f, 195.f, 48.f, "Submit", C::BTN_DOC);
		btnBack = makeBtn(cx + 10.f, top + fields * gap + 38.f, 195.f, 48.f, "Back", C::PANEL);
	}

	void drawForm(const char* screenTitle,
		const char* l1, const char* l2, const char* l3, const char* l4,
		sf::Vector2f mouse)
	{
		drawBackground();
		drawHeader("MediCore HMS", screenTitle);
		drawSectionTitle(screenTitle, 90.f);

		float cx = (float)window.getSize().x / 2.f;
		float top = 160.f, gap = 74.f;
		const char* labels[] = { l1, l2, l3, l4 };
		UITextInput* inps[] = { &input1, &input2, &input3, &input4 };

		int fieldCount = 0;
		for (int i = 0; i < 4; i++) if (labels[i][0]) fieldCount++;
		float cardH = 30.f + fieldCount * gap + 80.f;
		drawCard(cx - 225.f, 140.f, 450.f, cardH);

		for (int i = 0, f = 0; i < 4; i++) {
			if (!labels[i][0]) continue;
			drawLabel(labels[i], cx - 205.f, top + f * gap + 4.f, 13, C::SUBTEXT);
			inps[i]->draw(window);
			f++;
		}
		btn1.update(mouse, false);    btn1.draw(window);
		btnBack.update(mouse, false); btnBack.draw(window);
	}


	//  LIST VIEW screen

	void drawListScreen(const char* title, sf::Vector2f mouse) {
		drawBackground();
		drawHeader("MediCore HMS", title);
		drawSectionTitle(title, 90.f);

		float panelX = 28.f, panelY = 128.f;
		float panelW = (float)window.getSize().x - 56.f;
		float panelH = (float)window.getSize().y - 186.f;

		auto shadow = makeRect(panelX + 4.f, panelY + 4.f, panelW, panelH, { 0,0,0,55 });
		window.draw(shadow);
		auto panel = makeRect(panelX, panelY, panelW, panelH, C::PANEL, 1.f, C::INPUTBDR);
		window.draw(panel);
		auto panelAccent = makeRect(panelX, panelY, panelW, 3.f, C::ACCENT);
		window.draw(panelAccent);

		listView.draw(window);
		btnBack.update(mouse, false); btnBack.draw(window);
	}


	//  Logic helpers ? populate list views  (UNCHANGED)

	void populatePatientAppointments() {
		listView.clear();
		listView.addLine("ID   | Doctor              | Spec           | Date       | Time  | Status", C::ACCENT);
		if (!curPatient) return;
		int pid = curPatient->getId();
		Appointment* arr[512]; int cnt = 0;
		for (int i = 0; i < appointments.getCount(); i++) {
			Appointment* a = appointments.get(i);
			if (a->getPatientId() == pid) arr[cnt++] = a;
		}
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
			else { char tmp[8]; int d2 = 0; int vv = v; while (vv) { tmp[d2++] = '0' + vv % 10; vv /= 10; } for (int x = d2 - 1; x >= 0; x--) idS[k++] = tmp[x]; }
			idS[k] = '\0';
			const char* dn = d ? d->getName() : "Unknown";
			const char* sp = d ? d->getSpecialization() : "-";
			const char* st = Appointment::statusToStr(a->getStatus());
			snprintf(line, 300, "%-5s| %-20s| %-15s| %s | %s | %s",
				idS, dn, sp, a->getDate(), a->getTimeSlot(), st);
			sf::Color col = C::TEXT;
			if (a->getStatus() == COMPLETED)  col = C::SUCCESS;
			else if (a->getStatus() == CANCELLED) col = C::DANGER;
			else if (a->getStatus() == NO_SHOW)   col = C::WARN;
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
		for (int i = 0; i < cnt - 1; i++) for (int j = 0; j < cnt - i - 1; j++) {
			const char* t1 = arr[j]->getTimeSlot(), * t2 = arr[j + 1]->getTimeSlot();
			bool sw = false;
			for (int k = 0; t1[k] && t2[k]; k++) { if (t1[k] > t2[k]) { sw = true; break; } if (t1[k] < t2[k])break; }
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


	//  Event handling  (LOGIC UNCHANGED)

	void handleEvent(const sf::Event& ev) {
		sf::Vector2i mi = sf::Mouse::getPosition(window);
		sf::Vector2f mouse = { (float)mi.x, (float)mi.y };
		bool clicked = ev.is<sf::Event::MouseButtonReleased>();

		if (msgBox.visible && clicked) { msgBox.visible = false; return; }

		if (screen == Screen::PATIENT_LOGIN || screen == Screen::DOCTOR_LOGIN) {
			idInput.handleEvent(ev); passInput.handleEvent(ev);
		}
		if (screen == Screen::ADMIN_LOGIN) passInput.handleEvent(ev);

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
				screen == Screen::ADM_DISCHARGE ||
				screen == Screen::PATIENT_MENU || screen == Screen::DOCTOR_MENU ||
				screen == Screen::ADMIN_MENU) {
				input1.onClick(mouse); input2.onClick(mouse);
				input3.onClick(mouse); input4.onClick(mouse);
				input5.onClick(mouse);
			}
		}

		if (screen == Screen::PAT_BOOK || screen == Screen::PAT_CANCEL ||
			screen == Screen::PAT_PAY || screen == Screen::PAT_TOPUP ||
			screen == Screen::DOC_MARK_COMPLETE || screen == Screen::DOC_MARK_NOSHOW ||
			screen == Screen::DOC_PRESCRIPTION || screen == Screen::DOC_HISTORY ||
			screen == Screen::ADM_ADD_DOC || screen == Screen::ADM_ADD_PAT ||
			screen == Screen::ADM_REM_DOC || screen == Screen::ADM_REM_PAT ||
			screen == Screen::ADM_DISCHARGE ||
			screen == Screen::PATIENT_MENU || screen == Screen::DOCTOR_MENU ||
			screen == Screen::ADMIN_MENU) {
			input1.handleEvent(ev); input2.handleEvent(ev);
			input3.handleEvent(ev); input4.handleEvent(ev);
			input5.handleEvent(ev);
		}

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

		// - SPLASH -
		if (screen == Screen::SPLASH) { screen = Screen::ROLE_SELECT; setupRoleSelect(); return; }

		// - ROLE SELECT -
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
			else if (btn5.wasClicked(mouse, ev)) {
				loadAndPlayMusic((musicIndex + 1) % MUSIC_COUNT);
				setupRoleSelect();
			}
			return;
		}

		// - PATIENT LOGIN -
		if (screen == Screen::PATIENT_LOGIN) {
			if (btnBack.wasClicked(mouse, ev)) { screen = Screen::ROLE_SELECT; setupRoleSelect(); return; }
			if (btn1.wasClicked(mouse, ev)) {
				if (patLocked) { msgBox.show("Locked", "Account locked. Contact admin.", C::DANGER, 3.f); return; }
				int id = CharToInt(idInput.getText());
				Patient* p = patients.findById(id);
				if (p && p->checkPassword(passInput.getText())) {
					appointments.clear();  FileHandler::loadAppointments(appointments);
					bills.clear();         FileHandler::loadBills(bills);
					prescriptions.clear(); FileHandler::loadPrescriptions(prescriptions);
					doctors.clear();       FileHandler::loadDoctors(doctors);
					patients.clear();      FileHandler::loadPatients(patients);
					curPatient = patients.findById(id);
					screen = Screen::PATIENT_MENU;
				}
				else {
					patFail++;
					char ts[20]; getTimestamp(ts);
					if (patFail >= 3) {
						patLocked = true;
						FileHandler::AddSecurityLog(ts, "Patient", id, "LOCKED");
						msgBox.show("Locked", "Account locked. Contact admin.", C::DANGER, 0.f);
					}
					else {
						FileHandler::AddSecurityLog(ts, "Patient", id, "FAILED");
						char m[60] = "Invalid credentials. Attempts remaining: ";
						int k = 41; m[k] = '0' + (3 - patFail); m[k + 1] = '\0';
						msgBox.show("Login Failed", m, C::WARN, 2.f);
					}
				}
			}
			return;
		}

		// - DOCTOR LOGIN -
		if (screen == Screen::DOCTOR_LOGIN) {
			if (btnBack.wasClicked(mouse, ev)) { screen = Screen::ROLE_SELECT; setupRoleSelect(); return; }
			if (btn1.wasClicked(mouse, ev)) {
				if (docLocked) { msgBox.show("Locked", "Account locked. Contact admin.", C::DANGER, 3.f); return; }
				int id = CharToInt(idInput.getText());
				Doctor* d = doctors.findById(id);
				if (d && d->checkPassword(passInput.getText())) {
					curDoctor = d;
					appointments.clear();  FileHandler::loadAppointments(appointments);
					bills.clear();         FileHandler::loadBills(bills);
					prescriptions.clear(); FileHandler::loadPrescriptions(prescriptions);
					patients.clear();      FileHandler::loadPatients(patients);
					screen = Screen::DOCTOR_MENU;
				}
				else {
					docFail++;
					char ts[20]; getTimestamp(ts);
					if (docFail >= 3) {
						docLocked = true;
						FileHandler::AddSecurityLog(ts, "Doctor", id, "LOCKED");
						msgBox.show("Locked", "Account locked. Contact admin.", C::DANGER, 0.f);
					}
					else {
						FileHandler::AddSecurityLog(ts, "Doctor", id, "FAILED");
						char m[60] = "Invalid credentials. Attempts remaining: ";
						int k = 41; m[k] = '0' + (3 - docFail); m[k + 1] = '\0';
						msgBox.show("Login Failed", m, C::WARN, 2.f);
					}
				}
			}
			return;
		}

		// - ADMIN LOGIN -
		if (screen == Screen::ADMIN_LOGIN) {
			if (btnBack.wasClicked(mouse, ev)) { screen = Screen::ROLE_SELECT; setupRoleSelect(); return; }
			if (btn1.wasClicked(mouse, ev)) {
				if (admLocked) { msgBox.show("Locked", "Account locked. Contact admin.", C::DANGER, 3.f); return; }
				if (Admin::authenticate(passInput.getText())) {
					isAdmin = true; screen = Screen::ADMIN_MENU;
				}
				else {
					admFail++;
					char ts[20]; getTimestamp(ts);
					if (admFail >= 3) {
						admLocked = true;
						FileHandler::AddSecurityLog(ts, "Admin", 0, "LOCKED");
						msgBox.show("Locked", "Account locked. Contact admin.", C::DANGER, 0.f);
					}
					else {
						FileHandler::AddSecurityLog(ts, "Admin", 0, "FAILED");
						char m[60] = "Invalid credentials. Attempts remaining: ";
						int k = 41; m[k] = '0' + (3 - admFail); m[k + 1] = '\0';
						msgBox.show("Login Failed", m, C::WARN, 2.f);
					}
				}
			}
			return;
		}

		// - PATIENT MENU -
		if (screen == Screen::PATIENT_MENU) {
			float W = (float)window.getSize().x;
			float H2 = (float)window.getSize().y;
			if (activePatItem != -1 && btnBack.wasClicked(mouse, ev)) {
				activePatItem = -1; return;
			}
			if (activePatItem != -1 && btn1.wasClicked(mouse, ev)) {
				if (activePatItem == 0) { /* handled below via PAT_BOOK logic reuse */
					const char* spec = input1.getText();
					const char* didS = input2.getText();
					const char* date = input3.getText();
					const char* slot = input4.getText();
					if (!spec[0] || !didS[0] || !date[0] || !slot[0]) { msgBox.show("Error", "Please fill all fields.", C::WARN, 2.f); return; }
					bool foundDoc = false;
					for (int i = 0; i < doctors.getCount(); i++) { char dl[51]; toLowerStr(dl, doctors.get(i)->getSpecialization()); char sl[51]; toLowerStr(sl, spec); if (strEqual(dl, sl)) { foundDoc = true; break; } }
					if (!foundDoc) { msgBox.show("Not Found", "No doctors available for that specialization.", C::WARN, 2.5f); return; }
					int did = CharToInt(didS); Doctor* d = doctors.findById(did);
					if (!d) { msgBox.show("Error", "Doctor not found.", C::WARN, 2.f); return; }
					if (!Validator::validateDate(date)) { msgBox.show("Invalid", "Invalid date. Use format DD-MM-YYYY.", C::WARN, 2.f); return; }
					bool slotOK = false;
					for (int i = 0; i < 8; i++) if (strEqual(slot, TIME_SLOTS[i])) { slotOK = true; break; }
					if (!slotOK) { msgBox.show("Invalid", "Invalid time slot.", C::WARN, 2.f); return; }
					try { for (int i = 0; i < appointments.getCount(); i++) { Appointment* a = appointments.get(i); if (a->getDoctorId() == did && strEqual(a->getDate(), date) && strEqual(a->getTimeSlot(), slot) && a->getStatus() != CANCELLED) throw SlotUnavailableException("That time slot is already taken."); } }
					catch (SlotUnavailableException& e) { msgBox.show("Slot Taken", e.what(), C::WARN, 3.f); return; }
					int newId = FileHandler::getMaxId(APPOINTMENT) + 1; int billId = FileHandler::getMaxId(BILL) + 1;
					char today[11]; getTodayDate(today);
					FileHandler::AddAppointment(newId, curPatient->getId(), did, date, slot, "pending");
					FileHandler::AddBill(billId, curPatient->getId(), newId, d->getFee(), "unpaid", today);
					appointments.clear(); FileHandler::loadAppointments(appointments); bills.clear(); FileHandler::loadBills(bills);
					char m[80]; snprintf(m, 80, "Appointment booked! ID: %d  |  Bill ID: %d  (pay via Pay Bill)", newId, billId);
					msgBox.show("Success", m, C::SUCCESS, 4.f); activePatItem = -1;
				}
				else if (activePatItem == 1) {
					int aid = CharToInt(input1.getText()); Appointment* a = appointments.findById(aid);
					if (!a || a->getPatientId() != curPatient->getId() || a->getStatus() != PENDING) { msgBox.show("Error", "Invalid appointment ID.", C::WARN, 2.f); return; }
					a->setStatus(CANCELLED); FileHandler::saveAppointments(appointments);
					bool bc = false; for (int i = 0; i < bills.getCount(); i++) { Bill* b = bills.get(i); if (b->getAppointmentId() == aid && b->getStatus() == UNPAID) { b->setStatus(BILL_CANCELLED); bc = true; break; } }
					FileHandler::saveBills(bills); msgBox.show("Cancelled", bc ? "Appointment cancelled. Bill has been voided." : "Appointment cancelled.", C::SUCCESS, 3.f); activePatItem = -1;
				}
				else if (activePatItem == 5) {
					int bid = CharToInt(input1.getText()); Bill* b = bills.findById(bid);
					if (!b || b->getPatientId() != curPatient->getId() || b->getStatus() != UNPAID) { msgBox.show("Error", "Invalid bill ID.", C::WARN, 2.f); return; }
					try { if (curPatient->getBalance() < (long long)b->getAmount()) throw InsufficientFundsException("Insufficient balance to pay this bill."); }
					catch (InsufficientFundsException& e) { msgBox.show("Insufficient Funds", e.what(), C::DANGER, 3.f); return; }
					*curPatient -= (long long)b->getAmount(); b->setStatus(PAID);
					FileHandler::savePatients(patients); FileHandler::saveBills(bills);
					char m[80]; snprintf(m, 80, "Bill paid. Remaining balance: PKR %lld", curPatient->getBalance());
					msgBox.show("Success", m, C::SUCCESS, 3.f); activePatItem = -1;
				}
				else if (activePatItem == 6) {
					long long amt = CharToLongLong(input1.getText());
					try { if (amt <= 0) throw InvalidInputException("Amount must be positive."); }
					catch (InvalidInputException& e) { msgBox.show("Invalid", e.what(), C::WARN, 2.f); return; }
					*curPatient += amt; FileHandler::savePatients(patients);
					char m[80]; snprintf(m, 80, "Balance updated. New balance: PKR %lld", curPatient->getBalance());
					msgBox.show("Success", m, C::SUCCESS, 3.f); activePatItem = -1;
				}
				return;
			}

			float sbtnX = 0.f, sbtnStartY = 130.f, sbtnW = 261.f, sbtnH = 52.f, sbtnGap = 0.f;
			auto inBounds = [&](float x, float y, float w, float h) {
				return mouse.x >= x && mouse.x <= x + w && mouse.y >= y && mouse.y <= y + h; };

			if (inBounds(sbtnX, sbtnStartY + 0 * (sbtnH + sbtnGap), sbtnW, sbtnH)) {
				bookStep = 0;
				float panelW = (float)window.getSize().x - SB_W;
				float cx2 = SB_W + panelW / 2.f;
				float top2 = 148.f, fh = 42.f, gap2 = 64.f, fw = panelW - 80.f, fx = cx2 - fw / 2.f;
				input1.init(fx, top2 + 0 * gap2 + 22.f, fw, fh, fontReg, 14, false); input1.clear();
				input2.init(fx, top2 + 1 * gap2 + 22.f, fw, fh, fontReg, 14, false); input2.clear();
				input3.init(fx, top2 + 2 * gap2 + 22.f, fw, fh, fontReg, 14, false); input3.clear();
				input4.init(fx, top2 + 3 * gap2 + 22.f, fw, fh, fontReg, 14, false); input4.clear();
				float listY2 = top2 + 4 * gap2 + 4.f;
				sf::Color n = C::BTN_PAT, hv = { static_cast<uint8_t>(std::min(255,n.r + 35)),static_cast<uint8_t>(std::min(255,n.g + 35)),static_cast<uint8_t>(std::min(255,n.b + 35)),255 };
				sf::Color pr = { static_cast<uint8_t>(n.r > 35 ? n.r - 35 : 0),static_cast<uint8_t>(n.g > 35 ? n.g - 35 : 0),static_cast<uint8_t>(n.b > 35 ? n.b - 35 : 0),255 };
				btn1.init(fx, listY2 + 12.f, fw / 2.f - 8.f, 46.f, "Submit", fontBold, 15, n, hv, pr);
				sf::Color pn = C::PANEL, phv = { static_cast<uint8_t>(std::min(255,pn.r + 35)),static_cast<uint8_t>(std::min(255,pn.g + 35)),static_cast<uint8_t>(std::min(255,pn.b + 35)),255 };
				sf::Color ppr = { static_cast<uint8_t>(pn.r > 35 ? pn.r - 35 : 0),static_cast<uint8_t>(pn.g > 35 ? pn.g - 35 : 0),static_cast<uint8_t>(pn.b > 35 ? pn.b - 35 : 0),255 };
				btnBack.init(fx + fw / 2.f + 8.f, listY2 + 12.f, fw / 2.f - 8.f, 46.f, "Back", fontBold, 15, pn, phv, ppr);
				activePatItem = 0;
			}
			else if (inBounds(sbtnX, sbtnStartY + 1 * (sbtnH + sbtnGap), sbtnW, sbtnH)) {
				initInlineInputs(W - SB_W, 144.f, 1);
				activePatItem = 1;
			}
			else if (inBounds(sbtnX, sbtnStartY + 2 * (sbtnH + sbtnGap), sbtnW, sbtnH)) {
				appointments.clear(); FileHandler::loadAppointments(appointments);
				float lx = SB_W + 14.f, ly = 126.f, lw = W - lx - 14.f, lh = H2 - ly - 56.f;
				listView.init(lx, ly, lw, lh, fontReg, 13);
				populatePatientAppointments();
				sf::Color pn = C::PANEL, phv = { static_cast<uint8_t>(std::min(255,pn.r + 35)),static_cast<uint8_t>(std::min(255,pn.g + 35)),static_cast<uint8_t>(std::min(255,pn.b + 35)),255 };
				sf::Color ppr = { static_cast<uint8_t>(pn.r > 35 ? pn.r - 35 : 0),static_cast<uint8_t>(pn.g > 35 ? pn.g - 35 : 0),static_cast<uint8_t>(pn.b > 35 ? pn.b - 35 : 0),255 };
				btnBack = makeBtn(SB_W + 14.f, H2 - 52.f, 120.f, 38.f, "Back", C::PANEL);
				activePatItem = 2;
			}
			else if (inBounds(sbtnX, sbtnStartY + 3 * (sbtnH + sbtnGap), sbtnW, sbtnH)) {
				float lx = SB_W + 14.f, ly = 126.f, lw = W - lx - 14.f, lh = H2 - ly - 56.f;
				listView.init(lx, ly, lw, lh, fontReg, 13);
				populatePatientRecords();
				btnBack = makeBtn(SB_W + 14.f, H2 - 52.f, 120.f, 38.f, "Back", C::PANEL);
				activePatItem = 3;
			}
			else if (inBounds(sbtnX, sbtnStartY + 4 * (sbtnH + sbtnGap), sbtnW, sbtnH)) {
				float lx = SB_W + 14.f, ly = 126.f, lw = W - lx - 14.f, lh = H2 - ly - 56.f;
				listView.init(lx, ly, lw, lh, fontReg, 13);
				populatePatientBills();
				btnBack = makeBtn(SB_W + 14.f, H2 - 52.f, 120.f, 38.f, "Back", C::PANEL);
				activePatItem = 4;
			}
			else if (inBounds(sbtnX, sbtnStartY + 5 * (sbtnH + sbtnGap), sbtnW, sbtnH)) {
				initInlineInputs(W - SB_W, 144.f, 1);
				activePatItem = 5;
			}
			else if (inBounds(sbtnX, sbtnStartY + 6 * (sbtnH + sbtnGap), sbtnW, sbtnH)) {
				initInlineInputs(W - SB_W, 144.f, 1);
				activePatItem = 6;
			}
			else if (inBounds(sbtnX, sbtnStartY + 7 * (sbtnH + sbtnGap), sbtnW, sbtnH)) {
				curPatient = nullptr; activePatItem = -1; screen = Screen::ROLE_SELECT; setupRoleSelect();
			}
			return;
		}

		// - PAT_BOOK -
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
				if (!Validator::validateDate(date)) {
					msgBox.show("Invalid", "Invalid date. Use format DD-MM-YYYY.", C::WARN, 2.f); return;
				}
				bool slotOK = false;
				for (int i = 0; i < 8; i++) if (strEqual(slot, TIME_SLOTS[i])) { slotOK = true; break; }
				if (!slotOK) { msgBox.show("Invalid", "Invalid time slot.", C::WARN, 2.f); return; }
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
				int newId = FileHandler::getMaxId(APPOINTMENT) + 1;
				int billId = FileHandler::getMaxId(BILL) + 1;
				char today[11]; getTodayDate(today);
				FileHandler::AddAppointment(newId, curPatient->getId(), did, date, slot, "pending");
				FileHandler::AddBill(billId, curPatient->getId(), newId, d->getFee(), "unpaid", today);
				appointments.clear(); FileHandler::loadAppointments(appointments);
				bills.clear();        FileHandler::loadBills(bills);
				char m[80]; snprintf(m, 80, "Appointment booked! ID: %d  |  Bill ID: %d  (pay via Pay Bill)", newId, billId);
				msgBox.show("Success", m, C::SUCCESS, 4.f);
				screen = Screen::PATIENT_MENU;
			}
			return;
		}

		// - PAT_CANCEL -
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
				bool billCancelled = false;
				for (int i = 0; i < bills.getCount(); i++) {
					Bill* b = bills.get(i);
					if (b->getAppointmentId() == aid && b->getStatus() == UNPAID) {
						b->setStatus(BILL_CANCELLED); billCancelled = true; break;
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

		// - PAT_PAY -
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

		// - PAT_TOPUP -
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

		// - LIST-VIEW BACK -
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

		// - DOCTOR MENU -
		if (screen == Screen::DOCTOR_MENU) {
			float W = (float)window.getSize().x;
			float H2 = (float)window.getSize().y;
			if (activeDocItem != -1 && btnBack.wasClicked(mouse, ev)) {
				activeDocItem = -1; return;
			}
			if (activeDocItem != -1 && btn1.wasClicked(mouse, ev)) {
				if (activeDocItem == 1) {
					int aid = CharToInt(input1.getText()); char today[11]; getTodayDate(today);
					Appointment* a = appointments.findById(aid);
					if (!a || a->getDoctorId() != curDoctor->getId() || a->getStatus() != PENDING || !strEqual(a->getDate(), today)) { msgBox.show("Error", "Invalid appointment ID.", C::WARN, 2.f); return; }
					a->setStatus(COMPLETED); FileHandler::saveAppointments(appointments); appointments.clear(); FileHandler::loadAppointments(appointments);
					msgBox.show("Done", "Appointment marked as completed.", C::SUCCESS, 2.f); activeDocItem = -1;
				}
				else if (activeDocItem == 2) {
					int aid = CharToInt(input1.getText()); char today[11]; getTodayDate(today);
					Appointment* a = appointments.findById(aid);
					if (!a || a->getDoctorId() != curDoctor->getId() || a->getStatus() != PENDING || !strEqual(a->getDate(), today)) { msgBox.show("Error", "Invalid appointment ID.", C::WARN, 2.f); return; }
					a->setStatus(NO_SHOW); FileHandler::saveAppointments(appointments);
					for (int i = 0; i < bills.getCount(); i++) { Bill* b = bills.get(i); if (b->getAppointmentId() == aid && b->getStatus() == UNPAID) { b->setStatus(BILL_CANCELLED); break; } }
					FileHandler::saveBills(bills); msgBox.show("Done", "Appointment marked as no-show.", C::WARN, 2.f); activeDocItem = -1;
				}
				else if (activeDocItem == 3) {
					int aid = CharToInt(input1.getText()); const char* meds = input2.getText(); const char* notes = input3.getText();
					Appointment* a = appointments.findById(aid);
					if (!a || a->getDoctorId() != curDoctor->getId() || a->getStatus() != COMPLETED) { msgBox.show("Error", "Invalid appointment ID or not completed.", C::WARN, 2.f); return; }
					for (int i = 0; i < prescriptions.getCount(); i++) if (prescriptions.get(i)->getAppointmentId() == aid) { msgBox.show("Error", "Prescription already written for this appointment.", C::WARN, 2.f); return; }
					int pid2 = FileHandler::getMaxId(PRESCRIPTION) + 1; char today[11]; getTodayDate(today);
					FileHandler::AddPrescription(pid2, aid, a->getPatientId(), curDoctor->getId(), today, meds, notes);
					prescriptions.clear(); FileHandler::loadPrescriptions(prescriptions);
					msgBox.show("Saved", "Prescription saved.", C::SUCCESS, 2.f); activeDocItem = -1;
				}
				else if (activeDocItem == 4) {
					int pid2 = CharToInt(input1.getText()); Patient* p = patients.findById(pid2);
					if (!p) { msgBox.show("Error", "Patient not found.", C::WARN, 2.f); return; }
					bool access = false;
					for (int i = 0; i < appointments.getCount(); i++) { Appointment* a = appointments.get(i); if (a->getPatientId() == pid2 && a->getDoctorId() == curDoctor->getId() && a->getStatus() == COMPLETED) { access = true; break; } }
					if (!access) { msgBox.show("Access Denied", "You can only view records of your own patients.", C::DANGER, 3.f); return; }
					float lx = SB_W + 14.f, ly = 126.f, lw = (float)window.getSize().x - lx - 14.f, lh = (float)window.getSize().y - ly - 56.f;
					listView.init(lx, ly, lw, lh, fontReg, 13); listView.clear();
					listView.addLine("Date       | Medicines                        | Notes", C::ACCENT);
					Prescription* arr[512]; int cnt = 0;
					for (int i = 0; i < prescriptions.getCount(); i++) { Prescription* pr = prescriptions.get(i); if (pr->getPatientId() == pid2 && pr->getDoctorId() == curDoctor->getId()) arr[cnt++] = pr; }
					for (int i = 0; i < cnt - 1; i++) for (int j = 0; j < cnt - i - 1; j++) if (compareDates(arr[j]->getDate(), arr[j + 1]->getDate()) < 0) { Prescription* t = arr[j]; arr[j] = arr[j + 1]; arr[j + 1] = t; }
					for (int i = 0; i < cnt; i++) { char line[300]; snprintf(line, 300, "%s | %-33s| %s", arr[i]->getDate(), arr[i]->getMedication(), arr[i]->getNotes()); listView.addLine(line, C::TEXT); }
					if (cnt == 0) listView.addLine("No records found.", C::SUBTEXT);
					btnBack = makeBtn(SB_W + 14.f, (float)window.getSize().y - 52.f, 120.f, 38.f, "Back", C::PANEL);
					activeDocItem = 5;
				}
				return;
			}

			float sbtnX = 0.f, sbtnStartY = 130.f, sbtnW = 261.f, sbtnH = 58.f, sbtnGap = 0.f;
			auto inBounds = [&](float x, float y, float w, float h) {
				return mouse.x >= x && mouse.x <= x + w && mouse.y >= y && mouse.y <= y + h; };

			if (inBounds(sbtnX, sbtnStartY + 0 * (sbtnH + sbtnGap), sbtnW, sbtnH)) {
				appointments.clear(); FileHandler::loadAppointments(appointments);
				float lx = SB_W + 14.f, ly = 126.f, lw = W - lx - 14.f, lh = H2 - ly - 56.f;
				listView.init(lx, ly, lw, lh, fontReg, 13);
				populateDoctorToday();
				btnBack = makeBtn(SB_W + 14.f, H2 - 52.f, 120.f, 38.f, "Back", C::PANEL);
				activeDocItem = 0;
			}
			else if (inBounds(sbtnX, sbtnStartY + 1 * (sbtnH + sbtnGap), sbtnW, sbtnH)) {
				appointments.clear(); FileHandler::loadAppointments(appointments);
				initInlineInputs(W - SB_W, 144.f, 1);
				activeDocItem = 1;
			}
			else if (inBounds(sbtnX, sbtnStartY + 2 * (sbtnH + sbtnGap), sbtnW, sbtnH)) {
				appointments.clear(); FileHandler::loadAppointments(appointments);
				initInlineInputs(W - SB_W, 144.f, 1);
				activeDocItem = 2;
			}
			else if (inBounds(sbtnX, sbtnStartY + 3 * (sbtnH + sbtnGap), sbtnW, sbtnH)) {
				appointments.clear(); FileHandler::loadAppointments(appointments);
				initInlineInputs(W - SB_W, 144.f, 3);
				activeDocItem = 3;
			}
			else if (inBounds(sbtnX, sbtnStartY + 4 * (sbtnH + sbtnGap), sbtnW, sbtnH)) {
				initInlineInputs(W - SB_W, 144.f, 1);
				activeDocItem = 4;
			}
			else if (inBounds(sbtnX, sbtnStartY + 5 * (sbtnH + sbtnGap), sbtnW, sbtnH)) {
				curDoctor = nullptr; activeDocItem = -1; screen = Screen::ROLE_SELECT; setupRoleSelect();
			}
			return;
		}

		// - DOC_MARK_COMPLETE -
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
				appointments.clear();
				FileHandler::loadAppointments(appointments);
				msgBox.show("Done", "Appointment marked as completed.", C::SUCCESS, 2.f);
				screen = Screen::DOCTOR_MENU;
			}
			return;
		}

		// - DOC_MARK_NOSHOW -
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

		// - DOC_PRESCRIPTION -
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
				for (int i = 0; i < prescriptions.getCount(); i++)
					if (prescriptions.get(i)->getAppointmentId() == aid) {
						msgBox.show("Error", "Prescription already written for this appointment.", C::WARN, 2.f); return;
					}
				int pid2 = FileHandler::getMaxId(PRESCRIPTION) + 1;
				char today[11]; getTodayDate(today);
				FileHandler::AddPrescription(pid2, aid, a->getPatientId(), curDoctor->getId(), today, meds, notes);
				prescriptions.clear(); FileHandler::loadPrescriptions(prescriptions);
				msgBox.show("Saved", "Prescription saved.", C::SUCCESS, 2.f);
				screen = Screen::DOCTOR_MENU;
			}
			return;
		}

		// - DOC_HISTORY -
		if (screen == Screen::DOC_HISTORY) {
			if (btnBack.wasClicked(mouse, ev)) { screen = Screen::DOCTOR_MENU; return; }
			if (btn1.wasClicked(mouse, ev)) {
				int pid2 = CharToInt(input1.getText());
				Patient* p = patients.findById(pid2);
				if (!p) { msgBox.show("Error", "Patient not found.", C::WARN, 2.f); return; }
				bool access = false;
				for (int i = 0; i < appointments.getCount(); i++) {
					Appointment* a = appointments.get(i);
					if (a->getPatientId() == pid2 && a->getDoctorId() == curDoctor->getId() &&
						a->getStatus() == COMPLETED) {
						access = true; break;
					}
				}
				if (!access) { msgBox.show("Access Denied", "You can only view records of your own patients.", C::DANGER, 3.f); return; }
				listView.init(32.f, 132.f, (float)window.getSize().x - 64.f,
					(float)window.getSize().y - 198.f, fontReg, 13);
				listView.clear();
				listView.addLine("Date       | Medicines                        | Notes", C::ACCENT);
				Prescription* arr[512]; int cnt = 0;
				for (int i = 0; i < prescriptions.getCount(); i++) {
					Prescription* pr = prescriptions.get(i);
					if (pr->getPatientId() == pid2 && pr->getDoctorId() == curDoctor->getId())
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
				btnBack = makeBtn(30.f, (float)window.getSize().y - 54.f, 160.f, 40.f, "Back", C::PANEL);
				screen = Screen::DOC_TODAY;
			}
			return;
		}

		// - ADMIN MENU -
		if (screen == Screen::ADMIN_MENU) {
			float W = (float)window.getSize().x;
			float H2 = (float)window.getSize().y;
			if (activeAdminItem != -1 && btnBack.wasClicked(mouse, ev)) {
				activeAdminItem = -1; return;
			}
			if (activeAdminItem != -1 && btn1.wasClicked(mouse, ev)) {
				if (activeAdminItem == 0) {
					const char* name = input1.getText(); const char* spec = input2.getText(); const char* cont = input3.getText(); const char* pass = input4.getText(); const char* feeS = input5.getText();
					if (!name[0] || !spec[0] || !cont[0] || !pass[0] || !feeS[0]) { msgBox.show("Error", "Fill all fields.", C::WARN, 2.f); return; }
					if (!Validator::validateContact(cont)) { msgBox.show("Error", "Contact must be exactly 11 digits.", C::WARN, 2.f); return; }
					if (getLength(pass) < 6) { msgBox.show("Error", "Password must be at least 6 characters.", C::WARN, 2.f); return; }
					float fee = CharToFloat(feeS); if (fee <= 0.f) { msgBox.show("Error", "Fee must be a positive number.", C::WARN, 2.f); return; }
					int newId = FileHandler::getMaxId(DOCTOR) + 1;
					FileHandler::AddDoctor(newId, name, spec, cont, pass, fee); doctors.clear(); FileHandler::loadDoctors(doctors);
					char m[60]; snprintf(m, 60, "Doctor added. ID: %d", newId); msgBox.show("Success", m, C::SUCCESS, 3.f); activeAdminItem = -1;
				}
				else if (activeAdminItem == 1) {
					int did = CharToInt(input1.getText()); Doctor* d = doctors.findById(did);
					if (!d) { msgBox.show("Error", "Doctor not found.", C::WARN, 2.f); return; }
					for (int i = 0; i < appointments.getCount(); i++) { Appointment* a = appointments.get(i); if (a->getDoctorId() == did && a->getStatus() == PENDING) { msgBox.show("Error", "Cannot remove doctor with pending appointments.", C::WARN, 3.f); return; } }
					doctors.deleteById(did); FileHandler::saveDoctors(doctors); msgBox.show("Done", "Doctor removed.", C::SUCCESS, 2.f); activeAdminItem = -1;
				}
				else if (activeAdminItem == 2) {
					const char* name = input1.getText(); const char* ageG = input2.getText(); const char* cont = input3.getText(); const char* pass = input4.getText(); const char* balS = input5.getText();
					if (!name[0] || !ageG[0] || !cont[0] || !pass[0] || !balS[0]) { msgBox.show("Error", "Fill all fields.", C::WARN, 2.f); return; }
					int age = CharToInt(ageG); char gen = 'M'; for (int i = 0; ageG[i]; i++) if (ageG[i] == 'F' || ageG[i] == 'f') gen = 'F';
					if (age <= 0) { msgBox.show("Error", "Invalid age.", C::WARN, 2.f); return; }
					if (!Validator::validateContact(cont)) { msgBox.show("Error", "Contact must be exactly 11 digits.", C::WARN, 2.f); return; }
					if (getLength(pass) < 6) { msgBox.show("Error", "Password must be at least 6 characters.", C::WARN, 2.f); return; }
					long long bal = CharToLongLong(balS); if (bal < 0) { msgBox.show("Error", "Balance must be non-negative.", C::WARN, 2.f); return; }
					int newId = FileHandler::getMaxId(PATIENT) + 1;
					FileHandler::AddPatient(newId, name, age, gen, cont, pass, bal); patients.clear(); FileHandler::loadPatients(patients);
					char m[60]; snprintf(m, 60, "Patient added. ID: %d", newId); msgBox.show("Success", m, C::SUCCESS, 3.f); activeAdminItem = -1;
				}
				else if (activeAdminItem == 3) {
					int pid2 = CharToInt(input1.getText()); Patient* p = patients.findById(pid2);
					if (!p) { msgBox.show("Error", "Patient not found.", C::WARN, 2.f); return; }
					for (int i = 0; i < appointments.getCount(); i++) if (appointments.get(i)->getPatientId() == pid2 && appointments.get(i)->getStatus() == PENDING) { msgBox.show("Error", "Cannot remove patient with pending appointments.", C::WARN, 3.f); return; }
					for (int i = 0; i < bills.getCount(); i++) if (bills.get(i)->getPatientId() == pid2 && bills.get(i)->getStatus() == UNPAID) { msgBox.show("Error", "Cannot remove patient with unpaid bills.", C::WARN, 3.f); return; }
					patients.deleteById(pid2); FileHandler::savePatients(patients);
					for (int i = appointments.getCount() - 1; i >= 0; i--) if (appointments.get(i)->getPatientId() == pid2) appointments.deleteAt(i); FileHandler::saveAppointments(appointments);
					for (int i = bills.getCount() - 1; i >= 0; i--) if (bills.get(i)->getPatientId() == pid2) bills.deleteAt(i); FileHandler::saveBills(bills);
					for (int i = prescriptions.getCount() - 1; i >= 0; i--) if (prescriptions.get(i)->getPatientId() == pid2) prescriptions.deleteAt(i); FileHandler::savePrescriptions(prescriptions);
					msgBox.show("Done", "Patient removed successfully.", C::SUCCESS, 2.f); activeAdminItem = -1;
				}
				else if (activeAdminItem == 8) {
					int pid2 = CharToInt(input1.getText()); Patient* p = patients.findById(pid2);
					if (!p) { msgBox.show("Error", "Patient not found.", C::WARN, 2.f); return; }
					for (int i = 0; i < bills.getCount(); i++) if (bills.get(i)->getPatientId() == pid2 && bills.get(i)->getStatus() == UNPAID) { msgBox.show("Error", "Cannot discharge patient with unpaid bills.", C::WARN, 3.f); return; }
					for (int i = 0; i < appointments.getCount(); i++) if (appointments.get(i)->getPatientId() == pid2 && appointments.get(i)->getStatus() == PENDING) { msgBox.show("Error", "Cannot discharge patient with pending appointments.", C::WARN, 3.f); return; }
					FileHandler::AddDischargedPatient(p->getId(), p->getName(), p->getAge(), p->getGender(), p->getContact(), "", p->getBalance());
					patients.deleteById(pid2); FileHandler::savePatients(patients);
					for (int i = appointments.getCount() - 1; i >= 0; i--) if (appointments.get(i)->getPatientId() == pid2) appointments.deleteAt(i); FileHandler::saveAppointments(appointments);
					for (int i = bills.getCount() - 1; i >= 0; i--) if (bills.get(i)->getPatientId() == pid2) bills.deleteAt(i); FileHandler::saveBills(bills);
					for (int i = prescriptions.getCount() - 1; i >= 0; i--) if (prescriptions.get(i)->getPatientId() == pid2) prescriptions.deleteAt(i); FileHandler::savePrescriptions(prescriptions);
					msgBox.show("Done", "Patient discharged and archived successfully.", C::SUCCESS, 3.f); activeAdminItem = -1;
				}
				return;
			}

			float sbtnX = 0.f, sbtnStartY = 130.f, sbtnW = 261.f, sbtnH = 44.f, sbtnGap = 0.f;
			auto inBounds = [&](int idx)->bool {
				float by = sbtnStartY + idx * (sbtnH + sbtnGap);
				return mouse.x >= sbtnX && mouse.x <= sbtnX + sbtnW && mouse.y >= by && mouse.y <= by + sbtnH; };

			if (inBounds(0)) {
				float panelW = W - SB_W, cx2 = SB_W + panelW / 2.f, top = 164.f, fh = 42.f, gap2 = 68.f, fw = panelW - 80.f, fx = cx2 - fw / 2.f;
				input1.init(fx, top + 0 * gap2 + 22.f, fw, fh, fontReg, 14, false); input1.clear();
				input2.init(fx, top + 1 * gap2 + 22.f, fw, fh, fontReg, 14, false); input2.clear();
				input3.init(fx, top + 2 * gap2 + 22.f, fw, fh, fontReg, 14, false); input3.clear();
				input4.init(fx, top + 3 * gap2 + 22.f, fw, fh, fontReg, 14, true);  input4.clear();
				input5.init(fx, top + 4 * gap2 + 22.f, fw, fh, fontReg, 14, false); input5.clear();
				float btnY = top + 5 * gap2 + 36.f;
				sf::Color n = C::BTN_DOC, hv = { static_cast<uint8_t>(std::min(255,n.r + 35)),static_cast<uint8_t>(std::min(255,n.g + 35)),static_cast<uint8_t>(std::min(255,n.b + 35)),255 };
				sf::Color pr = { static_cast<uint8_t>(n.r > 35 ? n.r - 35 : 0),static_cast<uint8_t>(n.g > 35 ? n.g - 35 : 0),static_cast<uint8_t>(n.b > 35 ? n.b - 35 : 0),255 };
				btn1.init(fx, btnY, fw / 2.f - 8.f, 46.f, "Submit", fontBold, 15, n, hv, pr);
				sf::Color pn = C::PANEL, phv = { static_cast<uint8_t>(std::min(255,pn.r + 35)),static_cast<uint8_t>(std::min(255,pn.g + 35)),static_cast<uint8_t>(std::min(255,pn.b + 35)),255 };
				sf::Color ppr = { static_cast<uint8_t>(pn.r > 35 ? pn.r - 35 : 0),static_cast<uint8_t>(pn.g > 35 ? pn.g - 35 : 0),static_cast<uint8_t>(pn.b > 35 ? pn.b - 35 : 0),255 };
				btnBack.init(fx + fw / 2.f + 8.f, btnY, fw / 2.f - 8.f, 46.f, "Back", fontBold, 15, pn, phv, ppr);
				activeAdminItem = 0;
			}
			else if (inBounds(1)) { initInlineInputs(W - SB_W, 144.f, 1); activeAdminItem = 1; }
			else if (inBounds(2)) {
				float panelW = W - SB_W, cx2 = SB_W + panelW / 2.f, top = 164.f, fh = 42.f, gap2 = 68.f, fw = panelW - 80.f, fx = cx2 - fw / 2.f;
				input1.init(fx, top + 0 * gap2 + 22.f, fw, fh, fontReg, 14, false); input1.clear();
				input2.init(fx, top + 1 * gap2 + 22.f, fw, fh, fontReg, 14, false); input2.clear();
				input3.init(fx, top + 2 * gap2 + 22.f, fw, fh, fontReg, 14, false); input3.clear();
				input4.init(fx, top + 3 * gap2 + 22.f, fw, fh, fontReg, 14, true);  input4.clear();
				input5.init(fx, top + 4 * gap2 + 22.f, fw, fh, fontReg, 14, false); input5.clear();
				float btnY = top + 5 * gap2 + 36.f;
				sf::Color n = C::BTN_PAT, hv = { static_cast<uint8_t>(std::min(255,n.r + 35)),static_cast<uint8_t>(std::min(255,n.g + 35)),static_cast<uint8_t>(std::min(255,n.b + 35)),255 };
				sf::Color pr = { static_cast<uint8_t>(n.r > 35 ? n.r - 35 : 0),static_cast<uint8_t>(n.g > 35 ? n.g - 35 : 0),static_cast<uint8_t>(n.b > 35 ? n.b - 35 : 0),255 };
				btn1.init(fx, btnY, fw / 2.f - 8.f, 46.f, "Submit", fontBold, 15, n, hv, pr);
				sf::Color pn = C::PANEL, phv = { static_cast<uint8_t>(std::min(255,pn.r + 35)),static_cast<uint8_t>(std::min(255,pn.g + 35)),static_cast<uint8_t>(std::min(255,pn.b + 35)),255 };
				sf::Color ppr = { static_cast<uint8_t>(pn.r > 35 ? pn.r - 35 : 0),static_cast<uint8_t>(pn.g > 35 ? pn.g - 35 : 0),static_cast<uint8_t>(pn.b > 35 ? pn.b - 35 : 0),255 };
				btnBack.init(fx + fw / 2.f + 8.f, btnY, fw / 2.f - 8.f, 46.f, "Back", fontBold, 15, pn, phv, ppr);
				activeAdminItem = 2;
			}
			else if (inBounds(3)) { initInlineInputs(W - SB_W, 144.f, 1); activeAdminItem = 3; }
			else if (inBounds(4)) {
				float lx = SB_W + 14.f, ly = 126.f, lw = W - lx - 14.f, lh = H2 - ly - 56.f;
				listView.init(lx, ly, lw, lh, fontReg, 13); populateAllPatients();
				btnBack = makeBtn(SB_W + 14.f, H2 - 52.f, 120.f, 38.f, "Back", C::PANEL); activeAdminItem = 4;
			}
			else if (inBounds(5)) {
				float lx = SB_W + 14.f, ly = 126.f, lw = W - lx - 14.f, lh = H2 - ly - 56.f;
				listView.init(lx, ly, lw, lh, fontReg, 13); populateAllDoctors();
				btnBack = makeBtn(SB_W + 14.f, H2 - 52.f, 120.f, 38.f, "Back", C::PANEL); activeAdminItem = 5;
			}
			else if (inBounds(6)) {
				float lx = SB_W + 14.f, ly = 126.f, lw = W - lx - 14.f, lh = H2 - ly - 56.f;
				listView.init(lx, ly, lw, lh, fontReg, 13); populateAllAppointments();
				btnBack = makeBtn(SB_W + 14.f, H2 - 52.f, 120.f, 38.f, "Back", C::PANEL); activeAdminItem = 6;
			}
			else if (inBounds(7)) {
				float lx = SB_W + 14.f, ly = 126.f, lw = W - lx - 14.f, lh = H2 - ly - 56.f;
				listView.init(lx, ly, lw, lh, fontReg, 13); populateUnpaidBills();
				btnBack = makeBtn(SB_W + 14.f, H2 - 52.f, 120.f, 38.f, "Back", C::PANEL); activeAdminItem = 7;
			}
			else if (inBounds(8)) { initInlineInputs(W - SB_W, 144.f, 1); activeAdminItem = 8; }
			else if (inBounds(9)) {
				float lx = SB_W + 14.f, ly = 126.f, lw = W - lx - 14.f, lh = H2 - ly - 56.f;
				listView.init(lx, ly, lw, lh, fontReg, 13); populateSecurityLog();
				btnBack = makeBtn(SB_W + 14.f, H2 - 52.f, 120.f, 38.f, "Back", C::PANEL); activeAdminItem = 9;
			}
			else if (inBounds(10)) {
				float lx = SB_W + 14.f, ly = 126.f, lw = W - lx - 14.f, lh = H2 - ly - 56.f;
				listView.init(lx, ly, lw, lh, fontReg, 13); populateDailyReport();
				btnBack = makeBtn(SB_W + 14.f, H2 - 52.f, 120.f, 38.f, "Back", C::PANEL); activeAdminItem = 10;
			}
			else if (inBounds(11)) { isAdmin = false; activeAdminItem = -1; screen = Screen::ROLE_SELECT; setupRoleSelect(); }
			return;
		}

		// - ADM_ADD_DOC -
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

		// - ADM_REM_DOC -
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

		// - ADM_ADD_PAT -
		if (screen == Screen::ADM_ADD_PAT) {
			if (btnBack.wasClicked(mouse, ev)) { screen = Screen::ADMIN_MENU; return; }
			if (btn1.wasClicked(mouse, ev)) {
				const char* name = input1.getText();
				const char* ageG = input2.getText();
				const char* cont = input3.getText();
				const char* pass = input4.getText();
				const char* balS = input5.getText();
				if (!name[0] || !ageG[0] || !cont[0] || !pass[0] || !balS[0]) {
					msgBox.show("Error", "Fill all fields.", C::WARN, 2.f); return;
				}
				int  age = CharToInt(ageG);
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

		// - ADM_REM_PAT -
		if (screen == Screen::ADM_REM_PAT) {
			if (btnBack.wasClicked(mouse, ev)) { screen = Screen::ADMIN_MENU; return; }
			if (btn1.wasClicked(mouse, ev)) {
				int pid2 = CharToInt(input1.getText());
				Patient* p = patients.findById(pid2);
				if (!p) { msgBox.show("Error", "Patient not found.", C::WARN, 2.f); return; }
				for (int i = 0; i < appointments.getCount(); i++)
					if (appointments.get(i)->getPatientId() == pid2 &&
						appointments.get(i)->getStatus() == PENDING) {
						msgBox.show("Error", "Cannot remove patient with pending appointments.", C::WARN, 3.f); return;
					}
				for (int i = 0; i < bills.getCount(); i++)
					if (bills.get(i)->getPatientId() == pid2 &&
						bills.get(i)->getStatus() == UNPAID) {
						msgBox.show("Error", "Cannot remove patient with unpaid bills.", C::WARN, 3.f); return;
					}
				patients.deleteById(pid2);
				FileHandler::savePatients(patients);
				for (int i = appointments.getCount() - 1; i >= 0; i--)
					if (appointments.get(i)->getPatientId() == pid2) appointments.deleteAt(i);
				FileHandler::saveAppointments(appointments);
				for (int i = bills.getCount() - 1; i >= 0; i--)
					if (bills.get(i)->getPatientId() == pid2) bills.deleteAt(i);
				FileHandler::saveBills(bills);
				for (int i = prescriptions.getCount() - 1; i >= 0; i--)
					if (prescriptions.get(i)->getPatientId() == pid2) prescriptions.deleteAt(i);
				FileHandler::savePrescriptions(prescriptions);
				msgBox.show("Done", "Patient removed successfully.", C::SUCCESS, 2.f);
				screen = Screen::ADMIN_MENU;
			}
			return;
		}

		// - ADM_DISCHARGE -
		if (screen == Screen::ADM_DISCHARGE) {
			if (btnBack.wasClicked(mouse, ev)) { screen = Screen::ADMIN_MENU; return; }
			if (btn1.wasClicked(mouse, ev)) {
				int pid2 = CharToInt(input1.getText());
				Patient* p = patients.findById(pid2);
				if (!p) { msgBox.show("Error", "Patient not found.", C::WARN, 2.f); return; }
				for (int i = 0; i < bills.getCount(); i++)
					if (bills.get(i)->getPatientId() == pid2 && bills.get(i)->getStatus() == UNPAID) {
						msgBox.show("Error", "Cannot discharge patient with unpaid bills.", C::WARN, 3.f); return;
					}
				for (int i = 0; i < appointments.getCount(); i++)
					if (appointments.get(i)->getPatientId() == pid2 &&
						appointments.get(i)->getStatus() == PENDING) {
						msgBox.show("Error", "Cannot discharge patient with pending appointments.", C::WARN, 3.f); return;
					}
				FileHandler::AddDischargedPatient(p->getId(), p->getName(), p->getAge(),
					p->getGender(), p->getContact(), "", p->getBalance());
				patients.deleteById(pid2);
				FileHandler::savePatients(patients);
				for (int i = appointments.getCount() - 1; i >= 0; i--)
					if (appointments.get(i)->getPatientId() == pid2) appointments.deleteAt(i);
				FileHandler::saveAppointments(appointments);
				for (int i = bills.getCount() - 1; i >= 0; i--)
					if (bills.get(i)->getPatientId() == pid2) bills.deleteAt(i);
				FileHandler::saveBills(bills);
				for (int i = prescriptions.getCount() - 1; i >= 0; i--)
					if (prescriptions.get(i)->getPatientId() == pid2) prescriptions.deleteAt(i);
				FileHandler::savePrescriptions(prescriptions);
				msgBox.show("Done", "Patient discharged and archived successfully.", C::SUCCESS, 3.f);
				screen = Screen::ADMIN_MENU;
			}
			return;
		}
	}


	//  Draw frame ? routes to the right screen

	void drawFrame() {
		sf::Vector2i mi = sf::Mouse::getPosition(window);
		sf::Vector2f mouse = { (float)mi.x, (float)mi.y };

		switch (screen) {
		case Screen::SPLASH:         drawSplash(); break;
		case Screen::ROLE_SELECT:    drawRoleSelect(mouse); break;
		case Screen::PATIENT_LOGIN:  drawLogin("Patient", C::BTN_PAT, patFail, patLocked, mouse); break;
		case Screen::DOCTOR_LOGIN:   drawLogin("Doctor", C::BTN_DOC, docFail, docLocked, mouse); break;
		case Screen::ADMIN_LOGIN:    drawLogin("Admin", C::BTN_ADM, admFail, admLocked, mouse); break;
		case Screen::PATIENT_MENU:   drawPatientMenu(mouse); break;
		case Screen::DOCTOR_MENU:    drawDoctorMenu(mouse);  break;
		case Screen::ADMIN_MENU:     drawAdminMenu(mouse);   break;

		case Screen::PAT_BOOK: {
			drawBackground();
			drawHeader("MediCore HMS", "Book Appointment");
			drawSectionTitle("Book Appointment", 90.f);
			float cx = (float)window.getSize().x / 2.f;
			float top = 160.f, gap2 = 64.f;
			const char* labs[] = { "Specialization", "Doctor ID", "Date (DD-MM-YYYY)", "Time Slot (09:00-16:00)" };
			UITextInput* inps[] = { &input1, &input2, &input3, &input4 };
			for (int i = 0; i < 4; i++) {
				drawLabel(labs[i], cx - 200.f, top + i * gap2 + 4.f, 13, C::SUBTEXT);
				inps[i]->draw(window);
			}
			float listY = top + 4 * gap2 + 4.f;
			float btnY = listY + 12.f;

			if (getLength(input1.getText()) >= 3) {
				int matched = 0;
				for (int i = 0; i < doctors.getCount(); i++) {
					char dl[51]; toLowerStr(dl, doctors.get(i)->getSpecialization());
					char sl[51]; toLowerStr(sl, input1.getText());
					if (strEqual(dl, sl)) matched++;
				}
				int shown_max = matched < 4 ? matched : 4;
				float cardH = 22.f + shown_max * 22.f + 8.f;

				auto cardShadow = makeRect(cx - 202.f, listY + 3.f, 408.f, cardH, { 0,0,0,55 });
				window.draw(cardShadow);
				auto card = makeRect(cx - 204.f, listY, 408.f, cardH, C::CARD, 1.f, C::INPUTBDR);
				window.draw(card);
				auto cardTop = makeRect(cx - 204.f, listY, 408.f, 3.f, C::ACCENT);
				window.draw(cardTop);
				drawLabel("Matching doctors:", cx - 196.f, listY + 5.f, 12, C::ACCENT);

				int shown = 0;
				for (int i = 0; i < doctors.getCount() && shown < 4; i++) {
					Doctor* d = doctors.get(i);
					char dl[51]; toLowerStr(dl, d->getSpecialization());
					char sl[51]; toLowerStr(sl, input1.getText());
					if (strEqual(dl, sl)) {
						char line[120];
						snprintf(line, 120, "ID:%-4d  %-22s  Fee: PKR %.0f",
							d->getId(), d->getName(), d->getFee());
						auto row = makeRect(cx - 204.f, listY + 22.f + shown * 22.f, 408.f, 22.f,
							shown % 2 == 0 ? C::ROWEVEN : C::ROWODD);
						window.draw(row);
						drawLabel(line, cx - 196.f, listY + 24.f + shown * 22.f, 12, C::TEXT);
						shown++;
					}
				}
				btnY = listY + cardH + 12.f;
			}

			{
				sf::Color n = C::BTN_DOC;
				sf::Color hv = { static_cast<uint8_t>(std::min(255,n.r + 35)),
								 static_cast<uint8_t>(std::min(255,n.g + 35)),
								 static_cast<uint8_t>(std::min(255,n.b + 35)), 255 };
				sf::Color pr = { static_cast<uint8_t>(n.r > 35 ? n.r - 35 : 0),
								 static_cast<uint8_t>(n.g > 35 ? n.g - 35 : 0),
								 static_cast<uint8_t>(n.b > 35 ? n.b - 35 : 0), 255 };
				btn1.init(cx - 200.f, btnY, 190.f, 46.f, "Submit", fontBold, 15, n, hv, pr);
				sf::Color pn = C::PANEL;
				sf::Color phv = { static_cast<uint8_t>(std::min(255,pn.r + 35)),
								  static_cast<uint8_t>(std::min(255,pn.g + 35)),
								  static_cast<uint8_t>(std::min(255,pn.b + 35)), 255 };
				sf::Color ppr = { static_cast<uint8_t>(pn.r > 35 ? pn.r - 35 : 0),
								  static_cast<uint8_t>(pn.g > 35 ? pn.g - 35 : 0),
								  static_cast<uint8_t>(pn.b > 35 ? pn.b - 35 : 0), 255 };
				btnBack.init(cx + 10.f, btnY, 190.f, 46.f, "Back", fontBold, 15, pn, phv, ppr);
			}
			btn1.update(mouse, false);    btn1.draw(window);
			btnBack.update(mouse, false); btnBack.draw(window);
			break;
		}

		case Screen::PAT_CANCEL:       drawForm("Cancel Appointment", "Appointment ID to cancel", "", "", "", mouse); break;
		case Screen::PAT_VIEW_APPT:    drawListScreen("My Appointments", mouse); break;
		case Screen::PAT_RECORDS:      drawListScreen("Medical Records", mouse); break;
		case Screen::PAT_BILLS:        drawListScreen("My Bills", mouse); break;
		case Screen::PAT_PAY:          drawForm("Pay Bill", "Bill ID to pay", "", "", "", mouse); break;
		case Screen::PAT_TOPUP:        drawForm("Top Up Balance", "Amount to add (PKR)", "", "", "", mouse); break;
		case Screen::DOC_TODAY:        drawListScreen("Today's Appointments / History", mouse); break;
		case Screen::DOC_MARK_COMPLETE: drawForm("Mark Appointment Complete", "Appointment ID", "", "", "", mouse); break;
		case Screen::DOC_MARK_NOSHOW:  drawForm("Mark Appointment No-Show", "Appointment ID", "", "", "", mouse); break;

		case Screen::DOC_PRESCRIPTION: {
			drawBackground();
			drawHeader("MediCore HMS", "Write Prescription");
			drawSectionTitle("Write Prescription", 90.f);
			float cx = (float)window.getSize().x / 2.f;
			float top = 160.f, gap2 = 74.f;
			const char* labs[] = { "Appointment ID", "Medicines (e.g. Paracetamol 500mg;Amox 250mg)", "Notes (max 300 chars)" };
			UITextInput* inps[] = { &input1, &input2, &input3 };
			int fieldCount = 3;
			float cardH = 30.f + fieldCount * gap2 + 80.f;
			drawCard(cx - 225.f, 140.f, 450.f, cardH);
			for (int i = 0; i < 3; i++) {
				drawLabel(labs[i], cx - 205.f, top + i * gap2 + 4.f, 13, C::SUBTEXT);
				inps[i]->draw(window);
			}
			btn1.update(mouse, false);    btn1.draw(window);
			btnBack.update(mouse, false); btnBack.draw(window);
			break;
		}

		case Screen::DOC_HISTORY:      drawForm("Patient Medical History", "Patient ID", "", "", "", mouse); break;
		case Screen::ADM_VIEW_PAT:     drawListScreen("All Patients", mouse); break;
		case Screen::ADM_VIEW_DOC:     drawListScreen("All Doctors", mouse); break;
		case Screen::ADM_VIEW_APPT:    drawListScreen("All Appointments", mouse); break;
		case Screen::ADM_UNPAID:       drawListScreen("Unpaid Bills", mouse); break;
		case Screen::ADM_SECLOG:       drawListScreen("Security Log", mouse); break;
		case Screen::ADM_REPORT:       drawListScreen("Daily Report", mouse); break;

		case Screen::ADM_ADD_DOC: {
			drawBackground();
			drawHeader("MediCore HMS", "Add Doctor");
			drawSectionTitle("Add Doctor", 90.f);
			float cx = (float)window.getSize().x / 2.f;
			float top = 160.f, gap2 = 70.f;
			const char* labs[] = { "Name", "Specialization", "Contact (11 digits)", "Password (min 6)", "Consultation Fee (PKR)" };
			UITextInput* inps[] = { &input1, &input2, &input3, &input4, &input5 };
			int fieldCount = 5;
			float cardH = 30.f + fieldCount * gap2 + 80.f;
			drawCard(cx - 225.f, 140.f, 450.f, cardH);
			for (int i = 0; i < 5; i++) {
				drawLabel(labs[i], cx - 205.f, top + i * gap2 + 4.f, 13, C::SUBTEXT);
				inps[i]->draw(window);
			}
			btn1.update(mouse, false);    btn1.draw(window);
			btnBack.update(mouse, false); btnBack.draw(window);
			break;
		}

		case Screen::ADM_REM_DOC:  drawForm("Remove Doctor", "Doctor ID to remove", "", "", "", mouse); break;

		case Screen::ADM_ADD_PAT: {
			drawBackground();
			drawHeader("MediCore HMS", "Add Patient");
			drawSectionTitle("Add Patient", 90.f);
			float cx = (float)window.getSize().x / 2.f;
			float top = 160.f, gap2 = 70.f;
			const char* labs[] = { "Name", "Age & Gender (e.g. 28 M)", "Contact (11 digits)", "Password (min 6)", "Initial Balance (PKR)" };
			UITextInput* inps[] = { &input1, &input2, &input3, &input4, &input5 };
			int fieldCount = 5;
			float cardH = 30.f + fieldCount * gap2 + 80.f;
			drawCard(cx - 225.f, 140.f, 450.f, cardH);
			for (int i = 0; i < 5; i++) {
				drawLabel(labs[i], cx - 205.f, top + i * gap2 + 4.f, 13, C::SUBTEXT);
				inps[i]->draw(window);
			}
			btn1.update(mouse, false);    btn1.draw(window);
			btnBack.update(mouse, false); btnBack.draw(window);
			break;
		}

		case Screen::ADM_REM_PAT:  drawForm("Remove Patient", "Patient ID to remove", "", "", "", mouse); break;
		case Screen::ADM_DISCHARGE: drawForm("Discharge Patient", "Patient ID to discharge", "", "", "", mouse); break;
		default: break;
		}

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

		if (!fontBold.openFromFile("Special-bold.otf"))
			fontBold.openFromFile("C:/Windows/Fonts/arialbd.ttf");
		if (!fontReg.openFromFile("Special.otf"))
			fontReg.openFromFile("C:/Windows/Fonts/arial.ttf");

		listView.init(32.f, 132.f, 936.f, 512.f, fontReg, 13);

		loadAndPlayMusic(0);

		setupRoleSelect();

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
int main() {
	Application app;
	app.run();
	return 0;
}