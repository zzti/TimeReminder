#pragma once
#include <vector>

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

    static void SaveConfig() {
        CStdioFile file;
        if (file.Open(GetConfigPath(), CFile::modeCreate | CFile::modeWrite | CFile::typeText)) {
            CString strJson;
            strJson.Format(_T("{\n  \"autoStart\": %d,\n  \"closeToTray\": %d,\n  \"startMinimized\": %d,\n  \"reminders\": [\n"),
                g_Config.bAutoStart, g_Config.bCloseToTray, g_Config.bStartMinimized);
            
            for (size_t i = 0; i < g_Config.reminders.size(); ++i) {
                CString item;
                item.Format(_T("    {\"start\": \"%s\", \"cron\": \"%s\", \"msg\": \"%s\"}%s\n"),
                    g_Config.reminders[i].strStartTime, g_Config.reminders[i].strCron, g_Config.reminders[i].strMessage,
                    (i == g_Config.reminders.size() - 1) ? _T("") : _T(","));
                strJson += item;
            }
            strJson += _T("  ]\n}");
            file.WriteString(strJson);
            file.Close();
        }
    }

    static void LoadConfig() {
        CStdioFile file;
        if (file.Open(GetConfigPath(), CFile::modeRead | CFile::typeText)) {
            CString strContent, strLine;
            while (file.ReadString(strLine)) strContent += strLine;
            file.Close();

            g_Config.bAutoStart = (strContent.Find(_T("\"autoStart\": 1")) != -1);
            g_Config.bCloseToTray = (strContent.Find(_T("\"closeToTray\": 1")) != -1);
            g_Config.bStartMinimized = (strContent.Find(_T("\"startMinimized\": 1")) != -1);

            int nStart = strContent.Find(_T("\"reminders\": ["));
            if (nStart != -1) {
                int pos = nStart;
                while ((pos = strContent.Find(_T("{"), pos)) != -1) {
                    int endPos = strContent.Find(_T("}"), pos);
                    if (endPos == -1) break;
                    CString strItem = strContent.Mid(pos, endPos - pos);
                    
                    CReminderItem item;
                    item.strStartTime = ExtractString(strItem, _T("\"start\": \""));
                    item.strCron = ExtractString(strItem, _T("\"cron\": \""));
                    item.strMessage = ExtractString(strItem, _T("\"msg\": \""));
                    g_Config.reminders.push_back(item);
                    pos = endPos + 1;
                }
            }
        }
    }

private:
    static CString ExtractString(CString source, CString key) {
        int pos = source.Find(key);
        if (pos == -1) return _T("");
        pos += key.GetLength();
        int endPos = source.Find(_T("\""), pos);
        if (endPos == -1) return _T("");
        return source.Mid(pos, endPos - pos);
    }
};
