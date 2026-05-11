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
    ON_BN_CLICKED(1010, &CReminderDlg::OnBnClickedBtnParse) 
    ON_BN_CLICKED(1011, &CReminderDlg::OnBnClickedBtnClear) 
    ON_CBN_SELCHANGE(1013, &CReminderDlg::OnCbnSelchangeCmbMode)
    ON_NOTIFY(NM_DBLCLK, 1001, &CReminderDlg::OnNMDblclkList)
END_MESSAGE_MAP()

CReminderDlg::CReminderDlg(CWnd* pParent) : CDialog(CReminderDlg::IDD, pParent) { 
    m_lastTriggerTime = 0; 
    m_bIsMsgBoxActive = false; // 初始化弹窗状态
}
void CReminderDlg::DoDataExchange(CDataExchange* pDX) { CDialog::DoDataExchange(pDX); }

BOOL CReminderDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CConfigManager::LoadConfig();
    m_nEditIndex = -1;

    CRect rc; GetClientRect(&rc);
    CFont* pFont = GetFont(); 

    m_TabCtrl.Create(TCS_TABS | WS_CHILD | WS_VISIBLE, CRect(10, 10, rc.right - 10, rc.bottom - 10), this, 1000);
    m_TabCtrl.InsertItem(0, _T("提醒维护"));
    m_TabCtrl.InsertItem(1, _T("程序设置"));
    m_TabCtrl.SetFont(pFont);

    int tabX = 20, tabY = 40;
    m_List.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL, CRect(tabX, tabY, rc.right - 20, tabY + 130), this, 1001);
    m_List.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    m_List.InsertColumn(0, _T("开始时间"), LVCFMT_LEFT, 130);
    m_List.InsertColumn(1, _T("Cron表达式"), LVCFMT_LEFT, 130);
    m_List.InsertColumn(2, _T("提醒内容"), LVCFMT_LEFT, 150);

    int inY = tabY + 140;
    m_stStart.Create(_T("时间:"), WS_CHILD | WS_VISIBLE, CRect(tabX, inY, tabX+35, inY+20), this);
    m_dtStart.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | DTS_UPDOWN, CRect(tabX+35, inY, tabX+180, inY+20), this, 1002);
    m_dtStart.SetFormat(_T("yyyy-MM-dd HH:mm:ss")); 

    m_stCron.Create(_T("Cron:"), WS_CHILD | WS_VISIBLE, CRect(tabX+190, inY, tabX+230, inY+20), this);
    m_EditCron.Create(WS_CHILD | WS_VISIBLE | WS_BORDER, CRect(tabX+230, inY, tabX+330, inY+20), this, 1003);
    m_BtnParse.Create(_T("解析"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, CRect(tabX+335, inY, tabX+385, inY+20), this, 1010);
    m_BtnClear.Create(_T("清屏"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, CRect(tabX+390, inY, tabX+440, inY+20), this, 1011); // 清屏按钮

    m_stMsg.Create(_T("内容:"), WS_CHILD | WS_VISIBLE, CRect(tabX, inY+30, tabX+35, inY+50), this);
    m_EditMsg.Create(WS_CHILD | WS_VISIBLE | WS_BORDER, CRect(tabX+35, inY+30, tabX+250, inY+50), this, 1004);
    m_BtnAdd.Create(_T("添加/保存"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, CRect(tabX+260, inY+30, tabX+330, inY+50), this, 1005);

    m_stCronDesc.Create(_T("解析结果：(输入Cron后点击解析查看)"), WS_CHILD | WS_VISIBLE, CRect(tabX, inY+60, rc.right - 20, inY+80), this);

    for (size_t i = 0; i < g_Config.reminders.size(); ++i) {
        m_List.InsertItem(i, g_Config.reminders[i].strStartTime);
        m_List.SetItemText(i, 1, g_Config.reminders[i].strCron);
        m_List.SetItemText(i, 2, g_Config.reminders[i].strMessage);
    }

    // 设置页控件
    m_ChkAuto.Create(_T("开机自动启动"), WS_CHILD | BS_AUTOCHECKBOX, CRect(tabX, tabY, tabX+200, tabY+20), this, 1006);
    m_ChkTray.Create(_T("点击关闭按钮时最小化到托盘"), WS_CHILD | BS_AUTOCHECKBOX, CRect(tabX, tabY+30, tabX+250, tabY+50), this, 1007);
    m_ChkMin.Create(_T("程序启动后自动最小化"), WS_CHILD | BS_AUTOCHECKBOX, CRect(tabX, tabY+60, tabX+200, tabY+80), this, 1008);
    
    m_stMode.Create(_T("提醒窗口模式:"), WS_CHILD, CRect(tabX, tabY+90, tabX+100, tabY+110), this, 1012);
    m_CmbNotifyMode.Create(WS_CHILD | WS_BORDER | CBS_DROPDOWNLIST, CRect(tabX+105, tabY+88, tabX+250, tabY+200), this, 1013);
    m_CmbNotifyMode.AddString(_T("系统通知 (Win10+)"));
    m_CmbNotifyMode.AddString(_T("一般窗口方式"));
    m_CmbNotifyMode.AddString(_T("霸屏模态窗口方式"));
    m_CmbNotifyMode.SetCurSel(g_Config.nNotifyMode);

    m_BtnSave.Create(_T("保存设置"), WS_CHILD | BS_PUSHBUTTON, CRect(tabX, tabY+130, tabX+100, tabY+160), this, 1009);

    m_ChkAuto.SetCheck(g_Config.bAutoStart); m_ChkTray.SetCheck(g_Config.bCloseToTray); m_ChkMin.SetCheck(g_Config.bStartMinimized);

    CWnd* pWnds[] = { &m_List, &m_stStart, &m_dtStart, &m_stCron, &m_EditCron, &m_BtnParse, &m_BtnClear, &m_stMsg, &m_EditMsg, &m_BtnAdd, &m_stCronDesc, &m_ChkAuto, &m_ChkTray, &m_ChkMin, &m_stMode, &m_CmbNotifyMode, &m_BtnSave };
    for (int i=0; i<17; i++) pWnds[i]->SetFont(pFont);

    UpdateTabVisibility(); InitTrayIcon();
    SetTimer(1, 1000, NULL);

    if (g_Config.bStartMinimized) PostMessage(WM_SYSCOMMAND, SC_MINIMIZE, 0);
    return TRUE;
}

void CReminderDlg::UpdateTabVisibility() { 
    int sel = m_TabCtrl.GetCurSel(); 
    int s1 = (sel == 0) ? SW_SHOW : SW_HIDE; 
    int s2 = (sel == 1) ? SW_SHOW : SW_HIDE; 
    m_List.ShowWindow(s1); m_BtnAdd.ShowWindow(s1); m_stStart.ShowWindow(s1); m_dtStart.ShowWindow(s1); m_stCron.ShowWindow(s1); m_EditCron.ShowWindow(s1); m_BtnParse.ShowWindow(s1); m_BtnClear.ShowWindow(s1); m_stMsg.ShowWindow(s1); m_EditMsg.ShowWindow(s1); m_stCronDesc.ShowWindow(s1); 
    m_ChkAuto.ShowWindow(s2); m_ChkTray.ShowWindow(s2); m_ChkMin.ShowWindow(s2); m_stMode.ShowWindow(s2); m_CmbNotifyMode.ShowWindow(s2); m_BtnSave.ShowWindow(s2); 
}
void CReminderDlg::OnTcnSelchangeTab(NMHDR *pNMHDR, LRESULT *pResult) { UpdateTabVisibility(); *pResult = 0; }
void CReminderDlg::InitTrayIcon() { m_nid.cbSize = sizeof(NOTIFYICONDATA); m_nid.hWnd = GetSafeHwnd(); m_nid.uID = 1001; m_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP; m_nid.uCallbackMessage = WM_TRAYICON_MSG; m_nid.hIcon = LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(128)); _tcscpy_s(m_nid.szTip, _T("定点提醒程序")); Shell_NotifyIcon(NIM_ADD, &m_nid); }
void CReminderDlg::OnSysCommand(UINT nID, LPARAM lParam) { if ((nID & 0xFFF0) == SC_MINIMIZE) ShowWindow(SW_HIDE); else CDialog::OnSysCommand(nID, lParam); }
void CReminderDlg::OnClose() { if (g_Config.bCloseToTray) ShowWindow(SW_HIDE); else { Shell_NotifyIcon(NIM_DELETE, &m_nid); CDialog::OnClose(); } }
LRESULT CReminderDlg::OnTrayIcon(WPARAM wParam, LPARAM lParam) { if (lParam == WM_LBUTTONDBLCLK) { ShowWindow(SW_RESTORE); SetForegroundWindow(); } else if (lParam == WM_RBUTTONUP) { CMenu menu; menu.CreatePopupMenu(); menu.AppendMenu(MF_STRING, IDM_TRAY_EXIT, _T("退出程序(&X)")); CPoint pt; GetCursorPos(&pt); SetForegroundWindow(); if (menu.TrackPopupMenu(TPM_RETURNCMD, pt.x, pt.y, this) == IDM_TRAY_EXIT) { Shell_NotifyIcon(NIM_DELETE, &m_nid); DestroyWindow(); } } return 0; }

void CReminderDlg::OnBnClickedBtnSave() { 
    g_Config.bAutoStart = m_ChkAuto.GetCheck(); 
    g_Config.bCloseToTray = m_ChkTray.GetCheck(); 
    g_Config.bStartMinimized = m_ChkMin.GetCheck(); 
    g_Config.nNotifyMode = m_CmbNotifyMode.GetCurSel();
    SetAutoStartReg(g_Config.bAutoStart); 
    CConfigManager::SaveConfig(); 
    AfxMessageBox(_T("设置已保存！")); 
}

void CReminderDlg::SetAutoStartReg(BOOL bEnable) { HKEY hKey; LPCTSTR lpRun = _T("Software\\Microsoft\\Windows\\CurrentVersion\\Run"); if (RegOpenKeyEx(HKEY_CURRENT_USER, lpRun, 0, KEY_ALL_ACCESS, &hKey) == ERROR_SUCCESS) { if (bEnable) { TCHAR szPath[MAX_PATH]; GetModuleFileName(NULL, szPath, MAX_PATH); RegSetValueEx(hKey, _T("MyReminderApp"), 0, REG_SZ, (BYTE*)szPath, (_tcslen(szPath) + 1) * sizeof(TCHAR)); } else RegDeleteValue(hKey, _T("MyReminderApp")); RegCloseKey(hKey); } }

// ======================= 清屏逻辑 =======================
void CReminderDlg::OnBnClickedBtnClear() {
	//m_dtStart.SetTime(CTime::GetCurrentTime());

	CTime now = CTime::GetCurrentTime();
    m_dtStart.SetTime(&now); 
    
    m_EditCron.SetWindowText(_T(""));
    m_EditMsg.SetWindowText(_T(""));
    m_stCronDesc.SetWindowText(_T("解析结果：(输入Cron后点击解析查看)"));
    m_nEditIndex = -1;
    m_BtnAdd.SetWindowText(_T("添加"));
}

// ======================= 系统锁屏检测 =======================
bool CReminderDlg::IsDesktopLocked() {
    HDESK hDesktop = OpenInputDesktop(0, FALSE, DESKTOP_SWITCHDESKTOP);
    if (hDesktop) { CloseDesktop(hDesktop); return false; } // 没锁屏
    return true; // 锁屏或未登录
}

// ======================= 冲突推演引擎 =======================
bool CReminderDlg::CheckCronCollision(std::vector<CReminderItem>& list) {
    if (list.size() < 2) return false;
    
    // 性能优化：提前把所有 Cron 字符串解析为数组，避免在循环中反复拆分字符串
    std::vector<std::vector<CString>> parsedCrons;
    for (size_t i = 0; i < list.size(); ++i) {
        parsedCrons.push_back(ParseCronFields(list[i].strCron));
    }

    CTime now = CTime::GetCurrentTime();
    // 推演未来 30 天 (30 * 24 * 60 * 60 = 2,592,000 秒)
    for (int i = 0; i < 2592000; i += 60) { // 步长可以设为60秒(分钟级推演)，因为提醒大概率是整分触发，极大提高推演速度
        CTime testTime = now + CTimeSpan(0, 0, 0, i);
        int matchCount = 0;
        for (size_t j = 0; j < parsedCrons.size(); ++j) {
            if (CheckCronParsed(parsedCrons[j], testTime)) {
                matchCount++;
                if (matchCount > 1) return true; // 发现冲突
            }
        }
    }
    return false;
}

void CReminderDlg::OnCbnSelchangeCmbMode() {
    int sel = m_CmbNotifyMode.GetCurSel();
    if (sel == 1 || sel == 2) {
        if (CheckCronCollision(g_Config.reminders)) {
            MessageBox(_T("警告：系统推演发现您的提醒事件在未来存在【时间重合】！\n\n在非系统通知模式下，同时触发多个弹窗可能会导致部分提醒被跳过（防重叠机制）。建议错开提醒时间！"), _T("冲突预警"), MB_OK | MB_ICONWARNING);
        }
    }
}

// ==========================================
// 核心 Cron 解析与校验引擎
// ==========================================

bool CReminderDlg::IsPureNumber(CString str) {
    if (str.IsEmpty()) return false;
    for (int i = 0; i < str.GetLength(); ++i) { if (str[i] < _T('0') || str[i] > _T('9')) return false; }
    return true;
}

CString CReminderDlg::FormatCronAliases(CString cron) {
    cron.MakeLower();
    cron.Replace(_T("jan"), _T("1")); cron.Replace(_T("feb"), _T("2")); cron.Replace(_T("mar"), _T("3"));
    cron.Replace(_T("apr"), _T("4")); cron.Replace(_T("may"), _T("5")); cron.Replace(_T("jun"), _T("6"));
    cron.Replace(_T("jul"), _T("7")); cron.Replace(_T("aug"), _T("8")); cron.Replace(_T("sep"), _T("9"));
    cron.Replace(_T("oct"), _T("10")); cron.Replace(_T("nov"), _T("11")); cron.Replace(_T("dec"), _T("12"));

    cron.Replace(_T("sun"), _T("0")); cron.Replace(_T("mon"), _T("1")); cron.Replace(_T("tue"), _T("2"));
    cron.Replace(_T("wed"), _T("3")); cron.Replace(_T("thu"), _T("4")); cron.Replace(_T("fri"), _T("5"));
    cron.Replace(_T("sat"), _T("6"));
    return cron;
}

std::vector<CString> CReminderDlg::ParseCronFields(CString strCron) {
    strCron = FormatCronAliases(strCron);
    strCron.Trim();
    int curPos = 0;
    std::vector<CString> parts;
    CString token = strCron.Tokenize(_T(" \t"), curPos);
    while (token != _T("")) { parts.push_back(token); token = strCron.Tokenize(_T(" \t"), curPos); }
    if (parts.size() == 5) parts.insert(parts.begin(), _T("0"));
    return parts;
}

bool CReminderDlg::IsValidCronPart(CString part, int minVal, int maxVal, bool allowQuestion) {
    if (part == _T("*")) return true;
    if (allowQuestion && part == _T("?")) return true;
    
    int curPos = 0;
    CString subPart = part.Tokenize(_T(","), curPos);
    if (subPart.IsEmpty()) return false; 

    while (subPart != _T("")) {
        int slashPos = subPart.Find(_T('/'));
        if (slashPos != -1) {
            CString rangeStr = subPart.Left(slashPos);
            CString stepStr = subPart.Mid(slashPos + 1);
            if (!IsPureNumber(stepStr) || _ttoi(stepStr) <= 0) return false;
            
            if (rangeStr != _T("*") && rangeStr != _T("?")) {
                int dashPos = rangeStr.Find(_T('-'));
                if (dashPos == -1) return false;
                CString startStr = rangeStr.Left(dashPos);
                CString endStr = rangeStr.Mid(dashPos + 1);
                if (!IsPureNumber(startStr) || !IsPureNumber(endStr)) return false;
                int start = _ttoi(startStr), end = _ttoi(endStr);
                if (start > end || start < minVal || end > maxVal) return false;
            }
        } else {
            int dashPos = subPart.Find(_T('-'));
            if (dashPos != -1) {
                CString startStr = subPart.Left(dashPos);
                CString endStr = subPart.Mid(dashPos + 1);
                if (!IsPureNumber(startStr) || !IsPureNumber(endStr)) return false;
                int start = _ttoi(startStr), end = _ttoi(endStr);
                if (start > end || start < minVal || end > maxVal) return false;
            } else {
                if (!IsPureNumber(subPart)) return false; 
                int val = _ttoi(subPart);
                if (val < minVal || val > maxVal) return false;
            }
        }
        subPart = part.Tokenize(_T(","), curPos);
    }
    return true;
}

bool CReminderDlg::IsValidCron(CString strCron) {
    std::vector<CString> parts = ParseCronFields(strCron);
    if (parts.size() != 6) return false; 
    if (!IsValidCronPart(parts[0], 0, 59, false)) return false; 
    if (!IsValidCronPart(parts[1], 0, 59, false)) return false; 
    if (!IsValidCronPart(parts[2], 0, 23, false)) return false; 
    if (!IsValidCronPart(parts[3], 1, 31, true)) return false;  
    if (!IsValidCronPart(parts[4], 1, 12, false)) return false; 
    if (!IsValidCronPart(parts[5], 0, 7, true)) return false;   
    return true;
}

CString CReminderDlg::TranslateCronPart(CString part, CString unit, CString anyStr) {
    if (part == _T("*") || part == _T("?")) return anyStr;
    CString result;
    int curPos = 0;
    CString subPart = part.Tokenize(_T(","), curPos);
    while (subPart != _T("")) {
        int slashPos = subPart.Find(_T('/'));
        if (slashPos != -1) {
            CString rangeStr = subPart.Left(slashPos);
            CString stepStr = subPart.Mid(slashPos + 1);
            if (rangeStr == _T("*") || rangeStr == _T("?")) result += _T("每") + stepStr + unit + _T(" ");
            else result += rangeStr + unit + _T("内每") + stepStr + unit + _T(" ");
        } else {
            int dashPos = subPart.Find(_T('-'));
            if (dashPos != -1) result += subPart.Left(dashPos) + _T("至") + subPart.Mid(dashPos + 1) + unit + _T(" ");
            else result += subPart + unit + _T(" ");
        }
        subPart = part.Tokenize(_T(","), curPos);
    }
    result.TrimRight(); 
    return result;
}

CString CReminderDlg::TranslateCron(CString strCron) {
    if (!IsValidCron(strCron)) return _T("解析失败：格式不正确或包含非法字符！");
    std::vector<CString> parts = ParseCronFields(strCron);
    CString desc = _T("触发时间：");
    desc += TranslateCronPart(parts[4], _T("月"), _T("每月"));
    if (parts[3] != _T("?")) desc += _T(", ") + TranslateCronPart(parts[3], _T("日"), _T("每日"));
    if (parts[5] != _T("?") && parts[5] != _T("*")) {
        CString weekStr = TranslateCronPart(parts[5], _T(""), _T(""));
        weekStr.Replace(_T("0"), _T("日")); weekStr.Replace(_T("7"), _T("日"));
        desc += _T(", 星期") + weekStr;
    }
    desc += _T(", ") + TranslateCronPart(parts[2], _T("时"), _T("每小时"));
    desc += _T(", ") + TranslateCronPart(parts[1], _T("分"), _T("每分钟"));
    desc += _T(", ") + TranslateCronPart(parts[0], _T("秒"), _T("第0秒"));
    desc.Replace(_T("每日, 星期"), _T("星期")); 
    return desc;
}

void CReminderDlg::OnBnClickedBtnParse() {
    CString strCron; m_EditCron.GetWindowText(strCron);
    m_stCronDesc.SetWindowText(TranslateCron(strCron));
}

void CReminderDlg::OnBnClickedBtnAdd() {
    CString strStart, strCron, strMsg;
    CTime tStart; m_dtStart.GetTime(tStart);
    strStart = tStart.Format(_T("%Y-%m-%d %H:%M:%S"));
    m_EditCron.GetWindowText(strCron);
    m_EditMsg.GetWindowText(strMsg);

    if (strCron.IsEmpty() || strMsg.IsEmpty()) { AfxMessageBox(_T("请填全Cron和内容！")); return; }
    if (!IsValidCron(strCron)) { AfxMessageBox(_T("Cron 表达式格式错误！")); return; }

    CReminderItem newItem = {strStart, strCron, strMsg};
    std::vector<CReminderItem> tempList = g_Config.reminders;

    if (m_nEditIndex >= 0) {
        tempList[m_nEditIndex] = newItem;
    } else {
        tempList.push_back(newItem);
    }

    // 冲突推演检测
    if (g_Config.nNotifyMode != 0 && CheckCronCollision(tempList)) {
        if (MessageBox(_T("警告：系统推演发现该事件与现有事件在未来会产生【时间重合】！\n在非系统通知模式下，可能会导致被跳过。\n\n是否仍要强制保存？"), _T("冲突预警"), MB_YESNO | MB_ICONWARNING) == IDNO) {
            return;
        }
    }

    g_Config.reminders = tempList;
    
    if (m_nEditIndex >= 0) {
        m_List.SetItemText(m_nEditIndex, 0, strStart);
        m_List.SetItemText(m_nEditIndex, 1, strCron);
        m_List.SetItemText(m_nEditIndex, 2, strMsg);
        m_nEditIndex = -1; m_BtnAdd.SetWindowText(_T("添加"));
    } else {
        int idx = m_List.GetItemCount();
        m_List.InsertItem(idx, strStart);
        m_List.SetItemText(idx, 1, strCron);
        m_List.SetItemText(idx, 2, strMsg);
    }
    CConfigManager::SaveConfig();
    OnBnClickedBtnClear(); // 保存后自动清屏
    m_stCronDesc.SetWindowText(_T("解析结果：(已保存)"));
}

void CReminderDlg::OnNMDblclkList(NMHDR *pNMHDR, LRESULT *pResult) {
    m_nEditIndex = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR)->iItem;
    if (m_nEditIndex >= 0) {
        CString strTime = m_List.GetItemText(m_nEditIndex, 0);
        int y, m, d, h, min, s;
        if (_stscanf_s(strTime, _T("%d-%d-%d %d:%d:%d"), &y, &m, &d, &h, &min, &s) == 6) {
            CTime t(y, m, d, h, min, s); m_dtStart.SetTime(&t);
        }
        m_EditCron.SetWindowText(m_List.GetItemText(m_nEditIndex, 1));
        m_EditMsg.SetWindowText(m_List.GetItemText(m_nEditIndex, 2));
        m_BtnAdd.SetWindowText(_T("保存修改"));
        OnBnClickedBtnParse(); 
    }
    *pResult = 0;
}

