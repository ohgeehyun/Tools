#include "stdafx.h"

////--------------------------------------------------------------------
//// Code: 
//// Desc: Reads server profiles from ini files.
////--------------------------------------------------------------------
//#include "psapi.h"

void CSQLServerInfo::LoadProfile()
{
	auto [_Dir, _FileName, _Ext] = core::FileSystem::GetModuleFileName();

	auto	root = Json::ReadFile(_FileName + ".json");
	if (root.empty())
	{
		core::ErrorMessageBox("{}.json: Json failure", _FileName);
		return;
	}

	//	[TODO]
	m_OutputFolder = ::to_string(root.GetValue("OutputFolder"));

	if (auto pSeek = root.Seek("Databases"))
	{
		for (auto& e : *pSeek)
		{
			DATABASE_PROPERTY	newDatabase{};

			newDatabase.host = e.GetValue("host");
			newDatabase.port = e.GetValue<Int32>("port");
			newDatabase.user = e.GetValue("user");
			newDatabase.password = e.GetValue("passwd");

			m_lstServers.emplace_back(newDatabase);
		}
	}
}

void CSQLServerInfo::GetServerInfo(DATABASE_PROPERTY& SrvInfo, CString& strURL, size_t offset)
{
	if (offset < m_lstServers.size())
	{
		//    1. If offset exists
		SrvInfo = m_lstServers.at(offset);
	}
	else
	{
		auto	host = ::to_string(strURL);

		//    2. If a URL identical to strURL is found
		auto	iterS = std::find_if(m_lstServers.begin(), m_lstServers.end(), [host](auto& e)
		{
			return (e.host == host);
		});

		if (iterS != m_lstServers.end())
		{
			SrvInfo = (*iterS);
		}
	}
}

bool CSQLServerInfo::GenerateHeaderFile()
{
	return true;
	//	[TODO]
	//return FileReaderHelper::generate_include_file(::to_string(m_InputFolder), ::to_string(m_OutputFolder));
}

void CSQLServerInfo::OnBnClickedOutputButton()
{
}

