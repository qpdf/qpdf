#include <qpdf/assert_test.h>

#include <qpdf/Pl_Buffer.hh>
#include <qpdf/QPDFSystemError.hh>
#include <qpdf/QUtil.hh>
#include <qpdf/Util.hh>

#include <climits>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>

#ifdef _WIN32
# include <io.h>
#else
# include <unistd.h>
#endif

template <class int_T>
void
test_to_number(char const* str, int_T wanted, bool error, int_T (*fn)(char const*))
{
    bool threw = false;
    bool worked = false;
    int_T result = 0;
    std::string msg;
    try {
        result = fn(str);
        worked = (wanted == result);
    } catch (std::runtime_error const& e) {
        threw = true;
        msg = e.what();
    }
    if (threw) {
        if (error) {
            std::cout << str << " to int threw (" << msg << "): PASSED" << '\n';
        } else {
            std::cout << str << " to int threw but wanted " << wanted << std::endl;
        }
    } else {
        if (worked) {
            std::cout << str << " to int: PASSED" << '\n';
        } else {
            std::cout << str << " to int failed; got " << result << std::endl;
        }
    }
}

void
test_to_int(char const* str, int wanted, bool error)
{
    test_to_number(str, wanted, error, QUtil::string_to_int);
}

void
test_to_ll(char const* str, long long wanted, bool error)
{
    test_to_number(str, wanted, error, QUtil::string_to_ll);
}

void
test_to_uint(char const* str, unsigned int wanted, bool error)
{
    test_to_number(str, wanted, error, QUtil::string_to_uint);
}

void
test_to_ull(char const* str, unsigned long long wanted, bool error)
{
    test_to_number(str, wanted, error, QUtil::string_to_ull);
}

static void
set_locale()
{
    try {
        // First try a locale known to put commas in numbers.
        std::locale::global(std::locale("en_US.UTF-8"));
    } catch (std::runtime_error&) {
        try {
            // If that fails, fall back to the user's default locale.
            std::locale::global(std::locale(""));
        } catch (std::runtime_error& e) {
            // Ignore this error on Windows without MSVC. We get
            // enough test coverage on other platforms, and mingw
            // seems to have limited locale support (as of
            // 2020-10).
#if !defined(_WIN32) || defined(_MSC_VER)
            throw e;
#endif
        }
    }
}