// ======================= 核心触发器 =======================
void CReminderDlg::OnTimer(UINT_PTR nIDEvent) {
    if (nIDEvent == 1) {
        CTime now = CTime::GetCurrentTime();
        __int64 currentSec = now.GetTime();
        
        if (currentSec != m_lastTriggerTime) {
            m_lastTriggerTime = currentSec;
            for (size_t i = 0; i < g_Config.reminders.size(); ++i) {
                if (CheckCron(g_Config.reminders[i].strCron, now)) {
                    
                    // 组装最终消息（追加当前时间）
                    CString finalMsg = g_Config.reminders[i].strMessage;
                    finalMsg += _T("\n\n(触发时间: ") + now.Format(_T("%Y-%m-%d %H:%M:%S")) + _T(")");

                    if (g_Config.nNotifyMode == 0) {
                        // 系统通知模式 (气泡提示)
                        m_nid.uFlags = NIF_INFO | NIF_ICON | NIF_MESSAGE | NIF_TIP;
                        _tcscpy_s(m_nid.szInfoTitle, _T("定点提醒到了！"));
                        _tcscpy_s(m_nid.szInfo, finalMsg.Left(255)); // 气泡最大255字符
                        m_nid.dwInfoFlags = NIIF_INFO;
                        Shell_NotifyIcon(NIM_MODIFY, &m_nid);
                    } else {
                        // 非系统通知模式：判断锁屏和弹窗阻塞
                        if (IsDesktopLocked()) continue; // 锁屏/未登录跳过
                        if (m_bIsMsgBoxActive) continue; // 上个弹窗没关跳过

                        m_bIsMsgBoxActive = true; // 标记弹窗开启
                        
                        UINT flags = MB_OK | MB_ICONEXCLAMATION;
                        if (g_Config.nNotifyMode == 2) {
                            flags |= MB_SYSTEMMODAL | MB_TOPMOST; // 霸屏模态
                        } else {
                            flags |= MB_TOPMOST; // 一般窗口置顶
                        }

                        MessageBox(finalMsg, _T("定点提醒"), flags);
                        
                        m_bIsMsgBoxActive = false; // 标记弹窗关闭
                    }
                }
            }
        }
    }
    CDialog::OnTimer(nIDEvent);
}

