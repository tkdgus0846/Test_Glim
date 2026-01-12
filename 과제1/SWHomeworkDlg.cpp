
// MakeCircleDlg.cpp: 구현 파일
//
#include "pch.h"
#include "framework.h"
#include "SWHomework.h"
#include "SWHomeworkDlg.h"
#include "afxdialogex.h"
#include <random>
#include <chrono>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CSWHomeworkDlg::CSWHomeworkDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_SWHOMEWORK_DIALOG, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);

	// 최소,최대치의 절반을 디폴트 값으로 설정
	m_iClickPointRadius = (m_clickPointRadiusMinMax.first + m_clickPointRadiusMinMax.second) / 2;
	m_iCircumCircleThickness = (m_circumCircleThicknessMinMax.first + m_circumCircleThicknessMinMax.second) / 2;
}

void CSWHomeworkDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);

	DDX_Text(pDX, IDC_EDIT_CLICKRADIUS, m_iClickPointRadius);
	DDX_Text(pDX, IDC_EDIT_THICKNESS, m_iCircumCircleThickness);
	DDX_Control(pDX, IDC_SLIDER_CLICKRADIUS, m_sliderClickPointRadius);
	DDX_Control(pDX, IDC_SLIDER_THICKNESS, m_sliderCircumCircleThickness);
}

BEGIN_MESSAGE_MAP(CSWHomeworkDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_DESTROY()
	ON_WM_TIMER()
	ON_WM_HSCROLL()
	ON_MESSAGE(WM_RANDOM_MOVE, &CSWHomeworkDlg::OnRandomMove)
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_MOUSEMOVE()
	ON_BN_CLICKED(IDC_BUTTON_RESET, &CSWHomeworkDlg::OnBnClickedButtonReset)
	ON_BN_CLICKED(IDC_BUTTON_RANDOMGENERATE, &CSWHomeworkDlg::OnBnClickedButtonRandomgenerate)
END_MESSAGE_MAP()


// CSWHomeworkDlg 메시지 처리기

BOOL CSWHomeworkDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 이 대화 상자의 아이콘을 설정합니다.  응용 프로그램의 주 창이 대화 상자가 아닐 경우에는
	//  프레임워크가 이 작업을 자동으로 수행합니다.
	SetIcon(m_hIcon, TRUE);			// 큰 아이콘을 설정합니다.
	SetIcon(m_hIcon, FALSE);		// 작은 아이콘을 설정합니다.

	// TODO: 여기에 추가 초기화 작업을 추가합니다.

	UpdateCanvasRect();
	CreateCanvasImage();
	SetTimer(TIMER_RENDER, 16, nullptr);

	m_sliderClickPointRadius.SetRange(m_clickPointRadiusMinMax.first, m_clickPointRadiusMinMax.second);
	m_sliderClickPointRadius.SetPos(m_iClickPointRadius);

	m_sliderCircumCircleThickness.SetRange(m_circumCircleThicknessMinMax.first, m_circumCircleThicknessMinMax.second);
	m_sliderCircumCircleThickness.SetPos(m_iCircumCircleThickness);

	return TRUE;  // 포커스를 컨트롤에 설정하지 않으면 TRUE를 반환합니다.
}

BOOL CSWHomeworkDlg::PreTranslateMessage(MSG* pMsg)
{
	if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_RETURN)
	{
		return TRUE; // 엔터 기본 처리(종료) 방지
	}
	return CDialogEx::PreTranslateMessage(pMsg);
}

void CSWHomeworkDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	CDialogEx::OnSysCommand(nID, lParam);
}


void CSWHomeworkDlg::OnPaint()
{
	// 최종 이미지 렌더
	CPaintDC dc(this);
	m_image.Draw(dc, m_rcCanvas.left, m_rcCanvas.top);

	// 캔버스 밖은 안 그리기
	dc.SaveDC();
	dc.IntersectClipRect(m_rcCanvas);
	dc.SetBkMode(TRANSPARENT);

	// 클릭 점 좌표 출력
	DrawCircleCenterLabels(&dc);
	DrawDashedLines(&dc);

	// DC 상태 복원
	dc.RestoreDC(-1);

	CDialogEx::OnPaint();
}

