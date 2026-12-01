#include "CML.h"

#include "hlib/New.h"
#include "hlib/Filesystem.h"

namespace cml {
    hlib::IFile* OpenZipped(const char* sPath, int modes, int compression, int& error);
    EBinaryError ReadObjectHeader(hlib::IFile* pStream, SObjectInfo& header, string_t& name);

    void CBinaryParser::Reset() {
        if(m_file != NULL) {
            hlib::FileClose(m_file);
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
        IFile* fp = OpenZipped(sPath, EFileMode::Read, 0, zlib_code);

        if(fp == NULL) {
            FileClose(fp);
            return EBinaryError::NoFile;
        }

        if(zlib_code != 0) {
            FileClose(fp);
            return EBinaryError::CompressionError;
        }

        size_t bytes = fp->Read(&m_header, sizeof(m_header));
        if(bytes != sizeof(m_header)) {
            FileClose(fp);
            return EBinaryError::UnexpectedEOF;
        }

        if(m_header.formatNum != CDF_MAGIC_NUMBER) {
            FileClose(fp);
            return EBinaryError::MagicNumberMismatch;
        }

        if(m_header.version.major != CDF_VERSION_MAJOR) {
            FileClose(fp);
            return EBinaryError::VersionMismatch;
        }

        m_root = CreateObject(EObjectClass::Object);
        if(m_root == NIL) {
            FileClose(fp);
            return EBinaryError::AllocFailure;
        }

        SObjectInfo rootInfo;
        string_t rootName;

        EBinaryError code = ReadObjectHeader(fp, rootInfo, rootName);
        if(code != EBinaryError::Ok) {
            FileClose(fp);
            return code;
        }

        code = m_root.Deserialize(fp, rootInfo);
        if(code != EBinaryError::Ok) {
            FileClose(fp);
            return code;
        }

        FileClose(fp);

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
        IFile* fp = OpenZipped(sPath, EFileMode::Write, compression, result);

        if(fp == NULL) {
            return EBinaryError::NoFile;
        }

        if(result != 0) {
            return EBinaryError::CompressionError;
        }

        SCDFHead header;
            header.formatNum        = CDF_MAGIC_NUMBER;
            header.version.major    = CDF_VERSION_MAJOR;
            header.version.minor    = CDF_VERSION_MINOR;

        size_t bytes = fp->Write(&header, sizeof(header));
        if(bytes != sizeof(header)) {
            FileClose(fp);
            return EBinaryError::WriteError;
        }
        
        EBinaryError code = pObj.Serialize(fp, NULL);

        if(code != EBinaryError::Ok) {
            FileClose(fp);
            return code;
        }

        FileClose(fp);

        return EBinaryError::Ok;
    }
}
