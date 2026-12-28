#include <array>
#include <concepts>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QByteArray>
#include <QString>
#include <QtEndian>

#include "crashfile.hpp"

using aide::crashreporter::readStackTrace;
using aide::crashreporter::StackTrace;
using aide::crashreporter::toText;
using aide::crashreporter::UnreadableCrashFile;

// The bytes of a minidump, which names wouldn't make clearer.
// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)
namespace
{
    // Offsets and stream types below are written out from the minidump format
    // (Microsoft's minidumpapiset.h) and Crashpad's
    // minidump_stacktrace_writer.h.
    constexpr quint32 moduleListStream{4};
    constexpr quint32 exceptionStream{6};
    constexpr quint32 stackTraceStream{0x53790001};

    constexpr quint32 otherThread{100};
    constexpr quint32 crashingThread{101};

    // The symbol _ZN4acme4saveEi as the Crash Reporter shows it. MSVC can't
    // make such names readable, but doesn't produce them either.
#if __has_include(<cxxabi.h>)
    constexpr auto saveFunction = "acme::save(int)";
#else
    constexpr auto saveFunction = "_ZN4acme4saveEi";
#endif

    template <std::integral T>
    void append(QByteArray& bytes, T value)
    {
        std::array<char, sizeof(T)> raw{};
        qToLittleEndian(value, raw.data());
        bytes.append(raw.data(), sizeof(T));
    }

    QByteArray exceptionIn(quint32 threadId)
    {
        QByteArray stream;
        append<quint32>(stream, threadId);
        stream.append(QByteArray(164, '\0'));
        return stream;
    }

    // Two threads; the second one has crashed. Its last frame lies outside of
    // every module.
    QByteArray stackTraces()
    {
        const QByteArray symbols{"pollmain_ZN4acme4saveEi"};
        QByteArray stream;
        append<quint32>(stream, 1); // version
        append<quint32>(stream, 2); // threads
        append<quint32>(stream, 4); // frames
        append<quint32>(stream, static_cast<quint32>(symbols.size()));

        append<quint32>(stream, otherThread);
        append<quint32>(stream, 0); // first frame
        append<quint32>(stream, 1); // number of frames
        append<quint32>(stream, crashingThread);
        append<quint32>(stream, 1);
        append<quint32>(stream, 3);

        const auto appendFrame = [&stream](quint64 address, quint32 offset,
                                           quint32 length) {
            append(stream, address);
            append(stream, offset);
            append(stream, length);
        };
        appendFrame(0x20010, 0, 4);  // poll
        appendFrame(0x10123, 8, 15); // acme::save(int)
        appendFrame(0x20456, 0, 0);  // no symbol
        appendFrame(0x99999, 4, 4);  // main

        return stream + symbols;
    }

    struct TestModule
    {
        quint64 base{};
        QString path;
        QByteArray buildId;
    };

    // Module names and build IDs are stored outside of the stream; they follow
    // it directly here.
    QByteArray modules(const std::vector<TestModule>& list, quint32 position)
    {
        constexpr quint32 moduleSize{108};
        QByteArray stream;
        QByteArray extra;
        append(stream, static_cast<quint32>(list.size()));
        const auto extraPosition =
            position + 4 + (moduleSize * static_cast<quint32>(list.size()));
        for (const auto& module : list) {
            append(stream, module.base);
            append<quint32>(stream, 0x1000); // size
            append<quint32>(stream, 0);      // checksum
            append<quint32>(stream, 0);      // timestamp
            append(stream,
                   extraPosition + static_cast<quint32>(extra.size())); // name
            append(extra, static_cast<quint32>(module.path.size() * 2));
            for (const auto character : module.path) {
                append(extra, character.unicode());
            }
            append<quint16>(extra, 0);

            stream.append(QByteArray(52, '\0')); // version info
            append(stream, static_cast<quint32>(module.buildId.size() + 4));
            append(stream, extraPosition + static_cast<quint32>(extra.size()));
            append<quint32>(extra, 0x4270454c); // an ELF build ID follows
            extra.append(module.buildId);

            stream.append(QByteArray(24, '\0'));
        }
        return stream + extra;
    }

