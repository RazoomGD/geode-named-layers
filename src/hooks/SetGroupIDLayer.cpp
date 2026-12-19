#include "../mod.hpp"
#include "../popups/SelectPopup.hpp"
#include <Geode/modify/SetGroupIDLayer.hpp>
#include <algorithm>

class $modify(MySetGroupIDLayer, SetGroupIDLayer) {
	struct Fields {
		int layer1 = -990;
		int layer2 = -990;
		Ref<CCLabelBMFont> lab1;
		Ref<CCLabelBMFont> lab2;
	};


	static void onModify(auto& self) {
        (void) self.setHookPriorityAfterPost("SetGroupIDLayer::init", "alphalaneous.tinker");
    }


	void initKeybinds() {
		addEventListener(KeybindSettingPressedEventV3(GEODE_MOD_ID, "change-layer-1"), [this](const Keybind& keybind, bool down, bool repeat, double timestamp) {
            if (down && !repeat) {
                if (CCScene::get()->getChildByID("simple-select-popup"_spr) == nullptr && CCScene::get()->getChildByID("SetGroupIDLayer") != nullptr) {
					onL1Click(nullptr);
					return ListenerResult::Stop;
				}
            }
			return ListenerResult::Propagate;
        });
		addEventListener(KeybindSettingPressedEventV3(GEODE_MOD_ID, "change-layer-2"), [this](const Keybind& keybind, bool down, bool repeat, double timestamp) {
            if (down && !repeat) {
                if (CCScene::get()->getChildByID("simple-select-popup"_spr) == nullptr && CCScene::get()->getChildByID("SetGroupIDLayer") != nullptr) {
					onL2Click(nullptr);
					return ListenerResult::Stop;
				}
            }
			return ListenerResult::Propagate;
        });
	}
	

	bool init(GameObject* obj, CCArray* objects) {
		if (!SetGroupIDLayer::init(obj, objects)) return false;

		if (!Mod::get()->getSettingValue<bool>("in-edit-groups-menu")) {
			return true;
		}

		auto menuL1 = m_mainLayer->getChildByID("editor-layer-container");
		auto menuL2 = m_mainLayer->getChildByID("editor-layer-2-container");
		if (!menuL1 || !menuL2) return true;

		// best idea how to fix overlapping
		if (Loader::get()->isModLoaded("spaghettdev.named-editor-groups")) {
			if (auto menu = m_mainLayer->getChildByID("add-group-id-menu")) {
				if (auto label = menu->getChildByID("add-group-id-label")) {
					label->setVisible(false);
				}
			}
		}

		// menuL1->addChildAtPosition()
		m_fields->lab1 = CCLabelBMFont::create("   ", "bigFont.fnt");
		auto textBtn = CCMenuItemSpriteExtra::create(m_fields->lab1, this, menu_selector(MySetGroupIDLayer::onL1Click));
		menuL1->addChildAtPosition(textBtn, Anchor::Bottom, ccp(0,-1));
		textBtn->setID("layer-1-label"_spr);
		
		m_fields->lab2 = CCLabelBMFont::create("   ", "bigFont.fnt");
		textBtn = CCMenuItemSpriteExtra::create(m_fields->lab2, this, menu_selector(MySetGroupIDLayer::onL2Click));
		menuL2->addChildAtPosition(textBtn, Anchor::Bottom, ccp(0,-1));
		textBtn->setID("layer-2-label"_spr);

		checkLayers(0);
		schedule(schedule_selector(MySetGroupIDLayer::checkLayers), 0);

		// hide overlapping label
        if (auto lab = m_mainLayer->getChildByID("add-group-id-label")) {
            lab->setVisible(false);
        }

		initKeybinds();

		return true;
	}


	void checkLayers(float) {
		if (m_editorLayerValue != m_fields->layer1) {
			// L1 changed
			updateLabelText(m_fields->lab1, m_editorLayerValue);
			m_fields->layer1 = m_editorLayerValue;
		}
		if (m_editorLayer2Value != m_fields->layer2) {
			// L2 changed
			updateLabelText(m_fields->lab2, m_editorLayer2Value);
			m_fields->layer2 = m_editorLayer2Value;
		}
	}


	void updateLabelText(CCLabelBMFont* lab, int layer) {
		auto name = getLayerName(layer);
		// update label
		lab->setString(name.empty() ? " - " : name.c_str());
		float availableSpace = 90;
		float takenSpace = std::max(lab->getContentWidth(), 1.f);
		lab->setScale(std::min(0.5f, availableSpace / takenSpace));
		auto parent = static_cast<CCMenuItemSpriteExtra*>(lab->getParent());
		parent->updateSprite();
		// parent->setPositionX(availableSpace - parent->getScaledContentWidth() / 2.f);

	}


	void onL1Click(CCObject*) {
		SelectPopup::create({
			"Select Layer 1",
			m_editorLayerValue,
			[this](int layer) {
				onArrow(5, layer - m_editorLayerValue);
			}
		})->show();
	}

	
	void onL2Click(CCObject*) {
		SelectPopup::create({
			"Select Layer 2",
			m_editorLayer2Value,
			[this](int layer) {
				onArrow(6, layer - m_editorLayer2Value);
			}
		})->show();
	}


	void onClose(CCObject* sender) {
		unschedule(schedule_selector(MySetGroupIDLayer::checkLayers));
		SetGroupIDLayer::onClose(sender);
		if (auto editor = EditorUI::get()) {
			editor->updateButtons();
		}
	}
};
