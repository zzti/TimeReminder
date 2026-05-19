#pragma once
#include "GlobalConfig.h"

#define WM_TRAYICON_MSG (WM_USER + 100)
#define IDM_TRAY_EXIT   32771

// ========================================================
// 新增：高颜值全屏霸屏窗口类 (无边框自绘)
// ========================================================
class CFullScreenAlert : public CWnd
{
public:
    CFullScreenAlert(CString strMsg, bool* pActiveFlag);
    virtual ~CFullScreenAlert();
    void Show();

protected:
    CString m_strMsg;
    bool* m_pActiveFlag;
    CRect m_btnRect;
    bool m_bHover;
	
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg void OnDestroy();
	afx_msg void PostNcDestroy();
    DECLARE_MESSAGE_MAP()
};


class CReminderDlg : public CDialog
{
public:
    CReminderDlg(CWnd* pParent = NULL);
    enum { IDD = 102 }; 

protected:
	bool m_bSessionLocked;

    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
    afx_msg void OnClose();
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    afx_msg LRESULT OnTrayIcon(WPARAM wParam, LPARAM lParam);
    afx_msg void OnTcnSelchangeTab(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg void OnBnClickedBtnAdd(); //增加按钮
    afx_msg void OnBnClickedBtnSave();//保存
    afx_msg void OnBnClickedBtnParse(); //解析cron
    afx_msg void OnBnClickedBtnClear(); // 清屏按钮
    afx_msg void OnCbnSelchangeCmbMode(); // 模式切换事件
    afx_msg void OnNMDblclkList(NMHDR *pNMHDR, LRESULT *pResult);

	// 列表自定义绘制 (用于将停用项标红)
    afx_msg void OnNMCustomdrawList(NMHDR *pNMHDR, LRESULT *pResult);
    // 列表右键点击 (用于弹出菜单)
    afx_msg void OnNMRClickList(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnDestroy();
	afx_msg LRESULT OnSessionChange(WPARAM wParam, LPARAM lParam);
    DECLARE_MESSAGE_MAP()

private:
    NOTIFYICONDATA m_nid;
    int m_nEditIndex;
    __int64 m_lastTriggerTime; 
    bool m_bIsMsgBoxActive; // 新增：标记弹窗是否正在显示

    // 控件定义
    CTabCtrl m_TabCtrl;
    CListCtrl m_List;
    CStatic m_stStart, m_stCron, m_stMsg, m_stCronDesc, m_stMode; 
    
    CDateTimeCtrl m_dtStart; 
    CEdit m_EditCron, m_EditMsg;
    CButton m_BtnAdd, m_BtnParse, m_BtnClear, m_ChkAuto, m_ChkTray, m_ChkMin, m_BtnSave; 
    CComboBox m_CmbNotifyMode; // 新增：提醒模式下拉框

    void InitTrayIcon();
    void UpdateTabVisibility();
    void SetAutoStartReg(BOOL bEnable);

    // 核心检测辅助
    bool IsDesktopLocked(); // 新增：检测锁屏
    bool CheckCronCollision(std::vector<CReminderItem>& list); // 新增：冲突推演引擎

    CString FormatCronAliases(CString cron);
    std::vector<CString> ParseCronFields(CString strCron);
    bool IsValidCron(CString strCron);
    bool IsValidCronPart(CString part, int minVal, int maxVal, bool allowQuestion);
    bool IsPureNumber(CString str);
    
    bool CheckCron(CString strCron, CTime now);
    bool CheckCronParsed(const std::vector<CString>& parts, CTime now); // 重载：用于高速推演
    bool MatchCronPart(CString part, int value);
    
    CString TranslateCron(CString strCron);
    CString TranslateCronPart(CString part, CString unit, CString anyStr);

	// 新增：连续循环模式的处理函数
    bool CheckLoopInterval(CString strRule, CTime now);
    CString TranslateLoopInterval(CString strRule);

};
