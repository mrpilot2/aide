#ifndef AIDE_PRIVATE_LIBRARY_HPP
#define AIDE_PRIVATE_LIBRARY_HPP

#include <QByteArray>

namespace aide::test
{
    /// Defined in a shared library that only the plugin brings.
    QByteArray privateLibraryName();
} // namespace aide::test

#endif // AIDE_PRIVATE_LIBRARY_HPP
