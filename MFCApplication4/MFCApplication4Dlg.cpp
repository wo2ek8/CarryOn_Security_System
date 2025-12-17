
// MFCApplication4Dlg.cpp: 구현 파일
//

#include "pch.h"
#include "framework.h"
#include "MFCApplication4.h"
#include "MFCApplication4Dlg.h"
#include "afxdialogex.h"
#include <opencv2/opencv.hpp>
#include "PreProcessing.h"
#include "ObjDetectFunc2.h"
#include <string>

using namespace cv;
using namespace std;

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// 응용 프로그램 정보에 사용되는 CAboutDlg 대화 상자입니다.

class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg();

	// 대화 상자 데이터입니다.
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ABOUTBOX };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 지원입니다.

	// 구현입니다.
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(IDD_ABOUTBOX)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()


// CMFCApplication4Dlg 대화 상자



CMFCApplication4Dlg::CMFCApplication4Dlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_MFCAPPLICATION4_DIALOG, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CMFCApplication4Dlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CMFCApplication4Dlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_BTN_PROCESS, &CMFCApplication4Dlg::OnBnClickedBtnProcess)
	ON_BN_CLICKED(IDC_BTN_LOAD, &CMFCApplication4Dlg::OnBnClickedBtnLoad)
END_MESSAGE_MAP()


// CMFCApplication4Dlg 메시지 처리기

BOOL CMFCApplication4Dlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 시스템 메뉴에 "정보..." 메뉴 항목을 추가합니다.

	// IDM_ABOUTBOX는 시스템 명령 범위에 있어야 합니다.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != nullptr)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// 이 대화 상자의 아이콘을 설정합니다.  응용 프로그램의 주 창이 대화 상자가 아닐 경우에는
	//  프레임워크가 이 작업을 자동으로 수행합니다.
	SetIcon(m_hIcon, TRUE);			// 큰 아이콘을 설정합니다.
	SetIcon(m_hIcon, FALSE);		// 작은 아이콘을 설정합니다.

	// TODO: 여기에 추가 초기화 작업을 추가합니다.

	return TRUE;  // 포커스를 컨트롤에 설정하지 않으면 TRUE를 반환합니다.
}

void CMFCApplication4Dlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialogEx::OnSysCommand(nID, lParam);
	}
}

// 대화 상자에 최소화 단추를 추가할 경우 아이콘을 그리려면
//  아래 코드가 필요합니다.  문서/뷰 모델을 사용하는 MFC 애플리케이션의 경우에는
//  프레임워크에서 이 작업을 자동으로 수행합니다.

void CMFCApplication4Dlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 그리기를 위한 디바이스 컨텍스트입니다.

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// 클라이언트 사각형에서 아이콘을 가운데에 맞춥니다.
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// 아이콘을 그립니다.
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

// 사용자가 최소화된 창을 끄는 동안에 커서가 표시되도록 시스템에서
//  이 함수를 호출합니다.
HCURSOR CMFCApplication4Dlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}


void CMFCApplication4Dlg::DisplayMatToPic(cv::Mat matImg, UINT nID)
{
	CWnd* pWnd = GetDlgItem(nID);
	CDC* pDC = pWnd->GetDC();
	CRect rect;
	pWnd->GetClientRect(&rect);

	// 이미지 리사이즈 (컨트롤 크기에 맞게)
	cv::Mat resizedImg;
	cv::resize(matImg, resizedImg, cv::Size(rect.Width(), rect.Height()));

	// 흑백일 경우 컬러로 변환 (표시용)
	if (resizedImg.channels() == 1) {
		cv::cvtColor(resizedImg, resizedImg, cv::COLOR_GRAY2BGR);
	}

	// MFC 비트맵 정보 설정
	BITMAPINFO bitInfo;
	bitInfo.bmiHeader.biBitCount = 24;
	bitInfo.bmiHeader.biWidth = resizedImg.cols;
	bitInfo.bmiHeader.biHeight = -resizedImg.rows; // 상하 반전 방지
	bitInfo.bmiHeader.biPlanes = 1;
	bitInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bitInfo.bmiHeader.biCompression = BI_RGB;

	// 그리기
	SetStretchBltMode(pDC->GetSafeHdc(), COLORONCOLOR);
	StretchDIBits(pDC->GetSafeHdc(), 0, 0, rect.Width(), rect.Height(),
		0, 0, resizedImg.cols, resizedImg.rows, resizedImg.data, &bitInfo, DIB_RGB_COLORS, SRCCOPY);

	ReleaseDC(pDC);
}

void CMFCApplication4Dlg::OnBnClickedBtnProcess()
{
	// 1. 이미지가 비어있는지 확인
	if (m_matOriginal.empty()) {
		AfxMessageBox(_T("이미지를 먼저 불러와주세요."));
		return;
	}

	// 2. 전처리: 노이즈 제거 및 명암 대비 조정
	cv::Mat matPreprocessed = PreprocessForCNN(m_matOriginal);

	// 3. 객체 탐지 수행 및 결과 이미지 받기
	// DetectObjects가 Mat을 리턴하도록 수정했으므로 결과 이미지를 변수에 저장
	cv::Mat matResult = DetectObjects(m_matOriginal, matPreprocessed, "bag_check");

	if (!matResult.empty()) {
		// 4. 결과 화면(오른쪽 Picture Control)에 표시
		DisplayMatToPic(matResult, IDC_PIC_RESULT);

		// 5. 로그 출력 및 폴더 자동 생성 확인
		CString logMsg;
		logMsg.Format(_T("검사 완료! 객체 탐지 결과를 표시합니다.\r\n결과 사진이 'allowed' 및 'not_allowed' 폴더에 저장되었습니다."));
		GetDlgItem(IDC_EDIT_LOG)->SetWindowTextW(logMsg);
	}
	else {
		AfxMessageBox(_T("객체 탐지에 실패했거나 결과가 없습니다."));
	}
}

void CMFCApplication4Dlg::OnBnClickedBtnLoad()
{
	// 1. 파일 열기 다이얼로그 생성
	CFileDialog dlg(TRUE, _T("*.jpg;*.png;*.bmp"), NULL, OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST,
		_T("Image Files(*.jpg;*.png;*.bmp)|*.jpg;*.png;*.bmp|All Files(*.*)|*.*||"), this);

	if (dlg.DoModal() == IDOK)
	{

		CString path = dlg.GetPathName();
		CT2CA pszConvertedAnsiString(path);
		std::string stdPath(pszConvertedAnsiString);

		m_matOriginal = cv::imread(stdPath);



		if (!m_matOriginal.empty())
		{
			// 화면에 출력
			DisplayMatToPic(m_matOriginal, IDC_PIC_ORIGINAL);
		}
		else
		{
			AfxMessageBox(_T("이미지를 불러오지 못했습니다."));
		}
	}
}
