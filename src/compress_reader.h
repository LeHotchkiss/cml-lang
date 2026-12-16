#ifndef CML_ZLIB_STREAM_H
#define CML_ZLIB_STREAM_H

#include "hlib/Filesystem.h"

#if !defined(CDF_NO_COMPRESSION)
	#define COMPR_BUFFER_SIZE (1024 * 2)

	#include "zlib/zlib.h"

	void* zlibAlloc(void*, unsigned items, unsigned size);
	void zlibFree(void*, void* addr);

	namespace cml {
		class CZippedFile final : public hlib::IFile {
			friend CZippedFile* OpenZipped(const char* path, int modes, int compression, int& result);
			friend void CloseZipped(CZippedFile*);

			hlib::IFile* m_fp             = NULL;
			int m_compression       = 9;
			z_stream m_stream       = {};
			int& m_zlibError;
			int m_modes             = 0;
			bool m_finished         = false;

			uint8_t m_inputBuffer[COMPR_BUFFER_SIZE];

			public:
				CZippedFile(hlib::IFile* fp, int compression, int& error);			
				~CZippedFile() override;

				bool Open(const char*, int modes);
				void Close();

				size_t Write(void* data, size_t size);
				size_t Read(void* data, size_t size);

				int GetChar() const;
				void PutChar(int ch);

				void SetPos(hlib::EFilePos, int64_t);
				size_t GetPos() const;
				void Rewind();
				hlib::SFileInfo GetInfo() const;
		};
	}
#endif //CDF_NO_COMPRESSION
	
namespace cml {
	CZippedFile* OpenZipped(const char* sPath, int modes, int compression, int& error);
    void CloseZipped(CZippedFile* fp);
}

#endif
