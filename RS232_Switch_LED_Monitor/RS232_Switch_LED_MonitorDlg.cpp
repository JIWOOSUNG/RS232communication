// [RS232_Switch_LED_MonitorDlg.cpp 전체]

#include "pch.h"
#include "framework.h"
#include "RS232_Switch_LED_Monitor.h"
#include "RS232_Switch_LED_MonitorDlg.h"
#include "afxdialogex.h"
#include <Ws2tcpip.h>
#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CRS232SwitchLEDMonitorDlg 대화 상자
// 생성자 , 가장 먼저 실행되는 코드, 멤버변수 초기화
CRS232SwitchLEDMonitorDlg::CRS232SwitchLEDMonitorDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_RS232_SWITCH_LED_MONITOR_DIALOG, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
	m_hCom = INVALID_HANDLE_VALUE;
	m_bComOpen = FALSE;
	m_pThread = nullptr;
	m_bThreadRun = FALSE;
	m_ledState = 0x00;

	m_commType = COMM_RS232;

	m_udpSocket = INVALID_SOCKET;
	m_bUdpOpen = FALSE;
	m_pUdpThread = nullptr;
	m_bUdpThreadRun = FALSE;
	m_pUdpPollThread = nullptr;
	m_bUdpPollRun = FALSE;
}

void CRS232SwitchLEDMonitorDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_CB_COMPORT, m_cbComPort);
	DDX_Control(pDX, IDC_CB_BARCODE_COM, m_cbBarcodeCom);
	DDX_Control(pDX, IDC_LIST_BARCODE, m_listBarcode);
}

BEGIN_MESSAGE_MAP(CRS232SwitchLEDMonitorDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_DESTROY()
	ON_CBN_SELCHANGE(IDC_CB_COMPORT, &CRS232SwitchLEDMonitorDlg::OnCbnSelchangeCbComport)
	ON_BN_CLICKED(IDC_BTN_COM, &CRS232SwitchLEDMonitorDlg::OnBnClickedBtnCom)
	ON_BN_CLICKED(IDC_CHK_LED1, &CRS232SwitchLEDMonitorDlg::OnBnClickedChkLed1)
	ON_BN_CLICKED(IDC_CHK_LED2, &CRS232SwitchLEDMonitorDlg::OnBnClickedChkLed2)
	ON_BN_CLICKED(IDC_CHK_LED3, &CRS232SwitchLEDMonitorDlg::OnBnClickedChkLed3)
	ON_BN_CLICKED(IDC_CHK_LED4, &CRS232SwitchLEDMonitorDlg::OnBnClickedChkLed4)
	ON_MESSAGE(WM_USER + 100, &CRS232SwitchLEDMonitorDlg::OnBarcodeReceived)
	ON_BN_CLICKED(IDC_BTN_BARCODE_COM, &CRS232SwitchLEDMonitorDlg::OnBnClickedBtnBarcodeCom)
	ON_BN_CLICKED(IDC_BTN_RS232, &CRS232SwitchLEDMonitorDlg::OnBnClickedBtnRs232)
	ON_BN_CLICKED(IDC_BTN_UDP, &CRS232SwitchLEDMonitorDlg::OnBnClickedBtnUdp)
END_MESSAGE_MAP()

BOOL CRS232SwitchLEDMonitorDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 시스템 메뉴에 "정보..." 메뉴 항목을 추가합니다.
	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != nullptr)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		if (bNameValid)
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	SetIcon(m_hIcon, TRUE);			// 큰 아이콘을 설정합니다.
	SetIcon(m_hIcon, FALSE);		// 작은 아이콘을 설정합니다.

	InitComPortList();

	// 🔹 ListCtrl 스타일
	m_listBarcode.SetExtendedStyle(
		LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

	// 🔹 컬럼 추가
	m_listBarcode.InsertColumn(0, _T("No"), LVCFMT_CENTER, 50);
	m_listBarcode.InsertColumn(1, _T("Time"), LVCFMT_CENTER, 150);
	m_listBarcode.InsertColumn(2, _T("Barcode"), LVCFMT_LEFT, 300);


	m_nBarcodeIndex = 1;

	LoadIni();

	return TRUE;
}

