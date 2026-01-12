
// SWHomeworkDlg.h: 헤더 파일
//

#pragma once

#ifdef _DEBUG
#define new DEBUG_NEW
#pragma comment(linker, "/entry:WinMainCRTStartup /subsystem:console")
#endif

#include <vector>
#include <thread>
#include <iostream>
#include "Circle.h"

#define TIMER_RENDER 1
#define WM_RANDOM_MOVE (WM_APP + 1)

// 외접원의 계산 결과 정보
struct CircumcircleResult
{
	int cx = -1, cy = -1, r;
	bool isValid = false;

	const bool operator != (CircumcircleResult& other)
	{
		return cx != other.cx || cy != other.cy || r != other.r;
	}
};

// 다른 스레드에서 메인으로 보낼 페이로드 정보
struct RandMovePayload
{
	CPoint p[3];
};

// CSWHomeworkDlg 대화 상자
class CSWHomeworkDlg : public CDialogEx
{
	// 생성입니다.
public:
	CSWHomeworkDlg(CWnd* pParent = nullptr);	// 표준 생성자입니다.

#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_MAKECIRCLE_DIALOG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 지원입니다.

private:
	virtual BOOL OnInitDialog();
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnDestroy();
	
	DECLARE_MESSAGE_MAP()

	HICON m_hIcon;

	/*
		원이 그려지는 영역 프로퍼티
	*/
	void				UpdateCanvasRect();
	void				CreateCanvasImage();
	void				UpdateCanvas();
	CRect				m_rcCanvas;
	const RECT			m_rcCanvasMargin = { 25, 60, 25, 25 };
	const unsigned char m_clearColor = 0x33;
	
	/*
		드래그 기능 관련 프로퍼티
	*/
	bool				m_bDragging = false;
	int					m_iDragPointIndex = -1;

	/*
		원을 그리기 위한 이미지 픽셀정보
	*/
	CImage				m_image;
	unsigned char*		m_pBits = nullptr;
	int					m_iPitch = 0;

	/*
		클릭한 점의 원 관련 프로퍼티
	*/
	std::vector<Circle>		m_circlePoints;
	const int				m_iPointLimit = 3;
	int						m_iClickPointRadius;
	CSliderCtrl				m_sliderClickPointRadius;

	/*
		외접원 계산 및 정보
	*/
	CircumcircleResult	ComputeCircumcircle();
	CircumcircleResult	m_lastComputedResult;
	Circle				m_circumCircle;
	int					m_iCircumCircleThickness;
	int					m_iLastCircumCircleThickness = -1;
	CSliderCtrl			m_sliderCircumCircleThickness;
	void				SetCircumCircleState(bool bNewState);
	bool				m_bCircumCircleValid = true;

	/*
		클릭한 점의 반지름, 외접원의 두께 [최소,최대]
	*/
	const std::pair<int, int> m_clickPointRadiusMinMax = { 2,40 };
	const std::pair<int, int> m_circumCircleThicknessMinMax = { 1,30 };

	/*
		랜덤이동 스레드 관련 프로퍼티
	*/
	std::thread			m_randThread;
	std::atomic<bool>	m_randRunning{ false };
	std::atomic<bool>	m_randStop{ false };
	afx_msg LRESULT		OnRandomMove(WPARAM wParam, LPARAM lParam);
	void				StopRandomThread();

	/*
		DC의 내장함수를 이용하여 좌표의 정보, 점선 그리기
	*/
	void DrawCircleCenterLabels(CDC* dc);
	void DrawDashedLines(CDC* dc);

public:
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnBnClickedButtonReset();
	afx_msg void OnBnClickedButtonRandomgenerate();
};
