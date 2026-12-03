#include "samp/main.h"
#include "samp/GUI/gui.h"
#include "samp/GUI/widgets/SettingsUI.h"
#include "samp/Settings/Settings.h"
#include "samp/Multiplayer/Multiplayer.h"
#include "gta-reversed/game_sa/Mobile/MobileMenu/MobileMenu.h"
#include "samp/Network/Network.h"
#include "samp/performance/CFPSFix.h"
#include "gta-reversed/game_sa/Timer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

extern CSettings* pSettings;
extern CGame* pGame;
extern CNetGame* pNetGame;
extern UI* pUI;
extern uintptr_t g_libGTASA;

namespace {
	constexpr const char* kTabNames[SettingsUI::TAB_COUNT] = {
		"กราฟิก & FPS",
		"HUD & การเล่น",
		"เสียง & ไมค์",
		"Custom / อื่นๆ"
	};

	const char* FormatFloatValue(float v, float step, const std::string& unit, char* buf, size_t bufSz)
	{
		if (step >= 1.0f) {
			snprintf(buf, bufSz, "%.0f%s", v, unit.c_str());
		} else {
			snprintf(buf, bufSz, "%.1f%s", v, unit.c_str());
		}
		return buf;
	}
}

SettingsUI::SettingsUI()
{
	setVisible(false);
	buildDefaultItems();
}

void SettingsUI::RegisterCustomItem(SettingItem item)
{
	m_items.push_back(std::move(item));
}

void SettingsUI::ApplyLiveAudio()
{
	if (!pSettings || !g_libGTASA) return;
	const uintptr_t audioEngine = g_libGTASA + 0x8DF920;
	const int8_t sfxVol = static_cast<int8_t>(std::clamp(pSettings->Get().iSFXVolume, 0, 64));
	const int8_t musicVol = static_cast<int8_t>(std::clamp(pSettings->Get().iMusicVolume, 0, 64));
	((void(*)(uintptr_t, int8_t))(g_libGTASA + 0x3A976C))(audioEngine, sfxVol);
	((void(*)(uintptr_t, int8_t))(g_libGTASA + 0x3A9738))(audioEngine, musicVol);
}

void SettingsUI::ApplyAllLiveSettings()
{
	if (!pSettings) return;
	CFPSFix::Instance().SetTargetFPS(static_cast<uint8_t>(std::clamp(pSettings->Get().iFPSCount, 30, 120)));
	ApplyLiveAudio();
	if (pUI && pUI->voicebutton()) {
		pUI->voicebutton()->setVisible(pSettings->Get().bVoiceChatEnable);
	}
}

