#pragma once
#include "GlobalConfig.h"

#define WM_TRAYICON_MSG (WM_USER + 100)
#define IDM_TRAY_EXIT   32771

class CReminderDlg : public CDialog
{
public:
    CReminderDlg(CWnd* pParent = NULL);
    enum { IDD = 102 }; 

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
    afx_msg void OnClose();
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    afx_msg LRESULT OnTrayIcon(WPARAM wParam, LPARAM lParam);
    afx_msg void OnTcnSelchangeTab(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg void OnBnClickedBtnAdd();
    afx_msg void OnBnClickedBtnSave();
    afx_msg void OnNMDblclkList(NMHDR *pNMHDR, LRESULT *pResult);
    DECLARE_MESSAGE_MAP()

private:
    NOTIFYICONDATA m_nid;
    int m_nEditIndex;

    // 控件定义
    CTabCtrl m_TabCtrl;
    CListCtrl m_List;
    CStatic m_stStart, m_stCron, m_stMsg;
    
    CDateTimeCtrl m_dtStart; // 使用原生日期时间控件，彻底杜绝格式错误
    CEdit m_EditCron, m_EditMsg;
    CButton m_BtnAdd, m_ChkAuto, m_ChkTray, m_ChkMin, m_BtnSave;

    void InitTrayIcon();
    void UpdateTabVisibility();
    void SetAutoStartReg(BOOL bEnable);

    // Cron 解析相关
    bool CheckCron(CString strCron);
    bool MatchCronPart(CString part, int value);
};