void
string_conversion_test()
{
    // Make sure the code produces consistent results even if we load
    // a non-C locale.
    set_locale();
    std::cout << QUtil::int_to_string(16059) << '\n'
              << QUtil::int_to_string(16059, 7) << '\n'
              << QUtil::int_to_string(16059, -7) << '\n'
              << QUtil::double_to_string(3.14159, 0, false) << '\n'
              << QUtil::double_to_string(3.14159, 3) << '\n'
              << QUtil::double_to_string(1000.123, -1024, false) << '\n'
              << QUtil::double_to_string(.1234, 5, false) << '\n'
              << QUtil::double_to_string(.0001234, 5) << '\n'
              << QUtil::double_to_string(.123456, 5) << '\n'
              << QUtil::double_to_string(.000123456, 5) << '\n'
              << QUtil::double_to_string(1.01020, 5, true) << '\n'
              << QUtil::double_to_string(1.00000, 5, true) << '\n'
              << QUtil::double_to_string(1, 5, true) << '\n'
              << QUtil::double_to_string(1, 5, false) << '\n'
              << QUtil::double_to_string(10, 2, false) << '\n'
              << QUtil::double_to_string(10, 2, true) << '\n'
              << QUtil::int_to_string_base(16059, 10) << '\n'
              << QUtil::int_to_string_base(16059, 8) << '\n'
              << QUtil::int_to_string_base(16059, 16) << '\n'
              << QUtil::int_to_string_base(5000093552LL, 10) << '\n'
              << QUtil::int_to_string(-5, 5) << '\n'
              << QUtil::int_to_string_base(-255, 16, 6) << '\n';

    std::string embedded_null = "one";
    embedded_null += '\0';
    embedded_null += "two";
    std::cout << embedded_null.c_str() << '\n';
    std::cout << embedded_null.length() << '\n';
    char* tmp = QUtil::copy_string(embedded_null);
    if (memcmp(tmp, embedded_null.c_str(), 7) == 0) {
        std::cout << "compare okay" << '\n';
    } else {
        std::cout << "compare failed" << '\n';
    }
    delete[] tmp;
    // Also test with make_shared_cstr and make_unique_cstr
    auto tmp2 = QUtil::make_shared_cstr(embedded_null);
    if (memcmp(tmp2.get(), embedded_null.c_str(), 7) == 0) {
        std::cout << "compare okay" << '\n';
    } else {
        std::cout << "compare failed" << '\n';
    }
    auto tmp3 = QUtil::make_unique_cstr(embedded_null);
    if (memcmp(tmp3.get(), embedded_null.c_str(), 7) == 0) {
        std::cout << "compare okay" << '\n';
    } else {
        std::cout << "compare failed" << '\n';
    }

    std::string int_max_str = QUtil::int_to_string(INT_MAX);
    std::string int_min_str = QUtil::int_to_string(INT_MIN);
    long long int_max_plus_1 = static_cast<long long>(INT_MAX) + 1;
    long long int_min_minus_1 = static_cast<long long>(INT_MIN) - 1;
    std::string int_max_plus_1_str = QUtil::int_to_string(int_max_plus_1);
    std::string int_min_minus_1_str = QUtil::int_to_string(int_min_minus_1);
    std::string small_positive = QUtil::uint_to_string(16059U);
    std::string small_negative = QUtil::int_to_string(-16059);
    test_to_int(int_min_str.c_str(), INT_MIN, false);
    test_to_int(int_max_str.c_str(), INT_MAX, false);
    test_to_int(int_max_plus_1_str.c_str(), 0, true);
    test_to_int(int_min_minus_1_str.c_str(), 0, true);
    test_to_int("9999999999999999999999999", 0, true);
    test_to_ll(int_max_plus_1_str.c_str(), int_max_plus_1, false);
    test_to_ll(int_min_minus_1_str.c_str(), int_min_minus_1, false);
    test_to_ll("99999999999999999999999999999999999999999999999999", 0, true);
    test_to_uint(small_positive.c_str(), 16059U, false);
    test_to_uint(small_negative.c_str(), 0, true);
    test_to_uint("9999999999", 0, true);
    test_to_ull(small_positive.c_str(), 16059U, false);
    test_to_ull(small_negative.c_str(), 0, true);
}

void
os_wrapper_test()
{
    try {
        std::cout << "before remove" << '\n';
        QUtil::os_wrapper("remove file", remove("/this/file/does/not/exist"));
        std::cout << "after remove" << '\n';
    } catch (std::runtime_error& s) {
        std::cout << "exception: " << s.what() << '\n';
    }
}

void
fopen_wrapper_test()
{
    try {
        std::cout << "before fopen" << '\n';
        FILE* f = QUtil::safe_fopen("/this/file/does/not/exist", "r");
        std::cout << "after fopen" << '\n';
        (void)fclose(f);
    } catch (QPDFSystemError& s) {
        std::cout << "exception: " << s.what() << '\n';
        assert(s.getErrno() != 0);
    }

    assert(QUtil::file_can_be_opened("qutil.out"));
    assert(!QUtil::file_can_be_opened("/does/not/exist"));
}

void
getenv_test()
{
    std::string val;
    std::cout << "IN_TESTSUITE: " << QUtil::get_env("IN_TESTSUITE", &val) << ": " << val << '\n';
    // Hopefully this environment variable is not defined.
    std::cout << "HAGOOGAMAGOOGLE: " << QUtil::get_env("HAGOOGAMAGOOGLE") << '\n';
}

