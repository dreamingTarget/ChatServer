#pragma once
#include <map>
#include <string>

struct SectionInfo {
	SectionInfo() {}
	~SectionInfo() {}
	SectionInfo(const SectionInfo& sec) {
		m_section_datas = sec.m_section_datas;
	}
	SectionInfo& operator=(const SectionInfo& sec) {
		if (&sec == this) return *this;
		// µ÷ÓÃ s1 = s2 s1.operator=(s2)
		m_section_datas = sec.m_section_datas;
		return *this;
	}
	std::string operator[](const std::string& key) {
		auto it = m_section_datas.find(key);
		if (it == m_section_datas.end()) return "";
		return it->second;
	}
	std::string getValue(const std::string& key) {
		auto it = m_section_datas.find(key);
		if (it == m_section_datas.end()) return "";
		return it->second;
	}

	std::map<std::string, std::string> m_section_datas;
};

class ConfigManager {
public:
	~ConfigManager() {}
	//ConfigManager(const ConfigManager& config) {
	//	m_config_map = config.m_config_map;
	//}
	ConfigManager(const ConfigManager&) = delete;
	void swap(ConfigManager& config) {
		m_config_map.swap(config.m_config_map);
	}
	//ConfigManager& operator=(ConfigManager config) {
	//	swap(config);
	//	return *this;
	//}
	ConfigManager& operator=(const ConfigManager&) = delete;
	SectionInfo operator[](const std::string& section) {
		auto it = m_config_map.find(section);
		return it == m_config_map.end() ? SectionInfo() : it->second;
	}

	inline static ConfigManager& getInstance() {
		static ConfigManager config;
		return config;
	}

	std::string getValue(const std::string& section, const std::string& key) {
		auto it = m_config_map.find(section);
		if (it == m_config_map.end()) return "";
		return it->second.getValue(key);
	}

private:
	ConfigManager();

private:
	std::map<std::string, SectionInfo> m_config_map;
};

