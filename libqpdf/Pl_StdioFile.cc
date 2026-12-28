#include <qpdf/qpdf-config.h> // include first for large file support

#include <qpdf/Pl_StdioFile.hh>

#include <qpdf/QUtil.hh>
#include <qpdf/Util.hh>

#include <cerrno>
#include <stdexcept>

using namespace qpdf;

class Pl_StdioFile::Members
{
  public:
    Members(FILE* f) :
        file(f)
    {
    }
    Members(Members const&) = delete;
    ~Members() = default;

    FILE* file;
};

Pl_StdioFile::Pl_StdioFile(char const* identifier, FILE* f) :
    Pipeline(identifier, nullptr),
    m(std::make_unique<Members>(f))
{
}

// Must be explicit and not inline -- see QPDF_DLL_CLASS in DLL.h
Pl_StdioFile::~Pl_StdioFile() = default;

void
Pl_StdioFile::write(unsigned char const* buf, size_t len)
{
    // A short count is always an error. Writing the rest again could succeed even though data that
    // was already buffered has been lost.
    if (fwrite(buf, 1, len, m->file) < len) {
        QUtil::throw_system_error(identifier + ": Pl_StdioFile::write");
    }
}

void
Pl_StdioFile::finish()
{
    if (fflush(m->file) != 0) {
        util::assertion(
            errno != EBADF, identifier + ": Pl_StdioFile::finish: stream already closed");
        QUtil::throw_system_error(identifier + ": Pl_StdioFile::finish");
    }
}