static void
print_utf8(unsigned long val)
{
    std::string result = QUtil::toUTF8(val);
    std::cout << "0x" << QUtil::uint_to_string_base(val, 16) << " ->";
    if (val < 0xfffe) {
        std::cout << " " << result;
    } else {
        // Emacs has trouble with utf-8 encoding files with characters
        // outside the 16-bit portion, so just show the character
        // values.
        for (auto const& ch: result) {
            std::cout << " "
                      << QUtil::int_to_string_base(
                             static_cast<int>(static_cast<unsigned char>(ch)), 16, 2);
        }
    }
    std::cout << '\n';

    // Boundary conditions for QUtil::get_next_utf8_codepoint, which is
    // also tested indirectly through test_pdf_unicode.cc.
    std::string utf8 = "\xcf\x80\xcf\x30\xEF\xBF\x30\x31\xcf";
    size_t pos = 0;
    bool error = false;
    assert(QUtil::get_next_utf8_codepoint(utf8, pos, error) == 0x3c0);
    assert(pos == 2);
    assert(!error);
    assert(QUtil::get_next_utf8_codepoint(utf8, pos, error) == 0xfffd);
    assert(pos == 3);
    assert(error);
    assert(QUtil::get_next_utf8_codepoint(utf8, pos, error) == 0x30);
    assert(pos == 4);
    assert(!error);
    assert(QUtil::get_next_utf8_codepoint(utf8, pos, error) == 0xfffd);
    assert(pos == 6);
    assert(error);
    assert(QUtil::get_next_utf8_codepoint(utf8, pos, error) == 0x30);
    assert(pos == 7);
    assert(!error);
    assert(QUtil::get_next_utf8_codepoint(utf8, pos, error) == 0x31);
    assert(pos == 8);
    assert(!error);
    assert(QUtil::get_next_utf8_codepoint(utf8, pos, error) == 0xfffd);
    assert(pos == 9);
    assert(error);
}

void
to_utf8_test()
{
    print_utf8(0x41UL);
    print_utf8(0xF7UL);
    print_utf8(0x3c0UL);
    print_utf8(0x16059UL);
    print_utf8(0x7fffffffUL);
    try {
        print_utf8(0x80000000UL);
    } catch (std::runtime_error& e) {
        std::cout << "0x80000000: " << e.what() << '\n';
    }

    // Overlong characters: characters represented by more bytes than necessary.
    size_t pos = 0;
    std::string utf8 = "\xC0\x81"                 // 1 << 7
                       "\xE0\x80\x82"             // 1 << 11
                       "\xF0\x80\x80\x83"         // 1 << 16
                       "\xF8\x80\x80\x80\x84"     // 1 << 21
                       "\xFC\x80\x80\x80\x80\x85" // 1 << 26
                       "\xF8\x80\x81\x80\x80";    // 1 << 21, value >= 1 << 12
    auto check = [&pos, &utf8](unsigned long val, unsigned long wanted_pos) {
        bool error = false;
        assert(
            QUtil::get_next_utf8_codepoint(utf8, pos, error) == val && error && pos == wanted_pos);
    };
    check(1, 2);
    check(2, 5);
    check(3, 9);
    check(4, 14);
    check(5, 20);
    check(0x1000, 25);
}

static void
print_utf16(unsigned long val)
{
    std::string result = QUtil::toUTF16(val);
    std::cout << "0x" << QUtil::uint_to_string_base(val, 16) << " ->";
    for (auto const& ch: result) {
        std::cout << " "
                  << QUtil::int_to_string_base(
                         static_cast<int>(static_cast<unsigned char>(ch)), 16, 2);
    }
    std::cout << '\n';
}

void
to_utf16_test()
{
    print_utf16(0x41UL);
    print_utf16(0xF7UL);
    print_utf16(0x3c0UL);
    print_utf16(0x16059UL);
    print_utf16(0xdeadUL);
    print_utf16(0x7fffffffUL);
    print_utf16(0x80000000UL);

    std::string s(QUtil::utf8_to_utf16("\xcf\x80"));
    std::cout << QUtil::utf16_to_utf8(s) << '\n';
    std::cout << QUtil::utf16_to_utf8(s + ".") << '\n';
    std::cout << "LE: " << QUtil::utf16_to_utf8("\xff\xfe\xc0\x03") << '\n';
}