    QByteArray minidump()
    {
        constexpr quint32 headerSize{32};
        constexpr quint32 directorySize{3 * 12};

        const auto exception   = exceptionIn(crashingThread);
        const auto traces      = stackTraces();
        const auto exceptionAt = headerSize + directorySize;
        const auto tracesAt =
            exceptionAt + static_cast<quint32>(exception.size());
        const auto modulesAt = tracesAt + static_cast<quint32>(traces.size());
        const auto moduleEntries = modules(
            {{.base    = 0x10000,
              .path    = "/home/jane/app/bin/editor",
              .buildId = QByteArray::fromHex("0a1b2c")},
             {.base = 0x20000, .path = "/usr/lib/libc.so.6", .buildId = {}}},
            modulesAt);

        QByteArray dump{"MDMP"};
        append<quint32>(dump, 0xa793); // version
        append<quint32>(dump, 3);      // streams
        append(dump, headerSize);      // where the directory is
        dump.append(QByteArray(16, '\0'));

        const auto appendEntry = [&dump](quint32 type, const QByteArray& stream,
                                         quint32 position) {
            append(dump, type);
            append(dump, static_cast<quint32>(stream.size()));
            append(dump, position);
        };
        appendEntry(exceptionStream, exception, exceptionAt);
        appendEntry(stackTraceStream, traces, tracesAt);
        appendEntry(moduleListStream, moduleEntries, modulesAt);
        return dump + exception + traces + moduleEntries;
    }

    // As Crashpad's handler writes it: an empty line, a line of JSON and the
    // minidump.
    QByteArray crashFile(const QByteArray& dump = minidump())
    {
        return "\n{\"type\":\"attachment\",\"length\":" +
               QByteArray::number(dump.size()) +
               ",\"attachment_type\":\"event.minidump\","
               "\"filename\":\"1.dmp\"}\n" +
               dump;
    }

    std::string errorOf(const QByteArray& content)
    {
        const auto result = readStackTrace(content);
        const auto* error = std::get_if<UnreadableCrashFile>(&result);
        return error == nullptr ? std::string{} : error->reason.toStdString();
    }

    StackTrace readableStackTrace()
    {
        auto result = readStackTrace(crashFile());
        REQUIRE(std::holds_alternative<StackTrace>(result));
        auto trace = std::get<StackTrace>(std::move(result));
        REQUIRE(trace.size() == 3);
        return trace;
    }
} // namespace
// NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)

TEST_CASE("A crash file gives the functions of the crashing thread")
{
    const auto trace = readableStackTrace();

    CHECK(trace.at(0).function == saveFunction);
    CHECK(trace.at(1).function.isEmpty());
    CHECK(trace.at(2).function == "main");
}

TEST_CASE("A crash file gives the library of each frame without its folder")
{
    const auto trace = readableStackTrace();

    CHECK(trace.at(0).library == "editor");
    CHECK(trace.at(1).library == "libc.so.6");
    CHECK(trace.at(2).library.isEmpty());
}

TEST_CASE("A crash file gives the offset into the library and its build ID")
{
    const auto trace = readableStackTrace();

    CHECK(trace.at(0).offset == 0x123);
    CHECK(trace.at(0).buildId == "0a1b2c");
    CHECK(trace.at(1).offset == 0x456);
    CHECK(trace.at(1).buildId.isEmpty());
}

TEST_CASE("A stack trace as text has one line per frame")
{
    CHECK(toText(readableStackTrace()).toStdString() ==
          std::string{"#0  "} + saveFunction +
              " in editor +0x123 (build ID 0a1b2c)\n"
              "#1  ?? in libc.so.6 +0x456 (no build ID)\n"
              "#2  main at 0x99999 (unknown library)\n");
}

TEST_CASE("A file that is no crash file gives an error message")
{
    CHECK_FALSE(errorOf({}).empty());
    CHECK_FALSE(errorOf("Hello\nWorld").empty());
}

TEST_CASE("A crash file without a stack trace gives an error message")
{
    auto dump           = minidump();
    const auto position = dump.indexOf(QByteArray::fromHex("01007953"));
    REQUIRE(position > 0);
    dump[position] = 2;

    CHECK_FALSE(errorOf(crashFile(dump)).empty());
}

TEST_CASE("A crash file gives an error message wherever it was cut off")
{
    const auto complete = crashFile();
    for (qsizetype size = 0; size < complete.size(); ++size) {
        INFO("cut off after " << size << " bytes");
        CHECK_FALSE(errorOf(complete.first(size)).empty());
    }
}

// Whether a damaged byte matters depends on the byte, so only the absence of a
// second Crash is checked. The sanitizer builds also find reads out of bounds.
TEST_CASE("A damaged crash file never crashes the Crash Reporter")
{
    const auto damage = GENERATE('\x00', '\x7f', '\xff');
    const auto dump   = minidump();

    for (qsizetype position = 0; position < dump.size(); ++position) {
        auto damaged      = dump;
        damaged[position] = damage;

        const auto result = readStackTrace(crashFile(damaged));

        const auto* trace = std::get_if<StackTrace>(&result);
        CHECK((trace == nullptr || !toText(*trace).isEmpty()));
    }
}
