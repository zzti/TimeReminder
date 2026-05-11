#include "stdafx.h"
#include "Reminder.h"
#include "ReminderDlg.h"

CAppConfig g_Config;

BEGIN_MESSAGE_MAP(CReminderDlg, CDialog)
    ON_WM_SYSCOMMAND()
    ON_WM_CLOSE()
    ON_WM_TIMER()
    ON_MESSAGE(WM_TRAYICON_MSG, &CReminderDlg::OnTrayIcon)
    ON_NOTIFY(TCN_SELCHANGE, 1000, &CReminderDlg::OnTcnSelchangeTab)
    ON_BN_CLICKED(1005, &CReminderDlg::OnBnClickedBtnAdd)
    ON_BN_CLICKED(1009, &CReminderDlg::OnBnClickedBtnSave)
    ON_NOTIFY(NM_DBLCLK, 1001, &CReminderDlg::OnNMDblclkList)
END_MESSAGE_MAP()

CReminderDlg::CReminderDlg(CWnd* pParent) : CDialog(CReminderDlg::IDD, pParent) {}
void CReminderDlg::DoDataExchange(CDataExchange* pDX) { CDialog::DoDataExchange(pDX); }

BOOL CReminderDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CConfigManager::LoadConfig();
    m_nEditIndex = -1;

    // ==========================================
    // 核心魔法：动态绘制所有界面元素，彻底告别资源ID找不到的问题
    // ==========================================
    CRect rc; GetClientRect(&rc);
    CFont* pFont = GetFont(); 

    // 1. 画选项卡
    m_TabCtrl.Create(TCS_TABS | WS_CHILD | WS_VISIBLE, CRect(10, 10, rc.right - 10, rc.bottom - 10), this, 1000);
    m_TabCtrl.InsertItem(0, _T("提醒维护"));
    m_TabCtrl.InsertItem(1, _T("程序设置"));
    m_TabCtrl.SetFont(pFont);

    // 2. 画提醒维护界面 (Tab 1)
    int tabX = 20, tabY = 40;
    m_List.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL, CRect(tabX, tabY, rc.right - 20, tabY + 150), this, 1001);
    m_List.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    m_List.InsertColumn(0, _T("开始时间"), LVCFMT_LEFT, 80);
    m_List.InsertColumn(1, _T("Cron表达式"), LVCFMT_LEFT, 100);
    m_List.InsertColumn(2, _T("提醒内容"), LVCFMT_LEFT, 200);

    int inY = tabY + 160;
    m_stStart.Create(_T("时间:"), WS_CHILD | WS_VISIBLE, CRect(tabX, inY, tabX+35, inY+20), this);
    m_EditStart.Create(WS_CHILD | WS_VISIBLE | WS_BORDER, CRect(tabX+35, inY, tabX+90, inY+20), this, 1002);
    m_stCron.Create(_T("Cron:"), WS_CHILD | WS_VISIBLE, CRect(tabX+100, inY, tabX+140, inY+20), this);
    m_EditCron.Create(WS_CHILD | WS_VISIBLE | WS_BORDER, CRect(tabX+140, inY, tabX+240, inY+20), this, 1003);
    m_stMsg.Create(_T("内容:"), WS_CHILD | WS_VISIBLE, CRect(tabX, inY+30, tabX+35, inY+50), this);
    m_EditMsg.Create(WS_CHILD | WS_VISIBLE | WS_BORDER, CRect(tabX+35, inY+30, tabX+240, inY+50), this, 1004);
    m_BtnAdd.Create(_T("添加/保存"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, CRect(tabX+250, inY+30, tabX+330, inY+50), this, 1005);

    for (size_t i = 0; i < g_Config.reminders.size(); ++i) {
        m_List.InsertItem(i, g_Config.reminders[i].strStartTime);
        m_List.SetItemText(i, 1, g_Config.reminders[i].strCron);
        m_List.SetItemText(i, 2, g_Config.reminders[i].strMessage);
    }

    // 3. 画程序设置界面 (Tab 2)
    m_ChkAuto.Create(_T("开机自动启动"), WS_CHILD | BS_AUTOCHECKBOX, CRect(tabX, tabY, tabX+200, tabY+20), this, 1006);
    m_ChkTray.Create(_T("点击关闭按钮时最小化到托盘"), WS_CHILD | BS_AUTOCHECKBOX, CRect(tabX, tabY+30, tabX+250, tabY+50), this, 1007);
    m_ChkMin.Create(_T("程序启动后自动最小化"), WS_CHILD | BS_AUTOCHECKBOX, CRect(tabX, tabY+60, tabX+200, tabY+80), this, 1008);
    m_BtnSave.Create(_T("保存设置"), WS_CHILD | BS_PUSHBUTTON, CRect(tabX, tabY+100, tabX+100, tabY+130), this, 1009);

    m_ChkAuto.SetCheck(g_Config.bAutoStart);
    m_ChkTray.SetCheck(g_Config.bCloseToTray);
    m_ChkMin.SetCheck(g_Config.bStartMinimized);

    // 统一设置字体
    CWnd* pWnds[] = { &m_List, &m_stStart, &m_EditStart, &m_stCron, &m_EditCron, &m_stMsg, &m_EditMsg, &m_BtnAdd, &m_ChkAuto, &m_ChkTray, &m_ChkMin, &m_BtnSave };
    for (int i=0; i<12; i++) pWnds[i]->SetFont(pFont);

    UpdateTabVisibility();
    InitTrayIcon();
    SetTimer(1, 60000, NULL);

    if (g_Config.bStartMinimized) PostMessage(WM_SYSCOMMAND, SC_MINIMIZE, 0);

    return TRUE;
}