void
utf8_to_ascii_test()
{
    char const* input = "\302\277Does \317\200 have fingers?";
    std::cout << input << '\n'
              << QUtil::utf8_to_ascii(input) << '\n'
              << QUtil::utf8_to_ascii(input, '*') << '\n';
    std::string a = QUtil::utf8_to_win_ansi(input, '*');
    std::string b = QUtil::utf8_to_mac_roman(input, '*');
    std::cout << "<" << QUtil::int_to_string_base(static_cast<unsigned char>(a.at(0)), 16, 2) << ">"
              << a.substr(1) << '\n'
              << "<" << QUtil::int_to_string_base(static_cast<unsigned char>(b.at(0)), 16, 2) << ">"
              << b.substr(1) << '\n';
}

void
transcoding_test(
    std::string (*to_utf8)(std::string const&),
    std::string (*from_utf8)(std::string const&, char),
    int first,
    int last,
    std::string unknown)
{
    std::string in(" ");
    std::string out;
    std::string back;
    for (int i = first; i <= last; ++i) {
        in.at(0) = static_cast<char>(static_cast<unsigned char>(i));
        out = (*to_utf8)(in);
        std::string wanted = (out == "\xef\xbf\xbd") ? unknown : in;
        back = (*from_utf8)(out, '?');
        if (back != wanted) {
            std::cout << i << ": " << in << " -> " << out << " -> " << back << " (wanted " << wanted
                      << ")" << '\n';
        }
    }
}

void
check_analyze(std::string const& str, bool has8bit, bool utf8, bool utf16)
{
    bool has_8bit_chars = false;
    bool is_valid_utf8 = false;
    bool is_utf16 = false;
    QUtil::analyze_encoding(str, has_8bit_chars, is_valid_utf8, is_utf16);
    if (!((has_8bit_chars == has8bit) && (is_valid_utf8 == utf8) && (is_utf16 == utf16))) {
        std::cout << "analysis failed: " << str << ": 8bit: " << has_8bit_chars
                  << ", utf8: " << is_valid_utf8 << ", utf16: " << is_utf16 << '\n';
    }
}

void
explicit_utf8_test()
{
    // cSpell:ignore xbfnot xbenot
    assert(QUtil::is_explicit_utf8("\xef\xbb\xbfnot empty"));
    assert(QUtil::is_explicit_utf8("\xef\xbb\xbf"));
    assert(!QUtil::is_explicit_utf8("\xef\xbb\xbenot explicit"));
    assert(!QUtil::is_explicit_utf8("\xef\xbe\xbfnot explicit"));
    assert(!QUtil::is_explicit_utf8("\xee\xbb\xbfnot explicit"));
}

void
print_alternatives(std::string const& str)
{
    std::vector<std::string> result = QUtil::possible_repaired_encodings(str);
    size_t n = result.size();
    for (size_t i = 0; i < n; ++i) {
        std::cout << i << ": " << QUtil::hex_encode(result.at(i)) << '\n';
    }
}

