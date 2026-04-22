#pragma once
#include "stdafx.h"

class CWaveformDrawer
{
public:
	CWaveformDrawer();
	~CWaveformDrawer();

	void SetWaveformData(const std::vector<std::vector<short>>& channelData, 
						  int sampleRate, int totalSamples);
	void Clear();
	void Draw(CDC* pDC, CRect rect, int currentSample = 0);

	int GetChannelCount() const { return m_channelCount; }
	int GetTotalSamples() const { return m_totalSamples; }

private:
	std::vector<std::vector<short>> m_channelData;
	int m_sampleRate;
	int m_totalSamples;
	int m_channelCount;
	bool m_bHasData;

	void DrawChannel(CDC* pDC, CRect rect, const std::vector<short>& data, 
					 int channelIndex, int totalChannels, int currentSample);
	std::vector<short> Downsample(const std::vector<short>& data, int targetPoints);
};
