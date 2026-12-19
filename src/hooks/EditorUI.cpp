#include "../mod.hpp"
#include "../popups/SetNamePopup.hpp"
#include "../popups/LayerListPopup.hpp"
#include <Geode/modify/EditorUI.hpp>
#include "../LayerStorage.hpp"
#include <algorithm>
#include <utility>

class $modify(MyEditorUI, EditorUI) {
	struct Fields {
		int lastLayer = -1;
		std::unordered_map<int, std::string> layerNames;
		Ref<CCLabelBMFont> layerNameLabel;
		Ref<CCMenu> layerMenu;
	};

	static void onModify(auto& self) {
		// to work with BetterEdit UI scale
        (void) self.setHookPriorityAfterPost("EditorUI::init", "alphalaneous.tinker");
    }


	void setupLayerMenu() {
		auto menu = CCMenu::create();
		auto layerMenu = getChildByID("layer-menu");
		menu->setID("menu"_spr);
		menu->setContentSize({95,18});
		menu->setAnchorPoint({1,1});
		addChild(menu, 6);
		menu->setPosition(layerMenu->getPosition() + ccp(0,-2) + ccp(layerMenu->getScaledContentWidth() * (1 - layerMenu->getAnchorPoint().x), -layerMenu->getScaledContentHeight() * layerMenu->getAnchorPoint().y));
		menu->setScale(getChildByID("editor-buttons-menu")->getScale());
		
		auto btnSpr = CCSprite::createWithSpriteFrameName("GJ_plus2Btn_001.png");
		btnSpr->setScale(0.7);
		auto btn = CCMenuItemSpriteExtra::create(btnSpr, this, menu_selector(MyEditorUI::onLayerListButton));
		menu->addChild(btn);

		auto label = CCLabelBMFont::create("   ", "bigFont.fnt");
		label->setScale(0.1);
		auto textBtn = CCMenuItemSpriteExtra::create(label, this, menu_selector(MyEditorUI::onTextClick));
		menu->addChild(textBtn);

		menu->setLayout(RowLayout::create()->setAxisAlignment(AxisAlignment::End)->setAxisReverse(true)->setAutoScale(false));

		m_fields->layerNameLabel = label;
		m_fields->layerMenu = menu;
	}


	void updateLabel(const char* text) {
		auto lab = m_fields->layerNameLabel;
		lab->setString(text);
		float availableSpace = m_fields->layerMenu->getContentWidth() - 20;
		float takenSpace = std::max(lab->getContentWidth(), 1.f);
		lab->setScale(std::min(0.5f, availableSpace / takenSpace));
		auto parent = static_cast<CCMenuItemSpriteExtra*>(lab->getParent());
		parent->updateSprite();
		parent->setPositionX(availableSpace - parent->getScaledContentWidth() / 2.f);
	}


	void checkLayer(float) {
		int layer = m_editorLayer->m_currentLayer;
		if (layer != m_fields->lastLayer) {
			// layer changed
			m_fields->lastLayer = layer;
			updateLayerText(layer);
		}
	}


	void updateLayerText(int layer) {
		if (layer == -1) { // all
			updateLabel("");
			return;
		}
		auto name = getLayerName(layer, this);
		updateLabel(name.empty() ? " - " : name.c_str());
	}


	void freeUpSomeSpace() {
		const float scaleFactor = 0.9f;
		auto buttons = getChildByID("editor-buttons-menu");
        if (!buttons || buttons->getScale() < scaleFactor) return;
		auto anchor = buttons->getAnchorPoint();
		auto corner = buttons->getPosition() + ccp(
			buttons->getScaledContentWidth() * (1.f - anchor.x),
			buttons->getScaledContentHeight() * (1.f - anchor.y)
		);
		for (auto nodeId : {"editor-buttons-menu", "layer-menu", "lock-layer-menu", "layer-locked-sprite"}) {
			if (auto node = getChildByID(nodeId)) {
				node->setPosition(corner + (node->getPosition() - corner) * scaleFactor);
				node->setScale(node->getScale() * scaleFactor);
			}
		}
	}


	void initKeybinds() {
		addEventListener(KeybindSettingPressedEventV3(GEODE_MOD_ID, "open-list"), [this](const Keybind& keybind, bool down, bool repeat, double timestamp) {
            if (down && !repeat) {
                if (CCScene::get()->getChildByID("set-name-popup"_spr) == nullptr && 
							CCScene::get()->getChildByID("layer-list-popup"_spr)== nullptr &&
							CCScene::get()->getChildByID("SetGroupIDLayer") == nullptr) {
					onLayerListButton(nullptr);
					return ListenerResult::Stop;
				}
            }
			return ListenerResult::Propagate;
        });
	}


	bool init(LevelEditorLayer* editor) {
		if (!EditorUI::init(editor))
			return false;

		m_fields->layerNames = LayerStorage::load(this, editor);
		freeUpSomeSpace();
		
		setupLayerMenu();
		initKeybinds();
		
		m_fields->lastLayer = editor->m_currentLayer;
		updateLayerText(m_fields->lastLayer);
		schedule(schedule_selector(MyEditorUI::checkLayer), 0);

		return true;
	}


	void showUI(bool b) {
		EditorUI::showUI(b);
		if (m_fields->layerMenu) {
			m_fields->layerMenu->setVisible(b);
		}
	}


	void nameUpdated(int layer, const char* name) {
		if (layer == -1) {
			return;
		}
		if (!name || !*name) {
			m_fields->layerNames.erase(layer);
		} else {
			m_fields->layerNames[layer] = name;
		}
		if (m_editorLayer->m_currentLayer == layer) {
			updateLayerText(layer);
		}
	}


	void onLayerListButton(CCObject*) {
		auto editor = LevelEditorLayer::get();
		auto allObjects = editor->m_objects;
		std::unordered_map<int, int> layerCountMap;
		// layers with objects
		for (auto* obj : CCArrayExt<GameObject*>(allObjects)) {
			layerCountMap[obj->m_editorLayer]++;
			if (obj->m_editorLayer2 != obj->m_editorLayer && obj->m_editorLayer2 > 0) {
				layerCountMap[obj->m_editorLayer2]++;
			}
		}
		// layers that are named
		for (auto const &layer : m_fields->layerNames) {
			layerCountMap.insert({layer.first, 0});
		}
		// current layer
		layerCountMap.insert({std::max((int)editor->m_currentLayer, 0), 0});
		
		LayerListPopup::create({
			std::move(layerCountMap),
			m_editorLayer->m_currentLayer,
			[this] (int layer, const char* name) {nameUpdated(layer, name);}
		})->show();
	}


	void onTextClick(CCObject*) {
		int layer = m_editorLayer->m_currentLayer;
		if (layer == -1) return;
		SetNamePopup::create({layer, getLayerName(layer, this),
			[this] (int layer, const char* name) {nameUpdated(layer, name);}
		})->show();
	}
};


std::unordered_map<int, std::string> const& getLayerNames(EditorUI* editor) {
	if (!editor) {
		static std::unordered_map<int, std::string> const empty;
		return empty;
	}
	return modify_cast<MyEditorUI*>(editor)->m_fields->layerNames;
}

std::string getLayerName(int layer, EditorUI* editor) {
	auto const& names = getLayerNames(editor);
	auto it = names.find(layer);
	return it == names.end() ? std::string{} : it->second;
}