// ✅ LNK2001 방지를 위한 시스템 명령 핸들러
void CRS232SwitchLEDMonitorDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		// CAboutDlg를 호출하거나 처리 (생략 가능)
	}
	else
	{
		CDialogEx::OnSysCommand(nID, lParam);
	}
}

void CRS232SwitchLEDMonitorDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this);
		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

HCURSOR CRS232SwitchLEDMonitorDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CRS232SwitchLEDMonitorDlg::DebugPrintPacket(CString title, CByteArray& packet)
{
	CString strLog, strHex;
	strLog.Format(_T("[%s] "), title);
	for (int i = 0; i < packet.GetSize(); i++) {
		strHex.Format(_T("%02X "), (BYTE)packet.GetAt(i));
		strLog += strHex;
	}
	strLog += _T("\n");
	OutputDebugString(strLog);
}




void CRS232SwitchLEDMonitorDlg::InitComPortList()
{
	m_cbComPort.ResetContent();
	m_cbBarcodeCom.ResetContent();

	for (int i = 1; i <= 20; i++)
	{
		CString str;
		str.Format(_T("COM%d"), i);

		m_cbComPort.AddString(str);
		m_cbBarcodeCom.AddString(str);
	}

	m_cbComPort.SetCurSel(0);
	m_cbBarcodeCom.SetCurSel(0);
}

