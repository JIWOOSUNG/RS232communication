#pragma once
#include <Ws2tcpip.h>   // InetPton
#pragma comment(lib, "Ws2_32.lib")


class CRS232SwitchLEDMonitorDlg : public CDialogEx
{
public:
	CRS232SwitchLEDMonitorDlg(CWnd* pParent = nullptr);

#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_RS232_SWITCH_LED_MONITOR_DIALOG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);

protected:
	HICON m_hIcon;
	CComboBox m_cbComPort;

	HANDLE m_hCom;
	BOOL   m_bComOpen;
	BYTE   m_ledState;

	// 바코드용 COM
	HANDLE m_hComBarcode;
	BOOL   m_bBarcodeOpen;
	CWinThread* m_pBarcodeThread;
	BOOL   m_bBarcodeThreadRun;
	CComboBox m_cbBarcodeCom;
	CListCtrl m_listBarcode;
	int m_nBarcodeIndex;

	// RS232_Switch_LED_MonitorDlg.h (멤버 함수 선언)
	CString GetIniPath();
	void LoadIni();
	void SaveIni();

	enum COMM_TYPE
	{
		COMM_RS232 = 0,
		COMM_UDP
	};

	COMM_TYPE m_commType;

	// UDP
	SOCKET m_udpSocket;
	SOCKADDR_IN m_udpBoardAddr;
	BOOL m_bUdpOpen;

	// UDP 수신 쓰레드
	CWinThread* m_pUdpThread;
	BOOL          m_bUdpThreadRun;

	CWinThread* m_pUdpPollThread;
	BOOL        m_bUdpPollRun;
	static UINT UdpPollThread(LPVOID pParam);


	static UINT UdpRecvThread(LPVOID pParam);

	void CRS232SwitchLEDMonitorDlg::OnBnClickedBtnRs232();
	void CRS232SwitchLEDMonitorDlg::OnBnClickedBtnUdp();
	void CRS232SwitchLEDMonitorDlg::InitUdp();
	void CRS232SwitchLEDMonitorDlg::SendUdpPacket();

	CWinThread* m_pThread;
	BOOL        m_bThreadRun;
	static UINT CommThread(LPVOID pParam);
	static UINT BarcodeThread(LPVOID pParam);
	LRESULT CRS232SwitchLEDMonitorDlg::OnBarcodeReceived(WPARAM, LPARAM lParam);

	void ProcessPacket(CByteArray& packet);
	void DebugPrintPacket(CString title, CByteArray& packet);
	void CRS232SwitchLEDMonitorDlg::SendPollPacket();

	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnDestroy();

	DECLARE_MESSAGE_MAP()

public:
	afx_msg void OnBnClickedBtnCom();
	afx_msg void OnBnClickedChkLed1();
	afx_msg void OnBnClickedChkLed2();
	afx_msg void OnBnClickedChkLed3();
	afx_msg void OnBnClickedChkLed4();
	afx_msg void OnCbnSelchangeCbComport();

	void InitComPortList();
	void SendLedPacket();
	void MakePacket(const char* cmdAscii, const char* payloadAscii, int payloadLen, CByteArray& packet);
	afx_msg void OnEnChangeEdit1();
	afx_msg void OnEnChangeEditBarcode();
	afx_msg void OnBnClickedBtnBarcodeCom();
	afx_msg void OnLvnItemchangedListBarcode(NMHDR* pNMHDR, LRESULT* pResult);
};