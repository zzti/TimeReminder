#pragma once
#include <vector>
#include <locale.h> // 【关键】必须包含此头文件以处理中文写入

struct CReminderItem {
    CString strStartTime;
    CString strCron;
    CString strMessage;
};

struct CAppConfig {
    BOOL bAutoStart;
    BOOL bCloseToTray;
    BOOL bStartMinimized;
    std::vector<CReminderItem> reminders;

    CAppConfig() {
        bAutoStart = FALSE;
        bCloseToTray = TRUE;
        bStartMinimized = FALSE;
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

    // 新增：JSON 字符串安全转义，防止双引号或换行符破坏 JSON 格式
    static CString EscapeJson(CString str) {
        str.Replace(_T("\\"), _T("\\\\"));
        str.Replace(_T("\""), _T("\\\""));
        str.Replace(_T("\r"), _T(""));
        str.Replace(_T("\n"), _T("\\n"));
        return str;
    }

    // 新增：JSON 字符串反转义，读取时还原真实的换行符和双引号
    static CString UnescapeJson(CString str) {
        str.Replace(_T("\\n"), _T("\n"));
        str.Replace(_T("\\\""), _T("\""));
        str.Replace(_T("\\\\"), _T("\\"));
        return str;
    }

    static void LoadConfig() {
        // 【关键修复】设置本地化为系统默认（支持中文），防止 CStdioFile 读取中文失败
        _tsetlocale(LC_ALL, _T(""));

        g_Config.reminders.clear();
        CStdioFile file;
        if (file.Open(GetConfigPath(), CFile::modeRead | CFile::typeText)) {
            CString strLine;
            while (file.ReadString(strLine)) {
                if (strLine.Find(_T("\"autoStart\": 1")) != -1) g_Config.bAutoStart = TRUE;
                if (strLine.Find(_T("\"closeToTray\": 1")) != -1) g_Config.bCloseToTray = TRUE;
                if (strLine.Find(_T("\"startMinimized\": 1")) != -1) g_Config.bStartMinimized = TRUE;

                if (strLine.Find(_T("\"start\":")) != -1) {
                    CReminderItem item;
                    
                    int startPos = strLine.Find(_T("\"start\": \"")) + 10;
                    int endPos = strLine.Find(_T("\""), startPos);
                    if (startPos >= 10 && endPos > startPos)
                        item.strStartTime = strLine.Mid(startPos, endPos - startPos);

                    int cronPos = strLine.Find(_T("\"cron\": \"")) + 9;
                    int cronEnd = strLine.Find(_T("\""), cronPos);
                    if (cronPos >= 9 && cronEnd > cronPos)
                        item.strCron = strLine.Mid(cronPos, cronEnd - cronPos);

                    // 使用 ReverseFind 避免消息内容中包含转义引号导致截断
                    int msgPos = strLine.Find(_T("\"msg\": \"")) + 8;
                    int msgEnd = strLine.ReverseFind(_T('"'));
                    if (msgPos >= 8 && msgEnd > msgPos)
                        item.strMessage = UnescapeJson(strLine.Mid(msgPos, msgEnd - msgPos));

                    g_Config.reminders.push_back(item);
                }
            }
            file.Close();
        }
    }

    static void SaveConfig() {
        // 【关键修复】设置本地化为系统默认（支持中文），防止 CStdioFile 写入中文时发生截断
        _tsetlocale(LC_ALL, _T(""));

        CStdioFile file;
        if (file.Open(GetConfigPath(), CFile::modeCreate | CFile::modeWrite | CFile::typeText)) {
            CString strContent;
            strContent.Format(_T("{\n  \"autoStart\": %d,\n  \"closeToTray\": %d,\n  \"startMinimized\": %d,\n  \"reminders\": [\n"),
                g_Config.bAutoStart ? 1 : 0, g_Config.bCloseToTray ? 1 : 0, g_Config.bStartMinimized ? 1 : 0);
            
            for (size_t i = 0; i < g_Config.reminders.size(); ++i) {
                CString item;
                item.Format(_T("    {\"start\": \"%s\", \"cron\": \"%s\", \"msg\": \"%s\"}%s\n"),
                    (LPCTSTR)g_Config.reminders[i].strStartTime,
                    (LPCTSTR)g_Config.reminders[i].strCron,
                    (LPCTSTR)EscapeJson(g_Config.reminders[i].strMessage), // 写入时使用安全转义
                    (i == g_Config.reminders.size() - 1) ? _T("") : _T(","));
                strContent += item;
            }
            strContent += _T("  ]\n}\n");
            file.WriteString(strContent);
            file.Close();
        }
    }
};