// COM 포트 열기/닫기 토글 기능
void CRS232SwitchLEDMonitorDlg::OnBnClickedBtnCom()
{
	if (m_bComOpen) // 현재 연결된 상태 -> 연결 끊기
	{
		// 1. 수신 쓰레드 종료
		m_bThreadRun = FALSE;
		if (m_pThread) {
			WaitForSingleObject(m_pThread->m_hThread, 1000);
			m_pThread = nullptr;
		}

		// 2. 포트 핸들 닫기
		if (m_hCom != INVALID_HANDLE_VALUE) {
			CloseHandle(m_hCom);
			m_hCom = INVALID_HANDLE_VALUE;
		}

		m_bComOpen = FALSE;

		// 3. UI 업데이트
		GetDlgItem(IDC_BTN_COM)->SetWindowText(_T("COM OPEN")); // 버튼 텍스트 변경
		m_cbComPort.EnableWindow(TRUE); // 콤보박스 활성화

		AfxMessageBox(_T("COM 포트 연결이 해제되었습니다."));
	}
	else // 현재 닫힌 상태 -> 연결
	{
		int sel = m_cbComPort.GetCurSel();
		CString strCom;
		m_cbComPort.GetLBText(sel, strCom);
		CString comName;
		comName.Format(_T("\\\\.\\%s"), strCom);

		m_hCom = CreateFile(comName, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

		if (m_hCom == INVALID_HANDLE_VALUE) {
			AfxMessageBox(_T("포트를 열 수 없습니다. (사용 중이거나 존재하지 않음)"));
			return;
		}

		// 통신 설정 (BaudRate, 패리티, 바이트사이즈, stop)
		DCB dcb = { 0 }; dcb.DCBlength = sizeof(DCB);
		GetCommState(m_hCom, &dcb);
		dcb.BaudRate = CBR_115200;
		dcb.ByteSize = 8;
		dcb.Parity = NOPARITY;
		dcb.StopBits = ONESTOPBIT;
		SetCommState(m_hCom, &dcb);

		COMMTIMEOUTS timeouts = { 0 };
		timeouts.ReadIntervalTimeout = MAXDWORD;
		SetCommTimeouts(m_hCom, &timeouts);

		// 쓰레드 시작
		m_bComOpen = TRUE;
		m_bThreadRun = TRUE;
		m_pThread = AfxBeginThread(CommThread, this);

		// 4. UI 업데이트 및 메시지 박스
		GetDlgItem(IDC_BTN_COM)->SetWindowText(_T("COM CLOSE")); // 버튼 텍스트 변경
		m_cbComPort.EnableWindow(FALSE); // 연결 중에는 포트 변경 불가

		AfxMessageBox(strCom + _T(" 포트가 성공적으로 연결되었습니다."));
	}
}

UINT CRS232SwitchLEDMonitorDlg::CommThread(LPVOID pParam)
{
	CRS232SwitchLEDMonitorDlg* pDlg = (CRS232SwitchLEDMonitorDlg*)pParam;
	BYTE rx; DWORD dwRead;
	CByteArray packet;
	BOOL bStart = FALSE;

	while (pDlg->m_bThreadRun)
	{
		// 🔹 1️⃣ 폴링 송신 (PC → 보드)
		pDlg->SendPollPacket();

		DWORD startTick = GetTickCount();

		// 🔹 2️⃣ 응답 수신 대기 (약 50ms)
		while (GetTickCount() - startTick < 10)
		{
			if (ReadFile(pDlg->m_hCom, &rx, 1, &dwRead, NULL) && dwRead > 0)
			{
				if (rx == 0x02) {
					bStart = TRUE;
					packet.RemoveAll();
					packet.Add(rx);
				}
				else if (bStart)
				{
					packet.Add(rx);
					if (rx == 0x03)
					{
						pDlg->DebugPrintPacket(_T("RX"), packet);
						pDlg->ProcessPacket(packet);
						bStart = FALSE;
						break;
					}
				}
			}
			else Sleep(1);
		}

		// 🔹 3️⃣ 폴링 주기 (10ms)
		Sleep(10);
	}
	return 0;
}


void CRS232SwitchLEDMonitorDlg::ProcessPacket(CByteArray& packet)
{
	if (packet.GetSize() < 14) return;

	if (packet.GetAt(3) == '0' && packet.GetAt(4) == 'E') {
		char szData[3] = { (char)packet.GetAt(10), (char)packet.GetAt(11), 0 };
		BYTE swVal = (BYTE)strtol(szData, NULL, 16);

		// 체크박스 반전 해결
		swVal = ~swVal;

		HWND hWnd = this->m_hWnd;
		if (hWnd) {
			::SendMessage(::GetDlgItem(hWnd, IDC_CHK_SW1), BM_SETCHECK, (swVal & 0x01) ? BST_CHECKED : BST_UNCHECKED, 0);
			::SendMessage(::GetDlgItem(hWnd, IDC_CHK_SW2), BM_SETCHECK, (swVal & 0x02) ? BST_CHECKED : BST_UNCHECKED, 0);
			::SendMessage(::GetDlgItem(hWnd, IDC_CHK_SW3), BM_SETCHECK, (swVal & 0x04) ? BST_CHECKED : BST_UNCHECKED, 0);
			::SendMessage(::GetDlgItem(hWnd, IDC_CHK_SW4), BM_SETCHECK, (swVal & 0x08) ? BST_CHECKED : BST_UNCHECKED, 0);
		}
	}
}

void CRS232SwitchLEDMonitorDlg::MakePacket(const char* cmdAscii, const char* payloadAscii, int payloadLen, CByteArray& packet)
{
	packet.RemoveAll();
	packet.Add(0x02);
	packet.Add('0');
	packet.Add('1');
	packet.Add(cmdAscii[0]);
	packet.Add(cmdAscii[1]);

	char lenStr[5]; sprintf_s(lenStr, "%04d", payloadLen);
	for (int i = 0; i < 4; i++)
		packet.Add(lenStr[i]);
	for (int i = 0; i < payloadLen; i++)
		packet.Add(payloadAscii[i]);

	WORD sum = 0;
	for (int i = 3; i < packet.GetSize(); i++)
		sum += (BYTE)packet.GetAt(i);
	char sumStr[3];
	sprintf_s(sumStr, "%02X", sum & 0xFF);
	packet.Add(sumStr[0]);
	packet.Add(sumStr[1]);
	packet.Add(0x03);
}

void CRS232SwitchLEDMonitorDlg::SendLedPacket()
{
	if (m_commType == COMM_RS232)
	{
		if (!m_bComOpen) return;

		char payload[3];
		sprintf_s(payload, "%02X", m_ledState);
		CByteArray packet;
		MakePacket("0E", payload, 2, packet);

		DWORD dwWritten;
		WriteFile(m_hCom, packet.GetData(), packet.GetSize(), &dwWritten, NULL);
	}
	else if (m_commType == COMM_UDP)
	{
		SendUdpPacket();
	}
}

void CRS232SwitchLEDMonitorDlg::SendUdpPacket()
{
	if (!m_bUdpOpen) return;

	char payload[3];
	sprintf_s(payload, "%02X", m_ledState);

	CByteArray packet;
	MakePacket("0E", payload, 2, packet);

	sendto(
		m_udpSocket,
		(const char*)packet.GetData(),
		packet.GetSize(),
		0,
		(SOCKADDR*)&m_udpBoardAddr,
		sizeof(m_udpBoardAddr)
	);
}



void CRS232SwitchLEDMonitorDlg::SendPollPacket()
{
	if (m_commType == COMM_RS232)
	{
		if (!m_bComOpen) return;
		// LED 값 유지
		char payload[3];
		sprintf_s(payload, "%02X", m_ledState);

		CByteArray packet;
		MakePacket("0E", payload, 2, packet);

		DebugPrintPacket(_T("POLL TX"), packet);

		DWORD dwWritten;
		WriteFile(m_hCom, packet.GetData(), packet.GetSize(), &dwWritten, NULL);
	}
	else if (m_commType == COMM_UDP)
	{
		SendUdpPacket();
	}
}

void CRS232SwitchLEDMonitorDlg::OnBnClickedChkLed1() {
	if (((CButton*)GetDlgItem(IDC_CHK_LED1))->GetCheck())
		m_ledState |= 0x01;
	else
		m_ledState &= ~0x01;
	SendLedPacket();
}
void CRS232SwitchLEDMonitorDlg::OnBnClickedChkLed2() {
	if (((CButton*)GetDlgItem(IDC_CHK_LED2))->GetCheck())
		m_ledState |= 0x02;
	else
		m_ledState &= ~0x02;
	SendLedPacket();
}
void CRS232SwitchLEDMonitorDlg::OnBnClickedChkLed3() {
	if (((CButton*)GetDlgItem(IDC_CHK_LED3))->GetCheck())
		m_ledState |= 0x04;
	else
		m_ledState &= ~0x04;
	SendLedPacket();
}
void CRS232SwitchLEDMonitorDlg::OnBnClickedChkLed4() {
	if (((CButton*)GetDlgItem(IDC_CHK_LED4))->GetCheck())
		m_ledState |= 0x08;
	else
		m_ledState &= ~0x08;
	SendLedPacket();
}

void CRS232SwitchLEDMonitorDlg::OnCbnSelchangeCbComport() {
	if (m_bComOpen) {
		m_bThreadRun = FALSE;
		if (m_pThread)
			WaitForSingleObject(m_pThread->m_hThread, 500);
		CloseHandle(m_hCom);
		m_hCom = INVALID_HANDLE_VALUE;
		m_bComOpen = FALSE;
		GetDlgItem(IDC_BTN_COM)->EnableWindow(TRUE);
	}
}

void CRS232SwitchLEDMonitorDlg::OnDestroy() {
	m_bThreadRun = FALSE;
	if (m_pThread)
		WaitForSingleObject(m_pThread->m_hThread, 1000);
	if (m_bComOpen)
	{
		m_ledState = 0x00; SendLedPacket();
		Sleep(50);
		CloseHandle(m_hCom);
	}

	if (m_bUdpOpen)
	{
		// 🔥 Poll 쓰레드 종료
		m_bUdpPollRun = FALSE;
		if (m_pUdpPollThread)
			WaitForSingleObject(m_pUdpPollThread->m_hThread, 1000);

		m_bUdpThreadRun = FALSE;
		if (m_pUdpThread)
			WaitForSingleObject(m_pUdpThread->m_hThread, 1000);

		closesocket(m_udpSocket);
		WSACleanup();
	}

	SaveIni();

	CDialogEx::OnDestroy();
}




UINT CRS232SwitchLEDMonitorDlg::BarcodeThread(LPVOID pParam)
{
	CRS232SwitchLEDMonitorDlg* pDlg =
		(CRS232SwitchLEDMonitorDlg*)pParam;

	char ch;
	DWORD dwRead;
	CString barcode;

	while (pDlg->m_bBarcodeThreadRun)
	{
		if (ReadFile(pDlg->m_hComBarcode, &ch, 1, &dwRead, NULL) && dwRead)
		{
			// 대부분 바코드 스캐너는 CR/LF로 끝남
			if (ch == '\r' || ch == '\n')
			{
				if (!barcode.IsEmpty())
				{
					// UI 스레드로 전달
					::PostMessage(
						pDlg->m_hWnd,
						WM_USER + 100,
						0,
						(LPARAM)new CString(barcode)
					);
					barcode.Empty();
				}
			}
			else
			{
				barcode += ch;
			}
		}
		else
		{
			Sleep(1);
		}
	}
	return 0;
}

LRESULT CRS232SwitchLEDMonitorDlg::OnBarcodeReceived(WPARAM, LPARAM lParam)
{
	CString* pStr = (CString*)lParam;
	if (!pStr) return 0;

	int nRow = m_listBarcode.GetItemCount();

	// 1️⃣ No
	CString strNo;
	strNo.Format(_T("%d"), m_nBarcodeIndex++);
	m_listBarcode.InsertItem(nRow, strNo);

	// 2️⃣ Time (현재 시간)
	CTime time = CTime::GetCurrentTime();
	CString strTime = time.Format(_T("%Y-%m-%d %H:%M:%S"));
	m_listBarcode.SetItemText(nRow, 1, strTime);

	// 3️⃣ Barcode
	m_listBarcode.SetItemText(nRow, 2, *pStr);
	SetDlgItemText(IDC_EDIT_BARCODE, *pStr);

	// 4️⃣ 스크롤 이동
	m_listBarcode.EnsureVisible(nRow, FALSE);

	delete pStr;
	return 0;
}



void CRS232SwitchLEDMonitorDlg::OnBnClickedBtnBarcodeCom()
{
	if (m_bBarcodeOpen)
	{
		m_bBarcodeThreadRun = FALSE;
		if (m_pBarcodeThread)
			WaitForSingleObject(m_pBarcodeThread->m_hThread, 1000);

		CloseHandle(m_hComBarcode);
		m_hComBarcode = INVALID_HANDLE_VALUE;
		m_bBarcodeOpen = FALSE;

		GetDlgItem(IDC_BTN_BARCODE_COM)->SetWindowText(_T("COM OPEN"));

		AfxMessageBox(_T("COM 포트 연결이 해제되었습니다"));
		return;
	}

	CString strCom;
	GetDlgItemText(IDC_CB_BARCODE_COM, strCom);
	CString comName;
	comName.Format(_T("\\\\.\\%s"), strCom);

	m_hComBarcode = CreateFile(
		comName,
		GENERIC_READ,
		0,
		NULL,
		OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		NULL);

	if (m_hComBarcode == INVALID_HANDLE_VALUE)
	{
		AfxMessageBox(_T("바코드 COM 열기 실패"));
		return;
	}

	// 바코드 기본 설정 (대부분 9600-8-N-1)
	DCB dcb = { 0 };
	dcb.DCBlength = sizeof(DCB);
	GetCommState(m_hComBarcode, &dcb);
	dcb.BaudRate = CBR_9600;
	dcb.ByteSize = 8;
	dcb.Parity = NOPARITY;
	dcb.StopBits = ONESTOPBIT;
	SetCommState(m_hComBarcode, &dcb);

	m_bBarcodeOpen = TRUE;
	m_bBarcodeThreadRun = TRUE;
	m_pBarcodeThread = AfxBeginThread(BarcodeThread, this);

	GetDlgItem(IDC_BTN_BARCODE_COM)->SetWindowText(_T("COM CLOSE"));

	m_cbBarcodeCom.EnableWindow(FALSE); // 연결 중에는 포트 변경 불가

	AfxMessageBox(strCom + _T(" 포트가 성공적으로 연결되었습니다."));
}

CString CRS232SwitchLEDMonitorDlg::GetIniPath()
{
	TCHAR szPath[MAX_PATH] = { 0 };
	GetModuleFileName(NULL, szPath, MAX_PATH);

	CString strPath(szPath);
	int pos = strPath.ReverseFind('\\');
	strPath = strPath.Left(pos + 1);

	strPath += _T("RS232_Switch_LED_Monitor.ini");
	return strPath;
}

void CRS232SwitchLEDMonitorDlg::LoadIni()
{
	CString iniPath = GetIniPath();

	// COM 제어용
	int nCom = GetPrivateProfileInt(
		_T("COM"),
		_T("ControlCom"),
		1,
		iniPath
	);

	// 바코드용
	int nBarcodeCom = GetPrivateProfileInt(
		_T("COM"),
		_T("BarcodeCom"),
		1,
		iniPath
	);

	// 범위 보호
	if (nCom >= 1 && nCom <= 20)
		m_cbComPort.SetCurSel(nCom - 1);

	if (nBarcodeCom >= 1 && nBarcodeCom <= 20)
		m_cbBarcodeCom.SetCurSel(nBarcodeCom - 1);
}

void CRS232SwitchLEDMonitorDlg::SaveIni()
{
	CString iniPath = GetIniPath();

	int nCom = m_cbComPort.GetCurSel() + 1;
	int nBarcodeCom = m_cbBarcodeCom.GetCurSel() + 1;

	CString str;

	str.Format(_T("%d"), nCom);
	WritePrivateProfileString(
		_T("COM"),
		_T("ControlCom"),
		str,
		iniPath
	);

	str.Format(_T("%d"), nBarcodeCom);
	WritePrivateProfileString(
		_T("COM"),
		_T("BarcodeCom"),
		str,
		iniPath
	);
}

void CRS232SwitchLEDMonitorDlg::OnBnClickedBtnRs232()
{
	m_commType = COMM_RS232;
	AfxMessageBox(_T("RS232 통신 모드 선택"));
}

void CRS232SwitchLEDMonitorDlg::OnBnClickedBtnUdp()
{
	m_commType = COMM_UDP;
	InitUdp();
	AfxMessageBox(_T("UDP 통신 모드 선택"));
}

void CRS232SwitchLEDMonitorDlg::InitUdp()
{
	if (m_bUdpOpen) return;

	WSADATA wsa;
	WSAStartup(MAKEWORD(2, 2), &wsa);

	m_udpSocket = socket(AF_INET, SOCK_DGRAM, 0);
	if (m_udpSocket == INVALID_SOCKET)
	{
		AfxMessageBox(_T("UDP 소켓 생성 실패"));
		return;
	}

	SOCKADDR_IN pcAddr = { 0 };
	pcAddr.sin_family = AF_INET;
	pcAddr.sin_port = htons(50001);
	InetPton(AF_INET, _T("192.168.0.50"), &pcAddr.sin_addr);
	bind(m_udpSocket, (SOCKADDR*)&pcAddr, sizeof(pcAddr));

	m_udpBoardAddr.sin_family = AF_INET;
	m_udpBoardAddr.sin_port = htons(50001);
	InetPton(AF_INET, _T("192.168.0.1"), &m_udpBoardAddr.sin_addr);

	m_bUdpOpen = TRUE;

	// ================================
	m_bUdpPollRun = TRUE;
	m_pUdpPollThread = AfxBeginThread(UdpPollThread, this);
	// ================================


	// 🔥 UDP 수신 쓰레드 시작
	m_bUdpThreadRun = TRUE;
	m_pUdpThread = AfxBeginThread(UdpRecvThread, this);
}


UINT CRS232SwitchLEDMonitorDlg::UdpRecvThread(LPVOID pParam)
{
	CRS232SwitchLEDMonitorDlg* pDlg =
		(CRS232SwitchLEDMonitorDlg*)pParam;

	BYTE buf[1024];
	SOCKADDR_IN from;
	int fromLen = sizeof(from);

	while (pDlg->m_bUdpThreadRun)
	{
		int recvLen = recvfrom(
			pDlg->m_udpSocket,
			(char*)buf,
			sizeof(buf),
			0,
			(SOCKADDR*)&from,
			&fromLen
		);

		if (recvLen > 0)
		{
			CByteArray packet;
			for (int i = 0; i < recvLen; i++)
				packet.Add(buf[i]);

			pDlg->DebugPrintPacket(_T("UDP RX"), packet);
			pDlg->ProcessPacket(packet);
		}
		else
		{
			Sleep(1);
		}
	}
	return 0;
}

UINT CRS232SwitchLEDMonitorDlg::UdpPollThread(LPVOID pParam)
{
	CRS232SwitchLEDMonitorDlg* pDlg =
		(CRS232SwitchLEDMonitorDlg*)pParam;

	while (pDlg->m_bUdpPollRun)
	{
		pDlg->SendPollPacket(); // 🔥 핵심
		Sleep(50);              // 폴링 주기
	}
	return 0;
}
