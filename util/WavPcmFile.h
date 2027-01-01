// WavPcmFile.h
//
// Portable 16-bit PCM mono WAV file writer.

#pragma once

#include <cstdint>
#include <cstdio>
#include <string>

class WavPcmFile
{
public:
    WavPcmFile();
    ~WavPcmFile();

    WavPcmFile(const WavPcmFile&) = delete;
    WavPcmFile& operator=(const WavPcmFile&) = delete;

    // Create (or truncate) a 16-bit PCM mono WAV file.
    bool Create(const std::string& filename, int sampleRate);
    // Write one raw 16-bit PCM sample (little-endian in the file).
    bool WriteSample(uint16_t sample);
    // Update the RIFF/data sizes and close the file.
    bool Close();

    bool IsOpen() const { return m_file != nullptr; }
    int GetSampleRate() const { return m_sampleRate; }
    uint32_t GetSampleCount() const { return m_sampleCount; }
    const std::string& GetFileName() const { return m_filename; }

private:
    FILE* m_file;
    int m_sampleRate;
    uint32_t m_sampleCount;
    std::string m_filename;
};