void
transcoding_test()
{
    transcoding_test(&QUtil::pdf_doc_to_utf8, &QUtil::utf8_to_pdf_doc, 127, 160, "\x9f");
    std::cout << "bidirectional pdf doc done" << '\n';
    transcoding_test(&QUtil::pdf_doc_to_utf8, &QUtil::utf8_to_pdf_doc, 24, 31, "?");
    std::cout << "bidirectional pdf doc low done" << '\n';
    transcoding_test(&QUtil::win_ansi_to_utf8, &QUtil::utf8_to_win_ansi, 128, 160, "?");
    std::cout << "bidirectional win ansi done" << '\n';
    transcoding_test(&QUtil::mac_roman_to_utf8, &QUtil::utf8_to_mac_roman, 128, 255, "?");
    std::cout << "bidirectional mac roman done" << '\n';
    check_analyze("pi = \317\200", true, true, false);
    check_analyze("pi != \317", true, false, false);
    check_analyze("pi != 22/7", false, false, false);
    check_analyze("\xE0\x80\x82", true, false, false);
    check_analyze(std::string("\xfe\xff\x00\x51", 4), true, false, true);
    check_analyze(std::string("\xff\xfe\x51\x00", 4), true, false, true);
    std::cout << "analysis done" << '\n';
    std::string input1("a\302\277b");
    std::string input2("a\317\200b");
    std::string input3("ab");
    std::string output;
    assert(!QUtil::utf8_to_ascii(input1, output));
    assert(!QUtil::utf8_to_ascii(input2, output));
    assert(QUtil::utf8_to_ascii(input3, output));
    assert(QUtil::utf8_to_win_ansi(input1, output));
    assert(!QUtil::utf8_to_win_ansi(input2, output));
    assert(QUtil::utf8_to_win_ansi(input3, output));
    assert(QUtil::utf8_to_mac_roman(input1, output));
    assert(!QUtil::utf8_to_mac_roman(input2, output));
    assert(QUtil::utf8_to_mac_roman(input3, output));
    assert(QUtil::utf8_to_pdf_doc(input1, output));
    assert(!QUtil::utf8_to_pdf_doc(input2, output));
    assert(QUtil::utf8_to_pdf_doc(input3, output));
    std::cout << "alternatives" << '\n';
    // char     name            mac     win     pdf-doc
    // U+0192   florin          304     203     206
    // U+00A9   copyright       251     251     251
    // U+00E9   eacute          216     351     351
    // U+017E   zcaron          -       236     236
    std::string pdfdoc = "\206\251\351\236";
    std::string utf8 = QUtil::pdf_doc_to_utf8(pdfdoc);
    print_alternatives(pdfdoc);
    print_alternatives(utf8);
    print_alternatives("quack");
    std::cout << "done alternatives" << '\n';
    // These are characters are either valid in PDFDoc and invalid in
    // UTF-8 or the other way around.
    std::string other("w\x18w\x19w\x1aw\x1bw\x1cw\x1dw\x1ew\x1fw\x7fw");
    // cSpell: ignore xadw
    std::string other_doc = other + "\x9fw\xadw";
    std::cout << QUtil::pdf_doc_to_utf8(other_doc) << '\n';
    std::string other_utf8 = other + QUtil::toUTF8(0x9f) + "w" + QUtil::toUTF8(0xad) + "w";
    std::string other_to_utf8;
    assert(!QUtil::utf8_to_pdf_doc(other_utf8, other_to_utf8));
    std::cout << other_to_utf8 << '\n';
    std::cout << "done other characters\n";
    // These valid UTF8 strings when converted to PDFDoc would end up
    // with a byte sequence that would be recognized as UTF-8 or
    // UTF-16 rather than PDFDoc. A special case is required to store
    // them as UTF-16 rather than PDFDoc.
    static std::string fe_ff("\xc3\xbe\xc3\xbf potato");
    static std::string ff_fe("\xc3\xbf\xc3\xbe potato");
    static std::string ef_bb_bf("\xc3\xaf\xc2\xbb\xc2\xbf potato");
    assert(!QUtil::utf8_to_pdf_doc(fe_ff, pdfdoc));
    assert(pdfdoc == "?\xfe\xff potato");
    assert(!QUtil::utf8_to_pdf_doc(ff_fe, pdfdoc));
    assert(pdfdoc == "?\xff\xfe potato");
    assert(!QUtil::utf8_to_pdf_doc(ef_bb_bf, pdfdoc));
    assert(pdfdoc == "?\xef\xbb\xbf potato");
    assert(QUtil::utf8_to_pdf_doc("\xc3\xbe\xc3\xbe", pdfdoc));
    assert(QUtil::utf8_to_pdf_doc("\xc3\xaf\xc2\xbb\xc2\xbe", pdfdoc));
}

void
print_whoami(char const* str)
{
    auto dup = QUtil::make_unique_cstr(str);
    std::cout << QUtil::getWhoami(dup.get()) << '\n';
}

void
get_whoami_test()
{
    print_whoami("a/b/c/quack1");
    print_whoami("a/b/c/quack2.exe");
    print_whoami("a\\b\\c\\quack3");
    print_whoami("a\\b\\c\\quack4.exe");
}