bool CReminderDlg::MatchCronPart(CString part, int value) {
    if (part == _T("*") || part == _T("?")) return true;
    int curPos = 0;
    CString subPart = part.Tokenize(_T(","), curPos);
    while (subPart != _T("")) {
        int slashPos = subPart.Find(_T('/'));
        if (slashPos != -1) {
            CString rangeStr = subPart.Left(slashPos);
            int step = _ttoi(subPart.Mid(slashPos + 1));
            if (step > 0) {
                if ((rangeStr == _T("*") || rangeStr == _T("?")) && value % step == 0) return true;
                else {
                    int dashPos = rangeStr.Find(_T('-'));
                    if (dashPos != -1) {
                        int start = _ttoi(rangeStr.Left(dashPos)), end = _ttoi(rangeStr.Mid(dashPos + 1));
                        if (value >= start && value <= end && (value - start) % step == 0) return true;
                    }
                }
            }
        } else {
            int dashPos = subPart.Find(_T('-'));
            if (dashPos != -1) {
                int start = _ttoi(subPart.Left(dashPos)), end = _ttoi(subPart.Mid(dashPos + 1));
                if (value >= start && value <= end) return true;
            } else if (_ttoi(subPart) == value) return true;
        }
        subPart = part.Tokenize(_T(","), curPos);
    }
    return false;
}

bool CReminderDlg::CheckCronParsed(const std::vector<CString>& parts, CTime now) {
    if (parts.size() != 6) return false; 
    int dayOfWeek = now.GetDayOfWeek() - 1; 
    return MatchCronPart(parts[0], now.GetSecond()) && 
           MatchCronPart(parts[1], now.GetMinute()) &&
           MatchCronPart(parts[2], now.GetHour()) && 
           MatchCronPart(parts[3], now.GetDay()) &&
           MatchCronPart(parts[4], now.GetMonth()) && 
           MatchCronPart(parts[5], dayOfWeek);
}

bool CReminderDlg::CheckCron(CString strCron, CTime now) {
    return CheckCronParsed(ParseCronFields(strCron), now);
}
