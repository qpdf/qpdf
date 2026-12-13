#include <qpdf/RC4.hh>

#include <qpdf/QIntC.hh>
#include <qpdf/QPDFCryptoProvider.hh>

#include <cstring>
#include <stdexcept>

RC4::RC4(unsigned char const* key_data, int key_len) :
    crypto(QPDFCryptoProvider::getImpl())
{
    if (key_len == -1) {
        key_len = QIntC::to_int(strlen(reinterpret_cast<char const*>(key_data)));
    }
    // Some crypto providers crash on an empty key rather than reporting an error.
    if (key_len <= 0) {
        throw std::runtime_error("RC4: unsupported key length");
    }
    crypto->RC4_init(key_data, key_len);
}

void
RC4::process(unsigned char const* in_data, size_t len, unsigned char* out_data)
{
    crypto->RC4_process(in_data, len, out_data);
}

void
RC4::process(std::string_view key, std::string& data)
{
    RC4 rc4(reinterpret_cast<unsigned char const*>(key.data()), static_cast<int>(key.size()));
    rc4.process(
        reinterpret_cast<unsigned char const*>(data.data()),
        data.size(),
        reinterpret_cast<unsigned char*>(data.data()));
}
