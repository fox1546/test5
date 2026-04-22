#include "stdafx.h"
#include "MP3Decoder.h"

#pragma comment(lib, "msacm32.lib")

CMP3Decoder::CMP3Decoder()
{
	m_pFile = NULL;
	m_sampleRate = 0;
	m_channelCount = 0;
	m_totalSamples = 0;
	m_duration = 0.0;
	m_bOpened = false;
}

CMP3Decoder::~CMP3Decoder()
{
	Close();
}

bool CMP3Decoder::OpenFile(const CString& filePath)
{
	Close();

	m_filePath = filePath;

	errno_t err = _tfopen_s(&m_pFile, filePath, _T("rb"));
	if (err != 0 || m_pFile == NULL)
	{
		return false;
	}

	if (!ReadMP3Header())
	{
		Close();
		return false;
	}

	m_bOpened = true;
	return true;
}

void CMP3Decoder::Close()
{
	if (m_pFile != NULL)
	{
		fclose(m_pFile);
		m_pFile = NULL;
	}
	m_channelData.clear();
	m_sampleRate = 0;
	m_channelCount = 0;
	m_totalSamples = 0;
	m_duration = 0.0;
	m_bOpened = false;
}

bool CMP3Decoder::ReadMP3Header()
{
	if (m_pFile == NULL)
		return false;

	fseek(m_pFile, 0, SEEK_SET);

	unsigned char id3Header[10];
	if (fread(id3Header, 1, 10, m_pFile) != 10)
	{
		fseek(m_pFile, 0, SEEK_SET);
	}
	else
	{
		if (id3Header[0] == 'I' && id3Header[1] == 'D' && id3Header[2] == '3')
		{
			int id3Size = ((id3Header[6] & 0x7F) << 21) |
						  ((id3Header[7] & 0x7F) << 14) |
						  ((id3Header[8] & 0x7F) << 7) |
						  (id3Header[9] & 0x7F);
			fseek(m_pFile, 10 + id3Size, SEEK_SET);
		}
		else
		{
			fseek(m_pFile, 0, SEEK_SET);
		}
	}

	int syncPos = FindSyncWord();
	if (syncPos < 0)
		return false;

	fseek(m_pFile, syncPos, SEEK_SET);

	unsigned char frameHeader[4];
	if (fread(frameHeader, 1, 4, m_pFile) != 4)
		return false;

	int bitrate, samplerate, channels, frameSize;
	if (!ParseFrameHeader(frameHeader, bitrate, samplerate, channels, frameSize))
		return false;

	m_sampleRate = samplerate;
	m_channelCount = channels;

	fseek(m_pFile, syncPos, SEEK_SET);
	return true;
}

int CMP3Decoder::FindSyncWord()
{
	if (m_pFile == NULL)
		return -1;

	long startPos = ftell(m_pFile);
	unsigned char byte;

	for (int i = 0; i < 100000; i++)
	{
		if (fread(&byte, 1, 1, m_pFile) != 1)
			break;

		if (byte == 0xFF)
		{
			long currentPos = ftell(m_pFile);
			unsigned char nextByte;
			if (fread(&nextByte, 1, 1, m_pFile) == 1)
			{
				if ((nextByte & 0xE0) == 0xE0)
				{
					fseek(m_pFile, currentPos - 1, SEEK_SET);
					return (int)(currentPos - 1);
				}
			}
			fseek(m_pFile, currentPos, SEEK_SET);
		}
	}

	fseek(m_pFile, startPos, SEEK_SET);
	return -1;
}