void
assert_same_file(char const* file1, char const* file2, bool expected)
{
    bool actual = QUtil::same_file(file1, file2);
    std::cout << "file1: -" << (file1 ? file1 : "(null)") << "-, file2: -"
              << (file2 ? file2 : "(null)") << "-; same: " << actual << ": "
              << ((actual == expected) ? "PASS" : "FAIL") << '\n';
}

void
same_file_test()
{
    try {
        fclose(QUtil::safe_fopen("qutil.out", "r"));
        fclose(QUtil::safe_fopen("other-file", "r"));
    } catch (std::exception const&) {
        std::cout << "same_file_test expects to have qutil.out and other-file"
                     " exist in the current directory\n";
        return;
    }
    assert_same_file("qutil.out", "./qutil.out", true);
    assert_same_file("qutil.out", "qutil.out", true);
    assert_same_file("qutil.out", "other-file", false);
    assert_same_file("qutil.out", "", false);
    assert_same_file("qutil.out", nullptr, false);
    assert_same_file("", "qutil.out", false);
}

void
path_test()
{
    auto check = [](bool print, std::string const& a, std::string const& b) {
        auto result = QUtil::path_basename(a);
        if (print) {
            std::cout << a << " -> " << result << '\n';
        }
        assert(result == b);
    };

#ifdef _WIN32
    check(false, "asdf\\qwer", "qwer");
    check(false, "asdf\\qwer/\\", "qwer");
#endif
    check(true, "////", "/");
    check(true, "a/b/cdef", "cdef");
    check(true, "a/b/cdef/", "cdef");
    check(true, "/", "/");
    check(true, "", "");
    check(true, "quack", "quack");
}

void
read_from_file_test()
{
    std::list<std::string> lines = QUtil::read_lines_from_file("other-file");
    for (auto const& line: lines) {
        std::cout << line << '\n';
    }
    // Test the other versions and make sure we get the same results
    {
        std::ifstream infs("other-file", std::ios_base::binary);
        assert(QUtil::read_lines_from_file(infs) == lines);
        FILE* fp = QUtil::safe_fopen("other-file", "rb");
        assert(QUtil::read_lines_from_file(fp) == lines);
        fclose(fp);
    }

    // Test with EOL preservation
    std::list<std::string> lines2 = QUtil::read_lines_from_file("other-file", true);
    auto line = lines2.begin();
    assert(37 == (*line).length());
    assert('.' == (*line).at(35));
    assert('\n' == (*line).at(36));
    ++line;
    assert(24 == (*line).length());
    assert('.' == (*line).at(21));
    assert('\r' == (*line).at(22));
    assert('\n' == (*line).at(23));
    ++line;
    assert(24591 == (*line).length());
    assert('.' == (*line).at(24589));
    assert('\n' == (*line).at(24590));
    // Test the other versions and make sure we get the same results
    {
        std::ifstream infs("other-file", std::ios_base::binary);
        assert(QUtil::read_lines_from_file(infs, true) == lines2);
        FILE* fp = QUtil::safe_fopen("other-file", "rb");
        assert(QUtil::read_lines_from_file(fp, true) == lines2);
        fclose(fp);
    }

    std::shared_ptr<char> buf;
    size_t size = 0;
    QUtil::read_file_into_memory("other-file", buf, size);
    std::cout << "read " << size << " bytes" << '\n';
    char const* p = buf.get();
    assert(size == 24652);
    assert(memcmp(p, "This file is used for qutil testing.", 36) == 0);
    assert(p[59] == static_cast<char>(13));
    assert(memcmp(p + 24641, "very long.", 10) == 0);
    Pl_Buffer b2("buffer");
    // QUtil::file_provider also exercises QUtil::pipe_file
    QUtil::file_provider("other-file")(&b2);
    auto buf2 = b2.getBufferSharedPointer();
    assert(buf2->getSize() == size);
    assert(memcmp(buf2->getBuffer(), p, size) == 0);

    auto s = QUtil::read_file_into_string("other-file");
    std::cout << "read " << s.size() << " bytes" << '\n';
    assert(s.size() == 24652);
    assert(s.substr(0, 36) == "This file is used for qutil testing.");
    assert(s.substr(24641, 10) == "very long.");
}

