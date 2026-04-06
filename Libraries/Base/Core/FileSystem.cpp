#include "Base.h"

namespace core
{

	size_t FileSystem::length(const std::string& _FilePath)
	{
		std::filesystem::path	fsPath(_FilePath);

		if (std::filesystem::exists(fsPath))
			return static_cast<size_t>(std::filesystem::file_size(fsPath));
		return 0;
	}

	auto FileSystem::GetModuleFileName() -> std::tuple<std::string, std::string, std::string>
	{
		CHAR _FilePath[MAX_PATH] = {};
		//CHAR _Dir[_MAX_DIR] = {};
		CHAR _Filename[_MAX_FNAME] = {};
		CHAR _Ext[_MAX_EXT] = {};

		::GetModuleFileNameA(NULL, _FilePath, MAX_PATH);
		::_splitpath_s(_FilePath, nullptr, 0, nullptr, 0, _Filename, _MAX_FNAME, _Ext, _MAX_EXT);

		//    [Precautions]
		// Debug mode: Execution file location != Current location (correction work)
		auto	_Dir = std::move(std::filesystem::current_path().string());

		std::replace(_Dir.begin(), _Dir.end(), '\\', '/');
		return { _Dir, std::string(_Filename), std::string(_Ext)};
	}

	auto FileSystem::splitpath(const std::string& _FilePath) -> std::tuple<std::string, std::string, std::string>
	{
		//TCHAR _Drive[_MAX_DRIVE];
		CHAR _Dir[_MAX_DIR] = {};
		CHAR _Filename[_MAX_FNAME] = {};
		CHAR _Ext[_MAX_EXT] = {};

		::_splitpath_s(_FilePath.c_str(), nullptr, 0, _Dir, _MAX_DIR, _Filename, _MAX_FNAME, _Ext, _MAX_EXT);
		return { std::string(_Dir), std::string(_Filename), std::string(_Ext) };
	}

	auto FileSystem::filename(const std::string& _FilePath) -> std::string
	{
		auto [_1, _FileName, _Ext] = core::FileSystem::splitpath(_FilePath);
		return _FileName + _Ext;
	}

	bool FileSystem::mkdir(const std::string& _Path)
	{
		std::filesystem::path	_DirPath(_Path);

		//if (!std::filesystem::is_directory(_DirPath))
		//	return false;

		if (std::filesystem::exists(_DirPath))
			return true;
		try
		{
			return std::filesystem::create_directory(_DirPath);
		}
		catch (const std::filesystem::filesystem_error&)
		{
			//console::log("{}: {}", __FUNCTION__, e.what());
		}
		return true;
	}

	bool FileSystem::is_directory(const std::string& _Path)
	{
		return std::filesystem::is_directory(_Path.c_str());
	}

	auto FileSystem::recursive_directory(const std::string& _FilePath, const std::string& _Ext /*= {}*/) -> std::vector<std::string>
	{
		std::vector<std::string> result;

		std::filesystem::path current_path(_FilePath);
		for (const auto& entry : std::filesystem::recursive_directory_iterator(current_path))
		{
			if (auto& path = entry.path(); std::filesystem::is_regular_file(path))
			{
				std::string relative_path = std::move(path.string());
				std::replace(relative_path.begin(), relative_path.end(), '\\', '/');

				if (_Ext.empty() || _Ext == path.extension().string())
				{
					result.emplace_back(relative_path);
				}
			}
		}
		return result;
	}

	enum class EnumByteOrderMaskType
	{
		UTF8,
		UTF8_BOM,
		UTF16_BE_BOM,
		UTF16_LE_BOM,
		UTF32_BE_BOM,
		UTF32_LE_BOM,
	};


	auto FileSystem::to_string(const std::string& _FilePath) -> std::string
	{
		size_t l_payload = FileSystem::length(_FilePath);

		if (l_payload <= 0)
			return {};

		FILE* fildes{};
		if (::fopen_s(&fildes, _FilePath.c_str(), "rb") != 0)
			return {};

		static struct Datum
		{
			EnumByteOrderMaskType bomType;
			std::string bomMask;
		} BYTE_ORDER_MASKS[] = {
			{ EnumByteOrderMaskType::UTF32_BE_BOM, {(char)0x00, (char)0x00, (char)0xFE, (char)0xFF} },
			{ EnumByteOrderMaskType::UTF32_LE_BOM, {(char)0xFF, (char)0xFE, (char)0x00, (char)0x00} },
			{ EnumByteOrderMaskType::UTF16_BE_BOM, {(char)0xFE, (char)0xFF} },
			{ EnumByteOrderMaskType::UTF16_LE_BOM, {(char)0xFF, (char)0xFE} },
			{ EnumByteOrderMaskType::UTF8_BOM, {(char)0xEF, (char)0xBB, (char)0xBF} },
			{ EnumByteOrderMaskType::UTF8, {} }
		};

		auto bomType = EnumByteOrderMaskType::UTF8;
		LONG bomSize = 0;
		size_t ElementSize = (l_payload < 4) ? l_payload : 4;

		std::string BOM; BOM.resize(ElementSize);
		::fread(&BOM[0], ElementSize, sizeof(BYTE), fildes);

		for (auto& e : BYTE_ORDER_MASKS)
		{
			if (auto pos = BOM.find(e.bomMask); pos != std::string::npos)
			{
				bomType = e.bomType;
				bomSize = (LONG)e.bomMask.length();
				break;
			}
		}

		if (bomSize < ElementSize)
			::fseek(fildes, bomSize, SEEK_SET);

		l_payload -= bomSize;
		switch (bomType)
		{
			case EnumByteOrderMaskType::UTF8:
			case EnumByteOrderMaskType::UTF8_BOM:
			{
				std::string buffer;
				buffer.resize(l_payload, 0);

				::fread(&buffer[0], sizeof(BYTE), l_payload, fildes);
				::fclose(fildes);
				return buffer;
			}
			break;

			case EnumByteOrderMaskType::UTF16_LE_BOM:
			{
				l_payload /= sizeof(wchar_t);

				std::wstring wbuffer;
				wbuffer.resize(l_payload);

				::fread(&wbuffer[0], sizeof(wchar_t), l_payload, fildes);
				::fclose(fildes);
				return core::to_string(wbuffer);
			}
			break;

		}
		return "Not supported Byte Order Mask";
	}

	bool FileSystem::to_file(const std::string& _FileName, const std::string& buffer, const std::ios::openmode mode /*= std::ios::trunc*/)
	{
		std::ofstream file(_FileName, std::ios::binary | mode);
		if (!file.is_open())
			return false;

		// 파일 처음 쓰는 경우에만 BOM 추가
		if (mode == std::ios::trunc)
		{
			const unsigned char bom[] = { 0xEF, 0xBB, 0xBF };
			file.write(reinterpret_cast<const char*>(bom), sizeof(bom));
		}

		file.write(buffer.data(), buffer.size());
		file.close();
		return true;
	}
};