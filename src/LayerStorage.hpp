#pragma once

#include "mod.hpp"
#include <alphalaneous.level-storage-api/LevelStorageAPI.hpp>
#include <cvolton.level-id-api/EditorIDs.hpp>
#include <matjson.hpp>
#include <cstdlib>

class LayerStorage {
	static std::string levelKey(GJGameLevel* level) {
		return std::to_string(EditorIDs::getID(level));
	}

	// todo: remove this code later (this is legacy code of SaveLevelDataAPI)
	static matjson::Value loadLegacy(LevelEditorLayer* editor) {
		if (!editor->m_objects) {
			return nullptr;
		}

		for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)) {
			if (obj->m_objectID != 914) {
				continue;
			}

			auto const& text = static_cast<TextGameObject*>(obj)->m_text;
			if (text.empty() || text[0] != '{') {
				continue;
			}

			auto data = matjson::parse(text);
			if (data.isErr()) {
				continue;
			}

			auto const& root = data.unwrap();
			auto const& layers = root["save_level_data_api"][GEODE_MOD_ID]["layers"];
			if (layers.isObject()) {
				return layers;
			}
		}
		return nullptr;
	}

public:
	static std::unordered_map<int, std::string> load(EditorUI* ui, LevelEditorLayer* editor) {
		// try load from level storage
		auto const& storage = alpha::level_storage::getSaveContainer(ui);
		auto layers = storage["layers"];

		// otherwise try load from file
		if (!layers.isObject()) {
			auto const levels = Mod::get()->getSavedValue<matjson::Value>("save_level_data_api");
			layers = levels[levelKey(editor->m_level)]["layers"];
		}

		// otherwise try load from 2.208 legacy SaveLevelDataAPI object
		if (!layers.isObject()) {
			layers = loadLegacy(editor);
		}

		std::unordered_map<int, std::string> names;
		if (layers.isObject()) {
			for (auto& [key, value] : layers) {
				if (value.isString()) {
					names.emplace(std::atoi(key.c_str()), *value.asString());
				}
			}
		}
		return names;
	}

	static void save(LevelEditorLayer* editor) {
		matjson::Value layers = matjson::Value::object();
		for (auto const& [layer, name] : getLayerNames(editor->m_editorUI)) {
			layers[std::to_string(layer)] = name;
		}

		// save in storage
		alpha::level_storage::setSavedValue(editor, "layers", layers);

		// save in file (yeah, keep using legacy SaveLevelDataAPI format)
		auto levels = Mod::get()->getSavedValue<matjson::Value>("save_level_data_api");
		levels[levelKey(editor->m_level)]["layers"] = layers;
		Mod::get()->setSavedValue("save_level_data_api", levels);
	}

	// copy layer names with level info
	static void copy(GJGameLevel* from, GJGameLevel* to) {
		auto levels = Mod::get()->getSavedValue<matjson::Value>("save_level_data_api");
		auto layers = levels[levelKey(from)]["layers"];
		if (layers.isObject()) {
			levels[levelKey(to)]["layers"] = layers;
			Mod::get()->setSavedValue("save_level_data_api", levels);
		}
	}
};