void CReminderDlg::UpdateTabVisibility() {
    int sel = m_TabCtrl.GetCurSel();
    int s1 = (sel == 0) ? SW_SHOW : SW_HIDE;
    int s2 = (sel == 1) ? SW_SHOW : SW_HIDE;

    m_List.ShowWindow(s1); m_BtnAdd.ShowWindow(s1);
    m_stStart.ShowWindow(s1); m_EditStart.ShowWindow(s1);
    m_stCron.ShowWindow(s1);  m_EditCron.ShowWindow(s1);
    m_stMsg.ShowWindow(s1);   m_EditMsg.ShowWindow(s1);

    m_ChkAuto.ShowWindow(s2); m_ChkTray.ShowWindow(s2);
    m_ChkMin.ShowWindow(s2);  m_BtnSave.ShowWindow(s2);
}

void CReminderDlg::OnTcnSelchangeTab(NMHDR *pNMHDR, LRESULT *pResult) {
    UpdateTabVisibility(); *pResult = 0;
}

void CReminderDlg::InitTrayIcon() {
    m_nid.cbSize = sizeof(NOTIFYICONDATA);
    m_nid.hWnd = GetSafeHwnd();
    m_nid.uID = 1001;
    m_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    m_nid.uCallbackMessage = WM_TRAYICON_MSG;
    m_nid.hIcon = LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(128)); // 默认图标
    _tcscpy_s(m_nid.szTip, _T("定点提醒程序"));
    Shell_NotifyIcon(NIM_ADD, &m_nid);
}

void CReminderDlg::OnSysCommand(UINT nID, LPARAM lParam) {
    if ((nID & 0xFFF0) == SC_MINIMIZE) ShowWindow(SW_HIDE);
    else CDialog::OnSysCommand(nID, lParam);
}

void CReminderDlg::OnClose() {
    if (g_Config.bCloseToTray) ShowWindow(SW_HIDE);
    else { Shell_NotifyIcon(NIM_DELETE, &m_nid); CDialog::OnClose(); }
}

LRESULT CReminderDlg::OnTrayIcon(WPARAM wParam, LPARAM lParam) {
    if (lParam == WM_LBUTTONDBLCLK) { ShowWindow(SW_RESTORE); SetForegroundWindow(); }
    else if (lParam == WM_RBUTTONUP) {
        CMenu menu; menu.CreatePopupMenu();
        menu.AppendMenu(MF_STRING, IDM_TRAY_EXIT, _T("退出程序(&X)"));
        CPoint pt; GetCursorPos(&pt); SetForegroundWindow();
        if (menu.TrackPopupMenu(TPM_RETURNCMD, pt.x, pt.y, this) == IDM_TRAY_EXIT) {
            Shell_NotifyIcon(NIM_DELETE, &m_nid); DestroyWindow();
        }
    }
    return 0;
}

