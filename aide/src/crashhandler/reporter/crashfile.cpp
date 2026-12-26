#include "crashfile.hpp"

#include <algorithm>
#include <concepts>
#include <cstdlib>
#include <memory>

#if __has_include(<cxxabi.h>)
#include <cxxabi.h>
#define AIDE_HAS_CXXABI
#endif

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringDecoder>
#include <QtEndian>

using aide::crashreporter::StackFrame;
using aide::crashreporter::StackTrace;
using aide::crashreporter::UnreadableCrashFile;

namespace
{
    // The parts of a minidump that are read here, as offsets into its
    // structures: Microsoft's minidumpapiset.h describes the standard ones,
    // Crashpad's minidump_stacktrace_writer.h the stack traces. All numbers are
    // little-endian.
    constexpr quint32 signature{0x504d444d}; // "MDMP"
    constexpr quint64 streamCountAt{8};
    constexpr quint64 directoryPositionAt{12};

    constexpr quint64 directoryEntrySize{12};
    constexpr quint64 streamSizeAt{4};
    constexpr quint64 streamPositionAt{8};

    constexpr quint32 moduleListStream{4};
    constexpr quint32 exceptionStream{6};
    constexpr quint32 stackTraceStream{0x53790001};

    constexpr quint64 modulesAt{4};
    constexpr quint64 moduleSize{108};
    constexpr quint64 imageSizeAt{8};
    constexpr quint64 namePositionAt{20};
    constexpr quint64 buildIdSizeAt{76};
    constexpr quint64 buildIdPositionAt{80};
    constexpr quint32 elfBuildIdSignature{0x4270454c};

    constexpr quint64 threadCountAt{4};
    constexpr quint64 frameCountAt{8};
    constexpr quint64 threadsAt{16};
    constexpr quint64 threadSize{12};
    constexpr quint64 firstFrameAt{4};
    constexpr quint64 threadFrameCountAt{8};
    constexpr quint64 framesAlignment{8};
    constexpr quint64 frameSize{16};
    constexpr quint64 symbolPositionAt{8};
    constexpr quint64 symbolSizeAt{12};

    struct Module
    {
        quint64 base{};
        quint64 size{};
        QString name;
        QString buildId;
    };

    /**
     * Every access to the crash file goes through this class, which checks the
     * bounds. An access out of bounds gives nothing, or 0, and is remembered,
     * so that it is enough to ask failed() at the end. Positions in the file
     * are 32 bits wide, so sums and products of them fit into 64 bits.
     */
    class CheckedReader
    {
    public:
        [[nodiscard]] bool failed() const { return m_failed; }

        QByteArrayView slice(QByteArrayView data, quint64 position,
                             quint64 size)
        {
            const auto available = static_cast<quint64>(data.size());
            if (position > available || size > available - position) {
                return fail();
            }
            return data.sliced(static_cast<qsizetype>(position),
                               static_cast<qsizetype>(size));
        }

        template <std::unsigned_integral Number>
        Number numberAt(QByteArrayView data, quint64 position)
        {
            const auto bytes = slice(data, position, sizeof(Number));
            return bytes.isEmpty() ? Number{}
                                   : qFromLittleEndian<Number>(bytes.data());
        }

        /// The part of @p data whose position and size are stored in
        /// @p description.
        QByteArrayView sliceAt(QByteArrayView data, QByteArrayView description,
                               quint64 positionAt, quint64 sizeAt)
        {
            const auto position = numberAt<quint32>(description, positionAt);
            const auto size     = numberAt<quint32>(description, sizeAt);
            return slice(data, position, size);
        }

        /// The @p count entries of a list, which lie one after the other.
        std::vector<QByteArrayView> entries(QByteArrayView data,
                                            quint64 position, quint64 count,
                                            quint64 entrySize)
        {
            const auto list = slice(data, position, count * entrySize);
            std::vector<QByteArrayView> result;
            for (qsizetype entry = 0; entry < list.size();
                 entry += static_cast<qsizetype>(entrySize)) {
                result.push_back(
                    list.sliced(entry, static_cast<qsizetype>(entrySize)));
            }
            return result;
        }

