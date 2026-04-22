#include "stdafx.h"
#include "WaveformDrawer.h"

CWaveformDrawer::CWaveformDrawer()
{
	m_sampleRate = 0;
	m_totalSamples = 0;
	m_channelCount = 0;
	m_bHasData = false;
}

CWaveformDrawer::~CWaveformDrawer()
{
	Clear();
}

void CWaveformDrawer::Clear()
{
	m_channelData.clear();
	m_sampleRate = 0;
	m_totalSamples = 0;
	m_channelCount = 0;
	m_bHasData = false;
}

void CWaveformDrawer::SetWaveformData(const std::vector<std::vector<short>>& channelData,
										int sampleRate, int totalSamples)
{
	Clear();
	
	m_channelData = channelData;
	m_sampleRate = sampleRate;
	m_totalSamples = totalSamples;
	m_channelCount = (int)channelData.size();
	m_bHasData = m_channelCount > 0 && !channelData[0].empty();
}

std::vector<short> CWaveformDrawer::Downsample(const std::vector<short>& data, int targetPoints)
{
	std::vector<short> result;
	
	if (data.empty() || targetPoints <= 0)
		return result;

	int dataSize = (int)data.size();
	if (dataSize <= targetPoints)
	{
		result = data;
		return result;
	}

	double step = (double)dataSize / targetPoints;
	result.reserve(targetPoints * 2);

	for (int i = 0; i < targetPoints; i++)
	{
		int start = (int)(i * step);
		int end = (int)((i + 1) * step);
		if (end > dataSize) end = dataSize;
		if (start >= end) start = end - 1;

		short minVal = 32767;
		short maxVal = -32768;

		for (int j = start; j < end; j++)
		{
			if (data[j] < minVal) minVal = data[j];
			if (data[j] > maxVal) maxVal = data[j];
		}

		result.push_back(minVal);
		result.push_back(maxVal);
	}

	return result;
}

void CWaveformDrawer::Draw(CDC* pDC, CRect rect, int currentSample)
{
	pDC->FillSolidRect(&rect, RGB(240, 240, 240));

	if (!m_bHasData || m_channelCount <= 0)
	{
		pDC->Draw3dRect(rect, RGB(192, 192, 192), RGB(192, 192, 192));
		
		pDC->SetTextColor(RGB(128, 128, 128));
		pDC->SetBkMode(TRANSPARENT);
		CFont font;
		font.CreatePointFont(100, _T("MS Shell Dlg"));
		CFont* pOldFont = pDC->SelectObject(&font);
		
		CString strText = _T("请打开一个MP3文件");
		CSize size = pDC->GetTextExtent(strText);
		int x = (rect.Width() - size.cx) / 2;
		int y = (rect.Height() - size.cy) / 2;
		pDC->TextOut(x, y, strText);
		
		pDC->SelectObject(pOldFont);
		return;
	}

	CRect innerRect = rect;
	innerRect.DeflateRect(5, 5);

	int channelHeight = innerRect.Height() / m_channelCount;

	for (int i = 0; i < m_channelCount; i++)
	{
		CRect channelRect = innerRect;
		channelRect.top += i * channelHeight;
		channelRect.bottom = channelRect.top + channelHeight;
		
		if (i > 0)
		{
			pDC->MoveTo(channelRect.left, channelRect.top);
			pDC->LineTo(channelRect.right, channelRect.top);
		}

		DrawChannel(pDC, channelRect, m_channelData[i], i, m_channelCount, currentSample);
	}

	if (m_totalSamples > 0 && currentSample > 0)
	{
		double percent = (double)currentSample / m_totalSamples;
		int xPos = (int)(innerRect.left + percent * innerRect.Width());
		
		CPen pen(PS_SOLID, 2, RGB(255, 0, 0));
		CPen* pOldPen = pDC->SelectObject(&pen);
		
		pDC->MoveTo(xPos, rect.top);
		pDC->LineTo(xPos, rect.bottom);
		
		pDC->SelectObject(pOldPen);
	}
}

void CWaveformDrawer::DrawChannel(CDC* pDC, CRect rect, const std::vector<short>& data,
								   int channelIndex, int totalChannels, int currentSample)
{
	if (data.empty())
		return;

	CRect labelRect = rect;
	labelRect.right = labelRect.left + 60;
	labelRect.DeflateRect(5, 5);

	CString strLabel;
	if (totalChannels == 1)
		strLabel = _T("单声道");
	else if (totalChannels == 2)
		strLabel = (channelIndex == 0) ? _T("左声道") : _T("右声道");
	else
		strLabel.Format(_T("声道 %d"), channelIndex + 1);

	pDC->SetTextColor(RGB(80, 80, 80));
	pDC->SetBkMode(TRANSPARENT);
	pDC->DrawText(strLabel, &labelRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

	CRect waveRect = rect;
	waveRect.left = labelRect.right + 5;

	if (waveRect.Width() < 10)
		return;

	int centerY = waveRect.top + waveRect.Height() / 2;
	int maxAmplitude = waveRect.Height() / 2 - 5;

	CPen axisPen(PS_SOLID, 1, RGB(192, 192, 192));
	CPen* pOldPen = pDC->SelectObject(&axisPen);
	pDC->MoveTo(waveRect.left, centerY);
	pDC->LineTo(waveRect.right, centerY);

	int targetPoints = waveRect.Width() / 2;
	std::vector<short> downsampled = Downsample(data, targetPoints);

	if (downsampled.empty())
	{
		pDC->SelectObject(pOldPen);
		return;
	}

	CPen wavePen(PS_SOLID, 1, RGB(0, 122, 204));
	pDC->SelectObject(&wavePen);

	double xScale = (double)waveRect.Width() / downsampled.size();
	double yScale = (double)maxAmplitude / 32768.0;

	for (size_t i = 0; i < downsampled.size(); i += 2)
	{
		if (i + 1 >= downsampled.size())
			break;

		int x = (int)(waveRect.left + i * xScale);
		int nextX = (int)(waveRect.left + (i + 2) * xScale);

		short minVal = downsampled[i];
		short maxVal = downsampled[i + 1];

		int yMin = centerY + (int)(minVal * yScale);
		int yMax = centerY + (int)(maxVal * yScale);

		pDC->MoveTo(x, yMin);
		pDC->LineTo(x, yMax);
	}

	if (currentSample > 0 && m_totalSamples > 0)
	{
		double percent = (double)currentSample / m_totalSamples;
		
		CRect playedRect = waveRect;
		playedRect.right = playedRect.left + (int)(playedRect.Width() * percent);

		if (playedRect.Width() > 0)
		{
			pDC->SetTextAlign(TA_BOTTOM | TA_LEFT);
			pDC->ExtTextOut(0, 0, ETO_OPAQUE, &playedRect, NULL, 0, NULL);
		}
	}

	pDC->SelectObject(pOldPen);
}