void
assert_hex_encode(std::string const& input, std::string const& expected)
{
    std::string actual = QUtil::hex_encode(input);
    if (expected != actual) {
        std::cout << "hex encode " << input << ": expected = " << expected
                  << "; actual = " << actual << '\n';
    }
}

void
assert_hex_decode(std::string const& input, std::string const& expected)
{
    std::string actual = QUtil::hex_decode(input);
    if (expected != actual) {
        std::cout << "hex encode " << input << ": expected = " << expected
                  << "; actual = " << actual << '\n';
    }
}

void
hex_encode_decode_test()
{
    std::cout << "begin hex encode/decode\n";
    assert_hex_encode("", "");
    assert_hex_encode("Potato", "506f7461746f");
    std::string with_null(
        "a\367"
        "00w");
    with_null[3] = '\0';
    assert_hex_encode(with_null, "61f7300077");
    assert_hex_decode("", "");
    assert_hex_decode("61F7-3000-77", with_null);
    assert_hex_decode("41455", "AEP");
    std::cout << "end hex encode/decode\n";
}

static void
assert_no_file(char const* filename)
{
    try {
        fclose(QUtil::safe_fopen(filename, "r"));
        assert(false);
    } catch (QPDFSystemError&) {
    }
}

void
rename_delete_test()
{
    std::shared_ptr<char> buf;
    size_t size = 0;

    try {
        QUtil::remove_file("old\xcf\x80");
    } catch (QPDFSystemError&) {
    }
    assert_no_file("old\xcf\x80");
    std::cout << "create file" << '\n';
    ;
    FILE* f1 = QUtil::safe_fopen("old\xcf\x80", "w");
    fprintf(f1, "one");
    fclose(f1);
    QUtil::read_file_into_memory("old\xcf\x80", buf, size);
    assert(memcmp(buf.get(), "one", 3) == 0);
    std::cout << "rename file" << '\n';
    ;
    QUtil::rename_file("old\xcf\x80", "old\xcf\x80.~tmp");
    QUtil::read_file_into_memory("old\xcf\x80.~tmp", buf, size);
    assert(memcmp(buf.get(), "one", 3) == 0);
    assert_no_file("old\xcf\x80");
    std::cout << "create file" << '\n';
    ;
    f1 = QUtil::safe_fopen("old\xcf\x80", "w");
    fprintf(f1, "two");
    fclose(f1);
    std::cout << "rename over existing" << '\n';
    ;
    QUtil::rename_file("old\xcf\x80", "old\xcf\x80.~tmp");
    QUtil::read_file_into_memory("old\xcf\x80.~tmp", buf, size);
    assert(memcmp(buf.get(), "two", 3) == 0);
    assert_no_file("old\xcf\x80");
    std::cout << "delete file" << '\n';
    ;
    QUtil::remove_file("old\xcf\x80.~tmp");
    assert_no_file("old\xcf\x80");
    assert_no_file("old\xcf\x80.~tmp");
}

void
timestamp_test()
{
    auto check = [](QUtil::QPDFTime const& t) {
        std::string pdf = QUtil::qpdf_time_to_pdf_time(t);
        std::string iso8601 = QUtil::qpdf_time_to_iso8601(t);
        std::cout << pdf << '\n' << iso8601 << '\n';
        QUtil::QPDFTime t2;
        std::string iso8601_2;
        assert(QUtil::pdf_time_to_qpdf_time(pdf, &t2));
        assert(QUtil::qpdf_time_to_pdf_time(t2) == pdf);
        assert(QUtil::pdf_time_to_iso8601(pdf, iso8601_2));
        assert(iso8601 == iso8601_2);
    };
    check(QUtil::QPDFTime(2021, 2, 9, 14, 49, 25, 300));
    check(QUtil::QPDFTime(2021, 2, 10, 1, 19, 25, -330));
    check(QUtil::QPDFTime(2021, 2, 9, 19, 19, 25, 0));
    assert(!QUtil::pdf_time_to_qpdf_time("potato"));
    assert(QUtil::pdf_time_to_qpdf_time("D:20210211064743Z"));
    assert(QUtil::pdf_time_to_qpdf_time("D:20210211064743-05'00'"));
    assert(QUtil::pdf_time_to_qpdf_time("D:20210211064743+05'30'"));
    assert(QUtil::pdf_time_to_qpdf_time("D:20210211064743"));
    // Round trip on the current time without actually printing it.
    // Manual testing was done to ensure that we are actually getting
    // back the current time in various time zones.
    assert(
        QUtil::pdf_time_to_qpdf_time(QUtil::qpdf_time_to_pdf_time(QUtil::get_current_qpdf_time())));
}

