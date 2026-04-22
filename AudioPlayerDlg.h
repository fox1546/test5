#pragma once
#include "stdafx.h"
#include "WaveformDrawer.h"
#include "MP3Decoder.h"

class CAudioPlayerDlg : public CDialogEx
{
public:
	CAudioPlayerDlg(CWnd* pParent = NULL);

	enum { IDD = IDD_AUDIOPLAYER_DIALOG };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);

protected:
	HICON m_hIcon;

	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()

public:
	afx_msg void OnBnClickedBtnOpen();
	afx_msg void OnBnClickedBtnPlay();
	afx_msg void OnBnClickedBtnPause();
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct);
	afx_msg void OnTimer(UINT_PTR nIDEvent);

private:
	CButton m_btnOpen;
	CButton m_btnPlay;
	CButton m_btnPause;
	CSliderCtrl m_sliderProgress;
	CStatic m_staticTime;
	CStatic m_staticDuration;

	CWaveformDrawer m_waveformDrawer;
	CMP3Decoder m_mp3Decoder;

	CString m_strFilePath;
	MCIDEVICEID m_wDeviceID;
	bool m_bOpened;
	bool m_bPlaying;
	bool m_bPaused;
	double m_dDuration;
	int m_nCurrentSample;

	UINT_PTR m_nTimerID;

	void OpenMP3File();
	void CloseDevice();
	void UpdateTimeDisplay();
	void StartPlayback();
	void PausePlayback();
	void ResumePlayback();
	void StopPlayback();
	void SeekToPosition(int position);
	void UpdateWaveform();
	CString FormatTime(double seconds);
};