void CReminderDlg::OnBnClickedBtnAdd() {
    CString strStart, strCron, strMsg;
    m_EditStart.GetWindowText(strStart);
    m_EditCron.GetWindowText(strCron);
    m_EditMsg.GetWindowText(strMsg);

    if (strStart.IsEmpty() || strCron.IsEmpty() || strMsg.IsEmpty()) { AfxMessageBox(_T("请填全！")); return; }

    if (m_nEditIndex >= 0) {
        m_List.SetItemText(m_nEditIndex, 0, strStart);
        m_List.SetItemText(m_nEditIndex, 1, strCron);
        m_List.SetItemText(m_nEditIndex, 2, strMsg);
        g_Config.reminders[m_nEditIndex].strStartTime = strStart;
        g_Config.reminders[m_nEditIndex].strCron = strCron;
        g_Config.reminders[m_nEditIndex].strMessage = strMsg;
        m_nEditIndex = -1; m_BtnAdd.SetWindowText(_T("添加"));
    } else {
        int idx = m_List.GetItemCount();
        m_List.InsertItem(idx, strStart);
        m_List.SetItemText(idx, 1, strCron);
        m_List.SetItemText(idx, 2, strMsg);
        CReminderItem item = {strStart, strCron, strMsg};
        g_Config.reminders.push_back(item);
    }
    CConfigManager::SaveConfig();
    m_EditStart.SetWindowText(_T("")); m_EditCron.SetWindowText(_T("")); m_EditMsg.SetWindowText(_T(""));
}

void CReminderDlg::OnNMDblclkList(NMHDR *pNMHDR, LRESULT *pResult) {
    m_nEditIndex = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR)->iItem;
    if (m_nEditIndex >= 0) {
        m_EditStart.SetWindowText(m_List.GetItemText(m_nEditIndex, 0));
        m_EditCron.SetWindowText(m_List.GetItemText(m_nEditIndex, 1));
        m_EditMsg.SetWindowText(m_List.GetItemText(m_nEditIndex, 2));
        m_BtnAdd.SetWindowText(_T("保存修改"));
    }
    *pResult = 0;
}

void CReminderDlg::OnBnClickedBtnSave() {
    g_Config.bAutoStart = m_ChkAuto.GetCheck();
    g_Config.bCloseToTray = m_ChkTray.GetCheck();
    g_Config.bStartMinimized = m_ChkMin.GetCheck();
    SetAutoStartReg(g_Config.bAutoStart);
    CConfigManager::SaveConfig();
    AfxMessageBox(_T("设置已保存！"));
}

void CReminderDlg::SetAutoStartReg(BOOL bEnable) {
    HKEY hKey; LPCTSTR lpRun = _T("Software\\Microsoft\\Windows\\CurrentVersion\\Run");
    if (RegOpenKeyEx(HKEY_CURRENT_USER, lpRun, 0, KEY_ALL_ACCESS, &hKey) == ERROR_SUCCESS) {
        if (bEnable) {
            TCHAR szPath[MAX_PATH]; GetModuleFileName(NULL, szPath, MAX_PATH);
            RegSetValueEx(hKey, _T("MyReminderApp"), 0, REG_SZ, (BYTE*)szPath, (_tcslen(szPath) + 1) * sizeof(TCHAR));
        } else RegDeleteValue(hKey, _T("MyReminderApp"));
        RegCloseKey(hKey);
    }
}

void CReminderDlg::OnTimer(UINT_PTR nIDEvent) {
    if (nIDEvent == 1) {
        for (size_t i = 0; i < g_Config.reminders.size(); ++i) {
            if (CheckCron(g_Config.reminders[i].strCron)) {
                MessageBox(g_Config.reminders[i].strMessage, _T("提醒"), MB_OK | MB_ICONINFORMATION | MB_TOPMOST);
            }
        }
    }
    CDialog::OnTimer(nIDEvent);
}

bool CReminderDlg::CheckCron(CString strCron) {
    if (strCron == _T("* * * * *")) return true; // 简单演示：全*则每分钟触发
    return false;
}
