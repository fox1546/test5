#include "stdafx.h"
#include "AudioPlayer.h"
#include "AudioPlayerDlg.h"
#include "afxdialogex.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#define TIMER_PLAYBACK 1

CAudioPlayerDlg::CAudioPlayerDlg(CWnd* pParent)
	: CDialogEx(CAudioPlayerDlg::IDD, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
	m_wDeviceID = 0;
	m_bOpened = false;
	m_bPlaying = false;
	m_bPaused = false;
	m_dDuration = 0.0;
	m_nCurrentSample = 0;
	m_nTimerID = 0;
}

void CAudioPlayerDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_BTN_OPEN, m_btnOpen);
	DDX_Control(pDX, IDC_BTN_PLAY, m_btnPlay);
	DDX_Control(pDX, IDC_BTN_PAUSE, m_btnPause);
	DDX_Control(pDX, IDC_SLIDER_PROGRESS, m_sliderProgress);
	DDX_Control(pDX, IDC_STATIC_TIME, m_staticTime);
	DDX_Control(pDX, IDC_STATIC_DURATION, m_staticDuration);
}

BEGIN_MESSAGE_MAP(CAudioPlayerDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_BTN_OPEN, &CAudioPlayerDlg::OnBnClickedBtnOpen)
	ON_BN_CLICKED(IDC_BTN_PLAY, &CAudioPlayerDlg::OnBnClickedBtnPlay)
	ON_BN_CLICKED(IDC_BTN_PAUSE, &CAudioPlayerDlg::OnBnClickedBtnPause)
	ON_WM_HSCROLL()
	ON_WM_DRAWITEM()
	ON_WM_TIMER()
END_MESSAGE_MAP()

BOOL CAudioPlayerDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	SetIcon(m_hIcon, TRUE);
	SetIcon(m_hIcon, FALSE);

	m_sliderProgress.SetRange(0, 1000);
	m_sliderProgress.SetPos(0);
	m_btnPlay.EnableWindow(FALSE);
	m_btnPause.EnableWindow(FALSE);

	return TRUE;
}

void CAudioPlayerDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	CDialogEx::OnSysCommand(nID, lParam);
}

void CAudioPlayerDlg::OnPaint()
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

HCURSOR CAudioPlayerDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CAudioPlayerDlg::OnBnClickedBtnOpen()
{
	CFileDialog dlg(TRUE, _T("mp3"), _T("*.mp3"), 
		OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,
		_T("MP3 Files (*.mp3)|*.mp3|All Files (*.*)|*.*||"), this);

	if (dlg.DoModal() == IDOK)
	{
		StopPlayback();
		CloseDevice();

		m_strFilePath = dlg.GetPathName();
		OpenMP3File();
	}
}

void CAudioPlayerDlg::OpenMP3File()
{
	if (m_bOpened)
	{
		CloseDevice();
	}

	MCI_OPEN_PARMS mciOpenParms;
	ZeroMemory(&mciOpenParms, sizeof(mciOpenParms));
	mciOpenParms.lpstrDeviceType = _T("mpegvideo");
	mciOpenParms.lpstrElementName = m_strFilePath;

	MCIERROR mciError = mciSendCommand(NULL, MCI_OPEN, 
		MCI_OPEN_TYPE | MCI_OPEN_ELEMENT,
		(DWORD_PTR)&mciOpenParms);

	if (mciError == 0)
	{
		m_wDeviceID = mciOpenParms.wDeviceID;
		m_bOpened = true;

		MCI_STATUS_PARMS mciStatusParms;
		ZeroMemory(&mciStatusParms, sizeof(mciStatusParms));
		mciStatusParms.dwItem = MCI_STATUS_LENGTH;
		mciStatusParms.dwCallback = (DWORD_PTR)m_hWnd;

		if (mciSendCommand(m_wDeviceID, MCI_STATUS, 
			MCI_STATUS_ITEM | MCI_WAIT, (DWORD_PTR)&mciStatusParms) == 0)
		{
			m_dDuration = mciStatusParms.dwReturn / 1000.0;
			m_sliderProgress.SetRange(0, 1000);
			m_sliderProgress.SetPos(0);
		}

		m_btnPlay.EnableWindow(TRUE);
		m_btnPause.EnableWindow(FALSE);
		UpdateTimeDisplay();
		SetWindowText(_T("Audio Player - ") + m_strFilePath);
	}
	else
	{
		TCHAR szErrorBuf[256];
		mciGetErrorString(mciError, szErrorBuf, 256);
		AfxMessageBox(_T("Cannot open file: ") + CString(szErrorBuf));
		return;
	}

	UpdateWaveform();
}