void SettingsUI::buildDefaultItems()
{
	m_items.clear();

	// --- TAB 0: Graphics & FPS ---
	{
		SettingItem item;
		item.tab = TAB_GRAPHICS;
		item.id = "fps_limit";
		item.title = "จำกัดเฟรมเรต (FPS Limit)";
		item.subtitle = "ปรับเพดาน FPS ให้เหมาะกับจอ (60Hz / 90Hz / 120Hz)";
		item.kind = ItemKind::CHOICE;
		item.choices = { "30", "60", "90", "120" };
		item.getInt = []() -> int {
			if (!pSettings) return 1;
			int f = pSettings->Get().iFPSCount;
			if (f <= 30) return 0;
			if (f <= 60) return 1;
			if (f <= 90) return 2;
			return 3;
		};
		item.setInt = [](int idx) {
			if (!pSettings) return;
			static const int kVals[4] = { 30, 60, 90, 120 };
			int clamped = std::clamp(idx, 0, 3);
			pSettings->GetWrite().iFPSCount = kVals[clamped];
			CFPSFix::Instance().SetTargetFPS(static_cast<uint8_t>(kVals[clamped]));
		};
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_GRAPHICS;
		item.id = "fps_counter";
		item.title = "แสดงตัวนับ FPS";
		item.subtitle = "โชว์ค่า FPS มุมซ้ายของหน้าจอแบบเรียลไทม์";
		item.kind = ItemKind::TOGGLE;
		item.getBool = []() { return pSettings && pSettings->Get().iFPSCounter; };
		item.setBool = [](bool v) { if (pSettings) pSettings->GetWrite().iFPSCounter = v; };
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_GRAPHICS;
		item.id = "draw_distance";
		item.title = "ระยะมองไกล (Draw Distance)";
		item.subtitle = "ลดระยะลงช่วยให้ลื่นขึ้น เพิ่มระยะเพื่อเห็นตึกไกลขึ้น";
		item.kind = ItemKind::SLIDER_FLOAT;
		item.minVal = 400.0f;
		item.maxVal = 1400.0f;
		item.step = 50.0f;
		item.unit = "m";
		item.getFloat = []() { return pSettings ? pSettings->Get().fDrawDistance : 1250.0f; };
		item.setFloat = [](float v) { if (pSettings) pSettings->GetWrite().fDrawDistance = std::clamp(v, 400.0f, 1400.0f); };
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_GRAPHICS;
		item.id = "skybox";
		item.title = "ท้องฟ้า 3 มิติ (SkyBox)";
		item.subtitle = "เปิด-ปิดเอฟเฟกต์ SkyBox ท้องฟ้า";
		item.kind = ItemKind::TOGGLE;
		item.getBool = []() { return pSettings && pSettings->Get().iSkyBox; };
		item.setBool = [](bool v) { if (pSettings) pSettings->GetWrite().iSkyBox = v; };
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_GRAPHICS;
		item.id = "snow";
		item.title = "เอฟเฟกต์หิมะ (Snow)";
		item.subtitle = "เปิด-ปิดเอฟเฟกต์หิมะตกในแผนที่";
		item.kind = ItemKind::TOGGLE;
		item.getBool = []() { return pSettings && pSettings->Get().iSnow; };
		item.setBool = [](bool v) { if (pSettings) pSettings->GetWrite().iSnow = v; };
		m_items.push_back(std::move(item));
	}

	// --- TAB 1: HUD & Gameplay ---
	{
		SettingItem item;
		item.tab = TAB_GAMEPLAY;
		item.id = "firstperson";
		item.title = "มุมมองบุคคลที่ 1 (First Person)";
		item.subtitle = "อนุญาตให้สลับมุมมองกล้องบุคคลที่ 1";
		item.kind = ItemKind::TOGGLE;
		item.getBool = []() { return pSettings && pSettings->Get().iFirstPerson; };
		item.setBool = [](bool v) { if (pSettings) pSettings->GetWrite().iFirstPerson = v; };
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_GAMEPLAY;
		item.id = "hp_armour_text";
		item.title = "แสดงตัวเลข HP / เกราะ";
		item.subtitle = "โชว์ค่าตัวเลขพลังชีวิตและเกราะบนแถบสถานะ";
		item.kind = ItemKind::TOGGLE;
		item.getBool = []() { return pSettings && pSettings->Get().iHPArmourText; };
		item.setBool = [](bool v) { if (pSettings) pSettings->GetWrite().iHPArmourText = v; };
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_GAMEPLAY;
		item.id = "pc_money";
		item.title = "แสดงเงินสไตล์ PC";
		item.subtitle = "ปรับรูปแบบแสดงผลตัวเลขเงินแบบ PC";
		item.kind = ItemKind::TOGGLE;
		item.getBool = []() { return pSettings && pSettings->Get().iPCMoney; };
		item.setBool = [](bool v) { if (pSettings) pSettings->GetWrite().iPCMoney = v; };
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_GAMEPLAY;
		item.id = "radar_rect";
		item.title = "เรดาร์ทรงสี่เหลี่ยม";
		item.subtitle = "ใช้กรอบมินิแมพทรงสี่เหลี่ยม (มีผลหลังรีสตาร์ท)";
		item.kind = ItemKind::TOGGLE;
		item.getBool = []() { return pSettings && pSettings->Get().iRadarRect; };
		item.setBool = [](bool v) { if (pSettings) pSettings->GetWrite().iRadarRect = v; };
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_GAMEPLAY;
		item.id = "outfit_guns";
		item.title = "แสดงอาวุธติดตัว (Outfit Guns)";
		item.subtitle = "โชว์ปืนสะพายบนตัวละคร";
		item.kind = ItemKind::TOGGLE;
		item.getBool = []() { return pSettings && pSettings->Get().iOutfitGuns; };
		item.setBool = [](bool v) { if (pSettings) pSettings->GetWrite().iOutfitGuns = v; };
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_GAMEPLAY;
		item.id = "android_kbd";
		item.title = "ใช้คีย์บอร์ดระบบ Android";
		item.subtitle = "สลับใช้คีย์บอร์ดมือถือแทนคีย์บอร์ดเกม";
		item.kind = ItemKind::TOGGLE;
		item.getBool = []() { return pSettings && pSettings->Get().iAndroidKeyboard; };
		item.setBool = [](bool v) { if (pSettings) pSettings->GetWrite().iAndroidKeyboard = v; };
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_GAMEPLAY;
		item.id = "auto_aim";
		item.title = "ช่วยเล็ง (Auto Aim)";
		item.subtitle = "เปิด-ปิดระบบล็อกเป้าของเกม (มีผลทันทีถ้าเซิร์ฟเวอร์อนุญาต)";
		item.kind = ItemKind::TOGGLE;
		item.getBool = []() { return pSettings && pSettings->Get().bAutoAim; };
		item.setBool = [](bool v) { if (pSettings) pSettings->GetWrite().bAutoAim = v; };
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_GAMEPLAY;
		item.id = "chat_lines";
		item.title = "จำนวนบรรทัดแชท";
		item.subtitle = "กำหนดจำนวนบรรทัดข้อความแชทที่แสดง";
		item.kind = ItemKind::SLIDER_INT;
		item.minVal = 4.0f;
		item.maxVal = 15.0f;
		item.step = 1.0f;
		item.getInt = []() { return pSettings ? pSettings->Get().iChatMaxMessages : 6; };
		item.setInt = [](int v) {
			if (!pSettings) return;
			pSettings->GetWrite().iChatMaxMessages = std::clamp(v, 4, 15);
		};
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_GAMEPLAY;
		item.id = "font_size";
		item.title = "ขนาดฟอนต์แชท / UI";
		item.subtitle = "บันทึกแล้วมีผลเต็มที่เมื่อเข้าเกมใหม่";
		item.kind = ItemKind::SLIDER_FLOAT;
		item.minVal = 18.0f;
		item.maxVal = 44.0f;
		item.step = 1.0f;
		item.unit = "px";
		item.getFloat = []() { return pSettings ? pSettings->Get().fFontSize : 30.0f; };
		item.setFloat = [](float v) { if (pSettings) pSettings->GetWrite().fFontSize = std::clamp(v, 18.0f, 44.0f); };
		m_items.push_back(std::move(item));
	}

	// --- TAB 2: Audio & Mic ---
	{
		SettingItem item;
		item.tab = TAB_AUDIO;
		item.id = "sfx_vol";
		item.title = "ความดังเสียงเอฟเฟกต์ (SFX)";
		item.subtitle = "ปรับเสียงปืน เสียงรถ และเสียงในเกมทันที";
		item.kind = ItemKind::SLIDER_INT;
		item.minVal = 0.0f;
		item.maxVal = 64.0f;
		item.step = 2.0f;
		item.getInt = []() { return pSettings ? pSettings->Get().iSFXVolume : 64; };
		item.setInt = [](int v) {
			if (!pSettings) return;
			pSettings->GetWrite().iSFXVolume = std::clamp(v, 0, 64);
			ApplyLiveAudio();
		};
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_AUDIO;
		item.id = "music_vol";
		item.title = "ความดังเสียงเพลง / วิทยุ (Music)";
		item.subtitle = "ปรับระดับเสียงเพลงและวิทยุในเกมทันที";
		item.kind = ItemKind::SLIDER_INT;
		item.minVal = 0.0f;
		item.maxVal = 64.0f;
		item.step = 2.0f;
		item.getInt = []() { return pSettings ? pSettings->Get().iMusicVolume : 64; };
		item.setInt = [](int v) {
			if (!pSettings) return;
			pSettings->GetWrite().iMusicVolume = std::clamp(v, 0, 64);
			ApplyLiveAudio();
		};
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_AUDIO;
		item.id = "voice_enable";
		item.title = "เปิดใช้งานไมโครโฟน (Voice Chat)";
		item.subtitle = "แสดง/ซ่อนปุ่มไมโครโฟนพูดคุยในเกม";
		item.kind = ItemKind::TOGGLE;
		item.getBool = []() { return pSettings && pSettings->Get().bVoiceChatEnable; };
		item.setBool = [](bool v) {
			if (!pSettings) return;
			pSettings->GetWrite().bVoiceChatEnable = v;
			if (pUI && pUI->voicebutton()) {
				pUI->voicebutton()->setVisible(v);
			}
		};
		m_items.push_back(std::move(item));
	}

	// --- TAB 3: Custom / Future ---
	{
		SettingItem item;
		item.tab = TAB_CUSTOM;
		item.id = "custom_fov";
		item.title = "มุมมองกล้อง (Custom FOV)";
		item.subtitle = "ขยายหรือซูมมุมกล้อง (ค่ามาตรฐาน 70)";
		item.kind = ItemKind::SLIDER_FLOAT;
		item.minVal = 55.0f;
		item.maxVal = 100.0f;
		item.step = 1.0f;
		item.getFloat = []() { return pSettings ? pSettings->Get().fCustomFOV : 70.0f; };
		item.setFloat = [](float v) { if (pSettings) pSettings->GetWrite().fCustomFOV = std::clamp(v, 55.0f, 100.0f); };
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_CUSTOM;
		item.id = "enable_particles";
		item.title = "เอฟเฟกต์ควัน / Particle";
		item.subtitle = "เปิดไว้เสมอสำหรับเอฟเฟกต์อนิเมะ (ปิดได้ถ้าต้องการลื่นสุด)";
		item.kind = ItemKind::TOGGLE;
		item.getBool = []() { return !pSettings || pSettings->Get().bEnableParticles; };
		item.setBool = [](bool v) { if (pSettings) pSettings->GetWrite().bEnableParticles = v; };
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_CUSTOM;
		item.id = "show_mem_debug";
		item.title = "แสดงสถานะ RAM / Streaming";
		item.subtitle = "โชว์ข้อมูลการใช้หน่วยความจำและ Streaming บนหน้าจอ";
		item.kind = ItemKind::TOGGLE;
		item.getBool = []() { return pSettings && pSettings->Get().bShowMemDebug; };
		item.setBool = [](bool v) { if (pSettings) pSettings->GetWrite().bShowMemDebug = v; };
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_CUSTOM;
		item.id = "reset_defaults";
		item.title = "รีเซ็ตค่าตั้งค่าเป็นค่าเริ่มต้น";
		item.subtitle = "คืนค่ากราฟิก เสียง และ HUD กลับเป็นค่ามาตรฐาน";
		item.kind = ItemKind::ACTION;
		item.onAction = [this]() {
			if (!pSettings) return;
			pSettings->ResetVisualGameplayDefaults();
			ApplyAllLiveSettings();
			showStatusToast("คืนค่ามาตรฐานแล้ว (กด 'บันทึก' เพื่อจำถาวร)");
		};
		m_items.push_back(std::move(item));
	}
	{
		SettingItem item;
		item.tab = TAB_CUSTOM;
		item.id = "quit_game";
		item.title = "ออกจากเกม (Quit Game)";
		item.subtitle = "ตัดการเชื่อมต่อและปิดแอปอย่างปลอดภัย";
		item.kind = ItemKind::ACTION;
		item.onAction = [this]() {
			Hide();
			if (pNetGame) {
				pNetGame->SendChatCommand("/quit");
			}
			if (pGame) {
				pGame->bIsGameExiting = true;
			}
		};
		m_items.push_back(std::move(item));
	}
}

