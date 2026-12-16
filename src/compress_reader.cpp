#include "compress_reader.h"

#include <string.h>
#include <limits.h>

#include "hlib/Bit.h"
#include "hlib/Allocator.h"
#include "hlib/Filesystem.h"

#include "settings.h"

using namespace hlib;

#if !defined(CDF_NO_COMPRESSION)
    void* zlibAlloc(void*, unsigned items, unsigned size) {
        return g_defaultAlloc.Malloc(items * size);
    }

    void zlibFree(void*, void* addr) {
        g_defaultAlloc.Free(addr);
    }
#endif

namespace cml {
    #if !defined(CDF_NO_COMPRESSION)
		CZippedFile::CZippedFile(IFile* fp, int compression, int& error) : m_fp(fp), m_compression(compression), m_zlibError(error) {}
		
		CZippedFile::~CZippedFile() {
			this->Close();
		}

		bool CZippedFile::Open(const char*, int modes) {
			printf("OPENING LE ZLIB STREAM\n");
			
			m_modes = modes;

			bool reading = TestBitmask<int>(modes, EFileMode::Read);
			bool writing = TestBitmask<int>(modes, EFileMode::Write);

			if (reading == writing || m_fp == NULL) {
				m_zlibError = Z_STREAM_ERROR;
				return false;
			}

			if (m_compression < 0) m_compression = 0;
			if (m_compression > 9) m_compression = 9;

			memset(&m_stream, 0, sizeof(m_stream));
			m_stream.zalloc = zlibAlloc;
			m_stream.zfree = zlibFree;
			m_stream.opaque = NULL;

			m_zlibError = reading ? inflateInit(&m_stream) : deflateInit(&m_stream, m_compression);

			return (m_zlibError == Z_OK);
		}
		
		void CZippedFile::Close() {
			printf("CLOSING LE ZLIB STREAM\n");
			
			if (TestBitmask<int>(m_modes, EFileMode::Write) && !m_finished) {
				uint8_t output[COMPR_BUFFER_SIZE];

				int result;
				do {
					m_stream.next_in = NULL;
					m_stream.avail_in = 0;
					m_stream.next_out = output;
					m_stream.avail_out = sizeof(output);

					result = deflate(&m_stream, Z_FINISH);
					if (result != Z_OK && result != Z_STREAM_END) {
						m_zlibError = result;
						break;
					}

					size_t produced = sizeof(output) - m_stream.avail_out;

					if (produced != 0 && m_fp->Write(output, produced) != produced) {
						m_zlibError = Z_ERRNO;
						break;
					}

				} while (result != Z_STREAM_END);

				m_finished = (result == Z_STREAM_END);
			}

			int endResult = TestBitmask<int>(m_modes, EFileMode::Read) ? inflateEnd(&m_stream) : deflateEnd(&m_stream);

			if (m_zlibError == Z_OK) {
				m_zlibError = endResult;
			}

			if (m_fp != NULL) {
				FileClose(m_fp);
				m_fp = NULL;
			}
		}

		size_t CZippedFile::Write(void* data, size_t size) {
			Bytef* input = (Bytef*)data;
			size_t consumed = 0;
			uint8_t output[COMPR_BUFFER_SIZE];

			while (consumed < size) {
				size_t remaining = size - consumed;
				uInt chunk = remaining > UINT_MAX ? UINT_MAX : (uInt)remaining;

				m_stream.next_in = input + consumed;
				m_stream.avail_in = chunk;

				while (m_stream.avail_in > 0) {
					m_stream.next_out = output;
					m_stream.avail_out = sizeof(output);

					m_zlibError = deflate(&m_stream, Z_NO_FLUSH);
					if (m_zlibError != Z_OK) {
						return consumed;
					}

					size_t produced = sizeof(output) - m_stream.avail_out;

					if (produced != 0 && m_fp->Write(output, produced) != produced) {
						m_zlibError = Z_ERRNO;
						return consumed;
					}
				}

				consumed += chunk;
			}

			return consumed;
		}
		
		size_t CZippedFile::Read(void* data, size_t size) {
			Bytef* output = (Bytef*)data;
			size_t producedTotal = 0;

			while (producedTotal < size && !m_finished) {
				if (m_stream.avail_in == 0) {
					size_t got = m_fp->Read(m_inputBuffer, sizeof(m_inputBuffer));

					if (got == 0) {
						m_zlibError = Z_DATA_ERROR;
						break;
					}

					m_stream.next_in = m_inputBuffer;
					m_stream.avail_in = (uInt)got;
				}

				size_t remaining = size - producedTotal;
				uInt outChunk = remaining > UINT_MAX ? UINT_MAX : (uInt)remaining;

				m_stream.next_out = output + producedTotal;
				m_stream.avail_out = outChunk;

				m_zlibError = inflate(&m_stream, Z_NO_FLUSH);

				size_t produced = outChunk - m_stream.avail_out;
				producedTotal += produced;

				if (m_zlibError == Z_STREAM_END) {
					m_finished = true;
					break;
				}

				if (m_zlibError != Z_OK && m_zlibError != Z_BUF_ERROR) {
					break;
				}

				if (produced == 0 && m_stream.avail_in == 0) {
					continue;
				}

				if (produced == 0 && m_zlibError == Z_BUF_ERROR) {
					break;
				}
			}

			return producedTotal;
		}

		int CZippedFile::GetChar() const {
			char ch;
			return ((CZippedFile*)this)->Read(&ch, 1) == 1 ? ch : EOF;
		}

		void CZippedFile::PutChar(int ch) {
			char byte = ch;
			this->Write(&byte, 1);
		}

		void CZippedFile::SetPos(EFilePos, int64_t) {}
		size_t CZippedFile::GetPos() const { return 0; }
		void CZippedFile::Rewind() {}
		SFileInfo CZippedFile::GetInfo() const { return {}; }

        CZippedFile* OpenZipped(const char* path, int modes, int compression, int& result) {
            IFile* baseFp = g_fpFileOpen(path, modes);
            if (baseFp == NULL) {
                return NULL;
            }

            CZippedFile* fp = g_defaultAlloc.New<CZippedFile>(baseFp, compression, result);

            if (fp == NULL) {
                FileClose(baseFp);
                result = Z_MEM_ERROR;
                return NULL;
            }

            if (!fp->Open(path, modes)) {
                FileClose(baseFp);
                fp->m_fp = NULL;
                g_defaultAlloc.Delete<CZippedFile>(fp);
                return NULL;
            }

            return fp;
        }
        
        void CloseZipped(CZippedFile* fp) {
			g_defaultAlloc.Delete<CZippedFile>(fp);
		}
    #endif

    #if defined(CDF_NO_COMPRESSION)
        IFile* OpenZipped(const char* path, int modes, int, int&) {
            return FileOpen(path, modes);
        }
    #endif
}
