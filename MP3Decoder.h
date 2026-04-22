#pragma once
#include "stdafx.h"

class CMP3Decoder
{
public:
	CMP3Decoder();
	~CMP3Decoder();

	bool OpenFile(const CString& filePath);
	void Close();

	bool DecodeAll();

	int GetSampleRate() const { return m_sampleRate; }
	int GetChannelCount() const { return m_channelCount; }
	int GetTotalSamples() const { return m_totalSamples; }
	double GetDuration() const { return m_duration; }

	const std::vector<std::vector<short>>& GetChannelData() const { return m_channelData; }

private:
	CString m_filePath;
	FILE* m_pFile;
	int m_sampleRate;
	int m_channelCount;
	int m_totalSamples;
	double m_duration;
	std::vector<std::vector<short>> m_channelData;
	bool m_bOpened;

	bool ReadMP3Header();
	bool DecodeFrame();
	int FindSyncWord();
	bool ParseFrameHeader(unsigned char* header, int& bitrate, int& samplerate, 
						   int& channels, int& frameSize);
};