        QByteArrayView fail()
        {
            m_failed = true;
            return {};
        }

    private:
        bool m_failed{false};
    };

    /// The minidump after the line of JSON, which tells its size.
    QByteArrayView minidumpIn(QByteArrayView crashFile, CheckedReader& reader)
    {
        const auto start = crashFile.startsWith('\n') ? 1 : 0;
        const auto end   = crashFile.indexOf('\n', start);
        if (end < 0) { return reader.fail(); }

        const auto size =
            QJsonDocument::fromJson(
                crashFile.sliced(start, end - start).toByteArray())
                .object()
                .value("length")
                .toInteger(-1);
        if (size < 0) { return reader.fail(); }
        return reader.slice(crashFile, static_cast<quint64>(end) + 1,
                            static_cast<quint64>(size));
    }

    QByteArrayView findStream(QByteArrayView dump, quint32 wantedType,
                              CheckedReader& reader)
    {
        for (const auto entry : reader.entries(
                 dump, reader.numberAt<quint32>(dump, directoryPositionAt),
                 reader.numberAt<quint32>(dump, streamCountAt),
                 directoryEntrySize)) {
            if (reader.numberAt<quint32>(entry, 0) == wantedType) {
                return reader.sliceAt(dump, entry, streamPositionAt,
                                      streamSizeAt);
            }
        }
        return reader.fail();
    }

    /// The file name without its folder, which may name the user.
    QString moduleNameAt(QByteArrayView dump, quint64 position,
                         CheckedReader& reader)
    {
        const auto size    = reader.numberAt<quint32>(dump, position);
        const QString path = QStringDecoder{QStringDecoder::Utf16LE}.decode(
            reader.slice(dump, position + sizeof(quint32), size));
        const auto folderEnd = std::max(path.lastIndexOf(QLatin1Char('/')),
                                        path.lastIndexOf(QLatin1Char('\\')));
        return path.sliced(folderEnd + 1);
    }

    /// Empty if the module has none.
    QString buildIdOf(QByteArrayView dump, QByteArrayView module,
                      CheckedReader& reader)
    {
        constexpr qsizetype signatureSize{sizeof(elfBuildIdSignature)};
        const auto record =
            reader.sliceAt(dump, module, buildIdPositionAt, buildIdSizeAt);
        if (record.size() <= signatureSize ||
            reader.numberAt<quint32>(record, 0) != elfBuildIdSignature) {
            return {};
        }
        return QString::fromLatin1(
            record.sliced(signatureSize).toByteArray().toHex());
    }

    std::vector<Module> readModules(QByteArrayView dump, CheckedReader& reader)
    {
        const auto stream = findStream(dump, moduleListStream, reader);
        std::vector<Module> modules;
        for (const auto entry :
             reader.entries(stream, modulesAt,
                            reader.numberAt<quint32>(stream, 0), moduleSize)) {
            modules.push_back(
                {.base = reader.numberAt<quint64>(entry, 0),
                 .size = reader.numberAt<quint32>(entry, imageSizeAt),
                 .name = moduleNameAt(
                     dump, reader.numberAt<quint32>(entry, namePositionAt),
                     reader),
                 .buildId = buildIdOf(dump, entry, reader)});
        }
        return modules;
    }

    QString readableFunctionName(QByteArrayView symbol)
    {
#ifdef AIDE_HAS_CXXABI
        const std::unique_ptr<char, decltype(&std::free)> demangled{
            abi::__cxa_demangle(symbol.toByteArray().constData(), nullptr,
                                nullptr, nullptr),
            &std::free};
        // Also turns single letters into types: a C function "i" into "int".
        if (demangled != nullptr && symbol.startsWith("_Z")) {
            return QString::fromUtf8(demangled.get());
        }
#endif
        return QString::fromUtf8(symbol);
    }

