# Translations

aIDE integrates Qt's `QTranslator` system and provides a `TranslatorInterface` that lets you register additional translation files alongside aIDE's own translations.

**Header:** `aide/gui/translatorinterface.hpp`  
**Access:** `app.translator()` → `shared_ptr<TranslatorInterface>`

---

## How translations work

aIDE loads Qt's and its own translations automatically based on the system locale at startup; it ships with about 30 languages (`aide/src/gui/res/translations/`). Your application can add its own `.qm` files by registering additional translation file paths. Register them before you create translated widgets: text already passed through `tr()` is not translated again.

---

## Adding your translation files

```cpp
#include <QDir>
#include <aide/gui/translatorinterface.hpp>

app.translator()->addAdditionalTranslationFilePath(
    QDir(":/my_translations"),  // QDir pointing to the directory containing .qm files
    QString("my_app"));         // base file name (without locale suffix and .qm extension)
```

aIDE will look for files of the form `<fileName>_<locale>.qm` in the given directory and load the one matching the default locale (`QLocale()`).

### Using Qt resources

The recommended approach is to embed translation files in a Qt resource file (`.qrc`):

```xml
<!-- my_translations.qrc -->
<RCC>
    <qresource prefix="/my_translations">
        <file>my_app_en.qm</file>
        <file>my_app_de.qm</file>
    </qresource>
</RCC>
```

Then register:

```cpp
app.translator()->addAdditionalTranslationFilePath(
    QDir(":/my_translations"), QString("my_app"));
```

---

## Installing translations without offering their languages

`installTranslations()` loads translations like `addAdditionalTranslationFilePath()`, but their languages don't appear in `getAvailableTranslations()`. aIDE uses it for the translations compiled into Plugins (see [Translations](../plugins/translations-and-help.md#translations)).

```cpp
app.translator()->installTranslations(QDir(":/extra_translations"), QString("extra"));
```

It looks for the languages of `QLocale().uiLanguages()` up to the first English one, because aIDE's own texts are English: with the UI languages English, then German, the texts stay English even if there is an `extra_de.qm`. If none of those languages has a file, nothing is installed and nothing is logged.

## Plugins

A Plugin ships its translations compiled into its library, from `<Plugin ID>_<language>.ts` files passed to `aide_add_plugin(… TS_FILES …)`. aIDE installs them with `installTranslations()` before the Plugin's `start()` and removes them after its `stop()`, so the Plugin registers nothing. See [Translations](../plugins/translations-and-help.md#translations) in Translations and Help, and [Limits](../plugins/limits.md#translating-under-another-classs-context).

## Removing translations

`removeTranslations()` removes the translations installed for a directory and base file name, by either function, and drops their languages from `getAvailableTranslations()`. Removing what was never installed does nothing.

```cpp
app.translator()->removeTranslations(QDir(":/extra_translations"), QString("extra"));
```

Registering the same directory and base file name again replaces the translations installed for them.

---

## Querying available translations

To retrieve the set of locales for which translations are available (useful for a language selection UI):

```cpp
std::set<std::string> available = app.translator()->getAvailableTranslations();
for (const auto& locale : available) {
    // e.g. "German (Germany)"
}
```

Each entry is a display name, "Language (Territory)", built from the locale in the file name. The set covers the translation files you registered with `addAdditionalTranslationFilePath()`; if none are found, it lists aIDE's own. Plugins never add languages to it.

---

## Creating `.qm` files

Qt translation follows the standard workflow:

1. Mark strings in source code with `QObject::tr()` or `QApplication::translate()`
2. Run `lupdate` to extract strings into a `.ts` file
3. Translate the `.ts` file with Qt Linguist
4. Run `lrelease` to compile the `.ts` file to a `.qm` file
5. Embed the `.qm` file in a Qt resource file

See the demo application's `demo/src/res/` directory for a complete example with several languages, and `demo/src/CMakeLists.txt` for running lupdate and lrelease as part of the build.

---

## Demo example

```cpp
// From demo/src/main.cpp
app.translator()->addAdditionalTranslationFilePath(
    QDir(":/demo_translations"), QString("demo"));
```

The demo embeds its `demo_<locale>.qm` files (English, German, Spanish, French, Arabic, Hindi, Chinese) in the `:/demo_translations` resource path. aIDE picks the correct one based on the system locale.
