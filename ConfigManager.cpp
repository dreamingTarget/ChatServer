#include "ConfigManager.h"
#include <boost/filesystem.hpp>
#include <iostream>
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/ini_parser.hpp>

ConfigManager::ConfigManager()
{
	boost::filesystem::path cur_path = boost::filesystem::current_path();
	boost::filesystem::path config_path = cur_path / "config.ini";
	std::cout << "config_path = " << config_path << std::endl;

	boost::property_tree::ptree pt;
	boost::property_tree::read_ini(config_path.string(), pt);

	for (const auto& section_pair : pt) {
		const std::string& section_name = section_pair.first;
		std::map<std::string, std::string> section_config;
		for (const auto& key_value_pair : section_pair.second) {
			const std::string& key = key_value_pair.first;
			const std::string& value = key_value_pair.second.get_value<std::string>();
			section_config[key] = value;
		}

		SectionInfo sectionInfo;
		sectionInfo.m_section_datas = section_config;
		m_config_map[section_name] = sectionInfo;
	}

	for (const auto& item : m_config_map) {
		std::cout << "[" << item.first << "]" << std::endl;
		const SectionInfo& sectionInfo = item.second;
		for (const auto& it : sectionInfo.m_section_datas) {
			std::cout << it.first << " = " << it.second << std::endl;
		}
	}
}