void
is_long_long_test()
{
    auto check = [](char const* s, bool v) {
        if (QUtil::is_long_long(s) != v) {
            std::cout << "failed: " << s << '\n';
        }
    };
    check("12312312", true);
    check("12312312.34", false);
    check("-12312312", true);
    check("-12312312.34", false);
    check("1e2", false);
    check("9223372036854775807", true);
    check("9223372036854775808", false);
    check("-9223372036854775808", true);
    check("-9223372036854775809", false);
    check("123123123123123123123123123123123123", false);
    check("potato", false);
    check("0123", false);
    std::cout << "done" << '\n';
}

void
memory_usage_test()
{
    auto u1 = QUtil::get_max_memory_usage();
    if (u1 > 0) {
        auto x = QUtil::make_shared_array<int>(10 << 20);
        auto u2 = QUtil::get_max_memory_usage();
        assert(u2 > u1);
    }
    std::cout << "memory usage okay" << '\n';
}

void
error_handler_test()
{
    qpdf::util::assertion(true, "msg1");
    try {
        qpdf::util::assertion(false, "msg2");
    } catch (std::logic_error const& e) {
        std::cout << "caught exception: " << e.what() << '\n';
    }
    qpdf::util::internal_error_if(false, "msg3");
    try {
        qpdf::util::internal_error_if(true, "msg4");
    } catch (std::logic_error const& e) {
        std::cout << "caught exception: " << e.what() << '\n';
    }
    qpdf::util::no_ci_rt_error_if(false, "msg5");
    try {
        qpdf::util::no_ci_rt_error_if(true, "msg6");
    } catch (std::runtime_error const& e) {
        std::cout << "caught exception: " << e.what() << '\n';
    }
}

int
main(int argc, char* argv[])
{
    try {
        std::cout << "---- string conversion" << '\n';
        string_conversion_test();
        std::cout << "---- os wrapper" << '\n';
        os_wrapper_test();
        std::cout << "---- fopen" << '\n';
        fopen_wrapper_test();
        std::cout << "---- getenv" << '\n';
        getenv_test();
        std::cout << "---- utf8" << '\n';
        to_utf8_test();
        explicit_utf8_test();
        std::cout << "---- utf16" << '\n';
        to_utf16_test();
        std::cout << "---- utf8_to_ascii" << '\n';
        utf8_to_ascii_test();
        std::cout << "---- transcoding" << '\n';
        transcoding_test();
        std::cout << "---- whoami" << '\n';
        get_whoami_test();
        std::cout << "---- file" << '\n';
        same_file_test();
        std::cout << "---- path" << '\n';
        path_test();
        std::cout << "---- read from file" << '\n';
        read_from_file_test();
        std::cout << "---- hex encode/decode" << '\n';
        hex_encode_decode_test();
        std::cout << "---- rename/delete" << '\n';
        rename_delete_test();
        std::cout << "---- timestamp" << '\n';
        timestamp_test();
        std::cout << "---- is_long_long" << '\n';
        is_long_long_test();
        std::cout << "---- memory usage" << '\n';
        memory_usage_test();
        std::cout << "---- error handlers" << '\n';
        error_handler_test();
    } catch (std::exception& e) {
        std::cout << "unexpected exception: " << e.what() << '\n';
    }

    return 0;
}
