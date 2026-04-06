#pragma once

namespace core
{
	struct FileSystem
	{
		static	size_t	length(const std::string& _FilePath);
		static	auto	GetModuleFileName() -> std::tuple<std::string, std::string, std::string>;
		static	auto	splitpath(const std::string& _FilePath) -> std::tuple<std::string, std::string, std::string>;
		static	auto	filename(const std::string& _FilePath) -> std::string;
		static	bool	mkdir(const std::string& _Path);
		static	bool	is_directory(const std::string& _Path);
		static	auto	recursive_directory(const std::string& _FilePath, const std::string& _Ext = {}) -> std::vector<std::string>;
		//
		static	auto	to_string(const std::string& _FilePath) -> std::string;
		//	std::ios::trunc, std::ios::app
		static	bool	to_file(const std::string& _FileName, const std::string& buffer, const std::ios::openmode mode = std::ios::trunc);
	};
};