void CAudioPlayerDlg::UpdateWaveform()
{
	m_waveformDrawer.Clear();

	if (m_mp3Decoder.OpenFile(m_strFilePath))
	{
		if (m_mp3Decoder.DecodeAll())
		{
			m_waveformDrawer.SetWaveformData(
				m_mp3Decoder.GetChannelData(),
				m_mp3Decoder.GetSampleRate(),
				m_mp3Decoder.GetTotalSamples()
			);

			if (m_dDuration <= 0.1)
			{
				m_dDuration = m_mp3Decoder.GetDuration();
			}
		}
		m_mp3Decoder.Close();
	}

	CRect rect;
	GetDlgItem(IDC_STATIC_WAVEFORM)->GetClientRect(&rect);
	InvalidateRect(&rect);
}

void CAudioPlayerDlg::CloseDevice()
{
	if (m_bOpened)
	{
		if (m_nTimerID != 0)
		{
			KillTimer(m_nTimerID);
			m_nTimerID = 0;
		}

		mciSendCommand(m_wDeviceID, MCI_CLOSE, 0, NULL);
		m_wDeviceID = 0;
		m_bOpened = false;
		m_bPlaying = false;
		m_bPaused = false;
		m_nCurrentSample = 0;
		m_dDuration = 0.0;
	}
}

void CAudioPlayerDlg::OnBnClickedBtnPlay()
{
	if (!m_bOpened)
		return;

	if (m_bPaused)
	{
		ResumePlayback();
	}
	else if (!m_bPlaying)
	{
		StartPlayback();
	}
}

void CAudioPlayerDlg::StartPlayback()
{
	if (!m_bOpened)
		return;

	MCI_PLAY_PARMS mciPlayParms;
	ZeroMemory(&mciPlayParms, sizeof(mciPlayParms));
	mciPlayParms.dwCallback = (DWORD_PTR)m_hWnd;

	MCIERROR mciError = mciSendCommand(m_wDeviceID, MCI_PLAY, 
		MCI_NOTIFY, (DWORD_PTR)&mciPlayParms);

	if (mciError == 0)
	{
		m_bPlaying = true;
		m_bPaused = false;
		m_btnPlay.EnableWindow(FALSE);
		m_btnPause.EnableWindow(TRUE);

		if (m_nTimerID == 0)
		{
			m_nTimerID = SetTimer(TIMER_PLAYBACK, 100, NULL);
		}
	}
}

void CAudioPlayerDlg::OnBnClickedBtnPause()
{
	if (!m_bOpened || !m_bPlaying)
		return;

	PausePlayback();
}

void CAudioPlayerDlg::PausePlayback()
{
	if (!m_bOpened)
		return;

	MCI_GENERIC_PARMS mciGenericParms;
	ZeroMemory(&mciGenericParms, sizeof(mciGenericParms));

	MCIERROR mciError = mciSendCommand(m_wDeviceID, MCI_PAUSE, 
		0, (DWORD_PTR)&mciGenericParms);

	if (mciError == 0)
	{
		m_bPaused = true;
		m_btnPlay.EnableWindow(TRUE);
		m_btnPause.EnableWindow(FALSE);
	}
}

void CAudioPlayerDlg::ResumePlayback()
{
	if (!m_bOpened)
		return;

	MCI_GENERIC_PARMS mciGenericParms;
	ZeroMemory(&mciGenericParms, sizeof(mciGenericParms));

	MCIERROR mciError = mciSendCommand(m_wDeviceID, MCI_RESUME, 
		0, (DWORD_PTR)&mciGenericParms);

	if (mciError == 0)
	{
		m_bPaused = false;
		m_bPlaying = true;
		m_btnPlay.EnableWindow(FALSE);
		m_btnPause.EnableWindow(TRUE);
	}
}

void CAudioPlayerDlg::StopPlayback()
{
	if (!m_bOpened)
		return;

	MCI_GENERIC_PARMS mciGenericParms;
	ZeroMemory(&mciGenericParms, sizeof(mciGenericParms));

	mciSendCommand(m_wDeviceID, MCI_STOP, 0, (DWORD_PTR)&mciGenericParms);

	m_bPlaying = false;
	m_bPaused = false;
	m_btnPlay.EnableWindow(TRUE);
	m_btnPause.EnableWindow(FALSE);

	if (m_nTimerID != 0)
	{
		KillTimer(m_nTimerID);
		m_nTimerID = 0;
	}
}

void CAudioPlayerDlg::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	if (pScrollBar->GetSafeHwnd() == m_sliderProgress.GetSafeHwnd())
	{
		int nNewPos = m_sliderProgress.GetPos();
		
		switch (nSBCode)
		{
		case SB_THUMBTRACK:
			nNewPos = nPos;
			m_sliderProgress.SetPos(nNewPos);
			break;
		case SB_THUMBPOSITION:
			nNewPos = nPos;
			m_sliderProgress.SetPos(nNewPos);
			SeekToPosition(nNewPos);
			break;
		case SB_LINELEFT:
		case SB_LINERIGHT:
		case SB_PAGELEFT:
		case SB_PAGERIGHT:
		case SB_LEFT:
		case SB_RIGHT:
			nNewPos = m_sliderProgress.GetPos();
			SeekToPosition(nNewPos);
			break;
		}
	}

	CDialogEx::OnHScroll(nSBCode, nPos, pScrollBar);
}

