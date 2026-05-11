// Reminder.cpp : 定义应用程序的类行为。
//

#include "stdafx.h"
#include "Reminder.h"
#include "ReminderDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CReminderApp

BEGIN_MESSAGE_MAP(CReminderApp, CWinApp)
	ON_COMMAND(ID_HELP, &CWinApp::OnHelp)
END_MESSAGE_MAP()


// CReminderApp 构造

CReminderApp::CReminderApp()
{
	// TODO: 在此处添加构造代码，
	// 将所有重要的初始化放置在 InitInstance 中
}


// 唯一的一个 CReminderApp 对象

CReminderApp theApp;


// CReminderApp 初始化

BOOL CReminderApp::InitInstance()
{
	// ========================================================
    // 新增：单实例运行控制 (互斥量检测)
    // ========================================================
    // 创建一个全局唯一的互斥量名称
    HANDLE hMutex = ::CreateMutex(NULL, FALSE, _T("MyReminderApp_Unique_Instance_Mutex_2023"));
    if (hMutex != NULL && GetLastError() == ERROR_ALREADY_EXISTS)
    {
        // 发现已经有一个实例在运行了！
        
        // 尝试寻找已经运行的主窗口
        // 【注意】：这里的 _T("定点提醒") 是您主窗口的标题。
        // 如果您的对话框左上角标题叫别的名字（比如 "Reminder"），请将这里改成对应的名字！
        HWND hWndOld = ::FindWindow(NULL, _T("Reminder")); 
        
        if (hWndOld != NULL)
        {
            // 如果窗口处于隐藏状态（比如最小化到托盘了），则恢复显示
            if (!::IsWindowVisible(hWndOld) || ::IsIconic(hWndOld)) 
            {
                ::ShowWindow(hWndOld, SW_RESTORE);
            }
            // 将已经运行的窗口强制拉到屏幕最前面
            ::SetForegroundWindow(hWndOld);
        }
        
        // 释放句柄并直接退出当前新启动的进程
        CloseHandle(hMutex);
        return FALSE; 
    }
    // ========================================================

    // ... 下面保留您原本的 InitInstance 代码 ...
	// 如果一个运行在 Windows XP 上的应用程序清单指定要
	// 使用 ComCtl32.dll 版本 6 或更高版本来启用可视化方式，
	//则需要 InitCommonControlsEx()。否则，将无法创建窗口。
	INITCOMMONCONTROLSEX InitCtrls;
	InitCtrls.dwSize = sizeof(InitCtrls);
	// 将它设置为包括所有要在应用程序中使用的
	// 公共控件类。
	InitCtrls.dwICC = ICC_WIN95_CLASSES;
	InitCommonControlsEx(&InitCtrls);

	CWinApp::InitInstance();

	AfxEnableControlContainer();

	// 标准初始化
	// 如果未使用这些功能并希望减小
	// 最终可执行文件的大小，则应移除下列
	// 不需要的特定初始化例程
	// 更改用于存储设置的注册表项
	// TODO: 应适当修改该字符串，
	// 例如修改为公司或组织名
	SetRegistryKey(_T("应用程序向导生成的本地应用程序"));

	CReminderDlg dlg;
	m_pMainWnd = &dlg;
	INT_PTR nResponse = dlg.DoModal();
	if (nResponse == IDOK)
	{
		// TODO: 在此放置处理何时用
		//  “确定”来关闭对话框的代码
	}
	else if (nResponse == IDCANCEL)
	{
		// TODO: 在此放置处理何时用
		//  “取消”来关闭对话框的代码
	}

	// 由于对话框已关闭，所以将返回 FALSE 以便退出应用程序，
	//  而不是启动应用程序的消息泵。
	return FALSE;
}