    StackFrame describeFrame(quint64 address, QByteArrayView symbol,
                             const std::vector<Module>& modules)
    {
        StackFrame frame{.address  = address,
                         .function = readableFunctionName(symbol),
                         .library  = {},
                         .offset   = 0,
                         .buildId  = {}};
        const auto module =
            std::ranges::find_if(modules, [address](const Module& candidate) {
                return address >= candidate.base &&
                       address - candidate.base < candidate.size;
            });
        if (module != modules.end()) {
            frame.library = module->name;
            frame.offset  = address - module->base;
            frame.buildId = module->buildId;
        }
        return frame;
    }

    /// Of the thread @p threadId; empty if it has no stack trace.
    StackTrace readFrames(QByteArrayView stream, quint32 threadId,
                          const std::vector<Module>& modules,
                          CheckedReader& reader)
    {
        const quint64 threadCount =
            reader.numberAt<quint32>(stream, threadCountAt);
        const quint64 frameCount =
            reader.numberAt<quint32>(stream, frameCountAt);
        const auto threadsSize = threadCount * threadSize;
        const auto padding =
            (framesAlignment - (threadsSize % framesAlignment)) %
            framesAlignment;
        const auto framesAt = threadsAt + threadsSize + padding;
        const auto frames =
            reader.slice(stream, framesAt, frameCount * frameSize);
        if (reader.failed()) { return {}; }
        const auto symbols =
            stream.sliced(static_cast<qsizetype>(framesAt) + frames.size());

        for (const auto thread :
             reader.entries(stream, threadsAt, threadCount, threadSize)) {
            if (reader.numberAt<quint32>(thread, 0) != threadId) { continue; }

            const quint64 first =
                reader.numberAt<quint32>(thread, firstFrameAt);
            const quint64 count =
                reader.numberAt<quint32>(thread, threadFrameCountAt);
            StackTrace trace;
            for (const auto frame :
                 reader.entries(frames, first * frameSize, count, frameSize)) {
                trace.push_back(describeFrame(
                    reader.numberAt<quint64>(frame, 0),
                    reader.sliceAt(symbols, frame, symbolPositionAt,
                                   symbolSizeAt),
                    modules));
            }
            return trace;
        }
        return {};
    }

    QString hex(quint64 number)
    {
        constexpr int base{16};
        return "0x" + QString::number(number, base);
    }
} // namespace

std::variant<StackTrace, UnreadableCrashFile>
aide::crashreporter::readStackTrace(QByteArrayView content)
{
    CheckedReader reader;
    const auto dump           = minidumpIn(content, reader);
    const auto exception      = findStream(dump, exceptionStream, reader);
    const auto traces         = findStream(dump, stackTraceStream, reader);
    const auto modules        = readModules(dump, reader);
    const auto crashingThread = reader.numberAt<quint32>(exception, 0);
    auto trace = readFrames(traces, crashingThread, modules, reader);

    if (reader.failed() || reader.numberAt<quint32>(dump, 0) != signature) {
        return UnreadableCrashFile{"The crash file is damaged or incomplete."};
    }
    if (trace.empty()) {
        return UnreadableCrashFile{
            "The crash file has no stack trace of the crashing thread."};
    }
    return trace;
}

QString aide::crashreporter::toText(const StackTrace& stackTrace)
{
    QString text;
    qsizetype number{0};
    for (const auto& frame : stackTrace) {
        text += QStringLiteral("#%1  ").arg(number++) +
                (frame.function.isEmpty() ? "??" : frame.function);
        if (frame.library.isEmpty()) {
            text += " at " + hex(frame.address) + " (unknown library)\n";
            continue;
        }
        text +=
            " in " + frame.library + " +" + hex(frame.offset) +
            (frame.buildId.isEmpty() ? QStringLiteral(" (no build ID)\n")
                                     : " (build ID " + frame.buildId + ")\n");
    }
    return text;
}