std::vector<size_t> SettingsUI::getItemsForTab(TabId tab) const
{
	std::vector<size_t> result;
	for (size_t i = 0; i < m_items.size(); ++i) {
		if (m_items[i].tab == tab) {
			result.push_back(i);
		}
	}
	return result;
}

void SettingsUI::Show()
{
	m_scrollY = 0.0f;
	m_touchActive = false;
	m_draggingScroll = false;
	m_draggingSliderItem = -1;
	setVisible(true);
}

void SettingsUI::Hide()
{
	m_touchActive = false;
	m_draggingScroll = false;
	m_draggingSliderItem = -1;
	setVisible(false);
}

void SettingsUI::Toggle()
{
	if (visible()) Hide();
	else Show();
}

void SettingsUI::showStatusToast(const std::string& msg)
{
	m_statusToast = msg;
	m_statusToastEndTick = CTimer::m_snTimeInMillisecondsNonClipped + 2500u;
}

void SettingsUI::performLayout()
{
	// Layout is computed dynamically relative to display size during draw().
}

void SettingsUI::setSliderFromX(const SettingItem& item, const HitRect& trackRect, float touchX)
{
	float width = std::max(1.0f, trackRect.max.x - trackRect.min.x);
	float t = std::clamp((touchX - trackRect.min.x) / width, 0.0f, 1.0f);
	float raw = item.minVal + t * (item.maxVal - item.minVal);
	if (item.step > 0.0f) {
		raw = std::round(raw / item.step) * item.step;
	}
	raw = std::clamp(raw, item.minVal, item.maxVal);

	if (item.kind == ItemKind::SLIDER_INT && item.setInt) {
		item.setInt(static_cast<int>(std::round(raw)));
	} else if (item.kind == ItemKind::SLIDER_FLOAT && item.setFloat) {
		item.setFloat(raw);
	}
}