HCURSOR CSWHomeworkDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CSWHomeworkDlg::OnDestroy()
{
	// 종료 시, 쓰레드도 종료되게
	StopRandomThread();
	CDialogEx::OnDestroy();
}

void CSWHomeworkDlg::UpdateCanvasRect()
{
	CRect rc;
	GetClientRect(&rc);

	m_rcCanvas = CRect(
		rc.left + m_rcCanvasMargin.left, 
		rc.top + m_rcCanvasMargin.top, 
		rc.right - m_rcCanvasMargin.right, 
		rc.bottom - m_rcCanvasMargin.bottom);
}

void CSWHomeworkDlg::CreateCanvasImage()
{
	int w = m_rcCanvas.Width();
	int h = m_rcCanvas.Height();

	if (m_image != NULL) m_image.Destroy();

	int bpp = 8;
	m_image.Create(w, -h, bpp);

	if (bpp == 8)
	{
		static RGBQUAD rgb[256];
		for (int i = 0; i < 256; i++)
			rgb[i].rgbRed = rgb[i].rgbGreen = rgb[i].rgbBlue = i;
		m_image.SetColorTable(0, 256, rgb);
	}

	m_pBits = (unsigned char*)m_image.GetBits();
	m_iPitch = abs(m_image.GetPitch());
}

void CSWHomeworkDlg::UpdateCanvas()
{
	if (m_image == NULL)
		return;
	
	int w = m_rcCanvas.Width();
	int h = m_rcCanvas.Height();

	// 그리기전 이미지 초기화
	memset(m_pBits, m_clearColor, m_iPitch * h);

	// 포인트 렌더
	for (Circle& circle : m_circlePoints)
	{
		circle.Draw(m_pBits, m_iPitch, w, h);
	}

	// 외접원 렌더
	if (m_circlePoints.size() == m_iPointLimit)
	{
		CircumcircleResult result = ComputeCircumcircle();
		if (m_lastComputedResult != result || m_iLastCircumCircleThickness != m_circumCircle.thickness)
		{
			m_circumCircle.posX = (result.isValid) ? result.cx : -1;
			m_circumCircle.posY = (result.isValid) ? result.cy : -1;
			m_circumCircle.radius = result.r;
			m_circumCircle.grayByte = 0xFF;
			m_circumCircle.isFilled = false;
			m_circumCircle.thickness = m_iCircumCircleThickness;
			
			m_iLastCircumCircleThickness = m_circumCircle.thickness;
			m_lastComputedResult = result;
		}

		if (result.isValid) 
			m_circumCircle.Draw(m_pBits, m_iPitch, w, h);
	}
	else
	{
		SetCircumCircleState(false);
	}
}

CircumcircleResult CSWHomeworkDlg::ComputeCircumcircle()
{
	CircumcircleResult out{};

	if (m_circlePoints.size() < 3)
		return out;

	const int x1 = m_circlePoints[0].posX, y1 = m_circlePoints[0].posY;
	const int x2 = m_circlePoints[1].posX, y2 = m_circlePoints[1].posY;
	const int x3 = m_circlePoints[2].posX, y3 = m_circlePoints[2].posY;

	const int d = 2 * (x1 * (y2 - y3) + x2 * (y3 - y1) + x3 * (y1 - y2));
	// d의 절대값이 800보다 적으면 일직선이라 판단 후 처리 (외접원 공식 부합X)
	if (abs(d) < 800)
	{
		m_circumCircle.Initialize();
		SetCircumCircleState(false);
		return out;
	}
	else
	{
		SetCircumCircleState(true);
	}	

	const int x1sqr_y1sqr = x1 * x1 + y1 * y1;
	const int x2sqr_y2sqr = x2 * x2 + y2 * y2;
	const int x3sqr_y3sqr = x3 * x3 + y3 * y3;

	const int cx = (x1sqr_y1sqr * (y2 - y3) + x2sqr_y2sqr * (y3 - y1) + x3sqr_y3sqr * (y1 - y2)) / d;
	const int cy = (x1sqr_y1sqr * (x3 - x2) + x2sqr_y2sqr * (x1 - x3) + x3sqr_y3sqr * (x2 - x1)) / d;

	const int dx = cx - x1;
	const int dy = cy - y1;

	out.cx = cx;
	out.cy = cy;
	out.r = sqrt(dx * dx + dy * dy);
	out.isValid = true;

	return out;
}

