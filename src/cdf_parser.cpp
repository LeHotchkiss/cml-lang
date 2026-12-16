#include "CML.h"

#include "hlib/Allocator.h"
#include "hlib/Filesystem.h"
#include "hlib/Util.h"

#include "settings.h"
#include "compress_reader.h"

namespace cml {    
    EBinaryError ReadObjectHeader(hlib::IFile* pStream, SObjectInfo& header, string_t& name);

    void CBinaryParser::Reset() {
        if(m_file != NULL) {
            FileClose(m_file);
            m_file = NULL;
        }

        if(m_root != NIL) {
            DeleteObject(m_root);
            m_root = NIL;
        }
    }
    
    CObject CBinaryParser::Root() {
        return m_root;
    }

    EBinaryError CBinaryParser::Parse(const char* sPath) {
        using namespace hlib;

        this->Reset();

        int zlib_code = 0;
        CZippedFile* fp = OpenZipped(sPath, EFileMode::Read, 0, zlib_code);

        if(fp == NULL) {
            return EBinaryError::NoFile;
        }
        
        HlibDefer(fp,
			CloseZipped(fp);
        );

        if(zlib_code != 0) {
            return EBinaryError::CompressionError;
        }

        size_t bytes = fp->Read(&m_header, sizeof(m_header));
        if(bytes != sizeof(m_header)) {
            return EBinaryError::UnexpectedEOF;
        }

        if(m_header.formatNum != CDF_MAGIC_NUMBER) {
            return EBinaryError::MagicNumberMismatch;
        }

        if(m_header.version.major != CDF_VERSION_MAJOR) {
            return EBinaryError::VersionMismatch;
        }

        m_root = CreateObject(EObjectClass::Object);
        if(m_root == NIL) {
            return EBinaryError::AllocFailure;
        }

        SObjectInfo rootInfo;
        string_t rootName;

        EBinaryError code = ReadObjectHeader(fp, rootInfo, rootName);
        if(code != EBinaryError::Ok) {
            return code;
        }

        code = m_root.Deserialize(fp, rootInfo);
        if(code != EBinaryError::Ok) {
            return code;
        }

        return EBinaryError::Ok;
    }

    CBinaryParser::~CBinaryParser() {
        this->Reset();
    }
}

using namespace hlib;

namespace cml {
    EBinaryError WriteBinary(const char* sPath, CObject pObj, int compression) {
        int result = 0;
        CZippedFile* fp = OpenZipped(sPath, EFileMode::Write, compression, result);

        if(fp == NULL) {
            return EBinaryError::NoFile;
        }
        
		HlibDefer(fp, 
			CloseZipped(fp);
		);

        if(result != 0) {
            return EBinaryError::CompressionError;
        }

        SCDFHead header;
            header.formatNum        = CDF_MAGIC_NUMBER;
            header.version.major    = CDF_VERSION_MAJOR;
            header.version.minor    = CDF_VERSION_MINOR;

        size_t bytes = fp->Write(&header, sizeof(header));
        if(bytes != sizeof(header)) {
            return EBinaryError::WriteError;
        }
        
        EBinaryError code = pObj.Serialize(fp, NULL);

        if(code != EBinaryError::Ok) {
            return code;
        }

        return EBinaryError::Ok;
    }
}
