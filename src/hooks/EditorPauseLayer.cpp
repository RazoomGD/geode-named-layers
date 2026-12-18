#pragma once

#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>

using namespace geode::prelude;

class $modify(EditorPauseLayer) {
	void saveLevel() {
		matjson::Value jsonVal;
		auto editor = modify_cast<MyEditorUI*>(EditorUI::get());
		for (const auto& [key, value] : editor->m_fields->layerNames) {
			jsonVal[std::to_string(key)] = value;
		}
		bool useObject = Mod::get()->getSettingValue<bool>("use-save-object");
		SaveLevelDataAPI::setSavedValue(editor->m_editorLayer->m_level, "layers", jsonVal, true, useObject);
		EditorPauseLayer::saveLevel();
	}
};