void CSWHomeworkDlg::SetCircumCircleState(bool bNewState)
{
	// 상태가 변경될때만 에딧컨트롤 업데이트
	if (m_bCircumCircleValid == true && bNewState == false)
		SetDlgItemText(IDC_EDIT_STATUS, _T("INVALID"));
	else if (m_bCircumCircleValid == true && bNewState == true)
		SetDlgItemText(IDC_EDIT_STATUS, _T("VALID"));

	m_bCircumCircleValid = bNewState;
}

LRESULT CSWHomeworkDlg::OnRandomMove(WPARAM wParam, LPARAM lParam)
{
	RandMovePayload* payload = reinterpret_cast<RandMovePayload*>(lParam);
	if (payload == nullptr)
		return NULL;

	for (int i = 0; i < 3; ++i)
	{
		m_circlePoints[i].posX = payload->p[i].x;
		m_circlePoints[i].posY = payload->p[i].y;
	}

	delete payload;

	return NULL;
}

void CSWHomeworkDlg::StopRandomThread()
{
	m_randStop = true;
	if (m_randThread.joinable())
		m_randThread.join();
	m_randRunning = false;
}

void CSWHomeworkDlg::DrawCircleCenterLabels(CDC* dc)
{
	if (dc == nullptr || m_circlePoints.empty())
		return;

	for (int i = 0; i < (int)m_circlePoints.size(); ++i)
	{
		const Circle& p = m_circlePoints[i];

		CString s;
		s.Format(_T("(%d, %d)"), p.posX, p.posY);

		int drawX = m_rcCanvas.left + p.posX;
		int drawY = m_rcCanvas.top + p.posY;

		dc->SetTextColor(RGB(0x00, 0x55, 0x00));
		dc->TextOut(drawX, drawY, s);
		dc->SetTextColor(RGB(0x00, 0xAA, 0x00));
		dc->TextOut(drawX+1, drawY+1, s);
	}

	if (m_circumCircle.IsValid())
	{
		CString s;
		s.Format(_T("(%d, %d)"), m_circumCircle.posX, m_circumCircle.posY);

		int drawX = m_rcCanvas.left + m_circumCircle.posX;
		int drawY = m_rcCanvas.top + m_circumCircle.posY;

		dc->SetTextColor(RGB(0x00, 0x55, 0x00));
		dc->TextOut(drawX, drawY, s);
		dc->SetTextColor(RGB(0x00, 0xAA, 0x00));
		dc->TextOut(drawX + 1, drawY + 1, s);
	}
}

void CSWHomeworkDlg::DrawDashedLines(CDC* dc)
{
	if (dc == nullptr || m_circumCircle.IsValid() == false)
		return;

	CPen pen(PS_DOT, 1, RGB(0x00, 0xAA, 0x00));      // 점선 펜
	CPen* oldPen = dc->SelectObject(&pen);

	int cx = m_circumCircle.posX;
	int cy = m_circumCircle.posY;

	// 캔버스 좌표 -> 화면 좌표 변환
	CPoint center(m_rcCanvas.left + cx, m_rcCanvas.top + cy);

	for (auto& circle : m_circlePoints)
	{
		CPoint pt(m_rcCanvas.left + circle.posX, m_rcCanvas.top + circle.posY);
		dc->MoveTo(pt);
		dc->LineTo(center);
	}

	dc->SelectObject(oldPen);
}

void CSWHomeworkDlg::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == TIMER_RENDER)
	{
		UpdateCanvas();
		InvalidateRect(&m_rcCanvas, FALSE);
	}

	CDialogEx::OnTimer(nIDEvent);
}

