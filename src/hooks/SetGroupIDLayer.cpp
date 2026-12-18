#pragma once

#include <Geode/Geode.hpp>
#include <Geode/modify/SetGroupIDLayer.hpp>

using namespace geode::prelude;

class $modify(MySetGroupIDLayer, SetGroupIDLayer) {
	struct Fields {
		int layer1 = -990;
		int layer2 = -990;
		Ref<CCLabelBMFont> lab1;
		Ref<CCLabelBMFont> lab2;

		bool isBetterEdit = false;
		struct {
			TextInput* inputL1{};
			TextInput* inputL2{};
			std::vector<GameObject*> objects;
			CCNode* unmix1{};
			CCNode* unmix2{};
		} betterEdit;
	};


	static void onModify(auto& self) {
		// after all Better Edit changes
        (void) self.setHookPriorityAfterPost("SetGroupIDLayer::init", "hjfod.betteredit");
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

		auto menuL1 = m_mainLayer->getChildByID("editor-layer-menu");
		auto menuL2 = m_mainLayer->getChildByID("editor-layer-2-menu");
		if (!menuL1 || !menuL2) return true;

		if (menuL1->getChildByID("hjfod.betteredit/unmix-button")) {
			m_fields->isBetterEdit = true;
			m_fields->betterEdit.inputL1 = menuL1->getChildByType<TextInput>(0);
			m_fields->betterEdit.inputL2 = menuL2->getChildByType<TextInput>(0);
			m_fields->betterEdit.unmix1 = menuL1->getChildByID("hjfod.betteredit/unmix-button");
			m_fields->betterEdit.unmix2 = menuL2->getChildByID("hjfod.betteredit/unmix-button");
			if (obj) {
				m_fields->betterEdit.objects.push_back(obj);
			} else {
				for (auto obj : CCArrayExt<GameObject*>(objects)) {
					m_fields->betterEdit.objects.push_back(obj);
				}
			}
		}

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

		initKeybinds();

		return true;
	}


	int getL1Value() {
		if (!m_fields->isBetterEdit) {
			return m_editorLayerValue;
		}
		// with BetterEdit
		auto str = m_fields->betterEdit.inputL1->getString();
		for (int i = 0; i < str.size(); i++) {
			if (str[i] < '0' || str[i] > '9') return -1;
		}
		return utils::numFromString<int>(str).unwrapOr(-1);
	}
	
	
	int getL2Value() {
		if (!m_fields->isBetterEdit) {
			return m_editorLayer2Value;
		}
		// with BetterEdit
		auto str = m_fields->betterEdit.inputL2->getString();
		for (int i = 0; i < str.size(); i++) {
			if (str[i] < '0' || str[i] > '9') return -1;
		}
		return utils::numFromString<int>(str).unwrapOr(-1);
	}


	void setL1Value(int value) {
		if (!m_fields->isBetterEdit) {
			return onArrow(5, value - m_editorLayerValue);
		}
		// with BetterEdit
		for (auto* obj : m_fields->betterEdit.objects) {
			obj->m_editorLayer = value;
		}
		m_fields->betterEdit.inputL1->setString(std::to_string(value));
	}


	void setL2Value(int value) {
		if (!m_fields->isBetterEdit) {
			return onArrow(6, value - m_editorLayer2Value);
		}
		// with BetterEdit
		for (auto* obj : m_fields->betterEdit.objects) {
			obj->m_editorLayer2 = value;
		}
		m_fields->betterEdit.inputL2->setString(std::to_string(value));
	}


	void checkLayers(float) {
		if (getL1Value() != m_fields->layer1) {
			// L1 changed
			updateLabelText(m_fields->lab1, getL1Value());
			m_fields->layer1 = getL1Value();
		}
		if (getL2Value() != m_fields->layer2) {
			// L2 changed
			updateLabelText(m_fields->lab2, getL2Value());
			m_fields->layer2 = getL2Value();
		}
	}


	void updateLabelText(CCLabelBMFont* lab, int layer) {
		const char* text = " - ";
		if (layer != -1) {
			auto editor = modify_cast<MyEditorUI*>(EditorUI::get());
			auto it = editor->m_fields->layerNames.find(layer);
			if (it != editor->m_fields->layerNames.end()) {
				text = it->second.c_str();
			}
		} else if (m_fields->isBetterEdit) {
			text = "";
		}

		// update label
		lab->setString(text);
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
			&modify_cast<MyEditorUI*>(EditorUI::get())->m_fields->layerNames, 
			getL1Value(),
			[this](int layer) {
				setL1Value(layer);
			}
		})->show();
	}

	
	void onL2Click(CCObject*) {
		SelectPopup::create({
			"Select Layer 2",
			&modify_cast<MyEditorUI*>(EditorUI::get())->m_fields->layerNames, 
			getL2Value(),
			[this](int layer) {
				setL2Value(layer);
			}
		})->show();
	}


	void onClose(CCObject* sender) {
		unschedule(schedule_selector(MySetGroupIDLayer::checkLayers));
		SetGroupIDLayer::onClose(sender);
		EditorUI::get()->updateButtons();
	}
};
