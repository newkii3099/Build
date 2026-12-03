#pragma once

#include <functional>
#include <string>
#include <vector>
#include "samp/GUI/widget.h"

class SettingsUI : public Widget
{
public:
	enum TabId
	{
		TAB_GRAPHICS = 0,
		TAB_GAMEPLAY = 1,
		TAB_AUDIO    = 2,
		TAB_CUSTOM   = 3,
		TAB_COUNT    = 4
	};

	enum class ItemKind
	{
		TOGGLE,
		SLIDER_INT,
		SLIDER_FLOAT,
		CHOICE,
		ACTION
	};

	struct SettingItem
	{
		TabId tab = TAB_GRAPHICS;
		std::string id;
		std::string title;
		std::string subtitle;
		ItemKind kind = ItemKind::TOGGLE;

		float minVal = 0.0f;
		float maxVal = 100.0f;
		float step = 1.0f;
		std::string unit;
		std::vector<std::string> choices;

		std::function<bool()> getBool;
		std::function<void(bool)> setBool;
		std::function<int()> getInt;
		std::function<void(int)> setInt;
		std::function<float()> getFloat;
		std::function<void(float)> setFloat;
		std::function<void()> onAction;
	};

	SettingsUI();
	virtual ~SettingsUI() = default;

	virtual void performLayout() override;
	virtual void draw(ImGuiRenderer* renderer) override;
	virtual void touchEvent(const ImVec2& pos, TouchType type) override;

	void Show();
	void Hide();
	void Toggle();

	static void ApplyLiveAudio();
	static void ApplyAllLiveSettings();

	// Extension point: call this to register extra custom settings in the future.
	void RegisterCustomItem(SettingItem item);

private:
	struct HitRect
	{
		ImVec2 min{};
		ImVec2 max{};
		bool contains(const ImVec2& p) const {
			return p.x >= min.x && p.x <= max.x && p.y >= min.y && p.y <= max.y;
		}
	};

	struct ItemHit
	{
		size_t itemIndex = 0;
		HitRect rowRect{};
		HitRect controlRect{};
		std::vector<HitRect> choiceRects;
	};

	void buildDefaultItems();
	std::vector<size_t> getItemsForTab(TabId tab) const;
	void setSliderFromX(const SettingItem& item, const HitRect& trackRect, float touchX);
	void showStatusToast(const std::string& msg);

private:
	TabId m_activeTab = TAB_GRAPHICS;
	std::vector<SettingItem> m_items;

	HitRect m_panelRect{};
	HitRect m_closeBtnRect{};
	HitRect m_mapBtnRect{};
	HitRect m_saveBtnRect{};
	HitRect m_listRect{};
	HitRect m_tabRects[TAB_COUNT]{};
	std::vector<ItemHit> m_itemHits;

	float m_scrollY = 0.0f;
	float m_maxScrollY = 0.0f;
	bool m_touchActive = false;
	bool m_draggingScroll = false;
	bool m_startedOutside = false;
	int m_draggingSliderItem = -1;
	HitRect m_draggingSliderRect{};
	ImVec2 m_touchStartPos{};
	ImVec2 m_lastTouchPos{};
	float m_totalDragDist = 0.0f;

	std::string m_statusToast;
	uint32_t m_statusToastEndTick = 0;
};