void CSWHomeworkDlg::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	if (pScrollBar == (CScrollBar*)&m_sliderClickPointRadius)
	{
		m_iClickPointRadius = m_sliderClickPointRadius.GetPos();
		
		for (Circle& circle : m_circlePoints)
		{
			circle.radius = m_iClickPointRadius;
		}

		CString str;
		str.Format(_T("%d"), m_iClickPointRadius);
		SetDlgItemText(IDC_EDIT_CLICKRADIUS, str);
	}
	else if (pScrollBar == (CScrollBar*)&m_sliderCircumCircleThickness)
	{
		m_iCircumCircleThickness = m_sliderCircumCircleThickness.GetPos();
		m_circumCircle.thickness = m_iCircumCircleThickness;
		
		CString str;
		str.Format(_T("%d"), m_iCircumCircleThickness);
		SetDlgItemText(IDC_EDIT_THICKNESS, str);
	}

	CDialogEx::OnHScroll(nSBCode, nPos, pScrollBar);
}

void CSWHomeworkDlg::OnLButtonDown(UINT nFlags, CPoint point)
{
	// TODO: 여기에 메시지 처리기 코드를 추가 및/또는 기본값을 호출합니다.

	if (m_rcCanvas.PtInRect(point))
	{
		int cx = point.x - m_rcCanvas.left;
		int cy = point.y - m_rcCanvas.top;

		// 클릭한 점이 꽉 차지 않았을때
		if (m_circlePoints.size() < m_iPointLimit)
		{
			Circle newCircle;
			newCircle.posX = cx;
			newCircle.posY = cy;
			newCircle.radius = m_iClickPointRadius;
			newCircle.grayByte = 0xFF;
			newCircle.isFilled = true;

			m_circlePoints.push_back(newCircle);
		}
		// 클릭한 점이 꽉 찼을때
		else
		{
			for (int i = 0; i < m_circlePoints.size(); ++i)
			{
				if (m_circlePoints[i].HitTest(cx, cy))
				{
					m_iDragPointIndex = i;
					m_bDragging = true;
					break;
				}
			}
		}
	}
	CDialogEx::OnLButtonDown(nFlags, point);
}

void CSWHomeworkDlg::OnLButtonUp(UINT nFlags, CPoint point)
{
	m_bDragging = false;
	m_iDragPointIndex = -1;
	CDialogEx::OnLButtonUp(nFlags, point);
}

void CSWHomeworkDlg::OnMouseMove(UINT nFlags, CPoint point)
{
	if (m_bDragging)
	{
		int mx = point.x - m_rcCanvas.left;
		int my = point.y - m_rcCanvas.top;

		// 캔버스 밖으로 나가면 clamp
		mx = max(0, min(mx, m_image.GetWidth() - 1));
		my = max(0, min(my, m_image.GetHeight() - 1));

		m_circlePoints[m_iDragPointIndex].posX = mx;
		m_circlePoints[m_iDragPointIndex].posY = my;
	}
	CDialogEx::OnMouseMove(nFlags, point);
}

void CSWHomeworkDlg::OnBnClickedButtonReset()
{
	m_circlePoints.clear();
	m_circumCircle.Initialize();
	
	StopRandomThread();
}

void CSWHomeworkDlg::OnBnClickedButtonRandomgenerate()
{
	if (m_randRunning || m_circlePoints.size() < m_iPointLimit)
		return;

	if (m_randThread.joinable())
		m_randThread.join();

	m_randStop = false;
	m_randRunning = true;

	const int w = m_rcCanvas.Width();
	const int h = m_rcCanvas.Height();
	const int margin = m_circlePoints[0].radius + 2;

	m_randThread = std::thread(
		[this, w, h, margin]()
		{
			std::mt19937 rng((unsigned)std::chrono::high_resolution_clock::now().time_since_epoch().count());
			std::uniform_int_distribution<int> distX(margin, max(margin, w - 1 - margin));
			std::uniform_int_distribution<int> distY(margin, max(margin, h - 1 - margin));

			for (int i = 0; i < 10 && !m_randStop; ++i)
			{
				std::this_thread::sleep_for(std::chrono::milliseconds(500));

				RandMovePayload* payload = new RandMovePayload();
				for (int j = 0; j < 3; ++j)
					payload->p[j] = CPoint(distX(rng), distY(rng));

				::PostMessage(this->GetSafeHwnd(), WM_RANDOM_MOVE, 0, (LPARAM)payload);
			}

			m_randRunning = false;
		}
	);
}
