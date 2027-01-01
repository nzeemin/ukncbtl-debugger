// WavPcmFile.cpp
//
// Portable 16-bit PCM mono WAV file writer.

#include "stdafx.h"
#include "WavPcmFile.h"

namespace
{
const int WAV_HEADER_SIZE = 44;
const int WAV_CHANNELS = 1;
const int WAV_BITS_PER_SAMPLE = 16;
const int WAV_BLOCK_ALIGN = WAV_CHANNELS * WAV_BITS_PER_SAMPLE / 8;

void PutLE16(uint8_t* p, uint16_t value)
{
    p[0] = (uint8_t)(value & 0xFF);
    p[1] = (uint8_t)((value >> 8) & 0xFF);
}

void PutLE32(uint8_t* p, uint32_t value)
{
    p[0] = (uint8_t)(value & 0xFF);
    p[1] = (uint8_t)((value >> 8) & 0xFF);
    p[2] = (uint8_t)((value >> 16) & 0xFF);
    p[3] = (uint8_t)((value >> 24) & 0xFF);
}
}


WavPcmFile::WavPcmFile()
    : m_file(nullptr), m_sampleRate(0), m_sampleCount(0)
{
}

WavPcmFile::~WavPcmFile()
{
    if (m_file != nullptr)
        Close();
}

bool WavPcmFile::Create(const std::string& filename, int sampleRate)
{
    if (m_file != nullptr || sampleRate <= 0)
        return false;

    FILE* file = ::fopen(filename.c_str(), "wb");
    if (file == nullptr)
        return false;

    uint8_t header[WAV_HEADER_SIZE];
    ::memset(header, 0, sizeof(header));
    memcpy(header + 0, "RIFF", 4);
    PutLE32(header + 4, 36);  // RIFF size, updated on Close()
    memcpy(header + 8, "WAVE", 4);
    memcpy(header + 12, "fmt ", 4);
    PutLE32(header + 16, 16);  // fmt chunk size
    PutLE16(header + 20, 1);   // PCM format
    PutLE16(header + 22, WAV_CHANNELS);
    PutLE32(header + 24, (uint32_t)sampleRate);
    PutLE32(header + 28, (uint32_t)sampleRate * WAV_BLOCK_ALIGN);  // byte rate
    PutLE16(header + 32, WAV_BLOCK_ALIGN);
    PutLE16(header + 34, WAV_BITS_PER_SAMPLE);
    memcpy(header + 36, "data", 4);
    PutLE32(header + 40, 0);  // data size, updated on Close()

    if (::fwrite(header, 1, sizeof(header), file) != sizeof(header))
    {
        ::fclose(file);
        return false;
    }

    m_file = file;
    m_sampleRate = sampleRate;
    m_sampleCount = 0;
    m_filename = filename;
    return true;
}

bool WavPcmFile::WriteSample(uint16_t sample)
{
    if (m_file == nullptr)
        return false;

    uint8_t data[2];
    PutLE16(data, sample);
    if (::fwrite(data, 1, sizeof(data), m_file) != sizeof(data))
        return false;

    m_sampleCount++;
    return true;
}

bool WavPcmFile::Close()
{
    if (m_file == nullptr)
        return false;

    bool ok = true;

    // RIFF size = "WAVE" (4) + "fmt " chunk (8 + 16) + "data" chunk header (8) + data size
    uint64_t dataSize64 = (uint64_t)m_sampleCount * WAV_BLOCK_ALIGN;
    if (dataSize64 > 0xFFFFFFFFULL - 36)
        ok = false;
    uint32_t dataSize = ok ? (uint32_t)dataSize64 : 0;
    uint32_t riffSize = 36 + dataSize;

    uint8_t value[4];
    PutLE32(value, riffSize);
    if (::fseek(m_file, 4, SEEK_SET) != 0 || ::fwrite(value, 1, 4, m_file) != 4)
        ok = false;

    PutLE32(value, dataSize);
    if (::fseek(m_file, 40, SEEK_SET) != 0 || ::fwrite(value, 1, 4, m_file) != 4)
        ok = false;

    if (::fflush(m_file) != 0)
        ok = false;
    if (::fclose(m_file) != 0)
        ok = false;

    m_file = nullptr;
    return ok;
}
