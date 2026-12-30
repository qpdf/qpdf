#include <qpdf/assert_test.h>

// This program tests global limits and settings

#include <qpdf/QPDF.hh>

#include <qpdf/Pl_DCT.hh>
#include <qpdf/Pl_Discard.hh>
#include <qpdf/Pl_Flate.hh>
#include <qpdf/Pl_PNGFilter.hh>
#include <qpdf/Pl_RunLength.hh>
#include <qpdf/Pl_String.hh>
#include <qpdf/Pl_TIFFPredictor.hh>
#include <qpdf/QIntC.hh>
#include <qpdf/QPDFJob.hh>
#include <qpdf/QPDFObjectHandle_private.hh>
#include <qpdf/QUtil.hh>
#include <qpdf/global.hh>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>

using namespace qpdf::global;
using namespace qpdf::global::options;
using namespace qpdf::global::limits;
using namespace qpdf::util;

static char const* whoami = nullptr;

void
usage()
{
    std::cerr << "Usage: " << whoami << " n filename1 [arg2]" << '\n';
    exit(2);
}

// Test global limits.
static void
test_0(QPDF&, char const*)
{
    // Check default values
    assert(parser_max_nesting() == 499);
    assert(parser_max_errors() == 15);
    assert(parser_max_container_size() == std::numeric_limits<uint32_t>::max());
    assert(parser_max_container_size_damaged() == 5'000);
    assert(max_stream_filters() == 25);
    assert(default_limits());

    // Check default for document max warnings (0 == no limit)
    assert(doc_max_warnings() == 0);

    // Test disabling optional default limits
    default_limits(false);
    assert(parser_max_nesting() == 499);
    assert(parser_max_errors() == 0);
    assert(parser_max_container_size() == std::numeric_limits<uint32_t>::max());
    assert(parser_max_container_size_damaged() == std::numeric_limits<uint32_t>::max());
    assert(max_stream_filters() == std::numeric_limits<uint32_t>::max());
    assert(!default_limits());

    // Check disabling default limits is irreversible
    default_limits(true);
    assert(!default_limits());

    // Test setting limits
    parser_max_nesting(11);
    parser_max_errors(12);
    parser_max_container_size(13);
    parser_max_container_size_damaged(14);
    max_stream_filters(15);
    doc_max_warnings(16);

    assert(parser_max_nesting() == 11);
    assert(parser_max_errors() == 12);
    assert(parser_max_container_size() == 13);
    assert(parser_max_container_size_damaged() == 14);
    assert(max_stream_filters() == 15);
    assert(doc_max_warnings() == 16);

    // Check disabling default limits does not override explicit limits
    default_limits(false);
    assert(parser_max_nesting() == 11);
    assert(parser_max_errors() == 12);
    assert(parser_max_container_size() == 13);
    assert(parser_max_container_size_damaged() == 14);
    assert(max_stream_filters() == 15);
    assert(doc_max_warnings() == 16);

    // Test parameter checking
    QUtil::handle_result_code(qpdf_r_ok, "");
    assert(throws<std::logic_error>([]() { handle_result(qpdf_r_success_mask); }));
    assert(throws<std::logic_error>([]() { get_uint32(qpdf_param_e(42)); }));
    assert(throws<std::logic_error>([]() { set_uint32(qpdf_param_e(42), 42); }));

    /* Test limit errors */
    assert(limit_errors() == 0);
    QPDFObjectHandle::parse("[[[[]]]]");
    assert(limit_errors() == 0);
    parser_max_nesting(3);
    assert(throws<std::exception>([]() { QPDFObjectHandle::parse("[[[[[]]]]]"); }));
    assert(limit_errors() == 1);
    assert(throws<std::exception>([]() { QPDFObjectHandle::parse("[[[[[]]]]]"); }));
    assert(limit_errors() == 2);

    // Test max_stream_filters
    QPDF qpdf;
    qpdf.emptyPDF();
    auto s = qpdf.newStream("\x01\x01\x01A");
    s.getDict().replace("/Filter", Array({Name("/RL"), Name("/RL"), Name("/RL")}));
    Pl_Discard p;
    auto x = s.pipeStreamData(&p, 0, qpdf_dl_all, true);
    assert(x);
    max_stream_filters(2);
    assert(!s.pipeStreamData(&p, 0, qpdf_dl_all, true));
    max_stream_filters(3);
    assert(s.pipeStreamData(&p, 0, qpdf_dl_all, true));

    // Test global settings using the QPDFJob interface
    QPDFJob j;
    j.config()
        ->inputFile("minimal.pdf")
        ->global()
        ->parserMaxNesting("111")
        ->parserMaxErrors("112")
        ->parserMaxContainerSize("113")
        ->parserMaxContainerSizeDamaged("114")
        ->maxStreamFilters("115")
        ->noDefaultLimits()
        ->endGlobal()
        ->outputFile("a.pdf");
    auto qpdf_uptr = j.createQPDF();
    assert(parser_max_nesting() == 111);
    assert(parser_max_errors() == 112);
    assert(parser_max_container_size() == 113);
    assert(parser_max_container_size_damaged() == 114);
    assert(max_stream_filters() == 115);
    assert(!default_limits());

    // Test global settings using the JobJSON
    QPDFJob jj;
    jj.initializeFromJson(R"(
        {
            "inputFile": "minimal.pdf",
            "global": {
                "parserMaxNesting": "211",
                "parserMaxErrors": "212",
                "parserMaxContainerSize": "213",
                "parserMaxContainerSizeDamaged": "214",
                "maxStreamFilters": "215",
                "noDefaultLimits": ""
            },
            "outputFile": "a.pdf"
        }
    )");
    (void)jj.createQPDF();
    assert(parser_max_nesting() == 211);
    assert(parser_max_errors() == 212);
    assert(parser_max_container_size() == 213);
    assert(parser_max_container_size_damaged() == 214);
    assert(max_stream_filters() == 215);
    assert(!default_limits());
}

// Test filter limits and options.
static void
test_1(QPDF&, char const*)
{
    // Check defaults for DCT limits and throw flag (0 == no limit)
    assert(dct_max_memory() == 0);
    assert(dct_max_progressive_scans() == 0);
    assert(dct_throw_on_corrupt_data());

    // Check default for PNG memory limit
    assert(png_max_memory() == 0);

    // Check default for document max warnings (0 == no limit)
    assert(doc_max_warnings() == 0);

    // Check default for Flate memory limit
    assert(flate_max_memory() == 0);

    // Check default for RunLength memory limit
    assert(run_length_max_memory() == 0);

    // Check default for TIFF memory limit
    assert(tiff_max_memory() == 0);

    // Set DCT limits and throw flag via global limits and verify
    dct_max_memory(123456);
    dct_max_progressive_scans(7);
    dct_throw_on_corrupt_data(false);
    // Set document max warnings and verify
    doc_max_warnings(77);
    // Set PNG limit and verify
    png_max_memory(1234567);
    // Set Flate limit via global limits and verify
    flate_max_memory(654321);
    // Set RunLength limit via global limits and verify
    run_length_max_memory(111000);
    // Set TIFF limit and verify
    tiff_max_memory(7654321);

    assert(dct_max_memory() == 123456);
    assert(get_uint32(qpdf_p_dct_max_memory) == 123456);
    assert(dct_max_progressive_scans() == 7);
    assert(get_uint32(qpdf_p_dct_max_progressive_scans) == 7);
    assert(!dct_throw_on_corrupt_data());
    assert(get_uint32(qpdf_p_dct_throw_on_corrupt_data) == 0);
    assert(png_max_memory() == 1234567);
    assert(get_uint32(qpdf_p_png_max_memory) == 1234567);
    assert(flate_max_memory() == 654321);
    assert(get_uint32(qpdf_p_flate_max_memory) == 654321);
    assert(Pl_Flate::memory_limit() == 654321);
    assert(get_uint32(qpdf_p_run_length_max_memory) == 111000);
    assert(tiff_max_memory() == 7654321);
    assert(get_uint32(qpdf_p_tiff_max_memory) == 7654321);
    assert(doc_max_warnings() == 77);

    // Now set via Pl_DCT, Pl_PNGFilter, Pl_Flate, and Pl_RunLength helpers and verify they update
    // the same global state
    Pl_DCT::setMemoryLimit(12345);
    assert(dct_max_memory() == 12345);
    Pl_DCT::setScanLimit(8);
    Pl_DCT::setThrowOnCorruptData(true);
    Pl_PNGFilter::setMemoryLimit(54321);
    Pl_Flate::memory_limit(32123);
    Pl_RunLength::setMemoryLimit(22222);
    Pl_TIFFPredictor::setMemoryLimit(54321);

    assert(dct_max_memory() == 12345);
    assert(dct_max_progressive_scans() == 8);
    assert(dct_throw_on_corrupt_data());
    assert(png_max_memory() == 54321);
    assert(flate_max_memory() == 32123);
    assert(run_length_max_memory() == 22222);
    assert(tiff_max_memory() == 54321);
    assert(doc_max_warnings() == 77);

    // Check disabling default limits does not override filter limits or throw flag
    default_limits(false);

    assert(dct_max_memory() == 12345);
    assert(dct_max_progressive_scans() == 8);
    assert(dct_throw_on_corrupt_data());
    assert(png_max_memory() == 54321);
    assert(flate_max_memory() == 32123);
    assert(run_length_max_memory() == 22222);
    assert(tiff_max_memory() == 54321);
    assert(doc_max_warnings() == 77);
}

// Test C-API setters
static void
test_2(QPDF&, char const*)
{
    set_uint32(qpdf_p_fuzz_mode, 1);
    assert(fuzz_mode());

    set_uint32(qpdf_p_dct_max_memory, 1234);
    assert(dct_max_memory() == 1234);
    set_uint32(qpdf_p_dct_max_progressive_scans, 6);
    assert(dct_max_progressive_scans() == 6);
    set_uint32(qpdf_p_dct_throw_on_corrupt_data, 0);
    assert(!dct_throw_on_corrupt_data());
    set_uint32(qpdf_p_png_max_memory, 12345);
    assert(png_max_memory() == 12345);
    set_uint32(qpdf_p_flate_max_memory, 654321);
    assert(flate_max_memory() == 654321);
    set_uint32(qpdf_p_run_length_max_memory, 33333);
    assert(run_length_max_memory() == 33333);
    set_uint32(qpdf_p_tiff_max_memory, 44444);
    assert(tiff_max_memory() == 44444);
    set_uint32(qpdf_p_doc_max_warnings, 444);
    assert(doc_max_warnings() == 444);
}

// Test fuzz_mode behavior
static void
test_3(QPDF&, char const*)
{
    // Initially fuzz_mode should be false
    assert(!fuzz_mode());

    // Enable fuzz mode and check that DCT limits are tightened
    // and PNG memory limit and corrupt-data behavior are set.
    fuzz_mode(true);
    assert(fuzz_mode());
    assert(get_uint32(qpdf_p_fuzz_mode) == 1);

    assert(dct_max_memory() == 10'000'000);
    assert(dct_max_progressive_scans() == 50);
    assert(dct_throw_on_corrupt_data());
    assert(png_max_memory() == 1'000'000);
    // Flate memory limit should also be set in fuzz_mode
    assert(flate_max_memory() == 200'000);
    // RunLength memory limit should also be set in fuzz_mode
    assert(run_length_max_memory() == 1'000'000);
    // TIFF memory limit should also be set in fuzz_mode
    assert(tiff_max_memory() == 1'000'000);
    // Document max warnings should be set to a fuzzer-friendly default
    assert(doc_max_warnings() == 200);

    // Attempting to disable fuzz mode is a no-op; fuzz_mode should remain true
    fuzz_mode(false);
    assert(fuzz_mode());
}

// Test that the RunLength limit applies to the output while a single write is being decoded
static void
test_4(QPDF&, char const*)
{
    auto decode = [](std::string const& data) {
        std::string result;
        Pl_String out("out", nullptr, result);
        Pl_RunLength rl("runlength", &out, Pl_RunLength::a_decode);
        bool written = false;
        try {
            rl.writeString(data);
            written = true;
            rl.finish();
        } catch (std::runtime_error& e) {
            assert(std::string(e.what()) == "Pl_RunLength memory limit exceeded");
            // The error has to come from write. By the time finish is called, all of the output is
            // in memory.
            assert(!written);
            return std::string("limit exceeded");
        }
        return result;
    };

    std::string const run = "\x81"
                            "a";
    std::string const literal = "\x01"
                                "bc";
    auto const decoded_run = std::string(128, 'a');

    run_length_max_memory(258);
    assert(decode(run + run + literal) == decoded_run + decoded_run + "bc");
    run_length_max_memory(257);
    assert(decode(run + run + literal) == "limit exceeded");
    run_length_max_memory(255);
    assert(decode(run + run) == "limit exceeded");
    run_length_max_memory(0);
    assert(decode(run + run + literal) == decoded_run + decoded_run + "bc");
}

void
runtest(int n, char const* filename1, char const* arg2)
{
    // Most tests here are crafted to work on specific files.  Look at
    // the test suite to see how the test is invoked to find the file
    // that the test is supposed to operate on.

    std::set<int> ignore_filename = {0, 1, 2, 3, 4};

    QPDF pdf;
    std::shared_ptr<char> file_buf;
    FILE* filep = nullptr;
    if (ignore_filename.contains(n)) {
        // Ignore filename argument entirely
    } else {
        size_t size = 0;
        QUtil::read_file_into_memory(filename1, file_buf, size);
        pdf.processMemoryFile(filename1, file_buf.get(), size);
    }

    std::map<int, void (*)(QPDF&, char const*)> test_functions = {
        {0, test_0}, {1, test_1}, {2, test_2}, {3, test_3}, {4, test_4}};

    auto fn = test_functions.find(n);
    if (fn == test_functions.end()) {
        throw std::runtime_error(std::string("invalid test ") + QUtil::int_to_string(n));
    }
    (fn->second)(pdf, arg2);

    if (filep) {
        fclose(filep);
    }
    std::cout << "test " << n << " done" << '\n';
}

int
main(int argc, char* argv[])
{
    QUtil::setLineBuf(stdout);
    if ((whoami = strrchr(argv[0], '/')) == nullptr) {
        whoami = argv[0];
    } else {
        ++whoami;
    }

    if ((argc < 3) || (argc > 4)) {
        usage();
    }

    try {
        int n = QUtil::string_to_int(argv[1]);
        char const* filename1 = argv[2];
        char const* arg2 = (argc >= 4) ? argv[3] : "";
        runtest(n, filename1, arg2);
    } catch (std::exception& e) {
        std::cerr << e.what() << '\n';
        exit(2);
    }

    return 0;
}
