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
    m_List.InsertColumn(0, _T("开始时间"), LVCFMT_LEFT, 130);
    m_List.InsertColumn(1, _T("Cron表达式"), LVCFMT_LEFT, 100);
    m_List.InsertColumn(2, _T("提醒内容"), LVCFMT_LEFT, 200);

    int inY = tabY + 160;
    m_stStart.Create(_T("时间:"), WS_CHILD | WS_VISIBLE, CRect(tabX, inY, tabX+35, inY+20), this);
    
    // 使用高级日期时间控件，强制格式为 年-月-日 时:分:秒
    m_dtStart.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | DTS_UPDOWN, CRect(tabX+35, inY, tabX+180, inY+20), this, 1002);
    m_dtStart.SetFormat(_T("yyyy-MM-dd HH:mm:ss")); 

    m_stCron.Create(_T("Cron:"), WS_CHILD | WS_VISIBLE, CRect(tabX+190, inY, tabX+230, inY+20), this);
    m_EditCron.Create(WS_CHILD | WS_VISIBLE | WS_BORDER, CRect(tabX+230, inY, tabX+330, inY+20), this, 1003);
    m_stMsg.Create(_T("内容:"), WS_CHILD | WS_VISIBLE, CRect(tabX, inY+30, tabX+35, inY+50), this);
    m_EditMsg.Create(WS_CHILD | WS_VISIBLE | WS_BORDER, CRect(tabX+35, inY+30, tabX+250, inY+50), this, 1004);
    m_BtnAdd.Create(_T("添加/保存"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, CRect(tabX+260, inY+30, tabX+330, inY+50), this, 1005);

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
    CWnd* pWnds[] = { &m_List, &m_stStart, &m_dtStart, &m_stCron, &m_EditCron, &m_stMsg, &m_EditMsg, &m_BtnAdd, &m_ChkAuto, &m_ChkTray, &m_ChkMin, &m_BtnSave };
    for (int i=0; i<12; i++) pWnds[i]->SetFont(pFont);

    UpdateTabVisibility();
    InitTrayIcon();
    
    // 启动定时器，每秒检查一次（因为 Cron 最小粒度是分钟，但为了准时，秒级心跳更好）
    SetTimer(1, 1000, NULL);

    if (g_Config.bStartMinimized) PostMessage(WM_SYSCOMMAND, SC_MINIMIZE, 0);

    return TRUE;
}

void CReminderDlg::UpdateTabVisibility() {
    int sel = m_TabCtrl.GetCurSel();
    int s1 = (sel == 0) ? SW_SHOW : SW_HIDE;
    int s2 = (sel == 1) ? SW_SHOW : SW_HIDE;

    m_List.ShowWindow(s1); m_BtnAdd.ShowWindow(s1);
    m_stStart.ShowWindow(s1); m_dtStart.ShowWindow(s1);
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
    m_nid.hIcon = LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(128)); 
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
    
    // 从日期时间控件获取格式化字符串
    CTime tStart;
    m_dtStart.GetTime(tStart);
    strStart = tStart.Format(_T("%Y-%m-%d %H:%M:%S"));

    m_EditCron.GetWindowText(strCron);
    m_EditMsg.GetWindowText(strMsg);

    if (strCron.IsEmpty() || strMsg.IsEmpty()) { AfxMessageBox(_T("请填全Cron和内容！")); return; }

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
    m_EditCron.SetWindowText(_T("")); m_EditMsg.SetWindowText(_T(""));
}

void CReminderDlg::OnNMDblclkList(NMHDR *pNMHDR, LRESULT *pResult) {
    m_nEditIndex = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR)->iItem;
    if (m_nEditIndex >= 0) {
        CString strTime = m_List.GetItemText(m_nEditIndex, 0);
        // 将字符串解析回 CTime 并设置给控件
        int y, m, d, h, min, s;
        if (_stscanf_s(strTime, _T("%d-%d-%d %d:%d:%d"), &y, &m, &d, &h, &min, &s) == 6) {
            CTime t(y, m, d, h, min, s);
            m_dtStart.SetTime(&t);
        }
        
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
        CTime now = CTime::GetCurrentTime();
        // 保证在每分钟的第0秒触发，防止同一分钟内重复弹窗
        if (now.GetSecond() == 0) {
            for (size_t i = 0; i < g_Config.reminders.size(); ++i) {
                if (CheckCron(g_Config.reminders[i].strCron)) {
                    MessageBox(g_Config.reminders[i].strMessage, _T("时间到了！"), MB_OK | MB_ICONINFORMATION | MB_TOPMOST);
                }
            }
        }
    }
    CDialog::OnTimer(nIDEvent);
}

// ==========================================
// 完美支持标准 5 位 Cron 解析引擎
// 支持符号: * (任意) , (列表) - (范围) / (步长)
// ==========================================
bool CReminderDlg::MatchCronPart(CString part, int value) {
    if (part == _T("*")) return true;

    int curPos = 0;
    CString subPart = part.Tokenize(_T(","), curPos);
    while (subPart != _T("")) {
        int slashPos = subPart.Find(_T('/'));
        if (slashPos != -1) {
            // 处理步长 (例如 */5 或 1-10/2)
            CString rangeStr = subPart.Left(slashPos);
            int step = _ttoi(subPart.Mid(slashPos + 1));
            if (step > 0) {
                if (rangeStr == _T("*")) {
                    if (value % step == 0) return true;
                } else {
                    int dashPos = rangeStr.Find(_T('-'));
                    if (dashPos != -1) {
                        int start = _ttoi(rangeStr.Left(dashPos));
                        int end = _ttoi(rangeStr.Mid(dashPos + 1));
                        if (value >= start && value <= end && (value - start) % step == 0) return true;
                    }
                }
            }
        } else {
            int dashPos = subPart.Find(_T('-'));
            if (dashPos != -1) {
                // 处理范围 (例如 9-17)
                int start = _ttoi(subPart.Left(dashPos));
                int end = _ttoi(subPart.Mid(dashPos + 1));
                if (value >= start && value <= end) return true;
            } else {
                // 精确匹配 (例如 15)
                if (_ttoi(subPart) == value) return true;
            }
        }
        subPart = part.Tokenize(_T(","), curPos);
    }
    return false;
}

bool CReminderDlg::CheckCron(CString strCron) {
    strCron.Trim();
    int curPos = 0;
    std::vector<CString> parts;
    CString token = strCron.Tokenize(_T(" \t"), curPos);
    while (token != _T("")) {
        parts.push_back(token);
        token = strCron.Tokenize(_T(" \t"), curPos);
    }
    
    // 标准 Cron 表达式应该是 5 段：分 时 日 月 周
    if (parts.size() != 5) return false; 

    CTime now = CTime::GetCurrentTime();
    
    // 注意：MFC的GetDayOfWeek返回 1(周日) 到 7(周六)
    // 标准Cron中，周日通常是 0 (或7)，这里统一映射为 0(周日) 到 6(周六)
    int dayOfWeek = now.GetDayOfWeek() - 1; 

    return MatchCronPart(parts[0], now.GetMinute()) &&
           MatchCronPart(parts[1], now.GetHour()) &&
           MatchCronPart(parts[2], now.GetDay()) &&
           MatchCronPart(parts[3], now.GetMonth()) &&
           MatchCronPart(parts[4], dayOfWeek);
}