void SettingsUI::draw(ImGuiRenderer* renderer)
{
	if (!visible() || !renderer || !pUI) return;

	const ImVec2 disp = pUI->size();
	const float W = disp.x;
	const float H = disp.y;
	if (W <= 10.0f || H <= 10.0f) return;

	const float u = std::min(W / 1280.0f, H / 720.0f);

	// Fullscreen translucent backdrop
	renderer->drawRect(ImVec2(0.0f, 0.0f), ImVec2(W, H), ImColor(4, 7, 18, 155), true);

	// Centered Cryzen translucent glass panel
	const float panelW = std::min(W * 0.86f, 940.0f * u);
	const float panelH = std::min(H * 0.86f, 590.0f * u);
	const ImVec2 pMin((W - panelW) * 0.5f, (H - panelH) * 0.5f);
	const ImVec2 pMax(pMin.x + panelW, pMin.y + panelH);
	m_panelRect = { pMin, pMax };

	renderer->drawRect(pMin, pMax, ImColor(12, 16, 38, 232), true, 14.0f * u);
	renderer->drawRect(pMin, pMax, ImColor(139, 92, 246, 130), false, 14.0f * u, 1.5f * u);

	// Header bar
	const float headerH = 62.0f * u;
	const ImVec2 hdrMax(pMax.x, pMin.y + headerH);
	renderer->drawRect(pMin, hdrMax, ImColor(18, 24, 54, 238), true, 14.0f * u);
	renderer->drawLine(ImVec2(pMin.x + 12.0f * u, hdrMax.y), ImVec2(pMax.x - 12.0f * u, hdrMax.y),
		ImColor(0, 212, 255, 110), 1.2f * u);

	const float titleFont = std::max(15.0f, UISettings::fontSize() * 0.68f);
	const float subFont = std::max(11.0f, UISettings::fontSize() * 0.42f);
	renderer->drawText(ImVec2(pMin.x + 20.0f * u, pMin.y + 12.0f * u),
		ImColor(242, 246, 255, 255), "CRYZEN SETTINGS", false, titleFont);
	renderer->drawText(ImVec2(pMin.x + 20.0f * u, pMin.y + 37.0f * u),
		ImColor(148, 163, 184, 235), "ตั้งค่ากราฟิก ระบบ และส่วนเสริมแบบเรียลไทม์", false, subFont);

	// Header action buttons (Close, Save, Map)
	const float btnH = 34.0f * u;
	const float btnY = pMin.y + (headerH - btnH) * 0.5f;
	const float btnFont = std::max(12.0f, UISettings::fontSize() * 0.48f);

	const float closeW = 36.0f * u;
	m_closeBtnRect = { ImVec2(pMax.x - 16.0f * u - closeW, btnY), ImVec2(pMax.x - 16.0f * u, btnY + btnH) };
	renderer->drawRect(m_closeBtnRect.min, m_closeBtnRect.max, ImColor(220, 53, 69, 200), true, 8.0f * u);
	{
		ImVec2 tsz = renderer->calculateTextSize("X", btnFont);
		renderer->drawText(ImVec2(m_closeBtnRect.min.x + (closeW - tsz.x) * 0.5f, btnY + (btnH - tsz.y) * 0.5f),
			ImColor(255, 255, 255, 255), "X", false, btnFont);
	}

	const float saveW = 92.0f * u;
	m_saveBtnRect = { ImVec2(m_closeBtnRect.min.x - 10.0f * u - saveW, btnY), ImVec2(m_closeBtnRect.min.x - 10.0f * u, btnY + btnH) };
	renderer->drawRect(m_saveBtnRect.min, m_saveBtnRect.max, ImColor(0, 180, 216, 220), true, 8.0f * u);
	renderer->drawRect(m_saveBtnRect.min, m_saveBtnRect.max, ImColor(0, 229, 255, 240), false, 8.0f * u, 1.0f);
	{
		ImVec2 tsz = renderer->calculateTextSize("บันทึก", btnFont);
		renderer->drawText(ImVec2(m_saveBtnRect.min.x + (saveW - tsz.x) * 0.5f, btnY + (btnH - tsz.y) * 0.5f),
			ImColor(255, 255, 255, 255), "บันทึก", false, btnFont);
	}

	const float mapW = 112.0f * u;
	m_mapBtnRect = { ImVec2(m_saveBtnRect.min.x - 10.0f * u - mapW, btnY), ImVec2(m_saveBtnRect.min.x - 10.0f * u, btnY + btnH) };
	renderer->drawRect(m_mapBtnRect.min, m_mapBtnRect.max, ImColor(46, 36, 92, 220), true, 8.0f * u);
	renderer->drawRect(m_mapBtnRect.min, m_mapBtnRect.max, ImColor(167, 139, 250, 200), false, 8.0f * u, 1.0f);
	{
		ImVec2 tsz = renderer->calculateTextSize("แผนที่ (Map)", btnFont);
		renderer->drawText(ImVec2(m_mapBtnRect.min.x + (mapW - tsz.x) * 0.5f, btnY + (btnH - tsz.y) * 0.5f),
			ImColor(240, 244, 255, 255), "แผนที่ (Map)", false, btnFont);
	}

	// Category tab bar
	const float tabBarTop = hdrMax.y + 10.0f * u;
	const float tabBarH = 38.0f * u;
	const float tabPadX = 16.0f * u;
	const float tabGap = 10.0f * u;
	const float tabAreaW = panelW - tabPadX * 2.0f;
	const float tabW = (tabAreaW - tabGap * (TAB_COUNT - 1)) / TAB_COUNT;
	const float tabFont = std::max(12.0f, UISettings::fontSize() * 0.48f);

	for (int t = 0; t < TAB_COUNT; ++t) {
		float tx0 = pMin.x + tabPadX + t * (tabW + tabGap);
		HitRect tr{ ImVec2(tx0, tabBarTop), ImVec2(tx0 + tabW, tabBarTop + tabBarH) };
		m_tabRects[t] = tr;

		bool active = (static_cast<int>(m_activeTab) == t);
		renderer->drawRect(tr.min, tr.max,
			active ? ImColor(38, 28, 88, 240) : ImColor(20, 26, 56, 175), true, 9.0f * u);
		renderer->drawRect(tr.min, tr.max,
			active ? ImColor(0, 212, 255, 245) : ImColor(148, 163, 184, 55),
			false, 9.0f * u, active ? 1.6f * u : 1.0f);

		ImVec2 tsz = renderer->calculateTextSize(kTabNames[t], tabFont);
		renderer->drawText(
			ImVec2(tr.min.x + (tabW - tsz.x) * 0.5f, tr.min.y + (tabBarH - tsz.y) * 0.5f),
			active ? ImColor(255, 255, 255, 255) : ImColor(190, 200, 220, 225),
			kTabNames[t], false, tabFont);
	}

	// Scrollable items viewport
	const float listTop = tabBarTop + tabBarH + 12.0f * u;
	const float footerH = 28.0f * u;
	const float listBot = pMax.y - footerH - 8.0f * u;
	const ImVec2 listMin(pMin.x + 16.0f * u, listTop);
	const ImVec2 listMax(pMax.x - 16.0f * u, listBot);
	m_listRect = { listMin, listMax };

	const std::vector<size_t> tabItems = getItemsForTab(m_activeTab);
	const float rowH = 66.0f * u;
	const float rowGap = 9.0f * u;
	const float viewH = std::max(1.0f, listBot - listTop);
	const float totalContentH = tabItems.empty() ? 0.0f : (tabItems.size() * rowH + (tabItems.size() - 1) * rowGap);
	m_maxScrollY = std::max(0.0f, totalContentH - viewH);
	m_scrollY = std::clamp(m_scrollY, 0.0f, m_maxScrollY);

	m_itemHits.clear();
	renderer->pushClipRect(listMin, listMax, true);

	const float itemTitleFont = std::max(13.0f, UISettings::fontSize() * 0.52f);
	const float itemSubFont = std::max(10.5f, UISettings::fontSize() * 0.39f);
	const float sbReserve = (m_maxScrollY > 0.5f) ? 12.0f * u : 0.0f;

	for (size_t idx = 0; idx < tabItems.size(); ++idx) {
		const size_t itemIdx = tabItems[idx];
		const SettingItem& item = m_items[itemIdx];

		float y0 = listTop + idx * (rowH + rowGap) - m_scrollY;
		float y1 = y0 + rowH;
		if (y1 < listTop || y0 > listBot) continue;

		float x0 = listMin.x;
		float x1 = listMax.x - sbReserve;

		renderer->drawRect(ImVec2(x0, y0), ImVec2(x1, y1), ImColor(18, 24, 54, 195), true, 9.0f * u);
		renderer->drawRect(ImVec2(x0, y0), ImVec2(x1, y1), ImColor(167, 139, 250, 55), false, 9.0f * u, 1.0f);

		// Left title & subtitle
		renderer->drawText(ImVec2(x0 + 14.0f * u, y0 + 11.0f * u),
			ImColor(242, 245, 255, 255), item.title, false, itemTitleFont);
		if (!item.subtitle.empty()) {
			renderer->drawText(ImVec2(x0 + 14.0f * u, y0 + 36.0f * u),
				ImColor(156, 168, 190, 230), item.subtitle, false, itemSubFont);
		}

		ItemHit hit;
		hit.itemIndex = itemIdx;
		hit.rowRect = { ImVec2(x0, std::max(y0, listTop)), ImVec2(x1, std::min(y1, listBot)) };

		// Right control area
		if (item.kind == ItemKind::TOGGLE) {
			bool on = item.getBool ? item.getBool() : false;
			float swW = 58.0f * u;
			float swH = 28.0f * u;
			float sx0 = x1 - 16.0f * u - swW;
			float sy0 = y0 + (rowH - swH) * 0.5f;
			hit.controlRect = { ImVec2(sx0 - 6.0f * u, y0), ImVec2(x1, y1) };

			renderer->drawRect(ImVec2(sx0, sy0), ImVec2(sx0 + swW, sy0 + swH),
				on ? ImColor(0, 195, 235, 235) : ImColor(55, 65, 92, 220), true, swH * 0.5f);
			float knobR = (swH - 6.0f * u) * 0.5f;
			float kx0 = on ? (sx0 + swW - 3.0f * u - knobR * 2.0f) : (sx0 + 3.0f * u);
			float ky0 = sy0 + 3.0f * u;
			renderer->drawRect(ImVec2(kx0, ky0), ImVec2(kx0 + knobR * 2.0f, ky0 + knobR * 2.0f),
				ImColor(255, 255, 255, 255), true, knobR);
		} else if (item.kind == ItemKind::SLIDER_INT || item.kind == ItemKind::SLIDER_FLOAT) {
			float val = 0.0f;
			char valBuf[32];
			if (item.kind == ItemKind::SLIDER_INT && item.getInt) {
				val = static_cast<float>(item.getInt());
				snprintf(valBuf, sizeof(valBuf), "%d%s", item.getInt(), item.unit.c_str());
			} else if (item.kind == ItemKind::SLIDER_FLOAT && item.getFloat) {
				val = item.getFloat();
				FormatFloatValue(val, item.step, item.unit, valBuf, sizeof(valBuf));
			} else {
				snprintf(valBuf, sizeof(valBuf), "0");
			}

			float span = std::max(0.001f, item.maxVal - item.minVal);
			float frac = std::clamp((val - item.minVal) / span, 0.0f, 1.0f);

			float trackW = 190.0f * u;
			float trackH = 8.0f * u;
			float valW = 68.0f * u;
			float tx0 = x1 - 16.0f * u - valW - 10.0f * u - trackW;
			float ty0 = y0 + (rowH - trackH) * 0.5f;
			hit.controlRect = { ImVec2(tx0, y0 + 6.0f * u), ImVec2(tx0 + trackW, y1 - 6.0f * u) };

			renderer->drawRect(ImVec2(tx0, ty0), ImVec2(tx0 + trackW, ty0 + trackH),
				ImColor(48, 58, 86, 220), true, trackH * 0.5f);
			if (frac > 0.01f) {
				renderer->drawRect(ImVec2(tx0, ty0), ImVec2(tx0 + trackW * frac, ty0 + trackH),
					ImColor(0, 212, 255, 240), true, trackH * 0.5f);
			}
			float knobS = 18.0f * u;
			float kx = tx0 + trackW * frac - knobS * 0.5f;
			float ky = y0 + (rowH - knobS) * 0.5f;
			renderer->drawRect(ImVec2(kx, ky), ImVec2(kx + knobS, ky + knobS),
				ImColor(255, 255, 255, 255), true, knobS * 0.5f);

			ImVec2 vsz = renderer->calculateTextSize(valBuf, itemTitleFont);
			renderer->drawText(
				ImVec2(x1 - 14.0f * u - vsz.x, y0 + (rowH - vsz.y) * 0.5f),
				ImColor(0, 225, 255, 255), valBuf, false, itemTitleFont);
		} else if (item.kind == ItemKind::CHOICE && !item.choices.empty()) {
			int curIdx = item.getInt ? item.getInt() : 0;
			int nChoices = static_cast<int>(item.choices.size());
			float pillW = 54.0f * u;
			float pillH = 30.0f * u;
			float pillGap = 6.0f * u;
			float totalChoiceW = nChoices * pillW + (nChoices - 1) * pillGap;
			float cx = x1 - 16.0f * u - totalChoiceW;
			float cy = y0 + (rowH - pillH) * 0.5f;

			hit.choiceRects.resize(nChoices);
			for (int c = 0; c < nChoices; ++c) {
				HitRect cr{ ImVec2(cx, cy), ImVec2(cx + pillW, cy + pillH) };
				hit.choiceRects[c] = cr;
				bool sel = (c == curIdx);
				renderer->drawRect(cr.min, cr.max,
					sel ? ImColor(0, 195, 235, 235) : ImColor(36, 44, 78, 210), true, 7.0f * u);
				renderer->drawRect(cr.min, cr.max,
					sel ? ImColor(255, 255, 255, 220) : ImColor(148, 163, 184, 70), false, 7.0f * u, 1.0f);
				ImVec2 csz = renderer->calculateTextSize(item.choices[c], itemSubFont);
				renderer->drawText(
					ImVec2(cr.min.x + (pillW - csz.x) * 0.5f, cr.min.y + (pillH - csz.y) * 0.5f),
					ImColor(255, 255, 255, 255), item.choices[c], false, itemSubFont);
				cx += pillW + pillGap;
			}
		} else if (item.kind == ItemKind::ACTION) {
			float actW = 110.0f * u;
			float actH = 32.0f * u;
			float ax0 = x1 - 16.0f * u - actW;
			float ay0 = y0 + (rowH - actH) * 0.5f;
			hit.controlRect = { ImVec2(ax0, ay0), ImVec2(ax0 + actW, ay0 + actH) };

			bool isDanger = (item.id == "quit_game");
			renderer->drawRect(hit.controlRect.min, hit.controlRect.max,
				isDanger ? ImColor(185, 45, 65, 225) : ImColor(56, 48, 118, 225), true, 8.0f * u);
			renderer->drawRect(hit.controlRect.min, hit.controlRect.max,
				isDanger ? ImColor(255, 110, 130, 220) : ImColor(167, 139, 250, 210), false, 8.0f * u, 1.0f);
			const char* lbl = isDanger ? "ออกเกม" : "ดำเนินการ";
			ImVec2 lsz = renderer->calculateTextSize(lbl, itemSubFont);
			renderer->drawText(
				ImVec2(ax0 + (actW - lsz.x) * 0.5f, ay0 + (actH - lsz.y) * 0.5f),
				ImColor(255, 255, 255, 255), lbl, false, itemSubFont);
		}

		m_itemHits.push_back(std::move(hit));
	}

	// Vertical scrollbar when scrollable
	if (m_maxScrollY > 0.5f) {
		float sbW = 4.0f * u;
		float sbX = listMax.x - sbW - 2.0f * u;
		renderer->drawRect(ImVec2(sbX, listTop), ImVec2(sbX + sbW, listBot),
			ImColor(255, 255, 255, 26), true, sbW * 0.5f);
		float thumbFrac = std::clamp(viewH / totalContentH, 0.15f, 1.0f);
		float thumbH = std::max(24.0f * u, viewH * thumbFrac);
		float scrollFrac = (m_maxScrollY > 0.0f) ? (m_scrollY / m_maxScrollY) : 0.0f;
		float thumbY = listTop + (viewH - thumbH) * scrollFrac;
		renderer->drawRect(ImVec2(sbX, thumbY), ImVec2(sbX + sbW, thumbY + thumbH),
			ImColor(0, 212, 255, 220), true, sbW * 0.5f);
	}

	renderer->popClipRect();

	// Footer status / toast
	const char* footerHint = "พิมพ์ /settings หรือกดปุ่ม SET เพื่อเปิดหน้านี้ได้ตลอด";
	bool showToast = (!m_statusToast.empty() && CTimer::m_snTimeInMillisecondsNonClipped < m_statusToastEndTick);
	renderer->drawText(
		ImVec2(pMin.x + 20.0f * u, pMax.y - footerH + 4.0f * u),
		showToast ? ImColor(74, 222, 128, 255) : ImColor(148, 163, 184, 210),
		showToast ? m_statusToast : std::string(footerHint),
		false, itemSubFont);
}

