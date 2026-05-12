#pragma once
#include <vector>
#include <locale.h>

struct CReminderItem {
    CString strStartTime;
    CString strCron;
    CString strMessage;

    bool bEnabled; // 启用/停用状态
    // 增加一个构造函数，新建时默认启用
    CReminderItem() : bEnabled(true) {}
};

struct CAppConfig {
    BOOL bAutoStart;
    BOOL bCloseToTray;
    BOOL bStartMinimized;
    int nNotifyMode; // 0=系统通知, 1=一般窗口, 2=霸屏模态
    
    std::vector<CReminderItem> reminders;

    CAppConfig() {
        bAutoStart = FALSE;
        bCloseToTray = TRUE;
        bStartMinimized = FALSE;
        nNotifyMode = 0; // 默认系统通知
    }
};

extern CAppConfig g_Config;

class CConfigManager {
public:
    static CString GetConfigPath() {
        TCHAR szPath[MAX_PATH];
        GetModuleFileName(NULL, szPath, MAX_PATH);
        CString strPath(szPath);
        int pos = strPath.ReverseFind(_T('\\'));
        return strPath.Left(pos) + _T("\\config.json");
    }

    static CString EscapeJson(CString str) {
        str.Replace(_T("\\"), _T("\\\\"));
        str.Replace(_T("\""), _T("\\\""));
        str.Replace(_T("\r"), _T(""));
        str.Replace(_T("\n"), _T("\\n"));
        return str;
    }

    static CString UnescapeJson(CString str) {
        str.Replace(_T("\\n"), _T("\n"));
        str.Replace(_T("\\\""), _T("\""));
        str.Replace(_T("\\\\"), _T("\\"));
        return str;
    }

    static void LoadConfig() {
        _tsetlocale(LC_ALL, _T(""));
        g_Config.reminders.clear();
        CStdioFile file;
        if (file.Open(GetConfigPath(), CFile::modeRead | CFile::typeText)) {
            CString strLine;
            while (file.ReadString(strLine)) {
                if (strLine.Find(_T("\"autoStart\": 1")) != -1) g_Config.bAutoStart = TRUE;
                if (strLine.Find(_T("\"closeToTray\": 1")) != -1) g_Config.bCloseToTray = TRUE;
                if (strLine.Find(_T("\"startMinimized\": 1")) != -1) g_Config.bStartMinimized = TRUE;
                
                // 读取提醒模式
                if (strLine.Find(_T("\"notifyMode\":")) != -1) {
                    int pos = strLine.Find(_T(":")) + 1;
                    g_Config.nNotifyMode = _ttoi(strLine.Mid(pos));
                }

                if (strLine.Find(_T("\"start\":")) != -1) {
                    CReminderItem item;
                    int startPos = strLine.Find(_T("\"start\": \"")) + 10;
                    int endPos = strLine.Find(_T("\""), startPos);
                    if (startPos >= 10 && endPos > startPos) item.strStartTime = strLine.Mid(startPos, endPos - startPos);

                    int cronPos = strLine.Find(_T("\"cron\": \"")) + 9;
                    int cronEnd = strLine.Find(_T("\""), cronPos);
                    if (cronPos >= 9 && cronEnd > cronPos) item.strCron = strLine.Mid(cronPos, cronEnd - cronPos);

                    int msgPos = strLine.Find(_T("\"msg\": \"")) + 8;
                    //int msgEnd = strLine.ReverseFind(_T('"'));
					int msgEnd = strLine.Find(_T("\""), msgPos);
                    
                    if (msgPos >= 8 && msgEnd > msgPos) item.strMessage = UnescapeJson(strLine.Mid(msgPos, msgEnd - msgPos));

                    // 【新增：读取 enabled 状态】
                    int enabledPos = strLine.Find(_T("\"enabled\":"));
                    if (enabledPos != -1) {
                        int valPos = strLine.Find(_T(":"), enabledPos) + 1;
                        item.bEnabled = (_ttoi(strLine.Mid(valPos)) != 0); // 1为true，0为false
                    } else {
                        item.bEnabled = true; // 兼容老版本的配置文件，没有该字段默认启用
                    }

                    g_Config.reminders.push_back(item);
                }
            }
            file.Close();
        }
    }

    static void SaveConfig() {
        _tsetlocale(LC_ALL, _T(""));
        CStdioFile file;
        if (file.Open(GetConfigPath(), CFile::modeCreate | CFile::modeWrite | CFile::typeText)) {
            CString strContent;
            strContent.Format(_T("{\n  \"autoStart\": %d,\n  \"closeToTray\": %d,\n  \"startMinimized\": %d,\n  \"notifyMode\": %d,\n  \"reminders\": [\n"),
                g_Config.bAutoStart ? 1 : 0, g_Config.bCloseToTray ? 1 : 0, g_Config.bStartMinimized ? 1 : 0, g_Config.nNotifyMode);
            
            for (size_t i = 0; i < g_Config.reminders.size(); ++i) {
                CString item;
                // 【修改：将 enabled 状态一起写入 json】
                item.Format(_T("    {\"start\": \"%s\", \"cron\": \"%s\", \"msg\": \"%s\", \"enabled\": %d}%s\n"),
                    (LPCTSTR)g_Config.reminders[i].strStartTime, 
                    (LPCTSTR)g_Config.reminders[i].strCron,
                    (LPCTSTR)EscapeJson(g_Config.reminders[i].strMessage), 
                    g_Config.reminders[i].bEnabled ? 1 : 0, // 写入 1 或 0
                    (i == g_Config.reminders.size() - 1) ? _T("") : _T(","));
                strContent += item;
            }
            strContent += _T("  ]\n}\n");
            file.WriteString(strContent);
            file.Close();
        }
    }
};
