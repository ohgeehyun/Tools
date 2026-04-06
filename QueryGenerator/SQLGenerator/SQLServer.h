#pragma once


class CSQLServerInfo : public core::Singleton<CSQLServerInfo>
{
public:
	std::vector<DATABASE_PROPERTY>	m_lstServers;

	CString			m_OutputFolder;

public:
	void	LoadProfile();
	void	GetServerInfo(DATABASE_PROPERTY& SrvInfo, CString& strURL, size_t offset);
	bool	GenerateHeaderFile();

	afx_msg void OnBnClickedOutputButton();
};