void SettingsUI::touchEvent(const ImVec2& pos, TouchType type)
{
	if (!visible()) return;

	if (type == TouchType::push) {
		m_touchActive = true;
		m_draggingScroll = false;
		m_draggingSliderItem = -1;
		m_touchStartPos = pos;
		m_lastTouchPos = pos;
		m_totalDragDist = 0.0f;
		m_startedOutside = !m_panelRect.contains(pos);

		if (!m_startedOutside && m_listRect.contains(pos)) {
			for (const auto& hit : m_itemHits) {
				const SettingItem& item = m_items[hit.itemIndex];
				if ((item.kind == ItemKind::SLIDER_INT || item.kind == ItemKind::SLIDER_FLOAT) &&
					hit.controlRect.contains(pos))
				{
					m_draggingSliderItem = static_cast<int>(hit.itemIndex);
					m_draggingSliderRect = hit.controlRect;
					setSliderFromX(item, hit.controlRect, pos.x);
					return;
				}
			}
			m_draggingScroll = true;
		}
		return;
	}

	if (!m_touchActive) return;

	if (type == TouchType::move) {
		float dx = pos.x - m_lastTouchPos.x;
		float dy = pos.y - m_lastTouchPos.y;
		m_totalDragDist += std::sqrt(dx * dx + dy * dy);
		m_lastTouchPos = pos;

		if (m_draggingSliderItem >= 0 && m_draggingSliderItem < static_cast<int>(m_items.size())) {
			setSliderFromX(m_items[m_draggingSliderItem], m_draggingSliderRect, pos.x);
			return;
		}
		if (m_draggingScroll && m_maxScrollY > 0.0f) {
			m_scrollY = std::clamp(m_scrollY - dy, 0.0f, m_maxScrollY);
		}
		return;
	}

	if (type == TouchType::pop) {
		m_touchActive = false;

		if (m_draggingSliderItem >= 0) {
			m_draggingSliderItem = -1;
			return;
		}

		const bool isTap = (m_totalDragDist < 16.0f);
		m_draggingScroll = false;
		if (!isTap) return;

		if (m_startedOutside && !m_panelRect.contains(pos)) {
			Hide();
			return;
		}

		if (m_closeBtnRect.contains(pos)) {
			Hide();
			return;
		}

		if (m_saveBtnRect.contains(pos)) {
			if (pSettings && pSettings->Save()) {
				showStatusToast("บันทึกการตั้งค่าลง settings.ini เรียบร้อยแล้ว!");
			} else {
				showStatusToast("เกิดข้อผิดพลาดในการบันทึก settings.ini");
			}
			return;
		}

		if (m_mapBtnRect.contains(pos)) {
			Hide();
			RequestOpenNativePauseMenu();
			return;
		}

		for (int t = 0; t < TAB_COUNT; ++t) {
			if (m_tabRects[t].contains(pos)) {
				m_activeTab = static_cast<TabId>(t);
				m_scrollY = 0.0f;
				return;
			}
		}

		if (m_listRect.contains(pos)) {
			for (const auto& hit : m_itemHits) {
				if (!hit.rowRect.contains(pos)) continue;
				const SettingItem& item = m_items[hit.itemIndex];
				if (item.kind == ItemKind::TOGGLE && item.getBool && item.setBool) {
					item.setBool(!item.getBool());
					return;
				}
				if (item.kind == ItemKind::CHOICE && item.setInt) {
					for (size_t c = 0; c < hit.choiceRects.size(); ++c) {
						if (hit.choiceRects[c].contains(pos)) {
							item.setInt(static_cast<int>(c));
							return;
						}
					}
				}
				if (item.kind == ItemKind::ACTION && item.onAction && hit.controlRect.contains(pos)) {
					item.onAction();
					return;
				}
			}
		}
	}
}
