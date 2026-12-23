#include <Geode/Geode.hpp>

using namespace geode::prelude;

#include <Geode/modify/CCSprite.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCLabelBMFont.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/ui/MDTextArea.hpp>
#include <Geode/ui/MDPopup.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/modify/Slider.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/modify/ShaderLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/SimplePlayer.hpp>
#include <Geode/modify/PlayerControlGameObject.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/CustomizeObjectLayer.hpp>
#include <Geode/modify/SetGroupIDLayer.hpp>

#include <sstream>
#include <string>
#include <unordered_set>

static std::unordered_set<int> s_levelsToggledMIDs;
static bool s_currentlyUsingBetterX = false;

struct BetterX
{
	const int digits_after_point = 10; // I mean .34167347 and stuff like that
	const double overall_coeff = std::pow(10, digits_after_point);
	const __int64 x05 = 0.7 * 5.98 * overall_coeff;
	const __int64 x1 = 0.9 * 5.77 * overall_coeff;
	const __int64 x2 = 1.1 * 5.87 * overall_coeff;
	const __int64 x3 = 1.3 * 6 * overall_coeff;
	const __int64 x4 = 1.6 * 6 * overall_coeff;
	__int64 value = 0;
	float remainder = 0;
	float update(long double delta_time, float playerSpeed, bool is_second_player) {
		if (is_second_player) return value / overall_coeff;
		__int64 delta_value = 0;
		playerSpeed *= 10; // FIXME: temporary
		if (int(playerSpeed) == 7) {
			delta_value = (x05 * delta_time);
		}
		else if (int(playerSpeed) == 9) {
			delta_value = (x1 * delta_time);
		}
		else if (int(playerSpeed) == 11) {
			delta_value = (x2 * delta_time);
		}
		else if (int(playerSpeed) == 13) {
			delta_value = (x3 * delta_time);
		}
		else if (int(playerSpeed) == 16) {
			delta_value = (x4 * delta_time);
		}
		else {
			log::error("Invalid player speed? Don't use 2.2 features loser.");
		}
		value += delta_value;
		/* Remainder? */
		return value / overall_coeff;
	}
	void setValue(float x) {
		value = x * overall_coeff;
	}
	BetterX() {};
};

BetterX X;

class $modify(MyEditLevelLayer, EditLevelLayer) {
	struct Fields {
		CCMenuItemToggler* toggler;
	};
	bool init(GJGameLevel* level) {
		if (!EditLevelLayer::init(level)) {
			return false;
		}
		
		auto info_button_menu = this->getChildByID("folder-menu");
		if (info_button_menu == nullptr) return true;
		m_fields->toggler = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(MyEditLevelLayer::onMyButton), 1);

		info_button_menu->addChild(m_fields->toggler);
		m_fields->toggler->ignoreAnchorPointForPosition(true);
		info_button_menu->updateLayout();
		
		// level->m_M_ID is temporary for session (increment from 88). Using this.
		// level->m_levelIndex is always 0 (probably for map packs etc)
		// level->m_levelID is always 0 too
		int level_id = this->m_level->m_M_ID;
		bool level_in_toggled_list = s_levelsToggledMIDs.count(level_id);
		m_fields->toggler->toggle(level_in_toggled_list);
		return true;
	}
	void onMyButton(CCObject*) {
		bool toggler_value = !(m_fields->toggler->isToggled());
		int level_id = this->m_level->m_M_ID;
		if (toggler_value) s_levelsToggledMIDs.insert(level_id);
		else s_levelsToggledMIDs.erase(level_id);
	}
};

class $modify(MyPlayLayer, PlayLayer) {
	using Base = PlayLayer;
	struct Fields {
		bool lossless_x = false;
		MDTextArea* text = nullptr;
	};
	bool init(GJGameLevel* level, bool dontCreateObjects) {
		if (!PlayLayer::init(level, dontCreateObjects)) {
			return false;
		}
		std::stringstream s;
		int coin_count = level->m_coins;
		m_fields->text = MDTextArea::create(s.str(), {300, 20});
		auto bg_sprite = m_fields->text->getChildByType<CCScale9Sprite*>(0);
		if (bg_sprite) bg_sprite->setVisible(false);
		m_fields->text->ignoreAnchorPointForPosition(true);
		m_fields->text->setID("XPOS_DIFF");
		this->addChild(m_fields->text);

		int level_id = this->m_level->m_M_ID;
		bool toggled = s_levelsToggledMIDs.count(level_id) != 0;
		s_currentlyUsingBetterX = toggled;
		if (!toggled) return true;
		m_fields->lossless_x = true;
		return true;
	}
	void startGame() {
		Base::startGame();
		X.setValue(this->m_startPosObject ? this->m_startPosObject->m_speedStart.at(0) : 0);
	}
	static void onModify(auto& self) {
		self.setHookPriority("PlayLayer::resetLevel", 10).unwrap();
	}
	void resetLevel() {
		Base::resetLevel();
		if (m_isPracticeMode) {
			auto last_checkpoint = (CheckpointObject*)(m_checkpointArray->lastObject());
			if (last_checkpoint) {
				X.setValue(last_checkpoint->m_player1Checkpoint->m_position.x);
				return;
			}
		}
		X.setValue(this->m_startPosObject ? this->m_startPosObject->m_speedStart.at(0) : 0);
	}
};

class $modify(MyLevelEditorLayer, LevelEditorLayer) {
	using Base = LevelEditorLayer;
	void onPlaytest() {
		Base::onPlaytest();
		X.setValue(this->m_startPosObject ? this->m_startPosObject->m_speedStart.at(0) : 0);
	}
};

class $modify(MyPlayerObject, PlayerObject) {
	using Base = PlayerObject;
	void update(float p0) {
		auto previous_player_speed = this->m_playerSpeed;
		Base::update(p0);
		auto posx = X.update(p0, previous_player_speed, this->m_isSecondPlayer);
		auto pos2 = getPosition();
		auto posy = pos2.y;
		if (s_currentlyUsingBetterX) setPosition(CCPoint(posx, posy));
		if (this->m_gameLayer != nullptr) {
			auto casted = dynamic_cast<MDTextArea*>(this->m_gameLayer->getChildByID("XPOS_DIFF"));
			if (casted) {
				std::stringstream s;
				s << "X DIFF (player.x - better.x) = " << std::fixed << std::setprecision(10) << pos2.x - posx;
				casted->setText(s.str());
			}
		}
	}
};

class $modify(MyLevelInfoLayer, LevelInfoLayer) {
	struct Fields {
		CCMenuItemToggler* toggler;
	};
	bool init(GJGameLevel* level, bool challenge) {
		if (!LevelInfoLayer::init(level, challenge)) {
			return false;
		}
		auto left_side_menu = this->getChildByID("left-side-menu");
		if (left_side_menu == nullptr) return true;

		m_fields->toggler = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(MyLevelInfoLayer::onMyButton), 1);
		left_side_menu->addChild(m_fields->toggler);
		m_fields->toggler->ignoreAnchorPointForPosition(true);
		left_side_menu->updateLayout();

		int level_id = this->m_level->m_M_ID;
		bool level_in_toggled_list = s_levelsToggledMIDs.count(level_id);
		m_fields->toggler->toggle(level_in_toggled_list);
		return true;
	}
	void onMyButton(CCObject*) {
		bool toggler_value = !(m_fields->toggler->isToggled());
		int level_id = this->m_level->m_M_ID;
		if (toggler_value) {s_levelsToggledMIDs.insert(level_id);} //MyPopup::create(level_id)->show();
		else s_levelsToggledMIDs.erase(level_id);
	}
};