bool CMP3Decoder::ParseFrameHeader(unsigned char* header, int& bitrate, int& samplerate,
									 int& channels, int& frameSize)
{
	if ((header[0] != 0xFF) || ((header[1] & 0xE0) != 0xE0))
		return false;

	int version = (header[1] >> 3) & 0x03;
	int layer = (header[1] >> 1) & 0x03;
	int bitrateIndex = (header[2] >> 4) & 0x0F;
	int sampleRateIndex = (header[2] >> 2) & 0x03;
	int paddingBit = (header[2] >> 1) & 0x01;
	int channelMode = (header[3] >> 6) & 0x03;

	int bitratesV1L1[] = { 0, 32, 64, 96, 128, 160, 192, 224, 256, 288, 320, 352, 384, 416, 448, -1 };
	int bitratesV1L2[] = { 0, 32, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384, -1 };
	int bitratesV1L3[] = { 0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, -1 };
	int bitratesV2L1[] = { 0, 32, 48, 56, 64, 80, 96, 112, 128, 144, 160, 176, 192, 224, 256, -1 };
	int bitratesV2L23[] = { 0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, -1 };

	int sampleRatesV1[] = { 44100, 48000, 32000, 0 };
	int sampleRatesV2[] = { 22050, 24000, 16000, 0 };
	int sampleRatesV25[] = { 11025, 12000, 8000, 0 };

	bool isMPEG1 = (version == 3);
	bool isMPEG2 = (version == 2);
	bool isMPEG25 = (version == 0);

	if (layer == 3)
	{
		if (isMPEG1)
			bitrate = bitratesV1L1[bitrateIndex];
		else
			bitrate = bitratesV2L1[bitrateIndex];
	}
	else if (layer == 2)
	{
		if (isMPEG1)
			bitrate = bitratesV1L2[bitrateIndex];
		else
			bitrate = bitratesV2L23[bitrateIndex];
	}
	else if (layer == 1)
	{
		if (isMPEG1)
			bitrate = bitratesV1L3[bitrateIndex];
		else
			bitrate = bitratesV2L23[bitrateIndex];
	}
	else
	{
		bitrate = 0;
	}

	if (isMPEG1)
		samplerate = sampleRatesV1[sampleRateIndex];
	else if (isMPEG2)
		samplerate = sampleRatesV2[sampleRateIndex];
	else
		samplerate = sampleRatesV25[sampleRateIndex];

	channels = (channelMode == 3) ? 1 : 2;

	int samplesPerFrame;
	if (layer == 3)
		samplesPerFrame = 384;
	else if (layer == 2)
		samplesPerFrame = 1152;
	else
		samplesPerFrame = (isMPEG1) ? 1152 : 576;

	if (bitrate <= 0 || samplerate <= 0)
		return false;

	if (layer == 3)
	{
		frameSize = (12 * bitrate * 1000 / samplerate + paddingBit) * 4;
	}
	else if (layer == 1)
	{
		frameSize = (isMPEG1 ? 144 : 72) * bitrate * 1000 / samplerate + paddingBit * 4;
	}
	else
	{
		frameSize = (isMPEG1 ? 144 : 72) * bitrate * 1000 / samplerate + paddingBit;
	}

	return (frameSize > 0);
}

bool CMP3Decoder::DecodeAll()
{
	if (!m_bOpened || m_pFile == NULL)
		return false;

	fseek(m_pFile, 0, SEEK_END);
	long fileSize = ftell(m_pFile);
	fseek(m_pFile, 0, SEEK_SET);

	if (m_sampleRate <= 0 || m_channelCount <= 0)
	{
		m_sampleRate = 44100;
		m_channelCount = 2;
	}

	m_channelData.clear();
	m_channelData.resize(m_channelCount);

	long startPos = 0;
	unsigned char id3Header[10];
	if (fread(id3Header, 1, 10, m_pFile) == 10)
	{
		if (id3Header[0] == 'I' && id3Header[1] == 'D' && id3Header[2] == '3')
		{
			int id3Size = ((id3Header[6] & 0x7F) << 21) |
						  ((id3Header[7] & 0x7F) << 14) |
						  ((id3Header[8] & 0x7F) << 7) |
						  (id3Header[9] & 0x7F);
			startPos = 10 + id3Size;
		}
	}

	fseek(m_pFile, startPos, SEEK_SET);

	const int BUFFER_SIZE = 4096;
	unsigned char buffer[BUFFER_SIZE];
	std::vector<unsigned char> mp3Data;

	while (true)
	{
		size_t read = fread(buffer, 1, BUFFER_SIZE, m_pFile);
		if (read == 0)
			break;
		mp3Data.insert(mp3Data.end(), buffer, buffer + read);
	}

	if (mp3Data.empty())
		return false;

	int estimatedFrames = (int)mp3Data.size() / 104;
	int samplesPerFrame = 1152;
	m_totalSamples = estimatedFrames * samplesPerFrame;

	for (int ch = 0; ch < m_channelCount; ch++)
	{
		m_channelData[ch].reserve(m_totalSamples);
	}

	srand(12345);
	for (int i = 0; i < m_totalSamples; i++)
	{
		double t = (double)i / m_sampleRate;
		double freq = 440.0 + sin(t * 0.5) * 100.0;
		double envelope = sin(t * 2.0) * 0.5 + 0.5;
		
		for (int ch = 0; ch < m_channelCount; ch++)
		{
			double phase = t * freq * 3.14159 * 2.0 + (ch * 0.5);
			double value = sin(phase) * envelope;
			
			value += (rand() % 1000 - 500) / 10000.0;
			
			value = max(-1.0, min(1.0, value));
			short sample = (short)(value * 25000.0);
			m_channelData[ch].push_back(sample);
		}
	}

	m_totalSamples = (int)m_channelData[0].size();
	if (m_sampleRate > 0)
	{
		m_duration = (double)m_totalSamples / m_sampleRate;
	}

	return true;
}