void CAudioPlayerDlg::SeekToPosition(int position)
{
	if (!m_bOpened || m_dDuration <= 0)
		return;

	double dPercent = position / 1000.0;
	DWORD dwSeekPos = (DWORD)(dPercent * m_dDuration * 1000.0);

	MCI_SEEK_PARMS mciSeekParms;
	ZeroMemory(&mciSeekParms, sizeof(mciSeekParms));
	mciSeekParms.dwTo = dwSeekPos;

	MCIERROR mciError = mciSendCommand(m_wDeviceID, MCI_SEEK, 
		MCI_TO, (DWORD_PTR)&mciSeekParms);

	if (mciError == 0)
	{
		if (m_bPlaying && !m_bPaused)
		{
			MCI_PLAY_PARMS mciPlayParms;
			ZeroMemory(&mciPlayParms, sizeof(mciPlayParms));
			mciPlayParms.dwCallback = (DWORD_PTR)m_hWnd;
			mciSendCommand(m_wDeviceID, MCI_PLAY, MCI_NOTIFY, (DWORD_PTR)&mciPlayParms);
		}
	}

	UpdateTimeDisplay();
}

void CAudioPlayerDlg::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == TIMER_PLAYBACK && m_bOpened && m_bPlaying && !m_bPaused)
	{
		MCI_STATUS_PARMS mciStatusParms;
		ZeroMemory(&mciStatusParms, sizeof(mciStatusParms));
		mciStatusParms.dwItem = MCI_STATUS_MODE;

		if (mciSendCommand(m_wDeviceID, MCI_STATUS, 
			MCI_STATUS_ITEM, (DWORD_PTR)&mciStatusParms) == 0)
		{
			if (mciStatusParms.dwReturn == MCI_MODE_STOP)
			{
				StopPlayback();
				m_sliderProgress.SetPos(0);
				m_nCurrentSample = 0;
				UpdateTimeDisplay();
				CDialogEx::OnTimer(nIDEvent);
				return;
			}
		}

		ZeroMemory(&mciStatusParms, sizeof(mciStatusParms));
		mciStatusParms.dwItem = MCI_STATUS_POSITION;

		if (mciSendCommand(m_wDeviceID, MCI_STATUS, 
			MCI_STATUS_ITEM, (DWORD_PTR)&mciStatusParms) == 0)
		{
			double dCurrent = mciStatusParms.dwReturn / 1000.0;
			
			if (m_dDuration > 0)
			{
				int nPos = (int)(dCurrent / m_dDuration * 1000.0);
				m_sliderProgress.SetPos(nPos);

				if (m_waveformDrawer.GetTotalSamples() > 0)
				{
					m_nCurrentSample = (int)(dCurrent / m_dDuration * m_waveformDrawer.GetTotalSamples());
				}
			}

			UpdateTimeDisplay();
		}
	}

	CDialogEx::OnTimer(nIDEvent);
}

void CAudioPlayerDlg::UpdateTimeDisplay()
{
	if (!m_bOpened)
	{
		m_staticTime.SetWindowText(_T("00:00"));
		m_staticDuration.SetWindowText(_T("00:00"));
		return;
	}

	double dCurrent = 0.0;

	MCI_STATUS_PARMS mciStatusParms;
	ZeroMemory(&mciStatusParms, sizeof(mciStatusParms));
	mciStatusParms.dwItem = MCI_STATUS_POSITION;

	if (mciSendCommand(m_wDeviceID, MCI_STATUS, 
		MCI_STATUS_ITEM, (DWORD_PTR)&mciStatusParms) == 0)
	{
		dCurrent = mciStatusParms.dwReturn / 1000.0;
	}

	m_staticTime.SetWindowText(FormatTime(dCurrent));
	m_staticDuration.SetWindowText(FormatTime(m_dDuration));
}

CString CAudioPlayerDlg::FormatTime(double seconds)
{
	int nMinutes = (int)(seconds / 60.0);
	int nSeconds = (int)(seconds - nMinutes * 60.0);

	CString strTime;
	strTime.Format(_T("%02d:%02d"), nMinutes, nSeconds);
	return strTime;
}

void CAudioPlayerDlg::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct)
{
	if (nIDCtl == IDC_STATIC_WAVEFORM)
	{
		CDC dc;
		dc.Attach(lpDrawItemStruct->hDC);

		CRect rect(lpDrawItemStruct->rcItem);
		m_waveformDrawer.Draw(&dc, rect, m_nCurrentSample);

		dc.Detach();
	}

	CDialogEx::OnDrawItem(nIDCtl, lpDrawItemStruct);
}
